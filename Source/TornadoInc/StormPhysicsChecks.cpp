#include "StormController.h"
#include "StormDebris.h"
#include "StormStreet.h"
#include "StormWorkshop.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "GPUProfiler.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "UnrealClient.h"

// Keep the engine's own latest thread readings separate from delayed GPU
// history. Arrival identifies the polling tick, never the source frame.
struct FStormTimings
{
    struct FReading
    {
        int32 Trial;
        bool bPhysical;
        int32 Arrival;
        const TCHAR* Stream;
        int32 Sequence;
        double Milliseconds;
        bool bDisjoint;
    };
    TArray<FReading> Readings;
    FRHIGPUFrameTimeHistory::FState History;
    int32 DeviceSequence = 0;

    FStormTimings() { Readings.Reserve(48000); }

    void Poll(int32 Trial, bool bPhysical, int32 Arrival)
    {
        if (Arrival)
        {
            Readings.Add({Trial, bPhysical, Arrival, TEXT("Game"), Arrival,
                FPlatformTime::ToMilliseconds(GGameThreadTime), false});
            Readings.Add({Trial, bPhysical, Arrival, TEXT("Render"), Arrival,
                FPlatformTime::ToMilliseconds(GRenderThreadTime), false});
        }
        else DeviceSequence = 0;

        // Drain throughout warmup too, so a stale history overrun isn't
        // counted against a new trial. A disjoint pop still has a valid value.
        using EResult = FRHIGPUFrameTimeHistory::EResult;
        uint64 Cycles = 0;
        for (;;)
        {
            const EResult Result = History.PopFrameCycles(Cycles);
            if (Result == EResult::Empty) break;
            if (Arrival)
                Readings.Add({Trial, bPhysical, Arrival, TEXT("GPU"), ++DeviceSequence,
                    FPlatformTime::ToMilliseconds64(Cycles), Result == EResult::Disjoint});
        }
    }

    bool Save() const
    {
        FString Csv = TEXT("Trial,Mode,ArrivalFrame,Stream,Sequence,Milliseconds,Disjoint\n");
        Csv.Reserve(Readings.Num() * 50);
        for (const FReading& R : Readings)
        {
            Csv.Appendf(TEXT("%d,%s,%d,%s,%d,"), R.Trial, R.bPhysical ? TEXT("Physics") : TEXT("Analytic"),
                R.Arrival, R.Stream, R.Sequence);
            if (R.Milliseconds > 0.) Csv.Appendf(TEXT("%.6f"), R.Milliseconds);
            Csv.Appendf(TEXT(",%d\n"), R.bDisjoint ? 1 : 0);
        }
        return FFileHelper::SaveStringToFile(Csv, *(FPaths::ProjectSavedDir() / TEXT("PhysicsTiming.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};

namespace WorkshopReplay
{
    constexpr float Duration = 7.5f;

    int32 Setting(const TCHAR* Name)
    {
        auto* CVar = IConsoleManager::Get().FindConsoleVariable(Name);
        return CVar ? CVar->GetInt() : -1;
    }

    void Capture(const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(),
            FString(Name) + TEXT(".png")), true, false);
    }
}

// A single simulation advance per engine tick allows Chaos to solve between
// observations. The benchmark excludes screenshots, pauses and resets.
void AStormController::RunPhysicsChecks(float Dt)
{
    using namespace WorkshopReplay;
    auto& Run = Replay;
    auto* Workshop = Street->GetWorkshop();
    auto* Debris = Workshop->GetDebris();
    auto Verify = [&](bool bOk, const TCHAR* Test)
    {
        if (!bOk) ++Failures;
        Run.Report += FString::Printf(TEXT("PhysicsCheck %s %s\n"), bOk ? TEXT("PASS") : TEXT("FAIL"), Test);
    };
    auto LaunchProbe = [&]()
    {
        // An identical steel sample aimed through the shop opposite the
        // workshop. No wind, other fragments, poles or score-generating props.
        Debris->ResetBodies();
        const TArray<FStormShapeBox> Box = {{FVector::ZeroVector, FVector(60, 40, 40)}};
        Debris->Release(0, FTransform(FVector(-3780, -725, 280)), Box, FVector(0, -1900, 0), FVector::ZeroVector);
        Run.ProbeTime = 0.f;
        Run.bProbe = true;
    };
    auto Finish = [&]()
    {
        StartRun();
        FrameStorm(0.f);
        TArray<FStormEvent> Stale;
        Debris->Drain(Stale);
        const auto Clean = Debris->Stats();
        Verify(!Clean.Steel && !Clean.Timber && !Clean.Awake && !Clean.WoodHits && !Clean.MetalHits &&
            !Workshop->ReleasedPanels() && !Score && Stale.IsEmpty(), TEXT("clean retry"));
        if (bComparePhysics)
        {
            Verify(FFileHelper::SaveStringToFile(Run.Csv, *(FPaths::ProjectSavedDir() / TEXT("Physics.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM), TEXT("timing samples"));
            Verify(Run.Timings->Save(), TEXT("independent timers"));
        }
        Run.Report += FString::Printf(TEXT("PhysicsCheck complete failures=%d\n"), Failures);
        FFileHelper::SaveStringToFile(Run.Report, *(FPaths::ProjectSavedDir() / TEXT("Physics.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    };
    auto BeginTrial = [&]()
    {
        // Reverse the second pair to vary the order of warm and cold samples.
        ++Run.Trial;
        Run.bPhysical = !bComparePhysics || Run.Trial == 1 || Run.Trial == 2 || Run.Trial == 5;
        Workshop->SetPhysical(Run.bPhysical);
        StartRun();
        Ground = FVector(-3780, 0, 0);
        Shape = 1.f;
        bWide = true;
        bCaptions = !bComparePhysics;
        Run.Frame = 0;
        Run.Elapsed = 0.f;
        Run.bZoomed = false;
        Run.Warmup = 0.f;
        Run.Stamp = 0.;
        Run.Report += FString::Printf(TEXT("Trial %d %s\n"), Run.Trial / 2 + 1,
            Run.bPhysical ? TEXT("Physics") : TEXT("Analytic"));
        FrameStorm(0.f);
    };
    if (Run.Trial < 0)
    {
        if (auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
            Scale->Set(100.f, ECVF_SetByCode);
        FVector2D Screen = FVector2D::ZeroVector;
        if (auto* View = GetWorld()->GetGameViewport()) View->GetViewportSize(Screen);
        Run.Report = FString::Printf(TEXT("Output %.0fx%.0f screenPercentage=%d shadows=%d effects=%d post=%d aa=%d vsync=%d\n"),
            Screen.X, Screen.Y, Setting(TEXT("r.ScreenPercentage")), Setting(TEXT("sg.ShadowQuality")),
            Setting(TEXT("sg.EffectsQuality")), Setting(TEXT("sg.PostProcessQuality")),
            Setting(TEXT("r.AntiAliasingMethod")), Setting(TEXT("r.VSync")));
        if (bComparePhysics)
        {
            Verify((Screen.X == 1920. && Screen.Y == 1080.) || (Screen.X == 3840. && Screen.Y == 2160.),
                TEXT("benchmark output"));
            Run.Report += FString::Printf(TEXT("RHI=%s\nGPU=%s\nDriver=%s\n"),
                GDynamicRHI ? GDynamicRHI->GetName() : TEXT("Unknown"), *GRHIAdapterName, *GRHIAdapterInternalDriverVersion);
            Run.Timings = MakeShared<FStormTimings>();
        }
        else Verify(Screen.X == 1920. && Screen.Y == 1080., TEXT("1080p output"));
        Verify(Setting(TEXT("r.ScreenPercentage")) == 100, TEXT("native rendering scale"));
        Run.Csv = TEXT("Trial,Mode,Frame,DeltaMs,MemoryMiB,Steel,Timber,Awake,MetalHits,WoodHits,FloorHits,WallHits,WindSamples,InvalidPoses,Score\n");
        BeginTrial();
        return;
    }
    if (bComparePhysics)
        Run.Timings->Poll(Run.Trial / 2 + 1, Run.bPhysical, Run.Stamp > 0. ? Run.Frame + 1 : 0);
    if (Run.Warmup < (Run.Trial == 0 ? 1.5f : .65f))
    {
        Run.Warmup += Dt;
        FrameStorm(0.f);
        return;
    }

    if (!bComparePhysics && !Run.bStandingTested && !Run.bProbe)
    {
        LaunchProbe();
        return;
    }
    if (Run.bProbe)
    {
        Run.ProbeTime += Dt;
        if (Run.ProbeTime < .52f) return;
        FTransform Probe = FTransform::Identity;
        const bool bValid = Debris->Pose(0, Probe);
        const auto Hits = Debris->Stats().ShopHits;
        const double Y = Probe.GetLocation().Y;
        Run.Report += FString::Printf(TEXT("Shop probe Y=%.1f hits=%d\n"), Y, Hits);
        Run.bProbe = false;
        if (Run.bFinishedTrial)
        {
            Verify(bValid && !Hits && Y < -1500. && Score == 3200, TEXT("cleared shop passage"));
            Finish();
        }
        else
        {
            Verify(bValid && Hits > 0 && Y > -1230. && !Score, TEXT("standing shop collision"));
            Run.bStandingTested = true;
            Debris->ResetBodies();
        }
        return;
    }
    const double Now = FPlatformTime::Seconds();
    const auto Stats = Debris->Stats();
    if (bComparePhysics && Run.Stamp > 0.)
    {
        if (Run.Frame % 20 == 0)
            Run.Memory = double(FPlatformMemory::GetStats().UsedPhysical) / (1024. * 1024.);
        Run.Csv += FString::Printf(TEXT("%d,%s,%d,%.4f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),
            Run.Trial / 2 + 1, Run.bPhysical ? TEXT("Physics") : TEXT("Analytic"), ++Run.Frame,
            (Now - Run.Stamp) * 1000., Run.Memory, Stats.Steel, Stats.Timber, Stats.Awake,
            Stats.MetalHits, Stats.WoodHits, Stats.FloorHits, Stats.WallHits, Stats.WindSamples, Stats.InvalidPoses, Score);
    }
    Run.Stamp = Now;

    if (!bComparePhysics && !Run.bPausedOnce && Run.Elapsed >= 2.55f)
    {
        if (!bSuspended)
        {
            bSuspended = true;
            ReferenceClock = TimeLeft;
            for (int32 Id = 0; Id < 31; ++Id)
            {
                FTransform Pose;
                if (Debris->Pose(Id, Pose)) Run.Held.Add(Id, Pose);
            }
            Verify(Run.Held.Num() == 24 && Stats.Awake > 0, TEXT("airborne steel"));
            FrameStorm(Dt);
            Capture(TEXT("PhysicsPause"));
            return;
        }
        Run.Paused += Dt;
        FrameStorm(Dt);
        if (Run.Paused < .45f) return;
        bool bUnchanged = true;
        for (const auto& Pair : Run.Held)
        {
            FTransform Pose;
            bUnchanged &= Debris->Pose(Pair.Key, Pose) && Pose.Equals(Pair.Value, .01);
        }
        Verify(bUnchanged && Debris->FreezeVerified() && TimeLeft == ReferenceClock, TEXT("frozen transforms and clock"));
        Run.bPausedOnce = true;
        bSuspended = false;
    }
    if (!bComparePhysics && Run.bPausedOnce && !Run.bMoved && Run.Elapsed > 2.8f)
    {
        for (const auto& Pair : Run.Held)
        {
            FTransform Pose;
            if (Debris->Pose(Pair.Key, Pose) && FVector::Dist(Pose.GetLocation(), Pair.Value.GetLocation()) > 5.)
                Run.bMoved = true;
        }
    }
    if (Run.Elapsed >= Duration)
    {
        Run.Report += FString::Printf(TEXT("Released %d metal %d wood, awake %d, hits %d steel %d wood %d floor %d wall, wind %d, minZ %.2f, maxSpeed %.2f, invalid %d, points %d\n"),
            Stats.Steel, Stats.Timber, Stats.Awake, Stats.MetalHits, Stats.WoodHits, Stats.FloorHits, Stats.WallHits,
            Stats.WindSamples, Stats.LowestCenter, Stats.MaxSpeed, Stats.InvalidPoses, Score);
        Verify(Shops == 2 && Score == 3200 && Chain == 2, TEXT("single structural credit"));
        Verify(Run.bZoomed && Zoom < .01f, TEXT("zoom round trip"));
        if (Run.bPhysical)
        {
            Verify(Stats.Steel == 24 && Stats.Timber == 7 && Stats.InvalidPoses == 0, TEXT("bounded workshop bodies"));
            Verify(Stats.WindSamples > 0 && Stats.FloorHits > 0 && Stats.MetalHits > 0 && Stats.WoodHits > 0,
                TEXT("wind and material contacts"));
        }
        else Verify(!Stats.Steel && !Stats.Timber, TEXT("analytical comparison"));
        if (!bComparePhysics)
        {
            Verify(Run.bMoved && Run.bPausedOnce && Debris->ResumeVerified(), TEXT("resumed flight"));
            Verify(CueCounts[int32(EStormCue::MetalImpact)] > Run.PreviousMetal &&
                CueCounts[int32(EStormCue::WoodImpact)] > Run.PreviousTimber, TEXT("contact feedback"));
        }
        if (bComparePhysics && Run.Trial < 5)
        {
            BeginTrial();
            return;
        }
        Run.bFinishedTrial = true;
        if (bComparePhysics) Finish();
        else LaunchProbe();
        return;
    }

    // Hold over the paired shops. After the second break, steer within the
    // cleared area and narrow the core to let distant pieces settle.
    const float T = Run.Elapsed;
    const FVector2D Move = T >= 3.35f && T < 3.7f ? FVector2D(0, 1) :
        T >= 3.7f && T < 4.4f ? FVector2D(0, -1) : FVector2D::ZeroVector;
    if (T > 4.4f) bWide = false;
    ZoomGoal = (T >= 3.25f && T < 4.25f) || (T >= 4.65f && T < 5.55f) ? 1.f : 0.f;
    Simulate(Dt, Move);
    FrameStorm(Dt);
    Run.Elapsed += Dt;
    Run.bZoomed |= Zoom > .99f;
    if (!bComparePhysics)
    {
        if (!Run.bLift && T > 1.72f)
        {
            Run.bLift = true;
            Capture(TEXT("PhysicsLift"));
        }
        if (!Run.bAir && T > 2.35f)
        {
            Run.bAir = true;
            Run.PreviousMetal = CueCounts[int32(EStormCue::MetalImpact)];
            Run.PreviousTimber = CueCounts[int32(EStormCue::WoodImpact)];
            Capture(TEXT("PhysicsAir"));
        }
        if (!Run.bRubble && T > 7.f)
        {
            Run.bRubble = true;
            Capture(TEXT("PhysicsRubble"));
        }
    }
}
