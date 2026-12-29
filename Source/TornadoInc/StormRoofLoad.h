#pragma once

#include "CoreMinimal.h"

// Shared snapshot from the street simulation. The roof renderer never advances the loads.
struct FStormRoofLoad
{
    static constexpr int32 Regions = 3;
    static constexpr double Spacing = 650.;
    static constexpr double Offset(int32 Index) { return (Index - 1) * Spacing; }

    float Load[Regions] = {}; // Normalized attachment stress, frozen when the first group fails.
    int32 Failed = INDEX_NONE; // West, center and east are 0, 1 and 2 in world +X order.
    FVector Origin = FVector::ZeroVector; // World location of the storm at irreversible failure.
};
