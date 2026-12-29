#include "DivideRiver.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "ProceduralMeshComponent.h"
#include "RHI.h"
#include "SceneInterface.h"
#include "TextureResource.h"

namespace DivideWater
{
    constexpr int32 Width = 512;
    constexpr int32 Height = 128;
    constexpr double Extent = 850.;
    constexpr double Bottom = 57.;
    constexpr double Span = 160.;

    // Allocate the most texels to the playable part of the channel. The same
    // rational mapping appears in the river material, after ripple distortion.
    double Column(double X)
    {
        return Width * (.5 + .75 * X / (FMath::Abs(X) + 425.));
    }

    double WorldX(int32 I)
    {
        const double U = ((I + .5) / Width - .5) / .75;
        return 425. * U / (1. - FMath::Abs(U));
    }

    void Stamp(TArray<FColor>& Image, const FVector& Eye, FVector2D Hit, const FDivideLight& Lamp, bool bHigh)
    {
        Hit *= .01;
        FVector2D View = (FVector2D(Eye.X, Eye.Y) * .01 - Hit).GetSafeNormal();
        if (View.IsZero()) View = FVector2D(1., 0.);
        const double Short = FMath::Clamp(Lamp.Width * .008, 1.35, 6.);
        const double Long = Short * (bHigh ? 3.8 : 3.2) + FMath::Min(11., Lamp.Position.Z * .0017);
        const double RX = (Short + Long * FMath::Abs(View.X)) * 1.6;
        const double RY = (Short + Long * FMath::Abs(View.Y)) * 1.6;
        const int32 Left = FMath::Clamp(FMath::FloorToInt(Column(Hit.X - RX)), 0, Width - 1);
        const int32 Right = FMath::Clamp(FMath::CeilToInt(Column(Hit.X + RX)), 0, Width);
        const int32 Low = FMath::Clamp(FMath::FloorToInt((Hit.Y - RY - Bottom) * Height / Span), 0, Height - 1);
        const int32 High = FMath::Clamp(FMath::CeilToInt((Hit.Y + RY - Bottom) * Height / Span), 0, Height);
        const FLinearColor Energy = Lamp.Color * 94.f;
        for (int32 X = Left; X < Right; ++X)
        {
            const double DX = WorldX(X) - Hit.X;
            for (int32 Y = Low; Y < High; ++Y)
            {
                const double DY = Bottom + (Y + .5) * Span / Height - Hit.Y;
                const double Along = (DX * View.X + DY * View.Y) / Long;
                const double Across = (DY * View.X - DX * View.Y) / Short;
                const double R2 = Along * Along + Across * Across;
                if (R2 > 2.56) continue;
                const float Weight = FMath::Square(1.f - float(R2) / 2.56f) / (1.f + 2.f * float(R2));
                FColor& Pixel = Image[Y * Width + X];
                const auto Add = [Weight](uint8 Base, float Value)
                {
                    return uint8(FMath::Clamp(Base + FMath::RoundToInt(Value * Weight), 0, 255));
                };
                Pixel.R = Add(Pixel.R, Energy.R);
                Pixel.G = Add(Pixel.G, Energy.G);
                Pixel.B = Add(Pixel.B, Energy.B);
            }
        }
    }
}

// Texture uploads can outlive both the calling frame and the district itself.
// Share storage with the renderer and reuse it only after the RHI releases it.
struct FDivideUpload
{
    TArray<FColor> Pixels;
    FUpdateTextureRegion2D Region{0, 0, 0, 0, DivideWater::Width, DivideWater::Height};

    FDivideUpload() { Pixels.SetNumZeroed(DivideWater::Width * DivideWater::Height); }
};

ADivideRiver::ADivideRiver()
{
    PrimaryActorTick.bCanEverTick = false;
    Water = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Channel"));
    SetRootComponent(Water);
    Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Water->SetGenerateOverlapEvents(false);
    Water->SetCanEverAffectNavigation(false);
    Water->SetCastShadow(false);
}

void ADivideRiver::BeginPlay()
{
    Super::BeginPlay();
    using namespace DivideWater;
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_DivideRiver.M_DivideRiver"));
    if (!Base) return;
    Finish = UMaterialInstanceDynamic::Create(Base, this);
    for (int32 I = 0; I < 3; ++I) Uploads.Add(MakeShared<FDivideUpload, ESPMode::ThreadSafe>());
    const TConstArrayView64<uint8> Empty(reinterpret_cast<const uint8*>(Uploads[0]->Pixels.GetData()),
        Width * Height * sizeof(FColor));
    Radiance = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None, Empty);
    if (!Radiance) return;
    Radiance->SRGB = false;
    Radiance->NeverStream = true;
    Radiance->Filter = TF_Bilinear;
    Radiance->AddressX = Radiance->AddressY = TA_Clamp;
    Radiance->UpdateResource();
    Finish->SetTextureParameterValue(TEXT("Radiance"), Radiance);
    Water->SetMaterial(0, Finish);

    TArray<FVector> Vertices;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    for (double X = -Extent; X <= Extent; X += Divide::StationSpacing)
    {
        const double Y = Divide::Channel(X);
        const int32 I = Vertices.Num();
        Vertices.Emplace(X * 100., (Y - Divide::HalfRiver) * 100., 0.);
        Vertices.Emplace(X * 100., (Y + Divide::HalfRiver) * 100., 0.);
        UV.Emplace((X + Extent) / (2. * Extent), 0.);
        UV.Emplace((X + Extent) / (2. * Extent), 1.);
        if (I) Indices.Append({I - 2, I - 1, I, I, I - 1, I + 1});
    }
    Water->CreateMeshSection(0, Vertices, Indices, {}, UV, {}, {}, false);
}

bool ADivideRiver::Project(const FVector& Eye, const FVector& Source, FVector2D& Hit)
{
    if (Eye.Z <= 0. || Source.Z <= 0.) return false;
    const double T = Eye.Z / (Eye.Z + Source.Z);
    Hit = FVector2D(FMath::Lerp(Eye.X, Source.X, T), FMath::Lerp(Eye.Y, Source.Y, T));
    return FMath::Abs(Hit.X) < DivideWater::Extent * 100. && Divide::OverWater({Hit.X * .01, Hit.Y * .01});
}

void ADivideRiver::Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TConstArrayView<FDivideLight> Lights)
{
    if (!Finish || !Radiance || !Radiance->GetResource() || !Radiance->GetResource()->GetTexture2DResource() ||
        Radiance->IsCurrentlyVirtualTextured() || Radiance->IsStreamable()) return;
    if (LastTick == Run.Tick && LastEye == Eye && bLastHigh == bHigh) return;
    auto* Slot = Uploads.FindByPredicate([](const auto& Item) { return Item.IsUnique(); });
    if (!Slot) return;
    const auto Buffer = *Slot;
    LastEye = Eye;
    LastTick = Run.Tick;
    bLastHigh = bHigh;
    LightCount = 0;
    FMemory::Memzero(Buffer->Pixels.GetData(), Buffer->Pixels.Num() * sizeof(FColor));
    for (const auto& Light : Lights)
    {
        FVector2D Hit;
        if (FMath::Max3(Light.Color.R, Light.Color.G, Light.Color.B) <= 0.f ||
            !Project(Eye, Light.Position, Hit)) continue;
        DivideWater::Stamp(Buffer->Pixels, Eye, Hit, Light, bHigh);
        ++LightCount;
    }
    Radiance->UpdateTextureRegions(0, 1, &Buffer->Region, DivideWater::Width * sizeof(FColor), sizeof(FColor),
        reinterpret_cast<uint8*>(Buffer->Pixels.GetData()), [Buffer](uint8*, const FUpdateTextureRegion2D*) {});
    const float Strength = 1.f - FMath::SmoothStep(0.f, 850.f, float(DivideView::Contact(Run.Ground).Z));
    Finish->SetVectorParameterValue(TEXT("Vortex"),
        FLinearColor(float(Run.Ground.X), float(Run.Ground.Y), float(Run.Radius())));
    Finish->SetVectorParameterValue(TEXT("Weather"),
        FLinearColor(float(Run.Tick * Divide::Dt), bHigh ? 1.f : 0.f, Strength));
}

bool ADivideRiver::IsReady() const
{
    if (LastTick == INDEX_NONE || !Finish || !Water->GetNumSections() || !Radiance || !Radiance->GetResource() ||
        !GetWorld() || !GetWorld()->Scene || Finish->K2_GetTextureParameterValue(TEXT("Radiance")) != Radiance.Get())
        return false;
    const auto* Resource = Finish->GetMaterialResource(GetWorld()->Scene->GetShaderPlatform());
    return Resource && Resource->HasValidGameThreadShaderMap();
}
