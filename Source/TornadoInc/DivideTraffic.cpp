#include "DivideTraffic.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Divide
{
    namespace
    {
        constexpr double Cruise = 10.;
        constexpr double TurnSpeed = 6.;
        constexpr double Acceleration = 2.4;
        constexpr double Brake = 3.;
        constexpr double Spacing = 6.1; // Include a small margin for curved lanes.
        constexpr double HalfCar = 2.;
        constexpr double Exclusion = HalfCar + 3.;
        constexpr double Margin = 1.;
        constexpr double Epsilon = 1.e-8;

        FPoint Line(FPoint A, FPoint B, double T)
        {
            return {std::lerp(A.X, B.X, T), std::lerp(A.Y, B.Y, T)};
        }

        double StoppingDistance(double Speed)
        {
            return Speed * Speed / (2. * Brake);
        }

        // Integrate with the mean of old and new speeds. The distance used in
        // this tick plus the remaining braking distance must fit in Space.
        double LimitSpeed(double Speed, double Space, double EndSpeed = 0.)
        {
            const double HalfStep = .5 * Brake * Dt;
            const double Budget = EndSpeed * EndSpeed + 2. * Brake * Space - Brake * Dt * Speed;
            return std::sqrt(std::max(0., Budget + HalfStep * HalfStep)) - HalfStep;
        }

        void CloseLane(FTraffic& Traffic, ERoad Road, EClosure& Status)
        {
            if (Status != EClosure::Open) return;
            Status = EClosure::Clearing;
            const double Center = FTraffic::ClosureDistance(Road);
            for (FCar& Car : Traffic.Cars)
            {
                if (!Car.Active() || Car.Road != Road || Car.Distance >= Center + Exclusion) continue;
                const double Room = Center - Exclusion - Car.Distance;
                Car.bClearance = Room <= StoppingDistance(Car.Speed) + Car.Speed * Dt + Margin + Epsilon;
            }
        }

        void DropDebris(FTraffic& Traffic, ERoad Road, EClosure& Status)
        {
            if (Status != EClosure::Clearing) return;
            const double FarSide = FTraffic::ClosureDistance(Road) + Exclusion;
            bool Occupied = false;
            for (FCar& Car : Traffic.Cars)
            {
                if (Car.Road != Road || !Car.bClearance) continue;
                Car.bClearance = Car.Distance < FarSide;
                Occupied |= Car.bClearance;
            }
            if (!Occupied) Status = EClosure::Blocked;
        }

        void Pose(FCar& Car, ERoad Exit)
        {
            const ERoad Lane = Car.Road == ERoad::Approach ? Car.Buffer : Car.Road;
            Car.Position = FTraffic::PointAt(Lane, Car.Distance);
            // Look one wheelbase along the route to ease the turn at each join.
            const double Start = Car.Distance - HalfCar;
            const FPoint A = FTraffic::PointAt(Lane, Start);
            const FPoint B = FTraffic::PointAt(Exit == ERoad::Approach ? Lane : Exit, Car.Distance + HalfCar);
            Car.Yaw = std::atan2(B.Y - A.Y, B.X - A.X) * (180. / std::numbers::pi);
        }
    }

    FPoint FTraffic::PointAt(ERoad Road, double D)
    {
        if (D < 0. || Road == ERoad::Approach)
        {
            // Two tangent circular arcs along the waterfront, parameterized in metres.
            constexpr double Radius = 250.;
            constexpr double Angle = .2;
            const bool First = D < -100.;
            const double T = Angle + (First ? D + 100. : D) / Radius;
            return {Fork.X + Radius * (std::sin(T) - (First ? 3. : 1.) * std::sin(Angle)),
                    Fork.Y + (First ? -Radius : Radius) * (std::cos(Angle) - std::cos(T))};
        }
        if (Road == ERoad::Bridge) return {Fork.X, Fork.Y + D};
        const double Bend = ClosureDistance(Road);
        return D <= Bend ? Line(Fork, NorthClosure, D / Bend)
                         : Line(NorthClosure, NorthEnd, (D - Bend) / (EndDistance(Road) - Bend));
    }

    double FTraffic::ClosureDistance(ERoad Road)
    {
        return Distance(Fork, Road == ERoad::Bridge ? BridgeClosure : NorthClosure);
    }

    double FTraffic::EndDistance(ERoad Road)
    {
        if (Road == ERoad::Approach) return 0.;
        return Road == ERoad::Bridge ? Distance(Fork, BridgeEnd)
                                     : Distance(Fork, NorthClosure) + Distance(NorthClosure, NorthEnd);
    }

    void FTraffic::Reset()
    {
        LastCommitTick = 0;
        Bridge = North = EClosure::Open;
        for (int I = 0; I < CarCount; ++I)
        {
            FCar& Car = Cars[I];
            Car = FCar{};
            Car.Preferred = I % 2 == 0 ? ERoad::Bridge : ERoad::North;
            Car.Distance = -ApproachLength;
            Pose(Car, ERoad::Approach);
        }
    }

    int FTraffic::People(ECarState State) const
    {
        int Count = 0;
        for (const FCar& Car : Cars) if (Car.State == State) Count += 3;
        return Count;
    }

    void FTraffic::Step(int Tick, bool WestPowered, bool BridgeHazard, bool NorthHazard)
    {
        if (BridgeHazard) CloseLane(*this, ERoad::Bridge, Bridge);
        if (NorthHazard) CloseLane(*this, ERoad::North, North);

        // The release order is also the order on each lane. An updated leader
        // supplies its safe stopping position before the following car moves.
        const FCar* Leads[3]{};
        for (int I = 0; I < CarCount; ++I)
        {
            FCar& Car = Cars[I];
            if (Car.State == ECarState::Sheltered) continue;
            const FCar* Lead = Leads[int(Car.Road)];
            if (Car.State == ECarState::Pending)
            {
                if (Tick < 1 + I * 2 * Hz || (Lead && Lead->Distance < Car.Distance + Spacing)) continue;
                Car.State = ECarState::Moving;
                // Arrive from the upstream street already rolling. Even the
                // first two seconds of acceleration clear a full car space.
                Car.Speed = 3.;
            }
            double Limit = Cruise;
            const double End = EndDistance(Car.Road);
            double Stop = End;
            ERoad Exit = Car.Road;
            if (Car.Road == ERoad::Approach)
            {
                auto Available = [&](ERoad Road, EClosure Status)
                {
                    const FCar* Tail = Leads[int(Road)];
                    return Status == EClosure::Open && (!Tail || Tail->Distance >= Spacing);
                };
                const bool CanBridge = Available(ERoad::Bridge, Bridge);
                const bool CanNorth = Available(ERoad::North, North);
                const ERoad Choice = CanBridge && (!CanNorth || Car.Preferred == ERoad::Bridge)
                    ? ERoad::Bridge : CanNorth ? ERoad::North : ERoad::Approach;
                const bool Green = !LastCommitTick || Tick - LastCommitTick >= (WestPowered ? 1 : 4) * Hz;
                if (Green && Choice != ERoad::Approach)
                {
                    Exit = Choice;
                    Stop = EndDistance(Exit);
                }
                else
                {
                    // Loss of power can extend the red interval while braking.
                    // Reserve only the distance needed, lined up with the open
                    // exit or the empty junction middle if both branches closed.
                    Stop = std::max(0., Car.Distance + StoppingDistance(Car.Speed));
                    if (Car.Distance <= 0. && Stop > Epsilon) Car.Buffer = Choice;
                }
                // Keep the incoming queue behind a vehicle still turning even
                // after that vehicle has left the approach lane.
                for (ERoad Branch : {ERoad::Bridge, ERoad::North})
                {
                    const FCar* Turning = Leads[int(Branch)];
                    if (Turning && Turning->Distance < Spacing)
                        Stop = std::min(Stop, Turning->Distance + StoppingDistance(Turning->Speed) - Spacing);
                }
                Limit = std::min(Limit, std::max(TurnSpeed, LimitSpeed(Car.Speed, -Car.Distance, TurnSpeed)));
            }
            else
            {
                if (Car.Distance < 12.) Limit = TurnSpeed;
                const EClosure Status = Car.Road == ERoad::Bridge ? Bridge : North;
                const double Block = ClosureDistance(Car.Road);
                if (Status != EClosure::Open && !Car.bClearance && Car.Distance < Block)
                    Stop = Block - Exclusion - Margin;
            }
            if (Lead)
            {
                Stop = std::min(Stop, Lead->Distance + StoppingDistance(Lead->Speed) - Spacing);
                Limit = std::min(Limit, Lead->Speed + 1.5 * (Lead->Distance - Car.Distance - Spacing));
            }
            const double Room = std::max(0., Stop - Car.Distance);
            Limit = std::min(Limit, LimitSpeed(Car.Speed, Room));
            const double Next = std::clamp(Limit, std::max(0., Car.Speed - Brake * Dt), Car.Speed + Acceleration * Dt);
            const double Advance = .5 * (Car.Speed + Next) * Dt;
            const bool Stopped = Advance + Epsilon >= Room;
            Car.Distance += Stopped ? Room : Advance;
            Car.bBraking = Stopped || Next < Car.Speed - Epsilon;
            Car.Speed = Stopped ? 0. : Next;
            Car.State = Stopped ? ECarState::Queued : ECarState::Moving;
            if (Car.Road == ERoad::Approach && Exit != ERoad::Approach && Car.Distance >= 0.)
            {
                Car.Road = Exit;
                Car.CommittedTick = LastCommitTick = Tick;
            }
            if (Car.Road != ERoad::Approach && Car.Distance >= EndDistance(Car.Road))
                Car.State = ECarState::Sheltered;
            Pose(Car, Exit);
            if (Car.Active()) Leads[int(Car.Road)] = &Car;
        }
        DropDebris(*this, ERoad::Bridge, Bridge);
        DropDebris(*this, ERoad::North, North);
    }
}
