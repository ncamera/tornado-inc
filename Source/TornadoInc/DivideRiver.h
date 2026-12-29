#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivideView.h"
#include "DivideRiver.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UTexture2D;
struct FDivideUpload;

UCLASS()
class TORNADOINC_API ADivideRiver : public AActor
{
    GENERATED_BODY()

public:
    ADivideRiver();
    void Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TConstArrayView<FDivideLight> Lights);
    bool IsReady() const;
    int32 ReflectedLights() const { return LightCount; }
    // Eye, source and returned hit are in centimetres. Reject reflections on land.
    static bool Project(const FVector& Eye, const FVector& Source, FVector2D& Hit);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Water;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Finish;
    UPROPERTY()
    TObjectPtr<UTexture2D> Radiance;

    TArray<TSharedPtr<FDivideUpload, ESPMode::ThreadSafe>> Uploads;
    FVector LastEye = FVector::ZeroVector;
    int32 LastTick = INDEX_NONE;
    int32 LightCount = 0;
    bool bLastHigh = false;
};
