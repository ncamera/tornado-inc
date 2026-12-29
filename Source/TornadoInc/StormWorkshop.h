#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormRoofLoad.h"
#include "StormWorkshop.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UStormDebris;

/** A visual reconstruction of the district's workshop. The street owns all damage and scoring. */
UCLASS()
class TORNADOINC_API AStormWorkshop : public AActor
{
    GENERATED_BODY()

public:
    AStormWorkshop();
    void UpdateWorkshop(int32 Stage, float PeelTime, float FallTime, bool bStraps,
                        const FVector& Eye, const FVector& Ground, const FStormRoofLoad& Load);
    int32 ReleasedPanels() const { return Released; }
    int32 FirstReleasedLane() const { return FirstLane; }
    double ClipLiftCm(int32 Region) const;
    float FoldAngle() const { return FirstFold; }
    bool HasWideCutaway() const;
    UStormDebris* GetDebris() const { return Debris; }
    void SetPhysical(bool bEnabled);
    void ResetWorkshop();
    virtual void Tick(float DeltaSeconds) override;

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
        int32 Truss = INDEX_NONE;
    };
    struct FSheet
    {
        UProceduralMeshComponent* Skin;
        FBox Bounds{ForceInit};
        FVector Pivot = FVector::ZeroVector;
        bool bReleased = false;
        float Flex = -1.f;
        double RestHeadZ = 0.;
        double Lift = 0.;
    };
    struct FTruss
    {
        TArray<int32> Chords;
        FVector Pivot = FVector::ZeroVector;
        FTransform Motion = FTransform::Identity;
        bool bReleased = false;
        bool bMoved = false;
    };

    // All registered components are owned through AddInstanceComponent.
    TArray<FMember> Members;
    TArray<FSheet> Sheets;
    TArray<int32> PeelOrder;
    TArray<FTruss> Trusses;
    UPROPERTY()
    TObjectPtr<UStormDebris> Debris;
    FVector ViewFrom = FVector::ZeroVector;
    FVector ViewTo = FVector::ZeroVector;
    FVector PeelOrigin = FVector::ZeroVector;
    FStormRoofLoad RoofLoad;
    int32 SeedLane = 5;
    int32 FirstLane = INDEX_NONE;
    bool bPhysical = true;
    bool bStrapped = false;
    bool bUpdateMembers = true;
    bool bUpdateView = true;
    bool bCutaway = false;
    float LastPeel = -1.f;
    float LastFall = -1.f;
    float FirstFold = 0.f;
    int32 Released = 0;

    void BendRoof(float Seconds);
    void ReleaseSheet(int32 Id, const TArray<FVector>& Vertices);
    void ReleaseTruss(int32 Bay);
    void DropFrame(float Seconds);
};
