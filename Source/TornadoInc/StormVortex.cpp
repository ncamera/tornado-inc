#include "StormVortex.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace StormCloud
{
    constexpr int32 Columns = 4;
    constexpr int32 Rows = 8;
    constexpr int32 TileSize = 128;
    constexpr int32 VaporCount = 390;
    constexpr int32 DustCount = 112;
    constexpr int32 DebrisCount = 144;
    constexpr int32 Count = VaporCount + DustCount + DebrisCount;

    // Different densities share a single translucent draw. The soft edges leave
    // enough padding for bilinear filtering, even on thin strands of vapor.
    UTexture2D* CreateAtlas()
    {
        constexpr int32 Width = TileSize * Columns;
        constexpr int32 Height = TileSize * Rows;
        const FColor Palette[Rows] = {
            {38, 46, 54, 233}, {80, 88, 92, 177}, {184, 181, 167, 114}, {206, 203, 190, 88},
            {99, 78, 63, 163}, {189, 147, 103, 109}, {42, 37, 33, 255}, {182, 130, 81, 255}
        };
        TArray<FColor> Pixels;
        Pixels.SetNumUninitialized(Width * Height);
        for (int32 Y = 0; Y < Height; ++Y)
        {
            for (int32 X = 0; X < Width; ++X)
            {
                const int32 Row = Y / TileSize;
                const FColor Base = Palette[Row];
                const float U = 2.f * ((X % TileSize + .5f) / TileSize) - 1.f;
                const float V = 2.f * ((Y % TileSize + .5f) / TileSize) - 1.f;
                FVector2D P = FVector2D(X, Y) * .034;
                float Noise = 0.f;
                for (float Weight = 1.f; Weight > .04f; Weight *= .54f)
                {
                    Noise += Weight * FMath::PerlinNoise2D(P);
                    P = FVector2D(P.X * 1.64 + P.Y * 1.21, P.Y * 1.64 - P.X * 1.21);
                }

                const float Edge = 1.f - (U * U + V * V);
                const float Coverage = Row >= 6
                    ? FMath::Clamp((.88f - FMath::Max(FMath::Abs(U), FMath::Abs(V + .17f * U)) + .09f * Noise) * 30.f, 0.f, 1.f)
                    : FMath::SmoothStep(0.f, .58f, Edge) * FMath::Clamp(Edge + Noise * .85f, 0.f, 1.f);
                const float Light = FMath::Clamp(.93f + .46f * Noise - .15f * V, .45f, 1.22f);
                Pixels[Y * Width + X] = FColor(uint8(Base.R * Light), uint8(Base.G * Light),
                    uint8(Base.B * Light), uint8(Base.A * Coverage));
            }
        }

        const TConstArrayView64<uint8> Data(reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FColor));
        UTexture2D* Atlas = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None, Data);
        Atlas->SRGB = true;
        Atlas->Filter = TF_Bilinear;
        Atlas->UpdateResource();
        return Atlas;
    }
}

AStormVortex::AStormVortex()
{
    PrimaryActorTick.bCanEverTick = false;
    Cloud = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Funnel"));
    SetRootComponent(Cloud);
    Cloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cloud->SetGenerateOverlapEvents(false);
    Cloud->SetCanEverAffectNavigation(false);
    Cloud->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PassThrough(
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    CloudMaterial = PassThrough.Object;
}

void AStormVortex::BeginPlay()
{
    Super::BeginPlay();
    UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(CloudMaterial, this);
    Material->SetTextureParameterValue(TEXT("SlateUI"), StormCloud::CreateAtlas());
    Material->SetVectorParameterValue(TEXT("BackColor"), FLinearColor::Transparent);
    Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::White);
    Material->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.f);
    Cloud->SetMaterial(0, Material);

    Parcels.Reserve(StormCloud::Count);
    Vertices.Reserve(4 * StormCloud::Count);
    UVs.Reserve(4 * StormCloud::Count);
}

void AStormVortex::Animate(const FVector& Ground, float Radius, float Seconds, const FVector& Eye)
{
    using namespace StormCloud;
    SetActorLocation(Ground);
    // Evaluate trajectories analytically. A paused frame or a replay at the
    // same time samples the same wisps without a second simulation clock.
    const FVector ToEye = Eye - Ground;
    const FVector View = ToEye.GetSafeNormal(UE_SMALL_NUMBER, FVector::BackwardVector);
    const FVector Right = FVector::CrossProduct(View, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
    const FVector Up = FVector::CrossProduct(Right, View);
    const float Time = Seconds;
    const float CoreRadius = 850.f + (Radius - 850.f) * .38f;
    FRandomStream Stream(1409);
    Parcels.Reset();

    for (int32 Index = 0; Index < Count; ++Index)
    {
        const bool bDebris = Index >= VaporCount + DustCount;
        const bool bDust = !bDebris && Index >= VaporCount;
        const bool bStrand = Index < VaporCount && Index % 5 == 0;
        const float Speed = bDebris ? .36f : bDust ? .54f : .085f;
        const float Life = FMath::Frac(Stream.FRand() + Time * Speed * Stream.FRandRange(.89f, 1.13f));
        const float Angle = Stream.FRand() * UE_TWO_PI + Time * .77f +
            (bDebris || bDust ? Life * 5.f : 4.3f * FMath::Loge(1.f + 9.f * Life));
        float Sin, Cos;
        FMath::SinCos(&Sin, &Cos, Angle);
        const FVector Radial(Cos, Sin, 0);
        const float Sun = FMath::Max(0.f, Cos * .53f + Sin * .85f);
        float H, Orbit, Length, Width;
        int32 Row;
        if (bDebris)
        {
            H = .02f + Life * Stream.FRandRange(.45f, 2.5f);
            Orbit = Stream.FRandRange(.33f, 1.1f) * (1.f - .45f * Life);
            Length = Stream.FRandRange(.009f, .052f);
            Width = Length * Stream.FRandRange(.08f, .53f);
            Row = Index % 4 == 0 ? 7 : 6;
        }
        else if (bDust)
        {
            H = Life * Life * Stream.FRandRange(.19f, .57f);
            Orbit = Stream.FRandRange(.45f, 1.04f) * (1.f - Life * .58f);
            Length = Stream.FRandRange(.19f, .46f);
            Width = Length * (.4f + Life * .34f);
            Row = Index % 3 == 0 ? 5 : 4;
        }
        else
        {
            // Air accelerates upward and sheds angular speed as the column
            // widens. A tighter low-level core stays visible below the skirt.
            H = Life * (3.8f + Life * 7.f) - .15f;
            const float Funnel = .23f + H * (.082f + .019f * H);
            const float Layer = Stream.FRand();
            Orbit = Funnel * (bStrand ? 1.03f : .86f * Layer);
            Length = Funnel * Stream.FRandRange(.74f, 1.33f);
            Width = Length * (bStrand ? .054f : Stream.FRandRange(.39f, .74f));
            Row = bStrand ? 3 : Layer < .54f ? 0 : Layer < .86f ? 1 : 2;
        }
        const float Fade = FMath::SmoothStep(0.f, .085f, Life) * FMath::SmoothStep(0.f, .15f, 1.f - Life);
        const float ParcelScale = bDebris || bDust ? Radius : CoreRadius;
        float Size = ParcelScale * Fade * (Row == 2 || Row == 5 ? .42f + .75f * Sun : 1.f);
        const FVector Axis(.046f * H * FMath::Sin(.78f * Time - H),
            H * (-.12f + .075f * FMath::Cos(.52f * Time - .84f * H)), H);
        const FVector Center = (Axis + Orbit * Radial) * ParcelScale;
        // Looking down the funnel can put the upper circulation in the way.
        // Trim only the wisps crossing the sightline to the ground contact.
        if (H > .95f)
        {
            const float Clearance = float(FVector::CrossProduct(Center, View).Size()) - .12f * CoreRadius;
            const float Limit = FMath::Max(0.f, Clearance) / Length;
            Size = FMath::Lerp(Size, FMath::Min(Size, Limit), FMath::SmoothStep(.95f, 1.45f, H));
        }
        const FVector Flow(-Sin, Cos, bDust ? .13 : .35);
        const float Roll = bDebris ? Time * Stream.FRandRange(-6.f, 6.f) + Angle :
            FMath::Atan2(float(Flow | Up), float(Flow | Right));
        float S, C;
        FMath::SinCos(&S, &C, Roll);
        const FVector Along = (Right * C + Up * S) * (Size * Length);
        const FVector Across = (Up * C - Right * S) * (Size * Width);
        Parcels.Add(FParcel{Center, Along, Across, Center | View, Row * Columns + Index % Columns});
    }

    // Submit in camera depth order so dust passes behind and in front of the
    // opaque core instead of drawing a ring on top of the funnel.
    Parcels.Sort([](const FParcel& A, const FParcel& B) { return A.Depth < B.Depth; });
    Vertices.Reset();
    UVs.Reset();
    for (const FParcel& P : Parcels)
    {
        Vertices.Add(P.Center - P.Along + P.Across);
        Vertices.Add(P.Center - P.Along - P.Across);
        Vertices.Add(P.Center + P.Along - P.Across);
        Vertices.Add(P.Center + P.Along + P.Across);
        const int32 X = P.Tile % Columns;
        const int32 Y = P.Tile / Columns;
        UVs.Emplace(double(X) / Columns, double(Y) / Rows);
        UVs.Emplace(double(X) / Columns, double(Y + 1) / Rows);
        UVs.Emplace(double(X + 1) / Columns, double(Y + 1) / Rows);
        UVs.Emplace(double(X + 1) / Columns, double(Y) / Rows);
    }
    if (Cloud->GetNumSections() == 0)
    {
        TArray<int32> Faces;
        Faces.Reserve(6 * Count);
        for (int32 I = 0; I < Vertices.Num(); I += 4)
        {
            Faces.Append({I, I + 1, I + 2, I, I + 2, I + 3});
        }
        Cloud->CreateMeshSection(0, Vertices, Faces, {}, UVs, {}, {}, false);
    }
    else
    {
        Cloud->UpdateMeshSection(0, Vertices, {}, UVs, {}, {});
    }
}
