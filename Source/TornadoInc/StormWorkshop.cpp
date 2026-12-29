#include "StormWorkshop.h"
#include "StormDebris.h"
#include "StormDebrisTypes.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Workshop
{
    constexpr int32 Columns = 12, Across = 24, Along = 24;
    constexpr int32 TrussCount = 7;
    constexpr double Width = 156., Run = 954., Drop = 238.5, Ridge = 808.;
    constexpr uint32 Oxide = 0x9b4232, Barn = 0x80342b, Chalk = 0xe1ceaa, Cedar = 0xbe8952;
    constexpr uint32 Oak = 0x8d5c38, Iron = 0x333839, Glass = 0x344349, Tin = 0xb4b5b1;
    constexpr uint32 Strap = 0xf1a641;
    // Keep a corridor around the sightline to the funnel. The smaller radius
    // for loose fragments preserves their apparent size while crossing the view.
    constexpr double CutRadius = 355., EdgeBuffer = 48.;

    // Sample the relative exposure of each eave at the start of the tear.
    // The live wind field takes over from this initial impulse at release.
    struct FPeelLoad
    {
        double Pressure;
        double Yield;
        double Seam;
        FVector Flow;

        static double YieldAt(int32 Id, int32 Seed)
        {
            return Id == Seed ? .94 : .5 + .5 * FMath::Sin(2.39 * Id + 1.23);
        }

        FPeelLoad(int32 Id, const FVector& Origin, int32 Seed)
        {
            const double Side = Id < Columns ? -1. : 1.;
            const FVector Offset = Origin - FVector((Id % Columns - 5.5) * Width, Side * Run, 0.);
            Pressure = FMath::Max(0., 1. - Offset.SizeSquared2D() / FMath::Square(3200.));
            // Uneven seam stiffness leaves some sheets creased and others nearly flat.
            Yield = YieldAt(Id, Seed);
            Seam = .5 + .5 * FMath::Sin(5.2 * Id + 2.4);
            const FVector In = Offset.GetSafeNormal2D();
            Flow = (In * .4 + FVector(In.Y, -In.X, 0.)) * Pressure;
        }

        static double Start(int32 Id, int32 Seed)
        {
            // The first corner pries loose before the crack travels down the rail
            // and across the ridge. The longest path still clears before frame loss.
            return Id == Seed ? 0. : .12 + .017 * FMath::Abs(Id % Columns - Seed) +
                (Id >= Columns ? .085 : 0.) + .02 * (1. - YieldAt(Id, Seed));
        }
    };

    FLinearColor Color(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
    }

    // One local template for the folded hold-down, its gasket, washer and
    // captive bolt. Duplicate it twice in a single section of each front sheet
    // so cutaways and post-physics motion also carry the hardware.
    struct FClip
    {
        TArray<FVector> Points, Normals;
        TArray<int32> Indices;
        TArray<FColor> Colors;
        int32 MovingStart;
        int32 Head;

        FClip()
        {
            auto Solid = [&](FVector Center, FVector Half, int32 Sides, uint32 Paint)
            {
                const FColor Tint = Color(Paint).ToFColor(false);
                const double Radius = Sides == 4 ? FMath::Sqrt(2.) : 1.;
                auto Edge = [&](int32 I)
                {
                    const double A = UE_DOUBLE_TWO_PI * (I + .5) / Sides;
                    return Center + FVector(FMath::Cos(A) * Half.X, FMath::Sin(A) * Half.Y, 0.) * Radius;
                };
                const FVector Height(0, 0, Half.Z);
                const int32 Start = Points.Num();
                for (int32 I = 0; I < Sides; ++I)
                {
                    const FVector A = Edge(I), B = Edge(I + 1);
                    const FVector N = ((B - A) ^ Height).GetSafeNormal();
                    const int32 J = Points.Num();
                    Points.Append({A - Height, A + Height, B + Height, B - Height, A - Height, A + Height});
                    Normals.Append({N, N, N, N, -FVector::UpVector, FVector::UpVector});
                    Indices.Append({J, J + 1, J + 2, J, J + 2, J + 3});
                    if (I > 1)
                        Indices.Append({Start + 4, J - 2, J + 4, Start + 5, J + 5, J - 1});
                }
                while (Colors.Num() < Points.Num()) Colors.Add(Tint);
            };
            Solid({0,-13,1.6}, {8,28,1.7}, 4, Iron);
            Solid({0,-41,-3}, {8,1.4,6.3}, 4, Iron);
            Solid({0,-36,-9}, {8,6,1.3}, 4, Tin);
            Solid({0,-26,3.7}, {5,12,.5}, 4, Tin);
            Solid({0,0,4.2}, {7.4,7.4,1.1}, 10, 0x161817);
            MovingStart = Points.Num();
            Solid({0,0,-2}, {2.2,2.2,8.}, 6, 0x795132);
            Solid({0,0,6.4}, {7.,7.,1.2}, 12, Chalk);
            Head = Points.Num() + 5;
            Solid({0,0,9.6}, {4.3,4.3,2.}, 6, 0x916129);
            const int32 Count = Points.Num();
            const int32 Faces = Indices.Num();
            for (int32 I = 0; I < Faces; ++I) Indices.Add(Indices[I] + Count);
            for (int32 I = 0; I < Count; ++I)
            {
                const FColor Tint = Colors[I];
                Colors.Add(Tint);
            }
        }
    };

    void Prepare(AActor* Owner, UPrimitiveComponent* Component)
    {
        Owner->AddInstanceComponent(Component);
        Component->SetupAttachment(Owner->GetRootComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetGenerateOverlapEvents(false);
    }
}

AStormWorkshop::AStormWorkshop()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Garage")));
    Debris = CreateDefaultSubobject<UStormDebris>(TEXT("PhysicalFragments"));
}

void AStormWorkshop::BeginPlay()
{
    Super::BeginPlay();
    using namespace Workshop;
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Steel = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Steel.M_Steel"));
    auto* Timber = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Timber.M_Timber"));
    auto Finish = [&](UMaterialInterface* Base, uint32 RGB)
    {
        auto* Material = UMaterialInstanceDynamic::Create(Base ? Base : Basic, this);
        Material->SetVectorParameterValue(TEXT("Color"), Workshop::Color(RGB));
        return Material;
    };

    TMap<uint32, UInstancedStaticMeshComponent*> Batches;
    ESection Group = ESection::Slab;
    auto Box = [&](FVector Center, FVector Span, uint32 Paint, FQuat Rotation = FQuat::Identity)
    {
        auto*& Batch = Batches.FindOrAdd(Paint);
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(this);
            Prepare(this, Batch);
            Batch->SetStaticMesh(Cube);
            const bool bMetal = Paint == Strap || Paint == Tin || Paint == Iron;
            Batch->SetMaterial(0, Finish(Paint == Glass ? Basic : bMetal ? Steel : Timber, Paint));
            Batch->RegisterComponent();
        }
        const FTransform Rest(Rotation, Center, Span * .01);
        Members.Add(FMember{Batch, Batch->AddInstance(Rest), Group, Rest, Rest, Paint == Strap});
    };
    auto Beam = [&](FVector A, FVector B, double Thickness, uint32 Paint)
    {
        Box((A + B) * .5, {(B - A).Size(), Thickness, Thickness}, Paint, (B - A).Rotation().Quaternion());
    };

    Box({0, 0, -7}, {1850, 1812, 20}, Iron);
    for (int32 Side : {-1, 1})
    {
        // The long faces have a sill, lap siding and contrasting corner boards.
        Group = Side < 0 ? ESection::Front : ESection::Rear;
        const double Y = Side * 891.;
        for (int32 I = -30; I <= 30; ++I)
        {
            const bool bDoor = Side < 0 && FMath::Abs(I) >= 4 && FMath::Abs(I) <= 24;
            const double Base = bDoor ? 412. : 10.;
            Box({I * 30., Y, (Base + 540.) * .5}, {29.8, 14, 540. - Base}, I % 4 ? Oxide : Barn);
            Box({I * 30. + 15., Y + Side * 8., (Base + 540.) * .5}, {4, 6, 540. - Base}, Barn);
        }
        Box({0, Side * 865., 477}, {1814, 29, 62}, Oak);
        Box({0, Side * 905., 523}, {1840, 16, 32}, Barn);
        Box({0, Side * 912., 546}, {1850, 18, 14}, Chalk);
        for (int32 I : {-1, 1})
        {
            const double X = I * 420.;
            Box({I * 900., Side * 905., 267}, {29, 20, 532}, Chalk);
            Box({I * 812., Side * 911., 492}, {21, 18, 146}, Strap);
            if (Side > 0) continue;
            // Paneled sliding doors, steel guides, rails and raised lights.
            Box({X, -896, 207}, {632, 14, 410}, Barn);
            for (int32 J : {-1, 1})
            {
                Box({X + J * 320., -910, 205}, {24, 22, 410}, Chalk);
                Box({X + J * 263., -925, 428}, {28, 16, 42}, Iron);
                Beam({X, -916, 54}, {X + J * 292., -916, 226}, 15, Oxide);
            }
            Box({X, -916, 422}, {692, 16, 14}, Iron);
            Box({X, -908, 299}, {562, 11, 132}, Chalk);
            Box({X, -917, 299}, {544, 9, 114}, Glass);
            for (int32 J = -2; J <= 2; ++J)
                Box({X + J * 91., -924, 299}, {6, 8, 119}, Chalk);
            Box({X, -924, 299}, {553, 8, 6}, Chalk);
            for (double Z : {22., 226., 376.}) Box({X, -911, Z}, {628, 16, 23}, Oxide);
            Box({X, -914, 201}, {17, 12, 400}, Oxide);
            Box({X + I * 31., -927, 131}, {8, 11, 34}, Iron);
            Box({X, -938, 481}, {64, 75, 13}, Iron);
            Box({X, -949, 472}, {53, 48, 8}, Chalk);
        }

        Group = Side < 0 ? ESection::West : ESection::East;
        for (int32 I = -30; I <= 30; ++I)
        {
            const double Top = 765. - FMath::Abs(I) * 7.5;
            Box({Side * 909., I * 29., Top * .5}, {18, 28.5, Top}, I % 5 ? Oxide : Barn);
        }
        for (int32 I : {-1, 1})
        {
            Beam({Side * 919., 0, 772}, {Side * 919., I * 940., 537}, 20, Chalk);
            Box({Side * 919., I * 443., 289}, {18, 330, 219}, Chalk);
            Box({Side * 932., I * 443., 289}, {13, 303, 190}, Glass);
            for (int32 J = -1; J <= 1; ++J)
                Box({Side * 941., I * 443. + J * 77., 289}, {9, 7, 193}, Chalk);
            Box({Side * 941., I * 443., 289}, {9, 303, 7}, Chalk);
        }
        for (int32 J = 0; J < 6; ++J)
            Box({Side * 925., 0, 601. + J * 17.}, {20, 147, 10}, Iron);
    }

    // Clear-span king-post trusses. Each lower chord rests on two posts.
    Trusses.SetNum(TrussCount);
    for (int32 Bay = -3; Bay <= 3; ++Bay)
    {
        const double X = Bay * 295.;
        const int32 Start = Members.Num();
        FTruss& Truss = Trusses[Bay + 3];
        for (int32 S : {-1, 1})
        {
            Group = S < 0 ? ESection::Front : ESection::Rear;
            if (S > 0 || Bay == 0 || FMath::Abs(Bay) == 3) Box({X, S * 865., 224}, {26, 26, 448}, Oak);
            Group = ESection::Truss;
            Beam({X, 0, 781}, {X, S * 948., 544}, 22, Cedar);
            Truss.Chords.Add(Members.Num() - 1);
            Beam({X, 0, 520}, {X, S * 444., 670}, 18, Oak);
            Beam({X, S * 444., 670}, {X, S * 630., 520}, 15, Cedar);
            Box({X, S * 858., 533}, {29, 92, 49}, Iron);
        }
        Box({X, 0, 520}, {22, 1770, 24}, Cedar);
        Truss.Chords.Add(Members.Num() - 1);
        Box({X, 0, 648}, {20, 20, 256}, Oak);
        Box({X, 0, 535}, {27, 82, 47}, Iron);
        for (int32 I = Start; I < Members.Num(); ++I)
            if (Members[I].Section == ESection::Truss) Members[I].Truss = Bay + 3;
    }
    Group = ESection::Rail;
    for (int32 I = -4; I <= 4; ++I)
        Box({0, I * 225., 799. - FMath::Abs(I) * 56.25}, {1850, 17, 13}, Oak);

    UMaterialInstanceDynamic* Finishes[] = {Finish(Steel, Tin), Finish(Steel, 0xa5a7a4), Finish(Steel, 0xaeb2af)};
    auto* Hardware = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Leaves.M_Leaves"));
    for (int32 I = 0; I < Columns * 2; ++I)
    {
        auto* Skin = NewObject<UProceduralMeshComponent>(this);
        Prepare(this, Skin);
        Skin->SetMaterial(0, Finishes[(I * 7 + I / 4) % 3]);
        if (I < Columns) Skin->SetMaterial(1, Hardware);
        Skin->RegisterComponent();
        Sheets.Add(FSheet{Skin});
        PeelOrder.Add(I);
    }
    BendRoof(0.f);
}

void AStormWorkshop::SetPhysical(bool bEnabled)
{
    if (bPhysical == bEnabled) return;
    ResetWorkshop();
    bPhysical = bEnabled;
}

void AStormWorkshop::ResetWorkshop()
{
    Debris->ResetBodies();
    bCutaway = false;
    FirstLane = INDEX_NONE;
    RoofLoad = {};
    PeelOrigin = FVector::ZeroVector;
    for (FSheet& Panel : Sheets)
    {
        if (Panel.bReleased) Panel.Skin->SetRelativeTransform(FTransform::Identity);
        Panel.bReleased = false;
        Panel.Flex = -1.f;
    }
    for (FTruss& Truss : Trusses)
    {
        Truss.bReleased = Truss.bMoved = false;
        Truss.Motion = FTransform::Identity;
    }
    BendRoof(0.f);
    DropFrame(0.f);
    bUpdateMembers = bUpdateView = true;
}

double AStormWorkshop::ClipLiftCm(int32 Region) const
{
    if (Region < 0 || Region >= FStormRoofLoad::Regions || Sheets.IsEmpty()) return 0.;
    double Peak = 0.;
    for (int32 I = Region * 4; I < Region * 4 + 4; ++I)
        if (!Sheets[I].bReleased) Peak = FMath::Max(Peak, Sheets[I].Lift);
    return Peak;
}

void AStormWorkshop::ReleaseSheet(int32 Id, const TArray<FVector>& Vertices)
{
    using namespace Workshop;
    FSheet& Panel = Sheets[Id];
    Panel.bReleased = true;
    if (FirstLane == INDEX_NONE) FirstLane = Id;
    // Average a crest and its adjacent troughs to recover the neutral surface.
    constexpr int32 Segments = 6;
    static_assert(Along >= Segments && Across == 24);
    auto Seam = [&](int32 Row)
    {
        const int32 At = Row * (Across + 1) + Across / 2;
        return Vertices[At] * .5 + (Vertices[At - 2] + Vertices[At + 2]) * .25;
    };
    Panel.Pivot = FVector::ZeroVector;
    for (int32 V = 0; V < Along; ++V) Panel.Pivot += (Seam(V) + Seam(V + 1)) * (.5 / Along);
    // Each strip can fold at a different seam. Spend the six collision boxes
    // where the released surface departs furthest from its straight chords.
    TArray<int32, TInlineAllocator<Segments + 1>> Stations{0, Along};
    while (Stations.Num() <= Segments)
    {
        double Worst = -1.;
        int32 Split = 0, Slot = 0;
        for (int32 I = 1; I < Stations.Num(); ++I)
        {
            const FVector A = Seam(Stations[I - 1]), B = Seam(Stations[I]);
            for (int32 V = Stations[I - 1] + 1; V < Stations[I]; ++V)
            {
                const double Error = FMath::PointDistToSegmentSquared(Seam(V), A, B);
                if (Error > Worst)
                {
                    Worst = Error;
                    Slot = I;
                    Split = V;
                }
            }
        }
        Stations.Insert(Split, Slot);
    }
    TArray<FStormShapeBox> Boxes;
    Boxes.Reserve(Segments);
    for (int32 I = 0; I < Segments; ++I)
    {
        const FVector A = Seam(Stations[I]);
        const FVector B = Seam(Stations[I + 1]);
        const FVector Mid = Seam((Stations[I] + Stations[I + 1]) / 2);
        const FVector Segment = B - A;
        const FVector Axis = Segment.GetSafeNormal();
        const FVector Gap = I == 0 ? Axis * 12. : FVector::ZeroVector;
        // Split the chord error equally across the inner and outer silhouette.
        const FVector Sag = (Mid - A) - Axis * FVector::DotProduct(Axis, Mid - A);
        Boxes.Add({(A + Gap + B + Sag) * .5 - Panel.Pivot, FVector(Width - 12., (Segment - Gap).Size(), 16.),
                   FRotationMatrix::MakeFromXY(FVector::ForwardVector, Segment).ToQuat()});
    }
    const double Side = Id < Columns ? -1. : 1.;
    const FPeelLoad Load(Id, PeelOrigin, SeedLane);
    // Broad, flatter strips catch more lift. More tightly curled strips roll
    // end over end as they unload. The crosswind twists them off their lanes.
    const double Lift = (1. - Load.Yield) * (1. + Load.Pressure);
    const double Burst = FMath::Sin(Id * 1.43);
    const FVector Velocity = Load.Flow * 315. + FVector(115. * FMath::Sin(Id * 4.1),
        Side * (750. + 213. * Burst + 105. * Load.Pressure), 375. + 246. * Lift + 104. * Burst);
    const FVector Spin(Side * (.92 - 3.2 * Load.Yield),
                       Load.Flow.X + (1.6 + Lift) * FMath::Sin(Id * 2.78 + .76),
                       1.24 * FMath::Cos(Id * 1.5) - Side * .73 * Load.Flow.X);
    const FTransform& Town = GetActorTransform();
    Debris->Release(Id, FTransform(Panel.Pivot) * Town, Boxes, Town.TransformVectorNoScale(Velocity),
                    Town.TransformVectorNoScale(Spin));
}

void AStormWorkshop::ReleaseTruss(int32 Bay)
{
    FTruss& Truss = Trusses[Bay];
    Truss.bReleased = true;
    // Derive collision and pivot directly from the two rafters and lower chord.
    Truss.Pivot = FVector::ZeroVector;
    double Weight = 0.;
    TArray<FStormShapeBox> Boxes;
    Boxes.Reserve(Truss.Chords.Num());
    for (int32 Index : Truss.Chords)
    {
        const FTransform& Part = Members[Index].Rest;
        const FVector Size = Part.GetScale3D() * 100.;
        const double Volume = Size.X * Size.Y * Size.Z;
        Truss.Pivot += Part.GetTranslation() * Volume;
        Weight += Volume;
        Boxes.Add({Part.GetTranslation(), Size, Part.GetRotation()});
    }
    Truss.Pivot /= Weight;
    for (FStormShapeBox& Box : Boxes) Box.Center -= Truss.Pivot;
    const FTransform& Town = GetActorTransform();
    Debris->Release(Sheets.Num() + Bay, FTransform(Truss.Pivot) * Town, Boxes,
                    Town.TransformVectorNoScale(FVector((Bay - 3) * 17., -44., -40.)),
                    Town.TransformVectorNoScale(FVector(.08 * FMath::Sin(Bay * 2.), Bay < 3 ? 1.1 : -1.1, 0.)));
}

void AStormWorkshop::BendRoof(float Seconds)
{
    using namespace Workshop;
    Released = 0;
    FirstFold = 0.f;
    const bool bAtRest = Seconds == 0.f && LastPeel == 0.f;
    LastPeel = Seconds;
    constexpr int32 Stride = Across + 1, Count = Stride * (Along + 1);
    TArray<FVector> Vertices, Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UVs;
    TArray<int32> Faces;
    static const FClip Fitting;
    TArray<FVector> ClipPoints, ClipNormals;
    Vertices.SetNumUninitialized(Count);
    Normals.SetNumUninitialized(Count);
    Tangents.SetNum(Count);
    const double Slope = FMath::Atan2(Drop, Run);
    const double Step = FMath::Sqrt(Run * Run + Drop * Drop) / Along;
    for (int32 I : PeelOrder)
    {
        FSheet& Panel = Sheets[I];
        if (Panel.bReleased)
        {
            ++Released;
            continue;
        }
        const int32 Lane = I % Columns;
        const double Side = I < Columns ? -1. : 1.;
        const float Flex = Side < 0 ? RoofLoad.Load[Lane / 4] : 0.f;
        if (bAtRest && Flex == Panel.Flex) continue;
        Panel.Flex = Flex;
        const FPeelLoad Load(I, PeelOrigin, SeedLane);
        const bool bLeader = I == SeedLane;
        const double Start = FPeelLoad::Start(I, SeedLane);
        const double Hinge = FMath::SmoothStep(0., .70, Seconds - Start);
        const double Air = FMath::Max(0., Seconds - Start - .70);
        if (Air > 0.) ++Released;
        if (!bPhysical && Air > 0. && FirstLane == INDEX_NONE) FirstLane = I;
        // Strong seams lift as a flat lever. Weak seams yield into a crease
        // whose position depends on the fastening row that tears first.
        const double Degrees = Hinge * (bPhysical ? 4. + FMath::Square(Load.Yield) * (108. + 18. * Load.Pressure) :
                                         125. + 12. * FMath::Sin(I * 2.1));
        const double Roll = bPhysical ? Hinge * (5. + (1. - Load.Yield) *
                                                 (12. + 33. * Load.Seam + 12. * Load.Pressure)) : 0.;
        if (bLeader && Air == 0.) FirstFold = float(Degrees);
        const double Launch = 360. + (I * 7 % 9) * 25.;
        const double Height = Ridge - 14. - 3. * (I % 6);
        const double Land = (Launch + FMath::Sqrt(Launch * Launch + 1960. * Height)) / 980.;
        // The QA reference follows the previous trajectory. Physical panels
        // instead freeze at release even if this step straddled the handoff.
        const double T = bPhysical ? 0. : FMath::Min(Air, Land);
        const double Travel = T / Land;
        const double Relax = FMath::SmoothStep(0., 1., Travel);
        const double Speed = 749. + 105. * FMath::Sin(I * 1.43);
        // Initial gust clears the eave before the panel loses altitude. Drag
        // reduces the horizontal drift as the sheet flattens.
        const double Drift = Speed * T * (1.9 - .9 * Travel);
        const FVector Anchor((Lane - 5.5) * Width + T * 168. * FMath::Sin(I * 4.1),
                             Side * Drift, Ridge + Launch * T - 490. * T * T);
        const FQuat Spin(FVector::UpVector, Travel * (.9 * FMath::Cos(I * 3.1) + .4));
        Panel.Bounds.Init();
        const double Spring = FMath::Square(double(Flex)) * (1. - Hinge);

        // Integrate each side seam in constant arc-length steps, anchored at the
        // ridge. A diagonal bend line starts at the exposed front corner.
        for (int32 U = 0; U <= Across; ++U)
        {
            const double X = double(U) / Across;
            // Tension evens out the diagonal as the last fastener lets go,
            // so a single rigid cross-section follows the full panel width.
            const double FromEdge = Lane < SeedLane || (bLeader && SeedLane > 5) ? 1. - X : X;
            const double BendStart = bPhysical ? FMath::Lerp(.78 + FromEdge * .12, .025 + .34 * Load.Seam, Hinge)
                                               : .78 - Hinge * .74 + FromEdge * .12;
            const double BendEnd = bPhysical ? FMath::Lerp(1.04, .46 + .43 * Load.Seam, Hinge) : 1.04 - Hinge * .36;
            FVector Seam((X - .5) * Width, 0, 0);
            for (int32 V = 0; V <= Along; ++V)
            {
                const double Distance = (V - .5) / Along;
                const double Curl = FMath::SmoothStep(BendStart, BendEnd, Distance);
                const double Bow = Spring * .235 * FMath::SmoothStep(.74, .99, Distance);
                const double Angle = FMath::Lerp(-Slope + Bow + FMath::DegreesToRadians(Roll + Degrees * Curl),
                                                  .035 * FMath::Sin(Distance * 11. + I), Relax);
                double Sin, Cos;
                FMath::SinCos(&Sin, &Cos, Angle);
                if (V > 0) Seam += FVector(0, Side * Cos, Sin) * Step;
                const double Rib = 2.3 * FMath::Cos(UE_TWO_PI * X * 6.);
                const FVector P = Anchor + Spin.RotateVector(Seam + FVector(0, -Side * Sin, Cos) * Rib);
                Vertices[V * Stride + U] = P;
                Panel.Bounds += P;
            }
        }
        const bool bCreate = Panel.Skin->GetNumSections() == 0;
        Faces.Reset();
        UVs.Reset();
        for (int32 V = 0; V <= Along; ++V)
        {
            for (int32 U = 0; U <= Across; ++U)
            {
                const int32 Id = V * Stride + U;
                const FVector DU = Vertices[Id + (U < Across)] - Vertices[Id - (U > 0)];
                const FVector DV = Vertices[Id + (V < Along) * Stride] - Vertices[Id - (V > 0) * Stride];
                Normals[Id] = (FVector::CrossProduct(DU, DV) * Side).GetSafeNormal();
                Tangents[Id] = FProcMeshTangent(DU.GetSafeNormal(), Side < 0);
                if (!bCreate) continue;
                UVs.Emplace(double(U) / Across, double(V) / Along);
                if (U == Across || V == Along) continue;
                const int32 B = Id + (Side < 0 ? 1 : Stride), C = Id + (Side < 0 ? Stride : 1);
                Faces.Append({Id, B, C, B, Id + Stride + 1, C});
            }
        }
        if (bCreate) Panel.Skin->CreateMeshSection(0, Vertices, Faces, Normals, UVs, {}, Tangents, false);
        else Panel.Skin->UpdateMeshSection(0, Vertices, Normals, {}, {}, Tangents);
        if (Side < 0)
        {
            // Index two crests one station back from the drip edge. The stem
            // draws out of the seat with load, leaving the washer on the sheet.
            ClipPoints.Reset(2 * Fitting.Points.Num());
            ClipNormals.Reset(2 * Fitting.Normals.Num());
            for (const int32 U : {4, Across - 4})
            {
                const int32 At = (Along - 1) * Stride + U;
                const FQuat Basis = FRotationMatrix::MakeFromZX(Normals[At], Vertices[At + 1] - Vertices[At - 1]).ToQuat();
                const double Stroke = 7. * Flex + 2. * Hinge;
                for (int32 J = 0; J < Fitting.Points.Num(); ++J)
                {
                    FVector P = Fitting.Points[J];
                    if (J >= Fitting.MovingStart) P.Z += Stroke;
                    const FVector Point = Vertices[At] + Basis.RotateVector(P);
                    ClipPoints.Add(Point);
                    ClipNormals.Add(Basis.RotateVector(Fitting.Normals[J]));
                    Panel.Bounds += Point;
                }
            }
            const double HeadZ = ClipPoints[Fitting.Head].Z;
            if (bCreate)
            {
                Panel.RestHeadZ = HeadZ;
                Panel.Skin->CreateMeshSection(1, ClipPoints, Fitting.Indices, ClipNormals, {}, Fitting.Colors, {}, false);
            }
            else Panel.Skin->UpdateMeshSection(1, ClipPoints, ClipNormals, {}, {}, {});
            Panel.Lift = HeadZ - Panel.RestHeadZ;
        }
        if (bPhysical && Air > 0.) ReleaseSheet(I, Vertices);
    }
}

void AStormWorkshop::DropFrame(float Seconds)
{
    LastFall = Seconds;
    if (bPhysical && Seconds > 0.f)
    {
        for (int32 I = 0; I < Trusses.Num(); ++I)
            if (!Trusses[I].bReleased && Seconds >= .04 * I) ReleaseTruss(I);
    }
    for (FMember& Part : Members)
    {
        if (Part.Truss != INDEX_NONE && Trusses[Part.Truss].bReleased) continue;
        Part.Pose = Part.Rest;
        if (Part.Section == ESection::Slab || Seconds <= 0) continue;
        const FVector P = Part.Rest.GetTranslation();
        const double Bay = FMath::RoundToDouble(P.X / 295.);
        FVector Pivot, Drift;
        FVector Axis = FVector::ForwardVector;
        double Delay, Roll;
        if (Part.Section == ESection::Truss || Part.Section == ESection::Rail)
        {
            // A falling truss keeps its diagonals until the bottom chord lands.
            const bool bRail = Part.Section == ESection::Rail;
            Axis = FVector::RightVector;
            Delay = bRail ? .36 : .04 * (Bay + 3.);
            const double Height = bRail ? P.Z : 520.;
            Pivot = FVector(P.X, 0, Height);
            Roll = bRail ? 0. : 1.42 * (Bay < 0. ? 1. : -1.);
            const double Drop = FMath::Max(0., Seconds - Delay);
            Drift = FVector(0, 0, -FMath::Min(Height - (bRail ? 118. + FMath::Abs(P.Y) * .032 : 82.), 490. * Drop * Drop));
        }
        else
        {
            const bool bEnd = Part.Section == ESection::West || Part.Section == ESection::East;
            const double Sign = Part.Section == ESection::West || Part.Section == ESection::Front ? -1. : 1.;
            Delay = bEnd ? .24 : Sign > 0 ? .15 : 0.;
            Pivot = bEnd ? FVector(Sign * 910., 0, 0) : FVector(0, Sign * 891., 0);
            Axis = bEnd ? FVector::RightVector : FVector::ForwardVector;
            Roll = -Sign * 1.51;
            Drift = FVector(0, 0, bEnd ? 52. : 54.);
        }
        const double Progress = FMath::SmoothStep(0., 1.08, Seconds - Delay);
        const FQuat Rotation(Axis, Roll * Progress);
        Part.Pose.SetRotation(Rotation * Part.Rest.GetRotation());
        Part.Pose.SetTranslation(Pivot + Rotation.RotateVector(P - Pivot) +
            Drift * (Part.Section == ESection::Truss || Part.Section == ESection::Rail ? 1. : Progress));
    }
}

void AStormWorkshop::UpdateWorkshop(int32 Stage, float PeelTime, float FallTime, bool bStraps,
                                    const FVector& Eye, const FVector& Ground, const FStormRoofLoad& Load)
{
    const float Peel = Stage >= 1 ? FMath::Min(PeelTime, bPhysical ? 1.15f : 3.9f) : 0.f;
    const float Fall = Stage >= 2 ? FMath::Min(FallTime, 1.8f) : 0.f;
    if (Peel < LastPeel || Fall < LastFall) ResetWorkshop();
    bool bChanged = LastPeel != Peel;
    for (int32 I = 0; I < FStormRoofLoad::Regions; ++I) bChanged |= Load.Load[I] != RoofLoad.Load[I];
    RoofLoad = Load;
    if (LastPeel == 0.f && Peel > 0.f)
    {
        PeelOrigin = GetActorTransform().InverseTransformPosition(Load.Origin);
        const int32 Region = FMath::Clamp(Load.Failed, 0, FStormRoofLoad::Regions - 1);
        SeedLane = FMath::Clamp(FMath::FloorToInt(PeelOrigin.X / Workshop::Width + 6.), Region * 4, Region * 4 + 3);
        // A long frame can cross several thresholds. Hand bodies to Chaos in
        // tear order even when all of them first become visible on one tick.
        PeelOrder.Sort([this](int32 A, int32 B)
        {
            return Workshop::FPeelLoad::Start(A, SeedLane) < Workshop::FPeelLoad::Start(B, SeedLane);
        });
    }
    bUpdateView |= bChanged || bStrapped != bStraps;
    bUpdateMembers |= LastFall != Fall;
    if (bChanged) BendRoof(Peel);
    if (LastFall != Fall) DropFrame(Fall);
    const FVector From = GetActorTransform().InverseTransformPosition(Eye);
    const FVector To = GetActorTransform().InverseTransformPosition(Ground);
    bUpdateView |= !From.Equals(ViewFrom) || !To.Equals(ViewTo);
    ViewFrom = From;
    ViewTo = To;
    bStrapped = bStraps;
}

bool AStormWorkshop::HasWideCutaway() const
{
    // Inspect the actual intact presentation after the post-physics tick.
    // Leave room for both the base and some of the spray on either side.
    if (!bCutaway || LastPeel != 0.f || LastFall != 0.f) return false;
    constexpr double Margin = 280.;
    int32 Hidden = 0;
    for (const FSheet& Panel : Sheets)
    {
        if (!Panel.Skin->IsVisible()) ++Hidden;
        else if (FMath::LineBoxIntersection(Panel.Bounds.ExpandBy(Margin), ViewFrom, ViewTo, ViewTo - ViewFrom))
            return false;
    }
    for (const FMember& Part : Members)
    {
        if (Part.Section == ESection::Slab || Part.bHidden) continue;
        const FVector A = Part.Pose.InverseTransformPositionNoScale(ViewFrom);
        const FVector B = Part.Pose.InverseTransformPositionNoScale(ViewTo);
        const FVector Half = Part.Pose.GetScale3D() * 50. + FVector(Margin);
        if (FMath::LineBoxIntersection(FBox(-Half, Half), A, B, B - A)) return false;
    }
    return Hidden >= 4 && Hidden < Sheets.Num();
}

void AStormWorkshop::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Only widen the cutaway when the standing building crosses the line
    // of sight. Keep the workshop in frame on the usual street approach.
    const FBox Building(FVector(-940, -955, 0), FVector(940, 955, 810));
    if (bUpdateView || bUpdateMembers)
    {
        const bool bCover = LastFall == 0.f && FMath::LineBoxIntersection(
            Building.ExpandBy(bCutaway ? Workshop::EdgeBuffer : 0.), ViewFrom, ViewTo, ViewTo - ViewFrom);
        bUpdateView |= bCover != bCutaway;
        bCutaway = bCover;
    }
    // Keep the vertex and instance data in their original workshop coordinates.
    // After the solver runs, apply only the change from each release pose.
    const FTransform& Town = GetActorTransform();
    auto Moved = [&](int32 Id, const FVector& Pivot, FTransform& Motion)
    {
        FTransform World;
        if (!Debris->Pose(Id, World)) return false;
        const FTransform Next = FTransform(-Pivot) * World.GetRelativeTransform(Town);
        if (Motion.Equals(Next, 1.e-6)) return false;
        Motion = Next;
        return true;
    };
    for (int32 I = 0; I < Sheets.Num(); ++I)
    {
        const FSheet& Panel = Sheets[I];
        FTransform Motion = Panel.Skin->GetRelativeTransform();
        const bool bMoved = Panel.bReleased && Moved(I, Panel.Pivot, Motion);
        if (bMoved) Panel.Skin->SetRelativeTransform(Motion);
        if (!bMoved && !bUpdateView) continue;
        const FVector A = Motion.InverseTransformPositionNoScale(ViewFrom);
        const FVector B = Motion.InverseTransformPositionNoScale(ViewTo);
        const bool bWide = bCutaway && !Panel.bReleased;
        const double Padding = bWide ? Workshop::CutRadius : 16.;
        const double Extra = bWide ? Workshop::EdgeBuffer : 14.;
        const FBox Bounds = Panel.Bounds.ExpandBy(Padding + (Panel.Skin->IsVisible() ? 0. : Extra));
        const bool bHide = FMath::LineBoxIntersection(Bounds, A, B, B - A);
        if (bHide == Panel.Skin->IsVisible()) Panel.Skin->SetVisibility(!bHide);
    }
    bool bMovingTruss = false;
    for (int32 I = 0; I < Trusses.Num(); ++I)
    {
        FTruss& Truss = Trusses[I];
        Truss.bMoved = Truss.bReleased && Moved(Sheets.Num() + I, Truss.Pivot, Truss.Motion);
        bMovingTruss |= Truss.bMoved;
    }
    if (!bMovingTruss && !bUpdateView && !bUpdateMembers) return;

    // Keep the floor as a footprint and clip only the members in front of the eye.
    const FBox Envelope(FVector(-1000, -1580, -100), FVector(1000, 1580, 950));
    const bool bNear = FMath::LineBoxIntersection(Envelope, ViewFrom, ViewTo, ViewTo - ViewFrom);
    TSet<UInstancedStaticMeshComponent*> Dirty;
    for (FMember& Part : Members)
    {
        const bool bDetached = Part.Truss != INDEX_NONE && Trusses[Part.Truss].bReleased;
        const bool bMoved = bDetached ? Trusses[Part.Truss].bMoved : bUpdateMembers;
        if (!bMoved && !bUpdateView) continue;
        if (bDetached && bMoved) Part.Pose = Part.Rest * Trusses[Part.Truss].Motion;
        bool bHide = Part.bStrap && !bStrapped;
        if (!bHide && (bNear || bDetached) && Part.Section != ESection::Slab)
        {
            const FVector A = Part.Pose.InverseTransformPositionNoScale(ViewFrom);
            const FVector B = Part.Pose.InverseTransformPositionNoScale(ViewTo);
            const double Padding = bCutaway ? Workshop::CutRadius : 19.;
            const double Extra = bCutaway ? Workshop::EdgeBuffer : 15.;
            const FVector Half = Part.Pose.GetScale3D() * 50. + FVector(Padding + (Part.bHidden ? Extra : 0.));
            bHide = FMath::LineBoxIntersection(FBox(-Half, Half), A, B, B - A);
        }
        if (!bMoved && Part.bHidden == bHide) continue;
        Part.bHidden = bHide;
        const FTransform Hidden(FQuat::Identity, FVector(0, 0, -10000), FVector(.001));
        Part.Batch->UpdateInstanceTransform(Part.Index, bHide ? Hidden : Part.Pose, false, false, true);
        Dirty.Add(Part.Batch);
    }
    for (auto* Batch : Dirty) Batch->MarkRenderStateDirty();
    bUpdateMembers = bUpdateView = false;
}
