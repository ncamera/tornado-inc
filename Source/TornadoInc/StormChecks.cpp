#include "StormController.h"
#include "StormStreet.h"
#include "StormVortex.h"
#include "StormWorkshop.h"
#include "StormRoofLoad.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "StormEvacuation.h"
#include "Misc/FileHelper.h"
#include "Trace/Config.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"

#if UE_BUILD_SHIPPING
static_assert(!TRACE_PRIVATE_ALLOW_TCP_CONTROL, "Offline checkpoints must exclude the trace control listener.");
#endif

static void RecordCheck(const FString& Message)
{
    FFileHelper::SaveStringToFile(Message + TEXT("\n"), *(FPaths::ProjectSavedDir() / TEXT("WindTest.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void AStormController::QueueCheckInput()
{
    const int32 Next = CheckFrame + 1;
    auto Key = [this, Next](int32 Press, int32 Release, FKey Button)
    {
        if (Next == Press || Next == Release)
            InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Button,
                Next == Press ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
    };
    Key(19, 20, EKeys::Tab);
    Key(30, 31, EKeys::Enter);
    Key(32, 35, EKeys::W);
    Key(436, 437, EKeys::Escape);
    Key(456, 457, EKeys::Escape);
    Key(470, 471, EKeys::R);
    Key(938, 939, EKeys::R);
    Key(945, 946, EKeys::Escape);
    Key(949, 950, EKeys::R);
    Key(953, 954, EKeys::M);
    Key(956, 957, EKeys::Escape);
    Key(960, 961, EKeys::Tab);
    Key(964, 965, EKeys::Tab);
    Key(970, 971, EKeys::Enter);
    Key(973, 974, EKeys::F);
    Key(973, 1144, EKeys::LeftShift);
    Key(973, 1144, EKeys::W);
    Key(1150, 1151, EKeys::One);
    Key(1155, 1156, EKeys::F);
    Key(1170, 1171, EKeys::Escape);
    Key(1172, 1173, EKeys::R);
    Key(1205, 1206, EKeys::Two);
    Key(1280, 1281, EKeys::Escape);
    Key(1290, 1291, EKeys::Escape);
    Key(1398, 1399, EKeys::Escape);
    Key(1400, 1401, EKeys::R);
    Key(1480, 1481, EKeys::Escape);
    Key(1483, 1484, EKeys::C);
    for (int32 Row = 0; Row < 7; ++Row)
    {
        const int32 At = 1486 + Row * 6;
        if (Row) Key(At - 3, At - 2, EKeys::Down);
        Key(At, At + 1, Row < 4 ? EKeys::Enter : EKeys::Left);
    }
    Key(1525, 1526, EKeys::Escape);
    Key(1528, 1529, EKeys::R);
    Key(1531, 1532, EKeys::F);
    Key(1632, 1633, EKeys::Escape);
    Key(1642, 1643, EKeys::Escape);
    Key(1985, 1986, EKeys::Escape);
    Key(1989, 1990, EKeys::Q);
    Key(2006, 2007, EKeys::C);
    Key(2012, 2013, EKeys::C);
    Key(2016, 2017, EKeys::Tab);
    Key(2020, 2021, EKeys::C);
    Key(2026, 2027, EKeys::Escape);
    Key(2030, 2031, EKeys::Q);
    if (Next == 33)
        InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::MouseWheelAxis,
            -1.f, 1.f / 30.f, 1, FPlatformTime::Cycles64()));
}

// Run with -StormCheck and a disposable -UserDir. Use the normal simulation
// and rendered frames so a cook that lost a dependency is visible in captures.
void AStormController::RunChecks()
{
    const int32 Frame = ++CheckFrame;
    if (Frame >= 960)
    {
        RunCrossingChecks();
        return;
    }
    const float Dt = 1.f / 30.f;
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    if (Frame == 19) ReadControls(Dt);
    if (Frame == 25)
    {
        Verify(bReady && !bCrossing && TargetCount >= 12 && !Broken, TEXT("street and ready state"));
        Capture(TEXT("Ready"));
    }
    if ((Frame >= 30 && Frame <= 35) || Frame == 436 || Frame == 456 ||
        Frame == 470 || Frame == 938 || Frame >= 945) ReadControls(Dt);
    if (Frame == 35)
        Verify(!bReady && Ground.X > -6200 && ZoomGoal > 0, TEXT("enter, forward and wheel input"));
    if (Frame == 36 || Frame == 236) StartRun();
    if (Frame >= 36 && Frame < 436)
    {
        const int32 I = (Frame - 36) % 200;
        if (Frame >= 236) ZoomGoal = I < 60 ? .45f : I < 155 ? 1.f : 0.f;
        Simulate(Dt, I < 129 ? FVector2D(1, 0) : FVector2D(0, 1));
        if (I == 5) Verify(Broken == 0, TEXT("miss stays intact"));
        if (I == 40) Verify(Broken == 1 && Score == 100, TEXT("first credit"));
        if (I == 199)
        {
            if (Frame < 236)
            {
                ReferencePosition = Ground;
                ReferenceHits = Broken;
            }
            Verify(Ground.Equals(ReferencePosition, .01) && ReferenceHits == Broken && Broken >= 4 &&
                   FMath::IsNearlyEqual(TimeLeft, 90.f - 200 * Dt, .005f), TEXT("turn, zoom and clock"));
            RecordCheck(FString::Printf(TEXT("StormCheck path %s hits %d time %.3f"), *Ground.ToString(), Broken, TimeLeft));
        }
    }
    if (Frame >= 436 && Frame < 456) Simulate(Dt, FVector2D(1, 0));
    if (Frame == 455)
    {
        Verify(bSuspended && Ground.Equals(ReferencePosition) && TimeLeft > 83.32f, TEXT("pause"));
        Capture(TEXT("Paused"));
    }
    if (Frame == 456)
    {
        const float Before = TimeLeft;
        Simulate(Dt, FVector2D::ZeroVector);
        Verify(!bSuspended && TimeLeft < Before, TEXT("resume input"));
        TimeLeft = Dt;
        Simulate(Dt, FVector2D::ZeroVector);
        Simulate(3.f, FVector2D(1, 0));
        Verify(bFinished && !TimeLeft && Score == ReferenceHits * 100, TEXT("expiry"));
    }
    if (Frame == 464) Capture(TEXT("Results"));
    if (Frame == 470 || Frame == 518)
    {
        if (Frame == 518) StartRun();
        Verify(!bFinished && !Score && !Street->GetBrokenCount() && TimeLeft == 90.f, TEXT("restart"));
    }
    if (Frame >= 470 && Frame < 518)
    {
        Ground = FVector(-4500, 300, 0);
        Simulate(Dt, FVector2D::ZeroVector);
        if (Frame == 517) Verify(Score == 100, TEXT("debris cannot score twice"));
    }
    if (Frame >= 519 && Frame < 930)
    {
        ZoomGoal = 1.f;
        Simulate(Dt, Frame < 790 ? FVector2D(1, 0) : Frame < 874 ? FVector2D(0, 1) : FVector2D(-1, 0));
    }
    if (Frame == 930)
    {
        Verify(Broken >= 12 && Score == 100 * Broken, TEXT("challenge route"));
        bSuspended = true;
        const float PausedTime = TimeLeft;
        Simulate(0.4f, FVector2D(0, 1));
        Verify(TimeLeft == PausedTime, TEXT("aerial pause"));
        bSuspended = false;
        TimeLeft = Dt;
        Simulate(Dt, FVector2D::ZeroVector);
        Verify(bFinished, TEXT("aerial expiry"));
    }
    if (Frame == 932) Capture(TEXT("GoalMet"));
    if (Frame == 938)
    {
        Verify(!bFinished && !Score && TimeLeft == 90.f, TEXT("aerial retry"));
        Ground = FVector(-3000, 1100, 0);
        Orbit = -90.f;
    }
    if (Frame == 950)
    {
        Ground = FVector(3310.19, 454.94, 0);
        Orbit = 0.f;
    }
    FrameStorm(Dt);
    if (Frame == 954) Capture(TEXT("Pole"));
    if (Frame == 943) Capture(TEXT("Obstruction"));
    if (Frame == 62) Capture(TEXT("Pursuit"));
    if (Frame == 124) Capture(TEXT("MainStreet"));
    if (Frame == 283) Capture(TEXT("Oblique"));
    if (Frame == 384) Capture(TEXT("Aerial"));
    if (Frame == 493) Capture(TEXT("Impact"));
    if (Frame == 947) Verify(bSuspended, TEXT("escape input"));
    if (Frame == 949) Verify(!bSuspended && TimeLeft == 90.f, TEXT("retry input"));
    if (Frame == 958)
    {
        Verify(bSuspended, TEXT("second pause"));
        RecordCheck(FString::Printf(TEXT("StormCheck muted=%d"), int32(bMuted)));
    }
}

void AStormController::RunCrossingChecks()
{
    const int32 Frame = CheckFrame;
    constexpr float Dt = 1.f / 12.f;
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    auto Hold = [this](float Seconds)
    {
        Velocity = FVector::ZeroVector;
        Simulate(Seconds, FVector2D::ZeroVector);
    };
    if (Frame <= 1173 || Frame == 1205) ReadControls(Dt);
    if (Frame == 968)
    {
        Verify(bReady && bCrossing && TimeLeft == 180.f, TEXT("select Crossing"));
        Capture(TEXT("Crossing"));
    }
    if (Frame == 982)
        Verify(bSlow && bWide && Shape > .45f && Shape < .7f && Ground.X < -5900., TEXT("shape and crawl"));
    if (Frame == 996) ZoomGoal = .54f;
    if (Frame == 1010)
    {
        Verify(Shape == 1.f && WindKph < 184.f && Street->GetDamageEvents() > 0, TEXT("wide pressure"));
        Capture(TEXT("Roof"));
    }
    if (Frame == 1084) Capture(TEXT("Sweep"));
    if (Frame == 1143)
    {
        RecordCheck(FString::Printf(TEXT("Sweep shops=%d score=%d chain=%d"), Shops, Score, Chain));
        Verify(Shops >= 3 && Chain >= 2 && Score > Shops * 1000 + Broken * 100, TEXT("sweep victory and chain"));
        Ground = FVector(8500, -3600, 0);
        Hold(11.f);
        Verify(Chain == 0, TEXT("chain expires"));
        Hold(55.f);
        Verify(!Evacuation->IsRerouted() && Sheltered == 12 && Passengers + Waiting == 0, TEXT("west sweep cover"));
        TimeLeft = .01f;
        Hold(.1f);
    }
    if (Frame == 1148) Capture(TEXT("Upgrade"));
    if (Frame == 1152)
        Verify(bSecondVisit && Upgrade == 1 && bRoofDefense && !Shops && !Score, TEXT("strapped return"));
    if (Frame == 1166)
        Verify(Shape == 1.f && bWide, TEXT("fast shape upgrade"));
    if (Frame == 1173)
        Verify(bSecondVisit && Upgrade == 1 && bRoofDefense && !bSuspended && !Shops, TEXT("retry keeps defense"));
    if (Frame == 1175)
    {
        ShowMenu(true);
        StartRun();
        Hold(7.f);
        Verify(!Passengers && Waiting == 12, TEXT("regular departure"));
        Ground = SupportTarget;
        Hold(.5f);
        Verify(!ElevatorStage, TEXT("short contact holds"));
        bWide = true;
        Hold(12.f);
        Verify(!ElevatorStage, TEXT("wide cannot topple elevator"));
        bWide = false;
        ZoomGoal = .64f;
    }
    if (Frame >= 1176 && Frame < 1200)
    {
        Ground = SupportTarget;
        Hold(1.25f);
        if (Frame == 1183) Verify(ElevatorStage == 1, TEXT("first pier"));
        if (Frame == 1190) Verify(ElevatorStage == 2, TEXT("second pier"));
        if (Frame == 1182) Capture(TEXT("Supports"));
    }
    if (Frame == 1200)
    {
        Verify(ElevatorStage == 3 && !bRoofDefense && Score >= 4000, TEXT("elevator victory"));
        const int32 Prior = Score;
        Hold(40.f);
        Verify(Sheltered == 12 && !Evacuation->IsRerouted() && Score == Prior, TEXT("ordinary route and credit"));
        TimeLeft = .01f;
        Hold(.1f);
    }
    if (Frame == 1208)
    {
        Hold(7.f);
        Verify(bSecondVisit && Upgrade == 2 && !bRoofDefense && Passengers > 0, TEXT("early departure"));
        Ground = FVector(-5640, 0, 0);
        bWide = true;
        Hold(6.f);
        Verify(ChainLeft > 10.f, TEXT("extended chain"));
    }
    if (Frame == 1210)
    {
        auto CollapseTime = [this](bool bStraps)
        {
            ShowMenu(true);
            bSecondVisit = bRoofDefense = bStraps;
            StartRun();
            Ground = FVector(-5640, 0, 0);
            bWide = true;
            Shape = 1.f;
            int32 Steps = 0;
            while (Shops == 0 && Steps < 600)
            {
                Simulate(1.f / 60.f, FVector2D::ZeroVector);
                ++Steps;
            }
            return float(Steps) / 60.f;
        };
        const float Ordinary = CollapseTime(false);
        const float Strapped = CollapseTime(true);
        RecordCheck(FString::Printf(TEXT("Collapse time plain=%.3f straps=%.3f"), Ordinary, Strapped));
        Verify(Ordinary > 0.f && Strapped > Ordinary + 1.f && Strapped < 10.f, TEXT("straps resist wind"));
        ShowMenu(true);
        StartRun();
        bWide = true;
        Shape = 1.f;
        for (int32 I = 0; I < 480; ++I) Simulate(1.f / 60.f, FVector2D(1, 0));
        Verify(!Shops && !Street->GetDamageEvents(), TEXT("fast sweep fails"));
        int32 Reference = -1;
        FIntVector Counts = FIntVector::ZeroValue;
        bool bMatch = true;
        for (const int32 Fps : {30, 60, 120})
        {
            ShowMenu(true);
            StartRun();
            bWide = bSlow = true;
            for (int32 I = 0; I < Fps * 20; ++I) Simulate(1.f / Fps, FVector2D(1, 0));
            RecordCheck(FString::Printf(TEXT("Sweep %d FPS shops=%d sheltered=%d waiting=%d aboard=%d"),
                Fps, Shops, Sheltered, Waiting, Passengers));
            const FIntVector Current(Waiting, Passengers, Sheltered);
            if (Reference == -1)
            {
                Reference = Shops;
                Counts = Current;
            }
            bMatch &= Shops == Reference && Shops >= 3 && Current == Counts &&
                Sheltered == 12 && Waiting == 0 && Passengers == 0;
        }
        Verify(bMatch, TEXT("frame rate sweep"));
        StartRun();
        TimeLeft = .01f;
        Hold(.1f);
        Verify(bFinished && Shops == 0 && ElevatorStage == 0, TEXT("missed objective"));
    }
    if (Frame == 1215) Capture(TEXT("Loss"));
    if (Frame == 1216)
    {
        ShowMenu(true);
        StartRun();
        Ground = FVector(-4100, 280, 0);
        Orbit = -97.f;
    }
    if (Frame == 1224)
    {
        Verify(Street->GetWorkshop()->HasWideCutaway() && !Shops &&
            !Street->GetWorkshop()->ReleasedPanels(), TEXT("workshop clearance"));
        Capture(TEXT("Cutaway"));
    }
    // Keep the camera still at the roof line. At the center of the street a
    // wide vortex needs 1.25 seconds to lift the first corner of the workshop.
    const float FrameStep = Frame >= 1225 ? 1.f / 30.f : Dt;
    if (Frame == 1225)
    {
        ShowMenu(true);
        StartRun();
        Ground = FVector(-3780, 0, 0);
        bWide = true;
        Shape = 1.f;
        Verify(Street->HasStormMaterials(), TEXT("cooked surface graphs"));
    }
    if (Frame == 1320) ZoomGoal = 1.f;
    if (Frame == 1350) ZoomGoal = 0.f;
    if (Frame == 1401)
    {
        Ground = FVector(-3780, 0, 0);
        bWide = true;
        Shape = 1.f;
    }
    if (Frame == 1420)
    {
        StartRun();
        Ground = FVector(-3700, 690, 0);
        Orbit = 18.f;
    }
    if (Frame >= 1225) ReadControls(FrameStep);
    FrameStorm(FrameStep);
    const auto* Roof = Street->GetWorkshop();
    if (Frame == 1240)
    {
        Verify(!Roof->ReleasedPanels() && !Roof->FoldAngle() && !Shops, TEXT("workshop intact"));
        Capture(TEXT("Intact"));
    }
    if (Frame == 1276)
    {
        ReferenceFold = Roof->FoldAngle();
        Verify(ReferenceFold > 0 && !Roof->ReleasedPanels() && !Shops, TEXT("edge lift"));
        Capture(TEXT("Hinge"));
    }
    if (Frame == 1280)
    {
        ReferenceFold = Roof->FoldAngle();
        ReferenceClock = TimeLeft;
    }
    if (Frame == 1289)
    {
        Verify(bSuspended && ReferenceFold > 0 && ReferenceFold == Roof->FoldAngle() &&
            TimeLeft == ReferenceClock, TEXT("fold paused"));
        Capture(TEXT("Hold"));
    }
    if (Frame == 1300)
    {
        Verify(!bSuspended && TimeLeft < ReferenceClock && Roof->ReleasedPanels() > 0 &&
               Roof->ReleasedPanels() < 24 && !Shops, TEXT("progressive release"));
        Capture(TEXT("Tear"));
    }
    if (Frame == 1316)
    {
        Verify(Roof->ReleasedPanels() == 24 && !Shops, TEXT("exposed frame"));
        Capture(TEXT("Rafters"));
    }
    if (Frame == 1349)
    {
        Verify(Zoom > .99f && Roof->ReleasedPanels() == 24 && Shops == 2, TEXT("collapse at altitude"));
        Capture(TEXT("Overhead"));
    }
    if (Frame == 1396)
    {
        Verify(Zoom < .01f && Roof->ReleasedPanels() == 24 && Shops == 2 &&
            Score == 3000 + Broken * 100, TEXT("return to rubble"));
        Capture(TEXT("Debris"));
    }
    if (Frame == 1400)
        Verify(!Roof->FoldAngle() && !Roof->ReleasedPanels() && !Shops && !Score, TEXT("workshop retry"));
    if (Frame == 1416) Capture(TEXT("Restored"));
    if (Frame == 1435) Capture(TEXT("Close"));
    if (Frame == 1460) Capture(TEXT("CloseLift"));
    if (Frame == 1474) Capture(TEXT("CloseTear"));
}

void AStormController::CheckMixer()
{
    FStormMixer Probe;
    int16 PCM[8192];
    auto Energy = [&](EStormCue Cue, float Yaw, float Altitude, float Damage, float Reward, float Strength = 1.f)
    {
        Probe.Reset();
        Probe.Push({Cue, FVector(0, 1000, 0), Strength, 1000, 1});
        Probe.Render(PCM, 4096, FVector::ZeroVector, Yaw, 1, Altitude, 0, Damage, Reward);
        FVector2D E = FVector2D::ZeroVector;
        for (int32 I = 0; I < 8192; I += 2)
        {
            E.X += FMath::Square(double(PCM[I]));
            E.Y += FMath::Square(double(PCM[I + 1]));
        }
        return E;
    };
    const FVector2D R = Energy(EStormCue::Roof, 0, 0, 1, 0);
    const FVector2D L = Energy(EStormCue::Roof, 180, 1, 1, 0);
    const FVector2D Center = Energy(EStormCue::Reward, 0, 0, 0, 1);
    const bool bStereo = R.Y > 4 * R.X && L.X > 4 * L.Y && Center.X > 0 && Center.X == Center.Y;
    bool bDistinct = true;
    TSet<uint32> Fingerprints;
    for (EStormCue Cue : {EStormCue::Strain, EStormCue::Roof, EStormCue::Frame, EStormCue::Support,
                          EStormCue::MetalImpact, EStormCue::WoodImpact, EStormCue::Prop, EStormCue::Fastener,
                          EStormCue::Breaker, EStormCue::Energize, EStormCue::Latch})
    {
        bDistinct &= Energy(Cue, 0, 1, 1, 0).Y > 0;
        Fingerprints.Add(FCrc::MemCrc32(PCM, sizeof(PCM)));
    }
    const bool bGains = Energy(EStormCue::Frame, 0, 0, 0, 1).IsZero() &&
        Energy(EStormCue::Reward, 0, 0, 1, 0).IsZero();
    Probe.Reset();
    const bool bPass = bStereo && bDistinct && bGains && Fingerprints.Num() == 11 && !Probe.ActiveVoices();
    if (!bPass) ++Failures;
    RecordCheck(FString::Printf(TEXT("Roof energy near %.0f/%.0f reversed aerial %.0f/%.0f, distinct %d"),
        R.X, R.Y, L.X, L.Y, Fingerprints.Num()));
    RecordCheck(FString::Printf(TEXT("StormCheck %s stereo material mix"), bPass ? TEXT("PASS") : TEXT("FAIL")));
    const auto Quiet = Energy(EStormCue::Fastener, 0, 0, 1, 0, .5f);
    const auto Loaded = Energy(EStormCue::Fastener, 0, 0, 1, 0, .95f);
    const auto Behind = Energy(EStormCue::Fastener, 180, 0, 1, 0, .95f);
    const bool bRattle = Quiet.Y > 0 && Loaded.Y > 2 * Quiet.Y && Loaded.Y > 4 * Loaded.X &&
        Behind.X > 4 * Behind.Y && Energy(EStormCue::Fastener, 0, 0, 0, 1).IsZero();
    RecordCheck(FString::Printf(TEXT("Fastener energy rising %.0f to %.0f"), Quiet.Y, Loaded.Y));
    if (!bRattle) ++Failures;
    RecordCheck(FString::Printf(TEXT("StormCheck %s clip audio"), bRattle ? TEXT("PASS") : TEXT("FAIL")));
}

void AStormController::RunFeedbackChecks(float RealStep)
{
    const int32 Frame = ++CheckFrame;
    constexpr float Dt = 1.f / 30.f;
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    auto Configured = [this]()
    {
        return bReducedMotion && bHighContrast && bCaptions && bLargeHUD &&
            WindLevel == 6 && DamageLevel == 8 && RewardLevel == 7;
    };
    if (bResumeCheck)
    {
        ReadControls(Dt);
        FrameStorm(Dt);
        if (Frame == 2001) Verify(Configured() && bMuted && bReady, TEXT("comfort relaunch"));
        if (Frame == 2010) Capture(TEXT("TitleSettings"));
        if (Frame == 2018) Capture(TEXT("WindTitle"));
        if (Frame == 2024) Capture(TEXT("WindSettings"));
        if (Frame == 2028)
        {
            Verify(!bComfortOpen && bReady && !bCrossing && Configured(), TEXT("both titles"));
            RecordCheck(FString::Printf(TEXT("StormCheck complete failures=%d"), Failures));
        }
        if (Frame >= 2035) UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
        return;
    }
    if (Frame >= 2400)
    {
        RunLightingChecks(Frame - 2400);
        return;
    }
    if (Frame >= 2300)
    {
        RunStorefrontChecks(Frame - 2300);
        return;
    }
    if (Frame >= 2100)
    {
        RunFastenerChecks(Frame - 2100);
        return;
    }
    if (Frame == 1480)
    {
        ReferenceClock = TimeLeft;
        Verify(CueCounts[int32(EStormCue::Support)] > 0 && CueCounts[int32(EStormCue::WoodImpact)] > 0 &&
            CueCounts[int32(EStormCue::MetalImpact)] > 0, TEXT("pier and material contacts"));
        CheckMixer();
    }
    if (Frame == 1529)
    {
        Ground = FVector(-3780, 0, 0);
        FMemory::Memzero(CueCounts);
    }
    if (Frame == 1645) ZoomGoal = 1.f;
    if (Frame == 1701) ZoomGoal = 0.f;
    if (Frame < 1760 || Frame >= 1985) ReadControls(Dt);
    if (Frame < 1760) FrameStorm(Dt);
    if (Frame == 1524)
    {
        Verify(bSuspended && bComfortOpen && Configured() && ReferenceClock == TimeLeft, TEXT("comfort controls"));
        Capture(TEXT("Comfort"));
    }
    if (Frame == 1526) Verify(bSuspended && !bComfortOpen && TimeLeft == ReferenceClock, TEXT("comfort escape"));
    if (Frame == 1528) Verify(CaptionLine.IsEmpty() && RewardLine.IsEmpty(), TEXT("feedback retry"));
    if (Frame == 1529) ReferenceDistance = float(FVector::Distance(Eye, Ground));
    if (Frame == 1579)
    {
        Verify(Shape == 1.f && FMath::IsNearlyEqual(ReferenceDistance, float(FVector::Distance(Eye, Ground)), .1f),
            TEXT("stable stance view"));
    }
    if (Frame == 1617) Capture(TEXT("CaptionLift"));
    if (Frame == 1631)
    {
        ReferenceClock = TimeLeft;
        HeldCaption = CaptionLine;
        HeldReward = RewardLine;
    }
    if (Frame == 1641)
    {
        Verify(bSuspended && TimeLeft == ReferenceClock && !HeldCaption.IsEmpty() &&
            CaptionLine == HeldCaption && RewardLine == HeldReward, TEXT("caption clock freeze"));
        Capture(TEXT("CaptionPause"));
    }
    if (Frame == 1700)
    {
        Verify(Zoom > .99f && CueCounts[int32(EStormCue::Strain)] > 0 &&
            CueCounts[int32(EStormCue::Roof)] == 2 && CueCounts[int32(EStormCue::Frame)] == 2 &&
            CueCounts[int32(EStormCue::Reward)] == 2 && Shops == 2 && Score == 3200, TEXT("comfort damage parity"));
        Capture(TEXT("ComfortAerial"));
    }
    if (Frame == 1758)
    {
        Verify(Zoom < .01f, TEXT("comfort return"));
        StartRun();
        Shape = 1.f;
        bWide = true;
        Ground = FVector(-3780, 0, 0);
        Simulate(3.2f, FVector2D::ZeroVector);
        Verify(CaptionLine.Contains(TEXT("LEFT + RIGHT")) && CaptionLine.Contains(TEXT("FRAME COLLAPSE")) && RewardLine.Contains(TEXT("+3000")) &&
            RewardCount == 2 && Score == 3200, TEXT("paired caption and credit"));
        FrameStorm(0.f);
        Capture(TEXT("CaptionReward"));
    }
    if (Frame == 1760)
    {
        StartRun();
        FMemory::Memzero(CueCounts);
        Ground = Street->GetSupportTarget();
        Simulate(4.2f, FVector2D::ZeroVector);
        const int32 Warnings = CueCounts[int32(EStormCue::Strain)];
        Ground = FVector(9000, 0, 0);
        Simulate(.7f, FVector2D::ZeroVector);
        Verify(Warnings > 0 && Warnings == CueCounts[int32(EStormCue::Strain)] && !ElevatorStage,
            TEXT("relieved support"));
        bPreviousMute = bMuted;
        if (bAudioCheck && bMuted) ToggleMute();
        StartRun();
        Ground = FVector(-3700, 690, 0);
        AudioStartFrames = AudioFramesQueued;
    }
    if (Frame == 1761 && bAudioCheck)
    {
        if (!bAudioPausedOnce && AudioElapsed > 2.12f)
        {
            if (PausedFrames++ == 0)
            {
                bSuspended = true;
                HeldVoices = Mixer.ActiveVoices();
                HeldCaption = CaptionLine;
                HeldReward = RewardLine;
            }
            if (PausedFrames < 14)
            {
                CheckFrame = 1760;
                return;
            }
            Verify(Speaker && Speaker->bIsPaused && HeldVoices > 0 && Mixer.ActiveVoices() == HeldVoices &&
                !HeldReward.IsEmpty() && HeldReward == RewardLine && HeldCaption == CaptionLine, TEXT("live audio pause"));
            bAudioPausedOnce = true;
            bSuspended = false;
        }
        AudioElapsed += RealStep;
        ReadControls(RealStep);
        FrameStorm(RealStep);
        if (AudioElapsed < 4.f)
        {
            CheckFrame = 1760;
            return;
        }
        const int32 Count = AudioFramesQueued - AudioStartFrames;
        RecordCheck(FString::Printf(TEXT("Real-time audio %.3f seconds %d frames, shops %d, playing %d, queued bytes %d"),
            AudioElapsed, Count, Shops, int32(Speaker && Speaker->IsPlaying()), Sound ? Sound->GetAvailableAudioByteCount() : -1));
        const bool bSaved = FFileHelper::SaveArrayToFile(RecordedMix, *(FPaths::ProjectSavedDir() / TEXT("StormMix.pcm")));
        Verify(bSaved && Speaker && Speaker->IsPlaying() && Count > 72000 && Shops > 0, TEXT("live stereo stream"));
        Announce({EStormCue::Roof, Ground});
        const bool bHadVoices = Mixer.ActiveVoices() > 0;
        StartRun();
        Verify(bHadVoices && !Mixer.ActiveVoices() && !Speaker && !Sound && CaptionLine.IsEmpty() &&
            RewardLine.IsEmpty(), TEXT("live audio retry"));
        if (bMuted != bPreviousMute) ToggleMute();
        AudioElapsed = 0.f;
    }
    if (Frame > 1761 && Frame < 1985) RunRescueChecks(Frame);
    if (Frame == 1984) CheckFrame = 2099;
    if (Frame == 1987) RecordCheck(FString::Printf(TEXT("StormCheck complete failures=%d"), Failures));
    if (Frame >= 1995)
    {
        RecordCheck(TEXT("StormCheck FAIL quit input"));
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    }
}

// Exercise the same driver and individual movement with a controlled hazard at each decision.
// The rendered checks below also use the live street and player wind, including real collapse.
void AStormController::RunRescueChecks(int32 Frame)
{
    using Journey = EStormJourney;
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    auto Count = [](const FStormRescue& Trip, Journey State)
    {
        int32 Total = 0;
        for (const auto& Person : Trip.People) Total += Person.State == State;
        return Total;
    };
    const auto& Live = Evacuation->GetTrip();
    if (Frame == 1762)
    {
        FStormRescue Model;
        FStormRouteGuide Guide;
        constexpr float Step = 1.f / 90.f;
        auto Drive = [&](int32 Steps, const FStormHazards& Danger)
        {
            for (int32 I = 0; I < Steps; ++I) Model.Step(Step, Danger);
        };
        auto CompleteTrip = [&](const FStormHazards& Danger, bool bBypass)
        {
            Model.Reset(false);
            int32 Boarded = 0, Exited = 0, Safe = 0;
            bool bCorrect = true;
            for (int32 I = 0; I < 90 * 90; ++I)
            {
                const FStormRescue Prior = Model;
                Model.Step(Step, Danger);
                bCorrect &= FVector::Dist2D(Model.Coach.Position, Prior.Coach.Position) < 12.;
                for (int32 Id = 0; Id < StormRoad::Population; ++Id)
                {
                    const auto& Before = Prior.People[Id];
                    const auto& After = Model.People[Id];
                    if (Before.State == After.State) continue;
                    if (After.State == Journey::Aboard)
                    {
                        ++Boarded;
                        bCorrect &= Before.State == Journey::Boarding && Model.Coach.Open > .9f &&
                            Model.Coach.Speed == 0 && FVector::Dist2D(Before.Feet, Model.Coach.Entrance()) < 20.;
                    }
                    if (After.State == Journey::Exiting)
                    {
                        ++Exited;
                        bCorrect &= Before.State == Journey::Aboard && Model.Coach.Open > .9f &&
                            Model.Coach.Speed == 0 && FVector::Dist2D(After.Feet, Model.Coach.Entrance()) < 20.;
                    }
                    if (After.State == Journey::Sheltered)
                    {
                        ++Safe;
                        bCorrect &= Before.State == Journey::Exiting && FVector::Dist2D(After.Feet, StormRoad::Refuge) < 150.;
                    }
                }
            }
            RecordCheck(FString::Printf(TEXT("Bus bypass=%d boarded=%d exited=%d safe=%d"),
                int32(Model.Coach.bDetour), Boarded, Exited, Safe));
            return bCorrect && Boarded == 12 && Exited == 12 && Safe == 12 &&
                Count(Model, Journey::Sheltered) == 12 && Model.Coach.bDetour == bBypass;
        };
        const FVector Remote[] = {{3780, -1230, 0}}, East[] = {{3780, 1230, 0}}, West[] = {{-3780, 1230, 0}};
        const auto Road = [](TConstArrayView<FVector> Fallen)
        {
            return FStormHazards{FVector::ZeroVector, 0, 0, Fallen};
        };
        Verify(CompleteTrip({}, false), TEXT("safe journeys"));
        Verify(CompleteTrip(Road(Remote), false), TEXT("opposite frontage"));
        Verify(CompleteTrip(Road(East), true), TEXT("southern bypass"));

        Model.Reset(false);
        Drive(1, Road(Remote));
        Model.ReadRoute(Guide, true);
        const bool bOpenLane = Guide.Lane == EStormLane::Open && Guide.IsPreview() && Guide.Metres == 41 &&
            Guide.Barrier.IsZero() && !Guide.Path.IsEmpty() &&
            !Guide.Path.ContainsByPredicate([](const FVector& P) { return P.Y > 3000.; });
        Drive(1, Road(East));
        Model.ReadRoute(Guide, true);
        Verify(bOpenLane && Guide.Lane == EStormLane::Closed && Guide.IsPreview() && Guide.Metres == 41 &&
            Guide.Barrier.X == Model.BarrierX && Guide.Barrier.X > 0. &&
            Guide.Path.ContainsByPredicate([](const FVector& P) { return P.Y > 4400.; }), TEXT("fork preview"));

        // Both stops can empty into their cellars before departure. The empty
        // coach must still announce a blocked road, take the bypass and arrive.
        const FVector EmptyRoute[] = {{-3780, 1230, 0}, {-1890, 1230, 0}, {3780, 1230, 0}};
        Model.Reset(false);
        Drive(7 * 90, Road(EmptyRoute));
        Model.ReadRoute(Guide, true);
        const bool bEmpty = Count(Model, Journey::Sheltered) == 12 && !Guide.bAtTerminus &&
            Guide.Lane == EStormLane::Closed && !Guide.Path.IsEmpty() && Model.GetStatus() == TEXT("ALERT");
        Drive(30 * 90, Road(EmptyRoute));
        Model.ReadRoute(Guide, true);
        const bool bDiverted = Guide.Lane == EStormLane::Bypass && !Guide.bAtTerminus &&
            !Guide.Path.IsEmpty() && Model.GetStatus() == TEXT("IN TRANSIT");
        Drive(50 * 90, Road(EmptyRoute));
        Model.ReadRoute(Guide, true);
        Verify(bEmpty && bDiverted && Guide.bAtTerminus && Guide.Path.IsEmpty() &&
            Model.GetStatus() == TEXT("ALL IN SHELTER"), TEXT("empty coach detour"));

        Model.Reset(false);
        Drive(15 * 90, {});
        Drive(18, {Model.Coach.Position, 900, 1, Road(West).Fallen});
        Verify(Model.GetStatus().Contains(TEXT("WIND HOLD")) && Model.GetStatus().Contains(TEXT("TO COVER")),
            TEXT("simultaneous warnings"));

        Model.Reset(false);
        for (int32 I = 0; I < 60 * 90 && Model.Coach.Position.X < 0; ++I) Model.Step(Step, {});
        Model.ReadRoute(Guide, true);
        const bool bDirect = !Guide.IsPreview() && Guide.Lane == EStormLane::Direct && !Guide.Path.IsEmpty();
        Drive(900, Road(East));
        Model.ReadRoute(Guide, true);
        Verify(bDirect && Guide.Lane == EStormLane::Blocked && Guide.Path.IsEmpty() &&
            Guide.Label().Contains(TEXT("BLOCKED")) && Model.GetStatus().Contains(TEXT("BLOCKED")),
            TEXT("committed lane closed"));
        Verify(Model.bCommitted && Model.Coach.bBlocked && !Model.Coach.bDetour &&
            Model.Coach.Speed == 0 && Model.Coach.Position.X + 460 < Model.BarrierX &&
            Model.BarrierX <= East[0].X && Count(Model, Journey::Aboard) == 12, TEXT("late road closure"));

        Model.Reset(false);
        Drive(14 * 90, {});
        const double Start = Model.Coach.Distance;
        for (int32 I = 0; I < 180; ++I) Model.Step(Step, {Model.Coach.Position, 300, 1, {}});
        const double Held = Model.Coach.Distance;
        Drive(45, {});
        const bool bBraked = Start > 0 && Held > Start && Model.Coach.bWindHold &&
            Model.Coach.Distance == Held && !Count(Model, Journey::Aboard);
        Drive(135, {});
        Verify(bBraked && !Model.Coach.bWindHold && Model.Coach.Distance > Held &&
            Model.Coach.Distance < Held + 500, TEXT("gust recovery"));

        Model.Reset(false);
        Drive(6 * 90, Road(West));
        bool bSeparated = true;
        for (int32 Id = 0; Id < 12; ++Id)
        {
            const auto& P = Model.People[Id];
            bSeparated &= Id < 6 ? P.State == Journey::Sheltered && FVector::Dist2D(P.Feet, StormRoad::Cellar(0)) < 80.
                                  : P.State == Journey::Waiting;
        }
        Verify(bSeparated, TEXT("threatened stop"));

        Model.Reset(true);
        Drive(7 * 90, {});
        const int32 Aboard = Count(Model, Journey::Aboard);
        Drive(6 * 90, {Model.Coach.Entrance(), 850, 1, {}});
        Verify(Aboard > 0 && Aboard < 6 && Count(Model, Journey::Aboard) == Aboard &&
            Count(Model, Journey::Sheltered) == 6 - Aboard && Count(Model, Journey::Waiting) == 6,
            TEXT("boarding interruption"));

        Model.Reset(false);
        for (int32 I = 0; I < 80 * 90 && Model.Coach.Position.Y < StormRoad::Refuge.Y - .01; ++I)
            Model.Step(Step, {});
        const FStormHazards DoorWind{{7000, 2011, 0}, 850, 1, {}};
        Drive(180, DoorWind);
        Drive(45, {});
        const bool bWaiting = Model.Coach.bWindHold && Count(Model, Journey::Aboard) == 12;
        Drive(18 * 90, {});
        Verify(bWaiting && Count(Model, Journey::Sheltered) == 12, TEXT("arrival door wind"));

        ShowMenu(true);
        StartRun();
        Ground = FVector(-4950, -760, 0);
        Orbit = -57.f;
        Simulate(18.f, FVector2D::ZeroVector);
    }
    constexpr float Dt = 1.f / 60.f;
    if (Frame == 1790)
    {
        Verify(Passengers > 0 && Passengers < 6 && Waiting + Passengers == 12 &&
            Live.Coach.Open > .9f && Live.Coach.Speed == 0, TEXT("boarding in district"));
        Capture(TEXT("Boarding"));
    }
    if (Frame == 1812)
    {
        Capture(TEXT("BusClose"));
        const auto Before = Live;
        bSuspended = true;
        Simulate(1.f, FVector2D::ZeroVector);
        Verify(Before.Elapsed == Live.Elapsed && Before.Coach.Position == Live.Coach.Position &&
            Before.People[3].Feet == Live.People[3].Feet, TEXT("evacuation pause"));
        bSuspended = false;
        ZoomGoal = 1.f;
    }
    if (Frame == 1843)
    {
        FStormRescue Control;
        Control.Reset(false);
        // Repeat the approach without a camera, matching the live controller's substeps.
        auto SimulateControl = [&](float Remaining)
        {
            while (Remaining > 0.f)
            {
                const float Step = FMath::Min(Remaining, 1.f / 90.f);
                Control.Step(Step, {Ground, RadiusCm(), PeakWind() / 84.f, {}});
                Remaining -= Step;
            }
        };
        SimulateControl(18.f);
        for (int32 I = 1762; I < Frame; ++I) SimulateControl(Dt);
        bool bSame = Control.Coach.Position.Equals(Live.Coach.Position, .01) && Control.Elapsed == Live.Elapsed;
        for (int32 Id = 0; Id < StormRoad::Population; ++Id)
            bSame &= Live.People[Id].State == Control.People[Id].State &&
                Live.People[Id].Feet.Equals(Control.People[Id].Feet, .01);
        Verify(Zoom > .3f && Live.Elapsed > 19. && bSame, TEXT("evacuation zoom"));
        StartRun();
        Ground = FVector(-4100, 170, 0);
        Orbit = 196.f;
    }
    if (Frame == 1880) Capture(TEXT("RunToCover"));
    if (Frame == 1904)
    {
        Simulate(5.f, FVector2D::ZeroVector);
        Verify(Sheltered == 6 && Waiting == 6 && !Passengers, TEXT("cellar arrivals"));
        StartRun();
        Ground = FVector(3780, 1230, 0);
        Simulate(4.f, FVector2D::ZeroVector);
        Ground = FVector(1300, 2350, 0);
        Zoom = ZoomLead = ZoomGoal = .86f;
    }
    if (Frame == 1910)
    {
        Verify(RouteGuide.Lane == EStormLane::Closed && GuideOpacity == 1.f && !RouteGuide.Path.IsEmpty(),
            TEXT("live closure warning"));
        Capture(TEXT("ForkWarning"));
    }
    if (Frame == 1912)
    {
        for (int32 I = 0; I < 90 && !Live.bCommitted; ++I) Simulate(.5f, FVector2D::ZeroVector);
        Simulate(.4f, FVector2D::ZeroVector);
        FrameStorm(0.f);
        Evacuation->UpdateOcclusion(Eye, Ground, false);
        const bool bRight = Evacuation->IsBusVisible() && Evacuation->GetTurnSignal() == 1 &&
            Evacuation->HasWheelSpray();
        Evacuation->UpdateOcclusion(Eye, Ground, true);
        Verify(bRight && Evacuation->GetTurnSignal() == 1 && Evacuation->IsTurnLampLit() &&
            !Evacuation->HasWheelSpray() && RouteGuide.Lane == EStormLane::Bypass &&
            !RouteGuide.IsPreview() && !RouteGuide.Path.IsEmpty(), TEXT("turn and motion comfort"));
    }
    if (Frame == 1935) Capture(TEXT("ShelterRoute"));
    if (Frame == 1940) Simulate(11.f, FVector2D::ZeroVector);
    if (Frame == 1978)
    {
        Capture(TEXT("Bypass"));
        Verify(RouteGuide.Lane == EStormLane::Bypass && RouteGuide.Metres > 0 &&
            !RouteGuide.Path.IsEmpty() && RouteGuide.Barrier.X == Live.BarrierX, TEXT("bypass guide"));
        Verify(Shops == 1 && Live.Coach.bDetour && Passengers == 12 && Live.Coach.Position.Y > 3600.,
            TEXT("district bypass"));
    }
    if (Frame == 1983)
    {
        StartRun();
        FrameStorm(0.f);
        Verify(GuideOpacity == 0.f && RouteGuide.Lane == EStormLane::Open && RouteGuide.Path.IsEmpty() &&
            !Evacuation->HasWheelSpray() && !Evacuation->GetTurnSignal(), TEXT("guide reset"));
        Verify(!Live.bCommitted && !Live.Coach.bDetour && Live.BarrierX == 0 &&
            Live.Elapsed == 0 && !Passengers && !Sheltered && Waiting == 12 &&
            Street->GetFallenFronts().IsEmpty(), TEXT("evacuation reset"));
    }
    Simulate(Dt, FVector2D::ZeroVector);
    FrameStorm(Dt);
    // Inspect the boarding side without hiding the bus behind the player vortex.
    if (Frame > 1790 && Frame <= 1812)
    {
        Eye = FVector(-3620, 1120, 217);
        const FVector DoorFocus(-3940, 795, 119);
        ViewAngles = (DoorFocus - Eye).Rotation();
        Street->UpdateOcclusion(Eye, DoorFocus);
    }
}

// Compare fixed wall times independently of when UE draws the flexible skin.
// The rendered pair below then checks the actual hardware and handoff order.
void AStormController::RunFastenerChecks(int32 Frame)
{
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    auto Attack = [](int32 End)
    {
        return FVector(-3780. + FStormRoofLoad::Offset(End), 790., 0.);
    };
    const auto* Roof = Street->GetWorkshop();
    const auto& Groups = Street->GetRoofLoad();
    if (Frame == 0)
    {
        bMuted = true;
        bool bCadence = true, bStraps = true;
        for (int32 Fps : {30, 60, 120})
        {
            for (int32 End : {0, 2})
            {
                double Ordinary = 0.;
                for (bool bStrapped : {false, true})
                {
                    ShowMenu(true);
                    bSecondVisit = bRoofDefense = bStrapped;
                    StartRun();
                    Ground = Attack(End);
                    int32 Tick = 0;
                    const float Dt = 1.f / Fps;
                    while (Groups.Failed == INDEX_NONE && Tick < 4 * Fps)
                    {
                        Simulate(Dt, FVector2D::ZeroVector);
                        ++Tick;
                    }
                    const double Tear = double(Tick) / Fps;
                    const bool bLocal = Groups.Failed == End && Groups.Origin.Equals(Ground, .01) &&
                        Groups.Load[End] == 1.f && Groups.Load[2 - End] == 0.f && !Shops;
                    if (!bStrapped) Ordinary = Tear;
                    else bStraps &= Tear > Ordinary + 1. && FMath::Abs(Tear - 2.14) < .04;
                    while (!Shops && Tick < 5 * Fps)
                    {
                        Simulate(Dt, FVector2D::ZeroVector);
                        ++Tick;
                    }
                    const double Break = double(Tick) / Fps;
                    bCadence &= bLocal && FMath::Abs(Ordinary - .825) < .04 &&
                        FMath::Abs(Break - Tear - 1.16) < .05 && Shops == 1 && Score == 1000 + Broken * 100;
                    RecordCheck(FString::Printf(TEXT("Fasteners fps=%d region=%d straps=%d tear=%.3f frame=%.3f"),
                        Fps, End, int32(bStrapped), Tear, Break));
                }
            }
        }
        Verify(bCadence, TEXT("fastener cadence and credit"));
        Verify(bStraps, TEXT("fastener reinforcement"));

        ShowMenu(true);
        StartRun();
        Ground = Attack(0);
        FMemory::Memzero(CueCounts);
        bool bSpatial = false;
        for (int32 I = 0; I < 52; ++I)
        {
            Simulate(.01f, FVector2D::ZeroVector);
            for (const FStormEvent& Event : Street->GetStepEvents())
                if (Event.Cue == EStormCue::Fastener)
                    bSpatial |= FMath::Abs(Event.Location.X - Ground.X) < .01 &&
                        FMath::Abs(Event.Location.Y - 1230.) < .01 && Event.Strength >= .45f;
        }
        FrameStorm(0.f);
        const int32 Alerts = CueCounts[int32(EStormCue::Fastener)];
        Verify(bSpatial && Alerts > 0 && ActiveRegion == 0 && Groups.Load[0] > .45f &&
            Groups.Load[2] == 0.f && Roof->ClipLiftCm(0) > 4. && Groups.Failed == INDEX_NONE,
            TEXT("glancing local pressure"));
        Ground = FVector(-7900, -3600, 0);
        Simulate(6.f, FVector2D::ZeroVector);
        FrameStorm(0.f);
        Verify(Groups.Load[0] == 0.f && Groups.Load[1] == 0.f && Groups.Load[2] == 0.f &&
            FMath::Abs(Roof->ClipLiftCm(0)) < .01 && Roof->FirstReleasedLane() == INDEX_NONE &&
            Alerts == CueCounts[int32(EStormCue::Fastener)] && !CueCounts[int32(EStormCue::Roof)] &&
            !CueCounts[int32(EStormCue::Reward)] && !Shops, TEXT("load relief and silence"));
    }

    if (Frame == 0)
    {
        // The opposite storefront is slightly nearer. Its generic roof pressure
        // must not displace the more specific workshop warning.
        StartRun();
        Ground = FVector(-4430, -100, 0);
        bWide = true;
        Shape = 1.f;
        FMemory::Memzero(CueCounts);
        Simulate(1.06f, FVector2D::ZeroVector);
        Verify(bMuted && bCaptions && ActiveRegion == 0 && StressLabel == TEXT("WEST CLIPS") &&
            CaptionLine.Contains(TEXT("CLIP")) && CueCounts[int32(EStormCue::Fastener)] > 0 &&
            CueCounts[int32(EStormCue::Strain)] > 0 && Groups.Failed == INDEX_NONE,
            TEXT("paired clip warning"));
    }

    constexpr int32 Sequence = 99;
    const int32 N = Frame % Sequence;
    const int32 End = Frame < Sequence ? 0 : 2;
    if (N == 0)
    {
        ShowMenu(true);
        StartRun();
        Ground = Attack(End);
        FMemory::Memzero(CueCounts);
    }
    constexpr float Dt = 1.f / 30.f;
    bSuspended = N >= 18 && N < 26;
    if (N == 51) ZoomGoal = 1.f;
    Simulate(Dt, FVector2D::ZeroVector);
    FrameStorm(Dt);
    if (N < 46)
    {
        // Exterior inspection angle keeps the lens between the storm and the clamps.
        const FVector Edge(Ground.X, 1216., 595.);
        Eye = Edge + FVector(End == 0 ? 230. : -230., -228., 171.);
        ViewAngles = (Edge - Eye).Rotation();
        Street->UpdateOcclusion(Eye, Ground);
    }
    if (N == 17)
    {
        PreviousLift = Roof->ClipLiftCm(End);
        ReferenceClock = TimeLeft;
        const FString Expected = End == 0 ? TEXT("WEST CLIPS") : TEXT("EAST CLIPS");
        RecordCheck(FString::Printf(TEXT("Fastener lift region=%d cm=%.2f stress=%.3f caption=%s"),
            End, PreviousLift, Stress, *CaptionLine));
        Verify(bMuted && bCaptions && StressLabel == Expected && ActiveRegion == End &&
            CaptionLine.Contains(TEXT("CLIP")) && PreviousLift > 5. && FMath::Abs(Roof->ClipLiftCm(2 - End)) < .01 &&
            Groups.Failed == INDEX_NONE, TEXT("muted clip flex"));
        Capture(End == 0 ? TEXT("WestClips") : TEXT("EastClips"));
    }
    if (N == 25)
        Verify(bSuspended && TimeLeft == ReferenceClock && Roof->ClipLiftCm(End) == PreviousLift &&
            !Roof->ReleasedPanels(), TEXT("loaded clip pause"));
    if (N == 41) Capture(End == 0 ? TEXT("WestHinge") : TEXT("EastHinge"));
    if (N == 49) Capture(End == 0 ? TEXT("WestPeel") : TEXT("EastPeel"));
    if (N == 55)
    {
        const int32 Lane = Roof->FirstReleasedLane();
        RecordCheck(FString::Printf(TEXT("Fastener release region=%d lane=%d released=%d"),
            End, Lane, Roof->ReleasedPanels()));
        Verify(Groups.Failed == End && (End == 0 ? Lane >= 0 && Lane < 4 : Lane >= 8 && Lane < 12) &&
            Roof->ReleasedPanels() == 1 && !Shops, TEXT("directional tear"));
    }
    if (N == Sequence - 1)
    {
        Verify(Zoom > .99f && Groups.Failed == End && Roof->ReleasedPanels() == 24 &&
            Shops == 1 && Score == 1000 + Broken * 100 && CueCounts[int32(EStormCue::Reward)] == 1,
            TEXT("clip zoom and credit"));
        if (End == 2)
        {
            StartRun();
            FrameStorm(0.f);
            Verify(Groups.Failed == INDEX_NONE && Roof->FirstReleasedLane() == INDEX_NONE &&
                !Roof->ReleasedPanels() && FMath::Abs(Roof->ClipLiftCm(2)) < .01 &&
                !Shops && !Score && !Groups.Load[2], TEXT("clip retry"));
            CheckFrame = 2299;
        }
    }
}

void AStormController::RunStorefrontChecks(int32 Frame)
{
    using StormStorefront::ERole;
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto ShopAt = [this](double X, double Y)
    {
        return Street->Blocks.FindByPredicate([=](const auto& Block)
        {
            return Block.Eave.Equals(FVector(X, Y, 0.), .01);
        });
    };
    const auto* Low = ShopAt(3780., -1230.);
    const auto* Tall = ShopAt(1890., 1230.);
    if (!Low || !Tall)
    {
        Verify(false, TEXT("missing storefront"));
        bMuted = bPreviousMute;
        CheckFrame = 1984;
        return;
    }
    if (Frame == 0)
    {
        int32 Sites = 0;
        bool bLayout = true, bBounded = true;
        double Highest = 0.;
        const FBox UnitCube(FVector(-50.), FVector(50.));
        for (const auto& Block : Street->Blocks)
        {
            if (Block.bWorkshop || !Block.ShopHeight) continue;
            ++Sites;
            const auto& Site = Block.Site;
            int32 Mask = 0, Panels = 0;
            bool bWall = false, bDeck = false, bStrap = false;
            for (const auto& Piece : Block.Pieces)
            {
                const auto& Part = Piece.Part;
                bWall |= Part.Role == ERole::Wall;
                bDeck |= Part.Role == ERole::Deck;
                bStrap |= Piece.bStrap;
                if (Part.Role == ERole::Roof && Part.bPrimary)
                {
                    ++Panels;
                    if (Part.Bay >= 0 && Part.Bay < 4 && Part.Row >= 0 && Part.Row < 3)
                        Mask |= 1 << (4 * Part.Row + Part.Bay);
                    const FVector Span = Piece.Original.GetScale3D() * 100.;
                    bLayout &= Span.X <= 480. && Span.Y <= 620. && Span.X > 350. && Span.Y > 550.;
                }
                for (int32 Bay = 0; Bay < 4; ++Bay)
                {
                    const auto End = StormStorefront::Pose(Site, Part, Piece.Original, Bay, 3.f, 3.f);
                    const FBox Box = UnitCube.TransformBy(End).ShiftBy(-Site.Center);
                    Highest = FMath::Max(Highest, Box.Max.Z);
                    const bool bInside = End.IsValid() && End.GetScale3D().Equals(Piece.Original.GetScale3D()) &&
                        Box.Min.X >= -Site.Width * .5 - 90. && Box.Max.X <= Site.Width * .5 + 90. &&
                        Box.Min.Y >= -990. && Box.Max.Y <= 990. && Box.Max.Z < 325. &&
                        (Part.Role == ERole::Base ? End.Equals(Piece.Original) : Box.Min.Z >= -.01);
                    if (!bInside && bBounded)
                        RecordCheck(FString::Printf(TEXT("Rubble bounds site=%s bay=%d part=%s min=%s max=%s"),
                            *Site.Center.ToString(), Bay, *Piece.Original.GetLocation().ToString(),
                            *Box.Min.ToString(), *Box.Max.ToString()));
                    bBounded &= bInside;
                }
            }
            bLayout &= Panels == 12 && Mask == 0xfff && bWall && bDeck && bStrap &&
                !Block.Pieces.IsEmpty() && Block.Pieces[0].Part.Role == ERole::Base;
        }
        RecordCheck(FString::Printf(TEXT("Storefront sites=%d highest rubble cm=%.2f"), Sites, Highest));
        Verify(Sites == 11 && bLayout, TEXT("eleven sectional storefronts"));
        Verify(bBounded, TEXT("bounded storefront rubble"));

        bool bCadence = true, bLocal = true, bSpatial = true, bFrozen = true;
        bool bOpen = true, bFold = true, bLanding = true, bRebuilt = true;
        for (int32 Fps : {30, 60, 120})
        {
            for (int32 Bay : {0, 3})
            {
                // Repeat each angle on both sides of the road, including a rebuilt tall shop.
                for (const auto* Shop : {Low, Tall})
                {
                    const bool bStraps = Shop == Tall;
                    bSecondVisit = bRoofDefense = bStraps;
                    StartRun();
                    FMemory::Memzero(CueCounts);
                    const FVector Attack = Shop->Eave + FVector(Bay == 0 ? -495. : 495., 0., 0.);
                    Ground = Attack;
                    const float Dt = 1.f / Fps;
                    int32 Tick = 0;
                    bool bSource = false;
                    while (!Shop->Stage && Tick < 4 * Fps)
                    {
                        Simulate(Dt, FVector2D::ZeroVector);
                        ++Tick;
                        // At 120 Hz each call is exactly one simulation substep.
                        if (Fps == 120)
                            for (const auto& Event : Street->GetStepEvents())
                                if (Event.Cue == EStormCue::Roof)
                                    bSource = FMath::Abs(Event.Location.X - Shop->Eave.X -
                                        (Bay - 1.5) * Shop->Site.Width / 4.) < .01;
                    }
                    const double Tear = double(Tick) / Fps;
                    bCadence &= FMath::Abs(Tear - (bStraps ? 2.14 : .825)) < .04;
                    bSpatial &= (Fps != 120 || bSource) && CueCounts[int32(EStormCue::Roof)] == 1;
                    Simulate(.05f - Shop->PeelTime, FVector2D::ZeroVector);
                    FrameStorm(0.f);
                    int32 Lifted = 0;
                    for (const auto& Piece : Shop->Pieces)
                    {
                        if (Piece.Part.Role != ERole::Roof || !Piece.Part.bPrimary) continue;
                        if (Piece.Part.Bay == Bay && Piece.Part.Row == 0)
                            Lifted += Piece.Pose.GetLocation().Z > Piece.Original.GetLocation().Z + 1.;
                        else bLocal &= Piece.Pose.Equals(Piece.Original);
                    }
                    bLocal &= Shop->FirstBay == Bay && Lifted == 1;
                    const float Before = TimeLeft;
                    TArray<FTransform> Held;
                    for (const auto& Piece : Shop->Pieces) Held.Add(Piece.Pose);
                    bSuspended = true;
                    Simulate(.5f, FVector2D::ZeroVector);
                    FrameStorm(.5f);
                    bFrozen &= TimeLeft == Before;
                    for (int32 I = 0; I < Held.Num(); ++I) bFrozen &= Held[I].Equals(Shop->Pieces[I].Pose);
                    bSuspended = false;

                    Ground = FVector(9700., 0., 0.);
                    Simulate(4.f, FVector2D::ZeroVector);
                    FrameStorm(0.f);
                    int32 Moved = 0;
                    int32 JoistMask = 0;
                    double ClearDepth = 1800.;
                    for (const auto& Piece : Shop->Pieces)
                    {
                        if (Piece.bStrap && !bStraps) continue;
                        // Project each transformed box from the eave toward the rear. A
                        // raised lid still obscuring the front six metres fails this test.
                        const FBox Box = UnitCube.TransformBy(Piece.Pose).ShiftBy(-Shop->Eave);
                        const double Front = Shop->Site.Side > 0. ? Box.Min.Y : -Box.Max.Y;
                        if (Piece.Part.Role == ERole::Roof)
                        {
                            ClearDepth = FMath::Min(ClearDepth, Front);
                            if (Piece.Part.bPrimary && !Piece.Pose.Equals(Piece.Original)) ++Moved;
                            continue;
                        }
                        bOpen &= Piece.Pose.Equals(Piece.Original);
                        const int32 Lane = Piece.Part.Bay;
                        const double Span = Shop->Site.Width * .25;
                        if (Piece.Part.Role == ERole::Deck && Lane >= 0 && Lane < 4 &&
                            FMath::Abs(Box.GetCenter().X - (Lane - 1.5) * Span) <= Span * .5 &&
                            FMath::Abs(Front) < 5. && Box.GetSize().Y >= 590. &&
                            Box.Max.Z >= Shop->ShopHeight - 5.)
                            JoistMask |= 1 << Lane;
                    }
                    bOpen &= ClearDepth >= 600. && JoistMask == 0xf && Moved >= 8 &&
                        Shop->Stage == 1 && Shop->FirstBay == Bay && !Shops &&
                        Street->GetFallenFronts().IsEmpty() && !CueCounts[int32(EStormCue::Reward)];
                    Ground = Attack;
                    Tick = 0;
                    while (Shop->Stage < 2 && Tick < 3 * Fps)
                    {
                        Simulate(Dt, FVector2D::ZeroVector);
                        ++Tick;
                    }
                    const double Return = double(Tick) / Fps;
                    bCadence &= FMath::Abs(Return - 1.16) < .05;
                    ZoomGoal = 1.f;
                    Simulate(.55f, FVector2D::ZeroVector);
                    FrameStorm(.55f);
                    bool bWallMoved = false;
                    for (const auto& Piece : Shop->Pieces)
                    {
                        bFold &= Piece.Pose.GetScale3D().Equals(Piece.Original.GetScale3D());
                        if (Piece.Part.Role == ERole::Wall && !Piece.Pose.Equals(Piece.Original)) bWallMoved = true;
                    }
                    bFold &= bWallMoved && Shop->Pieces[0].Pose.Equals(Shop->Pieces[0].Original);
                    Simulate(4.f, FVector2D::ZeroVector);
                    FrameStorm(2.f);
                    bLanding &= Zoom > .99f && Shop->Stage == 2 && Shops == 1 &&
                        Street->GetFallenFronts().Num() == 1 && Street->GetFallenFronts()[0].Equals(Shop->Eave) &&
                        Score == 1000 + Broken * 100 && CueCounts[int32(EStormCue::Reward)] == 1;
                    for (const auto& Piece : Shop->Pieces)
                        if (bStraps || !Piece.bStrap)
                            bLanding &= Piece.Pose.Equals(StormStorefront::Pose(Shop->Site, Piece.Part, Piece.Original, Bay, 3.f, 3.f));
                    StartRun();
                    Street->UpdateOcclusion(FVector(0., 0., 3000.), FVector::ZeroVector);
                    bRebuilt &= !Shops && !Score && !Shop->Stage && Shop->FirstBay == INDEX_NONE;
                    for (const auto& Piece : Shop->Pieces)
                    {
                        bRebuilt &= Piece.Pose.Equals(Piece.Original);
                        if (!Piece.bStrap) continue;
                        FTransform Rendered;
                        bRebuilt &= Piece.Mesh->GetInstanceTransform(Piece.Index, Rendered) &&
                            (bStraps ? Rendered.Equals(Piece.Original, .01) : Rendered.GetLocation().Z < -9000.);
                    }
                    RecordCheck(FString::Printf(TEXT("Shop fps=%d bay=%d straps=%d tear=%.3f return=%.3f moved=%d clearCm=%.1f joists=%d"),
                        Fps, Bay, int32(bStraps), Tear, Return, Moved, ClearDepth, JoistMask));
                }
            }
        }
        Verify(bCadence, TEXT("storefront cadence"));
        Verify(bLocal, TEXT("storefront first lift"));
        Verify(bSpatial, TEXT("storefront tear source"));
        Verify(bFrozen, TEXT("storefront pause"));
        Verify(bOpen, TEXT("exposed shop joists"));
        Verify(bFold, TEXT("full size wall fold"));
        Verify(bLanding, TEXT("storefront zoom and credit"));
        Verify(bRebuilt, TEXT("storefront retry and straps"));
    }

    // Compare the two heights from the road. Leave the torn eave between attacks
    // so the column of dust does not hide the joints in these inspection views.
    constexpr int32 Sequence = 45;
    const int32 N = Frame % Sequence;
    const bool bTall = Frame >= Sequence;
    const auto& Shop = bTall ? *Tall : *Low;
    const double Side = Shop.Site.Side;
    if (N == 0)
    {
        bSecondVisit = bRoofDefense = bTall;
        StartRun();
    }
    if (N == 9 || N == 27)
    {
        Ground = Shop.Eave + FVector(bTall ? 495. : -495., 0., 0.);
        Simulate(N == 27 ? 1.16f : bTall ? 2.14f : .825f, FVector2D::ZeroVector);
    }
    Ground = FVector(9700., 0., 0.);
    const float Dt = N == 18 || N == 36 ? 3.f : N >= 27 ? .06f : .02f;
    Simulate(Dt, FVector2D::ZeroVector);
    FrameStorm(Dt);
    Eye = Shop.Site.Center + FVector(-1190., -Side * 2420., 1630.);
    const FVector Focus = Shop.Site.Center + FVector(0., -Side * 310., Shop.ShopHeight * .48);
    ViewAngles = (Focus - Eye).Rotation();
    Street->UpdateOcclusion(Eye, Shop.Eave + FVector(0., -Side * 320., 180.));
    if (N % 9 == 7)
    {
        static const TCHAR* Views[] = {TEXT("Intact"), TEXT("Lift"), TEXT("Open"), TEXT("Fold"), TEXT("Rubble")};
        const FString Name = FString(bTall ? TEXT("ShopTall") : TEXT("ShopLow")) + Views[N / 9] + TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), Name), true, false);
    }
    if (Frame == 2 * Sequence - 1) CheckFrame = 2399;
}

void AStormController::RunLightingChecks(int32 Frame)
{
    auto Verify = [this](bool bPass, const TCHAR* Name)
    {
        if (!bPass) ++Failures;
        RecordCheck(FString::Printf(TEXT("StormCheck %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Name));
    };
    auto Capture = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };

    // Keep the same ground position and cloud phase as the eye moves around the street.
    if (Frame < 36)
    {
        if (!Frame)
        {
            bReducedMotion = false;
            ShowMenu(true);
            StartRun();
            Ground = FVector(-3500., 0., 0.);
            FrameStorm(.7f);
        }
        Orbit = Frame < 12 ? 0.f : Frame < 24 ? -45.f : 45.f;
        FrameStorm(0.f);
        if (Frame == 10)
        {
            Verify(Vortex->HasStormMaterial() && Street->HasStormMaterials(), TEXT("cooked storm lighting"));
            Verify(Vortex->PavementFraction() > .90f, TEXT("pavement spray"));
            Capture(TEXT("StreetLight"));
        }
        if (Frame == 22) Capture(TEXT("OrbitLeft"));
        if (Frame == 34) Capture(TEXT("OrbitRight"));
        return;
    }

    // Strafe across an open verge east of the shops, then widen and plan a return.
    constexpr float Step = 1.f / 30.f;
    // Hold the same simulation step for two rendered pause frames.
    const int32 Tick = Frame - 36;
    const int32 N = Tick - FMath::Clamp(Tick - 19, 0, 2);
    bSuspended = Tick == 20 || Tick == 21;
    if (!N)
    {
        bReducedMotion = true;
        StartRun();
        Ground = FVector(10900., 0., 0.);
    }
    if (N == 45) bWide = true;
    if (N == 100) ZoomGoal = 1.f;
    const FVector2D Move = N < 42 ? FVector2D(0., 1.) : N >= 100 ? FVector2D(0., -1.) : FVector2D::ZeroVector;
    Simulate(Step, Move);
    FrameStorm(Step);
    if (Tick == 19)
    {
        const float Wet = Vortex->PavementFraction();
        Verify(Wet > .25f && Wet < .75f && FMath::Abs(Ground.Y - 805.) < 45., TEXT("mixed shoulder"));
        Capture(TEXT("Shoulder"));
        HeldStormMesh = Vortex->PresentationHash();
        ReferenceClock = TimeLeft;
        ReferencePosition = Ground;
    }
    if (Tick == 21)
        Verify(bSuspended && Vortex->PresentationHash() == HeldStormMesh && TimeLeft == ReferenceClock &&
            Ground.Equals(ReferencePosition), TEXT("storm light pause"));
    if (Tick == 22)
        Verify(!bSuspended && Vortex->PresentationHash() != HeldStormMesh && TimeLeft < ReferenceClock &&
            Ground.Y > ReferencePosition.Y, TEXT("storm light resume"));
    if (N == 43)
    {
        Verify(Vortex->PavementFraction() < .05f && Ground.Y > 1900., TEXT("dry field"));
        Capture(TEXT("FieldDust"));
    }
    if (N == 97)
    {
        Verify(Shape > .99f && MotionBlend == 1.f && Vortex->GetActorLocation().Equals(Ground), TEXT("wide contact"));
        Capture(TEXT("WideSkirt"));
    }
    if (N == 151)
    {
        Verify(Zoom > .99f && Ground.Y < 0. && Vortex->GetActorLocation().Equals(Ground) &&
            bMuted && bReducedMotion && TimeLeft < 175.f && !bFinished, TEXT("steer through spray"));
        Capture(TEXT("StormPlan"));
    }
    if (N == 154)
    {
        ShowMenu(true);
        StartRun();
        bMuted = bPreviousMute;
        CheckFrame = 1984;
    }
}
