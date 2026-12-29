#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "DivideMaterialsCommandlet.generated.h"

UCLASS()
class TORNADOINC_API UDivideMaterialsCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UDivideMaterialsCommandlet(const FObjectInitializer& Initializer);
    virtual int32 Main(const FString& Params) override;
};
