#pragma once

#include "DivideView.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "DivideLayer.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;

struct FDividePiece
{
    FTransform Original;
    UInstancedStaticMeshComponent* Batch = nullptr;
    int32 Index = INDEX_NONE;
};

UCLASS(Abstract)
class TORNADOINC_API ADivideLayer : public AActor
{
    GENERATED_BODY()
public:
    ADivideLayer();
    bool HasSurface() const;

protected:
    FDividePiece Place(FVector Center, FVector Size, uint32 RGB, FRotator Rotation = {},
        int32 Detail = 0, float Glow = 0.f, int32 Circuit = 0, bool bFine = false, int32 Shape = 0,
        float Roughness = .45f, float Metal = .05f);
    void SetPiece(const FDividePiece& Piece, const FTransform& Pose);
    void SetLayerState(bool bWest, bool bEast, bool bHigh);
    void FlushPieces();

private:
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Surface;

    struct FFinish
    {
        uint32 RGB;
        int32 Detail;
        int32 Circuit;
        int32 Shape;
        bool bFine;
        float Glow;
        float Roughness;
        float Metal;
        bool operator==(const FFinish&) const = default;
        friend uint32 GetTypeHash(const FFinish& F)
        {
            uint32 H = HashCombineFast(F.RGB, uint32(F.Detail + 16 * F.Circuit + 64 * F.Shape + 256 * F.bFine));
            H = HashCombineFast(H, GetTypeHash(F.Glow));
            H = HashCombineFast(H, GetTypeHash(F.Roughness));
            return HashCombineFast(H, GetTypeHash(F.Metal));
        }
    };
    // Registered actor components own their meshes and dynamic materials.
    struct FBatch
    {
        UInstancedStaticMeshComponent* Instances;
        UMaterialInstanceDynamic* Material;
    };
    TMap<FFinish, FBatch> Groups;
    TSet<UInstancedStaticMeshComponent*> Dirty;
    bool bWestLit = true;
    bool bEastLit = true;
    bool bDetailed = true;
};
