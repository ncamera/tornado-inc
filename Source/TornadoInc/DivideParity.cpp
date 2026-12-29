#include "DivideParity.h"

void FDivideParity::Observe(const Divide::FRun& Run, bool bReference)
{
    if (!Failure.IsEmpty()) return;
    auto Fail = [&](const TCHAR* Category, int32 Id = INDEX_NONE)
    {
        Failure = FString::Printf(TEXT("pass=%d tick=%d expectedTick=%d category=%s id=%d"),
            Complete + 1, Run.Tick, Next, Category, Id);
        Reference.Empty();
    };
    if (Complete >= Passes || bReference != (Complete == 0) || Run.Tick != Next)
        return Fail(TEXT("sequence"));

    // Compare fields rather than raw bytes. Ignore padding, inactive event slots
    // and render-frame time still waiting to enter the fixed-step simulation.
    // The reference also checks its own accounting before we keep a snapshot.
    const auto& Base = bReference ? Run : Reference[Next - 1];
    if (Run.Ground != Base.Ground || Run.Velocity != Base.Velocity || Run.Shape != Base.Shape)
        return Fail(TEXT("storm"));

    const auto& D = Run.Damage;
    const auto& B = Base.Damage;
    int32 Credit = 0;
    for (int32 Id = 0; Id < int32(D.Structures.size()); ++Id)
    {
        const auto& Site = D.Structures[Id];
        const auto& Match = B.Structures[Id];
        if (Site.Stage != Match.Stage || Site.Stress != Match.Stress || Site.Loaded != Match.Loaded ||
            Site.RoofTick != Match.RoofTick || Site.FallTick != Match.FallTick ||
            Site.NextWarning != Match.NextWarning || Site.Points != Match.Points)
            return Fail(TEXT("structure"), Id);
        if ((Site.Stage == 2) != (Site.Points > 0)) return Fail(TEXT("credit"), Id);
        Credit += Site.Points;
    }
    if (D.WestPowered != B.WestPowered || D.EastPowered != B.EastPowered ||
        D.Reserve != B.Reserve || D.FirstFeeder != B.FirstFeeder || D.TransferDeadline != B.TransferDeadline)
        return Fail(TEXT("power"), D.FirstFeeder);
    if (D.ShutterTicks != B.ShutterTicks || D.Latched != B.Latched)
        return Fail(TEXT("shutters"), Divide::EastFeeder);
    if (D.Score != Credit || D.Score != B.Score || D.Target != B.Target || D.Chain != B.Chain ||
        D.ChainTicks != B.ChainTicks || D.Warehouses != B.Warehouses || D.Wings != B.Wings ||
        Run.VictoryTick != Base.VictoryTick)
        return Fail(TEXT("objective"), D.Target);
    if (D.EventCount != B.EventCount || D.EventCount < 0 || D.EventCount > int32(D.Events.size()))
        return Fail(TEXT("event-count"));
    for (int32 I = 0; I < D.EventCount; ++I)
    {
        const auto& Event = D.Events[I];
        const auto& Match = B.Events[I];
        if (Event.Site != Match.Site || Event.Kind != Match.Kind || Event.Points != Match.Points ||
            Event.Multiplier != Match.Multiplier)
            return Fail(TEXT("event"), Event.Site);
    }

    const auto& Traffic = Run.Traffic;
    const auto& Expected = Base.Traffic;
    if (Traffic.Bridge != Expected.Bridge || D.BridgeHazard != B.BridgeHazard)
        return Fail(TEXT("bridge"), Divide::WestFeeder);
    if (Traffic.North != Expected.North || D.NorthHazard != B.NorthHazard)
        return Fail(TEXT("north"), Divide::NorthBlocker);
    if (Traffic.LastCommitTick != Expected.LastCommitTick) return Fail(TEXT("junction"));
    for (int32 Id = 0; Id < Divide::FTraffic::CarCount; ++Id)
    {
        const auto& Car = Traffic.Cars[Id];
        const auto& Match = Expected.Cars[Id];
        if (Car.State != Match.State || Car.Road != Match.Road || Car.Preferred != Match.Preferred ||
            Car.Buffer != Match.Buffer || Car.Distance != Match.Distance || Car.Speed != Match.Speed ||
            Car.Position != Match.Position || Car.Yaw != Match.Yaw || Car.CommittedTick != Match.CommittedTick ||
            Car.bBraking != Match.bBraking || Car.bClearance != Match.bClearance)
            return Fail(TEXT("vehicle"), Id);
    }
    using State = Divide::ECarState;
    if (Traffic.People(State::Pending) + Traffic.People(State::Moving) +
        Traffic.People(State::Queued) + Traffic.Sheltered() != 72)
        return Fail(TEXT("residents"));
    if ((Next == CircuitTick || Next == Ticks) && (D.Warehouses != 8 || D.Wings != 2 ||
        D.Reserve != Divide::EReserve::Locked || !D.Latched || D.Score != 35000 || !Run.VictoryTick))
        return Fail(TEXT("circuit"));
    if (Next == Ticks)
    {
        if (!Run.Finished() || Run.SecondsLeft() != 0. || D.Chain || D.ChainTicks ||
            D.WestPowered || D.EastPowered || D.TransferDeadline)
            return Fail(TEXT("expiry"));
        if (Traffic.Bridge != Divide::EClosure::Blocked || Traffic.North != Divide::EClosure::Blocked ||
            Traffic.People(State::Queued) + Traffic.Sheltered() != 72)
            return Fail(TEXT("final-traffic"));
    }

    if (bReference)
    {
        if (Next == 1) Reference.Reserve(Ticks);
        Reference.Add(Run);
    }
    if (++Next > Ticks)
    {
        Next = 1;
        if (++Complete == Passes) Reference.Empty();
    }
}

bool FDivideParity::Passed() const
{
    return Failure.IsEmpty() && Complete == Passes;
}

FString FDivideParity::Summary() const
{
    if (!Failure.IsEmpty()) return Failure;
    return FString::Printf(TEXT("passes=%d/%d ticksPerPass=%d partialTicks=%d cars=%d sites=%d"),
        Complete, Passes, Ticks, Next - 1, Divide::FTraffic::CarCount, int32(Divide::Sites.size()));
}
