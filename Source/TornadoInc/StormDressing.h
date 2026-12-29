#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormDressing.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class TORNADOINC_API AStormDressing : public AActor
{
    GENERATED_BODY()

public:
    AStormDressing();
    bool HasVegetation() const;
    void UpdateDressing(float Time, const FVector& Eye, const FVector& Ground);

protected:
    virtual void BeginPlay() override;

private:
    struct FGrove
    {
        // The actor's instance component list retains each batch.
        UInstancedStaticMeshComponent* Batch = nullptr;
        TArray<FTransform> Roots;
        TArray<FTransform> Poses;
    };

    TArray<FGrove> Groves;
    bool bFieldsReady = false;
    float LastTime = -1.f;
    FVector LastEye = FVector::ZeroVector;
    FVector LastGround = FVector::ZeroVector;
};
