#pragma once

#include "DivideRun.h"
#include <array>
#include <cmath>

namespace Divide
{
    // Replays use the same held keys as play. A heading is a world direction,
    // so scripted camera moves need not change the player's steering.
    enum class ERoute { Direct, East, West, Waterfront, Late, Glance, Circuit, Bridge };

    struct FDrive
    {
        FInput Input{};
        int Until = 0;
    };

    struct FRoute
    {
        std::array<FDrive, 32> Drives{};
        int Count = 0;

        explicit FRoute(ERoute Route)
        {
            if (Route == ERoute::Waterfront || Route == ERoute::Glance ||
                Route == ERoute::Circuit || Route == ERoute::Bridge)
            {
                // Travel at full speed between warehouses, then linger beside
                // both opposing frames. The glancing route never slows.
                if (Route == ERoute::Glance)
                {
                    Add({1, 0}, 15., true);
                    return;
                }
                for (int Row = 0; Row < 4; ++Row)
                {
                    Add({1, 0}, Row ? 2.8 : 2.2, true);
                    Add({1, 0}, 2.4, true, true);
                }
                if (Route == ERoute::Waterfront)
                {
                    Add({0, 1}, 224. / 15.);
                    Add({}, 1.);
                    return;
                }
                Travel({63, 0}, Sites[WestFeeder]);
                Add({}, 3.6);
                if (Route == ERoute::Bridge)
                {
                    // Turn onto the centerline on land and leave it after the far bank.
                    constexpr FPoint Entry{Fork.X, 58.}, Exit{Fork.X, 218.};
                    Travel(Sites[WestFeeder], Entry);
                    Travel(Entry, Exit);
                    Travel(Exit, Sites[EastFeeder]);
                }
                else Travel(Sites[WestFeeder], Sites[EastFeeder]);
                Add({}, 3.6);
                Travel(Sites[EastFeeder], Sites[FirstWing]);
            }

            else if (Route == ERoute::Direct)
            {
                Travel(Spawn, Sites[FirstWing]);
            }
            else
            {
                const bool EastFirst = Route == ERoute::East;
                const FPoint Start = Sites[EastFirst ? EastFeeder : WestFeeder];
                Travel(Spawn, Start);
                Add({}, 3.6);
                if (!EastFirst)
                {
                    if (Route == ERoute::Late) Add({}, 6.);
                    Travel(Start, Sites[EastFeeder]);
                    Add({}, 3.6);
                }
                Travel(Sites[EastFeeder], Sites[FirstWing]);
            }
            Add({}, Route == ERoute::Direct || Route == ERoute::East ? 5.4 : 10.5);
            Travel(Sites[FirstWing], Sites[FirstWing + 1]);
            Add({}, 11.);
        }

        int Length() const { return Drives[Count - 1].Until; }

        FInput At(int Elapsed) const
        {
            for (int Index = 0; Index < Count; ++Index)
                if (Elapsed < Drives[Index].Until) return Drives[Index].Input;
            return {};
        }

    private:
        void Add(FPoint Direction, double Seconds, bool Wide = false, bool Slow = false)
        {
            const int End = (Count ? Length() : 0) + static_cast<int>(std::lround(Seconds * Hz));
            Drives[Count++] = {{Direction, Wide, Slow}, End};
        }

        void Travel(FPoint From, FPoint To)
        {
            const double X = To.X - From.X;
            const double Y = To.Y - From.Y;
            const double A = std::abs(X), B = std::abs(Y);
            const double DX = std::copysign(1., X), DY = std::copysign(1., Y);
            if (A && B) Add({DX, DY}, std::min(A, B) * std::sqrt(2.) / 15.);
            if (A > B) Add({DX, 0}, (A - B) / 15.);
            if (B > A) Add({0, DY}, (B - A) / 15.);
        }
    };
}
