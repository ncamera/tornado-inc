#include "StormStreet.h"
#include "StormDressing.h"
#include "StormRescueTypes.h"
#include "StormWorkshop.h"
#include "StormDebris.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace Street
{
    constexpr int32 Box = 0, Drum = 1, Ball = 2, Cone = 3;
    constexpr uint32 Iron = 0x3d4649, Glass = 0x293d47, Bone = 0xd5ceb7, Wood = 0x76533d;
    constexpr uint32 Tin = 0x808c90, Rust = 0x984133, Asphalt = 0x42484d, Orange = 0xff7118;
    const FVector Supports[] = {{14400, 2200, 0}, {16920, 2200, 0}, {19000, 2200, 0}};

    FLinearColor Pigment(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB), 255));
    }
}

AStormStreet::AStormStreet()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Town")));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Shapes = {Cube.Object, Cylinder.Object, Sphere.Object, Cone.Object};
    Surface = Paint.Object;

    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("EveningSun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-13, -151, 0));
    Sun->SetIntensity(15.5f);
    Sun->SetLightColor(Street::Pigment(0xffdaa9));
    Sun->SetLightSourceAngle(1.35f);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetDynamicShadowDistanceMovableLight(26000.f);
    Sun->SetDynamicShadowCascades(4);

    auto* Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Horizon"));
    Air->SetupAttachment(RootComponent);
    Air->SetSkyLuminanceFactor(FLinearColor(0.41f, 0.52f, 0.63f));
    auto* Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("ShelfCloud"));
    Clouds->SetupAttachment(RootComponent);
    Clouds->SetLayerBottomAltitude(0.45f);
    Clouds->SetLayerHeight(5.f);
    Clouds->SetViewSampleCountScale(0.8f);

    auto* Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyFill"));
    Sky->SetupAttachment(RootComponent);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    Sky->SetIntensity(2.5f);
    Sky->SetLightColor(Street::Pigment(0xc2dcff));
    Sky->SetLowerHemisphereColor(FLinearColor(0.09f, 0.085f, 0.08f));

    auto* Mist = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("RainHaze"));
    Mist->SetupAttachment(RootComponent);
    Mist->SetFogDensity(0.032f);
    Mist->SetFogHeightFalloff(0.13f);
    Mist->SetStartDistance(4100.f);
    Mist->SetFogInscatteringColor(FLinearColor(0.17f, 0.20f, 0.23f));

    auto* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("StormExposure"));
    Grade->SetupAttachment(RootComponent);
    Grade->bUnbound = true;
    auto& Lens = Grade->Settings;
    Lens.bOverride_AutoExposureMinBrightness = true;
    Lens.bOverride_AutoExposureMaxBrightness = true;
    Lens.bOverride_AutoExposureBias = true;
    Lens.AutoExposureMinBrightness = Lens.AutoExposureMaxBrightness = 0.8f;
    Lens.AutoExposureBias = 0.5f;
    Lens.bOverride_ScreenSpaceReflectionIntensity = true;
    Lens.ScreenSpaceReflectionIntensity = 90.f;
    Lens.bOverride_ScreenSpaceReflectionQuality = true;
    Lens.ScreenSpaceReflectionQuality = 75.f;
    Lens.bOverride_AmbientOcclusionIntensity = true;
    Lens.AmbientOcclusionIntensity = 0.94f;
    Lens.bOverride_AmbientOcclusionRadius = true;
    Lens.AmbientOcclusionRadius = 95.f;
    Lens.bOverride_BloomIntensity = true;
    Lens.BloomIntensity = .28f;
    Lens.bOverride_ColorSaturation = true;
    Lens.ColorSaturation = FVector4(1., .98, .98, .86);
    Lens.bOverride_ColorContrast = true;
    Lens.ColorContrast = FVector4(1., 1., 1., 1.05);
    Lens.bOverride_VignetteIntensity = true;
    Lens.VignetteIntensity = .28f;
}

void AStormStreet::Place(FVector Center, FVector Size, uint32 Color, FRotator Rotation,
                        int32 Shape, TArray<FPiece>* Pieces, bool bBreakable)
{
    // Keep frequently updated debris separate from the stationary scenery.
    const bool bPavement = Color == Street::Asphalt ||
        ((Color == Street::Bone || Color == 0xffc139) && Size.Z <= 2. && Center.Z <= 1.);
    const uint32 Key = Color | (uint32(Shape) << 24) | (uint32(bBreakable) << 28) | (uint32(bPavement) << 29);
    auto*& Batch = Batches.FindOrAdd(Key);
    if (!Batch)
    {
        Batch = NewObject<UInstancedStaticMeshComponent>(this);
        AddInstanceComponent(Batch);
        Batch->SetupAttachment(RootComponent);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetStaticMesh(Shapes[Shape]);
        UMaterialInterface* Finish = Surface;
        if (bPavement) Finish = AsphaltMaterial;
        else if (Color == Street::Wood) Finish = TimberMaterial;
        else if (Color == Street::Tin || Color == Street::Iron || Color == Street::Rust ||
            Color == Street::Glass || Color == Street::Orange) Finish = SteelMaterial;
        auto* Material = UMaterialInstanceDynamic::Create(Finish ? Finish : Surface.Get(), this);
        Material->SetVectorParameterValue(TEXT("Color"), Street::Pigment(Color));
        Batch->SetMaterial(0, Material);
        Batch->RegisterComponent();
    }
    const FTransform Pose(Rotation, Center, Size / 100.0);
    const int32 Index = Batch->AddInstance(Pose);
    if (Pieces)
    {
        Pieces->Add(FPiece{Batch, Index, Pose});
    }
}

bool AStormStreet::HasStormMaterials() const
{
    return AsphaltMaterial && TimberMaterial && SteelMaterial && Dressing->HasVegetation();
}

void AStormStreet::BeginPlay()
{
    Super::BeginPlay();
    AsphaltMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Asphalt.M_Asphalt"));
    TimberMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Timber.M_Timber"));
    SteelMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Steel.M_Steel"));
    Dressing = GetWorld()->SpawnActor<AStormDressing>();
    BuildRoads();
    BuildOutskirts();

    const uint32 Facades[] = {0xb39676, 0xaa654a, 0x768678, 0x966351, 0xc7bfaa, 0x667077};
    for (int32 Side : {-1, 1})
    {
        for (int32 Row : {-1, 1})
        {
            const double Y = Side * 2130.;
            BuildShop(Row * 1890., Y, 1740., 810., Facades[Random.RandRange(0, 5)], false);
            BuildShop(Row * 3780., Y, 1840., 540., Facades[Random.RandRange(0, 5)], Row < 0 && Side > 0);
            BuildShop(Row * 5640., Y, 1630., 470., Facades[Random.RandRange(0, 5)], false);
        }
    }

    for (int32 X : {-4500, -3100, -1700, -450, 900, 2150, 3700, 5300, 7000})
    {
        const bool bDrum = X % 3 == 0;
        BuildTarget(X, bDrum ? 300 : -380, bDrum);
    }
    for (int32 Side : {-1, 1})
    {
        for (int32 Y : {1400, 2650, 3900, 5200})
        {
            BuildTarget(0, Side * Y, Y == 2650 || Y == 5200);
        }
        for (int32 X : {-7350, -5650, -3900, -2100, 2100, 3900, 5650, 7350})
        {
            BuildTarget(X, Side * 4210, X % 3 != 0);
        }
        for (int32 X : {-7350, 7350})
        {
            BuildTarget(X, Side * 2140, false);
        }
    }
    ConfigureDistrict(false, false);
}

UBoxComponent* AStormStreet::Obstacle(FVector Position, FVector Size, bool bFloor)
{
    // Collision belongs to the town, never to a temporarily hidden render batch.
    UBoxComponent* Body = NewObject<UBoxComponent>(this);
    AddInstanceComponent(Body);
    Body->SetupAttachment(RootComponent);
    Body->SetRelativeLocation(Position);
    Body->InitBoxExtent(Size * .5);
    Body->SetCanEverAffectNavigation(false);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    Body->SetCollisionObjectType(ECC_WorldStatic);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
    Body->ComponentTags.Add(bFloor ? TEXT("StormFloor") : TEXT("StormWall"));
    Body->RegisterComponent();
    return Body;
}

void AStormStreet::UpdateObstacles(FBlock& Block)
{
    // Remove the standing envelope as the frame falls. Re-enable on retry.
    const bool bCollapsed = Block.Stage == 2;
    if (bCollapsed == Block.bCollapsedProxy) return;
    Block.bCollapsedProxy = bCollapsed;
    for (UBoxComponent* Body : Block.Obstacles)
        Body->SetCollisionEnabled(bCollapsed ? ECollisionEnabled::NoCollision : ECollisionEnabled::PhysicsOnly);
}

void AStormStreet::BuildRoads()
{
    using namespace Street;
    Obstacle({0, 0, -68}, {400000, 400000, 100}, true);
    Place({0, 0, -218}, {400000, 400000, 400}, 0x635f48);
    for (int32 X : {-7350, 0, 7350})
    {
        Place({double(X), 0, -10}, {1590, 39000, 18}, Asphalt);
        Obstacle({double(X), 0, -25}, {1590, 39000, 48}, true);
        for (int32 I = -30; I <= 30; ++I)
        {
            if (FMath::Abs(I) <= 1 || FMath::Abs(FMath::Abs(I) - 7) <= 1) continue;
            Place({double(X), I * 600., 0}, {18, 282, 2}, Bone);
            for (int32 Side : {-1, 1})
                Place({X + Side * 709., I * 600., 0}, {16, 599, 2}, Bone);
        }
    }
    for (int32 Row : {-1, 0, 1})
    {
        const double Y = Row * 4210.;
        Place({0, Y, -9}, {63500, 1610, 18}, Asphalt);
        Obstacle({0, Y, -22}, {63500, 1610, 44}, true);
        for (int32 Side : {-1, 1})
        {
            for (int32 Span : {-1, 1})
            {
                // Continue both stripes beyond the junction to guide aerial route planning.
                Place({Span * 20000., Y + Side * 702., 1}, {23500, 17, 2}, Bone);
                Place({Span * 20000., Y + Side * 18., 1}, {23500, 14, 2}, Row ? Bone : 0xffc139);
                const double X = Span * 3675.;
                Place({X, Y + Side * 702., 1}, {5500, 17, 2}, Bone);
                Place({X, Y + Side * 18., 1}, {5500, 14, 2}, Row == 0 ? 0xffc139 : Bone);
                Place({X, Y + Side * 895., -2}, {5740, 190, 34}, 0xa9a394);
                Place({X, Y + Side * 797., 4}, {5740, 24, 29}, Bone);
                Obstacle({X, Y + Side * 887., -2}, {5740, 206, 34}, true);
                if (Row == 0)
                {
                    for (int32 Stripe = 0; Stripe < 6; ++Stripe)
                        Place({Span * 838., Side * (76. + Stripe * 118.), 1}, {150, 57, 2}, Bone);
                }
            }
        }
    }
    // Utility lines sag between the crossarms.
    for (int32 Side : {-1, 1})
    {
        const double Y = Side * 963.;
        for (int32 I = -4; I <= 4; ++I)
        {
            const double X = I * 2500. + 1100.;
            // Pad for the near plane when the camera passes right beside a crossarm.
            FBlock& Pole = Blocks.AddDefaulted_GetRef();
            Pole.Bounds = FBox(FVector(X - 12, Y - 94, -4), FVector(X + 12, Y + 94, 1036)).ExpandBy(60.);
            Place({X, Y, 516}, {24, 24, 1040}, Wood, {}, Drum, &Pole.Pieces);
            Obstacle({X, Y, 516}, {22, 22, 1040}, false);
            Place({X, Y, 975}, {14, 188, 17}, Wood, {}, Box, &Pole.Pieces);
            for (int32 Wire : {-1, 1})
                Place({X, Y + Wire * 73., 996}, {14, 14, 32}, Glass, {}, Drum, &Pole.Pieces);

            if (I == 4) continue;
            FBlock& Span = Blocks.AddDefaulted_GetRef();
            Span.Bounds = FBox(FVector(X, Y - 75, 933), FVector(X + 2500, Y + 75, 1012)).ExpandBy(60.);
            for (int32 Wire : {-1, 1})
            {
                FVector Last(X, Y + Wire * 73., 1010);
                for (int32 J = 1; J <= 6; ++J)
                {
                    const double T = J / 6.;
                    const FVector Next(X + 2500 * T, Last.Y, 1010. - 300. * T * (1. - T));
                    Place((Next + Last) * .5, {(Next - Last).Size(), 3, 3}, Iron, (Next - Last).Rotation(), Box, &Span.Pieces);
                    Last = Next;
                }
            }
        }
    }
}

void AStormStreet::BuildShop(double X, double Y, double Width, double Height, uint32 Color, bool bWorkshop)
{
    using namespace Street;
    FBlock& Block = Blocks.AddDefaulted_GetRef();
    const double Side = Y > 0. ? 1. : -1.;
    Block.Eave = {X, Side * 1230., 0};
    Block.ShopHeight = Height;
    const FVector Half(Width * .5 + 60., 1130., Height + 320.);
    Block.Bounds = FBox(FVector(X, Y, 0.) - Half, FVector(X, Y, 0.) + Half);
    if (bWorkshop)
    {
        Block.bWorkshop = true;
        Obstacle({X, Y, -10}, {1850, 1812, 26}, true);
        for (int32 S : {-1, 1})
        {
            Block.Obstacles.Add(Obstacle({X + S * 912., Y, 254}, {16, 1800, 508}, false));
            Block.Obstacles.Add(Obstacle({X, Y + S * 892., 254}, {1808, 16, 508}, false));
        }
        for (UBoxComponent* Wall : Block.Obstacles) Wall->ComponentTags.Add(TEXT("StormShop"));
        Workshop = GetWorld()->SpawnActor<AStormWorkshop>(FVector(X, Y, 0), FRotator::ZeroRotator);
        return;
    }
    Block.Obstacles.Add(Obstacle({X, Y, Height * .5}, {Width, 1800, Height}, false));
    Block.Obstacles.Last()->ComponentTags.Add(TEXT("StormShop"));
    auto Part = [&](double DX, double DY, double Z, FVector Dimensions, uint32 Finish, double Slope = 0.)
    {
        Place({X + DX, Y + Side * DY, Z}, Dimensions, Finish,
              FRotator(0, 0, Side * Slope), Box, &Block.Pieces);
    };
    Part(0, 0, Height * .5 - 9, {Width, 1800, Height + 18}, Color);
    Part(0, 0, 26, {Width + 12., 1810, 54}, Iron);
    {
        Part(0, 0, Height, {Width + 35., 1835, 38}, Bone);
        Part(0, 0, Height + 22., {Width - 56., 1740, 10}, Iron);
        Part(Width * .26, 260, Height + 86., {270, 245, 120}, Tin);
        Part(Width * .26, 260, Height + 147., {209, 180, 6}, Iron);
        Part(0, -915, 186, {Width - 115., 36, 275}, Glass);
        for (int32 J = -3; J <= 3; ++J)
        {
            const double DX = J * Width * .135;
            Part(DX, -943, 175, {16, 25, 350}, Bone);
            if (Height > 650.)
            {
                Part(DX, -908, 565, {139, 20, 218}, Bone);
                Part(DX, -923, 565, {119, 17, 194}, Glass);
                Part(DX, -934, 584, {122, 6, 8}, Bone);
            }
        }
        Part(0, -937, 137, {149, 32, 270}, Wood);
        Part(0, -957, 155, {119, 14, 185}, Glass);
        const uint32 Canvas = Height > 650. ? (X > 0 ? 0x38554d : Rust) : (Y > 0 ? 0x4b5562 : 0x90552c);
        const double Span = Width - 70.;
        Part(0, -1003, 343, {Span, 214, 21}, Canvas, -12.);
        Part(0, -1104, 305, {Span, 12, 40}, Canvas);
        for (int32 Rib = -5; Rib <= 5; ++Rib)
        {
            const double DX = Rib * Span / 11.;
            Part(DX, -1003, 355, {Height > 650. ? 9. : 54., 214, 3}, Bone, -12.);
            Part(DX, -1111, 305, {Height > 650. ? 9. : 54., 3, 40}, Bone);
        }
        for (int32 S : {-1, 1})
        {
            Part(S * (Width * .5 - 34.), -919, Height * .5, {39, 52, Height}, Bone);
            Part(S * (Width * .5 - 54.), -951, Height * .5, {12, 12, Height}, Iron);
            Part(S * Width * .28, -939, 261, {Width * .39, 16, 9}, Bone);
            Part(S * Width * .28, -936, 46, {Width * .39, 56, 12}, Bone);
        }
        Part(0, -943, 385, {Width - 25., 98, 19}, Bone);
    }
    Block.StrapStart = Block.Pieces.Num();
    for (int32 S : {-1, 1})
    {
        const double DX = S * Width * .43;
        Part(DX, -963, Height * .5, {47, 19, Height}, Iron);
        Part(DX, -965, Height - 72., {62, 23, 86}, 0xffbf35);
        Part(DX, -485, Height + 40, {47, 1010, 16}, Iron);
    }
}

void AStormStreet::BuildOutskirts()
{
    using namespace Street;
    // Raised grain bins, gantries and a central concrete elevator anchor the horizon.
    for (int32 Row : {-1, 1})
    {
        for (int32 I = 0; I < 4; ++I)
        {
            const double X = 14400. + I * 1260.;
            const double Y = Row * 3190.;
            FBlock& Bin = Blocks.AddDefaulted_GetRef();
            Bin.Bounds = FBox(FVector(X-680, Y-680, -20), FVector(X+680, Y+680, 3550));
            Bin.Support = Row < 0 ? 3 : I / 2 + 1;
            Place({X, Y, 1490}, {1190, 1190, 3000}, Bone, {}, Drum, &Bin.Pieces);
            Place({X, Y, 3230}, {1220, 1220, 485}, Tin, {}, Cone, &Bin.Pieces);
            for (int32 Ring = 1; Ring <= 8; ++Ring)
                Place({X, Y, Ring * 365.}, {1202, 1202, 20}, Tin, {}, Drum, &Bin.Pieces);
        }
        const double Y = Row * 3190.;
        FBlock& Gantry = Blocks.AddDefaulted_GetRef();
        Gantry.Bounds = FBox(FVector(13450, Y-180, 3380), FVector(19150, Y+180, 3720));
        Gantry.Support = Row < 0 ? 3 : 1;
        Place({16300, Y, 3550}, {5520, 178, 172}, Iron, {}, Box, &Gantry.Pieces);
        FBlock& Elevator = Blocks.AddDefaulted_GetRef();
        Elevator.Bounds = FBox(FVector(18330, Y-1050, -60), FVector(19670, Y+1050, 4100));
        Elevator.Support = 3;
        Place({19000, Y, 1950}, {1020, 1750, 3920}, 0xb7b6a8, {}, Box, &Elevator.Pieces);
        Place({19000, Y, 3900}, {1140, 1940, 220}, Tin, {}, Box, &Elevator.Pieces);
    }
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector Base = Supports[I];
        FBlock& Frame = Blocks.AddDefaulted_GetRef();
        Frame.Support = I + 1;
        Frame.bSupportsOnly = true;
        Frame.Bounds = FBox(Base - FVector(320, 135, 60), Base + FVector(320, 135, 1360));
        for (int32 S : {-1, 1})
        {
            Place(Base + FVector(S * 202., 0, 620), {94, 116, 1240}, Orange, {}, Box, &Frame.Pieces);
            Place(Base + FVector(0, 0, 632), {1070, 48, 51}, Iron, FRotator(S * 68., 0, 0), Box, &Frame.Pieces);
        }
        for (int32 J = 0; J < 3; ++J)
            Place(Base + FVector(0, 0, 65 + J * 580), {512, 148, 120}, Bone, {}, Box, &Frame.Pieces);
    }

    FBlock& Tower = Blocks.AddDefaulted_GetRef();
    Tower.Bounds = FBox(FVector(8420, -7180, -30), FVector(9980, -5620, 4000));
    for (int32 I = 0; I < 4; ++I)
    {
        const double A = I * UE_DOUBLE_HALF_PI;
        Place({9200 + 485 * FMath::Cos(A), -6400 + 485 * FMath::Sin(A), 1580},
              {60, 60, 3200}, Iron, {}, Drum, &Tower.Pieces);
    }
    Place({9200, -6400, 3130}, {1490, 1490, 956}, Bone, {}, Drum, &Tower.Pieces);
    Place({9200, -6400, 3250}, {1510, 1510, 164}, Rust, {}, Drum, &Tower.Pieces);
    Place({9200, -6400, 3790}, {1530, 1530, 395}, Iron, {}, Cone, &Tower.Pieces);

    for (int32 Side : {-1, 1})
    {
        for (int32 I = -10; I <= 10; ++I)
        {
            const double X = I * 2600.;
            if (I != 0 && FMath::Abs(I) != 3)
            {
                const double Height = Random.FRandRange(320.f, 810.f);
                Place({X, Side * 9300., Height * .5 - 15.}, {2030, 1620, Height}, I % 2 ? Wood : Bone);
                Place({X, Side * 9300., Height}, {2110, 1700, 46}, Iron);
            }
        }
        for (int32 I = -20; I <= 20; ++I)
        {
            Place({I * 1730., Side * 22000., -12}, {1710, 20000, 9}, I % 2 ? 0xb09753 : 0x8e7d47);
        }
    }
}

void AStormStreet::BuildTarget(double X, double Y, bool bBarrel)
{
    using namespace Street;
    FTarget& Target = Targets.AddDefaulted_GetRef();
    Target.Center = FVector(X, Y, 0);
    auto Part = [&](double DX, double DY, double Z, FVector Size, uint32 Tint, int32 Shape)
    {
        Place({X + DX, Y + DY, Z}, Size, Tint, FRotator::ZeroRotator, Shape, &Target.Pieces, true);
        // Drums and barrier feet are steel. The painted rails and posts are wood.
        Target.Pieces.Last().ImpactCue = bBarrel || Tint == Iron ? EStormCue::MetalImpact : EStormCue::WoodImpact;
    };
    if (bBarrel)
    {
        Part(0, 0, 8, {130, 130, 14}, Iron, Drum);
        for (int32 I = 0; I < 5; ++I)
            Part(0, 0, 29. + 28. * I, {105, 105, 28}, I % 2 ? 0xfff4dc : Orange, Drum);
    }
    else
    {
        for (int32 Side : {-1, 1})
        {
            Part(0, Side * 91., 8, {92, 26, 16}, Iron, Box);
            Part(0, Side * 91., 86, {14, 17, 153}, Wood, Box);
        }
        for (int32 J = -2; J <= 2; ++J)
        {
            Part(-13, J * 48., 123, {12, 48, 65}, J % 2 ? 0xfff4dc : Orange, Box);
        }
        Part(-13, 0, 61, {12, 240, 28}, Orange, Box);
    }
}

void AStormStreet::BreakTarget(FTarget& Target, const FVector& Ground, float Power)
{
    Target.bBroken = true;
    ++BrokenCount;
    StepEvents.Add({EStormCue::Prop, Target.Center, Power});
    const FVector Inward = (Ground - Target.Center).GetSafeNormal2D();
    const FVector Tangent(Inward.Y, -Inward.X, 0);
    for (const FPiece& Piece : Target.Pieces)
    {
        const FVector V = Inward * Random.FRandRange(510, 1050) + Tangent * Random.FRandRange(600, 1370)
                        + FVector::UpVector * Random.FRandRange(540, 1170);
        Shards.Add(FShard{Piece, Piece.Original, V * FMath::Sqrt(Power), Random.VRand(), static_cast<float>(Random.FRandRange(3., 12.))});
    }
}

void AStormStreet::Chatter(float Stress, float Excess, float& Next, const FVector& Location)
{
    if (Excess <= 0.f || Stress < .45f || DistrictTime < Next) return;
    StepEvents.Add({EStormCue::Strain, Location, Stress});
    Next = DistrictTime + .28f;
}

void AStormStreet::Contact(EStormCue Cue, const FVector& Location, float Speed)
{
    // Group a small cluster of same-material contacts, even across substeps.
    // Keep the strongest contact in this step and retain separate left/right hits.
    constexpr double ClusterRadius = 300.;
    const float Strength = FMath::Clamp(Speed / 1200.f, 0.f, 1.f);
    for (FStormEvent& Event : StepEvents)
    {
        if (Event.Cue != Cue || FVector::DistSquared2D(Event.Location, Location) > ClusterRadius * ClusterRadius) continue;
        if (Strength > Event.Strength) Event = {Cue, Location, Strength};
        return;
    }
    for (const FRecentContact& Previous : RecentContacts)
    {
        if (Previous.Cue == Cue && DistrictTime - Previous.Time < .06f &&
            FVector::DistSquared2D(Previous.Location, Location) <= ClusterRadius * ClusterRadius) return;
    }

    // The 37 props and 13 active structures can each transition only once per
    // step. Limit the debris tail after all of those have had a chance to emit.
    if (StepEvents.Num() >= 64) return;
    StepEvents.Add({Cue, Location, Strength});
    if (RecentContacts.Num() == 16) RecentContacts.RemoveAt(0, 1, EAllowShrinking::No);
    RecentContacts.Add({Cue, Location, DistrictTime});
}

void AStormStreet::Step(float Dt, const FVector& Ground, float Radius, float Power)
{
    StepEvents.Reset();
    if (Dt <= 0 || Radius <= 0) return;
    DistrictTime += Dt;
    if (bInCrossing) StepStructures(Dt, Ground, Radius, Power);
    for (FTarget& Target : Targets)
    {
        if (Target.bBroken) continue;
        const double Distance = FVector::Dist2D(Target.Center, Ground);
        const float Load = Power * FMath::Clamp(1.f - float(Distance / Radius), 0.f, 1.f);
        Target.Stress = FMath::Max(0.f, Target.Stress + Dt * (Load - .08f));
        if (Target.Stress >= .075f && Power > 0.f)
            BreakTarget(Target, Ground, Power);
    }

    ContactBuffer.Reset();
    Workshop->GetDebris()->Drain(ContactBuffer);
    for (const auto& Hit : ContactBuffer) Contact(Hit.Cue, Hit.Location, Hit.Strength * 1200.f);
    TSet<UInstancedStaticMeshComponent*> Changed;
    for (int32 I = Shards.Num() - 1; I >= 0; --I)
    {
        FShard& Shard = Shards[I];
        Shard.Age += Dt;
        FVector P = Shard.Pose.GetLocation();
        const FVector Offset = Ground - P;
        const FVector Inward = Offset.GetSafeNormal2D();
        const FVector Tangent(Inward.Y, -Inward.X, 0);
        const double Flow = FMath::Max(0., 1. - Offset.Size2D() / (Radius * 1.6))
                          * FMath::Max(0., 1. - Shard.Age / 1.85) * Power;
        const FVector Wind = (1700 * Inward + 1530 * Tangent + FVector(0, 0, 1550)) * Flow;
        Shard.Velocity += (Wind - FVector(0, 0, 980) - Shard.Velocity * .36) * Dt;
        P += Shard.Velocity * Dt;
        Shard.Pose.SetRotation((FQuat(Shard.Axis, Shard.Spin * Dt) * Shard.Pose.GetRotation()).GetNormalized());
        const double Floor = Shard.Pose.GetScale3D().GetMin() * 50. + 2.;
        const bool bLanded = P.Z <= Floor && Shard.Velocity.Z < 0;
        if (bLanded)
        {
            P.Z = Floor;
            Contact(Shard.Piece.ImpactCue, P, float(-Shard.Velocity.Z));
            const FVector Size = Shard.Pose.GetScale3D();
            const FRotator Rest(Size.X < Size.Z ? 90. : 0., Shard.Pose.Rotator().Yaw, 0.);
            Shard.Pose.SetRotation(Rest.Quaternion());
        }
        Shard.Pose.SetLocation(P);
        Shard.Piece.Mesh->UpdateInstanceTransform(Shard.Piece.Index, Shard.Pose, false, false, true);
        Changed.Add(Shard.Piece.Mesh);
        if (bLanded) Shards.RemoveAtSwap(I);
    }
    for (auto* Mesh : Changed) Mesh->MarkRenderStateDirty();
}

void AStormStreet::ResetStreet()
{
    Shards.Reset();
    BrokenCount = 0;
    Random.Initialize(1337);
    for (FTarget& Target : Targets)
    {
        Target.Stress = 0;
        if (!Target.bBroken) continue;
        Target.bBroken = false;
        for (const FPiece& Piece : Target.Pieces)
            Piece.Mesh->UpdateInstanceTransform(Piece.Index, Piece.Original, false, true, true);
    }
}

void AStormStreet::UpdateOcclusion(const FVector& Eye, const FVector& Ground)
{
    Dressing->UpdateDressing(DistrictTime, Eye, Ground);
    for (FBlock& Block : Blocks)
    {
        if (Block.ShopHeight > 0.) UpdateObstacles(Block);
        if (Block.bWorkshop)
        {
            Workshop->UpdateWorkshop(Block.Stage, Block.PeelTime, Block.FallTime, bReinforced, Eye, Ground, RoofLoad);
            continue;
        }
        if (Block.Stage > 0)
        {
            // After failure, the intact building envelope no longer describes
            // rubble or airborne panels. Clip only the pieces crossing the view.
            bool bRefresh = Block.bPoseDirty;
            for (FPiece& Piece : Block.Pieces)
            {
                const FVector A = Piece.Pose.InverseTransformPositionNoScale(Eye);
                const FVector B = Piece.Pose.InverseTransformPositionNoScale(Ground);
                const FVector Extent = Piece.Pose.GetScale3D() * 50. + FVector(Piece.bOccluded ? 30. : 18.);
                const bool bHit = FMath::LineBoxIntersection(FBox(-Extent, Extent), A, B, B - A);
                bRefresh |= Piece.bOccluded != bHit;
                Piece.bOccluded = bHit;
            }
            if (bRefresh) RenderBlock(Block);
            Block.bPoseDirty = false;
            continue;
        }
        const FBox Box = Block.bHidden ? Block.Bounds.ExpandBy(35.) : Block.Bounds;
        const bool bCovered = FMath::LineBoxIntersection(Box, Eye, Ground, Ground - Eye);
        if (Block.bHidden == bCovered) continue;
        Block.bHidden = bCovered;
        RenderBlock(Block);
    }
}

void AStormStreet::RenderBlock(const FBlock& Block)
{
    // Visibility never writes to the simulation pose. Preserve a cutaway footprint
    // under the funnel so a hidden building doesn't become an empty lot.
    for (int32 I = 0; I < Block.Pieces.Num(); ++I)
    {
        const FPiece& Piece = Block.Pieces[I];
        FTransform Pose = Piece.Pose;
        const bool bDisabled = (Block.bSupportsOnly && !bInCrossing) ||
            (Block.StrapStart != INDEX_NONE && I >= Block.StrapStart && !bReinforced);
        if (bDisabled || (Block.Stage > 0 ? Piece.bOccluded : Block.bHidden))
        {
            const bool bFootprint = bInCrossing && !bDisabled && I == 0 && Block.ShopHeight > 0.;
            Pose.SetTranslation(FVector(Piece.Original.GetLocation().X, Piece.Original.GetLocation().Y,
                                        bFootprint ? 1. : -10000.));
            Pose.SetScale3D(bFootprint ? Piece.Original.GetScale3D() * FVector(1, 1, .005) : FVector(.001));
            Pose.SetRotation(FQuat::Identity);
        }
        Piece.Mesh->UpdateInstanceTransform(Piece.Index, Pose, false, true, true);
    }
}

void AStormStreet::ConfigureDistrict(bool bCrossing, bool bStraps)
{
    bInCrossing = bCrossing;
    RoofLoad = FStormRoofLoad{};
    ActiveRoofRegion = INDEX_NONE;
    Workshop->ResetWorkshop();
    ContactBuffer.Reset();
    DistrictTime = 0.f;
    StepEvents.Reset();
    RecentContacts.Reset();
    NextSupportStrain = 0.f;
    bReinforced = bCrossing && bStraps;
    FallenFronts.Reset();
    ElevatorStage = DamageEvents = 0;
    StressLabel.Reset();
    SupportStress = StressFraction = 0;
    for (FBlock& Block : Blocks)
    {
        if (!Block.Support && !Block.ShopHeight) continue;
        Block.Stage = 0;
        UpdateObstacles(Block);
        Block.NextStrain = Block.Stress = Block.FallTime = Block.PeelTime = 0;
        Block.bPoseDirty = false;
        for (FPiece& Piece : Block.Pieces)
        {
            Piece.Pose = Piece.Original;
            Piece.bOccluded = false;
        }
        RenderBlock(Block);
    }
}

FVector AStormStreet::GetSupportTarget() const
{
    return Street::Supports[FMath::Min(ElevatorStage, 2)];
}

void AStormStreet::StepStructures(float Dt, const FVector& Ground, float Radius, float Power)
{
    // Dynamic pressure in Pa. The game uses a smooth edge and limits the rate
    // of tearing so a glancing hit cannot skip straight through a structure.
    auto Pressure = [Radius, Power](double Distance)
    {
        const float Wind = StormRoad::Speed(Distance, Radius, Power);
        return .6125f * Wind * Wind;
    };
    auto Accumulate = [Dt](float& Stress, float Excess, float Capacity)
    {
        const float Rate = Excess > 0 ? Excess / Capacity : -.22f;
        Stress = FMath::Clamp(Stress + Rate * Dt, 0.f, 1.f);
        return Stress >= 1.f;
    };

    double Nearest = Radius + 180.;
    ActiveRoofRegion = INDEX_NONE;
    StressLabel.Reset();
    StressFraction = 0.f;
    const double DistanceToPier = FVector::Dist2D(Ground, GetSupportTarget());
    if (ElevatorStage < 3)
    {
        const FVector Pier = GetSupportTarget() + FVector(0, 0, 620);
        constexpr float Resistance = .6125f * 61.f * 61.f;
        const float Excess = Pressure(DistanceToPier) - Resistance;
        if (Accumulate(SupportStress, Excess, 8.f * (.6125f * 84.f * 84.f - Resistance)))
        {
            StepEvents.Add({EStormCue::Support, Pier});
            NextSupportStrain = 0.f;
            ++ElevatorStage;
            ++DamageEvents;
            SupportStress = 0.f;
        }
        else
        {
            Chatter(SupportStress, Excess, NextSupportStrain, Pier);
            if (DistanceToPier < Nearest)
            {
                StressLabel = Excess > 0 ? TEXT("SUPPORT") : TEXT("FOCUS CORE");
                StressFraction = SupportStress;
                Nearest = DistanceToPier;
            }
        }
    }
    for (FBlock& Block : Blocks)
    {
        if (Block.ShopHeight > 0. && Block.Stage < 2)
        {
            const bool bRoof = Block.Stage == 0;
            const bool bStrapped = bRoof && bReinforced;
            const float Capacity = bStrapped ? 1090.f : bRoof ? 420.f : 590.f;
            constexpr float Resistance = .6125f * 26.f * 26.f;
            constexpr float MaxLoad = 510.f;
            const bool bClips = Block.bWorkshop && bRoof;
            const FVector Center = Block.Eave + FVector(0, 0, Block.ShopHeight);
            FVector Source = Center;
            double D = FVector::Dist2D(Ground, Center);
            float Excess = Pressure(D) - Resistance;
            int32 Region = INDEX_NONE;
            if (Block.bWorkshop)
            {
                // Clips remember their own exposure. Once the roof gives way, the
                // common frame takes one load per step from the strongest station.
                for (int32 I = 0; I < FStormRoofLoad::Regions; ++I)
                {
                    const FVector Point = Center + FVector(FStormRoofLoad::Offset(I), 0, 0);
                    const double Distance = FVector::Dist2D(Ground, Point);
                    const float Local = Pressure(Distance) - Resistance;
                    bool bSelect = Distance < D;
                    if (bClips)
                    {
                        float& Load = RoofLoad.Load[I];
                        Accumulate(Load, FMath::Min(Local, MaxLoad), Capacity);
                        // Rank actively loaded clips ahead of recovering ones. Resolve
                        // ties at the pressure cap in favor of the nearer station.
                        const bool bSameState = (Local > 0.f) == (Excess > 0.f);
                        bSelect = Region == INDEX_NONE || (bSameState ?
                            Load > Block.Stress || (Load == Block.Stress && Distance < D) : Local > 0.f);
                    }
                    if (!bSelect) continue;
                    Region = I;
                    D = Distance;
                    Source = Point;
                    Excess = Local;
                    if (bClips) Block.Stress = RoofLoad.Load[I];
                }
            }
            const bool bFailed = bClips ? Block.Stress >= 1.f :
                Accumulate(Block.Stress, FMath::Min(Excess, MaxLoad), Capacity);
            if (bFailed)
            {
                if (bClips)
                {
                    RoofLoad.Failed = Region;
                    RoofLoad.Origin = Ground;
                }
                StepEvents.Add({bRoof ? EStormCue::Roof : EStormCue::Frame, Source});
                Block.NextStrain = 0.f;
                Block.Stress = 0;
                ++Block.Stage;
                ++DamageEvents;
                if (Block.Stage == 2) FallenFronts.Add(Block.Eave);
            }
            else
            {
                const bool bWarning = bClips && Excess > 0.f && Block.Stress >= .45f;
                if (bWarning && DistrictTime >= Block.NextStrain)
                {
                    StepEvents.Add({EStormCue::Fastener, Source, Block.Stress});
                    Block.NextStrain = DistrictTime + FMath::Lerp(.34f, .14f, Block.Stress);
                }
                else if (!bClips) Chatter(Block.Stress, Excess, Block.NextStrain, Source);
                // Keep the stressed group visible between warning pulses even if
                // another storefront is slightly closer during a wide sweep.
                if (bWarning || D < Nearest || (bClips && Block.Stress > 0.f && D == Nearest))
                {
                    ActiveRoofRegion = bClips ? Region : INDEX_NONE;
                    if (bClips)
                    {
                        static constexpr const TCHAR* Clips[] = {TEXT("WEST CLIPS"), TEXT("CENTER CLIPS"), TEXT("EAST CLIPS")};
                        static constexpr const TCHAR* Straps[] = {TEXT("WEST STRAPS"), TEXT("CENTER STRAPS"), TEXT("EAST STRAPS")};
                        StressLabel = bStrapped ? Straps[Region] : Clips[Region];
                    }
                    else StressLabel = bStrapped ? TEXT("ROOF STRAPS") : bRoof ? TEXT("ROOF") : TEXT("FRAME");
                    StressFraction = Block.Stress;
                    Nearest = bWarning ? 0. : D;
                }
            }
        }
        if (Block.Support && Block.Support <= ElevatorStage) Block.Stage = 2;
        if (Block.Stage > 0) AnimateDamage(Block, Dt);
    }
}

void AStormStreet::AnimateDamage(FBlock& Block, float Dt)
{
    const bool bFalling = Block.Stage == 2;
    if (Block.bWorkshop)
    {
        Block.PeelTime = FMath::Min(5.f, Block.PeelTime + Dt);
        if (bFalling) Block.FallTime = FMath::Min(5.f, Block.FallTime + Dt);
        return;
    }
    if (bFalling ? Block.FallTime >= 3.f : Block.PeelTime >= 2.5f) return;
    Block.PeelTime += Dt;
    if (bFalling) Block.FallTime += Dt;
    for (int32 I = 0; I < Block.Pieces.Num(); ++I)
    {
        FPiece& Piece = Block.Pieces[I];
        const FVector Initial = Piece.Original.GetTranslation();
        const double Side = Initial.Y > 0 ? 1. : -1.;
        const bool bPeel = Block.ShopHeight > 0 && Initial.Z >= Block.ShopHeight;
        if (!bPeel && !bFalling) continue;
        const double Time = FMath::Max(0., (bPeel ? Block.PeelTime : Block.FallTime) - .032 * (I % 6));
        const double Rise = bPeel ? 410. + 40. * (I % 3) : 0.;
        const double Drop = FMath::Max(0., Initial.Z - 16.);
        const double Land = (Rise + FMath::Sqrt(Rise * Rise + 1960. * Drop)) / 980.;
        const double T = FMath::Min(Time, Land);
        const double Fraction = Land > 0 ? T / Land : 1.;
        const double Direction = I % 2 ? -1. : 1.;
        FVector P = Initial;
        FVector Size = Piece.Original.GetScale3D();
        if (bPeel)
        {
            P.Y -= Side * 660. * T;
            P.X += Direction * 220. * T;
            P.Z += Rise * T - 490. * T * T;
            Piece.Pose.SetRotation(FRotator(0, Direction * 42. * Fraction,
                Side * (135. * FMath::Sin(UE_DOUBLE_PI * Fraction) + 6. * Fraction)).Quaternion());
        }
        else
        {
            P.X += Direction * (50. + (I % 5) * 37.) * Fraction;
            P.Y += Side * (I % 3 - 1) * 190. * Fraction;
            const double Crush = FMath::Clamp(490. * T * T / FMath::Max(1., Drop), 0., 1.);
            Size.Z *= 1. - .91 * Crush;
            P.Z = FMath::Lerp(Initial.Z, Size.Z * 50. + 4. + (I % 7) * 8., Crush);
            Piece.Pose.SetRotation(FRotator(Direction * Fraction * 5., Fraction * (I % 7 - 3) * 8., Side * Fraction * 5.).Quaternion());
        }
        Piece.Pose.SetTranslation(P);
        Piece.Pose.SetScale3D(Size);
    }
    // Render once after all simulation substeps and the current camera move.
    Block.bPoseDirty = true;
}
