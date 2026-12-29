#include "StormCrowd.h"

#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

namespace Crowd
{
    enum EJoint { Coat, Head, Thigh, Shin = Thigh + 2, Shoe = Shin + 2, Sleeve = Shoe + 2,
                  Cuff = Sleeve + 2, JointCount = Cuff + 2 };

    struct FOutfit
    {
        uint32 Jacket, Jeans, Skin, Hair;
        double Height, Build;
        bool bPack, bCap;
    };

    constexpr FOutfit Wardrobe[] = {
        {0xdca035, 0x344153, 0xac6944, 0x392922, 1.02, 1.05, true,  false},
        {0x297880, 0x263040, 0xf1bc94, 0x92482c,  .92,  .94, false, false},
        {0x993729, 0x4a5868, 0x79452e, 0x1e1920, 1.06, 1.12, false, true},
        {0xe6dfc6, 0x5b453c, 0xcc8557, 0x362223,  .97, 1.00, true,  false},
        {0x52603e, 0x29292d, 0xd39168, 0xaba090,  .96, 1.13, false, false},
        {0x356398, 0x716653, 0x885139, 0x221722, 1.01,  .98, false, true},
        {0x934060, 0x38475f, 0xb3704f, 0x291f1f,  .95, 1.04, false, false},
        {0xb66232, 0x2d3335, 0xf2b886, 0x503526, 1.05, 1.15, true,  true},
        {0x82a2a9, 0x343042, 0x915d43, 0x372720, 1.00,  .96, false, false},
        {0x303c59, 0x776752, 0xe3a579, 0xe1c190,  .91,  .96, true,  false},
        {0x97a952, 0x253442, 0xac6c48, 0x262128, 1.04, 1.07, false, true},
        {0xcf5237, 0x444547, 0xe4b899, 0x5c4634,  .99, 1.01, true,  false}
    };
    static_assert(UE_ARRAY_COUNT(Wardrobe) == StormRoad::Population);

    struct FRing
    {
        double Z, Depth, Width;
        double X = 0, Y = 0;
    };
}

AStormCrowd::AStormCrowd()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Residents")));
}

void AStormCrowd::BeginPlay()
{
    Super::BeginPlay();
    // The district's matte vertex color material has no wind displacement.
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Leaves.M_Leaves"));
    for (int32 I = 0; I < StormRoad::Population; ++I)
        Residents[I].Build(this, Material, I);
}

void AStormCrowd::FResident::Build(AActor* CrowdOwner, UMaterialInterface* Material, int32 Id)
{
    using namespace Crowd;
    TArray<int32> Faces;
    TArray<FColor> Colors;
    // Stack elliptical cross sections in each joint's local frame. Only positions and
    // normals change during play. End caps keep the silhouette closed on bent joints.
    auto Form = [&](int32 Joint, uint32 RGB, std::initializer_list<FRing> Rings)
    {
        const FColor Shade = FLinearColor::FromSRGBColor(
            FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB))).ToFColor(false);
        constexpr int32 Sides = 8;
        const int32 Start = Rest.Num();
        const int32 Last = int32(Rings.size()) - 1;
        for (int32 L = 0; L <= Last; ++L)
        {
            const FRing& R = Rings.begin()[L];
            const FRing& Prev = Rings.begin()[FMath::Max(0, L - 1)];
            const FRing& Next = Rings.begin()[FMath::Min(Last, L + 1)];
            for (int32 I = 0; I < Sides; ++I)
            {
                const double Angle = UE_DOUBLE_TWO_PI * I / Sides;
                const double X = FMath::Cos(Angle), Y = FMath::Sin(Angle);
                const FVector Along((Next.Depth - Prev.Depth) * X + Next.X - Prev.X,
                                    (Next.Width - Prev.Width) * Y + Next.Y - Prev.Y, Next.Z - Prev.Z);
                const FVector Around(-R.Depth * Y, R.Width * X, 0);
                Rest.Add({{R.X + R.Depth * X, R.Y + R.Width * Y, R.Z}, (Around ^ Along).GetSafeNormal(), Joint});
                Colors.Add(Shade);
                if (L == Last) continue;
                const int32 A = Start + L * Sides + I, B = Start + L * Sides + (I + 1) % Sides;
                Faces.Append({A, A + Sides, B, B, A + Sides, B + Sides});
            }
        }
        const int32 End = Start + Last * Sides;
        for (int32 I = 1; I < Sides - 1; ++I)
            Faces.Append({Start, Start + I, Start + I + 1, End, End + I + 1, End + I});
    };

    const FOutfit& Style = Wardrobe[Id];
    constexpr uint32 Rubber = 0x242829, Canvas = 0x3b4751, Trim = 0xebe1c8;
    Form(Coat, Style.Jacket, {{-8,12,18}, {0,15,19}, {16,13,17}, {36,15,21}, {47,13,22}, {54,8,11}});
    Form(Coat, Rubber, {{0,1,1,15}, {16,1,1,13}, {36,1,1,15}, {47,1,1,13}});
    Form(Coat, Style.Hair, {{47,14,15,-2}, {54,12,13,-1}, {57,9,10}});
    if (Style.bPack)
    {
        Form(Coat, Canvas, {{4,6,12,-17}, {10,10,16,-18}, {40,10,17,-18}, {49,6,11,-16}});
        Form(Coat, Trim, {{20,1,12,-28}, {24,1,12,-28}});
        for (double Y : {-12., 12.})
            Form(Coat, Canvas, {{12,2,2,9,Y}, {36,2,3,12,Y}, {50,3,3,8,Y}, {53,8,3,0,Y}});
    }

    Form(Head, Style.Skin, {{-4,6,6}, {5,6,6}, {7,9,8,2}, {17,11,9,1}, {26,7,7}});
    Form(Head, Style.Skin, {{12,2,2,11}, {14,3,2,11}, {18,1,1,11}});
    Form(Head, Style.Hair, {{6,4,7,-6}, {16,7,10,-4}, {21,12,10}, {26,9,9}, {29,4,4}});
    if (Style.bCap)
    {
        Form(Head, Canvas, {{20,13,11}, {26,11,10}, {30,5,5}});
        Form(Head, Canvas, {{19,9,9,10}, {21,10,9,10}});
    }
    else if (Id % 3)
        Form(Head, Style.Hair, {{-1,4,5,-13}, {4,6,8,-13}, {17,5,7,-10}});

    for (int32 I = 0; I < 2; ++I)
    {
        Form(Thigh + I, Style.Jeans, {{-47,6,6}, {-39,8,7}, {-15,10,9}, {3,11,10}});
        Form(Shin + I, Style.Jeans, {{-44,7,6}, {-37,6,6}, {-13,8,7,-1}, {2,7,7}});
        Form(Shoe + I, Rubber, {{-7,14,6,6}, {-2,14,6,6}, {5,8,6,1}});
        Form(Shoe + I, Trim, {{-8,14,6,6}, {-6,14,6,6}});
        Form(Sleeve + I, Style.Jacket, {{-33,6,6}, {-25,7,7}, {-4,9,8}, {4,7,7}, {7,3,4}});
        Form(Cuff + I, Style.Jacket, {{-26,5,5}, {-18,6,6}, {-6,7,7}, {3,6,6}});
        Form(Cuff + I, Style.Skin, {{-38,3,3}, {-32,5,4}, {-24,4,4}});
    }

    Skin = NewObject<UProceduralMeshComponent>(CrowdOwner);
    CrowdOwner->AddInstanceComponent(Skin);
    Skin->SetupAttachment(CrowdOwner->GetRootComponent());
    Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Skin->SetCanEverAffectNavigation(false);
    Skin->SetGenerateOverlapEvents(false);
    Skin->SetVisibility(false);
    Skin->SetMaterial(0, Material);
    for (const FBindPoint& P : Rest)
    {
        Vertices.Add(P.Point);
        Normals.Add(P.Normal);
    }
    Skin->CreateMeshSection(0, Vertices, Faces, Normals, {}, Colors, {}, false);
    Skin->RegisterComponent();
}

void AStormCrowd::FResident::Pose(const FStormPerson& Person, int32 Id, double Time)
{
    using namespace Crowd;
    const FOutfit& Style = Wardrobe[Id];
    const double Seed = Id * 2.39996;
    const double Move = FMath::Clamp(Person.Speed / 110., 0., 1.);
    const double Run = FMath::Clamp((Person.Speed - 155.) / 165., 0., 1.);
    const double Alert = Person.Alert;
    const double Idle = FMath::Sin(Seed + Time * (1.8 + .13 * (Id % 5))) * (1. - Move);
    const double Cycle = FMath::Frac(Person.Distance / (148. * Style.Height) + Id * .38197);
    const double Swing = FMath::Cos(Cycle * UE_DOUBLE_TWO_PI) * Move;
    const double Lift = FMath::Square(FMath::Sin(Cycle * UE_DOUBLE_TWO_PI));
    const FVector Hips(0, Idle * 2.1 + Swing * 1.7, 94. - Alert * 5. + Idle * .55
        - Move * (8. - Lift * 6. + Run * 4.));
    const double Lean = -4. - 4. * Move - 12. * Run - 14. * Alert + Idle;
    FTransform Bones[JointCount];
    Bones[Coat] = FTransform(FRotator(Lean, -Swing * 10., Idle * 3.), Hips);
    const double Look = FMath::Sin(Time * 1.19 + Seed) * (1. - Move) * 28.;
    Bones[Head] = FTransform(FRotator(-Lean * .65 - Alert * 12., Look, 0.), FVector(0, 0, 52)) * Bones[Coat];

    double Reach = 0.;
    if (Person.State == EStormJourney::Boarding)
    {
        const FVector Door = FVector(StormRoad::Stops[Id / 6], StormRoad::Lane, 0) + StormRoad::Door;
        Reach = FMath::Clamp(1. - FVector::Dist2D(Person.Feet, Door) / 120., 0., 1.);
    }
    for (int32 I = 0; I < 2; ++I)
    {
        // Linear travel during ground contact cancels forward motion. The returning
        // foot clears the ground on a smooth arc. Solve both leg segments to the ankle.
        const double Side = I ? 1. : -1.;
        const double Phase = FMath::Frac(Cycle + .5 * I);
        const double Return = FMath::Max(0., 2. * Phase - 1.);
        const double Arc = FMath::Sin(Return * UE_DOUBLE_PI);
        const double Step = Phase < .5 ? 37. - Phase * 148. : -37. * FMath::Cos(Return * UE_DOUBLE_PI);
        const FVector Ankle(Step * Move + Side * 5. * (1. - Move), Side * (11. - Move * 3.),
                             8. + Arc * (11. + 16. * Run) * Move);
        const FVector Hip = Hips + FVector(0, Side * 9., 0);
        const FVector Leg = Ankle - Hip;
        const double Bend = FMath::Sqrt(FMath::Max(0., 43.5 * 43.5 - Leg.SizeSquared() * .25));
        const FVector Knee = Hip + Leg * .5 + (Leg ^ FVector::RightVector).GetSafeNormal() * Bend;
        auto Segment = [](FVector A, FVector B)
        {
            return FTransform(FQuat::FindBetweenNormals(-FVector::UpVector, (B - A).GetSafeNormal()), A);
        };
        Bones[Thigh + I] = Segment(Hip, Knee);
        Bones[Shin + I] = Segment(Knee, Ankle);
        Bones[Shoe + I] = FTransform(FRotator(-Arc * 30. * Run, Side * 5., 0), Ankle);

        const double Shield = I == (Id % 2) ? Alert : 0.;
        const double Hand = I ? Reach : 0.;
        const double Arm = FMath::Lerp(Side * Swing * (24. + 27. * Run) - 9. + Idle * 5.,
                                       84. - Lean - 13. * Hand, FMath::Max(Shield, Hand));
        const double Elbow = FMath::Lerp(23. + Run * 52. + Idle * 10., 87. - Hand * 61.,
                                         FMath::Max(Shield, Hand));
        Bones[Sleeve + I] = FTransform(FRotator(Arm, 0, -Side * 8.), FVector(0, Side * 20., 44)) * Bones[Coat];
        Bones[Cuff + I] = FTransform(FRotator(Elbow, 0, Side * (8. + Shield * 38.)),
                                     FVector(0, 0, -30)) * Bones[Sleeve + I];
    }

    for (int32 I = 0; I < Rest.Num(); ++I)
    {
        const FBindPoint& P = Rest[I];
        Vertices[I] = Bones[P.Joint].TransformPosition(P.Point);
        Normals[I] = Bones[P.Joint].TransformVectorNoScale(P.Normal);
    }
    Skin->SetWorldTransform(FTransform(FRotator(0, Person.Yaw, 0), Person.Feet,
                                       FVector(Style.Height, Style.Build, Style.Height)));
    Skin->UpdateMeshSection(0, Vertices, Normals, {}, {}, {});
}

void AStormCrowd::Present(TConstArrayView<FStormPerson> People, double Time, bool bVisible)
{
    if (!bVisible)
    {
        SetActorHiddenInGame(true);
        LastTime = -1.;
        return;
    }
    if (Time > 0. && Time == LastTime) return;
    LastTime = Time;
    SetActorHiddenInGame(false);
    for (int32 I = 0; I < StormRoad::Population; ++I)
    {
        FResident& Resident = Residents[I];
        const bool bOnFoot = People.IsValidIndex(I) && People[I].State != EStormJourney::Aboard
            && People[I].State != EStormJourney::Sheltered;
        if (bOnFoot) Resident.Pose(People[I], I, Time);
        if (Resident.Skin->IsVisible() != bOnFoot) Resident.Skin->SetVisibility(bOnFoot);
    }
}
