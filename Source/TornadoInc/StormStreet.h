#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormEvent.h"
#include "StormRoofLoad.h"
#include "StormStorefront.h"
#include "StormStreet.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class AStormWorkshop;
class AStormDressing;
class UBoxComponent;

UCLASS()
class TORNADOINC_API AStormStreet : public AActor
{
    GENERATED_BODY()

public:
    AStormStreet();
    void Step(float Dt, const FVector& Ground, float Radius, float Power);
    // Read after every simulation substep. The next Step or reset clears this view.
    const TArray<FStormEvent>& GetStepEvents() const { return StepEvents; }
    void ResetStreet();
    void ConfigureDistrict(bool bCrossing, bool bStraps);
    int32 GetFallenShops() const { return FallenFronts.Num(); }
    TConstArrayView<FVector> GetFallenFronts() const { return FallenFronts; }
    int32 GetElevatorStage() const { return ElevatorStage; }
    FVector GetSupportTarget() const;
    FString GetStressLabel() const { return StressLabel; }
    float GetStressFraction() const { return StressFraction; }
    int32 GetDamageEvents() const { return DamageEvents; }
    void UpdateOcclusion(const FVector& Eye, const FVector& Ground);
    int32 GetBrokenCount() const { return BrokenCount; }
    int32 GetTargetCount() const { return Targets.Num(); }
    AStormWorkshop* GetWorkshop() const { return Workshop; }
    const FStormRoofLoad& GetRoofLoad() const { return RoofLoad; }
    int32 GetActiveRoofRegion() const { return ActiveRoofRegion; }
    bool HasStormMaterials() const;

protected:
    virtual void BeginPlay() override;

private:
    friend class AStormController; // Packaged regression checks inspect the rendered assemblies.

    struct FPiece
    {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Original;
        FTransform Pose = Original;
        bool bOccluded = false;
        bool bStrap = false;
        StormStorefront::FPart Part;
        EStormCue ImpactCue = EStormCue::WoodImpact;
    };

    struct FBlock
    {
        FBox Bounds{ForceInit};
        TArray<FPiece> Pieces;
        bool bHidden = false;
        FVector Eave = FVector::ZeroVector;
        double ShopHeight = 0.;
        StormStorefront::FSite Site{};
        int32 FirstBay = INDEX_NONE;
        int32 Support = 0;
        int32 Stage = 0;
        float Stress = 0;
        float NextStrain = 0;
        float FallTime = 0;
        float PeelTime = 0;
        bool bSupportsOnly = false;
        bool bPoseDirty = false;
        bool bWorkshop = false;
        TArray<UBoxComponent*> Obstacles;
        bool bCollapsedProxy = false;
    };

    struct FTarget
    {
        FVector Center;
        TArray<FPiece> Pieces;
        float Stress = 0;
        bool bBroken = false;
    };

    struct FShard
    {
        FPiece Piece;
        FTransform Pose;
        FVector Velocity;
        FVector Axis;
        float Spin;
        float Age = 0;
    };

    struct FRecentContact
    {
        EStormCue Cue;
        FVector Location;
        float Time;
    };

    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Shapes;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Surface;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> AsphaltMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> SoilMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> SteelMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> TimberMaterial;
    UPROPERTY()
    TObjectPtr<AStormWorkshop> Workshop;
    UPROPERTY()
    TObjectPtr<AStormDressing> Dressing;
    float DistrictTime = 0.f;

    // The actor's instance component list owns the batches for the entire run.
    TMap<uint32, UInstancedStaticMeshComponent*> Batches;
    TArray<FBlock> Blocks;
    TArray<FTarget> Targets;
    TArray<FShard> Shards;
    FRandomStream Random{1337};
    int32 BrokenCount = 0;
    bool bInCrossing = false;
    bool bReinforced = false;
    FStormRoofLoad RoofLoad;
    int32 ActiveRoofRegion = INDEX_NONE;
    TArray<FVector> FallenFronts;
    int32 ElevatorStage = 0;
    int32 DamageEvents = 0;
    FString StressLabel;
    float StressFraction = 0;
    float SupportStress = 0;
    float NextSupportStrain = 0;
    TArray<FStormEvent> StepEvents;
    TArray<FStormEvent> ContactBuffer;
    TArray<FRecentContact> RecentContacts;

    void Chatter(float Stress, float Excess, float& Next, const FVector& Location);
    void Contact(EStormCue Cue, const FVector& Location, float Speed);
    void StepStructures(float Dt, const FVector& Ground, float Radius, float Power);
    using FDirtyMeshes = TSet<UInstancedStaticMeshComponent*>;
    void RenderBlock(const FBlock& Block, FDirtyMeshes& Changed);
    void RenderPiece(const FBlock& Block, const FPiece& Piece, FDirtyMeshes& Changed);
    void AnimateDamage(FBlock& Block, float Dt);

    void Place(FVector Center, FVector Size, uint32 Color, FRotator Rotation = FRotator::ZeroRotator,
               int32 Shape = 0, TArray<FPiece>* Pieces = nullptr, bool bBreakable = false);
    void BuildRoads();
    UBoxComponent* Obstacle(FVector Position, FVector Size, bool bFloor);
    void UpdateObstacles(FBlock& Block);
    void BuildShop(double X, double Y, double Width, double Height, uint32 Color, bool bWorkshop);
    void BuildOutskirts();
    void BuildTarget(double X, double Y, bool bBarrel);
    void BreakTarget(FTarget& Target, const FVector& Ground, float Power);
};
