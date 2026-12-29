#pragma once

#include "CoreMinimal.h"
#include "DivideRun.h"

struct FDivideLight
{
    FVector Position; // Unreal centimetres
    FLinearColor Color;
    float Width; // Centimetres
};

namespace DivideView
{
    inline FLinearColor Tint(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
    }

    inline double DeckZ(double YMetres)
    {
        return 300. + 580. * FMath::Clamp(FMath::Min(YMetres - 55., 219. - YMetres) / 37., 0., 1.);
    }

    inline FVector Contact(Divide::FPoint At)
    {
        const double ToBank = Divide::HalfRiver - FMath::Abs(At.Y - Divide::Channel(At.X));
        const double Land = 300. * (1. - FMath::SmoothStep(-1., 2., ToBank));
        const double OnDeck = 1. - FMath::SmoothStep(6.5, 10., FMath::Abs(At.X - Divide::Fork.X));
        return {At.X * 100., At.Y * 100., FMath::Lerp(Land, DeckZ(At.Y), OnDeck)};
    }
}
