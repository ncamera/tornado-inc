#include "StormVortex.h"
#include "DivideLayout.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "MaterialShared.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"
#include "ProceduralMeshComponent.h"
#include "SceneInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace StormCloud
{
    constexpr int32 Columns = 4;
    constexpr int32 Rows = 8;
    constexpr int32 TileSize = 128;
    constexpr int32 VaporCount = 560;
    constexpr int32 DustCount = 112;
    constexpr int32 DebrisCount = 176;
    constexpr int32 EdgeSamples = 44;
    constexpr int32 Count = VaporCount + DustCount + 2 * EdgeSamples;

    // Signed distance across the two sets of roads in AStormStreet::BuildRoads.
    // Soften over a patch of churned ground instead of popping at the curb.
    float Pavement(const FVector& Position)
    {
        const double X = FMath::Abs(Position.X), Y = FMath::Abs(Position.Y);
        const double Cross = FMath::Min(X, FMath::Abs(X - 7350.)) - 795.;
        const double Main = FMath::Min(Y, FMath::Abs(Y - 4210.)) - 805.;
        return float(1. - FMath::SmoothStep(-110., 110., FMath::Min(Cross, Main)));
    }

    // Different densities share a single translucent draw. The soft edges leave
    // enough padding for bilinear filtering, even on thin strands of vapor.
    UTexture2D* CreateAtlas()
    {
        constexpr int32 Width = TileSize * Columns;
        constexpr int32 Height = TileSize * Rows;
        constexpr uint8 Density[Rows] = {235, 176, 139, 91, 116, 87, 147, 90};
        TArray<FColor> Pixels;
        Pixels.SetNumUninitialized(Width * Height);
        for (int32 Y = 0; Y < Height; ++Y)
        {
            for (int32 X = 0; X < Width; ++X)
            {
                const int32 Row = Y / TileSize;
                const float U = 2.f * ((X % TileSize + .5f) / TileSize) - 1.f;
                const float V = 2.f * ((Y % TileSize + .5f) / TileSize) - 1.f;
                // A sheared density field stretches wisps along the flow and
                // breaks up the repeated round lobes of a radial falloff.
                const bool bAir = Row < 4;
                const float Curl = .27f * U * U - .09f;
                FVector2D P(X * (bAir ? .022 : .035), Y * .046 + Curl * (bAir ? 3.2 : 1.3));
                float Noise = 0.f;
                for (float Weight = 1.f; Weight > .04f; Weight *= .54f)
                {
                    Noise += Weight * FMath::PerlinNoise2D(P);
                    P = FVector2D(P.X * 1.64 + P.Y * 1.21, P.Y * 1.64 - P.X * 1.21);
                }

                const float Edge = 1.f - (U * U + V * V);
                const float Body = 1.f - U * U - FMath::Square(V + Curl);
                const float Coverage = FMath::SmoothStep(.02f, .58f, Edge) *
                    FMath::Clamp(Body + Noise * .81f, 0.f, 1.f);
                const float Light = FMath::Clamp(.95f + .42f * Noise - .13f * V, .45f, 1.2f);
                const uint8 Grain = uint8(211.f * Light);
                Pixels[Y * Width + X] = FColor(Grain, Grain, Grain, uint8(Density[Row] * Coverage));
            }
        }

        const TConstArrayView64<uint8> Data(reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FColor));
        UTexture2D* Atlas = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None, Data);
        Atlas->SRGB = true;
        Atlas->Filter = TF_Bilinear;
        Atlas->UpdateResource();
        return Atlas;
    }

    // A cylindrical noise field gives the cloud base a continuous silhouette
    // through a full orbit. Leave a break on the sunward side of the front.
    UTexture2D* CloudBank()
    {
        constexpr int32 W = 2048, H = 256;
        TArray<FColor> Pixels;
        Pixels.SetNumUninitialized(W * H);
        for (int32 X = 0; X < W; ++X)
        {
            const double Azimuth = UE_DOUBLE_TWO_PI * (X + .5) / W;
            const FVector Direction(FMath::Cos(Azimuth), FMath::Sin(Azimuth), 0);
            const float Sun = FMath::Pow(float(FMath::Max(0., Direction.X * .875 + Direction.Y * .484)), 20.f);
            // Warm underside of the break mirrored by M_Asphalt. The physical
            // sun stays at +29 degrees while this cloud edge opens at -9.
            const float Facing = float(FMath::Max(0., Direction.X * .98768834 - Direction.Y * .15643447));
            const float Gap = .72f * FMath::Pow(Facing, 23.f) + .28f * FMath::Pow(Facing, 182.f);
            for (int32 Y = 0; Y < H; ++Y)
            {
                const float Elevation = 0.7f * (1.f - (Y + .5f) / H);
                FVector Pos = Direction * 7. + FVector(4.16, 31., 12.4 * Elevation);
                float Turbulence = 0;
                for (float Weight = 1; Weight > .018f; Weight *= .54f)
                {
                    Turbulence += Weight * FMath::PerlinNoise3D(Pos);
                    Pos = FVector(Pos.Y, Pos.Z, Pos.X) * 2.06 + FVector(8.13, 1.27, 72.);
                }
                const float Base = Elevation - (.080f + .159f * Sun + .123f * Gap) + .075f * Turbulence;
                const float Mask = FMath::SmoothStep(-.022f, .027f, Base) * FMath::SmoothStep(.018f, .061f, Elevation);
                const float Rim = (1.f - FMath::SmoothStep(-.008f, .075f, Base)) * (.18f + .82f * FMath::Max(Sun, Gap));
                const float Value = FMath::Clamp(40.f - 52.f * Turbulence + Rim * 132.f, 13.f, 200.f);
                Pixels[Y * W + X] = FColor(uint8(Value * (.83f + .41f * Rim)), uint8(Value * .95f),
                    uint8(Value * (1.02f - Rim * .45f)), uint8(Mask * 255.f));
            }
        }
        const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FColor));
        auto* Texture = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8, NAME_None, Bytes);
        Texture->AddressY = TA_Clamp;
        Texture->SRGB = true;
        Texture->UpdateResource();
        return Texture;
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
    BankMaterial = PassThrough.Object;
}

void AStormVortex::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Vortex.M_Vortex")))
    {
        auto* Material = UMaterialInstanceDynamic::Create(Base, this);
        Atlas = StormCloud::CreateAtlas();
        Material->SetTextureParameterValue(TEXT("StormAtlas"), Atlas);
        Cloud->SetMaterial(0, Material);
    }
    Cloud->SetMaterial(1, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Leaves.M_Leaves")));

    Bank = NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Bank);
    Bank->SetupAttachment(Cloud);
    Bank->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bank->SetGenerateOverlapEvents(false);
    Bank->SetCanEverAffectNavigation(false);
    Bank->SetCastShadow(false);
    Bank->SetTranslucentSortPriority(-1);
    Bank->RegisterComponent();
    auto* Sky = UMaterialInstanceDynamic::Create(BankMaterial, this);
    Sky->SetTextureParameterValue(TEXT("SlateUI"), StormCloud::CloudBank());
    Sky->SetVectorParameterValue(TEXT("BackColor"), FLinearColor::Transparent);
    Sky->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::White);
    Sky->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.f);
    Bank->SetMaterial(0, Sky);
    TArray<FVector> Corners;
    TArray<FVector2D> Mapping;
    TArray<int32> Indices;
    // Keep low rays beyond the distant buildings, then fold the upper shelf
    // inward above the silos. A single distant cylinder loses its entire
    // underside in the exponential rain haze.
    constexpr int32 Rings = 14;
    for (int32 I = 0; I <= 96; ++I)
    {
        const double U = I / 96.;
        const double A = UE_DOUBLE_TWO_PI * U;
        for (int32 Ring = 0; Ring <= Rings; ++Ring)
        {
            const double V = double(Ring) / Rings;
            const double Slope = .7 * (1. - V);
            const double Range = FMath::Clamp(2700. / FMath::Max(.10, Slope), 8300., 26500.);
            const int32 J = Corners.Num();
            Corners.Add(FVector(FMath::Cos(A), FMath::Sin(A), Slope) * Range);
            Mapping.Emplace(U, V);
            if (I && Ring)
            {
                const int32 Previous = J - Rings - 1;
                Indices.Append({Previous - 1, Previous, J, Previous - 1, J, J - 1});
            }
        }
    }
    Bank->CreateMeshSection(0, Corners, Indices, {}, Mapping, {}, {}, false);

    Parcels.Reserve(StormCloud::Count);
    Vertices.Reserve(4 * StormCloud::Count);
    UVs.Reserve(4 * StormCloud::Count);
    Lighting.Reserve(4 * StormCloud::Count);
    ChipPositions.Reserve(6 * StormCloud::DebrisCount);
    ChipNormals.Reserve(6 * StormCloud::DebrisCount);
}

bool AStormVortex::HasStormMaterial() const
{
    auto* Material = Cast<UMaterialInstanceDynamic>(Cloud->GetMaterial(0));
    if (!Material || !GetWorld() || !GetWorld()->Scene || !Atlas || !Atlas->GetResource() ||
        Material->K2_GetTextureParameterValue(TEXT("StormAtlas")) != Atlas.Get())
        return false;
    const auto* Resource = Material->GetMaterialResource(GetWorld()->Scene->GetShaderPlatform());
    return Resource && Resource->HasValidGameThreadShaderMap() &&
        Resource->GetBlendMode() == BLEND_Translucent && Resource->GetShadingModels().HasShadingModel(MSM_Unlit);
}

uint32 AStormVortex::PresentationHash() const
{
    // Only requested by the packaged pause check. Include both mesh sections
    // and atlas selection so a stopped root cannot mask moving surface detail.
    uint32 Hash = GetTypeHash(GetActorLocation());
    Hash = FCrc::MemCrc32(Vertices.GetData(), Vertices.Num() * sizeof(FVector), Hash);
    Hash = FCrc::MemCrc32(UVs.GetData(), UVs.Num() * sizeof(FVector2D), Hash);
    Hash = FCrc::MemCrc32(Lighting.GetData(), Lighting.Num() * sizeof(FColor), Hash);
    Hash = FCrc::MemCrc32(ChipPositions.GetData(), ChipPositions.Num() * sizeof(FVector), Hash);
    return FCrc::MemCrc32(ChipNormals.GetData(), ChipNormals.Num() * sizeof(FVector), Hash);
}

void AStormVortex::Animate(const FVector& Ground, float Radius, float Seconds, const FVector& Eye, float MotionReduction, bool bRiver)
{
    using namespace StormCloud;
    SetActorLocation(Ground);
    // Evaluate trajectories analytically. A paused frame or a replay at the
    // same time samples the same wisps without a second simulation clock.
    const FVector ToEye = Eye - Ground;
    Bank->SetRelativeLocation(ToEye);
    const FVector View = ToEye.GetSafeNormal(UE_SMALL_NUMBER, FVector::BackwardVector);
    const FVector Right = FVector::CrossProduct(View, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
    const FVector Up = FVector::CrossProduct(Right, View);
    const float Time = Seconds;
    const float CoreRadius = 850.f + (Radius - 850.f) * .38f;
    const float Aerial = FMath::SmoothStep(.48f, .87f, float(View.Z));
    // Direction toward the evening sun. A backlit column scatters strongly
    // along the grazing edge. The face stays in shadow behind the dense core.
    const FVector Sun = bRiver ? FVector(.836, .464, .292) : FVector(.852, .472, .225);
    const float Backlight = FMath::SmoothStep(-.12f, .86f, -float(Sun | View));
    const float SunAcross = float(Sun | Right);
    const float RightAngle = FMath::Atan2(float(Right.Y), float(Right.X));
    const FLinearColor Evening = bRiver ? FLinearColor(.81f, .91f, 1.f) : FLinearColor(1.f, .628f, .339f);
    const FLinearColor Shadow = bRiver ? FLinearColor(.071f, .087f, .116f) : FLinearColor(.022f, .020f, .018f);
    FRandomStream Stream(1409);
    Parcels.Reset();
    PavedContact = 0.f;

    for (int32 Index = 0; Index < Count; ++Index)
    {
        // The random volume undersamples grazing rays, especially low on
        // the narrow stem. Sample both visible tangents along the same axis
        // so the backlit edge survives when a bright wisp rotates away.
        const int32 Edge = Index - VaporCount - DustCount;
        const bool bTangent = Edge >= 0;
        const bool bDust = Index >= VaporCount && !bTangent;
        const bool bSpray = bDust && Index % 4 == 0;
        const bool bStrand = !bDust && !bTangent && Index % 5 == 0;
        const float Speed = bDust ? .55f : .077f;
        const float Life = bTangent
            ? FMath::Frac((Edge / 2 + Stream.FRandRange(.15f, .85f)) / EdgeSamples + Time * .115f)
            : FMath::Frac(Stream.FRand() + Time * Speed * Stream.FRandRange(.89f, 1.13f));
        const float Angle = bTangent
            ? RightAngle + ((Edge & 1) ? UE_PI : 0.f)
                + ((Edge & 1) ? -1.f : 1.f) * Stream.FRandRange(.32f, .72f)
            : Stream.FRand() * UE_TWO_PI + Time * .64f +
                (bDust ? 3.f * Life + 3.f * Life * Life : 5.2f * FMath::Loge(1.f + 9.f * Life));
        float Sin, Cos;
        FMath::SinCos(&Sin, &Cos, Angle);
        const FVector Radial(Cos, Sin, 0);
        const float Facing = float(Radial | Sun);
        const float Direct = FMath::SmoothStep(-.11f, .93f, Facing);
        const float Grazing = FMath::SmoothStep(.34f, .87f, FMath::Abs(float(Radial | Right)));
        const float Sunward = FMath::SmoothStep(-.03f, .63f, SunAcross * float(Radial | Right));
        const float Rim = Backlight * Grazing * (.08f + .92f * Sunward);
        float H, Orbit, Length, Width;
        FLinearColor Light;
        int32 Row;
        if (bDust)
        {
            // Low spray traces the wider inflow. The bulk of the soil and
            // moisture turns upward near the core, leaving the outer lane clear.
            H = .012f + Life * Life * Stream.FRandRange(.13f, .36f) * (bSpray ? .32f : 1.f);
            Orbit = Stream.FRandRange(.4f, .96f) * (1.f - Life * .64f);
            Length = Stream.FRandRange(.18f, .39f) * (bSpray ? .64f : 1.f);
            Width = Length * (bSpray ? .33f : .38f + Life * .31f);
            Row = bSpray ? 7 : Index % 3 == 0 ? 5 : Index % 3 == 1 ? 4 : 6;
        }
        else
        {
            // Air accelerates upward and sheds angular speed as the column
            // widens. A tighter low-level core stays visible below the skirt.
            H = bTangent ? Life * (2.4f + Life * 2.6f) - .16f : Life * (3.8f + Life * 7.f) - .255f;
            const float Pulse = 1.f + .066f * FMath::Sin(2.f * Angle - Time * 2.6f - H * 3.f);
            const float Taper = 1.f - Aerial * .35f * FMath::SmoothStep(2.f, 8.f, H);
            const float Foot = .049f * (1.f - FMath::SmoothStep(.025f, .38f, H));
            const float Funnel = (.212f + Foot + H * (.084f + .016f * H)) * Pulse * Taper;
            const float DepthSample = Stream.FRand();
            const float Layer = bTangent ? 1.04f + .12f * DepthSample : bStrand ? .93f : .90f * DepthSample;
            Orbit = Funnel * Layer;
            Length = Funnel * Stream.FRandRange(.74f, 1.33f);
            Width = Length * (bStrand ? .24f : Stream.FRandRange(.51f, .85f));
            Row = bStrand ? 3 : DepthSample < .52f ? 0 : DepthSample < .82f ? 1 : 2;

            // The path to sunlight shortens rapidly near the outside of a
            // twisting band. Keep this independent of the projected quad size.
            const float Shell = FMath::SmoothStep(.28f, .93f, Layer);
            const float Fold = .76f + .24f * FMath::Sin(Angle * 3.f - H * 6.f - Time * 1.8f);
            const float Exposure = Shell * Fold * (.27f * Direct + .42f * Rim);
            Light = Shadow * (.73f + Shell * 1.1f + .44f * Fold)
                + Evening * Exposure;
            Light.A = bStrand ? .92f : 1.f;
            if (bTangent)
            {
                Length *= .58f;
                Width = Length * Stream.FRandRange(.38f, .73f);
                Row = 2;
                Light = Evening * (.46f + .37f * Fold);
                Light.A = Rim * (1.f - (bRiver ? .36f : 1.f) * Aerial) * (1.f - .26f * MotionReduction);
            }
        }
        const float Fade = FMath::SmoothStep(0.f, bDust ? .09f : .063f, Life) * FMath::SmoothStep(0.f, .15f, 1.f - Life);
        const float ParcelScale = bSpray ? FMath::Lerp(CoreRadius, Radius, .48f) * .88f : bDust ? CoreRadius * .86f : CoreRadius;
        float Size = ParcelScale * Fade;
        if (bStrand || bSpray) Size *= 1.f - .90f * MotionReduction;
        // Keep the top of the column in the cloud deck as the circulation
        // narrows. Only the upper altitude decouples from ground radius.
        const float Height = bDust ? H : H * FMath::Lerp(1.f, 1363.f / CoreRadius,
            FMath::SmoothStep(2.5f, 8.f, H));
        const FVector Axis(.046f * H * FMath::Sin(.78f * Time - H),
            H * (-.12f + .075f * FMath::Cos(.52f * Time - .84f * H)), Height);
        FVector Center = (Axis + Orbit * Radial) * ParcelScale;
        if (bRiver && !bDust)
        {
            // The crown leans downwind at altitude. The foot remains fixed on the live contact.
            const double Top = Aerial * FMath::SmoothStep(0.f, 7.f, H);
            Center.Y -= 5900. * Top;
            Center.Z += 5100. * Top;
            Size *= 1.f + .6f * float(Top);
        }
        if (bDust)
        {
            const FVector Patch = (Ground + Center) * .01;
            const double ChannelDistance = Divide::HalfRiver - FMath::Abs(Patch.Y - Divide::Channel(Patch.X));
            const double DeckDistance = FMath::Abs(Patch.X - Divide::Fork.X) - Divide::HalfDeck;
            const float Water = bRiver ? float(FMath::SmoothStep(-2., 2., FMath::Min(ChannelDistance, DeckDistance))) : 0.f;
            const float Wet = bRiver ? .36f + .64f * Water : Pavement(Ground + Center);
            if (bRiver)
            {
                Center.Z += 480. * Water * Life * Life;
                Width *= 1.f + 1.9f * Water;
            }
            PavedContact += Wet;
            // The foot shades the inward part of the spray. A grazing ray
            // still catches droplets thrown beyond that shadow.
            const float Shade = FMath::SmoothStep(.18f, .66f, Orbit);
            const float Scattering = (.035f + .24f * Direct + .43f * Rim) * (.48f + .52f * Shade);
            const FLinearColor Soil = FLinearColor(.069f, .042f, .028f) + Evening * (.65f * Scattering);
            const FLinearColor Mist = FLinearColor(.052f, .066f, .074f) + Evening * Scattering;
            Light = (Soil * (1.f - Wet) + Mist * Wet) * (.49f + .51f * Shade);
            Light.A = FMath::Lerp(1.f, bSpray ? 1.f : .84f, Wet);
            if (bRiver)
            {
                const FLinearColor Spray(.34f, .52f, .72f, 0.f);
                Light += Spray * (Water * (.42f + .58f * Shade));
            }
            // Water forms flatter, longer streaks above the pavement.
            Length *= 1.f + Wet * .18f;
            Width *= 1.f - Wet * .23f;
        }
        // Looking down the funnel can put the upper circulation in the way.
        // Trim only the wisps crossing the sightline to the ground contact.
        if (H > .95f)
        {
            const float Clearance = float(FVector::CrossProduct(Center, View).Size()) - (.12f + .10f * Aerial) * CoreRadius;
            const float Limit = FMath::Max(0.f, Clearance) / Length;
            Size = FMath::Lerp(Size, FMath::Min(Size, Limit), FMath::SmoothStep(.95f, 1.45f, H));
        }
        const FVector Flow(-Sin, Cos, bDust ? .13 : .35);
        const float AlongView = float(Flow | Up), AcrossView = float(Flow | Right);
        // When a filament points at the viewer, its apparent heading passes
        // through a singularity. Foreshorten it before it rotates through it.
        Size *= FMath::SmoothStep(0.f, .16f, AlongView * AlongView + AcrossView * AcrossView);
        const float Roll = FMath::Atan2(AlongView, AcrossView);
        float S, C;
        FMath::SinCos(&S, &C, Roll);
        const FVector Along = (Right * C + Up * S) * (Size * Length);
        const FVector Across = (Up * C - Right * S) * (Size * Width);
        // Spray repeats every four indices. Mix high bits so the spray
        // still draws from all four atlas columns.
        const int32 Column = int32((uint32(Index) * 2654435769u) >> 30);
        Parcels.Add(FParcel{Center, Along, Across, Center | View, Row * Columns + Column, Light.ToFColor(false)});
    }
    PavedContact /= DustCount;

    // Submit in camera depth order so dust passes behind and in front of the
    // opaque core instead of drawing a ring on top of the funnel.
    Parcels.Sort([](const FParcel& A, const FParcel& B) { return A.Depth < B.Depth; });
    Vertices.Reset();
    UVs.Reset();
    Lighting.Reset();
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
        for (int32 I = 0; I < 4; ++I) Lighting.Add(P.Light);
    }
    if (Cloud->GetNumSections() == 0)
    {
        TArray<int32> Faces;
        Faces.Reserve(6 * Count);
        for (int32 I = 0; I < Vertices.Num(); I += 4)
        {
            Faces.Append({I, I + 1, I + 2, I, I + 2, I + 3});
        }
        Cloud->CreateMeshSection(0, Vertices, Faces, {}, UVs, Lighting, {}, false);
    }
    else
    {
        Cloud->UpdateMeshSection(0, Vertices, {}, UVs, Lighting, {});
    }
    AnimateChips(Radius, Time, MotionReduction);
}

// Loose surface litter is visual only. Keep it separate from the individually
// scored targets and structural debris handled by the district and Chaos.
void AStormVortex::AnimateChips(float Radius, float Time, float MotionReduction)
{
    using namespace StormCloud;
    constexpr uint32 Finishes[] = {0x422e24, 0x624333, 0x916043, 0xb7935c, 0x595958, 0x343b3c, 0x28241e};
    const bool bCreate = Cloud->GetNumSections() < 2;
    TArray<int32> Faces;
    TArray<FColor> Colors;
    if (bCreate)
    {
        Faces.Reserve(12 * DebrisCount);
        Colors.Reserve(6 * DebrisCount);
    }
    ChipPositions.Reset();
    ChipNormals.Reset();
    FRandomStream Stream(5187);
    for (int32 I = 0; I < DebrisCount; ++I)
    {
        // Use one stable mass sample for size, maximum lift and spin. Light
        // flecks rise above the heavier pieces breaking away near the ground.
        const double Mass = FMath::Square(Stream.FRand());
        const double Life = FMath::Frac(Stream.FRand() + Time * Stream.FRandRange(.27f, .46f));
        const double Fade = FMath::SmoothStep(0., .12, Life) * FMath::SmoothStep(0., .22, 1. - Life);
        const double Azimuth = Stream.FRand() * UE_DOUBLE_TWO_PI + Time * .64 + Life * (4. + Life * 2.);
        const FVector Radial(FMath::Cos(Azimuth), FMath::Sin(Azimuth), 0);
        const FVector Tangent(-Radial.Y, Radial.X, 0);
        const double Orbit = Stream.FRandRange(.46f, 1.02f) * (1. - Life * .62 + .27 * Mass * Life * Life);
        const double Height = Life * Stream.FRandRange(1.f, 2.4f) * (1. - .68 * Mass * Life);
        const FVector Center = Radius * (Orbit * Radial + Height * FVector::UpVector);
        const double Size = Fade * (I % 4 ? 1. - .94 * MotionReduction : 1.);
        const double Length = (3.5 + 39. * Mass * Mass) * Size;
        const double Width = Length * Stream.FRandRange(.13f, .44f);
        const double Spin = Stream.FRandRange(-9.f, 9.f) * (1. - .56 * Mass) * Time + I;
        const FQuat Turn((Radial + Tangent * .48 + FVector::UpVector * .36).GetSafeNormal(), Spin);
        const FVector Along = Turn.RotateVector(Tangent);
        const FVector Across = Turn.RotateVector(FVector::UpVector);
        const FVector Normal = Along ^ Across;
        const double Fold = Stream.FRandRange(-.45f, .45f);
        const FVector End = Center + Length * Along + Normal * (Length * Fold);
        const FVector TipNormal = (Normal - Fold * Along).GetSafeNormal();
        const int32 Start = ChipPositions.Num();
        ChipPositions.Add(Center - Length * Along - Width * Across);
        ChipPositions.Add(Center - (Length * Stream.FRandRange(.5f, 1.f)) * Along + Width * Across);
        ChipPositions.Add(Center - Width * Across);
        ChipPositions.Add(Center + Width * Across);
        ChipPositions.Add(End - Width * Across);
        ChipPositions.Add(End + (Width * Stream.FRandRange(-.65f, 1.f)) * Across);
        for (int32 J = 0; J < 6; ++J) ChipNormals.Add(J < 4 ? Normal : TipNormal);
        if (!bCreate) continue;

        Faces.Append({Start, Start + 1, Start + 2, Start + 2, Start + 1, Start + 3,
                      Start + 2, Start + 3, Start + 4, Start + 4, Start + 3, Start + 5});
        const uint32 RGB = Finishes[I % UE_ARRAY_COUNT(Finishes)];
        const FLinearColor Tint = FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
        for (int32 J = 0; J < 6; ++J) Colors.Add((Tint * (J < 4 ? 1.f : 1.45f)).ToFColor(false));
    }
    if (bCreate) Cloud->CreateMeshSection(1, ChipPositions, Faces, ChipNormals, {}, Colors, {}, false);
    else Cloud->UpdateMeshSection(1, ChipPositions, ChipNormals, {}, {}, {});
}
