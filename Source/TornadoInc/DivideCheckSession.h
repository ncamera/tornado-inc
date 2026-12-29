#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "DivideCheckSession.generated.h"

// Only QA progress crosses level boundaries. Never keep an old world alive.
UCLASS()
class UDivideCheckSession : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    int Phase = 0;
    FString Report;
    int Errors = 0;
    int DeckTicks = 0;
    int DeckPasses = 0;
    bool bPausedTransfer = false;
    bool bContinuous = true;
    int HeldDeadline = 0;
    int LitReflections = 0;
    int RestoredReflections = 0;
    bool bDark = false;
    bool bShownFleet = false;
    bool bRestored = false;
    bool bGlanced = false;
    void Write(const FString& Message);
    void Expect(const TCHAR* Name, bool bPassed);
};
