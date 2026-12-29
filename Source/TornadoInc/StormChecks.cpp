#include "StormController.h"
#include "StormStreet.h"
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
    Key(1228, 1229, EKeys::Escape);
    Key(1232, 1233, EKeys::Q);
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
    if (Frame <= 1173 || Frame == 1205 || Frame >= 1228) ReadControls(Dt);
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
        Ground = FVector(8500, 0, 0);
        Hold(11.f);
        Verify(Chain == 0, TEXT("chain expires"));
        Hold(55.f);
        Verify(Evacuation->IsRerouted() && Sheltered == 12 && Passengers + Waiting == 0, TEXT("shelter detour"));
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
                Waiting > 0 && Passengers > 0 && Waiting + Sheltered + Passengers == 12;
        }
        Verify(bMatch, TEXT("frame rate sweep"));
        StartRun();
        TimeLeft = .01f;
        Hold(.1f);
        Verify(bFinished && Shops == 0 && ElevatorStage == 0, TEXT("missed objective"));
    }
    if (Frame == 1215) Capture(TEXT("Loss"));
    if (Frame == 1225) StartRun();
    FrameStorm(Dt);
    if (Frame == 1230)
        RecordCheck(FString::Printf(TEXT("StormCheck complete failures=%d"), Failures));
    if (Frame == 1240)
    {
        RecordCheck(TEXT("StormCheck FAIL quit input"));
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    }
}
