#include "StormHUD.h"

#include "StormController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace StormInstruments
{
    const FLinearColor Amber(1.f, 0.43f, 0.012f);
    const FLinearColor White(0.98f, 0.98f, 0.955f);
    const FLinearColor Mist(0.72f, 0.79f, 0.82f);
    const FLinearColor Ink(0.005f, 0.012f, 0.019f);
    constexpr int32 Challenge = 12;

    FString Clock(float Seconds)
    {
        const int32 Whole = FMath::Max(0, FMath::CeilToInt(Seconds));
        return FString::Printf(TEXT("%02d:%02d"), Whole / 60, Whole % 60);
    }

    // All instruments share a 900-unit minimum height and a 1400-unit minimum width.
    struct FDisplay
    {
        AStormHUD& HUD;
        UCanvas& Screen;
        const AStormController& Run;
        float Scale;
        float W;
        float H;

        void Label(float X, float Y, const FString& Value, float Size, FLinearColor Color,
                   bool bCenter = true, bool bTitle = false) const
        {
            const FVector2D Position(FMath::RoundToFloat(X * Scale), FMath::RoundToFloat(Y * Scale));
            // Canvas needs a runtime UFont even when using a custom Slate typeface.
            FCanvasTextItem Text(Position, FText::AsCultureInvariant(Value), UEngine::GetMediumFont(), Color);
            Text.SlateFontInfo = FCoreStyle::GetDefaultFontStyle(
                bTitle ? TEXT("Black") : TEXT("BoldCondensed"), FMath::Max(8.f, Size * Scale));
            Text.bCentreX = bCenter;
            Text.bCentreY = true;
            if (Color != Ink)
            {
                Text.EnableShadow(Ink, FVector2D(0.f, FMath::Max(1.f, 1.6f * Scale)));
            }
            Screen.DrawItem(Text);
        }

        void Rect(float X, float Y, float Width, float Height, FLinearColor Color) const
        {
            HUD.DrawRect(Color, X * Scale, Y * Scale, Width * Scale, Height * Scale);
        }

        void Line(float X1, float Y1, float X2, float Y2, float Thickness, FLinearColor Color) const
        {
            HUD.DrawLine(X1 * Scale, Y1 * Scale, X2 * Scale, Y2 * Scale, Color, Thickness * Scale);
        }

        bool CrossingWon() const
        {
            return Run.Shops >= 3 || Run.ElevatorStage >= 3;
        }

        FString Defense() const
        {
            return Run.bRoofDefense ? TEXT("Reinforced roofs") : TEXT("Earlier evacuation");
        }

        FString Upgrade() const
        {
            return Run.Upgrade == 1 ? TEXT("Faster shape changes") : TEXT("Longer chains");
        }

        void CrossingMenu(float X, float Y) const
        {
            const bool bChoice = Run.bFinished && !Run.bSecondVisit;
            const bool bWon = CrossingWon();
            Label(X, Y - 304.f, Run.bReady ? TEXT("P02     /     THE CROSSING") :
                  Run.bSecondVisit ? TEXT("THE CROSSING     /     VISIT 02") :
                  TEXT("THE CROSSING     /     VISIT 01"), 16.f, Amber);
            Label(X, Y - 240.f, Run.bReady ? TEXT("TORNADO INC") :
                  Run.bSuspended ? TEXT("PAUSED") : bWon ? TEXT("GOAL MET") : TEXT("TIME UP"),
                  56.f, White, true, true);

            if (Run.bReady)
            {
                Label(X, Y - 166.f, TEXT("Level 3 shops or the grain elevator in 3 minutes."), 18.f, White);
                Label(X, Y - 124.f, TEXT("Sweep wide for shops. Focus on each support."), 16.f, Mist);
            }
            else
            {
                Label(X, Y - 167.f, FString::Printf(TEXT("%d PTS    /    %d SHOPS    /    %d OF 3 SUPPORTS"),
                      Run.Score, Run.Shops, Run.ElevatorStage), 18.f, White);
                if (Run.bSuspended)
                {
                    Label(X, Y - 124.f, Run.bSecondVisit ? Defense() + TEXT("    /    ") + Upgrade() :
                          TEXT("Level 3 shops or break all 3 elevator supports."), 16.f, Mist);
                }
                else
                {
                    Label(X, Y - 124.f, bWon ? FString::Printf(TEXT("%d sheltered    /    %d aboard    /    %d waiting"),
                          Run.Sheltered, Run.Passengers, Run.Waiting) :
                          TEXT("You needed 3 shops or all 3 elevator supports."), 16.f, Mist);
                }
            }
            Rect(X - 225.f, Y - 87.f, 450.f, 1.5f, White.CopyWithNewOpacity(0.3f));

            if (bChoice)
            {
                Label(X, Y - 46.f, TEXT("NEXT VISIT"), 15.f, Amber);
                Label(X, Y - 6.f, Run.bRoofDefense ? TEXT("Roof straps will make shops tougher.") :
                      TEXT("The bus will leave earlier."), 19.f, White);
                Label(X, Y + 62.f, TEXT("Choose an upgrade to return immediately."), 16.f, Mist);
                Rect(X - 225.f, Y + 101.f, 450.f, 54.f, Amber);
                Rect(X - 225.f, Y + 168.f, 450.f, 54.f, Amber);
                Label(X, Y + 128.f, TEXT("1     FASTER SHAPE CHANGES"), 15.f, Ink, true, true);
                Label(X, Y + 195.f, TEXT("2     LONGER CHAINS"), 15.f, Ink, true, true);
            }
            else
            {
                if (Run.bFinished)
                {
                    Label(X, Y - 30.f, TEXT("FINAL VISIT"), 15.f, Amber);
                    Label(X, Y + 14.f, Defense() + TEXT("    /    ") + Upgrade(), 18.f, White);
                    Label(X, Y + 80.f, bWon ? TEXT("Chain collapses for up to triple points.") :
                          TEXT("Hold Shift and stay close as stress builds."), 17.f, Mist);
                }
                else
                {
                    const auto Binding = [&](float Row, const TCHAR* Action, const TCHAR* Keys)
                    {
                        Label(X - 225.f, Y + Row, Action, 16.f, Mist, false);
                        Label(X - 74.f, Y + Row, Keys, 16.f, White, false);
                    };
                    Binding(-50.f, TEXT("Steer"), TEXT("WASD  /  Arrow keys"));
                    Binding(-12.f, TEXT("Shape"), TEXT("F   Wide  /  Focused"));
                    Binding(26.f, TEXT("Slow down"), TEXT("Hold Shift"));
                    Binding(64.f, TEXT("Orbit"), TEXT("Hold right mouse + drag"));
                    Binding(102.f, TEXT("Zoom"), TEXT("Mouse wheel  /  +  /  -"));
                    Binding(140.f, TEXT("Pause"), TEXT("Esc"));
                }
                Rect(X - 225.f, Y + 188.f, 450.f, 60.f, Amber);
                Label(X, Y + 218.f, Run.bReady ? TEXT("ENTER  /  SPACE     START RUN") :
                      Run.bSuspended ? TEXT("ESC     RESUME") : TEXT("R     RETRY VISIT"), 16.f, Ink, true, true);
            }
            FString Footer = Run.bMuted ? TEXT("M   Unmute") : TEXT("M   Mute");
            if (Run.bSuspended || bChoice)
            {
                Footer += TEXT("          R   Retry");
            }
            Label(X, Y + 283.f, Footer + TEXT("          Q   Quit"), 15.f, Mist);
            Label(X, Y + 330.f, Run.bReady ? TEXT("TAB    Switch to Wind Test") :
                  TEXT("TAB    Return to title"), 15.f, Amber);
        }

        void Menu() const
        {
            // Keep the funnel visible on the left and darken just the controls side.
            const float X = W * 0.74f;
            const float Y = H * 0.5f;
            const float Edge = X - 300.f;
            const float Fade = 520.f;
            constexpr int32 Bands = 80;
            for (int32 I = 0; I < Bands; ++I)
            {
                const float T = static_cast<float>(I) / Bands;
                Rect(Edge - Fade + T * Fade, 0.f, Fade / Bands, H,
                     Ink.CopyWithNewOpacity(0.84f * FMath::SmoothStep(0.f, 1.f, T)));
            }
            Rect(Edge, 0.f, W - Edge, H, Ink.CopyWithNewOpacity(0.84f));
            if (Run.bCrossing)
            {
                CrossingMenu(X, Y);
                return;
            }
            Label(X, Y - 240.f, TEXT("P01     /     WIND TEST"), 16.f, Amber);
            const bool bWon = Run.Broken >= Challenge;
            const FString Heading = Run.bReady ? TEXT("TORNADO INC") :
                Run.bSuspended ? TEXT("PAUSED") : bWon ? TEXT("GOAL MET") : TEXT("TIME UP");
            Label(X, Y - 174.f, Heading, 56.f, White, true, true);
            if (Run.bReady)
            {
                Label(X, Y - 105.f, FString::Printf(TEXT("Break %d orange targets in %d seconds."),
                      Challenge, FMath::CeilToInt(Run.TimeLeft)), 20.f, White);
            }
            else
            {
                Label(X, Y - 105.f, FString::Printf(TEXT("%d PTS     /     %d TARGETS     /     %s"),
                      Run.Score, Run.Broken, *Clock(Run.TimeLeft)), 19.f, White);
            }
            Rect(X - 225.f, Y - 63.f, 450.f, 1.5f, White.CopyWithNewOpacity(0.3f));
            if (Run.bFinished)
            {
                Label(X, Y - 5.f, FString::Printf(TEXT("%d / %d"), Run.Broken, Run.TargetCount), 34.f, Amber);
                Label(X, Y + 43.f, TEXT("STREET TARGETS DESTROYED"), 15.f, Mist);
                Label(X, Y + 98.f, bWon ? TEXT("Try clearing the whole street.") :
                    TEXT("Pull back to spot the next group."), 17.f, White);
            }
            else
            {
                const auto Binding = [&](float Row, const TCHAR* Action, const TCHAR* Keys)
                {
                    Label(X - 225.f, Y + Row, Action, 16.f, Mist, false);
                    Label(X - 74.f, Y + Row, Keys, 16.f, White, false);
                };
                Binding(-25.f, TEXT("Steer"), TEXT("WASD  /  Arrow keys"));
                Binding(15.f, TEXT("Orbit"), TEXT("Hold right mouse + drag"));
                Binding(55.f, TEXT("Zoom"), TEXT("Mouse wheel  /  +  /  -"));
                Binding(95.f, TEXT("Pause"), TEXT("Esc"));
            }
            Rect(X - 225.f, Y + 148.f, 450.f, 60.f, Amber);
            Label(X, Y + 178.f, Run.bReady ? TEXT("ENTER  /  SPACE     START RUN") :
                  Run.bSuspended ? TEXT("ESC     RESUME") : TEXT("R     TRY AGAIN"), 16.f, Ink, true, true);
            FString Footer = Run.bMuted ? TEXT("M   Unmute") : TEXT("M   Mute");
            if (Run.bSuspended)
            {
                Footer += TEXT("          R   Retry");
            }
            Label(X, Y + 246.f, Footer + TEXT("          Q   Quit"), 15.f, Mist);
            Label(X, Y + 293.f, Run.bReady ? TEXT("TAB    Switch to The Crossing") :
                  TEXT("TAB    Return to title"), 15.f, Amber);
        }

        void Timer() const
        {
            const float X = W * 0.5f - 71.f;
            constexpr float Y = 47.f;
            constexpr float R = 16.f;
            for (int32 I = 0; I < 32; ++I)
            {
                const float A = I * UE_TWO_PI / 32.f;
                const float B = (I + 1) * UE_TWO_PI / 32.f;
                Line(X + R * FMath::Cos(A), Y + R * FMath::Sin(A),
                     X + R * FMath::Cos(B), Y + R * FMath::Sin(B), 3.f, Amber);
            }
            Line(X, Y + 1.f, X, Y - 10.f, 3.f, Amber);
            Line(X, Y, X + 9.f, Y, 3.f, Amber);
            Label(W * 0.5f + 21.f, Y, Clock(Run.TimeLeft), 33.f, Run.TimeLeft <= 10.f ? Amber : White);
        }

        void WindGauge() const
        {
            constexpr float X = 157.f;
            const float Y = H - 60.f;
            constexpr float Sweep = 128.f;
            constexpr int32 Count = 40;
            const float Wind = FMath::Clamp(Run.WindKph / (Run.bCrossing ? 340.f : 300.f), 0.f, 1.f);
            const auto Tick = [&](float Fraction, float Inner, float Outer, float Weight, FLinearColor Tint)
            {
                const float Angle = FMath::DegreesToRadians(206.f + Sweep * Fraction);
                const float DX = FMath::Cos(Angle);
                const float DY = FMath::Sin(Angle);
                Line(X + Inner * DX, Y + Inner * DY, X + Outer * DX, Y + Outer * DY, Weight, Tint);
            };
            for (int32 I = 0; I <= Count; ++I)
            {
                const float T = static_cast<float>(I) / Count;
                Tick(T, I % 5 == 0 ? 99.f : 105.f, 116.f, 3.5f, T >= 0.65f ? Amber : White);
            }
            Tick(Wind, 48.f, 93.f, 5.f, Amber);
            Label(X, Y + 5.f, FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Run.WindKph)), 29.f, White);
        }

        void SupportMarker() const
        {
            if (Run.ElevatorStage >= 3) return;
            const FVector Delta = Run.SupportTarget - Run.GetStormGround();
            const int32 Metres = FMath::RoundToInt(Delta.Size2D() / 100.);
            FVector2D Pixel;
            const bool bProjected = Run.ProjectWorldLocationToScreen(Run.SupportTarget, Pixel, true);
            const FVector2D Point = bProjected ? Pixel / Scale : FVector2D::ZeroVector;
            const bool bVisible = bProjected && Point.X >= 108. && Point.X <= W - 108. &&
                Point.Y >= 188. && Point.Y <= H - 200.;
            float X, Y, DX, DY;
            if (bVisible)
            {
                X = static_cast<float>(Point.X);
                Y = static_cast<float>(Point.Y) - 45.f;
                DX = 0.f;
                DY = 1.f;
            }
            else
            {
                // The arrow follows the player's steering frame, including targets behind the camera.
                const FVector Local = FRotator(0., Run.GetStormYaw(), 0.).UnrotateVector(Delta);
                if (Local.SizeSquared2D() < 1.) return;
                const FVector2D Dir = FVector2D(Local.Y, -Local.X).GetSafeNormal();
                DX = static_cast<float>(Dir.X);
                DY = static_cast<float>(Dir.Y);
                const float Length = FMath::Min((W * 0.5f - 145.f) / FMath::Max(0.001f, FMath::Abs(DX)),
                    (H * 0.5f - 207.f) / FMath::Max(0.001f, FMath::Abs(DY)));
                X = W * 0.5f + DX * Length;
                Y = H * 0.5f + DY * Length;
            }
            Rect(X - 94.f, Y - 16.f, 188.f, 32.f, Ink.CopyWithNewOpacity(0.76f));
            Label(X, Y, FString::Printf(TEXT("SUPPORT %d    %d m"), Run.ElevatorStage + 1, Metres), 14.f, White);
            const float Distance = 12.f + 1.f / FMath::Max(FMath::Abs(DX) / 96.f, FMath::Abs(DY) / 19.f);
            const float TipX = X + DX * Distance;
            const float TipY = Y + DY * Distance;
            for (const float Side : {-9.f, 9.f})
            {
                Line(TipX, TipY, TipX - 9.f * DX - Side * DY, TipY - 9.f * DY + Side * DX, 4.f, Amber);
            }
        }

        void CrossingInstruments() const
        {
            SupportMarker();
            const bool bWon = CrossingWon();
            Label(42.f, 38.f, bWon ? TEXT("GOAL MET    /    KEEP SCORING") :
                  TEXT("DESTROY SHOPS OR THE ELEVATOR"), 15.f, Amber, false);
            Label(42.f, 76.f, FString::Printf(TEXT("%d/3 shops      %d/3 supports"), Run.Shops,
                  Run.ElevatorStage), 19.f, White, false);
            if (Run.bSecondVisit)
            {
                Label(42.f, 111.f, Defense() + TEXT("   /   ") + Upgrade(), 14.f, White, false);
            }

            const float BusX = W - 218.f;
            Label(BusX, 38.f, Run.bMuted ? TEXT("EVACUATION    /    MUTED") : TEXT("EVACUATION"), 15.f, Amber);
            Label(BusX, 72.f, FString::Printf(TEXT("%d waiting    %d aboard    %d sheltered"),
                  Run.Waiting, Run.Passengers, Run.Sheltered), 16.f, White);
            Label(BusX, 105.f, Run.BusStatus, 15.f, Mist);

            const float Mid = W * 0.5f;
            const float Shape = FMath::Clamp(Run.Shape, 0.f, 1.f);
            const TCHAR* Stance = Run.bWide ? (Shape < 0.99f ? TEXT("WIDENING") : TEXT("WIDE")) :
                (Shape > 0.01f ? TEXT("FOCUSING") : TEXT("FOCUSED"));
            Label(Mid, H - 48.f, FString::Printf(TEXT("F    %s        /        SHIFT    %s"),
                Stance, Run.bSlow ? TEXT("SLOW ON") : TEXT("SLOW")), 16.f, Amber);
            if (!Run.StressLabel.IsEmpty())
            {
                const float Progress = FMath::Clamp(Run.Stress, 0.f, 1.f);
                Rect(Mid - 164.f, H - 87.f, 328.f, 6.f, Ink);
                Rect(Mid - 164.f, H - 87.f, 328.f * Progress, 6.f, Amber);
                Label(Mid, H - 113.f, Run.StressLabel, 16.f, White);
            }
            else if (Run.TimeLeft > 165.f)
            {
                Label(Mid, H - 93.f, TEXT("Sweep the shop fronts or focus on the marked support."), 15.f, White);
            }
            const float ScoreX = W - 162.f;
            const float Pulse = FMath::Clamp(1.f - Run.LastHitAge / 0.45f, 0.f, 1.f);
            Label(ScoreX, H - 93.f, FString::Printf(TEXT("%d PTS"), Run.Score),
                  24.f + 3.f * Pulse, FMath::Lerp(White, Amber, Pulse));
            if (Run.ChainLeft > 0.f && Run.Chain > 0)
            {
                Label(ScoreX, H - 48.f, FString::Printf(TEXT("x%d CHAIN    %.1f s"), Run.Chain,
                      FMath::Max(0.1f, Run.ChainLeft)), 18.f, Amber);
            }
            else
            {
                Label(ScoreX, H - 48.f, TEXT("CHAIN READY"), 15.f, Mist);
            }
        }

        void Gameplay() const
        {
            constexpr int32 Bands = 36;
            for (int32 I = 0; I < Bands; ++I)
            {
                const float T = 1.f - static_cast<float>(I) / Bands;
                const FLinearColor Shade = Ink.CopyWithNewOpacity(0.65f * T * T);
                Rect(0.f, 4.f * I, W, 4.f, Shade);
                Rect(0.f, H - 6.f * (I + 1), W, 6.f, Shade);
            }
            Timer();
            WindGauge();
            if (Run.bCrossing)
            {
                CrossingInstruments();
                return;
            }

            const bool bGoalMet = Run.Broken >= Challenge;
            Label(42.f, 42.f, bGoalMet ? TEXT("GOAL MET") : TEXT("TARGETS"), 15.f, Amber, false);
            Label(42.f, 76.f, FString::Printf(TEXT("%d / %d"), Run.Broken,
                  bGoalMet ? Run.TargetCount : Challenge), 22.f, White, false);
            if (Run.bMuted)
            {
                Label(W - 94.f, 44.f, TEXT("MUTED"), 14.f, White);
            }

            const float X = W - 141.f;
            const float Pulse = Run.Broken > 0 ? FMath::Clamp(1.f - Run.LastHitAge / 0.45f, 0.f, 1.f) : 0.f;
            Label(X, H - 98.f, FString::Printf(TEXT("%d PTS"), Run.Score),
                  24.f + 3.f * Pulse, FMath::Lerp(White, Amber, Pulse));
            Label(X, H - 55.f, FString::Printf(TEXT("%d CHAIN"), Run.Chain), 21.f,
                  Run.Chain >= 2 ? Amber : White);
        }
    };
}

void AStormHUD::DrawHUD()
{
    Super::DrawHUD();
    const AStormController* Run = Cast<AStormController>(PlayerOwner);
    if (!Run || !Canvas || Canvas->ClipX <= 0.f || Canvas->ClipY <= 0.f)
    {
        return;
    }

    const float Unit = FMath::Min(Canvas->ClipX / 1400.f, Canvas->ClipY / 900.f);
    const StormInstruments::FDisplay Display{*this, *Canvas, *Run, Unit, Canvas->ClipX / Unit, Canvas->ClipY / Unit};
    if (Run->bReady || Run->bSuspended || Run->bFinished)
    {
        Display.Menu();
    }
    else
    {
        Display.Gameplay();
    }
}
