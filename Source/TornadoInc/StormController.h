#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "StormController.generated.h"

class AStormStreet;
class AStormVortex;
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

    float TimeLeft = 90.f;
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

private:
    UPROPERTY()
    TObjectPtr<AStormStreet> Street;
    UPROPERTY()
    TObjectPtr<AStormVortex> Vortex;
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
    float Low = 0.f;
    float Mid = 0.f;
    float Air = 0.f;
    FRandomStream Noise{310};
    void StartRun();
    void Simulate(float Dt, const FVector2D& Move);
    void FrameStorm(float Dt);
    void UpdateAudio();
    void ReadControls(float Dt);
    void ToggleMute();

    void RunChecks();
    void QueueCheckInput();
    int32 CheckFrame = 0;
    int32 Failures = 0;
    bool bChecking = false;
    FVector ReferencePosition = FVector::ZeroVector;
    int32 ReferenceHits = 0;
};
