#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormVortex.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;

UCLASS()
class TORNADOINC_API AStormVortex : public AActor
{
    GENERATED_BODY()

public:
    AStormVortex();
    void Animate(const FVector& Ground, float Radius, float Seconds, const FVector& Eye, float MotionReduction);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Cloud;

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Bank;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> CloudMaterial;

    struct FParcel
    {
        FVector Center;
        FVector Along;
        FVector Across;
        double Depth;
        int32 Tile;
    };

    TArray<FParcel> Parcels;
    TArray<FVector> Vertices;
    TArray<FVector2D> UVs;
    TArray<FVector> ChipPositions;
    TArray<FVector> ChipNormals;

    void AnimateChips(float Radius, float Time, float MotionReduction);
};
