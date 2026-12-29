#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "StormController.generated.h"

class AStormStreet;
class AStormVortex;
class AStormEvacuation;
class USoundWaveProcedural;
class UAudioComponent;

UCLASS()
class TORNADOINC_API AStormGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AStormGameMode();
};

UCLASS()
class TORNADOINC_API AStormController : public APlayerController
{
    GENERATED_BODY()
public:
    AStormController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

    float TimeLeft = 180.f;
    float LastHitAge = 10.f;
    float WindKph = 185.f;
    int32 Score = 0;
    int32 Broken = 0;
    int32 TargetCount = 0;
    int32 Chain = 0;
    bool bReady = true;
    bool bSuspended = false;
    bool bFinished = false;
    bool bMuted = false;
    bool bCrossing = true;
    bool bWide = false;
    bool bSlow = false;
    bool bSecondVisit = false;
    bool bRoofDefense = false;
    int32 Upgrade = 0;
    int32 Shops = 0;
    int32 ElevatorStage = 0;
    int32 Sheltered = 0;
    int32 Passengers = 0;
    int32 Waiting = 0;
    float Shape = 0.f;
    float ChainLeft = 0.f;
    float Stress = 0.f;
    FString StressLabel;
    FString BusStatus;
    FVector SupportTarget = FVector::ZeroVector;
    FVector GetStormGround() const { return Ground; }
    float GetStormYaw() const { return Orbit; }

private:
    UPROPERTY()
    TObjectPtr<AStormStreet> Street;
    UPROPERTY()
    TObjectPtr<AStormVortex> Vortex;
    UPROPERTY()
    TObjectPtr<AStormEvacuation> Evacuation;
    UPROPERTY()
    TObjectPtr<USoundWaveProcedural> Sound;
    UPROPERTY()
    TObjectPtr<UAudioComponent> Speaker;

    FVector Ground = FVector(-6200, 0, 0);
    FVector Velocity = FVector::ZeroVector;
    FVector Eye = FVector::ZeroVector;
    FRotator ViewAngles = FRotator::ZeroRotator;
    float Orbit = 0.f;
    float Zoom = 0.f;
    float ZoomGoal = 0.f;
    float AnimationTime = 0.f;
    float ImpactAge = 10.f;
    float FractureAge = 10.f;
    float CollapseAge = 10.f;
    int32 DamageEvents = 0;
    float Low = 0.f;
    float Mid = 0.f;
    float Air = 0.f;
    FRandomStream Noise{310};
    void StartRun();
    void ShowMenu(bool bSelectCrossing);
    void AdvanceDistrict(float Step);
    void UpdateDistrictDisplay();
    void CreditCollapse(int32 Points);
    float RadiusCm() const { return 850.f + Shape * 1350.f; }
    float PeakWind() const { return 84.f - Shape * 33.f; }
    void Simulate(float Dt, const FVector2D& Move);
    void FrameStorm(float Dt);
    void UpdateAudio();
    void ReadControls(float Dt);
    void ToggleMute();

    void RunChecks();
    void QueueCheckInput();
    void RunCrossingChecks();
    int32 CheckFrame = 0;
    int32 Failures = 0;
    bool bChecking = false;
    FVector ReferencePosition = FVector::ZeroVector;
    int32 ReferenceHits = 0;
    float ReferenceFold = 0.f;
    float ReferenceClock = 0.f;
};
