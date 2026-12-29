#include "DivideLayer.h"

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "MaterialShared.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SceneInterface.h"
#include "UObject/ConstructorHelpers.h"

ADivideLayer::ADivideLayer()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("DistrictRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    Shapes = {Cube.Object, Drum.Object, Ball.Object, Cone.Object};
}

bool ADivideLayer::HasSurface() const
{
    if (!Surface || Groups.IsEmpty() || !GetWorld() || !GetWorld()->Scene) return false;
    const auto* Resource = Surface->GetMaterialResource(GetWorld()->Scene->GetShaderPlatform());
    return Resource && Resource->HasValidGameThreadShaderMap();
}

FDividePiece ADivideLayer::Place(FVector Center, FVector Size, uint32 RGB, FRotator Rotation,
    int32 Detail, float Glow, int32 Circuit, bool bFine, int32 Shape, float Roughness, float Metal)
{
    const FFinish Finish{RGB, Detail, Circuit, Shape, bFine, Glow, Roughness, Metal};
    auto* Group = Groups.Find(Finish);
    if (!Group)
    {
        if (Groups.IsEmpty())
            Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Storm/M_DivideSurface.M_DivideSurface"));
        auto* Instances = NewObject<UInstancedStaticMeshComponent>(this);
        AddInstanceComponent(Instances);
        Instances->SetupAttachment(RootComponent);
        Instances->SetMobility(EComponentMobility::Movable);
        Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Instances->SetGenerateOverlapEvents(false);
        Instances->SetCanEverAffectNavigation(false);
        Instances->SetCastShadow(!bFine && Glow <= 0.f);
        Instances->SetStaticMesh(Shapes[Shape]);
        Instances->SetVisibility(!bFine || bDetailed);
        auto* Dynamic = Surface ? UMaterialInstanceDynamic::Create(Surface, this) : nullptr;
        if (Dynamic)
        {
            const bool bOn = Circuit == 1 ? bWestLit : Circuit == 2 ? bEastLit : true;
            Dynamic->SetVectorParameterValue(TEXT("Color"), DivideView::Tint(RGB));
            Dynamic->SetVectorParameterValue(TEXT("Glow"), DivideView::Tint(RGB) * (bOn ? Glow : 0.f));
            Dynamic->SetScalarParameterValue(TEXT("Roughness"), Roughness);
            Dynamic->SetScalarParameterValue(TEXT("Metal"), Metal);
            Dynamic->SetScalarParameterValue(TEXT("Detail"), float(Detail));
            Instances->SetMaterial(0, Dynamic);
        }
        Instances->RegisterComponent();
        Group = &Groups.Add(Finish, FBatch{Instances, Dynamic});
    }
    const FTransform Pose(Rotation, Center, Size / 100.);
    return {Pose, Group->Instances, Group->Instances->AddInstance(Pose)};
}

void ADivideLayer::SetPiece(const FDividePiece& Piece, const FTransform& Pose)
{
    if (Piece.Batch && Piece.Batch->UpdateInstanceTransform(Piece.Index, Pose, false, false, true))
        Dirty.Add(Piece.Batch);
}

void ADivideLayer::SetLayerState(bool bWest, bool bEast, bool bHigh)
{
    if (bWestLit == bWest && bEastLit == bEast && bDetailed == bHigh) return;
    for (const auto& Pair : Groups)
    {
        const auto& F = Pair.Key;
        if (F.bFine && bDetailed != bHigh) Pair.Value.Instances->SetVisibility(bHigh);
        if (F.Glow <= 0.f || !F.Circuit || !Pair.Value.Material) continue;
        const bool bOn = F.Circuit == 1 ? bWest : bEast;
        Pair.Value.Material->SetVectorParameterValue(TEXT("Glow"), DivideView::Tint(F.RGB) * (bOn ? F.Glow : 0.f));
    }
    bWestLit = bWest;
    bEastLit = bEast;
    bDetailed = bHigh;
}

void ADivideLayer::FlushPieces()
{
    for (auto* Batch : Dirty) Batch->MarkRenderStateDirty();
    Dirty.Reset();
}
