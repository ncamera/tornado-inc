#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "StormHUD.generated.h"

UCLASS()
class TORNADOINC_API AStormHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
