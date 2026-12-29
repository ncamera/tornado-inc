#include "StormWorkshop.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Workshop
{
    constexpr int32 Columns = 12, Across = 24, Along = 24;
    constexpr double Width = 156., Run = 954., Drop = 238.5, Ridge = 808.;
    constexpr uint32 Oxide = 0x9b4232, Barn = 0x80342b, Chalk = 0xe1ceaa, Cedar = 0xbe8952;
    constexpr uint32 Oak = 0x8d5c38, Iron = 0x333839, Glass = 0x344349, Tin = 0xb4b5b1;
    constexpr uint32 Strap = 0xf1a641;

    FLinearColor Color(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
    }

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
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Garage")));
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
    for (int32 Bay = -3; Bay <= 3; ++Bay)
    {
        const double X = Bay * 295.;
        for (int32 S : {-1, 1})
        {
            Group = S < 0 ? ESection::Front : ESection::Rear;
            if (S > 0 || Bay == 0 || FMath::Abs(Bay) == 3) Box({X, S * 865., 224}, {26, 26, 448}, Oak);
            Group = ESection::Truss;
            Beam({X, 0, 781}, {X, S * 948., 544}, 22, Cedar);
            Beam({X, 0, 520}, {X, S * 444., 670}, 18, Oak);
            Beam({X, S * 444., 670}, {X, S * 630., 520}, 15, Cedar);
            Box({X, S * 858., 533}, {29, 92, 49}, Iron);
        }
        Box({X, 0, 520}, {22, 1770, 24}, Cedar);
        Box({X, 0, 648}, {20, 20, 256}, Oak);
        Box({X, 0, 535}, {27, 82, 47}, Iron);
    }
    Group = ESection::Rail;
    for (int32 I = -4; I <= 4; ++I)
        Box({0, I * 225., 799. - FMath::Abs(I) * 56.25}, {1850, 17, 13}, Oak);

    UMaterialInstanceDynamic* Finishes[] = {Finish(Steel, Tin), Finish(Steel, 0xa5a7a4), Finish(Steel, 0xaeb2af)};
    for (int32 I = 0; I < Columns * 2; ++I)
    {
        auto* Skin = NewObject<UProceduralMeshComponent>(this);
        Prepare(this, Skin);
        Skin->SetMaterial(0, Finishes[(I * 7 + I / 4) % 3]);
        Skin->RegisterComponent();
        Sheets.Add(FSheet{Skin});
    }
    BendRoof(0.f);
}

void AStormWorkshop::BendRoof(float Seconds)
{
    using namespace Workshop;
    Released = 0;
    FirstFold = 0.f;
    LastPeel = Seconds;
    constexpr int32 Stride = Across + 1, Count = Stride * (Along + 1);
    TArray<FVector> Vertices, Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UVs;
    TArray<int32> Faces;
    Vertices.SetNumUninitialized(Count);
    Normals.SetNumUninitialized(Count);
    Tangents.SetNum(Count);
    const double Slope = FMath::Atan2(Drop, Run);
    const double Step = FMath::Sqrt(Run * Run + Drop * Drop) / Along;
    for (int32 I = 0; I < Sheets.Num(); ++I)
    {
        FSheet& Panel = Sheets[I];
        const int32 Lane = I % Columns;
        const double Side = I < Columns ? -1. : 1.;
        const double Start = Lane * .021 + (Side > 0 ? .15 : 0.);
        const double Hinge = FMath::SmoothStep(0., .75, Seconds - Start);
        const double Air = FMath::Max(0., Seconds - Start - .75);
        if (Air > 0.) ++Released;
        const double Degrees = Hinge * (125. + 12. * FMath::Sin(I * 2.1));
        if (I == 0 && Air == 0.) FirstFold = float(Degrees);
        const double Launch = 360. + (I * 7 % 9) * 25.;
        const double Height = Ridge - 14. - 3. * (I % 6);
        const double Land = (Launch + FMath::Sqrt(Launch * Launch + 1960. * Height)) / 980.;
        const double T = FMath::Min(Air, Land);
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

        // Integrate each side seam in constant arc-length steps, anchored at the
        // ridge. A diagonal bend line starts at the exposed front corner.
        for (int32 U = 0; U <= Across; ++U)
        {
            const double X = double(U) / Across;
            FVector Seam((X - .5) * Width, 0, 0);
            for (int32 V = 0; V <= Along; ++V)
            {
                const double Distance = (V - .5) / Along;
                const double Curl = FMath::SmoothStep(.78 - Hinge * .74 + X * .12, 1.04 - Hinge * .36, Distance);
                const double Angle = FMath::Lerp(-Slope + FMath::DegreesToRadians(Degrees) * Curl,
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
    }
}

void AStormWorkshop::DropFrame(float Seconds)
{
    LastFall = Seconds;
    for (FMember& Part : Members)
    {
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
                                    const FVector& Eye, const FVector& Ground)
{
    const float Peel = Stage >= 1 ? FMath::Min(PeelTime, 3.9f) : 0.f;
    const float Fall = Stage >= 2 ? FMath::Min(FallTime, 1.8f) : 0.f;
    if (LastPeel != Peel) BendRoof(Peel);
    const bool bMoved = LastFall != Fall;
    if (bMoved) DropFrame(Fall);

    const FVector From = GetActorTransform().InverseTransformPosition(Eye);
    const FVector To = GetActorTransform().InverseTransformPosition(Ground);
    for (const FSheet& Panel : Sheets)
    {
        const FBox Bounds = Panel.Bounds.ExpandBy(Panel.Skin->IsVisible() ? 16. : 30.);
        const bool bHide = FMath::LineBoxIntersection(Bounds, From, To, To - From);
        if (bHide == Panel.Skin->IsVisible()) Panel.Skin->SetVisibility(!bHide);
    }

    // Keep the floor as a footprint and clip only the members in front of the eye.
    const FBox Envelope(FVector(-1000, -1580, -100), FVector(1000, 1580, 950));
    const bool bNear = FMath::LineBoxIntersection(Envelope, From, To, To - From);
    TSet<UInstancedStaticMeshComponent*> Dirty;
    for (FMember& Part : Members)
    {
        bool bHide = Part.bStrap && !bStraps;
        if (!bHide && bNear && Part.Section != ESection::Slab)
        {
            const FVector A = Part.Pose.InverseTransformPositionNoScale(From);
            const FVector B = Part.Pose.InverseTransformPositionNoScale(To);
            const FVector Half = Part.Pose.GetScale3D() * 50. + FVector(Part.bHidden ? 34. : 19.);
            bHide = FMath::LineBoxIntersection(FBox(-Half, Half), A, B, B - A);
        }
        if (!bMoved && Part.bHidden == bHide) continue;
        Part.bHidden = bHide;
        const FTransform Hidden(FQuat::Identity, FVector(0, 0, -10000), FVector(.001));
        Part.Batch->UpdateInstanceTransform(Part.Index, bHide ? Hidden : Part.Pose, false, false, true);
        Dirty.Add(Part.Batch);
    }
    for (auto* Batch : Dirty) Batch->MarkRenderStateDirty();
}
