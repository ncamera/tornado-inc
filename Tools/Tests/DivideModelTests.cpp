#include "DivideRoutes.h"
#include <cstdio>

int TestDivideTraffic();

namespace
{
    using namespace Divide;
    int Failures = 0;

    void Require(bool OK, const char* Name)
    {
        if (!OK)
        {
            ++Failures;
            std::printf("FAIL %s\n", Name);
        }
    }

    void Hold(FDamage& Damage, int& Tick, int Site, int Steps, bool Wide = false)
    {
        for (int I = 0; I < Steps; ++I)
        {
            Damage.Step(++Tick, Site < 0 ? Spawn : Sites[Site], Wide ? 22. : 8.5, Wide ? 51. : 84.);
            Damage.Credit(Tick);
        }
    }

    void CheckPower()
    {
        for (int First : {WestFeeder, EastFeeder})
        {
            for (int Offset : {-1, 0, 1})
            {
                int Tick = 0;
                FDamage D;
                const int Other = First == WestFeeder ? EastFeeder : WestFeeder;
                Hold(D, Tick, First, 359);
                Require(!D.Score && D.Reserve == EReserve::Idle, "no early outage");
                Hold(D, Tick, First, 1);
                Require(D.TransferDeadline == Tick + 19 * Hz && D.Reserve == EReserve::Pending &&
                    D.FirstFeeder == First && !D.Powered(First) && D.Powered(Other), "outage and deadline");
                Hold(D, Tick, -1, 16 * Hz + Offset);
                Hold(D, Tick, Other, 360);
                const bool Restored = Offset > 0;
                Require(D.Reserve == (Restored ? EReserve::Restored : EReserve::Locked) &&
                    D.TransferDeadline == 0 && D.Score == 3000, "last tick priority");
                Require(D.WestPowered == (First == WestFeeder && Restored) &&
                    D.EastPowered == (First == EastFeeder && Restored), "one reserve source");
                const int PriorEvents = D.EventCount;
                D.Credit(Tick);
                Require(D.EventCount == PriorEvents && D.Score == 3000, "no duplicate credit");
                Hold(D, Tick, -1, 30 * Hz);
                Require(!D.Powered(First) && !D.Powered(Other) && D.Latched == D.EastPowered,
                    "ruined sites stay dark and only powered yard advances");
            }
        }

        int Tick = 0;
        FDamage D;
        Hold(D, Tick, FirstWing, 3 * Hz, true);
        Require(!D.Structures[FirstWing].Stress, "wide wind cannot breach yard");
        Hold(D, Tick, FirstWing, 2 * Hz);
        Require(D.Structures[FirstWing].Stress > .39, "focused pressure builds");
        Hold(D, Tick, -1, 3 * Hz);
        Require(!D.Structures[FirstWing].Stress, "exposure recovery");
        Hold(D, Tick, -1, 16 * Hz);
        Hold(D, Tick, FirstWing, 2 * Hz);
        Require(D.Latched && D.Structures[FirstWing].Stress > .39, "shutter retains partial exposure");
        Hold(D, Tick, FirstWing, 6 * Hz - 1);
        Require(!D.Wings, "closed shutter resistance");
        Hold(D, Tick, FirstWing, 1);
        Require(D.Wings == 1, "sustained attack overcomes shutters");
        Hold(D, Tick, EastFeeder, 3 * Hz);
        Require(!D.EastPowered && D.Latched, "latched after outage");
        for (int Extra : {0, 1})
        {
            D.Reset();
            Tick = 0;
            Hold(D, Tick, FirstWing, 5 * Hz);
            Hold(D, Tick, -1, 5 * Hz + Extra);
            Hold(D, Tick, FirstWing + 1, 5 * Hz);
            Require(D.Won() && D.Score == (Extra ? 8000 : 12000), "ten second chain boundary");
        }
    }

    FRun Play(ERoute Id, const char* Name)
    {
        FRun World;
        const FRoute Route(Id);
        int Rewards = 0;
        int RewardTotal = 0;
        bool Ordered = true;
        int ShuttersAtVictory = -1;
        int FirstChannel = 0, MidChannel = 0, LastChannel = 0, Deadline = 0;
        bool CorrectSurface = true;
        const auto Observe = [&](const FRun& State)
        {
            const FDamage& D = State.Damage;
            if (D.TransferDeadline) Deadline = D.TransferDeadline;
            if ((Id == ERoute::Bridge || Id == ERoute::Circuit) && OverWater(State.Ground))
            {
                if (!FirstChannel) FirstChannel = State.Tick;
                if (!MidChannel && State.Ground.Y >= Channel(State.Ground.X)) MidChannel = State.Tick;
                CorrectSurface &= (LastChannel == 0 || LastChannel + 1 == State.Tick) &&
                    (Id == ERoute::Bridge ? OnBridge(State.Ground) && std::abs(State.Ground.X - Fork.X) < .01
                                           : InRiver(State.Ground));
                LastChannel = State.Tick;
            }
            if (State.Tick == State.VictoryTick) ShuttersAtVictory = D.ShutterTicks;
            for (int I = 0; I < D.EventCount; ++I)
            {
                const auto& E = D.Events[I];
                if (E.Kind != EDamageEvent::Reward) continue;
                ++Rewards;
                RewardTotal += E.Points;
                Ordered &= D.Structures[E.Site].FallTick == State.Tick && E.Points > 0;
                if (E.Site == WestFeeder) Ordered &= State.Traffic.Bridge != EClosure::Open;
                if (E.Site == NorthBlocker) Ordered &= State.Traffic.North != EClosure::Open;
            }
        };
        for (int I = 0; I < Route.Length(); ++I)
            World.Advance(Dt, Route.At(I), false, Observe);
        const auto& D = World.Damage;
        if (Id == ERoute::Bridge || Id == ERoute::Circuit)
        {
            std::printf("%s channel=%d/%d/%d west=%d east=%d deadline=%d end=%d\n", Name,
                FirstChannel, MidChannel, LastChannel, D.Structures[WestFeeder].FallTick,
                D.Structures[EastFeeder].FallTick, Deadline, World.Tick);
            Require(CorrectSurface && FirstChannel > D.Structures[WestFeeder].FallTick &&
                FirstChannel < MidChannel && MidChannel < LastChannel && LastChannel < D.Structures[EastFeeder].FallTick &&
                D.Structures[EastFeeder].FallTick < Deadline &&
                Deadline == D.Structures[WestFeeder].FallTick + FDamage::TransferDuration,
                "continuous crossing on the intended surface before transfer");
        }
        Require(Ordered && RewardTotal == D.Score && Rewards == D.Warehouses + D.Wings +
            int(D.BridgeHazard) + int(D.Structures[EastFeeder].Stage == 2), "event order and one-shot rewards");
        std::printf("%-11s win=%6.3f score=%5d shutterAtWin=%d latched=%d warehouses=%d wings=%d "
                    "reserve=%d tower1=%d tower2=%d sheltered=%d\n",
            Name, World.VictoryTick * Dt, D.Score, ShuttersAtVictory, int(D.Latched), D.Warehouses, D.Wings,
            int(D.Reserve), D.Structures[FirstWing].FallTick, D.Structures[FirstWing + 1].FallTick,
            World.Traffic.Sheltered());
        return World;
    }

    void CheckRoutes()
    {
        const auto Direct = Play(ERoute::Direct, "Direct");
        const auto East = Play(ERoute::East, "East");
        const auto West = Play(ERoute::West, "West");
        const auto Late = Play(ERoute::Late, "Late");
        const auto River = Play(ERoute::Waterfront, "Waterfront");
        const auto Circuit = Play(ERoute::Circuit, "Circuit");
        const auto Deck = Play(ERoute::Bridge, "Bridge");
        Require(Deck.VictoryTick == Circuit.VictoryTick && Deck.Damage.Score == 35000 &&
            Deck.Damage.Reserve == EReserve::Locked && Deck.Damage.Wings == 2 &&
            Deck.Damage.Structures[FirstWing + 1].FallTick > Circuit.Damage.Structures[FirstWing + 1].FallTick &&
            Deck.Traffic.Sheltered() == 6 && Deck.Traffic.People(ECarState::Queued) == 66, "bridge circuit");
        Require(Deck.Damage.Structures[0].FallTick == 477 && Deck.Damage.Structures[1].FallTick == 477 &&
            Deck.Damage.Structures[WestFeeder].FallTick == 3206 && Deck.Damage.Structures[EastFeeder].FallTick == 5144 &&
            Deck.Damage.Structures[FirstWing + 1].FallTick == 8265, "bridge presentation cues");
        Require(Circuit.VictoryTick == River.VictoryTick && Circuit.Damage.Warehouses == 8 &&
            Circuit.Damage.Wings == 2 && Circuit.Damage.Reserve == EReserve::Locked &&
            Circuit.Damage.Score > River.Damage.Score + Direct.Damage.Score &&
            Circuit.Traffic.Bridge == EClosure::Blocked && Circuit.Traffic.North == EClosure::Blocked &&
            Circuit.Traffic.Sheltered() + Circuit.Traffic.People(ECarState::Queued) == 72, "full circuit");
        auto Fast = Play(ERoute::Glance, "Glance");
        Require(Direct.Damage.Wings == 2 && Direct.Damage.Latched &&
            Direct.Damage.Structures[FirstWing].FallTick < 26 * Hz && Direct.VictoryTick > 26 * Hz,
            "direct sprint beats one shutter");
        Require(East.Damage.Wings == 2 && East.VictoryTick < East.Damage.Structures[EastFeeder].FallTick + 19 * Hz &&
            East.VictoryTick < Direct.VictoryTick && East.Damage.Score > Direct.Damage.Score,
            "east detour wins before reserve for more points");
        Require(West.Damage.Reserve == EReserve::Locked && West.Damage.Latched &&
            West.Damage.Won() && !West.Damage.WestPowered && !West.Damage.EastPowered, "cross before transfer");
        Require(Late.Damage.Reserve == EReserve::Restored && Late.Damage.WestPowered &&
            !Late.Damage.EastPowered && Late.Damage.Won(), "missed transfer remains winnable");
        Require(River.Damage.Warehouses == 8 && River.Damage.NorthHazard &&
            River.VictoryTick < River.Damage.Structures[NorthBlocker].FallTick &&
            River.Damage.Score == 21000, "waterfront chain continues after victory");
        Require(Fast.Damage.Score == 0 && !Fast.Damage.Won() && Fast.Damage.Structures[0].Stage == 1 &&
            Fast.Damage.Structures[7].Stage == 1, "glancing pass strips roofs only");
        const int OldRoof = Fast.Damage.Structures[0].RoofTick;
        Fast.Advance(80., {{-1, 0}, true, true}, false, [](const FRun&){});
        Require(Fast.Damage.Won() && OldRoof > 0 && Fast.Damage.Structures[0].RoofTick == OldRoof &&
            Fast.Damage.Structures[0].Stage == 2, "slow return finishes exposed frames");
    }

    void CheckClock()
    {
        FRun A, B;
        const FRoute Route(ERoute::West);
        const auto Ignore = [](const FRun&){};
        for (int I = 0; I < Route.Count; ++I)
        {
            const FDrive& Drive = Route.Drives[I];
            A.Advance((Drive.Until - A.Tick) * Dt, Drive.Input, false, Ignore);
            while (B.Tick < Drive.Until)
            {
                const int Span = std::min(Drive.Until - B.Tick, 1 + B.Tick % 11);
                B.Advance(Span * Dt * .3, Drive.Input, false, Ignore);
                B.Advance(Span * Dt * .7, Drive.Input, false, Ignore);
            }
            Require(A.Tick == B.Tick && A.Ground == B.Ground && A.Damage.Score == B.Damage.Score &&
                A.Damage.TransferDeadline == B.Damage.TransferDeadline && A.Damage.ShutterTicks == B.Damage.ShutterTicks &&
                A.Traffic.Sheltered() == B.Traffic.Sheltered(), "input cadence");
            const int Before = A.Tick;
            A.Advance(44., {}, true, Ignore);
            Require(A.Tick == Before, "pause stops fixed clock");
        }
        A.Advance(360., {}, false, Ignore);
        const int FinalScore = A.Damage.Score;
        A.Advance(30., {{-1, 0}, true, false}, false, Ignore);
        Require(A.Finished() && A.SecondsLeft() == 0. && A.Damage.Score == FinalScore, "expiry stops scoring");
        A.Reset();
        Require(A.Ground == Spawn && !A.Tick && !A.VictoryTick && !A.Damage.Score && A.Damage.EastPowered &&
            A.Damage.WestPowered && A.Traffic.People(ECarState::Pending) == 72, "retry fully resets");
        A.Advance(180., {}, false, Ignore);
        Require(A.Finished() && !A.Damage.Won() && A.Traffic.Sheltered() == 72, "idle defeat");
    }
}

int main()
{
    CheckPower();
    CheckRoutes();
    CheckClock();
    Failures += TestDivideTraffic();
    std::printf("Divide model failures=%d\n", Failures);
    return Failures != 0;
}
