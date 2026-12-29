#pragma once

#include "StormRescueTypes.h"

// Disposable per-controller evidence for a continuous run, never saved in player settings.
struct FStormJourneyFilm
{
    int32 Warmup = 0;
    int32 Tick = 0;
    int32 Captures = 0;
    int32 PickupsInView = 0;
    int32 ForkInView = 0;
    int32 TurnInView = 0;
    int32 ExitsInView = 0;
    EStormJourney Last[StormRoad::Population]{};
    bool bCadence = true;
    bool bPopulation = true;
    bool bTransitions = true;
    bool bScore = true;
    bool bDoorClear = true;
    bool bBraking = false;
    bool bHeldDuringEscape = false;
    bool bResumed = false;
    bool bApproach = false;
    bool bFork = false;
    bool bRoute = true;
    bool bBypass = false;
    bool bHold = false;
    FString Report;
};
