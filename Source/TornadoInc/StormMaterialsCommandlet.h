#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "StormMaterialsCommandlet.generated.h"

/** Regenerate the original Crossing materials with -run=StormMaterials -NullRHI. */
UCLASS()
class TORNADOINC_API UStormMaterialsCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UStormMaterialsCommandlet(const FObjectInitializer& Initializer);
    virtual int32 Main(const FString& Params) override;
};
