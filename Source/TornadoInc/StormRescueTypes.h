#pragma once

#include "CoreMinimal.h"

namespace StormRoad
{
    constexpr int32 Population = 12;
    constexpr double Lane = 560.;
    constexpr double Stops[] = {-4100., -1550.};
    inline const FVector Refuge(8550., 1790., 0.);
    inline const FVector Door(221., 126., 0.);
    inline FVector Cellar(int32 Index) { return {Stops[Index] - 440., 1080., 9.}; }
    inline float Speed(double Distance, float Radius, float Power)
    {
        return Radius > 0 ? 84.f * Power * FMath::Max(0.f, 1.f - FMath::Square(float(Distance / Radius))) : 0.f;
    }
}

// Valid for a single game step. Fallen entries are storefront centers at the eaves.
struct FStormHazards
{
    FVector Ground = FVector::ZeroVector;
    float Radius = 0;
    float Power = 0;
    TConstArrayView<FVector> Fallen;
    float Wind(FVector Point) const { return StormRoad::Speed(FVector::Dist2D(Point, Ground), Radius, Power); }
};

enum class EStormJourney : uint8 { Waiting, Boarding, Aboard, Escaping, Exiting, Sheltered };

struct FStormPerson
{
    EStormJourney State = EStormJourney::Waiting;
    FVector Feet = FVector::ZeroVector;
    double Yaw = 0;
    double Distance = 0; // Cumulative stride distance in cm.
    float Speed = 0; // cm/s
    float Alert = 0; // [0,1] shielding blend
};

struct FStormCoach
{
    FVector Position = FVector::ZeroVector; // pavement level, facing local +X
    double Yaw = 0;
    double Distance = 0;
    float Speed = 0;
    float Steering = 0; // degrees
    float Open = 0; // [0,1] door travel
    bool bBraking = false;
    bool bWindHold = false;
    bool bBlocked = false;
    bool bDetour = false;
    FVector Entrance() const { return Position + FRotator(0, Yaw, 0).RotateVector(StormRoad::Door); }
};
