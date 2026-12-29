#pragma once

#include "StormRescueTypes.h"

struct FStormRescue
{
    FStormCoach Coach;
    FStormPerson People[StormRoad::Population];
    double Elapsed = 0;
    double BarrierX = 0;
    bool bCommitted = false;

    void Reset(bool bEarlyWarning);
    void Step(float Dt, const FStormHazards& Hazards);
    FString GetStatus() const;

private:
    void WatchRoad(float Dt, const FStormHazards& Hazards);
    void Drive(float Dt);
    void Serve(float Dt);
    void MovePeople(float Dt, const FStormHazards& Hazards);

    double Departure = 12;
    float ClearIn = 0;
    float NextExit = 0;
    int32 Stop = 0;
    int32 Waypoint[StormRoad::Population] = {};
    bool bDocked = false;
};
