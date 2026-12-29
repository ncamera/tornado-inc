#pragma once

#include "DivideLayout.h"
#include <array>

namespace Divide
{
    enum class EReserve { Idle, Pending, Restored, Locked };
    enum class EDamageEvent { Strain, Roof, Collapse, Outage, Restore, Lockout, Shutters, Reward };

    // Site is the stable index in Sites. Shutters use the east feeder as their circuit ID.
    struct FDamageEvent
    {
        EDamageEvent Kind{};
        int Site = -1;
        int Points = 0;
        int Multiplier = 0;
    };

    struct FStructure
    {
        int Stage = 0; // 0 intact, 1 exposed warehouse frame, 2 destroyed
        double Stress = 0.; // Fraction of current stage capacity
        bool Loaded = false;
        int RoofTick = 0;
        int FallTick = 0;
        int NextWarning = 0;
        int Points = 0;
    };

    struct FDamage
    {
        static constexpr int TransferDuration = 19 * Hz;
        static constexpr int ShutterDuration = 26 * Hz;
        static constexpr int ChainDuration = 10 * Hz;

        std::array<FStructure, Sites.size()> Structures{};
        int Target = -1; // Nearest loaded structure or nearest one inside weak wind
        bool WestPowered = true;
        bool EastPowered = true;
        bool BridgeHazard = false;
        bool NorthHazard = false;
        EReserve Reserve = EReserve::Idle;
        int FirstFeeder = -1;
        int TransferDeadline = 0; // Absolute tick while pending
        int ShutterTicks = 0; // East-powered deployment time
        bool Latched = false;

        int Warehouses = 0;
        int Wings = 0;
        int Score = 0;
        int Chain = 0;
        int ChainTicks = 0; // Remaining time

        // At most one damage cue and one reward per site, two outages, a
        // reserve decision and a shutter cue. Consume before the next Step.
        std::array<FDamageEvent, 2 * Sites.size() + 4> Events{};
        int EventCount = 0;

        void Reset();
        // Advance once per positive fixed tick. Tick zero is the reset state.
        void Step(int Tick, FPoint Ground, double Radius, double PeakWind);
        void Credit(int Tick); // After traffic responds to this tick's damage
        bool Won() const { return Warehouses >= 6 || Wings == 2; }
        bool Powered(int Site) const;

    private:
        int ChainDeadline = 0;
        void UpdatePower(int Tick);
    };
}
