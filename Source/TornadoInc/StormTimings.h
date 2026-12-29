#pragma once

#include "CoreMinimal.h"
#include "GPUProfiler.h"
#include "Misc/FileHelper.h"
#include "RenderTimer.h"
#include "RHI.h"

// Keep the engine's own latest thread readings separate from delayed GPU
// history. Arrival identifies the polling tick, never the source frame.
struct FStormTimings
{
    struct FReading
    {
        int32 Trial;
        bool bPrimary;
        int32 Arrival;
        const TCHAR* Stream;
        int32 Sequence;
        double Milliseconds;
        bool bDisjoint;
    };
    TArray<FReading> Readings;
    FRHIGPUFrameTimeHistory::FState History;
    int32 DeviceSequence = 0;

    FStormTimings() { Readings.Reserve(48000); }

    void BeginTrial() { DeviceSequence = 0; }

    void Poll(int32 Trial, bool bPrimary, int32 Arrival)
    {
        if (Arrival)
        {
            Readings.Add({Trial, bPrimary, Arrival, TEXT("Game"), Arrival,
                FPlatformTime::ToMilliseconds(GGameThreadTime), false});
            Readings.Add({Trial, bPrimary, Arrival, TEXT("Render"), Arrival,
                FPlatformTime::ToMilliseconds(GRenderThreadTime), false});
        }

        // Drain throughout warmup too, so a stale history overrun isn't
        // counted against a new trial. A disjoint pop still has a valid value.
        using EResult = FRHIGPUFrameTimeHistory::EResult;
        uint64 Cycles = 0;
        for (;;)
        {
            const EResult Result = History.PopFrameCycles(Cycles);
            if (Result == EResult::Empty) break;
            if (Arrival)
                Readings.Add({Trial, bPrimary, Arrival, TEXT("GPU"), ++DeviceSequence,
                    FPlatformTime::ToMilliseconds64(Cycles), Result == EResult::Disjoint});
        }
    }

    bool Save(const TCHAR* Filename = TEXT("PhysicsTiming.csv"), const TCHAR* Primary = TEXT("Physics"),
              const TCHAR* Alternate = TEXT("Analytic")) const
    {
        FString Csv = TEXT("Trial,Mode,ArrivalFrame,Stream,Sequence,Milliseconds,Disjoint\n");
        Csv.Reserve(Readings.Num() * 50);
        for (const FReading& R : Readings)
        {
            Csv.Appendf(TEXT("%d,%s,%d,%s,%d,"), R.Trial, R.bPrimary ? Primary : Alternate,
                R.Arrival, R.Stream, R.Sequence);
            if (R.Milliseconds > 0.) Csv.Appendf(TEXT("%.6f"), R.Milliseconds);
            Csv.Appendf(TEXT(",%d\n"), R.bDisjoint ? 1 : 0);
        }
        return FFileHelper::SaveStringToFile(Csv, *(FPaths::ProjectSavedDir() / Filename),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};
