#pragma once

#include "CoreMinimal.h"
#include "DivideRun.h"

// Feed this only from the post-step observer during the four Circuit replays.
// One reference pass and three comparisons, each from tick 1 through expiry.
struct FDivideParity
{
    void Observe(const Divide::FRun& Run, bool bReference);
    bool Passed() const;
    FString Summary() const;

private:
    static constexpr int32 CircuitTick = 72 * Divide::Hz;
    static constexpr int32 Ticks = Divide::DurationTicks;
    static constexpr int32 Passes = 4;
    TArray<Divide::FRun> Reference;
    int32 Complete = 0;
    int32 Next = 1;
    FString Failure;
};
