#include "DivideLots.h"

namespace DivideCollapse
{
    constexpr double Floor = 318.;

    FTransform About(FVector Pivot, FVector At, FQuat Turn, FVector Scale = FVector::OneVector)
    {
        return FTransform(Turn, At - Turn.RotateVector(Pivot * Scale), Scale);
    }

    // Ballistic launch and a short rebound, sampled analytically so a hitch,
    // a pause or a quality change never starts a second piece trajectory.
    double Arc(double Start, double End, double Speed, double Age, double& Phase)
    {
        const double Impact = (Speed + FMath::Sqrt(Speed * Speed + 1960. * (Start - End))) / 980.;
        Phase = FMath::Clamp(Age / Impact, 0., 1.);
        if (Age < Impact) return Start + Age * (Speed - 490. * Age);
        const double Bounce = Age - Impact;
        return End + 490. * FMath::Max(0., Bounce * (.19 - Bounce));
    }
}

FTransform ADivideLots::Animate(const FSection& Group, const Divide::FRun& Run)
{
    using namespace DivideCollapse;
    const auto& Building = Run.Damage.Structures[Group.Site];
    const auto Elapsed = [&](int At) { return At > 0 ? (Run.Tick - At) * Divide::Dt : -1.; };
    const FVector Pivot = Group.Anchor;
    const double Seed = Group.Pattern * .01;
    const double Bias = Seed * 2. - 1.;
    const double Age = Elapsed(Building.FallTick) - Seed * .18;
    const bool bGate = Group.Motion == EMotion::Gate;
    const bool bPlate = Group.Motion == EMotion::Armor;
    if (bGate || bPlate)
    {
        // Freeze each wing at its own failure, even if power later returns
        // to the other wing. The transfer tick itself counts as powered.
        int Last = Run.Damage.ShutterTicks;
        if (Building.FallTick)
        {
            int PoweredTicks = Building.FallTick;
            const int Outage = Run.Damage.Structures[Divide::EastFeeder].FallTick;
            if (Outage && Outage <= Building.FallTick)
            {
                const int Blackout = Building.FallTick - Outage + 1;
                const bool bRestored = Run.Damage.FirstFeeder == Divide::EastFeeder &&
                    Run.Damage.Reserve == Divide::EReserve::Restored;
                PoweredTicks -= bRestored ? FMath::Min(Blackout, Divide::FDamage::TransferDuration) : Blackout;
            }
            Last = FMath::Min(Last, PoweredTicks);
        }
        const double T = double(Last) / Divide::FDamage::ShutterDuration;
        const double Extension = .035 + .965 * T;
        const FVector Scale = bGate ? FVector(1., 1., Extension) : FVector(1., Extension, 1.);
        return About(Pivot, Pivot, FQuat::Identity, Scale);
    }
    if (Group.Motion == EMotion::Sheet)
    {
        const bool bPeel = Group.Site < Divide::WestFeeder;
        const double Tear = (bPeel ? Elapsed(Building.RoofTick) : Elapsed(Building.FallTick)) - .26 * Seed;
        const double Side = Group.Inward.Y;
        const double Direction = Divide::Sites[Group.Site].Y > 0. ? -1. : 1.;
        const double Strain = FMath::SmoothStep(.4, 1., Building.Stress);
        const double Lift = bPeel ? 8. + Seed * 12. : 3.;
        if (Tear < 0.)
        {
            const double Amount = (bPeel ? Building.RoofTick : Building.FallTick) ? 1. : Strain;
            return About(Pivot, Pivot, FQuat(FVector::ForwardVector,
                FMath::DegreesToRadians(Side * Lift * Amount)));
        }
        const double Release = FMath::SmoothStep(0., .34, Tear);
        const double Time = FMath::Max(0., Tear - .34);
        double Phase = 0.;
        FVector At = Pivot;
        const double Speed = bPeel ? 175. + 695. * Seed : 0.;
        At.Z = Arc(Pivot.Z, Floor + 57. + 96. * Seed, Speed, Time, Phase);
        const double Drift = FMath::SmoothStep(0., 1., Phase);
        // The outer lip lifts about the ridge, then the loose section curves
        // toward the warehouse avenue. Avoid spilling onto live traffic lanes.
        At.X += (bPeel ? 430. : 85.) * Bias * FMath::Sin(UE_DOUBLE_PI * Phase);
        At.Y += (bPeel ? Direction * (380. + 1280. * Seed) : -Side * 350.) * Drift;
        const double Fold = FMath::Lerp(Lift + (bPeel ? 45. : 9.) * Release,
            (bPeel ? 19. : 5.) + 9. * Bias, Drift);
        const FQuat Pitch(FVector::ForwardVector, FMath::DegreesToRadians(Side * Fold));
        const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians((bPeel ? 75. : 10.) * Bias * Drift));
        return About(Pivot, At, Yaw * Pitch);
    }
    if (Age <= 0.) return FTransform::Identity;
    if (Group.Motion == EMotion::Wall)
    {
        const double T = FMath::Clamp(Age / (.81 + .32 * Seed), 0., 1.);
        const double Swing = T * T;
        const FVector Axis = FVector::CrossProduct(FVector::UpVector, Group.Inward);
        const double Degrees = Group.Pattern % 6 ? 67. + 22. * Seed : 22. + 26. * Seed;
        const FQuat Turn(Axis, FMath::DegreesToRadians(Degrees * Swing));
        return About(Pivot, Pivot + FVector(0., 0., 27. * Swing), Turn);
    }
    const bool bChip = Group.Motion == EMotion::Fragment;
    const double Speed = bChip ? 280. + Seed * 780. : 0.;
    double Phase = 0.;
    FVector At = Pivot;
    At.Z = Arc(Pivot.Z, Floor + (bChip ? 18. : 101.) + 64. * Seed, Speed, Age, Phase);
    At += Group.Inward * (bChip ? 1170. * Seed : 196. * Bias) * Phase;
    At.X += (bChip ? 370. : 115.) * Bias * Phase;
    const double Spin = bChip ? 665. : 24.;
    const FRotator Turn(Phase * Bias * (bChip ? 320. : 3.), Bias * Spin * Phase,
                       (bChip ? 355. : 7.) * Bias * Phase);
    return About(Pivot, At, Turn.Quaternion());
}

void ADivideLots::Present(const Divide::FRun& Run, const FVector& Eye, bool bHigh, TArray<FDivideLight>& Lights)
{
    SetLayerState(Run.Damage.WestPowered, Run.Damage.EastPowered, bHigh);
    const FVector Contact = DivideView::Contact(Run.Ground);
    Travel = float(Run.Damage.ShutterTicks) / Divide::FDamage::ShutterDuration;
    Cut = Fallen = Lit = 0;
    for (int32 Site = 0; Site < int32(Divide::Sites.size()); ++Site)
    {
        Fallen += Run.Damage.Structures[Site].Stage == 2;
        Lit += Run.Damage.Powered(Site);
    }
    for (FSection& Group : Sections)
    {
        const auto& Building = Run.Damage.Structures[Group.Site];
        const bool bDark = !Run.Damage.Powered(Group.Site);
        const bool bAbsent = Group.Motion == EMotion::Fragment && !Building.FallTick;
        FTransform Pose = bAbsent ? FTransform::Identity : Animate(Group, Run);
        // Mounts precede their shutters in the array and have unit scale.
        const FSection* Mount = Group.Mount == INDEX_NONE ? nullptr : &Sections[Group.Mount];
        if (Mount) Pose *= Mount->LastPose;
        // Keep the cutout local to the crossing ray. Adjacent rafters and
        // bays still show the stage of damage around the player.
        const FBox Bounds = Group.Bounds.TransformBy(Pose).ExpandBy(57.);
        const bool bObscures = !bAbsent && FMath::LineBoxIntersection(Bounds, Eye, Contact, Contact - Eye);
        const bool bHide = bAbsent || bObscures || (Mount && Mount->bWasCut);
        Cut += bObscures;
        if (!bHide && !bDark && !Group.Bulbs.IsEmpty() && Group.Motion == EMotion::Wall)
        {
            const auto& Lamp = Group.Bulbs.Last();
            Lights.Add({Pose.TransformPosition(Lamp.Original.GetLocation()),
                        DivideView::Tint(0xffb357) * 1.4f, 128.f});
        }
        if (bHide == Group.bWasCut && bDark == Group.bWasDark && Pose.Equals(Group.LastPose, 1.e-6)) continue;
        Group.bWasCut = bHide;
        Group.bWasDark = bDark;
        Group.LastPose = Pose;
        auto Set = [&](const FDividePiece& PartRef, bool bHidePiece)
        {
            FTransform Result = PartRef.Original * Pose;
            if (bHidePiece) Result.SetScale3D(FVector(.0001));
            SetPiece(PartRef, Result);
        };
        for (const auto& Piece : Group.Parts) Set(Piece, bHide);
        for (const auto& Bulb : Group.Bulbs) Set(Bulb, bHide || bDark);
    }
    FlushPieces();
}
