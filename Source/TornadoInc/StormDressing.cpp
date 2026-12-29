#include "StormDressing.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshAttributes.h"

namespace Prairie
{
    // The fast mesh builder packs sRGB bytes. VertexColor reads the packed bytes as linear.
    FVector4f Pigment(uint32 RGB, float Gain)
    {
        FLinearColor Linear = FLinearColor::FromSRGBColor(
            FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB), 255)) * Gain;
        Linear.A = 1;
        return FVector4f(FLinearColor::FromSRGBColor(Linear.ToFColor(false)));
    }

    struct FPlant
    {
        FMeshDescription Mesh;
        FStaticMeshAttributes Attr{Mesh};
        FPolygonGroupID Slot;
        FRandomStream Seed;

        explicit FPlant(int32 Variant) : Seed(Variant)
        {
            Attr.Register();
            Attr.GetVertexInstanceUVs().SetNumChannels(1);
            Slot = Mesh.CreatePolygonGroup();
            Attr.GetPolygonGroupMaterialSlotNames()[Slot] = TEXT("Plant");
        }

        void Face(FVector A, FVector B, FVector C, FVector4f Tint)
        {
            const FVector3f Normal = FVector3f((C - A) ^ (B - A)).GetSafeNormal();
            const FVector3f Tangent = FVector3f(B - A).GetSafeNormal();
            const FVector Points[] = {A, B, C};
            FVertexInstanceID Corners[3];
            for (int32 I = 0; I < 3; ++I)
            {
                const FVertexID V = Mesh.CreateVertex();
                Attr.GetVertexPositions()[V] = FVector3f(Points[I]);
                const FVertexInstanceID W = Mesh.CreateVertexInstance(V);
                Attr.GetVertexInstanceNormals()[W] = Normal;
                Attr.GetVertexInstanceTangents()[W] = Tangent;
                Attr.GetVertexInstanceBinormalSigns()[W] = 1.f;
                Attr.GetVertexInstanceColors()[W] = Tint;
                Attr.GetVertexInstanceUVs().Set(W, 0, FVector2f::ZeroVector);
                Corners[I] = W;
            }
            Mesh.CreateTriangle(Slot, Corners);
        }

        void Limb(FVector Root, FVector Tip, double BaseRadius, double TipRadius, int32 Sides)
        {
            FVector U, V;
            (Tip - Root).GetSafeNormal().FindBestAxisVectors(U, V);
            FVector Previous = U;
            for (int32 I = 1; I <= Sides; ++I)
            {
                const double A = I * UE_DOUBLE_TWO_PI / Sides;
                const FVector Next = U * FMath::Cos(A) + V * FMath::Sin(A);
                const FVector4f Bark = Pigment(0x53402e, Seed.FRandRange(.55f, 1.2f));
                Face(Root + Previous * BaseRadius, Tip + Previous * TipRadius, Tip + Next * TipRadius, Bark);
                Face(Root + Previous * BaseRadius, Tip + Next * TipRadius, Root + Next * BaseRadius, Bark);
                Previous = Next;
            }
        }

        void Tree(bool bFar, uint32 Leaf)
        {
            const FVector Fork(42, -11, 340);
            const FVector Leader(122, 25, 716);
            Limb({0, 0, -10}, Fork, 37, 22, 7);
            Limb(Fork, Leader, 22, 8, 5);
            const int32 Count = bFar ? 9 : 14;
            for (int32 I = 0; I < Count; ++I)
            {
                const double T = double(I) / Count;
                const double Angle = I * 2.4 + Seed.FRandRange(-.6f, .6f);
                const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0);
                const FVector Base = FMath::Lerp(Fork, Leader, T);
                const FVector Elbow = Base + Out * (190. - 90. * T) + FVector(53, -15, 115);
                const FVector End = Elbow + Out * (150. - 110. * T) + FVector(66, -30, Seed.FRandRange(75, 255));
                Limb(Base, Elbow, 13. - 6. * T, 7, 4);
                Limb(Elbow, End, 7, 3, 3);
                for (int32 J = 0; J < (bFar ? 3 : 7); ++J)
                {
                    const FVector Twist = Seed.VRand() * 115.;
                    const FVector Bud = End + Twist + FVector(30, 0, 40);
                    if (!bFar) Limb(End, Bud, 3., 1., 3);
                    // Broad interior leaf groups taper into smaller sprays around each twig.
                    const int32 Fans = bFar ? 7 : 26;
                    for (int32 K = 0; K < Fans; ++K)
                    {
                        const double Radius = (bFar ? 165. : 85.) * (1. - .68 * K / Fans);
                        const FVector P = Bud + Seed.VRand() * (100. * K / Fans);
                        const FVector Along = FVector(1., -.2, .28) + Seed.VRand() * .71;
                        const FVector Wing = (Seed.VRand() ^ Along).GetSafeNormal() * Radius * .64;
                        const FVector4f Hue = Pigment(Leaf, Seed.FRandRange(.42f, 1.5f) * (.62f + .65f * K / Fans));
                        Face(P - Wing, P + Wing, P + Along * Radius, Hue);
                        Face(P + Wing, P - Wing, P - Along * Radius * .8 + FVector(0, 0, -Radius * .4), Hue);
                    }
                }
            }
        }

        void Grass()
        {
            for (int32 I = 0; I < 65; ++I)
            {
                const FVector P(Seed.FRandRange(-75, 75), Seed.FRandRange(-27, 27), -2.);
                const FVector Tip(Seed.FRandRange(7, 28), Seed.FRandRange(-17, 17), Seed.FRandRange(10, 44));
                const FVector Width(Seed.FRandRange(-3, 3), 2, 0);
                Face(P - Width, P + Width, P + Tip, Pigment(I % 4 ? 0x777136 : 0xa99253, Seed.FRandRange(.45f, 1.2f)));
            }
        }

        // A stubble row runs between two wheel ruts. Break up its crest at harvest height.
        void Stubble()
        {
            FVector Crest(0, 0, 24);
            for (int32 J = 0; J < 28; ++J)
            {
                const FVector Next(Seed.FRandRange(-8, 8), 88. * (J + 1), Seed.FRandRange(16, 42));
                for (int32 Side : {-1, 1})
                {
                    const FVector A(Side * 43., Crest.Y, -3);
                    const FVector B(Side * 43., Next.Y, -3);
                    const FVector4f Hull = Pigment(0x9b853f, Seed.FRandRange(.78f, 1.22f));
                    Face(A, B, Crest, Hull);
                    Face(Crest, B, Next, Hull);
                }
                Crest = Next;
            }
        }

        UInstancedStaticMeshComponent* Install(AActor* Owner, UMaterialInterface* Material,
                                               const TArray<FTransform>& Instances, bool bShadows)
        {
            auto* Shape = NewObject<UStaticMesh>(Owner);
            Shape->GetStaticMaterials().Emplace(Material, FName(TEXT("Plant")));
            UStaticMesh::FBuildMeshDescriptionsParams Options;
            Options.bFastBuild = true;
            Options.bCommitMeshDescription = false;
            Options.bMarkPackageDirty = false;
            if (!Shape->BuildFromMeshDescriptions({&Mesh}, Options)) return nullptr;
            auto* Batch = NewObject<UInstancedStaticMeshComponent>(Owner);
            Owner->AddInstanceComponent(Batch);
            Batch->SetupAttachment(Owner->GetRootComponent());
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(bShadows);
            Batch->SetStaticMesh(Shape);
            Batch->AddInstances(Instances, false, false, false);
            Batch->RegisterComponent();
            return Batch;
        }
    };
}

AStormDressing::AStormDressing()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Prairie")));
}

void AStormDressing::BeginPlay()
{
    Super::BeginPlay();
    auto* Leaves = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_Leaves.M_Leaves"));
    if (!Leaves) return;

    FRandomStream Random(94013);
    TArray<FTransform> Verge, Windbreak, Rows;
    Groves.SetNum(3);
    auto Plant = [&](double X, double Y, double Scale)
    {
        Groves[Random.RandRange(0, 2)].Roots.Emplace(FRotator(0, Random.FRandRange(-43, 43), 0),
            FVector(X, Y, -18), FVector(Scale, Scale, Scale * Random.FRandRange(.88f, 1.18f)));
    };

    for (int32 Side : {-1, 1})
    {
        for (int32 X : {-10100, -9140, 11350, 12450, 21050, 23100})
            Plant(X, Side * Random.FRandRange(1730, 2550), Random.FRandRange(.78f, 1.24f));
        for (int32 X : {-5900, -2440, 1450, 5010})
            Plant(X, Side * 3160., Random.FRandRange(.85f, 1.1f));
        for (int32 I = -18; I <= 18; ++I)
        {
            const double X = I * 1270. + Random.FRandRange(-185, 185);
            if (FMath::Abs(X) < 970 || FMath::Abs(FMath::Abs(X) - 7350) < 970) continue;
            Plant(X, Side * Random.FRandRange(11000, 12400), Random.FRandRange(.69f, 1.45f));
            if (I % 3 && !(Side < 0 && FMath::Abs(X - 9200) < 1700))
                Plant(X, Side * Random.FRandRange(5920, 7510), Random.FRandRange(.68f, 1.23f));
            for (int32 J = 0; J < 8; ++J)
            {
                const double Patch = X + J * 106. - 390.;
                if (FMath::Abs(Patch) < 990. || FMath::Abs(FMath::Abs(Patch) - 7350.) < 990.) continue;
                Verge.Emplace(FRotator(0, Random.FRandRange(-25, 25), 0),
                    FVector(Patch, Side * Random.FRandRange(5350, 5600), -18.),
                    FVector(Random.FRandRange(.65f, 1.6f)));
            }
        }
        for (int32 X = -6300; X <= 6300; X += 90)
        {
            if (FMath::Abs(X) < 990 || Random.FRand() < .22f) continue;
            Verge.Emplace(FRotator(0, Random.FRandRange(-8, 8), 0),
                FVector(X, Side * Random.FRandRange(1030, 1100), -18.), FVector(Random.FRandRange(.47f, .89f)));
        }
        for (int32 I = -55; I <= 55; ++I)
        {
            const double Distance = Side * Random.FRandRange(34200, 37300);
            for (FVector P : {FVector(Distance, I * 670., -18.), FVector(I * 670., Distance, -18.)})
                Windbreak.Emplace(FRotator(0, Random.FRandRange(-65, 65), 0), P, FVector(Random.FRandRange(.68f, 1.98f)));
        }
        for (int32 X = -30400; X <= 30400; X += 135)
        {
            if (FMath::Abs(X) < 900 || FMath::Abs(FMath::Abs(X) - 7350) < 900) continue;
            for (int32 I = 0; I < 3; ++I)
                Rows.Emplace(FRotator(0, Side > 0 ? 0. : 180., 0),
                    FVector(X, Side * (13300. + 5590. * I), -9.),
                    FVector(1., 2.27, Random.FRandRange(.55, 1.35)));
        }
    }

    const uint32 Colors[] = {0x65733c, 0x757332, 0x4d632f};
    for (int32 I = 0; I < Groves.Num(); ++I)
    {
        Prairie::FPlant Tree(750 + I);
        Tree.Tree(false, Colors[I]);
        FGrove& Grove = Groves[I];
        Grove.Batch = Tree.Install(this, Leaves, Grove.Roots, true);
        Grove.Poses = Grove.Roots;
    }
    Prairie::FPlant Grass(701);
    Grass.Grass();
    bFieldsReady = Grass.Install(this, Leaves, Verge, false) != nullptr;
    Prairie::FPlant Distant(702);
    Distant.Tree(true, 0x414c33);
    bFieldsReady &= Distant.Install(this, Leaves, Windbreak, false) != nullptr;
    Prairie::FPlant Stubble(703);
    Stubble.Stubble();
    bFieldsReady &= Stubble.Install(this, Leaves, Rows, false) != nullptr;
}

bool AStormDressing::HasVegetation() const
{
    for (const FGrove& Grove : Groves)
        if (!Grove.Batch || Grove.Batch->GetInstanceCount() != Grove.Roots.Num()) return false;
    return bFieldsReady && Groves.Num() == 3;
}

void AStormDressing::UpdateDressing(float Time, const FVector& Eye, const FVector& Ground)
{
    if (Time == LastTime && Eye == LastEye && Ground == LastGround) return;
    LastTime = Time;
    LastEye = Eye;
    LastGround = Ground;
    for (FGrove& Grove : Groves)
    {
        if (!Grove.Batch) continue;
        const FBox Bounds = Grove.Batch->GetStaticMesh()->GetBoundingBox();
        for (int32 I = 0; I < Grove.Roots.Num(); ++I)
        {
            const FTransform& Root = Grove.Roots[I];
            const FVector P = Root.GetLocation();
            const FVector Toward = Ground - P;
            const double Distance = Toward.Size2D();
            const double Gust = FMath::Clamp(1. - Distance / 5700., 0., 1.) * FMath::Min(Distance / 700., 1.);
            const double Phase = Time * 2.8 + P.X * .0011 + P.Y * .002;
            const FVector Flow = FVector(1.3 + .82 * FMath::Sin(Phase), -.6, 0)
                + (Toward + FVector(Toward.Y, -Toward.X, 0) * 1.6).GetSafeNormal2D(1.) * (Gust * 13.);
            FTransform& Pose = Grove.Poses[I];
            Pose = Root;
            Pose.SetRotation(FRotator(-Flow.X, 0, Flow.Y).Quaternion() * Root.GetRotation());
            const FVector A = Pose.InverseTransformPosition(Eye);
            const FVector B = Pose.InverseTransformPosition(Ground);
            if (FMath::LineBoxIntersection(Bounds.ExpandBy(65.), A, B, B - A))
                Pose.SetScale3D(FVector(.001));
        }
        Grove.Batch->BatchUpdateInstancesTransforms(0, Grove.Poses, false, true, true);
    }
}
