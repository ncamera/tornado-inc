#include "StormJourneyFilm.h"
#include "StormController.h"
#include "StormEvacuation.h"
#include "StormStreet.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace StormJourney
{
    constexpr int32 Duration = 84 * 60;

    // Mirror only the first attack. Follow the slower bypass with later eastward moves.
    FVector2D Controls(int32 Tick, bool bDetour)
    {
        auto Between = [Tick](int32 First, int32 End) { return Tick >= First && Tick < End; };
        if (Tick < 399 || Between(1260, 1340) || Between(2160, 2231) ||
            (bDetour ? Between(3060, 3192) || Between(3600, 3844) : Between(2640, 2772) || Between(3180, 3314)))
            return {1., 0.};
        if (bDetour && Between(3844, 3872)) return {0., 1.};
        if (Between(399, 448)) return {0., bDetour ? 1. : -1.};
        if (Between(600, 649)) return {0., bDetour ? -1. : 1.};
        if (Between(649, 951)) return {-1., 0.};
        if (Between(951, 1000)) return {0., 1.};
        if (Between(1170, 1235)) return {0., -1.};
        return FVector2D::ZeroVector;
    }

    float ZoomTarget(int32 Tick, bool bDetour)
    {
        if (Tick < 1980)
        {
            if (Tick >= 975 && Tick < 1190) return .22f;
            if (Tick >= 1190 && Tick < 1570) return .54f;
            return 0.f;
        }
        if (Tick < 2520) return 1.f;
        if (bDetour) return Tick < 4140 ? .82f : 0.f;
        return .30f;
    }

    // The 720p projection alone cannot detect the shop between a rider and
    // the camera. Bound the second stop wall, canopy, cellar, pole and sign.
    bool PickupClear(const FVector& Eye, const FVector& Point)
    {
        const FBox Cover[] = {
            {FVector(-2770, 1220, 0), FVector(-1010, 3040, 850)},
            {FVector(-2770, 1080, 280), FVector(-1010, 1240, 380)},
            {StormRoad::Cellar(1) + FVector(-118, -45, -15), StormRoad::Cellar(1) + FVector(118, 140, 239)},
            {FVector(-1414, 949, 0), FVector(-1386, 977, 1040)},
            {FVector(-1190, 859, 0), FVector(-1088, 896, 310)}
        };
        for (const FBox& Box : Cover)
            if (FMath::LineBoxIntersection(Box, Eye, Point, Point - Eye)) return false;
        return true;
    }

    // No skipped or repeated arrivals. The first group has to reach its local
    // entrance, while every member of the second must board and leave at the door.
    bool Transition(int32 Id, EStormJourney Before, const FStormPerson& Person, const FStormCoach& Coach)
    {
        using State = EStormJourney;
        if (Id < StormRoad::Population / 2)
        {
            return (Before == State::Waiting && Person.State == State::Escaping) ||
                (Before == State::Escaping && Person.State == State::Sheltered &&
                    Person.Feet.Equals(StormRoad::Cellar(0), .01));
        }
        const bool bStopped = Coach.Speed == 0.f && !Coach.bWindHold;
        if (Before == State::Waiting)
            return Person.State == State::Boarding && bStopped && Coach.Open == 1.f;
        if (Before == State::Boarding)
            return Person.State == State::Aboard && bStopped && Coach.Open > .95f &&
                Person.Feet.Equals(Coach.Entrance(), .1);
        if (Before == State::Aboard)
            return Person.State == State::Exiting && bStopped && Coach.Open == 1.f &&
                Person.Feet.Equals(Coach.Entrance(), 4.);
        return Before == State::Exiting && Person.State == State::Sheltered &&
            Person.Feet.Equals(StormRoad::Refuge, .01);
    }
}

void AStormController::RecordJourney(float Dt)
{
    FStormJourneyFilm& Run = JourneyFilm;
    auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    if (!Run.Warmup)
    {
        if (Scale) Scale->Set(100.f, ECVF_SetByCode);
        bCaptions = true;
        bMuted = bReducedMotion = bLargeHUD = bHighContrast = bRoutePreview;
        ShowMenu(true);
        StartRun();
        Run.Report = FString::Printf(TEXT("Route %s preview=%d\n"),
            bRouteDetour ? TEXT("Detour") : TEXT("Direct"), int32(bRoutePreview));
    }
    if (Run.Warmup < 90)
    {
        ++Run.Warmup;
        FrameStorm(0.f);
        return;
    }

    const int32 N = Run.Tick;
    const FStormRescue& Trip = Evacuation->GetTrip();
    const FStormCoach& Coach = Trip.Coach;
    if (N == StormJourney::Duration)
    {
        auto Verify = [&](bool bPass, const TCHAR* Check)
        {
            if (!bPass) ++Failures;
            Run.Report += FString::Printf(TEXT("FootageCheck %s %s\n"), bPass ? TEXT("PASS") : TEXT("FAIL"), Check);
        };
        FVector2D Size = FVector2D::ZeroVector;
        if (auto* View = GetWorld()->GetGameViewport()) View->GetViewportSize(Size);
        Verify(Size == FVector2D(1280, 720) && Scale && Scale->GetInt() == 100, TEXT("native 720p"));
        Verify(Run.bCadence && Run.Captures == (bRoutePreview ? 0 : N / 2) &&
            !FScreenshotRequest::IsScreenshotRequested() && FMath::Abs(Trip.Elapsed - 84.) < .01 &&
            FMath::Abs(TimeLeft - 96.f) < .1f, TEXT("uninterrupted 60 Hz trip"));
        Verify(bCaptions && bMuted == bRoutePreview && bReducedMotion == bRoutePreview &&
            bLargeHUD == bRoutePreview && bHighContrast == bRoutePreview, TEXT("presentation settings"));
        Verify(Run.bPopulation && Run.bTransitions && Sheltered == StormRoad::Population &&
            !Waiting && !Passengers, TEXT("six cellar and six bus arrivals"));
        Verify(Run.bBraking && Run.bHeldDuringEscape && Run.bResumed, TEXT("brake during escape and resume"));
        Verify(Run.bApproach && Run.bFork && Run.bRoute && Run.bBypass == bRouteDetour &&
            Trip.bCommitted && Coach.Speed == 0.f && FMath::Abs(Coach.Position.X - 7760.) < 1. &&
            FMath::Abs(Coach.Position.Y - StormRoad::Refuge.Y) < 1., TEXT("lane and committed route"));
        const auto Fronts = Street->GetFallenFronts();
        Verify(Fronts.Num() == 2 && Fronts[0].Equals(FVector(3780., bRouteDetour ? 1230. : -1230., 0.)) &&
            Fronts[1].Equals(FVector(-3780., 1230., 0.)) && Run.bScore &&
            CueCounts[int32(EStormCue::Reward)] == 2, TEXT("matched attacks and structural credit"));
        Run.Report += FString::Printf(TEXT("Visible ticks pickup=%d fork=%d turn=%d exit=%d\n"),
            Run.PickupsInView, Run.ForkInView, Run.TurnInView, Run.ExitsInView);
        Verify(Run.PickupsInView >= 60 && Run.ForkInView >= 30 && Run.TurnInView >= 60 &&
            Run.ExitsInView >= 60, TEXT("coach projected during service and turns"));
        Verify(Run.bDoorClear, TEXT("boarding sight lines and curbside arrivals"));
        Run.Report += FString::Printf(TEXT("FootageCheck complete failures=%d frames=%d ticks=%d\n"),
            Failures, Run.Captures, N);
        FFileHelper::SaveStringToFile(Run.Report, *(FPaths::ProjectSavedDir() / TEXT("Footage.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
        return;
    }

    Run.bCadence &= FApp::UseFixedTimeStep() && FMath::IsNearlyEqual(Dt, 1.f / 60.f, .00001f);
    // Orbit only when input is neutral. The wider comfort camera needs less
    // yaw to look along the sidewalk. Bypass arrivals face the opposite curb.
    float Look = 0.f;
    if (N >= 1400 && N < 1978) Look = bReducedMotion ? -9.f : -18.f;
    if (!bRouteDetour && N >= 3320) Look = 18.f;
    if (bRouteDetour && N >= 3880) Look = 88.f;
    Orbit = FMath::FInterpConstantTo(Orbit, Look, Dt, 25.f);
    ZoomGoal = StormJourney::ZoomTarget(N, bRouteDetour);
    const float PriorSpeed = Coach.Speed;
    const bool bWasCommitted = Trip.bCommitted;
    const int32 PriorShops = Shops;
    Simulate(Dt, StormJourney::Controls(N, bRouteDetour));
    FrameStorm(Dt);

    // Project the rendered coach center with the same horizontal FOV and aspect
    // as the capture. Check actor cutaway separately from geometric projection.
    const FVector Local = ViewAngles.UnrotateVector(Coach.Position + FVector(0., 0., 170.) - Eye);
    const double HalfWidth = Local.X * FMath::Tan(FMath::DegreesToRadians(42.5));
    const double SX = HalfWidth > 0. ? .5 + .5 * Local.Y / HalfWidth : -1.;
    const double SY = HalfWidth > 0. ? .5 - (8. / 9.) * Local.Z / HalfWidth : -1.;
    const bool bVisible = Evacuation->IsBusVisible() && SX > .05 && SX < .95 && SY > .18 && SY < .82;

    bool bEscape = false, bBoarding = false, bExiting = false;
    int32 Aboard = 0, Safe = 0;
    for (int32 Id = 0; Id < StormRoad::Population; ++Id)
    {
        const FStormPerson& P = Trip.People[Id];
        Aboard += P.State == EStormJourney::Aboard;
        Safe += P.State == EStormJourney::Sheltered;
        bEscape |= P.State == EStormJourney::Escaping;
        bBoarding |= P.State == EStormJourney::Boarding;
        bExiting |= P.State == EStormJourney::Exiting;
        if (P.State == EStormJourney::Boarding)
            Run.bDoorClear &= StormJourney::PickupClear(Eye, P.Feet + FVector(0., 0., 100.));
        if (P.State == Run.Last[Id]) continue;
        const bool bValid = StormJourney::Transition(Id, Run.Last[Id], P, Coach);
        Run.bTransitions &= bValid;
        Run.Report += FString::Printf(TEXT("t=%.3f resident=%d state=%d->%d feet=(%.1f,%.1f) door=%.2f valid=%d\n"),
            Trip.Elapsed, Id, int32(Run.Last[Id]), int32(P.State), P.Feet.X, P.Feet.Y, Coach.Open, int32(bValid));
        Run.Last[Id] = P.State;
    }
    Run.bPopulation &= Aboard == Passengers && Safe == Sheltered &&
        Waiting == StormRoad::Population - Aboard - Safe;
    Run.bScore &= Shops <= 2 && !ElevatorStage && Score == Broken * 100 + Shops * (Shops + 1) * 500;
    Run.bBraking |= Coach.bWindHold && Coach.bBraking && Coach.Speed < PriorSpeed;
    Run.bHeldDuringEscape |= bEscape && Coach.bWindHold && Coach.Speed == 0.f;
    Run.bResumed |= Run.bHeldDuringEscape && !Coach.bWindHold && Coach.Speed > 50.f && !Trip.bCommitted;
    if (!Trip.bCommitted && Shops)
    {
        Run.bApproach = true;
        Run.bRoute &= (Trip.BarrierX > 0.) == bRouteDetour;
    }
    if (Trip.bCommitted && !bWasCommitted)
        Run.bFork = Passengers == 6 && Sheltered == 6 && FMath::Abs(Coach.Position.X + 1080.) < 10.;
    Run.bRoute &= !Coach.bBlocked && Coach.bDetour == (Trip.bCommitted && bRouteDetour);
    Run.bBypass |= Coach.Position.Y > 4200.;
    const FVector Door = Coach.Entrance() + FVector(0., 0., 100.);
    if (bBoarding)
        Run.bDoorClear &= bVisible && Eye.Y > Door.Y && StormJourney::PickupClear(Eye, Door);
    if (bExiting)
    {
        const FBox LastShop(FVector(4815, 1080, 0), FVector(6465, 3040, 510));
        Run.bDoorClear &= bVisible && (bRouteDetour ? Eye.X > Door.X : Eye.X < Door.X) &&
            !FMath::LineBoxIntersection(LastShop, Eye, Door, Door - Eye);
    }
    Run.PickupsInView += bVisible && bBoarding;
    Run.ExitsInView += bVisible && bExiting;
    Run.ForkInView += bVisible && Zoom > .9f && FMath::Abs(Coach.Position.X + 1080.) < 300.;
    Run.TurnInView += bVisible && FMath::Abs(Coach.Steering) > 5.f;
    if (N % 60 == 0 || N == StormJourney::Duration - 1 || PriorShops != Shops ||
        Run.bHold != Coach.bWindHold || bWasCommitted != Trip.bCommitted)
    {
        Run.Report += FString::Printf(TEXT("Tick %d t=%.3f x=%.1f y=%.1f zoom=%.3f bus=(%.1f,%.1f) speed=%.1f ")
            TEXT("uv=(%.3f,%.3f) visible=%d hold=%d barrier=%.0f committed=%d detour=%d ")
            TEXT("sheltered=%d aboard=%d shops=%d score=%d\n"), N, Trip.Elapsed, Ground.X, Ground.Y, Zoom,
            Coach.Position.X, Coach.Position.Y, Coach.Speed, SX, SY, int32(bVisible), int32(Coach.bWindHold),
            Trip.BarrierX, int32(Trip.bCommitted), int32(Coach.bDetour), Sheltered, Passengers, Shops, Score);
    }
    Run.bHold = Coach.bWindHold;
    if (!bRoutePreview && N % 2 == 0)
    {
        Run.bCadence &= !FScreenshotRequest::IsScreenshotRequested();
        const FString Name = FString::Printf(TEXT("Frame%04d.png"), Run.Captures++);
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), Name), true, false);
    }
    ++Run.Tick;
}
