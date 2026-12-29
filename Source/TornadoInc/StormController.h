#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "StormMixer.h"
#include "DivideView.h"
#include "StormRoofLoad.h"
#include "StormRescue.h"
#include "StormJourneyFilm.h"
#include "StormController.generated.h"

struct FStormTimings;
class ADivideCity;
class ADivideFleet;
class ADivideLots;
class ADivideRiver;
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
    bool bComfortOpen = false;
    bool bReducedMotion = false;
    bool bCaptions = false;
    bool bHighContrast = false;
    bool bLargeHUD = false;
    int32 ComfortRow = 0;
    int32 WindLevel = 7;
    int32 DamageLevel = 9;
    int32 RewardLevel = 8;
    FString CaptionLine;
    FString RewardLine;
    bool bCrossing = true;
    bool bDivide = false;
    bool bHighDetail = true;
    const Divide::FRun& District() const { return RiverRun; }
    float CameraZoom() const { return Zoom; }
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
    int32 ActiveRegion = INDEX_NONE;
    FStormRoofLoad RoofDisplay;
    FString BusStatus;
    FStormRouteGuide RouteGuide;
    float GuideOpacity = 0.f;
    FVector SupportTarget = FVector::ZeroVector;
    FVector GetStormGround() const { return Ground; }
    float GetStormYaw() const { return Orbit; }

private:
    UPROPERTY()
    TObjectPtr<AStormStreet> Street;
    UPROPERTY()
    TObjectPtr<ADivideCity> City;
    UPROPERTY()
    TObjectPtr<ADivideLots> Lots;
    UPROPERTY()
    TObjectPtr<ADivideFleet> Fleet;
    UPROPERTY()
    TObjectPtr<ADivideRiver> River;

    Divide::FRun RiverRun;
    TArray<FDivideLight> Reflections;
    bool bTravelPending = false;
    void TravelTo(const TCHAR* DistrictOption);
    void StepRiver(double Seconds, const FVector2D& Move);
    void FrameRiver(float Dt);
    void PlaceRiverScene();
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
    float ZoomLead = 0.f;
    float AnimationTime = 0.f;
    float MotionBlend = 0.f;
    float VisualTime = 0.f;
    FStormMixer Mixer;
    float CaptionLeft = 0.f;
    float RewardLeft = 0.f;
    int32 RewardTotal = 0;
    int32 RewardCount = 0;
    int32 CaptionPriority = 0;
    FString CaptionSide;
    EStormCue LastCue = EStormCue::Prop;
    void Announce(const FStormEvent& Event);
    void TickFeedback(float Step);
    void LoadComfort();
    void ReadComfort();
    void ClearAudio();
    void StartRun();
    void ShowMenu(bool bSelectCrossing);
    void AdvanceDistrict(float Step);
    void UpdateDistrictDisplay();
    void CreditCollapse(int32 Points);
    float RadiusCm() const { return 850.f + Shape * 1350.f; }
    float PeakWind() const { return 84.f - Shape * 33.f; }
    void Simulate(float Dt, const FVector2D& Move);
    void AdvanceStormView(float Dt);
    void FrameStorm(float Dt);
    void UpdateAudio();
    void ReadControls(float Dt);
    void ToggleMute();

    void RunChecks();
    void QueueCheckInput();
    bool bRiverCheck = false;
    bool bCircuitFilm = false;
    bool bRiverBenchmark = false;
    TSharedPtr<struct FDivideBenchmark> RiverBenchmark;
    void AdvanceBridgeInput();
    void DriveBridgeFrame();
    void BenchmarkRiver();
    void RecordCircuit(float Dt);
    bool bReferencePass = false;
    TSharedPtr<struct FDivideParity> RiverParity;
    void QueueRiverInput();
    void RunRiverChecks();
    void RunCrossingChecks();
    void RunFeedbackChecks(float RealStep);
    void RunRescueChecks(int32 Frame);
    void RunFastenerChecks(int32 Frame);
    void RunStorefrontChecks(int32 Frame);
    void RunLightingChecks(int32 Frame);
    double PreviousLift = 0;
    void CheckMixer();
    void RunPhysicsChecks(float Dt);
    void RecordFootage(float Dt);
    bool bFilming = false;
    FStormJourneyFilm JourneyFilm;
    void RecordJourney(float Dt);
    bool bRouteFilm = false;
    bool bRoutePreview = false;
    bool bRouteDetour = false;
    struct FFilm
    {
        int32 Warmup = 0;
        int32 Tick = 0;
        int32 Captures = 0;
        int32 AerialTicks = 0;
        int32 NearTicks = 0;
        int32 DeckTicks = 0;
        int32 TransitionMask = 0;
        bool bCenter = false;
        bool bCrossed = true;
        double PreviousRange = 0.;
        double PeakRatio = 1.;
        bool bFraming = true;
        bool bCadence = true;
        bool bPopulation = true;
        bool bLift = false;
        bool bTear = false;
        bool bSteered = false;
        FString Report;
    } Film;
    bool bPhysicsCheck = false;
    bool bComparePhysics = false;
    struct FReplay
    {
        int32 Trial = -1;
        int32 Frame = 0;
        float Elapsed = 0.f;
        float Warmup = 0.f;
        float Paused = 0.f;
        float ProbeTime = 0.f;
        bool bProbe = false;
        bool bFinishedTrial = false;
        bool bStandingTested = false;
        double Stamp = 0.;
        double Memory = 0.;
        bool bPhysical = true;
        bool bPausedOnce = false;
        bool bMoved = false;
        bool bLift = false;
        bool bRubble = false;
        bool bAir = false;
        bool bZoomed = false;
        int32 PreviousMetal = 0;
        int32 PreviousTimber = 0;
        TMap<int32, FTransform> Held;
        FString Report;
        FString Csv;
        TSharedPtr<FStormTimings> Timings;
    };
    FReplay Replay;
    bool bAudioCheck = false;
    bool bResumeCheck = false;
    bool bPreviousMute = false;
    float AudioElapsed = 0.f;
    int32 AudioFramesQueued = 0;
    int32 AudioStartFrames = 0;
    bool bAudioPausedOnce = false;
    int32 PausedFrames = 0;
    int32 HeldVoices = 0;
    FString HeldCaption;
    FString HeldReward;
    TArray<uint8> RecordedMix;
    int32 CueCounts[int32(EStormCue::Count)]{};
    float ReferenceDistance = 0.f;
    int32 CheckFrame = 0;
    int32 Failures = 0;
    bool bChecking = false;
    FVector ReferencePosition = FVector::ZeroVector;
    int32 ReferenceHits = 0;
    float ReferenceFold = 0.f;
    float ReferenceClock = 0.f;
    uint32 HeldStormMesh = 0;
};
