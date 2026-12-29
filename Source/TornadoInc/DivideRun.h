#pragma once

#include "DivideDamage.h"
#include "DivideTraffic.h"
#include <algorithm>
#include <cmath>

namespace Divide
{
    struct FInput
    {
        FPoint Direction{}; // Camera-relative controls rotated into world space.
        bool Wide = false;
        bool Slow = false;
    };

    struct FRun
    {
        int Tick = 0;
        int VictoryTick = 0;
        FPoint Ground = Spawn;
        FPoint Velocity{};
        double Shape = 0;
        FDamage Damage;
        FTraffic Traffic;

        void Reset();
        bool Finished() const { return Tick == DurationTicks; }
        double Radius() const { return 8.5 + 13.5 * Shape; }
        double Wind() const { return 84.0 - 33.0 * Shape; }
        double SecondsLeft() const { return (DurationTicks - Tick) * Dt; }

        // Consume transient cues immediately after each completed physics step.
        // Render, audio and camera state are never inputs to the district.
        template<typename FObserver>
        void Advance(double Seconds, const FInput& Input, bool Paused, FObserver&& AfterStep)
        {
            if (Finished() || Paused || !(Seconds > 0.) || !std::isfinite(Seconds)) return;
            PendingTicks += std::min(Seconds, SecondsLeft()) * Hz;
            const int Count = std::min(DurationTicks - Tick, static_cast<int>(PendingTicks + 1.e-9));
            PendingTicks -= Count;
            for (int Index = 0; Index < Count; ++Index)
            {
                Step(Input);
                AfterStep(static_cast<const FRun&>(*this));
            }
        }

    private:
        double PendingTicks = 0.;
        void Step(const FInput& Input);
    };
}
