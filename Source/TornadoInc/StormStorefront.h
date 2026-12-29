#pragma once

#include "CoreMinimal.h"

namespace StormStorefront
{
    enum class ERole : uint8 { Base, Roof, Wall, Deck };

    struct FPart
    {
        ERole Role = ERole::Base;
        int32 Bay = 0; // West to east, 0..3.
        int32 Row = 0; // Front to back, 0..2.
        FVector Pivot = FVector::ZeroVector; // World hinge, shared by all fittings in this group.
        FVector Inward = FVector::ZeroVector; // Horizontal unit vector for wall folds.
        bool bPrimary = false; // One structural panel per roof group.
    };

    struct FSite
    {
        FVector Center; // World floor center
        double Width;
        double Height;
        double Side; // +1 for positive Y lots. Front at Center.Y - Side * 900.
    };

    using FEmit = TFunctionRef<void(const FPart&, FVector, FVector, uint32, FRotator, bool)>;
    void Build(const FSite& Site, uint32 Color, FEmit Emit);
    FTransform Pose(const FSite& Site, const FPart& Part, const FTransform& Rest,
                    int32 FirstBay, float PeelTime, float FallTime);
}
