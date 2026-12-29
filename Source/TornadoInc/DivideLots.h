#pragma once

#include "DivideLayer.h"
#include "DivideLots.generated.h"

UCLASS()
class TORNADOINC_API ADivideLots : public ADivideLayer
{
    GENERATED_BODY()
public:
    void Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TArray<FDivideLight>& Lights);
    int32 FallenSites() const { return Fallen; }
    int32 LitSites() const { return Lit; }
    int32 Cutaways() const { return Cut; }
    float ShutterTravel() const { return Travel; }

protected:
    virtual void BeginPlay() override;

private:
    enum class EMotion : uint8 { Wall, Truss, Sheet, Gate, Armor, Fragment };

    // One joint carries a complete bay, including its panes, trim and lamps.
    struct FSection
    {
        EMotion Motion;
        int32 Site;
        int32 Pattern;
        int32 Mount = INDEX_NONE;
        FVector Anchor;
        FVector Inward;
        FBox Bounds{ForceInit};
        TArray<FDividePiece> Parts;
        TArray<FDividePiece> Bulbs;
        FTransform LastPose = FTransform::Identity;
        bool bWasCut = false;
        bool bWasDark = false;
    };
    TArray<FSection> Sections;
    int32 Fallen = 0;
    int32 Lit = 0;
    int32 Cut = 0;
    float Travel = 0.f;

    void BuildSite(int32 Site);
    FSection& Joint(int32 Site, EMotion Motion, FVector Anchor, FVector Inward);
    void Part(FSection& Group, FVector Center, FVector Size, uint32 Color, int32 Detail = 0,
              FRotator Rotation = {}, bool bFine = false, int32 Shape = 0, float Glow = 0.f);
    static FTransform Animate(const FSection& Group, const Divide::FRun& Run);
};
