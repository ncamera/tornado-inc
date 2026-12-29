#pragma once

#include "DivideLayer.h"
#include "DivideFleet.generated.h"

UCLASS()
class TORNADOINC_API ADivideFleet : public ADivideLayer
{
    GENERATED_BODY()
public:
    void Present(const Divide::FRun& Run, bool bHigh, TArray<FDivideLight>& Lights);
    int32 MovingLights() const { return Headlamps; }

protected:
    virtual void BeginPlay() override;

private:
    struct FVehicle
    {
        TArray<FDividePiece> Parts;
        TArray<FDividePiece> Brakes;
        bool bVisible = false;
        bool bStopped = false;
        FTransform Pose;
    };
    TArray<FVehicle> Vehicles;
    struct FGate
    {
        TArray<FDividePiece> Barricade;
        TArray<FDividePiece> Beacon;
        Divide::EClosure Last = Divide::EClosure::Open;
    };
    FGate Gates[2];
    TArray<FDividePiece> StopSignal;
    TArray<FDividePiece> GoSignal;
    TArray<FDividePiece> EmergencySignal;
    int32 Headlamps = 0;
    int32 Signal = -1;
    void BuildVehicle(FVehicle& Car, int32 Id);
    void ShowGroup(const TArray<FDividePiece>& Parts, const FTransform& Pose, bool bShow);
};
