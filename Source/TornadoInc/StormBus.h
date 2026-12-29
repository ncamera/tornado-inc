#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormBus.generated.h"

struct FStormCoach;
class UInstancedStaticMeshComponent;

UCLASS()
class TORNADOINC_API AStormBus : public AActor
{
    GENERATED_BODY()

public:
    AStormBus();
    void Present(const FStormCoach& Coach, double Time, int32 Passengers, bool bVisible);

protected:
    virtual void BeginPlay() override;

private:
    // All pivots and batches are registered instance components owned by this actor.
    USceneComponent* Body = nullptr;
    USceneComponent* Wheels[4] = {};
    USceneComponent* Doors[2] = {};
    UInstancedStaticMeshComponent* Brakes = nullptr;
    UInstancedStaticMeshComponent* Warning = nullptr;
    UInstancedStaticMeshComponent* Riders = nullptr;
    int32 Occupied = 0;

    USceneComponent* Pivot(USceneComponent* Parent, FVector Offset);
    void SetOccupancy(int32 Count);
};
