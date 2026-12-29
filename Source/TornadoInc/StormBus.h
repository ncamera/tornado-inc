#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormBus.generated.h"

struct FStormCoach;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;

UCLASS()
class TORNADOINC_API AStormBus : public AActor
{
    GENERATED_BODY()

public:
    AStormBus();
    void Present(const FStormCoach& Coach, double Time, int32 Passengers, bool bVisible,
                 const FVector& Eye, bool bReducedMotion);
    int32 GetTurnSignal() const { return TurnSignal; }
    bool IsTurnLampLit() const;
    bool HasWheelSpray() const;

protected:
    virtual void BeginPlay() override;

private:
    // All pivots and batches are registered instance components owned by this actor.
    USceneComponent* Body = nullptr;
    USceneComponent* Wheels[4] = {};
    USceneComponent* Doors[2] = {};
    UInstancedStaticMeshComponent* Brakes = nullptr;
    UInstancedStaticMeshComponent* Warning = nullptr;
    UInstancedStaticMeshComponent* Indicators[2] = {};
    UInstancedStaticMeshComponent* Riders = nullptr;
    int32 Occupied = 0;
    int32 TurnSignal = 0;
    UProceduralMeshComponent* Spray = nullptr;
    TArray<FVector> MistVertices;

    USceneComponent* Pivot(USceneComponent* Parent, FVector Offset);
    void SetOccupancy(int32 Count);
    void BuildSpray();
    void UpdateSpray(const FStormCoach& Coach, double Time, const FVector& Eye);
};
