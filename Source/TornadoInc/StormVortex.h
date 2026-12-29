#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormVortex.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;
class UTexture2D;

UCLASS()
class TORNADOINC_API AStormVortex : public AActor
{
    GENERATED_BODY()

public:
    AStormVortex();
    void Animate(const FVector& Ground, float Radius, float Seconds, const FVector& Eye, float MotionReduction, bool bRiver = false);
    bool HasStormMaterial() const;
    float PavementFraction() const { return PavedContact; }
    uint32 PresentationHash() const;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Cloud;

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Bank;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BankMaterial;

    UPROPERTY()
    TObjectPtr<UTexture2D> Atlas;

    struct FParcel
    {
        FVector Center;
        FVector Along;
        FVector Across;
        double Depth;
        int32 Tile;
        FColor Light;
    };

    TArray<FParcel> Parcels;
    TArray<FVector> Vertices;
    TArray<FVector2D> UVs;
    TArray<FColor> Lighting;
    TArray<FVector> ChipPositions;
    TArray<FVector> ChipNormals;
    float PavedContact = 0.f;

    void AnimateChips(float Radius, float Time, float MotionReduction);
};
