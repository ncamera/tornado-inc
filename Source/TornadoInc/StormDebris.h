#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StormDebrisTypes.h"
#include "StormEvent.h"
#include "StormDebris.generated.h"

class UProceduralMeshComponent;
class UPhysicalMaterial;

/** One physical proxy per detached workshop assembly. Driven by the workshop before physics. */
UCLASS()
class TORNADOINC_API UStormDebris : public UActorComponent
{
    GENERATED_BODY()

public:
    UStormDebris();
    void Release(int32 Id, const FTransform& WorldPose, const TArray<FStormShapeBox>& Boxes,
                 const FVector& Velocity, const FVector& Spin);
    bool Pose(int32 Id, FTransform& OutWorld) const;
    bool FreezeVerified() const;
    bool ResumeVerified() const { return bResumeVerified; }
    void Drive(const FVector& Ground, float Radius, float Power, bool bFrozen);
    void ResetBodies();
    void Drain(TArray<FStormEvent>& Out);
    FStormDebrisStats Stats() const;

private:
    static constexpr int32 SheetCount = 24;
    static constexpr int32 BodyCount = SheetCount + 7;
    struct FSlot
    {
        // The workshop retains registered proxies through AddInstanceComponent.
        UProceduralMeshComponent* Proxy = nullptr;
        FTransform HeldPose = FTransform::Identity;
        FVector Velocity = FVector::ZeroVector;
        FVector Spin = FVector::ZeroVector;
        double LastImpact = -1.;
        bool bAwake = false;
        bool bInvalid = false;
        bool bHeld = false;
    };

    UPROPERTY()
    TObjectPtr<UPhysicalMaterial> Steel;
    UPROPERTY()
    TObjectPtr<UPhysicalMaterial> Timber;

    FSlot Slots[BodyCount];
    TArray<FStormEvent> Pending;
    FStormDebrisStats Counters;
    bool bSuspended = false;
    bool bResumeVerified = false;

    UFUNCTION()
    void Impact(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
                FVector NormalImpulse, const FHitResult& Hit);
};
