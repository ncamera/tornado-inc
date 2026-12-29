#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormRescue.h"
#include "StormEvacuation.generated.h"

class AStormBus;
class AStormCrowd;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class TORNADOINC_API AStormEvacuation : public AActor
{
    GENERATED_BODY()

public:
    AStormEvacuation();
    void ResetTrip(bool bEnabled, bool bEarlyWarning);
    void Step(float Dt, const FStormHazards& Hazards);
    void UpdateOcclusion(const FVector& Eye, const FVector& Ground, bool bReducedMotion = false);
    bool IsBusVisible() const;
    int32 GetTurnSignal() const;
    bool IsTurnLampLit() const;
    bool HasWheelSpray() const;
    int32 GetSheltered() const { return Sheltered; }
    int32 GetPassengers() const { return Passengers; }
    int32 GetWaiting() const { return bActive ? StormRoad::Population - Passengers - Sheltered : 0; }
    bool IsRerouted() const { return Trip.Coach.bDetour; }
    FString GetStatus() const { return bActive ? Trip.GetStatus() : FString(); }
    const FStormRescue& GetTrip() const { return Trip; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY()
    TMap<uint32, TObjectPtr<UMaterialInterface>> Colors;
    UPROPERTY()
    TObjectPtr<AStormBus> Bus;
    UPROPERTY()
    TObjectPtr<AStormCrowd> Crowd;

    USceneComponent* Shelter = nullptr;
    USceneComponent* Cellars[2] = {};
    USceneComponent* Blockade = nullptr;
    FStormRescue Trip;
    int32 Passengers = 0;
    int32 Sheltered = 0;
    bool bActive = false;

    USceneComponent* Pivot(USceneComponent* Parent, FVector Position);
    void Part(USceneComponent* Parent, FVector Position, FVector Size, uint32 Color);
    void BuildStops();
};
