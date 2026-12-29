#pragma once

#include "DivideLayout.h"
#include <array>

namespace Divide
{
    enum class ERoad { Approach, Bridge, North };
    enum class EClosure { Open, Clearing, Blocked };
    enum class ECarState { Pending, Moving, Queued, Sheltered };

    struct FCar
    {
        // The index in Cars is the permanent vehicle ID.
        ECarState State = ECarState::Pending;
        ERoad Road = ERoad::Approach;
        ERoad Preferred = ERoad::Bridge;
        // A late red signal may require the first few metres of the junction
        // for braking. This vehicle keeps its approach slot until released.
        ERoad Buffer = ERoad::Approach;
        double Distance = 0.; // Metres from the fork, negative before the line.
        double Speed = 0.; // m/s
        FPoint Position{};
        double Yaw = 0.; // Degrees from +X toward +Y.
        int CommittedTick = 0;
        bool bBraking = false;
        bool bClearance = false; // Reserved passage through a closing lane.
        bool Active() const { return State == ECarState::Moving || State == ECarState::Queued; }
        bool Headlights() const { return Active(); }
    };

    struct FTraffic
    {
        static constexpr int CarCount = 24;
        static constexpr double ApproachLength = 200.;
        std::array<FCar, CarCount> Cars{};
        EClosure Bridge = EClosure::Open;
        EClosure North = EClosure::Open;
        int LastCommitTick = 0;

        FTraffic() { Reset(); }
        void Reset();
        void Step(int Tick, bool WestPowered, bool BridgeHazard, bool NorthHazard);
        int People(ECarState State) const;
        int Sheltered() const { return People(ECarState::Sheltered); }

        // Distances use the same coordinates as FCar::Distance.
        static FPoint PointAt(ERoad Road, double Distance);
        static double EndDistance(ERoad Road);
        static double ClosureDistance(ERoad Road);
    };
}
