#include "DivideRun.h"

namespace Divide
{
    void FRun::Reset()
    {
        Tick = VictoryTick = 0;
        Ground = Spawn;
        Velocity = {};
        PendingTicks = Shape = 0.;
        Damage.Reset();
        Traffic.Reset();
    }

    void FRun::Step(const FInput& Input)
    {
        ++Tick;
        const double Speed = (Input.Slow ? 2.5 : 15.) / std::max(1., Distance({}, Input.Direction));
        constexpr double Response = 7.;
        const double Blend = 1. - std::exp(-Response * Dt);
        Velocity.X += (Input.Direction.X * Speed - Velocity.X) * Blend;
        Velocity.Y += (Input.Direction.Y * Speed - Velocity.Y) * Blend;
        Ground.X = std::clamp(Ground.X + Velocity.X * Dt, -160., 200.);
        Ground.Y = std::clamp(Ground.Y + Velocity.Y * Dt, -100., 310.);
        Shape = std::clamp(Shape + (Input.Wide ? Dt : -Dt) / 1.5, 0., 1.);

        Damage.Step(Tick, Ground, Radius(), Wind());
        Traffic.Step(Tick, Damage.WestPowered, Damage.BridgeHazard, Damage.NorthHazard);
        Damage.Credit(Tick);
        if (!VictoryTick && Damage.Won()) VictoryTick = Tick;
    }
}
