#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormWorkshop.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;

/** A visual reconstruction of the district's workshop. The street owns all damage and scoring. */
UCLASS()
class TORNADOINC_API AStormWorkshop : public AActor
{
    GENERATED_BODY()

public:
    AStormWorkshop();
    void UpdateWorkshop(int32 Stage, float PeelTime, float FallTime, bool bStraps,
                        const FVector& Eye, const FVector& Ground);
    int32 ReleasedPanels() const { return Released; }
    float FoldAngle() const { return FirstFold; }

protected:
    virtual void BeginPlay() override;

private:
    enum class ESection : uint8 { Slab, Front, Rear, West, East, Truss, Rail };
    struct FMember
    {
        UInstancedStaticMeshComponent* Batch;
        int32 Index;
        ESection Section;
        FTransform Rest;
        FTransform Pose = Rest;
        bool bStrap = false;
        bool bHidden = false;
    };
    struct FSheet
    {
        UProceduralMeshComponent* Skin;
        FBox Bounds{ForceInit};
    };

    // All registered components are owned through AddInstanceComponent.
    TArray<FMember> Members;
    TArray<FSheet> Sheets;
    float LastPeel = -1.f;
    float LastFall = -1.f;
    float FirstFold = 0.f;
    int32 Released = 0;

    void BendRoof(float Seconds);
    void DropFrame(float Seconds);
};
