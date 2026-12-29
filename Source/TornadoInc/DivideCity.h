#pragma once

#include "DivideLayer.h"
#include "DivideCity.generated.h"

class UPointLightComponent;

// Static district geometry is separate from destructible sites and moving vehicles.
UCLASS()
class TORNADOINC_API ADivideCity : public ADivideLayer
{
    GENERATED_BODY()
public:
    ADivideCity();
    void Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TArray<FDivideLight>& Lights);
    bool BridgeSightlineClear(const FVector& Eye, Divide::FPoint At) const;

protected:
    virtual void BeginPlay() override;

private:
    struct FBlock
    {
        FBox Bounds;
        TArray<FDividePiece> Parts;
        bool bHidden = false;
        bool bRoadbed = false;
        int32 Support = INDEX_NONE;
        void Include(FDividePiece Piece);
        bool Intersects(const FVector& Eye, const FVector& Ground, double Clearance) const;
    };
    struct FSource
    {
        FDivideLight Light;
        int32 Circuit;
        int32 Block = INDEX_NONE;
    };
    struct FPool
    {
        UPointLightComponent* Lamp;
        int32 Circuit;
        bool bFine;
        int32 Block;
    };

    TArray<FBlock> Blocks;
    int32 BridgeBlocks = 0;
    TArray<FSource> Reflections;
    // Actor components are retained by AddInstanceComponent.
    TArray<FPool> Pools;
    FRandomStream Stream{73192};

    void BuildBanks();
    void BuildRoads();
    void BuildBridge();
    void BuildSkyline();
    void Building(double X, double Y, double Width, double Depth, double Height, int32 Circuit);
    void Pool(FVector Position, int32 Circuit, bool bFine, int32 Block = INDEX_NONE);
    void Road(FVector Start, FVector End, double Width, double Offset, FBlock* Span = nullptr);
    void Mast(FVector Base, int32 Circuit);
};
