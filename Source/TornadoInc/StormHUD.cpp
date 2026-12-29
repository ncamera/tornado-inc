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

    FString CheckpointTitle(const TCHAR* Title)
    {
        // Match the packaged project version on both title screens and in settings.
        static const FString Version = []()
        {
            FString Value;
            GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Value, GGameIni);
            if (Value.RemoveFromStart(TEXT("0."))) return FString(TEXT("P0")) + Value;
            return Value;
        }();
        return Version.IsEmpty() ? FString(Title) : FString(Title) + TEXT("     /     ") + Version;
    }

    // Use the same font metrics as the runtime Canvas when fitting dynamic labels.
    struct FInstrumentText : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };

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
                   bool bCenter = true, bool bTitle = false, float MaxWidth = 0.f) const
        {
            const FVector2D Position(FMath::RoundToFloat(X * Scale), FMath::RoundToFloat(Y * Scale));
            // Canvas needs a runtime UFont even when using a custom Slate typeface.
            FInstrumentText Text(Position, FText::AsCultureInvariant(Value), UEngine::GetMediumFont(), Color);
            const float Magnification = Run.bLargeHUD && Size < 40.f ? 1.25f : 1.f;
            Text.SlateFontInfo = FCoreStyle::GetDefaultFontStyle(
                bTitle ? TEXT("Black") : TEXT("BoldCondensed"), FMath::Max(8.f, Size * Scale * Magnification));
            if (MaxWidth > 0.f)
            {
                const double Measured = Text.GetTextSize(1.f).X;
                if (Measured > MaxWidth * Scale) Text.Scale = FVector2D(MaxWidth * Scale / Measured);
            }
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

        void MenuFooter(float X, float Y, bool bRetry) const
        {
            FString Actions = Run.bMuted ? TEXT("M   Unmute") : TEXT("M   Mute");
            if (bRetry) Actions += TEXT("       R   Retry");
            Actions += TEXT("       Q   Quit");
            Label(X, Y, Actions, 15.f, Mist);
            Label(X, Y + 44.f, Run.bReady ?
                  (Run.bDivide ? TEXT("TAB   Wind Test      /      3   The Crossing") :
                   Run.bCrossing ? TEXT("TAB   Wind Test      /      3   The Divide") : TEXT("TAB   The Crossing      /      3   The Divide")) :
                  TEXT("TAB    Return to title"), 15.f, Amber, true, false, 548.f);
            if (Run.bReady || Run.bSuspended)
            {
                Label(X, Y + 88.f, TEXT("C    Comfort & audio"), 16.f, White);
            }
        }

        void ComfortMenu(float X, float Y) const
        {
            const TCHAR* Names[] = {TEXT("Reduced motion"), TEXT("Event captions"), TEXT("High contrast"),
                TEXT("Larger HUD"), TEXT("Wind"), TEXT("Destruction"), TEXT("Rewards")};
            const bool Enabled[] = {Run.bReducedMotion, Run.bCaptions, Run.bHighContrast, Run.bLargeHUD};
            const int32 Levels[] = {Run.WindLevel, Run.DamageLevel, Run.RewardLevel};
            const float Left = X - 284.f;
            Label(X, Y - 359.f, CheckpointTitle(Run.bSuspended ? TEXT("PAUSED") : TEXT("TORNADO INC")), 16.f, Amber);
            Label(X, Y - 300.f, TEXT("COMFORT & AUDIO"), 41.f, White, true, true, 568.f);
            Label(Left, Y - 235.f, TEXT("DISPLAY"), 14.f, Amber, false);
            Label(Left, Y + 50.f, Run.bMuted ? TEXT("VOLUME     /     MUTED") : TEXT("VOLUME"), 14.f, Amber, false);
            for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Names)); ++I)
            {
                const float Center = Y - 188.f + I * 58.f + (I >= 4 ? 54.f : 0.f);
                const bool bSelected = Run.ComfortRow == I;
                const FLinearColor Foreground = bSelected ? Ink : White;
                Rect(Left, Center - 26.f, 568.f, 52.f, bSelected ? Amber : White.CopyWithNewOpacity(.07f));
                if (bSelected)
                {
                    Line(Left + 14.f, Center - 7.f, Left + 21.f, Center, 3.f, Ink);
                    Line(Left + 14.f, Center + 7.f, Left + 21.f, Center, 3.f, Ink);
                }
                Label(Left + 36.f, Center, Names[I], 18.f, Foreground, false);
                if (I < 4)
                {
                    Label(X + 226.f, Center, Enabled[I] ? TEXT("ON") : TEXT("OFF"), 16.f, Foreground);
                }
                else
                {
                    const int32 Value = FMath::Clamp(Levels[I - 4], 0, 10);
                    for (int32 J = 0; J < 10; ++J)
                    {
                        Rect(X + 5.f + J * 17.f, Center - 7.f, 13.f, 14.f,
                            J < Value ? (bSelected ? Ink : Amber) : Foreground.CopyWithNewOpacity(.23f));
                    }
                    Label(X + 226.f, Center, FString::Printf(TEXT("%d%%"), Value * 10), 16.f, Foreground);
                }
            }
            Label(X, Y + 282.f, TEXT("Up / Down   Select      Left / Right   Adjust"), 16.f, Mist);
            Label(X, Y + 326.f, TEXT("Enter   Cycle      Esc / C   Back"), 16.f, White);
            Label(X, Y + 375.f, TEXT("Changes save automatically."), 15.f, Amber);
        }

        FString ShutterStatus() const
        {
            const auto& D = Run.District().Damage;
            return D.Latched ? FString(TEXT("Shutters locked")) :
                FString::Printf(TEXT("Shutters %s     %.1f s"), D.EastPowered ? TEXT("closing") : TEXT("stalled"),
                    (D.ShutterDuration - D.ShutterTicks) * Divide::Dt);
        }

        void RiverMenu(float X, float Y) const
        {
            const auto& District = Run.District();
            const auto& D = District.Damage;
            Label(X, Y - 331.f, CheckpointTitle(TEXT("TORNADO INC")), 16.f, Amber);
            Label(X, Y - 260.f, Run.bReady ? TEXT("THE DIVIDE") : Run.bSuspended ? TEXT("PAUSED") :
                D.Won() ? TEXT("GOAL MET") : TEXT("TIME UP"), 49.f, White, true, true, 542.f);
            if (!Run.bReady)
            {
                Label(X, Y - 190.f, FString::Printf(TEXT("%d PTS     /     %d WAREHOUSES     /     %d WINGS"),
                    D.Score, D.Warehouses, D.Wings), 17.f, White, true, false, 515.f);
                Label(X, Y - 149.f, FString::Printf(TEXT("%d of 72 sheltered     /     %s"),
                    Run.Sheltered, *ShutterStatus()), 16.f, Mist, true, false, 510.f);
            }
            else
            {
                Label(X, Y - 190.f, TEXT("Topple 6 warehouses or both yard wings."), 19.f, White, true, false, 522.f);
                Label(X, Y - 149.f, TEXT("Three minutes. Two banks. One reserve."), 16.f, Mist, true, false, 510.f);
            }
            Rect(X - 250.f, Y - 109.f, 500.f, 1.f, Mist.CopyWithNewOpacity(.35f));
            Label(X, Y - 70.f, Run.bFinished && !D.Won() ? TEXT("TRY A DIFFERENT APPROACH") :
                TEXT("THE TRANSFER WINDOW"), 16.f, Amber);
            Label(X, Y - 26.f, TEXT("Sweep slowly down the warehouse street."), 17.f, White, true, false, 518.f);
            Label(X, Y + 11.f, TEXT("Focus on the east feeder to stall the shutters."), 17.f, White, true, false, 538.f);
            Label(X, Y + 48.f, TEXT("Break both feeders within 19 s to keep power off."), 17.f, White, true, false, 554.f);
            Label(X, Y + 108.f, TEXT("WASD   Move     /     F   Width     /     SHIFT   Slow"), 15.f, Mist, true, false, 512.f);
            Label(X, Y + 147.f, Run.bHighDetail ? TEXT("Wheel   Zoom     /     G   Detail HIGH") :
                TEXT("Wheel   Zoom     /     G   Detail LOW"), 15.f, Mist, true, false, 512.f);
            Rect(X - 225.f, Y + 188.f, 450.f, 60.f, Amber);
            Label(X, Y + 218.f, Run.bReady ? TEXT("ENTER   START RUN") :
                Run.bSuspended ? TEXT("ESC   RESUME") : TEXT("R   RETRY"), 16.f, Ink, true, true);
            MenuFooter(X, Y + 283.f, Run.bSuspended);
        }

        void CrossingMenu(float X, float Y) const
        {
            const bool bChoice = Run.bFinished && !Run.bSecondVisit;
            const bool bWon = CrossingWon();
            Label(X, Y - 304.f, Run.bReady ? CheckpointTitle(TEXT("THE CROSSING")) :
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
                    Label(X, Y - 124.f, bWon ? FString::Printf(TEXT("%d sheltered    /    %d aboard    /    %d on foot"),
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
            MenuFooter(X, Y + 283.f, Run.bSuspended || bChoice);
        }

        void Menu() const
        {
            // Keep the funnel visible on the left and darken just the controls side.
            const float X = W * 0.74f;
            const float Y = H * 0.5f;
            const float Edge = X - 332.f;
            const float Opacity = Run.bHighContrast ? 1.f : Run.bComfortOpen ? .92f : .84f;
            const float Fade = 520.f;
            constexpr int32 Bands = 80;
            for (int32 I = 0; I < Bands; ++I)
            {
                const float T = static_cast<float>(I) / Bands;
                Rect(Edge - Fade + T * Fade, 0.f, Fade / Bands, H,
                     Ink.CopyWithNewOpacity(Opacity * FMath::SmoothStep(0.f, 1.f, T)));
            }
            Rect(Edge, 0.f, W - Edge, H, Ink.CopyWithNewOpacity(Opacity));
            if (Run.bSuspended) Captions(W * .25f, H - 137.f);
            if (Run.bComfortOpen)
            {
                ComfortMenu(X, Y);
                return;
            }
            if (Run.bDivide)
            {
                RiverMenu(X, Y);
                return;
            }
            if (Run.bCrossing)
            {
                CrossingMenu(X, Y);
                return;
            }
            Label(X, Y - 240.f, CheckpointTitle(TEXT("WIND TEST")), 16.f, Amber);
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
            MenuFooter(X, Y + 246.f, Run.bSuspended);
        }

        void Timer() const
        {
            const float X = W * 0.5f - (Run.bLargeHUD ? 89.f : 71.f);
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
            const float Wind = FMath::Clamp(Run.WindKph / (Run.bCrossing || Run.bDivide ? 340.f : 300.f), 0.f, 1.f);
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

        bool ShowsCaptions() const
        {
            return Run.bCaptions && (!Run.CaptionLine.IsEmpty() || !Run.RewardLine.IsEmpty());
        }

        void Captions(float X, float Y) const
        {
            if (!ShowsCaptions()) return;
            const auto Row = [&](const FString& Value, FLinearColor Tint)
            {
                if (Value.IsEmpty()) return;
                Rect(X - 238.f, Y - 21.f, 476.f, 42.f, Ink.CopyWithNewOpacity(Run.bHighContrast ? 1.f : .88f));
                Rect(X - 238.f, Y - 21.f, 4.f, 42.f, Tint);
                Label(X, Y, Value, 17.f, Tint, true, false, 448.f);
                Y += 44.f;
            };
            Row(Run.CaptionLine, White);
            Row(Run.RewardLine, Amber);
        }

        void SupportMarker() const
        {
            if (Run.ElevatorStage >= 3) return;
            const FVector Delta = Run.SupportTarget - Run.GetStormGround();
            const int32 Metres = FMath::RoundToInt(Delta.Size2D() / 100.);
            FVector2D Pixel;
            const bool bProjected = Run.ProjectWorldLocationToScreen(Run.SupportTarget, Pixel, true);
            const FVector2D Point = bProjected ? Pixel / Scale : FVector2D::ZeroVector;
            // Project on the structure when the arrow fits. Reserve a clear lane
            // below the captions for targets above or behind the camera.
            const float Top = ShowsCaptions() ? 241.f : 192.f;
            const float HalfWidth = Run.bLargeHUD ? 117.f : 94.f;
            const bool bVisible = bProjected && Point.X >= HalfWidth + 16.f && Point.X <= W - HalfWidth - 16.f &&
                Point.Y >= Top + 45.f && Point.Y <= H - 211.f;
            float X, Y, DX, DY;
            if (bVisible)
            {
                X = static_cast<float>(Point.X);
                // Keep the far marker on its bearing but clear of the lifting roof.
                const float Far = FMath::SmoothStep(10500.f, 15500.f, float(Delta.Size2D()));
                Y = FMath::Lerp(static_cast<float>(Point.Y) - 45.f, Top, Far);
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
                const float Margin = DY < 0.f ? Top : 243.f;
                const float Length = FMath::Min((W * 0.5f - HalfWidth - 27.f) / FMath::Max(0.001f, FMath::Abs(DX)),
                    (H * 0.5f - Margin) / FMath::Max(0.001f, FMath::Abs(DY)));
                X = W * 0.5f + DX * Length;
                Y = H * 0.5f + DY * Length;
            }
            Rect(X - HalfWidth, Y - 19.f, 2.f * HalfWidth, 38.f, Ink.CopyWithNewOpacity(Run.bHighContrast ? 1.f : .84f));
            Label(X, Y, FString::Printf(TEXT("SUPPORT %d    %d m"), Run.ElevatorStage + 1, Metres),
                  14.f, White, true, false, 2.f * HalfWidth - 12.f);
            const float Distance = 12.f + 1.f / FMath::Max(FMath::Abs(DX) / (HalfWidth + 2.f), FMath::Abs(DY) / 21.f);
            const float TipX = X + DX * Distance;
            const float TipY = Y + DY * Distance;
            for (const float Side : {-9.f, 9.f})
            {
                Line(TipX, TipY, TipX - 9.f * DX - Side * DY, TipY - 9.f * DY + Side * DX, 4.f, Amber);
            }
        }

        bool TripComplete() const
        {
            return Run.RouteGuide.bAtTerminus && Run.Sheltered == StormRoad::Population;
        }

        void AerialRoute() const
        {
            if (Run.GuideOpacity <= 0.f || TripComplete()) return;
            const auto& Guide = Run.RouteGuide;
            const float Fade = Run.GuideOpacity;
            const auto Project = [&](const FVector& World, FVector2D& Point)
            {
                FVector2D Pixel;
                if (!Run.ProjectWorldLocationToScreen(World, Pixel, true)) return false;
                Point = Pixel / Scale;
                return Point.X > 26.f && Point.X < W - 26.f && Point.Y > 185.f && Point.Y < H - 168.f;
            };
            const auto Stroke = [&](const FVector2D& A, const FVector2D& B, float Weight, FLinearColor Color)
            {
                Line(A.X, A.Y, B.X, B.Y, Weight + 3.f, Ink.CopyWithNewOpacity(.85f * Fade));
                Line(A.X, A.Y, B.X, B.Y, Weight, Color.CopyWithNewOpacity(Fade));
            };
            FVector2D A, B;
            // Finish the outline before the center stroke. Otherwise each new
            // segment punches a small dark gap into the committed route.
            TArray<TPair<FVector2D, FVector2D>, TInlineAllocator<96>> Lines;
            bool bPrevious = false;
            for (const FVector& Station : Guide.Path)
            {
                const bool bOnScreen = Project(Station, B);
                if (bPrevious && bOnScreen) Lines.Emplace(A, Guide.IsPreview() ? A + (B - A) * .52 : B);
                if (bOnScreen) A = B;
                bPrevious = bOnScreen;
            }
            const float Weight = Run.bHighContrast ? 3.f : 2.f;
            for (const auto& Segment : Lines)
                Line(Segment.Key.X, Segment.Key.Y, Segment.Value.X, Segment.Value.Y,
                    Weight + 3.f, Ink.CopyWithNewOpacity(.85f * Fade));
            for (const auto& Segment : Lines)
                Line(Segment.Key.X, Segment.Key.Y, Segment.Value.X, Segment.Value.Y,
                    Weight, (Guide.IsPreview() ? Mist : Amber).CopyWithNewOpacity(Fade));
            if (Guide.Barrier.X > 0. && Project(Guide.Barrier, A))
            {
                Stroke(A - FVector2D(9, 9), A + FVector2D(9, 9), 4.f, Amber);
                Stroke(A - FVector2D(9, -9), A + FVector2D(9, -9), 4.f, Amber);
            }
            if (Project(Guide.Coach, A))
            {
                // Leave the roof insignia visible between the four corner brackets.
                const double R = FMath::Lerp(33., 19., double(Fade));
                for (double X : {-1., 1.})
                    for (double Y : {-1., 1.})
                    {
                        const FVector2D Corner = A + FVector2D(R * X, R * Y);
                        Stroke(Corner, Corner - FVector2D(8. * X, 0.), 2.5f, White);
                        Stroke(Corner, Corner - FVector2D(0., 8. * Y), 2.5f, White);
                    }
            }
        }

        void EvacuationPanel() const
        {
            const float X = W - 233.f;
            const auto& Guide = Run.RouteGuide;
            const bool bClosed = Guide.Lane == EStormLane::Closed || Guide.Lane == EStormLane::Blocked;
            const bool bTurn = Guide.Lane == EStormLane::Bypass;
            Label(X, 36.f, Run.bMuted ? TEXT("EVACUATION    /    MUTED") : TEXT("EVACUATION"), 15.f, Amber);
            Label(X, 68.f, FString::Printf(TEXT("%d on foot    %d aboard    %d sheltered"),
                  Run.Waiting, Run.Passengers, Run.Sheltered), 16.f, White, true, false, 395.f);
            Label(X, 99.f, Run.BusStatus, 15.f, White, true, false, 390.f);
            if (TripComplete()) return;

            const float Left = X - 185.f;
            const FLinearColor Tint = bClosed || bTurn ? Amber : Mist;
            const float Y = 134.f;
            if (bClosed)
            {
                Line(Left + 5, Y - 8, Left + 21, Y + 8, 4, Tint);
                Line(Left + 5, Y + 8, Left + 21, Y - 8, 4, Tint);
            }
            else
            {
                if (bTurn)
                {
                    Line(Left, Y - 6, Left + 9, Y - 6, 3, Tint);
                    Line(Left + 9, Y - 6, Left + 9, Y + 5, 3, Tint);
                }
                const float End = bTurn ? Y + 5 : Y;
                Line(Left + (bTurn ? 9 : 0), End, Left + 29, End, 3, Tint);
                for (float D : {-6.f, 6.f}) Line(Left + 22, End + D, Left + 29, End, 3, Tint);
            }
            Label(X + 19.f, Y, Guide.Label(), 15.f, Tint, true, false, 327.f);
        }

        void CrossingInstruments() const
        {
            SupportMarker();
            const bool bWon = CrossingWon();
            Label(42.f, 38.f, bWon ? TEXT("GOAL MET    /    KEEP SCORING") :
                  TEXT("DESTROY SHOPS OR THE ELEVATOR"), 15.f, Amber, false, false, 387.f);
            Label(42.f, 76.f, FString::Printf(TEXT("%d/3 shops      %d/3 supports"), Run.Shops,
                  Run.ElevatorStage), 19.f, White, false, false, 387.f);
            if (Run.bSecondVisit)
            {
                Label(42.f, 111.f, Defense() + TEXT("   /   ") + Upgrade(), 14.f, White, false, false, 387.f);
            }

            EvacuationPanel();

            const float Mid = W * 0.5f;
            const float Shape = FMath::Clamp(Run.Shape, 0.f, 1.f);
            const TCHAR* Stance = Run.bWide ? (Shape < 0.99f ? TEXT("WIDENING") : TEXT("WIDE")) :
                (Shape > 0.01f ? TEXT("FOCUSING") : TEXT("FOCUSED"));
            Label(Mid, H - 48.f, FString::Printf(TEXT("F    %s        /        SHIFT    %s"),
                Stance, Run.bSlow ? TEXT("SLOW ON") : TEXT("SLOW")), 16.f, Amber);
            if (Run.ActiveRegion != INDEX_NONE)
            {
                // The eave runs west to east. Keep that order fixed even when the camera turns.
                constexpr const TCHAR* Ends[] = {TEXT("WEST"), TEXT("CENTER"), TEXT("EAST")};
                for (int32 I = 0; I < FStormRoofLoad::Regions; ++I)
                {
                    const float X = Mid + 140.f * (I - 1);
                    const bool bActive = I == Run.ActiveRegion;
                    const float Fraction = Run.RoofDisplay.Load[I];
                    const float Height = bActive ? 9.f : 5.f;
                    const FLinearColor Tint = bActive ? Amber : Mist;
                    const FString Name = bActive ? Run.StressLabel : FString(Ends[I]);
                    Label(X, H - 113.f, Name, 14.f, Tint, true, false, 132.f);
                    Rect(X - 62.f, H - 84.f - Height * .5f, 124.f, Height, White.CopyWithNewOpacity(.28f));
                    Rect(X - 62.f, H - 84.f - Height * .5f, 124.f * Fraction, Height, Tint);
                }
            }
            else if (!Run.StressLabel.IsEmpty())
            {
                const float Progress = FMath::Clamp(Run.Stress, 0.f, 1.f);
                Rect(Mid - 164.f, H - 87.f, 328.f, 6.f, Ink);
                Rect(Mid - 164.f, H - 87.f, 328.f * Progress, 6.f, Amber);
                Label(Mid, H - 113.f, FString::Printf(TEXT("%s    %d%%"), *Run.StressLabel,
                      FMath::FloorToInt(Progress * 100.f)), 16.f, White);
            }
            else if (Run.TimeLeft > 165.f)
            {
                Label(Mid, H - 93.f, TEXT("Sweep the shop fronts or focus on the marked support."), 15.f, White,
                      true, false, 595.f);
            }
            const float ScoreX = W - 162.f;
            const float Pulse = Run.bReducedMotion ? 0.f : FMath::Clamp(1.f - Run.LastHitAge / 0.45f, 0.f, 1.f);
            Label(ScoreX, H - 93.f, FString::Printf(TEXT("%d PTS"), Run.Score),
                  24.f + 3.f * Pulse, FMath::Lerp(White, Amber, Pulse), true, false, 268.f);
            if (Run.ChainLeft > 0.f && Run.Chain > 0)
            {
                Label(ScoreX, H - 48.f, FString::Printf(TEXT("x%d CHAIN    %.1f s"), Run.Chain,
                      FMath::Max(0.1f, Run.ChainLeft)), 18.f, Amber, true, false, 268.f);
            }
            else
            {
                Label(ScoreX, H - 48.f, TEXT("CHAIN READY"), 15.f, Mist);
            }
        }

        void RiverInstruments() const
        {
            const auto& World = Run.District();
            const auto& D = World.Damage;
            const float Mid = W * .5f;
            const float Right = W - 229.f;
            if (!Run.bHighContrast)
            {
                // Soften bright facades behind the indicators without hiding the road.
                for (int I = 0; I < 32; ++I)
                {
                    const float T = float(I) / 32.f;
                    const auto Shade = Ink.CopyWithNewOpacity(.77f * (1.f - FMath::SmoothStep(.25f, 1.f, T)));
                    Rect(0, I * 7.f, W, 7.2f, Shade);
                    Rect(0, H - (I + 1) * 6.f, W, 6.2f, Shade);
                }
            }
            if (Run.bHighContrast)
            {
                Rect(18, 12, 410, 120, Ink);
                Rect(W - 438, 12, 420, 146, Ink);
                Rect(Mid - 120, 12, 240, 70, Ink);
                Rect(18, H - 198, 290, 180, Ink);
                Rect(W - 323, H - 143, 304, 125, Ink);
                Rect(Mid - 275, H - 141, 550, 125, Ink);
            }
            Timer();
            Captions(Mid, 112.f);
            WindGauge();
            Label(37, 39, D.Won() ? TEXT("GOAL MET    /    KEEP SCORING") :
                TEXT("WAREHOUSES  OR  BOTH YARD WINGS"), 15, Amber, false, false, 379);
            Label(37, 76, D.Warehouses >= 6 ?
                  FString::Printf(TEXT("%d warehouses down     %d/2 wings"), D.Warehouses, D.Wings) :
                  FString::Printf(TEXT("%d/6 warehouses     %d/2 wings"), D.Warehouses, D.Wings),
                19, White, false, false, 379);
            Label(37, 111, FString::Printf(TEXT("%d safe    %d moving    %d waiting"), Run.Sheltered, Run.Passengers,
                Run.Waiting), 14, Mist, false, false, 379);
            Label(Right, 35, FString::Printf(TEXT("WEST %s     /     EAST %s"),
                D.WestPowered ? TEXT("ON") : TEXT("OFF"), D.EastPowered ? TEXT("ON") : TEXT("OFF")), 16, Amber);
            const FString Supply = D.Reserve == Divide::EReserve::Pending
                ? FString::Printf(TEXT("Transfer in %.1f s"), (D.TransferDeadline - World.Tick) * Divide::Dt)
                : D.Reserve == Divide::EReserve::Locked ? TEXT("Reserve lost") :
                  D.Reserve == Divide::EReserve::Restored ? TEXT("Reserve online") : TEXT("Reserve ready");
            Label(Right, 71, Supply, 17, White, true, false, 387);
            Label(Right, 104, ShutterStatus(), 16, Mist, true, false, 387);
            Label(Right, 137, D.BridgeHazard && D.NorthHazard ? TEXT("BOTH EXITS CLOSED") :
                D.BridgeHazard ? TEXT("BRIDGE CLOSED") : D.NorthHazard ? TEXT("NORTH ROAD CLOSED") :
                TEXT("BOTH EXITS OPEN"), 14, White, true, false, 389);
            if (Run.CameraZoom() > .52f)
            {
                for (int Site : {Divide::WestFeeder, Divide::EastFeeder, Divide::FirstWing, Divide::FirstWing + 1})
                {
                    if (D.Structures[Site].Stage == 2) continue;
                    FVector2D Spot;
                    if (!Run.ProjectWorldLocationToScreen(DivideView::Contact(Divide::Sites[Site]) + FVector(0, 0, 1740), Spot, true))
                        continue;
                    Spot /= Scale;
                    if (Spot.X < 70 || Spot.X > W - 70 || Spot.Y < 200 || Spot.Y > H - 178) continue;
                    const bool bPower = Site < Divide::FirstWing;
                    const float X = float(Spot.X), Y = float(Spot.Y);
                    Rect(X - 36, Y - 14, 72, 28, Ink.CopyWithNewOpacity(.84f));
                    Label(X, Y, bPower ? (Site == Divide::WestFeeder ? TEXT("W PWR") : TEXT("E PWR")) :
                        (Site == Divide::FirstWing ? TEXT("A") : TEXT("B")), 12, bPower ? Amber : White, true, false, 66);
                }
            }
            if (!Run.StressLabel.IsEmpty())
            {
                Label(Mid, H - 107, FString::Printf(TEXT("%s    %d%%"), *Run.StressLabel, FMath::FloorToInt(100.f * Run.Stress)),
                    16, White, true, false, 492);
                Rect(Mid - 177, H - 83, 354, 6, Ink);
                Rect(Mid - 177, H - 83, Run.Stress * 354, 6, Amber);
            }
            else if (Run.TimeLeft > 165.f)
                Label(Mid, H - 98, TEXT("Sweep the waterfront or focus on E PWR."), 16, White, true, false, 510);
            Label(Mid, H - 45, FString::Printf(TEXT("F  %s     /     SHIFT  %s     /     G  %s%s"),
                Run.bWide ? TEXT("WIDE") : TEXT("FOCUSED"), Run.bSlow ? TEXT("ON") : TEXT("SLOW"),
                Run.bHighDetail ? TEXT("HIGH") : TEXT("LOW"), Run.bMuted ? TEXT("     MUTE") : TEXT("")),
                15, Amber, true, false, 510);
            const float Pulse = Run.bReducedMotion ? 0.f : FMath::Clamp(1.f - Run.LastHitAge / .45f, 0.f, 1.f);
            Label(W - 168, H - 94, FString::Printf(TEXT("%d PTS"), D.Score), 25.f + 3 * Pulse,
                FMath::Lerp(White, Amber, Pulse), true, false, 268.f);
            Label(W - 168, H - 48, D.Chain > 0 ? FString::Printf(TEXT("x%d CHAIN   %.1f s"), D.Chain, Run.ChainLeft)
                : FString(TEXT("CHAIN READY")), 17, D.Chain > 0 ? Amber : Mist, true, false, 268);
        }

        void InstrumentShading() const
        {
            const float Mid = W * .5f;
            const float Opacity = Run.bHighContrast ? 1.f : .56f;
            const auto Panel = [&](float X, float Y, float Width, float Height)
            {
                Rect(X, Y, Width, Height, Ink.CopyWithNewOpacity(Opacity));
            };
            Panel(22.f, 12.f, Run.bCrossing ? 425.f : 186.f, Run.bSecondVisit ? 122.f : 91.f);
            if (Run.bCrossing) Panel(W - 445.f, 12.f, 424.f, TripComplete() ? 108.f : 145.f);
            else if (Run.bMuted) Panel(W - 162.f, 19.f, 136.f, 50.f);
            if (!Run.bHighContrast) return;
            Panel(Mid - 124.f, 8.f, 248.f, 78.f);
            Panel(19.f, H - 194.f, 276.f, 176.f);
            Panel(W - 306.f, H - 139.f, 290.f, 121.f);
            if (Run.bCrossing)
            {
                const float Width = Run.StressLabel.IsEmpty() && Run.TimeLeft > 165.f ? 630.f : 430.f;
                Panel(Mid - Width * .5f, H - 139.f, Width, 121.f);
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
            if (Run.bDivide) { RiverInstruments(); return; }
            if (Run.bCrossing) AerialRoute();
            InstrumentShading();
            Timer();
            Captions(W * .5f, 114.f);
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

            const float X = W - 162.f;
            const float Pulse = !Run.bReducedMotion && Run.Broken > 0 ?
                FMath::Clamp(1.f - Run.LastHitAge / 0.45f, 0.f, 1.f) : 0.f;
            Label(X, H - 98.f, FString::Printf(TEXT("%d PTS"), Run.Score),
                  24.f + 3.f * Pulse, FMath::Lerp(White, Amber, Pulse), true, false, 268.f);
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
