#include "StormController.h"
#include "StormDebris.h"
#include "StormStreet.h"
#include "StormWorkshop.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// The offscreen movie advances the entire world once per tick, including the solver.
// Never use the wall clock from this path as a performance measurement.
void AStormController::RecordFootage(float Dt)
{
    constexpr int32 Duration = 720;
    auto Verify = [this](bool bPass, const TCHAR* Check)
    {
        if (!bPass) ++Failures;
        Film.Report += FString::Printf(TEXT("FootageCheck %s %s\n"), bPass ? TEXT("PASS") : TEXT("FAIL"), Check);
    };
    auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    if (Film.Warmup == 0)
    {
        if (Scale) Scale->Set(100.f, ECVF_SetByCode);
        ShowMenu(true);
        StartRun();
        bWide = true;
    }
    if (Film.Warmup < 90)
    {
        ++Film.Warmup;
        FrameStorm(0.f);
        return;
    }

    const int32 N = Film.Tick;
    const auto* Roof = Street->GetWorkshop();
    const auto Stats = Roof->GetDebris()->Stats();
    if (N == Duration)
    {
        FVector2D Size = FVector2D::ZeroVector;
        if (auto* View = GetWorld()->GetGameViewport()) View->GetViewportSize(Size);
        Verify(Size == FVector2D(1920, 1080) && Scale && Scale->GetInt() == 100, TEXT("native 1080p"));
        Verify(Film.bCadence && Film.Captures == Duration / 2 && !FScreenshotRequest::IsScreenshotRequested(),
            TEXT("60 Hz world and 30 fps capture"));
        Verify(Film.bPopulation && Sheltered >= 6, TEXT("continuous evacuation"));
        Verify(Film.bLift && Film.bTear && Stats.Steel == 24 && Stats.Timber == 7 && !Stats.InvalidPoses &&
            Stats.MetalHits && Stats.WoodHits && Stats.FloorHits && Stats.WindSamples, TEXT("physical roof sequence"));
        Film.Report += FString::Printf(TEXT("Largest consecutive range ratio %.5f\n"), Film.PeakRatio);
        Verify(Film.PeakRatio < 1.12, TEXT("bounded camera scale change"));
        Verify(Film.bFraming && Film.bSteered && Film.AerialTicks >= 120 && Zoom < .01f, TEXT("continuous zoom and steering"));
        Verify(Shops == 2 && Score == 3000 + Broken * 100 && FMath::IsNearlyEqual(TimeLeft, 168.f, .02f),
            TEXT("single credit and game clock"));
        Film.Report += FString::Printf(TEXT("FootageCheck complete failures=%d frames=%d ticks=%d\n"),
            Failures, Film.Captures, Film.Tick);
        FFileHelper::SaveStringToFile(Film.Report, *(FPaths::ProjectSavedDir() / TEXT("Footage.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
        return;
    }
    Film.bCadence &= FApp::UseFixedTimeStep() && FMath::IsNearlyEqual(Dt, 1.f / 60.f, .00001f);
    // Approach along Main Street. Sweep the exposed trusses, then scout the junction
    // in focused mode and come back along the lane while the debris settles.
    FVector2D Move = FVector2D::ZeroVector;
    if (N < 97) Move.X = 1;
    if (N >= 302 && N < 326) Move.Y = 1;
    if (N >= 326 && N < 350) Move.Y = -1;
    if (N >= 364 && N < 464) Move.X = 1;
    if (N >= 483 && N < 583) Move.X = -1;
    if (N == 310) bWide = false;
    ZoomGoal = N >= 330 && N < 543 ? 1.f : 0.f;
    const FVector Before = Ground;
    Simulate(Dt, Move);
    FrameStorm(Dt);

    const double Range = FVector::Distance(Eye, Ground);
    if (Film.PreviousRange > 0.)
    {
        const double Ratio = FMath::Max(Range / Film.PreviousRange, Film.PreviousRange / Range);
        Film.PeakRatio = FMath::Max(Film.PeakRatio, Ratio);
    }
    Film.PreviousRange = Range;
    const FVector CameraSpace = ViewAngles.UnrotateVector(Ground - Eye);
    const double ScreenX = .5 + .5 * CameraSpace.Y / (CameraSpace.X * FMath::Tan(FMath::DegreesToRadians(42.5)));
    if (Zoom < .01f) Film.bFraming &= ScreenX > .24 && ScreenX < .39;
    if (Zoom > .99f)
    {
        ++Film.AerialTicks;
        Film.bSteered |= Ground.X > Before.X + 10. && Ground.X > -2100.;
    }
    Film.bPopulation &= Sheltered + Waiting + Passengers == 12 && Sheltered >= 0 && Waiting >= 0 && Passengers >= 0;
    Film.bLift |= Roof->FoldAngle() > 0 && Roof->ReleasedPanels() == 0;
    Film.bTear |= Stats.Steel > 0 && Stats.Steel < 24;
    if (N % 30 == 0 || N == Duration - 1)
    {
        Film.Report += FString::Printf(TEXT("Tick %d time=%.3f x=%.1f y=%.1f zoom=%.3f screenX=%.3f steel=%d timber=%d sheltered=%d score=%d\n"),
            N, TimeLeft, Ground.X, Ground.Y, Zoom, ScreenX, Stats.Steel, Stats.Timber, Sheltered, Score);
    }
    if (N % 2 == 0)
    {
        Film.bCadence &= !FScreenshotRequest::IsScreenshotRequested();
        const FString Name = FString::Printf(TEXT("Frame%04d.png"), Film.Captures++);
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), Name), true, false);
    }
    ++Film.Tick;
}
