#include "StormController.h"
#include "StormStreet.h"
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
    Key(960, 961, EKeys::Q);
    if (Next == 33)
        InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::MouseWheelAxis,
            -1.f, 1.f / 30.f, 1, FPlatformTime::Cycles64()));
}

// Run with -StormCheck and a disposable -UserDir. Use the normal simulation
// and rendered frames so a cook that lost a dependency is visible in captures.
void AStormController::RunChecks()
{
    const int32 Frame = ++CheckFrame;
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
    if (Frame == 25)
    {
        Verify(bReady && TargetCount >= 12 && !Broken, TEXT("street and ready state"));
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
        RecordCheck(FString::Printf(TEXT("StormCheck complete failures=%d"), Failures));
    }
    if (Frame == 970)
    {
        RecordCheck(TEXT("StormCheck FAIL quit input"));
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    }
}
