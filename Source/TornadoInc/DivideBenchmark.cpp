#include "StormController.h"

#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Kismet/KismetSystemLibrary.h"
#include "StormTimings.h"
#include "UnrealClient.h"

struct FDivideBenchmark
{
    // Intervals in simulation ticks. A frame advances two ticks, so the
    // recorded end ticks of the first interval are 242, 244, ... 720.
    struct FWindow { int32 Begin, End; };
    static constexpr FWindow Windows[] = {{240, 720}, {3000, 4320}, {4920, 5400}};
    static constexpr int32 Warmup = 2 * Divide::Hz;
    static constexpr int32 FramesPerTrial = 1140;
    static constexpr int32 TrialCount = 6;
    struct FSample
    {
        int32 Trial, Frame, Tick;
        bool bHigh;
        double Milliseconds, Memory;
    };
    TArray<FSample> Frames;
    FStormTimings Timings;
    FString Report;
    int32 Trial = 0;
    int32 Window = 0;
    int32 Frame = 0;
    double Stamp = 0.;
    double Memory = 0.;
    bool bCrossed = false;
    bool bNear = false;
    bool bAerial = false;

    bool SaveFrames() const
    {
        FString Csv = TEXT("Trial,Mode,Frame,Tick,Milliseconds,MemoryMiB\n");
        Csv.Reserve(Frames.Num() * 48);
        for (const auto& S : Frames)
            Csv.Appendf(TEXT("%d,%s,%d,%d,%.6f,%.2f\n"), S.Trial, S.bHigh ? TEXT("High") : TEXT("Low"),
                S.Frame, S.Tick, S.Milliseconds, S.Memory);
        return FFileHelper::SaveStringToFile(Csv, *(FPaths::ProjectSavedDir() / TEXT("DivideFrames.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};

void AStormController::BenchmarkRiver()
{
    const double Now = FPlatformTime::Seconds();
    if (!RiverBenchmark) RiverBenchmark = MakeShared<FDivideBenchmark>();
    auto& B = *RiverBenchmark;
    auto Verify = [&](bool bSuccess, const TCHAR* Check)
    {
        if (!bSuccess)
        {
            ++Failures;
            B.Report.Appendf(TEXT("DivideBenchmark FAIL trial=%d tick=%d %s\n"), B.Trial, RiverRun.Tick, Check);
        }
    };
    auto Finish = [&]()
    {
        Verify(B.Frames.Num() == B.FramesPerTrial * B.TrialCount, TEXT("complete frame count"));
        Verify(B.SaveFrames(), TEXT("frame data"));
        Verify(B.Timings.Save(TEXT("DivideTiming.csv"), TEXT("High"), TEXT("Low")), TEXT("independent timers"));
        B.Report.Appendf(TEXT("DivideBenchmark complete failures=%d\n"), Failures);
        FFileHelper::SaveStringToFile(B.Report, *(FPaths::ProjectSavedDir() / TEXT("DivideBenchmark.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    };
    auto BeginTrial = [&]()
    {
        ++B.Trial;
        B.Window = B.Frame = 0;
        B.bCrossed = B.bNear = B.bAerial = false;
        B.Stamp = 0.;
        B.Timings.BeginTrial();
        bHighDetail = (B.Trial & 1) != 0;
        StartRun();
        FrameStorm(0.f);
    };
    if (!B.Trial)
    {
        auto Set = [](const TCHAR* Name, float Value)
        {
            auto* Var = IConsoleManager::Get().FindConsoleVariable(Name);
            if (!Var) return -1;
            Var->Set(Value, ECVF_SetByCode);
            return Var->GetInt();
        };
        const int32 Scale = Set(TEXT("r.ScreenPercentage"), 100.f);
        const int32 Sync = Set(TEXT("r.VSync"), 0.f);
        const int32 Cap = Set(TEXT("t.MaxFPS"), 0.f);
        FVector2D Screen = FVector2D::ZeroVector;
        if (auto* View = GetWorld()->GetGameViewport()) View->GetViewportSize(Screen);
        B.Report = FString::Printf(TEXT("Output %.0fx%.0f screenPercentage=%d vsync=%d maxFPS=%d\n"),
            Screen.X, Screen.Y, Scale, Sync, Cap);
        B.Report.Appendf(TEXT("RHI=%s\nGPU=%s\nDriver=%s\n"),
            GDynamicRHI ? GDynamicRHI->GetName() : TEXT("Unknown"), *GRHIAdapterName, *GRHIAdapterInternalDriverVersion);
        Verify(Screen == FVector2D(1920, 1080) || Screen == FVector2D(3840, 2160), TEXT("output dimensions"));
        Verify(Scale == 100 && !Sync && !Cap, TEXT("native uncapped rendering"));
        Verify(bDivide && !bFilming && !FScreenshotRequest::IsScreenshotRequested(), TEXT("uncaptured district"));
        if (Failures) return Finish();
        B.Frames.Reserve(B.TrialCount * B.FramesPerTrial);
        BeginTrial();
        return;
    }

    // Poll on the tick after the render interval, including the last frame
    // before each gap. Keep asynchronous GPU arrivals in their own stream.
    B.Timings.Poll(B.Trial, bHighDetail, B.Stamp > 0. ? B.Frame + 1 : 0);
    if (B.Stamp > 0.)
    {
        if (B.Frame % 20 == 0)
            B.Memory = double(FPlatformMemory::GetStats().UsedPhysical) / (1024. * 1024.);
        B.Frames.Add({B.Trial, ++B.Frame, RiverRun.Tick, bHighDetail, (Now - B.Stamp) * 1000., B.Memory});
        B.Stamp = 0.;
    }
    if (RiverRun.Tick == B.Windows[B.Window].End)
    {
        const auto& D = RiverRun.Damage;
        if (B.Window == 0) Verify(D.Warehouses == 2, TEXT("paired collapse"));
        if (B.Window == 1)
            Verify(B.bCrossed && !D.WestPowered && D.EastPowered && D.Reserve == Divide::EReserve::Pending,
                TEXT("crossing during transfer"));
        if (++B.Window == int32(UE_ARRAY_COUNT(B.Windows)))
        {
            Verify(!D.WestPowered && !D.EastPowered && D.Reserve == Divide::EReserve::Locked, TEXT("blackout"));
            Verify(B.bNear && B.bAerial, TEXT("zoom endpoints"));
            Verify(B.Frame == B.FramesPerTrial, TEXT("trial frame count"));
            B.Report.Appendf(TEXT("Trial %d %s frames=%d west=%d east=%d score=%d\n"), B.Trial,
                bHighDetail ? TEXT("High") : TEXT("Low"), B.Frame,
                D.Structures[Divide::WestFeeder].FallTick, D.Structures[Divide::EastFeeder].FallTick, D.Score);
            if (B.Trial == B.TrialCount || Failures) return Finish();
            BeginTrial();
            return;
        }
    }

    // Keep every input and camera integration step through staging gaps.
    // Give the renderer two seconds of normal frames after each jump.
    const int32 Begin = B.Windows[B.Window].Begin;
    for (int32 At = RiverRun.Tick; At < Begin - B.Warmup; At += 2)
    {
        AdvanceBridgeInput();
        AdvanceStormView(1.f / 60.f);
    }
    if (RiverRun.Tick >= Begin) B.Stamp = Now;
    const int32 Before = RiverRun.Tick;
    DriveBridgeFrame();
    if (RiverRun.Tick != Before + 2 || FScreenshotRequest::IsScreenshotRequested())
    {
        Verify(false, TEXT("two ticks per uncaptured frame"));
        return Finish();
    }
    const auto Position = RiverRun.Ground;
    B.bCrossed |= Divide::OnBridge(Position) && FMath::Abs(Position.Y - Divide::Channel(Position.X)) < .5;
    if (B.Stamp > 0.)
    {
        B.bNear |= Zoom < .01f;
        B.bAerial |= Zoom > .99f;
    }
}
