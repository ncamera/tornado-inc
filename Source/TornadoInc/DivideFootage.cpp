#include "StormController.h"
#include "DivideRoutes.h"
#include "DivideCity.h"
#include "DivideRiver.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// Both the timing path and the film drive the live camera and the same fixed-step run.
// Rotate the view during the holds on each feeder. The next leg then uses the new heading.
void AStormController::AdvanceBridgeInput()
{
    static const Divide::FRoute Pattern(Divide::ERoute::Bridge);
    const float T = float(RiverRun.Tick * Divide::Dt);
    Orbit = 90.f * (FMath::SmoothStep(24.f, 27.f, T) - FMath::SmoothStep(40.2f, 43.35f, T));
    const bool bNear = (T >= 3.75f && T < 8.95f) || (T >= 14.15f && T < 19.35f) ||
        (T >= 26.5f && T < 30.f) || (T >= 34.8f && T < 37.8f) ||
        (T >= 42.65f && T < 48.f) || (T >= 54.95f && T < 58.f) || (T >= 63.5f && T < 68.65f);
    ZoomGoal = bNear ? 0.f : 1.f;
    for (int Index = 0; Index < 2; ++Index)
    {
        const auto Control = Pattern.At(RiverRun.Tick);
        bWide = Control.Wide;
        bSlow = Control.Slow;
        const FVector Move = FRotator(0, Orbit, 0).UnrotateVector(FVector(Control.Direction.X, Control.Direction.Y, 0));
        StepRiver(Divide::Dt, FVector2D(Move.X, Move.Y));
    }
}

void AStormController::DriveBridgeFrame()
{
    AdvanceBridgeInput();
    FrameStorm(1.f / 60.f);
}

void AStormController::RecordCircuit(float Dt)
{
    constexpr int Duration = 72 * 60;
    auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    if (Film.Warmup < 90)
    {
        if (++Film.Warmup == 1)
        {
            if (Scale) Scale->Set(100.f, ECVF_SetByCode);
            bHighDetail = true;
            StartRun();
            Film.Report = FString::Printf(TEXT("Route Circuit preview=%d\n"), bRoutePreview);
        }
        FrameStorm(0.f);
        return;
    }

    const int Frame = Film.Tick;
    const auto& D = RiverRun.Damage;
    if (Frame == Duration)
    {
        auto Verify = [&](bool bOk, const TCHAR* Test)
        {
            if (!bOk) ++Failures;
            Film.Report += FString::Printf(TEXT("FootageCheck %s %s\n"), bOk ? TEXT("PASS") : TEXT("FAIL"), Test);
        };
        FVector2D Size = FVector2D::ZeroVector;
        if (auto* View = GetWorld()->GetGameViewport()) View->GetViewportSize(Size);
        Verify(Size == FVector2D(1280,720) && Scale && Scale->GetInt() == 100, TEXT("native 720p"));
        Verify(Film.bCadence && Film.Captures == (bRoutePreview ? 0 : Duration / 2) &&
            !FScreenshotRequest::IsScreenshotRequested() && RiverRun.Tick == 8640, TEXT("continuous clock"));
        Film.Report.Appendf(TEXT("Peak range ratio %.6f deck=%d transitions=%d\n"),
            Film.PeakRatio, Film.DeckTicks, Film.TransitionMask);
        Verify(Film.bFraming && Film.PeakRatio < 1.13 && Film.bSteered &&
            Film.NearTicks > 600 && Film.AerialTicks > 900 && Zoom > .99f, TEXT("continuous camera"));
        Verify(Film.bCrossed && Film.bCenter && Film.DeckTicks == 496, TEXT("bridge from bank to bank"));
        Verify(Film.TransitionMask == 7 && D.Reserve == Divide::EReserve::Locked &&
            D.Structures[Divide::WestFeeder].FallTick == 3206 && D.Structures[Divide::EastFeeder].FallTick == 5144,
            TEXT("zoom on collapse and both outages"));
        Verify(Film.bPopulation && Sheltered == 6 && Waiting == 66, TEXT("evacuation accounting"));
        Verify(RiverRun.VictoryTick == 1725 && D.Warehouses == 8 && D.Wings == 2 && D.Latched &&
            D.Structures[Divide::FirstWing + 1].FallTick == 8265 && Score == 35000, TEXT("full circuit"));
        Film.Report.Appendf(TEXT("FootageCheck complete failures=%d frames=%d ticks=%d\n"),
            Failures, Film.Captures, Film.Tick);
        FFileHelper::SaveStringToFile(Film.Report, *(FPaths::ProjectSavedDir() / TEXT("Footage.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
        return;
    }
    const FVector Before = Ground;
    DriveBridgeFrame();
    Film.bCadence &= FApp::UseFixedTimeStep() && FMath::IsNearlyEqual(Dt, 1.f / 60.f, .00001f) &&
        RiverRun.Tick == 2 * (Frame + 1);
    const double Range = FVector::Distance(Eye, Ground);
    if (Film.PreviousRange > 0.)
        Film.PeakRatio = FMath::Max(Film.PeakRatio, FMath::Max(Range / Film.PreviousRange, Film.PreviousRange / Range));
    Film.PreviousRange = Range;

    const auto At = RiverRun.Ground;
    if (Divide::OverWater(At))
    {
        ++Film.DeckTicks;
        Film.bCrossed &= Divide::OnBridge(At) && FMath::Abs(At.X - Divide::Fork.X) < .1 &&
            City->BridgeSightlineClear(Eye, At);
        Film.bCenter |= FMath::Abs(At.Y - Divide::Channel(At.X)) < .2 && Ground.Z > 875.;
    }
    const FVector InView = ViewAngles.UnrotateVector(Ground - Eye);
    const double Width = 2. * InView.X * FMath::Tan(FMath::DegreesToRadians(42.5));
    const double X = .5 + InView.Y / Width;
    const double Y = .5 - InView.Z / Width * (16. / 9.);
    Film.bFraming &= Width > 0. && X > .24 && X < .39 && Y > .5 && Y < .8;
    Film.NearTicks += Zoom < .01f;
    Film.AerialTicks += Zoom > .99f;
    Film.bSteered |= (Ground - Before).Size() > 18. && Zoom > .1f && Zoom < .9f;
    Film.bPopulation &= Sheltered + Waiting + Passengers == 72 && FMath::Min3(Sheltered, Waiting, Passengers) >= 0;
    if (Zoom > .1f && Zoom < .9f)
    {
        if (RiverRun.Tick == 478) Film.TransitionMask |= 1;
        if (RiverRun.Tick == 3206) Film.TransitionMask |= 2;
        if (RiverRun.Tick == 5144) Film.TransitionMask |= 4;
    }

    if (!(Frame % 30) || Frame == Duration - 1)
        Film.Report.Appendf(TEXT("Frame %d tick=%d x=%.2f y=%.2f zoom=%.3f screen=(%.3f,%.3f) lights=%d score=%d\n"),
            Frame, RiverRun.Tick, At.X, At.Y, Zoom, X, Y, River->ReflectedLights(), Score);
    if (!bRoutePreview && Frame % 2 == 0)
    {
        Film.bCadence &= !FScreenshotRequest::IsScreenshotRequested();
        const FString Name = FString::Printf(TEXT("Frame%04d.png"), Film.Captures++);
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), Name), true, false);
    }
    ++Film.Tick;
}
