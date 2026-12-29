#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormStreet.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class TORNADOINC_API AStormStreet : public AActor
{
    GENERATED_BODY()

public:
    AStormStreet();
    void Step(float Dt, const FVector& Ground, float Radius, float Power);
    void ResetStreet();
    void UpdateOcclusion(const FVector& Eye, const FVector& Ground);
    int32 GetBrokenCount() const { return BrokenCount; }
    int32 GetTargetCount() const { return Targets.Num(); }

protected:
    virtual void BeginPlay() override;

private:
    struct FPiece
    {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Original;
    };

    struct FBlock
    {
        FBox Bounds{ForceInit};
        TArray<FPiece> Pieces;
        bool bHidden = false;
    };

    struct FTarget
    {
        FVector Center;
        TArray<FPiece> Pieces;
        float Stress = 0;
        bool bBroken = false;
    };

    struct FShard
    {
        FPiece Piece;
        FTransform Pose;
        FVector Velocity;
        FVector Axis;
        float Spin;
        float Age = 0;
    };

    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Shapes;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Surface;

    // The actor's instance component list owns the batches for the entire run.
    TMap<uint32, UInstancedStaticMeshComponent*> Batches;
    TArray<FBlock> Blocks;
    TArray<FTarget> Targets;
    TArray<FShard> Shards;
    FRandomStream Random{1337};
    int32 BrokenCount = 0;

    void Place(FVector Center, FVector Size, uint32 Color, FRotator Rotation = FRotator::ZeroRotator,
               int32 Shape = 0, TArray<FPiece>* Pieces = nullptr, bool bBreakable = false);
    void BuildRoads();
    void BuildShop(double X, double Y, double Width, double Height, uint32 Color, bool bWorkshop);
    void BuildOutskirts();
    void BuildTarget(double X, double Y, bool bBarrel);
    void BreakTarget(FTarget& Target, const FVector& Ground, float Power);
};
