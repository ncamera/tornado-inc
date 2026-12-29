#include "StormBus.h"
#include "StormRescueTypes.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace StormFleet
{
    constexpr uint32 Yellow = 0xffb516, Rubber = 0x191e22, Steel = 0x9caaac, Cream = 0xe7e4d2;
    constexpr uint32 Glass = 0x344b57, Sky = 0x698189, Tail = 0x802119, Red = 0xff3421;
    constexpr uint32 Amber = 0xff9810, Lamp = 0xfff5ca, Seat = 0x192b35, Signal = 0xffb42a;
    constexpr uint32 Rescue = 0x055b52, Reflector = 0xffae12;
    constexpr double Radius = 49., HalfDoor = 45.;
    constexpr int32 Cube = 0, Drum = 1, Globe = 2;

    // One batch per shape and paint on each independently moving part.
    struct FAssembly
    {
        UStaticMesh* Shapes[3] = {
            LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")),
            LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
            LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))};
        UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        UMaterialInterface* Enamel = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Steel.M_Steel"));
        TMap<uint32, UMaterialInstanceDynamic*> Colors;
        TMap<uint32, UInstancedStaticMeshComponent*> Batches;
        USceneComponent* Mount = nullptr;

        void On(USceneComponent* Node)
        {
            Mount = Node;
            Batches.Reset();
        }

        UInstancedStaticMeshComponent* Batch(uint32 RGB, int32 Shape)
        {
            auto*& Mesh = Batches.FindOrAdd(RGB | (uint32(Shape) << 24));
            if (Mesh) return Mesh;
            auto*& Finish = Colors.FindOrAdd(RGB);
            if (!Finish)
            {
                const bool bMetal = RGB == Yellow || RGB == Cream || RGB == Steel || RGB == Glass;
                Finish = UMaterialInstanceDynamic::Create(bMetal && Enamel ? Enamel : Basic, Mount->GetOwner());
                FLinearColor Tint = FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
                if (RGB == Reflector) Tint *= 4.f;
                Finish->SetVectorParameterValue(TEXT("Color"), Tint);
            }
            Mesh = NewObject<UInstancedStaticMeshComponent>(Mount->GetOwner());
            Mount->GetOwner()->AddInstanceComponent(Mesh);
            Mesh->SetupAttachment(Mount);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetStaticMesh(Shapes[Shape]);
            Mesh->SetMaterial(0, Finish);
            Mesh->SetCastShadow(RGB == Yellow || RGB == Cream || RGB == Rubber);
            Mesh->RegisterComponent();
            return Mesh;
        }

        void Add(FVector At, FVector Size, uint32 RGB, int32 Shape = Cube, FRotator Angles = FRotator::ZeroRotator)
        {
            Batch(RGB, Shape)->AddInstance(FTransform(Angles, At, Size * .01));
        }
    };
}

AStormBus::AStormBus()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RunningGear")));
    SetActorHiddenInGame(true);
}

USceneComponent* AStormBus::Pivot(USceneComponent* Parent, FVector Offset)
{
    USceneComponent* Node = NewObject<USceneComponent>(this);
    AddInstanceComponent(Node);
    Node->SetupAttachment(Parent);
    Node->SetRelativeLocation(Offset);
    Node->RegisterComponent();
    return Node;
}

void AStormBus::BeginPlay()
{
    Super::BeginPlay();
    using namespace StormFleet;
    FAssembly Rig;
    Body = Pivot(RootComponent, FVector::ZeroVector);
    Rig.On(Body);

    // Undercarriage, high floor and recessed stepwell on the curb side.
    Rig.Add({0, 0, 57}, {880, 144, 52}, Rubber);
    Rig.Add({-139, 0, 133}, {625, 244, 62}, Yellow);
    Rig.Add({241, -32, 133}, {136, 180, 62}, Yellow);
    Rig.Add({287, 90, 133}, {44, 64, 62}, Yellow);
    Rig.Add({221, 62, 160}, {92, 9, 192}, Rubber);
    for (int32 I = 0; I < 3; ++I)
    {
        Rig.Add({221, 117. - I * 18., 32. + I * 20.}, {89, 19, 9}, Steel);
        Rig.Add({221, 125. - I * 18., 36. + I * 20.}, {89, 4, 3}, Yellow);
    }
    for (double S : {-1., 1.})
    {
        Rig.Add({-393, S * 109, 73}, {117, 26, 61}, Yellow);
        Rig.Add({-21, S * 109, 73}, {388, 26, 61}, Yellow);
        Rig.Add({-333, S * 109, 40}, {8, 31, 47}, Rubber);
        Rig.Add({S * 451, 0, 58}, {18, 249, 25}, Rubber);
        Rig.Add({S * 461, 0, 63}, {3, 220, 5}, Steel);
        Rig.Add({-139, S * 123, 128}, {625, 5, 13}, Rubber);
        Rig.Add({-139, S * 123, 161}, {625, 5, 8}, Rubber);
        Rig.Add({-21, S * 123, 66}, {388, 5, 7}, Rubber);
        for (double X : {-427., -197., 146., 398.})
            Rig.Add({X, S * 125, 114}, {18, 3, 7}, Amber);
    }
    Rig.Add({220, -109, 73}, {94, 26, 61}, Yellow);
    Rig.Add({220, -123, 128}, {94, 5, 13}, Rubber);

    // Inset window bays leave a shallow space for seated silhouettes.
    Rig.Add({-134, 0, 211}, {614, 191, 91}, Glass);
    Rig.Add({211, -23, 211}, {76, 165, 91}, Glass);
    Rig.Add({258, 84, 211}, {17, 54, 91}, Glass);
    Rig.Add({230, -121, 229}, {114, 5, 5}, Rubber);
    Rig.Add({230, -117, 244}, {114, 4, 10}, Sky);
    Rig.Add({-72, 0, 269}, {760, 244, 34}, Yellow);
    Rig.Add({-72, 0, 289}, {766, 248, 8}, Rubber);
    Rig.Add({-72, 0, 296}, {767, 212, 12}, Cream);
    for (double S : {-1., 1.})
    {
        Rig.Add({-72, S * 113, 293}, {767, 23, 10}, Cream, Cube, {0, 0, S * 23});
        for (int32 I = 0; I <= 7; ++I)
            Rig.Add({-442. + I * 87., S * 111, 208}, {13, 25, 88}, Yellow);
        Rig.Add({-138, S * 121, 228}, {608, 5, 5}, Rubber);
        Rig.Add({-138, S * 118, 244}, {608, 4, 10}, Sky);
        Rig.Add({-138, S * 121, 251}, {608, 6, 6}, Rubber);
        Rig.Add({292, S * 110, 208}, {29, 25, 91}, Yellow);
        Rig.Add({301, S * 132, 217}, {5, 38, 6}, Rubber);
        Rig.Add({306, S * 149, 208}, {14, 10, 42}, Rubber);
        Rig.Add({298, S * 149, 208}, {3, 9, 35}, Sky);
        for (double X : {-416., -73., 275.})
            Rig.Add({X, S * 123, 273}, {11, 5, 8}, Amber);
    }
    for (double X : {-284., 93.})
    {
        Rig.Add({X, 0, 305}, {89, 99, 7}, Rubber);
        Rig.Add({X, 0, 310}, {81, 91, 6}, Steel);
        for (int32 I = -2; I <= 2; ++I)
            Rig.Add({X + I * 12., 0, 313}, {5, 64, 2}, Rubber);
    }
    for (double Y : {-86., -69., 69., 86.})
        Rig.Add({-72, Y, 302}, {714, 4, 3}, Cream);
    // Repeat the shelter emblem between the two roof hatches. A forward
    // chevron on the cab end makes its heading clear from directly above.
    Rig.Add({-95, 0, 305}, {240, 211, 3}, Rescue);
    Rig.Add({-95, 0, 307}, {56, 172, 2}, Lamp);
    for (double S : {-1., 1.})
    {
        Rig.Add({-95. + S * 57., 0, 307}, {58, 56, 2}, Lamp);
        Rig.Add({213, S * 40, 305}, {108, 28, 3}, Rescue, Cube, {0, -S * 55, 0});
        for (double X : {-400., 252.})
            Rig.Add({X, S * 89., 305}, {98, 28, 4}, Rubber);
    }

    // Engine hood, radiator and split front glass.
    Rig.Add({377, 0, 128}, {143, 198, 77}, Yellow);
    Rig.Add({377, 0, 166}, {142, 160, 8}, Yellow, Cube, {-4, 0, 0});
    Rig.Add({449, 0, 119}, {8, 118, 80}, Rubber);
    for (int32 I = 0; I < 7; ++I)
        Rig.Add({454, 0, 89. + I * 10.}, {4, 108, 4}, Steel);
    Rig.Add({306, 0, 212}, {7, 8, 88}, Rubber);
    Rig.Add({279, -67, 191}, {32, 46, 57}, Rubber, Globe);
    Rig.Add({280, -67, 228}, {24, 23, 28}, 0xb48362, Globe);
    Rig.Add({281, -67, 239}, {28, 26, 12}, Rubber, Globe);
    for (double S : {-1., 1.})
    {
        Rig.Add({363, S * 108, 120}, {169, 33, 32}, Yellow);
        Rig.Add({416, S * 108, 88}, {62, 33, 34}, Yellow);
        Rig.Add({450, S * 92, 124}, {6, 43, 40}, Rubber);
        Rig.Add({454, S * 92, 116}, {5, 34, 17}, Lamp);
        Rig.Add({307, S * 58, 190}, {4, 91, 4}, Rubber, Cube, {0, 0, S * 14});
        Rig.Add({306, S * 57, 246}, {3, 97, 9}, Sky);
    }

    // Rear emergency exit, dark lamp bezels and solid service lights.
    Rig.Add({-451, 0, 151}, {8, 89, 207}, Rubber);
    Rig.Add({-456, 0, 149}, {5, 81, 196}, Yellow);
    Rig.Add({-460, 0, 208}, {4, 66, 69}, Glass);
    Rig.Add({-460, 25, 146}, {4, 19, 5}, Rubber);
    Rig.Add({-456, 0, 270}, {5, 110, 22}, Rubber);
    Rig.Add({-459, 0, 270}, {4, 82, 8}, Red);
    for (double S : {-1., 1.})
    {
        Rig.Add({-447, S * 81, 208}, {7, 64, 84}, Glass);
        Rig.Add({-452, S * 81, 231}, {3, 54, 6}, Sky);
        Rig.Add({-454, S * 97, 121}, {8, 28, 69}, Rubber);
        Rig.Add({-459, S * 97, 126}, {4, 22, 23}, Tail);
        Rig.Add({-459, S * 97, 102}, {4, 22, 11}, Cream);
        Rig.Add({-462, S * 97, 126}, {4, 22, 23}, Red);
        for (double X : {-452., 308.})
        {
            const double Face = FMath::Sign(X);
            Rig.Add({X, S * 91, 269}, {9, 54, 26}, Rubber);
            Rig.Add({X + Face * 5, S * 91, 269}, {5, 44, 18}, Tail);
            Rig.Add({X + Face * 9, S * 91, 269}, {4, 44, 18}, Signal);
        }
    }
    Brakes = Rig.Batch(Red, Cube);
    Warning = Rig.Batch(Signal, Cube);
    Riders = Rig.Batch(Seat, Globe);

    for (int32 Side = 0; Side < 2; ++Side)
    {
        const double S = Side ? 1. : -1.;
        // Isolate each side's lamp batch so a pulse never changes the
        // fixed clearance lights, stop lamps or stop-service warnings.
        Rig.On(Body);
        for (double X : {-400., 252.})
        {
            Rig.Add({X, S * 89., 309}, {87, 21, 5}, Reflector);
            Rig.Add({X, S * 125., 272}, {29, 7, 13}, Reflector);
        }
        Rig.Add({-460, S * 97., 148}, {6, 21, 12}, Reflector);
        Rig.Add({454, S * 92., 137}, {6, 23, 10}, Reflector);
        Indicators[Side] = Rig.Batch(Reflector, Cube);
        Indicators[Side]->SetVisibility(false);
        Doors[Side] = Pivot(Body, StormRoad::Door + FVector(S * HalfDoor, -4, 0));
        Rig.On(Doors[Side]);
        Rig.Add({-S * 22.5, 0, 144}, {45, 7, 221}, Rubber);
        for (double Z : {98., 198.})
            Rig.Add({-S * 22.5, 0, Z}, {35, 9, 83}, Glass);
        Rig.Add({-S * 22.5, 0, 239}, {35, 10, 5}, Sky);

        for (int32 Axle = 0; Axle < 2; ++Axle)
        {
            auto*& Wheel = Wheels[Axle * 2 + Side];
            Wheel = Pivot(RootComponent, {Axle ? 327. : -275., S * 107, Radius});
            Rig.On(Wheel);
            const FRotator Across(0, 0, 90);
            Rig.Add(FVector::ZeroVector, {98, 98, 35}, Rubber, Drum, Across);
            Rig.Add({0, S * 18, 0}, {58, 58, 4}, Steel, Drum, Across);
            Rig.Add({0, S * 21, 0}, {23, 23, 5}, Rubber, Drum, Across);
            for (int32 Bolt = 0; Bolt < 6; ++Bolt)
            {
                const double A = Bolt * UE_DOUBLE_PI / 3.;
                Rig.Add({20. * FMath::Cos(A), S * 20, 20. * FMath::Sin(A)}, {8, 8, 3}, Rubber, Drum, Across);
            }
        }
    }
    BuildSpray();
}

void AStormBus::SetOccupancy(int32 Count)
{
    if (Count == Occupied) return;
    Occupied = Count;
    Riders->ClearInstances();
    for (int32 I = 0; I < Count; ++I)
    {
        const double X = 122. - (I / 2) * 87.;
        const double Y = I % 2 ? -107. : 107.;
        Riders->AddInstance(FTransform(FQuat::Identity, {X, Y, 175}, {.41, .18, .49}));
        Riders->AddInstance(FTransform(FQuat::Identity, {X + 3, Y, 205. + (I % 3) * 3}, {.25, .19, .28}));
    }
}

void AStormBus::BuildSpray()
{
    // Soft, noisy droplets in one translucent draw for both rear tires.
    constexpr int32 Size = 64;
    TArray<FColor> Pixels;
    Pixels.Reserve(Size * Size);
    for (int32 Y = 0; Y < Size; ++Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const float U = (X + .5f) * (2.f / Size) - 1.f;
            const float V = (Y + .5f) * (2.f / Size) - 1.f;
            const float Mask = FMath::Max(0.f, 1.f - U * U - V * V);
            const float Grain = FMath::PerlinNoise2D(FVector2D(U * 5., V * 12.));
            Pixels.Emplace(210, 222, 227, uint8(Mask * Mask * (49.f + 41.f * Grain)));
        }
    }
    const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FColor));
    auto* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Bytes);
    Texture->SRGB = true;
    Texture->UpdateResource();
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    auto* Mist = UMaterialInstanceDynamic::Create(Base, this);
    Mist->SetTextureParameterValue(TEXT("SlateUI"), Texture);
    Mist->SetVectorParameterValue(TEXT("BackColor"), FLinearColor::Transparent);
    Mist->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::White);
    Mist->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.f);
    Spray = NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Spray);
    Spray->SetupAttachment(RootComponent);
    Spray->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Spray->SetGenerateOverlapEvents(false);
    Spray->SetCanEverAffectNavigation(false);
    Spray->SetCastShadow(false);
    Spray->SetMaterial(0, Mist);
    Spray->SetVisibility(false);
    Spray->RegisterComponent();
}

void AStormBus::UpdateSpray(const FStormCoach& Coach, double Time, const FVector& Eye)
{
    const FVector View = GetActorTransform().InverseTransformPosition(Eye).GetSafeNormal();
    const FVector Right = FVector::CrossProduct(View, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
    const FVector Up = FVector::CrossProduct(Right, View);
    const double Strength = FMath::SmoothStep(75., 480., double(Coach.Speed));
    MistVertices.Reset();
    for (int32 I = 0; I < 20; ++I)
    {
        const double S = I % 2 ? 1. : -1.;
        const double Age = FMath::Frac(Time * (1.24 + .07 * (I % 3)) + I * .618034);
        const double Size = Strength * FMath::Sin(UE_DOUBLE_PI * Age);
        const FVector Center(-314. - Age * Coach.Speed * .74, S * (116. + Age * (56. + (I % 5) * 11.)),
            9. + Size * (21. + (I % 4) * 7.));
        const FVector Along = Right * ((59. + 58. * Age) * Size);
        const FVector Across = Up * ((19. + Age * 37.) * Size);
        MistVertices.Add(Center - Along + Across);
        MistVertices.Add(Center - Along - Across);
        MistVertices.Add(Center + Along - Across);
        MistVertices.Add(Center + Along + Across);
    }
    if (!Spray->GetNumSections())
    {
        TArray<int32> Faces;
        TArray<FVector2D> UVs;
        for (int32 I = 0; I < MistVertices.Num(); I += 4)
        {
            Faces.Append({I, I + 1, I + 2, I, I + 2, I + 3});
            UVs.Append({FVector2D(0, 0), FVector2D(0, 1), FVector2D(1, 1), FVector2D(1, 0)});
        }
        Spray->CreateMeshSection(0, MistVertices, Faces, {}, UVs, {}, {}, false);
    }
    else Spray->UpdateMeshSection(0, MistVertices, {}, {}, {}, {});
}

bool AStormBus::IsTurnLampLit() const
{
    return !IsHidden() && TurnSignal && Indicators[TurnSignal > 0 ? 1 : 0]->IsVisible();
}

bool AStormBus::HasWheelSpray() const
{
    return !IsHidden() && Spray && Spray->IsVisible() && Spray->GetNumSections() > 0;
}

void AStormBus::Present(const FStormCoach& Coach, double Time, int32 Passengers, bool bVisible,
                        const FVector& Eye, bool bReducedMotion)
{
    if (IsHidden() == bVisible) SetActorHiddenInGame(!bVisible);
    TurnSignal = 0;
    if (!Body || !bVisible) return;
    SetActorLocationAndRotation(Coach.Position, FRotator(0, Coach.Yaw, 0));
    SetOccupancy(FMath::Clamp(Passengers, 0, StormRoad::Population));
    Brakes->SetVisibility(Coach.bBraking || Coach.bWindHold || Coach.bBlocked);
    const bool bWarning = Coach.Open > .01f || Coach.bWindHold || Coach.bBlocked;
    Warning->SetVisibility(bWarning);
    if (!bWarning && FMath::Abs(Coach.Steering) > 3.f)
        TurnSignal = Coach.Steering > 0.f ? 1 : -1;
    const bool bPulse = bReducedMotion || FMath::Frac(Time * 1.25) < .60;
    Indicators[0]->SetVisibility(TurnSignal < 0 && bPulse);
    Indicators[1]->SetVisibility(TurnSignal > 0 && bPulse);
    const bool bMist = !bReducedMotion && Coach.Speed > 75.f;
    if (bMist) UpdateSpray(Coach, Time, Eye);
    Spray->SetVisibility(bMist);

    const double Motion = FMath::Clamp(Coach.Speed / 480., 0., 1.);
    const double Lift = .55 * Motion * FMath::Sin(Coach.Distance * .016) + .08 * FMath::Sin(Time * 8.);
    const double Roll = Motion * Coach.Steering * .025;
    const double Pitch = Coach.bBraking ? -.28 * Motion : 0.;
    Body->SetRelativeLocationAndRotation(FVector(0, 0, Lift), FRotator(Pitch, 0, Roll));
    const double Spin = -FMath::RadiansToDegrees(Coach.Distance / StormFleet::Radius);
    for (int32 I = 0; I < 4; ++I)
        Wheels[I]->SetRelativeRotation(FRotator(Spin, I >= 2 ? Coach.Steering : 0., 0));
    for (int32 Side = 0; Side < 2; ++Side)
        Doors[Side]->SetRelativeRotation(FRotator(0, (Side ? 86. : -86.) * Coach.Open, 0));
}
