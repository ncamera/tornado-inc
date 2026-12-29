#include "StormRescue.h"

namespace StormTransit
{
    using namespace StormRoad;
    constexpr int32 Group = Population / 2;
    constexpr double SpawnX = -5150.;
    constexpr double ForkX = -1080.;
    constexpr double Cruise = 480.;
    constexpr double Brake = 300.;

    struct FSample
    {
        FVector Point;
        double Yaw;
        double Radius;
    };

    // Stations are measured along the lane centerline. Signed radii give the
    // bus a continuous heading at the transitions between straights and turns.
    struct FRoute
    {
        struct FSection
        {
            FSample Start;
            double Station;

            FSample At(double Distance) const
            {
                const double S = Distance - Station;
                const double R = Start.Radius;
                const double Angle = R ? S / R : 0.;
                const FVector Offset = R ? FVector(R * FMath::Sin(Angle), R * (1. - FMath::Cos(Angle)), 0)
                                         : FVector(S, 0, 0);
                return {Start.Point + FRotator(0, Start.Yaw, 0).RotateVector(Offset),
                    Start.Yaw + FMath::RadiansToDegrees(Angle), R};
            }
        };

        TArray<FSection, TInlineAllocator<7>> Sections;
        double Length = 0;

        explicit FRoute(bool bDetour)
        {
            FSample Here{{SpawnX, Lane, 0}, 0., 0.};
            auto Add = [&](double Span, double Radius = 0.)
            {
                Here.Radius = Radius;
                Sections.Add(FSection{Here, Length});
                Length += Span;
                Here = Sections.Last().At(Length);
            };
            auto Turn = [&](double Radius) { Add(FMath::Abs(Radius) * UE_DOUBLE_HALF_PI, Radius); };
            if (bDetour)
            {
                Add(ForkX - SpawnX);
                Turn(685.);
                Add(4600. - 810. - Here.Point.Y);
                Turn(-810.);
                Add(7760. - 790. - Here.Point.X);
                Turn(-790.);
                Add(Here.Point.Y - Refuge.Y);
            }
            else
            {
                Add(7760. - 730. - SpawnX);
                Turn(730.);
                Add(Refuge.Y - Here.Point.Y);
            }
        }

        FSample At(double Distance) const
        {
            int32 I = Sections.Num() - 1;
            while (I > 0 && Sections[I].Station > Distance) --I;
            return Sections[I].At(Distance);
        }
    };

    const FRoute& Route(bool bDetour)
    {
        static const FRoute Main(false), Bypass(true);
        return bDetour ? Bypass : Main;
    }

    bool Walk(FStormPerson& Person, const FVector& Goal, float Speed, float Dt)
    {
        const FVector Delta = Goal - Person.Feet;
        const double Length = Delta.Size();
        const double Advance = FMath::Min(Length, double(Speed * Dt));
        if (Length > 0.)
        {
            Person.Yaw = FMath::FixedTurn(float(Person.Yaw), float(Delta.Rotation().Yaw), Dt * 540.f);
            Person.Distance += Advance;
            Person.Feet += Delta * (Advance / Length);
        }
        Person.Speed = Speed;
        return Advance >= Length;
    }
}

void FStormRescue::Reset(bool bEarlyWarning)
{
    using namespace StormTransit;
    *this = FStormRescue{};
    Departure = bEarlyWarning ? 1. : 12.;
    Coach.Position = {SpawnX, Lane, 0};
    for (int32 I = 0; I < Population; ++I)
    {
        const int32 Slot = I % Group;
        People[I].Feet = {Stops[I / Group] + Door.X - Slot * 93., 851. + (Slot * 17 % 38), 15.};
        People[I].Yaw = -125. + Slot * 13.;
    }
}

void FStormRescue::Step(float Dt, const FStormHazards& Hazards)
{
    if (Dt <= 0.f) return;
    Elapsed += Dt;
    WatchRoad(Dt, Hazards);
    MovePeople(Dt, Hazards);
    if (bDocked) Serve(Dt);
    else if (Elapsed >= Departure) Drive(Dt);
}

void FStormRescue::WatchRoad(float Dt, const FStormHazards& Hazards)
{
    using namespace StormTransit;
    // Sample the nearest point on the coach and its braking approach.
    const FVector Forward = FRotator(0, Coach.Yaw, 0).Vector();
    const double Ahead = 480. + (bDocked ? 0. : FMath::Square(Cruise) / (2. * Brake));
    const double Along = FVector::DotProduct(Hazards.Ground - Coach.Position, Forward);
    const FVector Nearest = Coach.Position + Forward * FMath::Clamp(Along, -480., Ahead);
    // A gust can hit the curbside step while missing the centerline. Test
    // that fixed service point only once docked, before admitting any riders.
    constexpr float HoldWind = 24.f;
    if (Hazards.Wind(Nearest) >= HoldWind || (bDocked && Hazards.Wind(Coach.Entrance()) >= HoldWind))
        ClearIn = 1.2f;
    else ClearIn = FMath::Max(0.f, ClearIn - Dt);
    Coach.bWindHold = ClearIn > 0.f;

    // Only the eastbound curb discharges debris into the direct lane. Never
    // spawn a barricade in the vehicle if the driver has passed the frontage.
    for (const FVector& Eave : Hazards.Fallen)
    {
        if (Eave.Y <= 0. || Eave.X <= 0.) continue;
        const double Nose = Coach.bDetour ? ForkX : Coach.Position.X + 535.;
        if (Eave.X < Nose) continue;
        const double X = FMath::Max(Eave.X - 650., Nose);
        if (!BarrierX || X < BarrierX) BarrierX = X;
    }
    Coach.bBlocked = bCommitted && !Coach.bDetour && BarrierX > 0.;
}

void FStormRescue::Drive(float Dt)
{
    using namespace StormTransit;
    const FRoute& Road = Route(Coach.bDetour);
    const double Dock = Stop < 2 ? Stops[Stop] - SpawnX : Road.Length;
    const double Limit = Coach.bBlocked ? BarrierX - SpawnX - 570. : Dock;
    const double Remaining = FMath::Max(0., Limit - Coach.Distance);
    const bool bBend = Road.At(Coach.Distance).Radius || Road.At(Coach.Distance + 360.).Radius ||
        (!bCommitted && BarrierX && Coach.Position.X > ForkX - 360.);
    const double Target = Coach.bWindHold ? 0. :
        FMath::Min(bBend ? 270. : Cruise, FMath::Sqrt(2. * Brake * Remaining));
    const double Previous = Coach.Speed;
    const double Speed = FMath::Clamp(Target, Previous - (Coach.bWindHold ? 480. : Brake) * Dt,
        Previous + 245. * Dt);
    Coach.bBraking = Speed < Previous || Coach.bWindHold || Coach.bBlocked;
    Coach.Speed = float(Speed);
    Coach.Distance += FMath::Min(Remaining, (Previous + Speed) * .5 * Dt);
    if (!bCommitted && Coach.Distance >= ForkX - SpawnX)
    {
        bCommitted = true;
        Coach.bDetour = BarrierX > 0.;
    }
    const FSample Pose = Route(Coach.bDetour).At(Coach.Distance);
    Coach.Position = Pose.Point;
    Coach.Yaw = Pose.Yaw;
    const float Steer = Pose.Radius ? float(FMath::RadiansToDegrees(FMath::Atan(600. / Pose.Radius))) : 0.f;
    Coach.Steering = FMath::FInterpConstantTo(Coach.Steering, Steer, Dt, 105.f);
    if (Remaining <= .001 || Coach.Distance >= Limit)
    {
        Coach.Speed = 0;
        Coach.bBraking = true;
        bDocked = !Coach.bBlocked;
    }
}

void FStormRescue::Serve(float Dt)
{
    using namespace StormTransit;
    bool bService = false;
    for (int32 I = 0; I < Population; ++I)
    {
        const EStormJourney State = People[I].State;
        if (Stop == 2)
            bService |= State == EStormJourney::Aboard || State == EStormJourney::Exiting;
        else if (I / Group == Stop)
            bService |= State == EStormJourney::Waiting || State == EStormJourney::Boarding;
    }
    if (Coach.bWindHold) return;
    Coach.Open = FMath::FInterpConstantTo(Coach.Open, bService ? 1.f : 0.f, Dt, 2.4f);
    if (!bService && Coach.Open == 0.f && Stop < 2)
    {
        ++Stop;
        bDocked = false;
    }
}

void FStormRescue::MovePeople(float Dt, const FStormHazards& Hazards)
{
    using namespace StormTransit;
    bool Threat[2] = {};
    for (const FVector& Eave : Hazards.Fallen)
        for (int32 G = 0; G < 2; ++G)
            if (Eave.Y > 0. && FMath::Abs(Eave.X - Stops[G]) < 850.) Threat[G] = true;
    for (int32 I = 0; I < Population; ++I)
    {
        const FStormPerson& P = People[I];
        if ((P.State == EStormJourney::Waiting || P.State == EStormJourney::Boarding)
            && Hazards.Wind(P.Feet) >= 16.f) Threat[I / Group] = true;
    }

    NextExit = FMath::Max(0.f, NextExit - Dt);
    const bool bOpen = bDocked && Coach.Open == 1.f && !Coach.bWindHold;
    for (int32 I = 0; I < Population; ++I)
    {
        FStormPerson& P = People[I];
        const int32 G = I / Group;
        P.Speed = 0;
        if (P.State == EStormJourney::Sheltered) continue;
        if (P.State == EStormJourney::Waiting || P.State == EStormJourney::Boarding)
        {
            if (Threat[G])
            {
                P.State = EStormJourney::Escaping;
                // Clear the doorway before turning parallel to the coach.
                Waypoint[I] = P.Feet.Y < 786. ? -1 : 0;
            }
            else if (bOpen && Stop == G) P.State = EStormJourney::Boarding;
        }
        const bool bShield = P.State == EStormJourney::Escaping || Hazards.Wind(P.Feet) > 8.f;
        P.Alert = FMath::FInterpConstantTo(P.Alert, bShield ? 1.f : 0.f, Dt, 4.f);
        if (P.State == EStormJourney::Boarding && bOpen)
        {
            const FVector Threshold = Coach.Entrance();
            if (!Waypoint[I])
            {
                if (Walk(P, {Threshold.X, 832., 15.}, 181.f, Dt)) ++Waypoint[I];
            }
            else if (Walk(P, Threshold, 181.f, Dt))
            {
                P.State = EStormJourney::Aboard;
                P.Speed = 0;
            }
        }
        else if (P.State == EStormJourney::Escaping)
        {
            const FVector Entry = Cellar(G);
            if (Waypoint[I] < 0)
            {
                if (Walk(P, {P.Feet.X, 786., 0.}, 338.f, Dt)) ++Waypoint[I];
            }
            else if (!Waypoint[I])
            {
                if (Walk(P, {Entry.X, 862., 15.}, 338.f, Dt)) ++Waypoint[I];
            }
            else if (Walk(P, Entry, 338.f, Dt))
            {
                P.State = EStormJourney::Sheltered;
                P.Speed = 0;
            }
        }
        else if (P.State == EStormJourney::Aboard)
        {
            P.Feet = Coach.Entrance();
            if (Stop == 2 && bOpen && NextExit <= 0.f)
            {
                P.State = EStormJourney::Exiting;
                P.Yaw = Coach.Yaw + 90.;
                Waypoint[I] = Coach.bDetour ? 2 : 0;
                NextExit = .48f;
            }
        }
        else if (P.State == EStormJourney::Exiting)
        {
            // The direct arrival faces south. Cross in front of the parked
            // coach before turning toward the refuge on the opposite curb.
            const FVector Path[] = {{7540., 2390., 0.}, {8000., 2390., 0.}, Refuge};
            if (Walk(P, Path[Waypoint[I]], 204.f, Dt) && ++Waypoint[I] == 3)
            {
                P.State = EStormJourney::Sheltered;
                P.Speed = 0;
            }
        }
    }
}

FString FStormRescue::GetStatus() const
{
    bool bEscaping = false, bSafe = true;
    for (const FStormPerson& P : People)
    {
        bEscaping |= P.State == EStormJourney::Escaping;
        bSafe &= P.State == EStormJourney::Sheltered;
    }
    if (bSafe && bDocked && Stop == 2) return TEXT("ALL IN SHELTER");
    FString Activity;
    if (Coach.bBlocked) Activity = TEXT("BUS BLOCKED");
    else if (Coach.bWindHold) Activity = TEXT("WIND HOLD");
    else if (Elapsed < Departure) Activity = TEXT("ALERT");
    else if (Stop < 2) Activity = bDocked && Coach.Open > 0.f ? TEXT("BOARDING") : TEXT("PICKUP");
    else Activity = bDocked ? TEXT("UNLOADING") : TEXT("IN TRANSIT");
    if (bEscaping) Activity += TEXT("    /    TO COVER");
    return Activity;
}

FString FStormRouteGuide::Label() const
{
    switch (Lane)
    {
    case EStormLane::Open:    return FString::Printf(TEXT("MAIN OPEN    /    %d m TO FORK"), Metres);
    case EStormLane::Closed:  return FString::Printf(TEXT("MAIN CLOSED    /    %d m TO FORK"), Metres);
    case EStormLane::Blocked: return TEXT("DIRECT ROUTE    /    BLOCKED");
    case EStormLane::Bypass:  return FString::Printf(TEXT("SOUTH BYPASS    /    %d m LEFT"), Metres);
    default:                  return FString::Printf(TEXT("DIRECT ROUTE    /    %d m LEFT"), Metres);
    }
}

void FStormRescue::ReadRoute(FStormRouteGuide& Out, bool bDrawPath) const
{
    using namespace StormTransit;
    // Residents can reach their cellars before departure. Keep following
    // the empty coach until it actually reaches the last stop.
    Out.bAtTerminus = bDocked && Stop == 2;
    Out.Coach = Coach.Position + FVector(0, 0, 320);
    Out.Barrier = BarrierX > 0. ? FVector(BarrierX, 470., 170.) : FVector::ZeroVector;
    if (!bCommitted) Out.Lane = BarrierX > 0. ? EStormLane::Closed : EStormLane::Open;
    else if (Coach.bBlocked) Out.Lane = EStormLane::Blocked;
    else Out.Lane = Coach.bDetour ? EStormLane::Bypass : EStormLane::Direct;

    // Both routes share a station coordinate up to the junction. After it the
    // driver must stay on the chosen path, even when a new obstruction appears.
    const FRoute& Road = Route(Coach.bDetour || (!bCommitted && BarrierX > 0.));
    const double Limit = Coach.bBlocked ? BarrierX - SpawnX - 570. : Road.Length;
    const double Target = bCommitted ? Limit : ForkX - SpawnX;
    Out.Metres = FMath::CeilToInt(FMath::Max(0., Target - Coach.Distance) / 100.);
    Out.Path.Reset();
    if (!bDrawPath) return;
    // Anchor the dashes to the road, clear of the vehicle roof.
    constexpr double Spacing = 220.;
    const double Start = FMath::CeilToDouble((Coach.Distance + 520.) / Spacing) * Spacing;
    for (double S = Start; S < Limit; S += Spacing)
        Out.Path.Add(Road.At(S).Point + FVector(0, 0, 25));
    if (!Out.Path.IsEmpty()) Out.Path.Add(Road.At(Limit).Point + FVector(0, 0, 25));
}
