#include "DivideDamage.h"

#include <algorithm>

namespace Divide
{
    namespace
    {
        constexpr int SiteCount = static_cast<int>(Sites.size());

        constexpr double Pressure(double Wind)
        {
            return .6125 * Wind * Wind;
        }

        // Match The Crossing's capped roof and frame loads. Reinforced
        // targets instead take three, five or ten seconds at the core.
        double LoadRate(int Site, int Stage, double Wind, bool Latched)
        {
            if (Site < WestFeeder)
            {
                const double Excess = Pressure(Wind) - Pressure(26.);
                return std::clamp(Excess, 0., 510.) / (Stage == 0 ? 420. : 590.);
            }
            const double Hold = Site < FirstWing ? 3. : Latched ? 10. : 5.;
            const double Excess = Pressure(Wind) - Pressure(61.);
            constexpr double Maximum = Pressure(84.) - Pressure(61.);
            return std::clamp(Excess / Maximum, 0., 1.) / Hold;
        }
    }

    void FDamage::Reset()
    {
        *this = FDamage{};
    }

    bool FDamage::Powered(int Site) const
    {
        if (Site < 0 || Site >= SiteCount || Structures[Site].Stage == 2) return false;
        return Site < EastFeeder ? WestPowered : EastPowered;
    }

    void FDamage::Step(int Tick, FPoint Ground, double Radius, double PeakWind)
    {
        if (Tick <= 0) return;
        EventCount = 0;
        Target = -1;
        double Nearest = Radius;
        for (int Id = 0; Id < SiteCount; ++Id)
        {
            auto& Building = Structures[Id];
            if (Building.Stage == 2) continue;
            const double Range = Distance(Sites[Id], Ground);
            const double Ratio = Range < Radius ? Range / Radius : 1.;
            const double Wind = PeakWind * (1. - Ratio * Ratio);
            const double Rate = LoadRate(Id, Building.Stage, Wind, Latched);
            Building.Loaded = Rate > 0.;
            Building.Stress = std::clamp(Building.Stress + Dt * (Building.Loaded ? Rate : -.22), 0., 1.);

            // Remove roundoff at exact fixed-step deadlines, e.g. 360
            // increments of 1/360 when holding a centered feeder.
            if (Building.Stress >= 1. - 1.e-12)
            {
                Building.NextWarning = 0;
                Building.Stress = 0.;
                if (Id < WestFeeder && Building.Stage == 0)
                {
                    Building.Stage = 1;
                    Building.RoofTick = Tick;
                    Events[EventCount++] = {EDamageEvent::Roof, Id};
                }
                else
                {
                    Building.Stage = 2;
                    Building.FallTick = Tick;
                    Building.Loaded = false;
                    Events[EventCount++] = {EDamageEvent::Collapse, Id};
                    continue;
                }
            }
            else if (Building.Loaded && Building.Stress >= .45 && Tick >= Building.NextWarning)
            {
                Events[EventCount++] = {EDamageEvent::Strain, Id};
                Building.NextWarning = Tick + 34; // Approximately 280 ms
            }

            if (Range >= Radius) continue;
            if (Target < 0 || (Structures[Target].Loaded != Building.Loaded ? Building.Loaded : Range < Nearest))
            {
                Target = Id;
                Nearest = Range;
            }
        }
        NorthHazard = Structures[NorthBlocker].Stage == 2;
        BridgeHazard = Structures[WestFeeder].Stage == 2;
        UpdatePower(Tick);
    }

    void FDamage::UpdatePower(int Tick)
    {
        // Resolve all failures before the transfer deadline. Even a second
        // feeder struck on the final tick prevents the reserve from closing.
        for (int Id : {WestFeeder, EastFeeder})
        {
            if (Structures[Id].FallTick != Tick) continue;
            if (Id == WestFeeder) WestPowered = false;
            else EastPowered = false;
            Events[EventCount++] = {EDamageEvent::Outage, Id};
            if (Reserve == EReserve::Idle)
            {
                FirstFeeder = Id;
                TransferDeadline = Tick + TransferDuration;
                Reserve = EReserve::Pending;
            }
            else if (Reserve == EReserve::Pending)
            {
                Reserve = EReserve::Locked;
                TransferDeadline = 0;
                Events[EventCount++] = {EDamageEvent::Lockout, Id};
            }
        }
        if (Reserve == EReserve::Pending && Tick >= TransferDeadline)
        {
            if (FirstFeeder == WestFeeder) WestPowered = true;
            else EastPowered = true;
            Reserve = EReserve::Restored;
            TransferDeadline = 0;
            Events[EventCount++] = {EDamageEvent::Restore, FirstFeeder};
        }
        if (EastPowered && !Latched && ++ShutterTicks == ShutterDuration)
        {
            Latched = true;
            Events[EventCount++] = {EDamageEvent::Shutters, EastFeeder};
        }
    }

    void FDamage::Credit(int Tick)
    {
        if (Tick <= 0) return;
        // Stable site order also orders simultaneous warehouse collapses.
        for (int Id = 0; Id < SiteCount; ++Id)
        {
            auto& Building = Structures[Id];
            if (Building.FallTick != Tick || Building.Points != 0) continue;
            if (Id < WestFeeder) ++Warehouses;
            if (Id >= FirstWing) ++Wings;
            const int Base = Id < WestFeeder ? 1000 : Id < FirstWing ? 1500 : 4000;
            Chain = Tick <= ChainDeadline ? std::clamp(Chain + 1, 1, 3) : 1;
            ChainDeadline = Tick + ChainDuration;
            Building.Points = Base * Chain;
            Score += Building.Points;
            Events[EventCount++] = {EDamageEvent::Reward, Id, Building.Points, Chain};
        }
        // The deadline itself is eligible. Expire after considering that tick.
        ChainTicks = std::clamp(ChainDeadline - Tick, 0, ChainDuration);
        if (ChainTicks == 0) Chain = 0;
    }
}
