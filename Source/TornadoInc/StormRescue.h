#pragma once

#include "StormRescueTypes.h"

enum class EStormLane : uint8 { Open, Closed, Direct, Bypass, Blocked };

struct FStormRouteGuide
{
    EStormLane Lane = EStormLane::Open;
    int32 Metres = 0;
    bool bAtTerminus = false;
    FVector Coach = FVector::ZeroVector;
    FVector Barrier = FVector::ZeroVector;
    TArray<FVector, TInlineAllocator<96>> Path;
    bool IsPreview() const { return Lane == EStormLane::Open || Lane == EStormLane::Closed; }
    FString Label() const;
};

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
    void ReadRoute(FStormRouteGuide& Out, bool bDrawPath) const;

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
