#include "DivideCity.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "ProceduralMeshComponent.h"

ADivideCity::ADivideCity()
{
    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LastLight"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-17, -151, 0));
    Sun->SetIntensity(3.5f);
    Sun->SetLightColor(DivideView::Tint(0xabcfff));
    Sun->SetLightSourceAngle(1.65f);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetDynamicShadowDistanceMovableLight(44000.f);
    Sun->SetDynamicShadowCascades(4);

    // Diffuse sky bounce on the shaded sides of the warehouse street.
    auto* Fill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("OvercastFill"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeRotation(FRotator(-41, 36, 0));
    Fill->SetIntensity(1.85f);
    Fill->SetLightColor(DivideView::Tint(0xaecafb));
    Fill->SetCastShadows(false);
    Fill->SetSpecularScale(0.f);
    Fill->SetAtmosphereSunLight(false);

    auto* Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("BlueHour"));
    Air->SetupAttachment(RootComponent);
    Air->SetSkyLuminanceFactor(FLinearColor(.073f, .124f, .215f));
    auto* Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("RainFront"));
    Clouds->SetupAttachment(RootComponent);
    Clouds->SetLayerBottomAltitude(.52f);
    Clouds->SetLayerHeight(4.f);
    Clouds->SetViewSampleCountScale(.65f);

    auto* Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("CloudFill"));
    Sky->SetupAttachment(RootComponent);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    Sky->SetIntensity(3.4f);
    Sky->SetLightColor(DivideView::Tint(0x8cbcff));
    Sky->SetLowerHemisphereColor(FLinearColor(.018f, .027f, .04f));

    auto* Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("RiverHaze"));
    Haze->SetupAttachment(RootComponent);
    Haze->SetFogDensity(.036f);
    Haze->SetFogHeightFalloff(.13f);
    Haze->SetStartDistance(11500.f);
    Haze->SetFogInscatteringColor(FLinearColor(.052f, .094f, .154f));

    auto* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("DuskGrade"));
    Grade->SetupAttachment(RootComponent);
    Grade->bUnbound = true;
    auto& Lens = Grade->Settings;
    Lens.bOverride_AutoExposureMinBrightness = true;
    Lens.bOverride_AutoExposureMaxBrightness = true;
    Lens.bOverride_AutoExposureBias = true;
    Lens.AutoExposureMinBrightness = Lens.AutoExposureMaxBrightness = .8f;
    Lens.AutoExposureBias = .15f;
    Lens.bOverride_ScreenSpaceReflectionIntensity = true;
    Lens.ScreenSpaceReflectionIntensity = 92.f;
    Lens.bOverride_ScreenSpaceReflectionQuality = true;
    Lens.ScreenSpaceReflectionQuality = 75.f;
    Lens.bOverride_AmbientOcclusionIntensity = true;
    Lens.AmbientOcclusionIntensity = .9f;
    Lens.bOverride_BloomIntensity = true;
    Lens.BloomIntensity = .38f;
    Lens.bOverride_VignetteIntensity = true;
    Lens.VignetteIntensity = .25f;
}

void ADivideCity::BeginPlay()
{
    Super::BeginPlay();
    BuildBanks();
    BuildRoads();
    BuildBridge();
    BridgeBlocks = Blocks.Num();
    BuildSkyline();
}

void ADivideCity::Pool(FVector Position, int32 Circuit, bool bFine, int32 Block)
{
    auto* Lamp = NewObject<UPointLightComponent>(this);
    AddInstanceComponent(Lamp);
    Lamp->SetupAttachment(RootComponent);
    Lamp->SetMobility(EComponentMobility::Movable);
    Lamp->SetRelativeLocation(Position);
    Lamp->SetCastShadows(false);
    Lamp->SetUseInverseSquaredFalloff(false);
    Lamp->SetAttenuationRadius(1310.f);
    Lamp->SetLightFalloffExponent(2.6f);
    Lamp->SetLightColor(DivideView::Tint(0xffac5d));
    Lamp->SetIntensity(4.2f);
    Lamp->SetSourceRadius(35.f);
    Lamp->RegisterComponent();
    Pools.Add(FPool{Lamp, Circuit, bFine, Block});
}

void ADivideCity::Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TArray<FDivideLight>& Lights)
{
    const auto& D = Run.Damage;
    SetLayerState(D.WestPowered, D.EastPowered, bHigh);
    auto Powered = [&D](int32 Circuit) { return Circuit == 1 ? D.WestPowered : D.EastPowered; };

    // Keep the floor point readable through the full arc of an orbit. Keep
    // each visible building and its reflection in the same visibility group.
    const FVector Ground = DivideView::Contact(Run.Ground);
    const bool bOnBridge = Divide::OnBridge(Run.Ground);
    for (int32 Index = 0; Index < Blocks.Num(); ++Index)
    {
        FBlock& B = Blocks[Index];
        const bool bHide = Index < BridgeBlocks
            ? (!(bOnBridge && B.bRoadbed) && ((B.Support != INDEX_NONE && Blocks[B.Support].bHidden)
                || B.Intersects(Eye, Ground, B.bHidden ? 90. : 55.)))
            : FMath::LineBoxIntersection(B.Bounds.ExpandBy(B.bHidden ? 160. : 100.), Eye, Ground, Ground - Eye);
        if (bHide == B.bHidden) continue;
        B.bHidden = bHide;
        for (const FDividePiece& Part : B.Parts)
        {
            FTransform Pose = Part.Original;
            if (bHide) Pose.SetScale3D(FVector::ZeroVector);
            SetPiece(Part, Pose);
        }
    }
    FlushPieces();
    for (const auto& P : Pools)
    {
        const bool bOn = Powered(P.Circuit) && (!P.bFine || bHigh)
            && (P.Block == INDEX_NONE || !Blocks[P.Block].bHidden);
        if (P.Lamp->IsVisible() != bOn) P.Lamp->SetVisibility(bOn);
    }
    for (const FSource& Source : Reflections)
    {
        if (Powered(Source.Circuit) && (Source.Block == INDEX_NONE || !Blocks[Source.Block].bHidden))
            Lights.Add(Source.Light);
    }
}

void ADivideCity::BuildBanks()
{
    // The pavement runs exactly to the piecewise-linear river boundary.
    // Use one shared section to avoid gaps or a stair-stepped bank at low zoom.
    auto* Land = NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Land);
    Land->SetupAttachment(RootComponent);
    Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Land->SetCanEverAffectNavigation(false);
    Land->RegisterComponent();
    TArray<FVector> Points;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<int32> Faces;
    FDividePiece Wall;
    for (int32 Side : {-1, 1})
    {
        const int32 Circuit = Side < 0 ? 1 : 2;
        FVector Previous = FVector::ZeroVector;
        constexpr int32 Limit = 85;
        for (int32 N = -Limit; N <= Limit; ++N)
        {
            const double X = N * Divide::StationSpacing;
            const double Y = Divide::Channel(X) + Side * Divide::HalfRiver;
            const FVector Lip(X * 100., Y * 100., 298.);
            const int32 I = Points.Num();
            Points.Add(Lip);
            Points.Emplace(Lip.X, Side * 165000., Lip.Z);
            for (int32 J = I; J < I + 2; ++J)
            {
                Normals.Add(FVector::UpVector);
                UVs.Emplace(Points[J].X / 500., Points[J].Y / 500.);
            }
            if (N > -Limit)
            {
                if (Side < 0) Faces.Append({I-2, I, I-1, I, I+1, I-1});
                else Faces.Append({I-2, I-1, I, I, I-1, I+1});
                const FVector Delta = Lip - Previous;
                const FVector Mid = (Lip + Previous) * .5;
                Wall = Place(Mid - FVector(0, 0, 205), {Delta.Size()+4., 115, 410}, 0x5b6670,
                    Delta.Rotation(), 4);
                Place(Mid, {Delta.Size()+5., 141, 23}, 0x9eabb5, Delta.Rotation());
                if (FMath::Abs(Mid.X - 6000.) > 800.)
                {
                    Place(Mid + FVector(0, 0, 99), {Delta.Size()+4., 7, 8}, 0x6d737c, Delta.Rotation(), 0, 0, 0, true);
                    Place(Mid + FVector(0, 0, 50), {11, 11, 100}, 0x6d737c, {}, 0, 0, 0, true);
                    if (FMath::Abs(Mid.X) < 35000.)
                    {
                        const bool bMast = N % 3 == 0;
                        const double Height = bMast ? 917. : 135.;
                        const FVector Lamp = Mid + FVector(0, -Side * 40., Height);
                        Place(Lamp - FVector(0,0,Height*.5), {21, 21, Height}, 0x252e39);
                        Place(Lamp, {bMast ? 92. : 34., 44, 36}, 0xffb16d, {}, 0, 5.f, Circuit);
                        Reflections.Add(FSource{{Lamp, FLinearColor(2.5f, 1.05f, .22f), bMast ? 490.f : 170.f}, Circuit});
                        if (bMast) Pool(Lamp - FVector(0,0,333), Circuit, true);
                    }
                }
            }
            Previous = Lip;
        }
    }
    Land->CreateMeshSection(0, Points, Faces, Normals, UVs, {}, {}, false);
    Land->SetMaterial(0, Wall.Batch->GetMaterial(0));
}
