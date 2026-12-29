#include "StormEvacuation.h"
#include "StormBus.h"
#include "StormCrowd.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AStormEvacuation::AStormEvacuation()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Evacuation")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    CubeMesh = Cube.Object;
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
                            uint32 Color)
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
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetMaterial(0, Material);
    Mesh->SetRelativeTransform(FTransform(FRotator::ZeroRotator, Position, Size / 100.));
    Mesh->RegisterComponent();
}

void AStormEvacuation::BeginPlay()
{
    Super::BeginPlay();
    Bus = GetWorld()->SpawnActor<AStormBus>();
    Crowd = GetWorld()->SpawnActor<AStormCrowd>();
    BuildStops();
    ResetTrip(false, false);
}

void AStormEvacuation::BuildStops()
{
    using namespace StormRoad;
    constexpr uint32 Black = 0x20242b, BlueGlass = 0x304e5e, Ivory = 0xfff6ce;
    constexpr uint32 Red = 0xf53020, Mint = 0x088572, Steel = 0x889395;
    for (int32 Index = 0; Index < 2; ++Index)
    {
        // Sheltered stairwell at the back edge of each sidewalk.
        auto* Entry = Pivot(RootComponent, Cellar(Index));
        Cellars[Index] = Entry;
        Part(Entry, {0, 62, 106}, {194, 96, 220}, Steel);
        Part(Entry, {0, 10, 94}, {143, 12, 191}, Black);
        Part(Entry, {0, 48, 217}, {227, 177, 14}, Mint);
        Part(Entry, {0, 49, 226}, {93, 27, 5}, Ivory);
        Part(Entry, {0, 49, 226}, {27, 93, 5}, Ivory);
        Part(Entry, {0, -37, 200}, {224, 9, 21}, Ivory);
        Part(Entry, {0, -18, 2}, {164, 51, 4}, Black);
        for (int32 Side : {-1, 1})
        {
            Part(Entry, {Side * 93., -10, 102}, {18, 48, 211}, Mint);
            Part(Entry, {Side * 93., -35, 99}, {18, 4, 22}, Ivory);
            Part(Entry, {Side * 57., 2, 95}, {12, 6, 179}, BlueGlass);
        }
        const double X = Stops[Index];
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

    // Two striped rails face the driver. A broad cap repeats the pattern
    // overhead so the closure is still legible as the camera pulls back.
    Blockade = Pivot(RootComponent, FVector(1220, 470, 0));
    for (int32 I : {-1, 1})
    {
        Part(Blockade, {0, I * 240., 9}, {126, 64, 18}, Black);
        Part(Blockade, {0, I * 240., 99}, {24, 24, 172}, Steel);
        Part(Blockade, {0, I * 240., 207}, {37, 37, 27}, Black);
        Part(Blockade, {0, I * 240., 229}, {32, 32, 20}, 0xffac1c);
    }
    Part(Blockade, {0, 0, 166}, {102, 610, 53}, Black);
    for (int32 I = -4; I <= 4; ++I)
    {
        const uint32 Finish = I % 2 ? Ivory : Red;
        Part(Blockade, {0, I * 66., 195}, {92, 66, 6}, Finish);
        Part(Blockade, {-53, I * 66., 166}, {5, 66, 43}, Finish);
        Part(Blockade, {-22, I * 66., 80}, {20, 66, 33}, Finish);
    }
}

void AStormEvacuation::ResetTrip(bool bEnabled, bool bEarlyWarning)
{
    bActive = bEnabled;
    Trip.Reset(bEarlyWarning);
    Sheltered = Passengers = 0;
    SetActorHiddenInGame(!bEnabled);
    Shelter->SetVisibility(bEnabled, true);
    Blockade->SetVisibility(false, true);
    Bus->Present(Trip.Coach, Trip.Elapsed, Passengers, bEnabled, FVector::ZeroVector, false);
    Crowd->Present(Trip.People, Trip.Elapsed, bEnabled);
}

void AStormEvacuation::Step(float Dt, const FStormHazards& Hazards)
{
    if (!bActive) return;
    Trip.Step(Dt, Hazards);
    Sheltered = Passengers = 0;
    for (const auto& Person : Trip.People)
    {
        Sheltered += Person.State == EStormJourney::Sheltered;
        Passengers += Person.State == EStormJourney::Aboard;
    }
}

bool AStormEvacuation::IsBusVisible() const { return Bus && !Bus->IsHidden(); }
int32 AStormEvacuation::GetTurnSignal() const { return IsBusVisible() ? Bus->GetTurnSignal() : 0; }
bool AStormEvacuation::IsTurnLampLit() const { return IsBusVisible() && Bus->IsTurnLampLit(); }
bool AStormEvacuation::HasWheelSpray() const { return IsBusVisible() && Bus->HasWheelSpray(); }

void AStormEvacuation::UpdateOcclusion(const FVector& Eye, const FVector& Ground, bool bReducedMotion)
{
    if (!bActive) return;
    const FTransform Pose(FRotator(0, Trip.Coach.Yaw, 0), Trip.Coach.Position);
    const FVector From = Pose.InverseTransformPosition(Eye);
    const FVector To = Pose.InverseTransformPosition(Ground);
    const FBox CoachBounds(FVector(-505, -159, -10), FVector(505, 159, 320));
    const bool bHide = FMath::LineBoxIntersection(CoachBounds, From, To, To - From);
    Bus->Present(Trip.Coach, Trip.Elapsed, Passengers, !bHide, Eye, bReducedMotion);
    Crowd->Present(Trip.People, Trip.Elapsed, true);

    for (auto* Entry : Cellars)
    {
        const FVector Anchor = Entry->GetComponentLocation();
        const FBox Cover(Anchor + FVector(-118, -45, -15), Anchor + FVector(118, 140, 239));
        const bool bVisible = !FMath::LineBoxIntersection(Cover, Eye, Ground, Ground - Eye);
        if (Entry->IsVisible() != bVisible) Entry->SetVisibility(bVisible, true);
    }

    const FBox Bounds(StormRoad::Refuge + FVector(-190, -760, -30), StormRoad::Refuge + FVector(860, 760, 420));
    const bool bShow = !FMath::LineBoxIntersection(Bounds, Eye, Ground, Ground - Eye);
    if (Shelter->IsVisible() != bShow) Shelter->SetVisibility(bShow, true);

    const FVector Center(Trip.BarrierX, 470, 0);
    const FBox Barrier(Center + FVector(-65, -310, -10), Center + FVector(65, 310, 245));
    const bool bShowBarrier = Trip.BarrierX > 0 && !FMath::LineBoxIntersection(Barrier, Eye, Ground, Ground - Eye);
    if (bShowBarrier) Blockade->SetWorldLocation(Center);
    if (Blockade->IsVisible() != bShowBarrier) Blockade->SetVisibility(bShowBarrier, true);
}
