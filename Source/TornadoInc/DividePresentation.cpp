#include "StormController.h"

#include "DivideCity.h"
#include "DivideParity.h"
#include "DivideFleet.h"
#include "DivideLots.h"
#include "DivideRiver.h"
#include "StormVortex.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void AStormController::TravelTo(const TCHAR* DistrictOption)
{
    if (bTravelPending || !bReady) return;
    bTravelPending = true;
    ClearAudio();
    UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"), true, DistrictOption);
}

void AStormController::PlaceRiverScene()
{
    City = GetWorld()->SpawnActor<ADivideCity>();
    Lots = GetWorld()->SpawnActor<ADivideLots>();
    Fleet = GetWorld()->SpawnActor<ADivideFleet>();
    River = GetWorld()->SpawnActor<ADivideRiver>();
    Reflections.Reserve(768);
}

void AStormController::StepRiver(double Seconds, const FVector2D& Move)
{
    const FVector Axis = FRotator(0, Orbit, 0).RotateVector(FVector(Move, 0));
    const Divide::FInput Input{{Axis.X, Axis.Y}, bWide, bSlow};
    RiverRun.Advance(Seconds, Input, bSuspended, [this](const Divide::FRun& Run)
    {
        if (RiverParity) RiverParity->Observe(Run, bReferencePass);
        Ground = DivideView::Contact(Run.Ground);
        TickFeedback(float(Divide::Dt));
        LastHitAge += float(Divide::Dt);
        const auto& DistrictDamage = Run.Damage;
        for (int I = 0; I < DistrictDamage.EventCount; ++I)
        {
            const auto& Event = DistrictDamage.Events[I];
            const FVector Position = DivideView::Contact(Divide::Sites[Event.Site]) + FVector(0, 0, 500);
            using Kind = Divide::EDamageEvent;
            switch (Event.Kind)
            {
                case Kind::Strain: Announce({EStormCue::Strain, Position, .65f}); break;
                case Kind::Roof: Announce({EStormCue::Roof, Position}); break;
                case Kind::Collapse:
                    Announce({Event.Site < Divide::WestFeeder ? EStormCue::Frame : EStormCue::Support, Position});
                    break;
                case Kind::Outage: Announce({EStormCue::Breaker, Position}); break;
                case Kind::Restore: Announce({EStormCue::Energize, Position}); break;
                case Kind::Shutters: Announce({EStormCue::Latch, Position}); break;
                case Kind::Lockout: break; // The second breaker already opened on this step.
                case Kind::Reward:
                    LastHitAge = 0.f;
                    Announce({EStormCue::Reward, Position, 1.f, Event.Points, Event.Multiplier});
                    break;
            }
        }
    });

    const auto& D = RiverRun.Damage;
    Shape = float(RiverRun.Shape);
    Velocity = FVector(RiverRun.Velocity.X * 100., RiverRun.Velocity.Y * 100., 0.);
    TimeLeft = float(RiverRun.SecondsLeft());
    bFinished = RiverRun.Finished();
    WindKph = float(RiverRun.Wind() * 3.6);
    Score = D.Score;
    Chain = D.Chain;
    ChainLeft = float(D.ChainTicks * Divide::Dt);
    Sheltered = RiverRun.Traffic.Sheltered();
    Passengers = RiverRun.Traffic.People(Divide::ECarState::Moving);
    Waiting = 72 - Sheltered - Passengers;
    StressLabel.Reset();
    Stress = 0.f;
    if (D.Target >= 0)
    {
        const auto& Site = D.Structures[D.Target];
        Stress = float(Site.Stress);
        if (!Site.Loaded) StressLabel = D.Target >= Divide::WestFeeder ? TEXT("FOCUS CLOSER") : TEXT("MOVE CLOSER");
        else if (D.Target < Divide::WestFeeder) StressLabel = Site.Stage ? TEXT("FRAME") : TEXT("ROOF");
        else if (D.Target < Divide::FirstWing)
            StressLabel = D.Target == Divide::WestFeeder ? TEXT("WEST FEEDER") : TEXT("EAST FEEDER");
        else StressLabel = D.Latched ? TEXT("ARMORED WING") : TEXT("YARD WING");
    }
}

void AStormController::FrameRiver(float)
{
    const double Near = FMath::Lerp(3200., 4300., double(FMath::Lerp(Shape, 1.f, MotionBlend)));
    const double Range = Near * FMath::Pow(30000. / Near, double(Zoom));
    const double Tilt = FMath::Lerp(26., 54., double(Zoom));
    const double Angle = FMath::DegreesToRadians(Tilt);
    Eye = Ground + FRotator(0, Orbit, 0).RotateVector(FVector(-FMath::Cos(Angle), .32, FMath::Sin(Angle)) * Range);
    ViewAngles = FRotator(-Tilt + FMath::Lerp(10., 7., double(Zoom)), Orbit, 0);
    Reflections.Reset();
    City->Present(RiverRun, Eye, bHighDetail, Reflections);
    Lots->Present(RiverRun, Eye, bHighDetail, Reflections);
    Fleet->Present(RiverRun, bHighDetail, Reflections);
    River->Present(RiverRun, Eye, bHighDetail, Reflections);
    Vortex->Animate(Ground, RadiusCm(), VisualTime, Eye, MotionBlend, true);
}
