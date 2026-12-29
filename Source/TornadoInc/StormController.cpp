#include "StormController.h"
#include "StormHUD.h"
#include "StormStreet.h"
#include "StormWorkshop.h"
#include "StormDebris.h"
#include "StormVortex.h"
#include "StormEvacuation.h"
#include "Camera/CameraTypes.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

AStormGameMode::AStormGameMode()
{
    PlayerControllerClass = AStormController::StaticClass();
    HUDClass = AStormHUD::StaticClass();
    DefaultPawnClass = nullptr;
    SpectatorClass = nullptr;
}

AStormController::AStormController()
{
    bAutoManageActiveCameraTarget = false;
}

void AStormController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    const FString Selection = GetWorld()->URL.GetOption(TEXT("District="), TEXT("Crossing"));
    FString TestDirectory;
    bChecking = FParse::Param(FCommandLine::Get(), TEXT("StormCheck")) &&
        FParse::Value(FCommandLine::Get(), TEXT("UserDir="), TestDirectory) && !TestDirectory.IsEmpty();
    bRiverBenchmark = bChecking && FParse::Param(FCommandLine::Get(), TEXT("StormDivideBenchmark"));
    bCircuitFilm = bChecking && !bRiverBenchmark && FParse::Param(FCommandLine::Get(), TEXT("StormCircuit"));
    bRiverCheck = bChecking && !bRiverBenchmark && !bCircuitFilm && FParse::Param(FCommandLine::Get(), TEXT("StormDivideCheck"));
    bDivide = Selection == TEXT("Divide") || bRiverBenchmark || bCircuitFilm;
    Vortex = GetWorld()->SpawnActor<AStormVortex>();
    if (bDivide)
    {
        GConfig->GetBool(TEXT("StormComfort"), TEXT("RiverDetail"), bHighDetail, GGameUserSettingsIni);
        PlaceRiverScene();
    }
    else
    {
        Street = GetWorld()->SpawnActor<AStormStreet>();
        Evacuation = GetWorld()->SpawnActor<AStormEvacuation>();
        TargetCount = Street->GetTargetCount();
    }
    SetInputMode(FInputModeGameOnly());
    SetViewTarget(this);
    GConfig->GetBool(TEXT("WindTest"), TEXT("Muted"), bMuted, GGameUserSettingsIni);
    LoadComfort();
    ShowMenu(!bDivide && Selection != TEXT("Wind"));
    FrameStorm(0.f);
    bAudioCheck = bChecking && FParse::Param(FCommandLine::Get(), TEXT("StormAudioCheck"));
    bResumeCheck = bChecking && FParse::Param(FCommandLine::Get(), TEXT("StormResumeCheck"));
    bPhysicsCheck = bChecking && FParse::Param(FCommandLine::Get(), TEXT("StormPhysicsCheck"));
    bComparePhysics = bPhysicsCheck && FParse::Param(FCommandLine::Get(), TEXT("StormCompare"));
    bFilming = bCircuitFilm || (bChecking && FParse::Param(FCommandLine::Get(), TEXT("StormFootage")));
    if (bFilming)
    {
        bRouteDetour = FParse::Param(FCommandLine::Get(), TEXT("StormDetour"));
        bRouteFilm = bRouteDetour || FParse::Param(FCommandLine::Get(), TEXT("StormDirect"));
        bRoutePreview = (bRouteFilm || bCircuitFilm) && FParse::Param(FCommandLine::Get(), TEXT("StormPreview"));
        FApp::SetFixedDeltaTime(1. / 60.);
        FApp::SetUseFixedTimeStep(true);
    }
    if (bResumeCheck) CheckFrame = 1999;
    UE_LOG(LogTemp, Display, TEXT("WindTest ready, %d targets, save directory %s"), TargetCount, *FPaths::ProjectSavedDir());
}

void AStormController::ShowMenu(bool bSelectCrossing)
{
    bCrossing = bSelectCrossing;
    bSecondVisit = bRoofDefense = false;
    Upgrade = 0;
    StartRun();
    bReady = true;
}

void AStormController::StartRun()
{
    if (bDivide) RiverRun.Reset();
    else
    {
        Street->ResetStreet();
        Street->ConfigureDistrict(bCrossing, bSecondVisit && bRoofDefense);
        Evacuation->ResetTrip(bCrossing, bSecondVisit && !bRoofDefense);
    }
    bReady = bSuspended = bFinished = false;
    if (!bSecondVisit) bRoofDefense = false;
    bWide = bSlow = false;
    Shape = ChainLeft = 0.f;
    Shops = ElevatorStage = 0;
    TimeLeft = bCrossing || bDivide ? 180.f : 90.f;
    Score = Broken = Chain = 0;
    LastHitAge = 10.f;
    ClearAudio();
    CaptionLeft = RewardLeft = VisualTime = 0.f;
    MotionBlend = bReducedMotion ? 1.f : 0.f;
    CaptionLine.Reset();
    RewardLine.Reset();
    bComfortOpen = false;
    Ground = FVector(-6200, 0, 0);
    Velocity = FVector::ZeroVector;
    Orbit = Zoom = ZoomLead = ZoomGoal = AnimationTime = 0.f;
    WindKph = bCrossing || bDivide ? PeakWind() * 3.6f : 185.f;
    if (bDivide)
    {
        Ground = DivideView::Contact(RiverRun.Ground);
        Zoom = ZoomLead = ZoomGoal = 1.f;
        Sheltered = Passengers = 0;
        Waiting = 72;
        Stress = 0.f;
        StressLabel.Reset();
    }
    else UpdateDistrictDisplay();
}

void AStormController::PlayerTick(float DeltaSeconds)
{
    if (bRiverCheck) QueueRiverInput();
    else if (bChecking && !bRiverBenchmark && !bPhysicsCheck && !bFilming) QueueCheckInput();
    Super::PlayerTick(DeltaSeconds);
    if (bTravelPending || !Vortex || (!bDivide && !Street)) return;
    if (bRiverBenchmark)
    {
        BenchmarkRiver();
        return;
    }
    if (bFilming)
    {
        if (bCircuitFilm) RecordCircuit(DeltaSeconds);
        else if (bRouteFilm) RecordJourney(DeltaSeconds);
        else RecordFootage(DeltaSeconds);
        return;
    }
    if (bPhysicsCheck)
    {
        RunPhysicsChecks(DeltaSeconds);
        return;
    }
    if (bRiverCheck)
    {
        RunRiverChecks();
        return;
    }
    if (bChecking)
    {
        if (CheckFrame >= 1479) RunFeedbackChecks(DeltaSeconds);
        else RunChecks();
        UpdateAudio();
        return;
    }
    ReadControls(DeltaSeconds);
    if (bTravelPending) return;
    FrameStorm(DeltaSeconds);
    UpdateAudio();
}

void AStormController::ReadControls(float Dt)
{
    if (WasInputKeyJustPressed(EKeys::M)) ToggleMute();
    if (bComfortOpen)
    {
        ReadComfort();
        return;
    }
    if (bReady && WasInputKeyJustPressed(EKeys::Three))
    {
        TravelTo(bDivide ? TEXT("District=Crossing") : TEXT("District=Divide"));
        return;
    }
    if (bDivide && WasInputKeyJustPressed(EKeys::G))
    {
        bHighDetail = !bHighDetail;
        GConfig->SetBool(TEXT("StormComfort"), TEXT("RiverDetail"), bHighDetail, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    if ((bReady || bSuspended) && WasInputKeyJustPressed(EKeys::C))
    {
        ComfortRow = 0;
        bComfortOpen = true;
        return;
    }
    if (bReady || bFinished || bSuspended)
    {
        if (WasInputKeyJustPressed(EKeys::Q))
        {
            UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
            return;
        }
        if (WasInputKeyJustPressed(EKeys::Tab))
        {
            if (bDivide && bReady) TravelTo(TEXT("District=Wind"));
            else ShowMenu(bReady ? !bCrossing : bCrossing);
            return;
        }
        if (bCrossing && bFinished && !bSecondVisit &&
            (WasInputKeyJustPressed(EKeys::One) || WasInputKeyJustPressed(EKeys::Two)))
        {
            Upgrade = WasInputKeyJustPressed(EKeys::One) ? 1 : 2;
            bSecondVisit = true;
            StartRun();
            return;
        }
        if (bReady ? (WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar))
                   : WasInputKeyJustPressed(EKeys::R))
        {
            StartRun();
            return;
        }
    }
    if (bReady || bFinished) return;
    if (WasInputKeyJustPressed(EKeys::Escape))
    {
        bSuspended = !bSuspended;
        return;
    }
    if (bSuspended) return;
    if ((bCrossing || bDivide) && WasInputKeyJustPressed(EKeys::F)) bWide = !bWide;
    bSlow = (bCrossing || bDivide) && (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));

    if (IsInputKeyDown(EKeys::RightMouseButton))
    {
        float X, Y;
        GetInputMouseDelta(X, Y);
        Orbit = FRotator::NormalizeAxis(Orbit + X * 0.24f);
    }
    auto Held = [this](FKey A, FKey B) { return IsInputKeyDown(A) || IsInputKeyDown(B); };
    const float Scroll = GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    ZoomGoal = FMath::Clamp(ZoomGoal - Scroll * 0.12f +
        Dt * (Held(EKeys::Hyphen, EKeys::Subtract) - Held(EKeys::Equals, EKeys::Add)), 0.f, 1.f);
    const FVector2D Move(Held(EKeys::W, EKeys::Up) - Held(EKeys::S, EKeys::Down),
                         Held(EKeys::D, EKeys::Right) - Held(EKeys::A, EKeys::Left));
    Simulate(Dt, Move);
}

void AStormController::Simulate(float Dt, const FVector2D& Move)
{
    if (bReady || bSuspended || bFinished) return;
    if (bDivide)
    {
        StepRiver(Dt, Move);
        return;
    }
    const FVector Desired = FRotator(0, Orbit, 0).RotateVector(FVector(Move.GetSafeNormal(), 0)) * (bSlow ? 250. : 1500.);
    // Short steps prevent skipping narrow targets during a frame hitch.
    float Remaining = FMath::Min(TimeLeft, Dt);
    while (Remaining > 0.f)
    {
        const float Step = FMath::Min(Remaining, 1.f / 90.f);
        Velocity += (Desired - Velocity) * (1.f - FMath::Exp(-7.f * Step));
        Ground += Velocity * Step;
        Ground.X = FMath::Clamp(Ground.X, -8500., bCrossing ? 21500. : 8500.);
        Ground.Y = FMath::Clamp(Ground.Y, -6200., 6200.);
        Shape = FMath::FInterpConstantTo(Shape, bWide ? 1.f : 0.f, Step, Upgrade == 1 ? 1.5f : 1.f / 1.5f);
        TickFeedback(Step);
        Street->Step(Step, Ground, RadiusCm(), PeakWind() / 84.f);
        for (const auto& Event : Street->GetStepEvents()) Announce(Event);
        LastHitAge += Step;
        if (bCrossing) AdvanceDistrict(Step);
        else if (LastHitAge > 2.2f) Chain = 0;
        const int32 Hits = Street->GetBrokenCount();
        if (Hits > Broken)
        {
            if (!bCrossing) Chain += Hits - Broken;
            Score += (Hits - Broken) * 100;
            Broken = Hits;
            LastHitAge = 0.f;
        }
        Remaining -= Step;
    }
    WindKph = bCrossing ? PeakWind() * 3.6f :
        185.f + float(Velocity.Size()) * .022f + 9.f * FMath::Sin(AnimationTime * 2.f);
    if (bCrossing) UpdateDistrictDisplay();
    TimeLeft = FMath::Max(0.f, TimeLeft - Dt);
    bFinished = TimeLeft == 0.f;
    if (bFinished && bCrossing && !bSecondVisit && Shops < 3 && ElevatorStage < 3)
        bRoofDefense = Shops >= ElevatorStage;
}

void AStormController::AdvanceDistrict(float Step)
{
    ChainLeft = FMath::Max(0.f, ChainLeft - Step);
    if (ChainLeft == 0.f) Chain = 0;
    const bool bUndecided = !bSecondVisit && Shops < 3 && ElevatorStage < 3;
    while (Shops < Street->GetFallenShops())
    {
        ++Shops;
        CreditCollapse(1000);
    }
    if (ElevatorStage < 3 && Street->GetElevatorStage() == 3) CreditCollapse(4000);
    ElevatorStage = Street->GetElevatorStage();
    if (bUndecided && (Shops >= 3 || ElevatorStage == 3)) bRoofDefense = Shops >= 3;
    Evacuation->Step(Step, {Ground, RadiusCm(), PeakWind() / 84.f, Street->GetFallenFronts()});
}

void AStormController::CreditCollapse(int32 Points)
{
    Chain = FMath::Min(3, Chain + 1);
    ChainLeft = Upgrade == 2 ? 16.f : 10.f;
    Score += Points * Chain;
    LastHitAge = 0.f;
    Announce({EStormCue::Reward, Ground, 1.f, Points * Chain, Chain});
}

void AStormController::UpdateDistrictDisplay()
{
    SupportTarget = Street->GetSupportTarget();
    Stress = Street->GetStressFraction();
    StressLabel = Street->GetStressLabel();
    ActiveRegion = Street->GetActiveRoofRegion();
    RoofDisplay = Street->GetRoofLoad();
    BusStatus = Evacuation->GetStatus();
    Sheltered = Evacuation->GetSheltered();
    Passengers = Evacuation->GetPassengers();
    Waiting = Evacuation->GetWaiting();
}

void AStormController::AdvanceStormView(float Dt)
{
    if (!bSuspended && !bFinished)
    {
        MotionBlend = FMath::FInterpConstantTo(MotionBlend, bReducedMotion ? 1.f : 0.f, Dt, 1.5f);
        const float Elapsed = Dt * FMath::Sqrt(PeakWind() / 84.f);
        AnimationTime += Elapsed;
        VisualTime += Elapsed * (1.f - .42f * MotionBlend);
        // Two coupled first-order filters with an exact solution for a held target.
        // Step commands start gently. Reversals retain momentum and stay within the zoom limits.
        const float Step = 8.4f * Dt;
        const float Decay = FMath::Exp(-Step);
        const float Smoothed = ZoomGoal + (Zoom - ZoomGoal + (ZoomLead - ZoomGoal) * Step) * Decay;
        ZoomLead = ZoomGoal + (ZoomLead - ZoomGoal) * Decay;
        Zoom = FMath::Lerp(Smoothed, FMath::FInterpConstantTo(Zoom, Smoothed, Dt, .72f), MotionBlend);
    }
}

void AStormController::FrameStorm(float Dt)
{
    AdvanceStormView(Dt);
    if (bDivide)
    {
        FrameRiver(Dt);
        return;
    }
    const FRotator Heading(0, Orbit, 0);
    const double CameraShape = bCrossing ? FMath::Lerp(Shape, 1.f, MotionBlend) : 0.;
    const double NearDistance = 2450. + 850. * CameraShape;
    // Equal zoom increments give equal magnification ratios at either end.
    const double Distance = NearDistance * FMath::Pow((bCrossing ? 16000. : 12000.) / NearDistance, double(Zoom));
    const double Tilt = FMath::Lerp(bCrossing ? 21. : 24., 65., Zoom);
    const double Angle = FMath::DegreesToRadians(Tilt);
    // Keep the ground contact near the left third at both widths. Recenter gradually at altitude.
    const double Offset = FMath::Lerp(bCrossing ? .334 + .025 * CameraShape : .21, .07, Zoom);
    Eye = Ground + Heading.RotateVector(FVector(-FMath::Cos(Angle), Offset, FMath::Sin(Angle)) * Distance);
    ViewAngles = FRotator(-Tilt + FMath::Lerp(bCrossing ? 11. : 9., 3., Zoom), Orbit, 0);
    Street->UpdateOcclusion(Eye, Ground);
    Street->GetWorkshop()->GetDebris()->Drive(Ground, RadiusCm(), PeakWind() / 84.f,
        bSuspended || bFinished || bReady);
    Evacuation->UpdateOcclusion(Eye, Ground, bReducedMotion);
    GuideOpacity = bCrossing ? FMath::SmoothStep(.45f, .72f, Zoom) : 0.f;
    if (bCrossing) Evacuation->GetTrip().ReadRoute(RouteGuide, GuideOpacity > 0.f);
    Vortex->Animate(Ground, RadiusCm(), VisualTime, Eye, MotionBlend);
}

void AStormController::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    OutResult.Location = Eye;
    OutResult.Rotation = ViewAngles;
    OutResult.FOV = 85.f;
    OutResult.bConstrainAspectRatio = false;
}

void AStormController::ToggleMute()
{
    bMuted = !bMuted;
    ClearAudio();
    GConfig->SetBool(TEXT("WindTest"), TEXT("Muted"), bMuted, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}
