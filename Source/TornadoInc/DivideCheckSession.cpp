#include "DivideCheckSession.h"
#include "DivideCity.h"
#include "DivideFleet.h"
#include "DivideLots.h"
#include "DivideParity.h"
#include "DivideRiver.h"
#include "DivideRoutes.h"
#include "StormController.h"
#include "StormEvacuation.h"
#include "StormStreet.h"
#include "StormVortex.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void UDivideCheckSession::Write(const FString& Message)
{
    FFileHelper::SaveStringToFile(TEXT("DivideCheck ") + Message + TEXT("\n"),
        *(FPaths::ProjectSavedDir() / TEXT("DivideCheck.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void UDivideCheckSession::Expect(const TCHAR* Name, bool bPassed)
{
    Errors += !bPassed;
    Write(FString(bPassed ? TEXT("PASS ") : TEXT("FAIL ")) + Name);
}

void AStormController::QueueRiverInput()
{
    const int Next = CheckFrame + 1;
    auto Key = [this, Next](int Press, FKey Button, int Length = 1)
    {
        if (Next == Press || Next == Press + Length)
            InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Button,
                Next == Press ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
    };
    switch (GetGameInstance()->GetSubsystem<UDivideCheckSession>()->Phase)
    {
    case 0:
        Key(12, EKeys::Enter);
        Key(14, EKeys::W, 12);
        Key(28, EKeys::Escape);
        Key(31, EKeys::Tab);
        Key(34, EKeys::Three);
        break;
    case 1:
        Key(28, EKeys::Enter);
        Key(30, EKeys::W, 41);
        Key(30, EKeys::F);
        Key(30, EKeys::Equals, 30);
        Key(66, EKeys::LeftShift, 5);
        Key(72, EKeys::Escape);
        Key(84, EKeys::R);
        Key(239, EKeys::Escape);
        Key(243, EKeys::Escape);
        Key(845, EKeys::R);
        Key(922, EKeys::G);
        Key(930, EKeys::Tab);
        Key(935, EKeys::Tab);
        break;
    default:
        Key(24, EKeys::Enter);
        Key(27, EKeys::W, 8);
        break;
    }
}

void AStormController::RunRiverChecks()
{
    auto& Test = *GetGameInstance()->GetSubsystem<UDivideCheckSession>();
    const int N = ++CheckFrame;
    auto Shot = [](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), FString(Name) + TEXT(".png")), true, false);
    };
    auto Finish = [&]()
    {
        Test.Write(FString::Printf(TEXT("complete failures=%d"), Test.Errors));
        UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
    };
    constexpr float Dt = .05f;
    if (Test.Phase == 0)
    {
        if (N == 27)
        {
            // A fast pass only strains the first shop. Crawl to release its fasteners.
            bWide = bSlow = true;
            Simulate(11.f, FVector2D(1., 0.));
            Test.Expect(TEXT("town"), Street && Evacuation && !City && !bReady && bCrossing && TimeLeft < 180.f &&
                Street->GetDamageEvents() > 0);
        }
        if (N == 34) Test.Phase = 1;
        ReadControls(Dt);
        if (!bTravelPending) FrameStorm(Dt);
        return;
    }
    if (Test.Phase == 2)
    {
        if (N == 16) Shot(TEXT("RiverReturn"));
        ReadControls(Dt);
        FrameStorm(Dt);
        if (N == 36)
        {
            bool bSaved = true;
            Test.Expect(TEXT("return"), !bReady && !bDivide && !bCrossing && Street && Evacuation && !City &&
                !TActorIterator<ADivideLayer>(GetWorld()) && !TActorIterator<ADivideRiver>(GetWorld()) &&
                TimeLeft < 90.f && GConfig->GetBool(TEXT("StormComfort"), TEXT("RiverDetail"), bSaved,
                    GGameUserSettingsIni) && !bSaved);
            Finish();
        }
        return;
    }
    if (!bDivide)
    {
        Test.Expect(TEXT("travel"), false);
        Finish();
        return;
    }
    // Probe both sides and the deck against the actual visible instances.
    if (N == 12)
    {
        Divide::FRun Probe;
        TArray<FDivideLight> Lights;
        for (double X : {40., 60., 80.})
        for (double Y : {80., 98., 137., 176., 193.})
        for (bool bNear : {true, false})
        for (double Heading : {0., 90., 180., 270.})
        {
            Probe.Ground = {X, Y};
            const double Angle = FMath::DegreesToRadians(bNear ? 26. : 54.);
            const FVector Offset = FVector(-FMath::Cos(Angle), .32, FMath::Sin(Angle)) * (bNear ? 3200. : 30000.);
            const FVector Observer = DivideView::Contact(Probe.Ground) + FRotator(0., Heading, 0.).RotateVector(Offset);
            Lights.Reset();
            City->Present(Probe, Observer, bHighDetail, Lights);
            if (!City->BridgeSightlineClear(Observer, Probe.Ground))
            {
                Test.Write(FString::Printf(TEXT("blocked x=%.0f y=%.0f near=%d yaw=%.0f"), X, Y, bNear, Heading));
                Test.bContinuous = false;
            }
        }
    }
    const auto& D = RiverRun.Damage;
    float DisplayStep = Dt;
    auto DriveTo = [&](Divide::ERoute Route, int End)
    {
        const Divide::FRoute Pattern(Route);
        const int Start = RiverRun.Tick;
        while (RiverRun.Tick < End)
        {
            const int Before = RiverRun.Tick;
            int Limit = End;
            for (int I = 0; I < Pattern.Count; ++I)
                if (Pattern.Drives[I].Until > Before)
                {
                    Limit = FMath::Min(End, Pattern.Drives[I].Until);
                    break;
                }
            const auto Control = Pattern.At(Before);
            bWide = Control.Wide;
            bSlow = Control.Slow;
            StepRiver((Limit - Before) * Divide::Dt, FVector2D(Control.Direction.X, Control.Direction.Y));
            if (RiverRun.Tick != Limit) { Test.bContinuous = false; break; }
        }
        DisplayStep = float((End - Start) * Divide::Dt);
    };
    if (N >= 91 && N <= 454 && (N < 239 || N > 242))
    {
        if (N == 91)
        {
            StartRun();
            RiverParity = MakeShared<FDivideParity>();
            bReferencePass = true;
        }
        if (N == 243) ReadControls(0.f);
        const int Slot = N - 90 - (N >= 243 ? 4 : 0);
        ZoomGoal = Slot < 28 || (Slot >= 135 && Slot < 155) || (Slot >= 250 && Slot < 285) ? 0.f : 1.f;
        DriveTo(Divide::ERoute::Circuit, Slot * 24);
        if (Slot == 148) Test.HeldDeadline = D.TransferDeadline;
        if (Slot == 221)
            Test.Expect(TEXT("blackout"), Test.bPausedTransfer && !D.WestPowered && !D.EastPowered &&
                D.Reserve == Divide::EReserve::Locked && CueCounts[int(EStormCue::Breaker)] == 2);
        if (Slot == 360)
        {
            Test.Expect(TEXT("victory"), D.Won() && D.Wings == 2 && D.Warehouses == 8 &&
                Score == 35000 && RiverRun.VictoryTick == 1725 && D.Latched && CueCounts[int(EStormCue::Latch)] == 1);
            StepRiver(108., FVector2D::ZeroVector);
            Test.bContinuous &= bFinished && Sheltered == 6 && Waiting == 66;
            bReferencePass = false;
        }
    }
    else if (N >= 455 && N <= 724)
    {
        const int Pass = (N - 455) / 90 + 1;
        const int Slot = (N - 455) % 90 + 1;
        if (Slot == 1) StartRun();
        bHighDetail = Pass == 1;
        ZoomGoal = Pass == 2 && (Slot < 8 || (Slot >= 34 && Slot < 40) || (Slot >= 63 && Slot < 72)) ? 0.f : 1.f;
        DriveTo(Divide::ERoute::Circuit, Slot * 96);
        if (Slot == 90)
        {
            StepRiver(108., FVector2D::ZeroVector);
            Test.bContinuous &= bFinished && Sheltered == 6 && Waiting == 66;
        }
        if (N == 724)
        {
            Test.bContinuous &= RiverParity->Passed();
            Test.Write(RiverParity->Summary());
            RiverParity.Reset();
            bHighDetail = true;
        }
    }
    else if (N == 725)
    {
        Test.bContinuous &= bFinished && Score == 35000;
    }
    else if (N >= 735 && N < 835)
    {
        using R = Divide::ERoute;
        struct FTrial { R Route; int Points; int Win; bool bLatched; };
        constexpr FTrial Trials[] = {
            {R::Direct, 8000, 4727, true}, {R::East, 21500, 4652, true},
            {R::West, 11000, 6867, true}, {R::Late, 11000, 7587, true},
            {R::Waterfront, 21000, 1725, true}
        };
        const int Index = (N - 735) / 20;
        const int Frame = (N - 735) % 20;
        const auto& Trial = Trials[Index];
        if (!Frame) StartRun();
        DriveTo(Trial.Route, (Frame + 1) * 480);
        if (Frame == 19)
        {
            Test.Write(FString::Printf(TEXT("route %d win=%d points=%d latched=%d"), Index, RiverRun.VictoryTick, Score, D.Latched));
            Test.bContinuous &= D.Won() && Score == Trial.Points && RiverRun.VictoryTick == Trial.Win &&
                D.Latched == Trial.bLatched;
            if (Trial.Route == R::Late)
                Test.bContinuous &= CueCounts[int(EStormCue::Energize)] > 0 && D.Reserve == Divide::EReserve::Restored;
            StepRiver(100., FVector2D::ZeroVector);
            Test.bContinuous &= bFinished && Sheltered == 72 && !Waiting && !Passengers;
        }
    }
    else if (N == 835)
    {
        StartRun();
        DriveTo(Divide::ERoute::Glance, Divide::Hz * 15);
        ReferenceHits = D.Structures[0].RoofTick;
        Test.bGlanced = Score == 0 && ReferenceHits > 0 && D.Structures[0].Stage == 1 && D.Structures[7].Stage == 1;
    }
    else if (N == 836)
    {
        bSlow = bWide = true;
        StepRiver(80., FVector2D(-1., 0.));
        StepRiver(85., FVector2D::ZeroVector);
        Test.bContinuous &= Test.bGlanced && D.Structures[0].RoofTick == ReferenceHits && D.Structures[0].Stage == 2 &&
            RiverRun.VictoryTick == 8324 && Score == 12000 && bFinished && Sheltered == 72;
    }
    else if (N >= 846 && N <= 917) StepRiver(2.5, FVector2D::ZeroVector);
    else
    {
        if (N == 935) Test.Phase = 2;
        ReadControls(Dt);
        if (bTravelPending) return;
    }
    FrameStorm(DisplayStep);
    if (N >= 91 && N < 725)
    {
        const bool bFixed = (N >= 455 && N <= 544) || N >= 635;
        const int Slot = N < 455 ? N - 90 - (N >= 243 ? 4 : 0) : (N - 455) % 90 + 1;
        if (bFixed || Slot == 50 || Slot == 180) Test.bContinuous &= Zoom > .98f;
        else if (Slot == 5 || Slot == 143) Test.bContinuous &= Zoom < .02f;
        int Count = 0;
        for (const auto& Car : RiverRun.Traffic.Cars) Count += Car.Headlights();
        Test.bShownFleet |= Count > 0 && Fleet->MovingLights() == Count;
        Test.bContinuous &= Fleet->MovingLights() == Count &&
            FMath::IsNearlyEqual(Lots->ShutterTravel(), float(D.ShutterTicks) / D.ShutterDuration);
        if (D.WestPowered && D.EastPowered && Lots->LitSites() > 0)
            Test.LitReflections = FMath::Max(Test.LitReflections, River->ReflectedLights());
        if (D.Reserve == Divide::EReserve::Locked && !Lots->LitSites() && River->ReflectedLights() <= Count)
            Test.bDark = true;
    }
    if (D.Reserve == Divide::EReserve::Restored && Lots->LitSites() > 0 && N >= 735 && N < 835)
    {
        Test.bRestored = true;
        Test.RestoredReflections = FMath::Max(Test.RestoredReflections, River->ReflectedLights());
    }
    switch (N)
    {
    case 22:
    {
        FVector2D Hit;
        const FVector Observer(-21234, 9600, 24271);
        const bool bProjection = ADivideRiver::Project(Observer, FVector(6000, 13400, 900), Hit) &&
            Hit.Equals(FVector2D(5026, 13264), 2.) && !ADivideRiver::Project(Observer, FVector(6000, 4800, 1000), Hit);
        Test.Expect(TEXT("switched"), !Street && !Evacuation && !TActorIterator<AStormStreet>(GetWorld()) &&
            !TActorIterator<AStormEvacuation>(GetWorld()) && bReady && RiverRun.Tick == 0 && Zoom == 1.f &&
            City->HasSurface() && Lots->HasSurface() && Fleet->HasSurface() && Vortex->HasStormMaterial() &&
            River->IsReady() && bProjection && bHighDetail);
        Shot(TEXT("RiverTitle"));
        break;
    }
    case 70:
        Test.Expect(TEXT("controls"), !bReady && bWide && bSlow && Zoom < .04f &&
            Shape > .99f && Ground.X > -10000. && RiverRun.Tick > 230);
        Shot(TEXT("RiverNear"));
        break;
    case 72:
        ReferenceHits = RiverRun.Tick;
        ReferencePosition = Ground;
        break;
    case 80:
        Test.Expect(TEXT("pause"), bSuspended && ReferenceHits == RiverRun.Tick && ReferencePosition == Ground);
        Shot(TEXT("RiverPause"));
        break;
    case 84:
        Test.Expect(TEXT("retry"), !bReady && !bSuspended && !Score && !RiverRun.Tick && !D.ShutterTicks &&
            D.WestPowered && D.EastPowered && Waiting == 72 && Zoom == 1.f && Lots->LitSites() == 12 && !Fleet->MovingLights());
        break;
    case 166: Shot(TEXT("RiverWest")); break;
    case 242:
        Test.bPausedTransfer = bSuspended && D.Reserve == Divide::EReserve::Pending &&
            Test.HeldDeadline == D.TransferDeadline && RiverRun.Tick == 148 * 24;
        break;
    case 265: Shot(TEXT("RiverBridge")); break;
    case 318: Shot(TEXT("RiverBlackout")); break;
    case 371: Shot(TEXT("RiverYard")); break;
    case 730: Shot(TEXT("RiverResults")); break;
    case 918:
        Test.Expect(TEXT("expiry"), bFinished && TimeLeft == 0 && !D.Won() && !Score && Sheltered == 72);
        break;
    case 925:
        if (!Test.bContinuous || !Test.bShownFleet || !Test.bDark || !Test.bRestored ||
            !Test.LitReflections || !Test.RestoredReflections)
            Test.Write(FString::Printf(TEXT("diagnostic continuous=%d fleet=%d dark=%d restored=%d lit=%d relit=%d"),
                Test.bContinuous, Test.bShownFleet, Test.bDark, Test.bRestored, Test.LitReflections, Test.RestoredReflections));
        Test.Expect(TEXT("quality"), !bHighDetail && Test.bContinuous && River->IsReady() && Test.bShownFleet &&
            Test.bDark && Test.bRestored && Test.LitReflections > 0 && Test.RestoredReflections > 0);
        Shot(TEXT("RiverLow"));
        break;
    }
}
