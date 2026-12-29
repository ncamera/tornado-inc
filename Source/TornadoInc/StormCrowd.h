#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormRescueTypes.h"
#include "StormCrowd.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;

UCLASS()
class TORNADOINC_API AStormCrowd : public AActor
{
    GENERATED_BODY()

public:
    AStormCrowd();
    void Present(TConstArrayView<FStormPerson> People, double Time, bool bVisible);

protected:
    virtual void BeginPlay() override;

private:
    struct FBindPoint
    {
        FVector Point;
        FVector Normal;
        int32 Joint;
    };

    struct FResident
    {
        // Owned by the actor's instance component array. Each person has one material section.
        UProceduralMeshComponent* Skin = nullptr;
        TArray<FBindPoint> Rest;
        TArray<FVector> Vertices;
        TArray<FVector> Normals;

        void Build(AActor* CrowdOwner, UMaterialInterface* Material, int32 Id);
        void Pose(const FStormPerson& Person, int32 Id, double Time);
    };

    FResident Residents[StormRoad::Population];
    double LastTime = -1.;
};
