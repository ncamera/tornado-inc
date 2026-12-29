#pragma once

#include "CoreMinimal.h"

// Shared by visible feedback and sound. Only the controller emits credited rewards.
enum class EStormCue : uint8
{
    Strain, Roof, Frame, Support, MetalImpact, WoodImpact, Prop, Reward, Fastener, Breaker, Energize, Latch, Count
};

struct FStormEvent
{
    EStormCue Cue;
    FVector Location;
    float Strength = 1.f;
    int32 Points = 0;
    int32 Chain = 0;
};
