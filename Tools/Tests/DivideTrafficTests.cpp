#include "DivideTraffic.h"

#include <cmath>
#include <cstdio>

namespace
{
    using namespace Divide;
    constexpr double Epsilon = 1.e-6;
    static_assert(FTraffic::CarCount == 24 && Hz == 120);

    struct FProbe
    {
        const char* Name;
        int Tick = 0;
        bool Failed = false;

        void Check(bool Valid, const char* Condition, int Id = -1)
        {
            if (Valid || Failed) return;
            std::printf("Traffic FAIL %s tick=%d car=%d %s\n", Name, Tick, Id, Condition);
            Failed = true;
        }

        void Observe(const FTraffic& Before, const FTraffic& Now)
        {
            int Pending = 0, Moving = 0, Queued = 0, Safe = 0;
            for (int I = 0; I < FTraffic::CarCount; ++I)
            {
                const FCar& A = Before.Cars[I];
                const FCar& B = Now.Cars[I];
                Pending += B.State == ECarState::Pending;
                Moving += B.State == ECarState::Moving;
                Queued += B.State == ECarState::Queued;
                Safe += B.State == ECarState::Sheltered;
                Check(B.Preferred == A.Preferred && (!A.CommittedTick ||
                    (A.Road == B.Road && A.CommittedTick == B.CommittedTick)), "changed commitment", I);
                Check(B.Headlights() == B.Active(), "headlight state", I);
                Check(A.State != ECarState::Sheltered || B.State == ECarState::Sheltered, "left shelter", I);
                if (A.Active())
                {
                    const double Advance = B.Distance - A.Distance;
                    Check(B.State != ECarState::Pending && Advance >= -Epsilon && Advance <= 10. * Dt + Epsilon,
                        "reversal or distance jump", I);
                    Check(Distance(B.Position, A.Position) <= Advance + Epsilon, "position jump", I);
                    if (A.State == ECarState::Queued && B.State == ECarState::Queued)
                        Check(B.Speed == 0. && Advance < Epsilon, "queue drift", I);
                    if (A.Speed >= 9.99 && B.Speed >= 9.99)
                        Check(Advance >= 9.99 * Dt - Epsilon &&
                            Distance(B.Position, A.Position) > 9. * Dt, "cruise without physical motion", I);
                    if (B.State == ECarState::Sheltered)
                        Check(B.Road != ERoad::Approach && Distance(B.Position,
                            B.Road == ERoad::North ? NorthEnd : BridgeEnd) < .1, "premature shelter", I);
                }
                if (!B.Active()) continue;
                Check(std::isfinite(B.Yaw) && B.Speed >= 0. && B.Speed <= 10. + Epsilon, "speed or heading", I);
                if (B.Road != ERoad::Approach)
                {
                    const bool Bridge = B.Road == ERoad::Bridge;
                    const EClosure Closure = Bridge ? Now.Bridge : Now.North;
                    if (Closure == EClosure::Blocked)
                    {
                        // Reject a car footprint inside the six-metre obstacle.
                        const double Center = Bridge ? 21. : std::hypot(18., 10.);
                        Check(std::abs(B.Distance - Center) >= 5. - Epsilon, "car inside debris", I);
                    }
                    if (B.Distance < 12.) Check(B.Speed <= 6. + Epsilon, "turn speed", I);
                }
                for (int J = 0; J < I; ++J)
                {
                    const FCar& Lead = Now.Cars[J];
                    if (!Lead.Active()) continue;
                    Check(Distance(B.Position, Lead.Position) >= 4. - Epsilon, "physical overlap", I);
                    if (Lead.Road == B.Road)
                        Check(Lead.Distance - B.Distance >= 6. - Epsilon, "lane headway", I);
                }
            }
            Check(Pending + Moving + Queued + Safe == 24 && Now.People(ECarState::Pending) == 3 * Pending &&
                Now.People(ECarState::Moving) == 3 * Moving && Now.People(ECarState::Queued) == 3 * Queued &&
                Now.Sheltered() == 3 * Safe, "resident accounting");
        }
    };

    enum class EScenario { Open, Blackout, Restored, BridgeClosed, NorthClosed, BothClosed, Late, Emergency, SignalLoss };

    int Drive(const char* Name, EScenario Scenario, FTraffic& Traffic)
    {
        FProbe Probe{Name};
        Traffic.Reset();
        Probe.Check(Traffic.People(ECarState::Pending) == 72 && !Traffic.LastCommitTick &&
            Traffic.North == EClosure::Open && Traffic.Bridge == EClosure::Open, "incomplete reset");
        int Next = 0, Last = 0, BridgeCount = 0, CloseTick = 0, Held = -1;
        bool Cruise = false, SawQueue = false;
        for (int Tick = 1; Tick <= DurationTicks && !Probe.Failed; ++Tick)
        {
            Probe.Tick = Tick;
            const FTraffic Before = Traffic;
            // Close behind one bridge car and ahead of another, using real departures.
            if (Scenario == EScenario::Late && !CloseTick && Before.Cars[0].Distance > 26.)
            {
                for (int I = 1; I < FTraffic::CarCount; ++I)
                {
                    const FCar& Car = Before.Cars[I];
                    if (Car.Road == ERoad::Bridge && Car.Distance >= 1. && Car.Distance < 3.)
                    {
                        CloseTick = Tick;
                        Held = I;
                        break;
                    }
                }
            }
            if (Scenario == EScenario::Emergency && !CloseTick && Before.Cars[0].Active() &&
                Before.Cars[0].Distance >= -2. - Epsilon)
            {
                // A turn at 6 m/s means the lead can still be braking at nearly 7 m/s here.
                Probe.Check(Before.Cars[0].Distance <= -1.9 && Before.Cars[0].Speed >= 6. &&
                    Before.Cars[0].Speed <= 7.,
                    "missing emergency approach");
                CloseTick = Tick;
            }
            if (Scenario == EScenario::SignalLoss && !CloseTick && Before.Cars[1].Active() &&
                Before.Cars[1].Distance >= -2. - Epsilon)
            {
                Probe.Check(Before.Cars[1].Distance <= -1.9 && Next == 1 && Tick - Last < 4 * Hz,
                    "missing lead car on powered signal");
                const FCar& Lead = Before.Cars[0];
                const double StoppingRoom = Lead.Speed * Lead.Speed / 6. + Lead.Speed * Dt + 1.;
                if (16. - Lead.Distance > StoppingRoom + Epsilon) Held = 0;
                CloseTick = Tick;
            }
            const bool SignalLost = Scenario == EScenario::SignalLoss && CloseTick;
            const bool Power = !SignalLost && Scenario != EScenario::Blackout &&
                (Scenario != EScenario::Restored || Tick > 45 * Hz);
            const bool Both = Scenario == EScenario::BothClosed || (Scenario == EScenario::Emergency && CloseTick);
            const bool Bridge = Scenario == EScenario::BridgeClosed || Both || SignalLost ||
                (Scenario == EScenario::Late && CloseTick);
            const bool North = Scenario == EScenario::NorthClosed || Both;
            Traffic.Step(Tick, Power, Bridge, North);
            Probe.Observe(Before, Traffic);
            if (Both && Scenario == EScenario::Emergency)
                Probe.Check(Before.Cars[0].Speed - Traffic.Cars[0].Speed <= 3. * Dt + Epsilon &&
                    Traffic.Cars[0].Road == ERoad::Approach && Traffic.Cars[0].Distance <= 6. + Epsilon,
                    "unsafe emergency stop", 0);
            if (SignalLost && !Before.Cars[1].CommittedTick)
                Probe.Check(Before.Cars[1].Speed - Traffic.Cars[1].Speed <= 3. * Dt + Epsilon,
                    "abrupt stop on signal loss", 1);
            Probe.Check((Traffic.Bridge != EClosure::Open) == Bridge && (Traffic.North != EClosure::Open) == North,
                "road warning");
            SawQueue |= Traffic.People(ECarState::Queued) > 0;
            for (int I = 0; I < FTraffic::CarCount; ++I)
            {
                const FCar& Car = Traffic.Cars[I];
                if (Before.Cars[I].State == ECarState::Pending && Car.Active())
                {
                    const int Due = 1 + I * 2 * Hz;
                    Probe.Check(Tick >= Due && (Scenario != EScenario::Open || Tick == Due), "departure cadence", I);
                }
                Cruise |= Car.Speed >= 9.99;
                if (Car.CommittedTick != Tick) continue;
                Probe.Check(I == Next++ && Tick >= 20 * Hz && (!Last || Tick - Last >= (Power ? 1 : 4) * Hz),
                    "junction order, travel time or signal interval", I);
                Probe.Check((!Bridge && Car.Road == ERoad::Bridge) || (!North && Car.Road == ERoad::North),
                    "entered closed road", I);
                if (Scenario == EScenario::Open) Probe.Check(Car.Road == Car.Preferred, "ignored preference", I);
                BridgeCount += Car.Road == ERoad::Bridge;
                Last = Tick;
            }
            if (Traffic.Sheltered() == 72) break;
        }
        Probe.Check(Cruise, "never reached cruise speed");
        if (Scenario == EScenario::BothClosed || Scenario == EScenario::Emergency)
            Probe.Check(Next == 0 && Traffic.People(ECarState::Queued) == 72, "queue did not propagate upstream");
        else if (Scenario == EScenario::SignalLoss)
        {
            Probe.Check(CloseTick && Traffic.Cars[1].Road == ERoad::North && BridgeCount == 1 &&
                Traffic.Sheltered() == (Held == 0 ? 69 : 72), "missing safe diversion on signal loss");
        }
        else if (Scenario == EScenario::Late)
            Probe.Check(Held >= 0 && Traffic.Cars[Held].State == ECarState::Queued && Traffic.Sheltered() == 69 &&
                Traffic.Cars[0].State == ECarState::Sheltered, "late closure lost a cohort");
        else
            Probe.Check(Next == 24 && Traffic.Sheltered() == 72, "incomplete evacuation");
        if (Scenario == EScenario::Open) Probe.Check(BridgeCount == 12 && Last < 90 * Hz, "normal throughput");
        if (Scenario == EScenario::Blackout) Probe.Check(SawQueue && Last >= 112 * Hz, "outage did not slow traffic");
        if (Scenario == EScenario::Restored) Probe.Check(SawQueue && Last < 105 * Hz, "signal did not recover");
        if (!Probe.Failed)
            std::printf("Traffic PASS %s tick=%d bridge=%d north=%d sheltered=%d queued=%d\n",
                Name, Probe.Tick, BridgeCount, Next - BridgeCount, Traffic.Sheltered(), Traffic.People(ECarState::Queued));
        return Probe.Failed ? 1 : 0;
    }

    int SignalSweep()
    {
        // Locate two successive powered commitments, one per preferred exit.
        FTraffic Baseline;
        for (int Tick = 1; Tick <= 40 * Hz && !Baseline.Cars[2].CommittedTick; ++Tick)
            Baseline.Step(Tick, true, false, false);
        FProbe Probe{"power timing sweep"};
        Probe.Check(Baseline.Cars[2].CommittedTick > 0 && Baseline.Cars[1].Road != Baseline.Cars[2].Road,
            "missing reference departures");
        for (int Id : {1, 2})
        {
            for (int Offset : {-Hz, -1, 0, 1, Hz})
            {
                FTraffic Traffic;
                const int Loss = Baseline.Cars[Id].CommittedTick + Offset;
                const int Restore = Loss + 19 * Hz;
                for (int Tick = 1; Tick <= Restore + 15 * Hz && !Probe.Failed; ++Tick)
                {
                    Probe.Tick = Tick;
                    const FTraffic Before = Traffic;
                    const bool Power = Tick < Loss || Tick >= Restore;
                    Traffic.Step(Tick, Power, Tick >= Loss, false);
                    Probe.Observe(Before, Traffic);
                    if (Tick < Loss) continue;
                    for (int I = 0; I < FTraffic::CarCount; ++I)
                    {
                        const FCar& Car = Traffic.Cars[I];
                        if (Car.Active() && Before.Cars[I].Active())
                            Probe.Check(Before.Cars[I].Speed - Car.Speed <= 3. * Dt + Epsilon,
                                "unsafe braking during transfer", I);
                        if (Car.CommittedTick == Tick)
                            Probe.Check(Car.Road == ERoad::North &&
                                Tick - Before.LastCommitTick >= (Power ? 1 : 4) * Hz, "unsafe release", I);
                    }
                }
                Probe.Check(Traffic.Cars[Id].CommittedTick > 0 &&
                    Traffic.Cars[Id].Road == (Offset > 0 ? Baseline.Cars[Id].Road : ERoad::North),
                    "wrong route across signal boundary", Id);
                if (Probe.Failed)
                {
                    std::printf("Traffic sweep vehicle=%d offset=%d loss=%d\n", Id, Offset, Loss);
                    return 1;
                }
            }
        }
        std::printf("Traffic PASS 10 timed outages around both departure preferences\n");
        return 0;
    }

    int LastPassage(double FrontDistance)
    {
        FTraffic Traffic;
        FProbe Probe{"last passage"};
        // These cars have already turned. The former can clear, the latter has room to brake.
        for (int I = 0; I < 2; ++I)
        {
            FCar& Car = Traffic.Cars[I];
            Car.State = ECarState::Moving;
            Car.Road = ERoad::Bridge;
            Car.Distance = I == 0 ? FrontDistance : 2.;
            Car.Position = FTraffic::PointAt(Car.Road, Car.Distance);
            Car.Speed = 6.;
            Car.Yaw = 90.;
            Car.CommittedTick = 1 + I * 2 * Hz;
        }
        Traffic.LastCommitTick = Traffic.Cars[1].CommittedTick;
        bool Braking = false;
        for (int Tick = 3 * Hz; Tick <= 7 * Hz && !Probe.Failed; ++Tick)
        {
            Probe.Tick = Tick;
            const FTraffic Before = Traffic;
            Traffic.Step(Tick, true, true, false);
            Probe.Observe(Before, Traffic);
            const FCar& Tail = Traffic.Cars[1];
            Braking |= Tail.bBraking;
            Probe.Check(Before.Cars[1].Speed - Tail.Speed <= 3. * Dt + Epsilon, "abrupt stop", 1);
            if (Tick == 3 * Hz)
                Probe.Check(Traffic.Bridge == EClosure::Clearing && Traffic.Cars[0].bClearance && !Tail.bClearance,
                    "clearance assignment");
            if (Traffic.Cars[0].Distance < 26. - Epsilon)
                Probe.Check(Traffic.Bridge == EClosure::Clearing, "debris before rear cleared");
        }
        Probe.Check(Traffic.Bridge == EClosure::Blocked && Traffic.Cars[0].Distance > 26. && Braking &&
            Traffic.Cars[1].State == ECarState::Queued && Traffic.Cars[1].Speed == 0., "last passage or braking");
        if (!Probe.Failed)
            std::printf("Traffic PASS closure at lead=%.2f m, leader cleared to %.2f m, follower held at %.2f m\n",
                FrontDistance, Traffic.Cars[0].Distance, Traffic.Cars[1].Distance);
        return Probe.Failed ? 1 : 0;
    }
}

int TestDivideTraffic()
{
    Divide::FTraffic Traffic;
    int Failures = Drive("normal", EScenario::Open, Traffic);
    Failures += Drive("blackout", EScenario::Blackout, Traffic);
    Failures += Drive("power restored", EScenario::Restored, Traffic);
    Failures += Drive("bridge diversion", EScenario::BridgeClosed, Traffic);
    Failures += Drive("north diversion", EScenario::NorthClosed, Traffic);
    Failures += Drive("late blockage", EScenario::Late, Traffic);
    Failures += Drive("both blocked", EScenario::BothClosed, Traffic);
    Failures += Drive("sudden fork closure", EScenario::Emergency, Traffic);
    Failures += Drive("sudden west blackout", EScenario::SignalLoss, Traffic);
    Failures += Drive("retry after blockage", EScenario::Open, Traffic);
    Failures += SignalSweep();
    Failures += LastPassage(12.);
    Failures += LastPassage(21.);
    Failures += LastPassage(16. - (6. * 6. / 6. + 6. * Divide::Dt + 1.)); // Exactly the stopping threshold.
    return Failures;
}
