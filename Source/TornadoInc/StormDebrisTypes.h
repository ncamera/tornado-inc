#pragma once

#include "CoreMinimal.h"

struct FStormShapeBox
{
    FVector Center;
    FVector Size;
    FQuat Rotation = FQuat::Identity;
};

struct FStormDebrisStats
{
    int32 Steel = 0;
    int32 Timber = 0;
    int32 Awake = 0;
    int32 MetalHits = 0;
    int32 WoodHits = 0;
    int32 FloorHits = 0;
    int32 WallHits = 0;
    int32 ShopHits = 0;
    int32 WindSamples = 0;
    int32 InvalidPoses = 0;
    float LowestCenter = 0.f;
    float MaxSpeed = 0.f;
};
