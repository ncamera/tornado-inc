#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormEvacuation.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class TORNADOINC_API AStormEvacuation : public AActor
{
    GENERATED_BODY()

public:
    AStormEvacuation();
    void ResetTrip(bool bEnabled, bool bEarlyWarning);
    void Step(float Dt, bool bBlocked);
    void UpdateOcclusion(const FVector& Eye, const FVector& Ground);
    int32 GetSheltered() const { return Sheltered; }
    int32 GetPassengers() const { return Boarded - Sheltered; }
    int32 GetWaiting() const { return bActive ? Population - Boarded : 0; }
    bool IsRerouted() const { return bDetour; }
    FString GetStatus() const;

protected:
    virtual void BeginPlay() override;

private:
    static constexpr int32 Population = 12;
    struct FWalker
    {
        USceneComponent* Root = nullptr;
        USceneComponent* Legs[2] = {};
        USceneComponent* Arms[2] = {};
    };

    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY()
    TMap<uint32, TObjectPtr<UMaterialInterface>> Colors;

    // The actor owns the registered components, including all articulated pivots.
    USceneComponent* Bus = nullptr;
    USceneComponent* Shelter = nullptr;
    USceneComponent* Signals = nullptr;
    USceneComponent* Blockade = nullptr;
    FWalker People[Population];
    TArray<FVector> Path;
    TArray<double> Distances;
    double Elapsed = 0;
    double Departure = 0;
    double LastDraw = 0;
    double Arrival = 0;
    int32 Boarded = 0;
    int32 Sheltered = 0;
    bool bActive = false;
    bool bDetour = false;
    bool bBusHidden = false;

    USceneComponent* Pivot(USceneComponent* Parent, FVector Position);
    void Part(USceneComponent* Parent, FVector Position, FVector Size, uint32 Color,
              int32 Shape = 0, FRotator Rotation = FRotator::ZeroRotator);
    void BuildBus();
    void BuildStops();
    void BuildRoute();
    void DrawTrip();
};
