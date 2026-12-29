#include "StormEvacuation.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace Evac
{
    constexpr uint32 BusYellow = 0xffb50f, Black = 0x20242b, BlueGlass = 0x304e5e;
    constexpr uint32 Ivory = 0xfff6ce, Red = 0xf53020, Mint = 0x088572, Steel = 0x889395;
    constexpr double Speed = 480.;
    constexpr double Lane = 560.;
    constexpr double SpawnX = -5750., StopX[] = {-4100., -1550.}, ForkX = -850.;
    constexpr double Dwell = 5.1, Walk = 2.4, Spacing = .5;
    constexpr double ForkTime = (ForkX - SpawnX) / Speed + Dwell * 2.;
    const FVector Refuge(8550., 1790., 0.);

    double StopTime(int32 Index)
    {
        return (StopX[Index] - SpawnX) / Speed + Index * Dwell;
    }
}

AStormEvacuation::AStormEvacuation()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Evacuation")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Wheel(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Shapes = {Cube.Object, Wheel.Object, Round.Object};
    Paint = Surface.Object;
}

USceneComponent* AStormEvacuation::Pivot(USceneComponent* Parent, FVector Position)
{
    USceneComponent* Node = NewObject<USceneComponent>(this);
    AddInstanceComponent(Node);
    Node->SetupAttachment(Parent);
    Node->SetRelativeLocation(Position);
    Node->RegisterComponent();
    return Node;
}

void AStormEvacuation::Part(USceneComponent* Parent, FVector Position, FVector Size,
                            uint32 Color, int32 Shape, FRotator Rotation)
{
    auto& Material = Colors.FindOrAdd(Color);
    if (!Material)
    {
        auto* Tint = UMaterialInstanceDynamic::Create(Paint, this);
        Tint->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(uint8(Color >> 16), uint8(Color >> 8), uint8(Color), 255)));
        Material = Tint;
    }
    auto* Mesh = NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(Mesh);
    Mesh->SetupAttachment(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetStaticMesh(Shapes[Shape]);
    Mesh->SetMaterial(0, Material);
    Mesh->SetRelativeTransform(FTransform(Rotation, Position, Size / 100.));
    Mesh->RegisterComponent();
}

void AStormEvacuation::BeginPlay()
{
    Super::BeginPlay();
    BuildBus();
    BuildStops();
    ResetTrip(false, false);
}

void AStormEvacuation::BuildBus()
{
    using namespace Evac;
    Bus = Pivot(RootComponent, FVector::ZeroVector);
    Signals = Pivot(Bus, FVector::ZeroVector);
    Part(Bus, {0, 0, 55}, {944, 206, 48}, Black);
    Part(Bus, {-66, 0, 172}, {810, 244, 224}, BusYellow);
    Part(Bus, {-66, 0, 211}, {813, 246, 86}, BlueGlass);
    Part(Bus, {-66, 0, 288}, {818, 236, 14}, Ivory);
    Part(Bus, {405, 0, 119}, {134, 223, 120}, BusYellow);
    Part(Bus, {473, 0, 122}, {6, 126, 82}, Black);
    for (int32 I = 0; I < 6; ++I)
        Part(Bus, {477, 0, 92. + 12. * I}, {4, 114, 4}, Steel);
    for (int32 Side : {-1, 1})
    {
        Part(Bus, {Side * 477., 0, 59}, {18, 254, 26}, Black);
        Part(Bus, {472, Side * 92., 140}, {9, 40, 22}, Ivory);
        Part(Bus, {-475, Side * 99., 114}, {9, 29, 38}, Red);
        for (int32 I = 0; I <= 9; ++I)
            Part(Bus, {-462. + I * 88., Side * 123., 211}, {11, 6, 88}, BusYellow);
        for (double Z : {90., 150., 258.})
            Part(Bus, {-66, Side * 123., Z}, {810, 5, 10}, Black);
        for (double X : {-299., 345.})
        {
            const FRotator Axle(0, 0, 90);
            Part(Bus, {X, Side * 119., 50}, {98, 98, 36}, Black, 1, Axle);
            Part(Bus, {X, Side * 139., 50}, {56, 56, 6}, Steel, 1, Axle);
        }
        for (double X : {-472., 340.})
            Part(Signals, {X, Side * 93., 273}, {12, 34, 18}, Red);
    }
    Part(Bus, {221, 126, 163}, {94, 7, 193}, Black);
    for (double X : {200., 242.})
        Part(Bus, {X, 131, 170}, {33, 6, 157}, BlueGlass);
    for (double X : {-245., 106.})
        Part(Bus, {X, 0, 299}, {78, 93, 10}, Steel);
}

void AStormEvacuation::BuildStops()
{
    using namespace Evac;
    const uint32 Coats[] = {0x2d76ae, 0xcd5630, 0xf2db81, 0x658263, 0xb74845, 0xe0e6d6};
    const uint32 Skin[] = {0xa76646, 0xe0a276, 0x764938, 0xf4c49c};
    for (double X : StopX)
    {
        Part(RootComponent, {X + 411, 885, 145}, {11, 11, 272}, Steel);
        Part(RootComponent, {X + 411, 885, 263}, {99, 15, 86}, Mint);
        Part(RootComponent, {X + 411, 875, 265}, {69, 9, 34}, Ivory);
        Part(RootComponent, {X + 411, 869, 270}, {54, 6, 13}, BlueGlass);
        for (int32 I : {-1, 1})
            Part(RootComponent, {X + 411 + I * 23., 869, 247}, {13, 9, 14}, Black);
    }

    Shelter = Pivot(RootComponent, Refuge);
    Part(Shelter, {420, 0, 172}, {815, 1420, 380}, Steel);
    Part(Shelter, {405, 0, 363}, {865, 1480, 45}, Mint);
    Part(Shelter, {0, 0, 128}, {38, 392, 260}, Black);
    Part(Shelter, {-65, 0, 270}, {200, 505, 22}, Ivory);
    Part(Shelter, {-45, 0, -5}, {390, 570, 12}, Steel);
    for (int32 I : {-1, 1})
    {
        Part(Shelter, {0, I * 455., 176}, {47, 255, 252}, Mint);
        Part(Shelter, {-29, I * 455., 176}, {18, 164, 49}, Ivory);
        Part(Shelter, {-29, I * 455., 176}, {18, 49, 164}, Ivory);
    }
    Part(Shelter, {408, 0, 392}, {405, 117, 14}, Ivory);
    Part(Shelter, {408, 0, 392}, {117, 405, 14}, Ivory);

    Blockade = Pivot(RootComponent, FVector(1220, 470, 0));
    for (int32 I : {-1, 1})
        Part(Blockade, {0, I * 170., 90}, {24, 24, 180}, Black);
    for (int32 I = -3; I <= 3; ++I)
        Part(Blockade, {0, I * 65., 130}, {34, 65, 63}, I % 2 ? Red : Ivory);

    for (int32 I = 0; I < Population; ++I)
    {
        FWalker& Walker = People[I];
        Walker.Root = Pivot(RootComponent, FVector::ZeroVector);
        Walker.Root->SetRelativeScale3D(FVector(.93 + (I % 5) * .03));
        Part(Walker.Root, {0, 0, 113}, {34, 49, 65}, Coats[I % 6], 2);
        Part(Walker.Root, {1, 0, 158}, {29, 27, 35}, Skin[I % 4], 2);
        Part(Walker.Root, {-4, 0, 167}, {28, 29, 21}, Black, 2);
        Part(Walker.Root, {-15, 0, 113}, {20, 33, 48}, BlueGlass);
        for (int32 J = 0; J < 2; ++J)
        {
            const double Side = J ? 1. : -1.;
            Walker.Legs[J] = Pivot(Walker.Root, {0, Side * 11., 84});
            Walker.Arms[J] = Pivot(Walker.Root, {0, Side * 24., 134});
            Part(Walker.Legs[J], {0, 0, -39}, {16, 16, 78}, BlueGlass);
            Part(Walker.Legs[J], {5, 0, -78}, {25, 16, 12}, Black);
            Part(Walker.Arms[J], {0, 0, -26}, {14, 13, 55}, Coats[I % 6]);
            Part(Walker.Arms[J], {0, 0, -58}, {12, 12, 17}, Skin[I % 4], 2);
        }
    }
}

void AStormEvacuation::BuildRoute()
{
    using namespace Evac;
    Path.Reset();
    Distances.Reset();
    auto Add = [this](FVector P)
    {
        Distances.Add(Path.IsEmpty() ? 0. : Distances.Last() + FVector::Dist(Path.Last(), P));
        Path.Add(P);
    };
    auto Bend = [&Add](FVector A, FVector Corner, FVector B)
    {
        Add(A);
        for (int32 I = 1; I <= 12; ++I)
        {
            const double T = I / 12.;
            Add(FMath::Lerp(FMath::Lerp(A, Corner, T), FMath::Lerp(Corner, B, T), T));
        }
    };
    if (bDetour)
    {
        Bend({ForkX, Lane, 0}, {-395, Lane, 0}, {-395, 1100, 0});
        Bend({-395, 3880, 0}, {-395, 4600, 0}, {380, 4600, 0});
        Bend({6970, 4600, 0}, {7760, 4600, 0}, {7760, 3830, 0});
    }
    else
    {
        Add({ForkX, Lane, 0});
        Bend({7040, Lane, 0}, {7760, Lane, 0}, {7760, 1260, 0});
    }
    Add({7760, Refuge.Y, 0});
    Arrival = ForkTime + Distances.Last() / Speed;
}

void AStormEvacuation::ResetTrip(bool bEnabled, bool bEarlyWarning)
{
    bActive = bEnabled;
    bDetour = bBusHidden = false;
    Departure = bEarlyWarning ? 1. : 12.;
    Elapsed = LastDraw = 0.;
    Boarded = Sheltered = 0;
    SetActorHiddenInGame(!bEnabled);
    if (!bEnabled) return;
    Bus->SetVisibility(true, true);
    Shelter->SetVisibility(true, true);
    Blockade->SetVisibility(false, true);
    BuildRoute();
    DrawTrip();
}

void AStormEvacuation::Step(float Dt, bool bBlocked)
{
    using namespace Evac;
    if (!bActive || Dt <= 0.f || Sheltered == Population) return;
    if (bBlocked && !bDetour && Elapsed - Departure < ForkTime)
    {
        bDetour = true;
        BuildRoute();
        Blockade->SetVisibility(true, true);
    }
    Elapsed += Dt;
    const double Time = Elapsed - Departure;
    // Every transfer is derived from the same clock, even across a long frame.
    Boarded = Sheltered = 0;
    for (int32 I = 0; I < Population; ++I)
    {
        if (Time >= StopTime(I / 6) + (I % 6) * Spacing + Walk) ++Boarded;
        if (Time >= Arrival + I * Spacing + 4.) ++Sheltered;
    }
    if (Elapsed - LastDraw >= 1. / 30. || Sheltered == Population) DrawTrip();
}

void AStormEvacuation::DrawTrip()
{
    using namespace Evac;
    LastDraw = Elapsed;
    const double Time = Elapsed - Departure;
    FVector Position(SpawnX, Lane, 0);
    FRotator Facing = FRotator::ZeroRotator;
    bool bStopped = Time <= 0 || Time >= Arrival;
    if (Time < ForkTime)
    {
        double Rolling = FMath::Max(Time, 0.);
        for (int32 Stop = 0; Stop < 2; ++Stop)
        {
            const double AtStop = Time - StopTime(Stop);
            Rolling -= FMath::Clamp(AtStop, 0., Dwell);
            bStopped |= AtStop >= 0. && AtStop < Dwell;
        }
        Position.X += Speed * Rolling;
    }
    else
    {
        const double Distance = FMath::Min((Time - ForkTime) * Speed, Distances.Last());
        int32 End = 1;
        while (End < Path.Num() - 1 && Distances[End] < Distance) ++End;
        const FVector Segment = Path[End] - Path[End - 1];
        const double T = (Distance - Distances[End - 1]) / (Distances[End] - Distances[End - 1]);
        Position = Path[End - 1] + Segment * T;
        Facing = Segment.Rotation();
    }
    Bus->SetRelativeLocationAndRotation(Position, Facing);
    Signals->SetVisibility(!bBusHidden && bStopped && Sheltered < Population && FMath::Sin(Elapsed * 6.) > 0., true);

    for (int32 I = 0; I < Population; ++I)
    {
        FWalker& Walker = People[I];
        const int32 Slot = I % 6;
        const double Stop = StopX[I / 6];
        const double Board = (Time - StopTime(I / 6) - Slot * Spacing) / Walk;
        const double Exit = (Time - Arrival - I * Spacing) / 4.;
        const bool bVisible = Board < 1. || (Exit >= 0. && Exit < 1.);
        if (Walker.Root->IsVisible() != bVisible) Walker.Root->SetVisibility(bVisible, true);
        if (!bVisible) continue;

        const FVector Waiting(Stop + 265. - Slot * 85., 870. + (Slot % 2) * 65., 16.);
        const FVector Door(Stop + 221., Lane + 126., 48.);
        const FVector Rear(7760, Refuge.Y + (bDetour ? 490. : -490.), 8.);
        const FVector Start = Exit < 0. ? Waiting : Rear;
        const FVector Goal = Exit < 0. ? Door : Refuge;
        const double T = FMath::Clamp(Exit < 0. ? Board : Exit, 0., 1.);
        const double Swing = T > 0. ? 26. * FMath::Sin(Time * 13. + I) : 2. * FMath::Sin(Elapsed * 3. + I);
        FVector Feet = FMath::Lerp(Start, Goal, T);
        Feet.Z -= FMath::Abs(Swing) * .16;
        Walker.Root->SetRelativeLocationAndRotation(Feet, FRotator(0, (Goal - Start).Rotation().Yaw, 0));
        for (int32 J = 0; J < 2; ++J)
        {
            const double Stride = J ? Swing : -Swing;
            Walker.Legs[J]->SetRelativeRotation(FRotator(Stride, 0, 0));
            Walker.Arms[J]->SetRelativeRotation(FRotator(-Stride * .86, 0, 0));
        }
    }
}

void AStormEvacuation::UpdateOcclusion(const FVector& Eye, const FVector& Ground)
{
    if (!bActive) return;
    const FTransform Pose = Bus->GetComponentTransform();
    const FVector From = Pose.InverseTransformPosition(Eye);
    const FVector To = Pose.InverseTransformPosition(Ground);
    const bool bHide = FMath::LineBoxIntersection(FBox(FVector(-505, -159, -10), FVector(505, 159, 320)), From, To, To - From);
    if (bHide != bBusHidden)
    {
        bBusHidden = bHide;
        Bus->SetVisibility(!bHide, true);
        if (!bHide) DrawTrip();
    }
    const FBox Bounds(Evac::Refuge + FVector(-190, -760, -30), Evac::Refuge + FVector(860, 760, 420));
    const bool bShow = !FMath::LineBoxIntersection(Bounds, Eye, Ground, Ground - Eye);
    if (Shelter->IsVisible() != bShow) Shelter->SetVisibility(bShow, true);

    const FVector Center = Blockade->GetComponentLocation();
    const FBox Barrier(Center + FVector(-40, -250, -10), Center + FVector(40, 250, 200));
    const bool bShowBarrier = bDetour && !FMath::LineBoxIntersection(Barrier, Eye, Ground, Ground - Eye);
    if (Blockade->IsVisible() != bShowBarrier) Blockade->SetVisibility(bShowBarrier, true);
}

FString AStormEvacuation::GetStatus() const
{
    if (!bActive) return FString();
    if (Sheltered == Population) return TEXT("IN SHELTER");
    if (Elapsed < Departure) return TEXT("ALERT");
    if (Elapsed >= Departure + Arrival) return TEXT("UNLOADING");
    if (bDetour) return TEXT("DETOUR");
    return Boarded < Population ? TEXT("PICKUP") : TEXT("IN TRANSIT");
}
