#include "StormStorefront.h"

namespace StormStorefront
{
namespace
{
    double Ease(double Time, double Duration)
    {
        const double T = FMath::Clamp(Time / Duration, 0., 1.);
        return T * T * (3. - 2. * T);
    }

    // One short rebound after landing. Solve from the available drop, so the
    // upper floor in a tall shop takes longer to hit than the mezzanine.
    double Drop(double Height, double Time)
    {
        if (Time <= 0.) return 0.;
        const double Impact = FMath::Sqrt(Height / 490.);
        if (Time < Impact) return 490. * Time * Time;
        const double T = Time - Impact;
        return Height - FMath::Max(0., 490. * T * (.16 * Impact - T));
    }

    FTransform Around(const FTransform& Rest, const FVector& Pivot, const FVector& Destination, const FQuat& Turn)
    {
        return FTransform(Turn * Rest.GetRotation(), Destination + Turn.RotateVector(Rest.GetLocation() - Pivot),
                          Rest.GetScale3D());
    }
}

FTransform Pose(const FSite& Site, const FPart& Part, const FTransform& Rest,
                int32 FirstBay, float PeelTime, float FallTime)
{
    if (Part.Role == ERole::Base || FirstBay == INDEX_NONE) return Rest;
    const double Offset = FMath::Abs(Part.Bay - FirstBay);
    const int32 Pattern = (Part.Bay * 3 + FirstBay + (Site.Side > 0. ? 1 : 0)) % 4;
    const double Bias = Pattern - 1.5;
    const bool bTall = Site.Height > 650.;
    const double Fall = FallTime - Offset * .045;
    if (Part.Role == ERole::Wall)
    {
        // A wall, its glass, awning and any straps turn about one sill. The
        // upper sill also drops as the intermediate floor loses support.
        const bool bUpper = Part.Pivot.Z > 300.;
        const bool bSide = Part.Inward.X != 0.;
        const double T = Fall - .044 * Part.Row - (bSide ? .04 : 0.);
        if (T <= 0.) return Rest;
        const double Duration = .81 + .032 * Bias + (bUpper ? .09 : 0.);
        const double Progress = FMath::Min(1., T / Duration);
        const double Bounce = FMath::Max(0., (T - Duration) * (Duration + .16 - T));
        // Some bays catch on a fallen neighbor instead of folding flat.
        const double Catch = Pattern == 1 ? 9. : Pattern == 3 ? 5. : 0.;
        const double Angle = (87. + Bias - Part.Row - Catch) * Progress * Progress - 480. * Bounce;
        const double Shift = Ease(T, Duration);
        FVector Sill = Part.Pivot + Part.Inward * ((bUpper ? 95. : 24. + 31. * Pattern) * Shift);
        Sill.Z += bUpper ? -Drop(Part.Pivot.Z - 123., T - .18) : (bSide ? 27. : 31.) * Shift;
        const FVector Axis = FVector::CrossProduct(FVector::UpVector, Part.Inward);
        const FQuat Fold(Axis, FMath::DegreesToRadians(Angle));
        double Twist = Bias * 3. + Part.Row - 1.;
        if (!bSide)
        {
            // The outer wall tips skew toward the middle of the lot.
            const double Direction = Part.Bay < 2 ? -Part.Inward.Y : Part.Inward.Y;
            Twist = Direction * ((bUpper ? 3. : 7.) + Pattern * 3.);
        }
        const FQuat Skew(FVector::UpVector, FMath::DegreesToRadians(Twist * Shift));
        return Around(Rest, Part.Pivot, Sill, Skew * Fold);
    }

    // The floor below the roof follows its own shorter arc.
    const bool bFloor = Part.Role == ERole::Deck && Part.Pivot.Z < Site.Height - 50.;
    const double Level = bFloor ? 396. : Site.Height - 14.;
    const double Land = (bFloor ? 92. : bTall ? 165. : 99.) + Bias * 4.;
    const double Descent = Drop(Level - Land, Fall - (bFloor ? .18 : .245));
    const double Drift = Descent / (Level - Land);
    const FVector Origin(Part.Pivot.X, Site.Center.Y, Level);
    const FVector Shift(12. * Bias * Drift, -Site.Side * (24. + 17. * Bias) * Drift, -Descent);
    const FQuat Spin(FVector::UpVector, FMath::DegreesToRadians(Bias * 1.85 * Drift));
    if (Part.Role == ERole::Deck)
        return Descent > 0. ? Around(Rest, Origin, Origin + Shift, Spin) : Rest;

    // Wind lifts the leading lip, then buckles the next two seams. Resolve
    // hinges from back to front so each moving joint carries the next one.
    const double T = PeelTime - Offset * .088;
    if (T <= .115 * Part.Row && Descent == 0.) return Rest;
    const double Settle = Ease(Fall, .85);
    auto Lift = [&](double Age, double Maximum, double End)
    {
        return Maximum * Ease(Age, .32) + (End - Maximum) * Ease(Age - .32, .43);
    };
    const double Rear = Lift(T - .23, 9. + Bias * 2., .7);
    const double Middle = Rear + Lift(T - .115, 25. + Bias * 4., FMath::Lerp(6. + Bias * 3., .8, Settle));
    const FVector Axis(-Site.Side, 0., 0.);
    const FQuat BackTurn(Axis, FMath::DegreesToRadians(Rear));
    const FQuat MidTurn(Axis, FMath::DegreesToRadians(Middle));
    FQuat Hinge = BackTurn;
    FVector Joint(Part.Pivot.X, Site.Center.Y + Site.Side * 900., Site.Height + 12.);
    if (Part.Row < 2)
    {
        const double Slide = Ease(T - .21, .58);
        Joint += BackTurn.RotateVector(FVector(0., Site.Side * (-600. + (155. + 44. * Bias) * Slide), 24. * Slide));
        Hinge = MidTurn;
        if (Part.Row == 0)
        {
            const double Snap = Ease(T, .69 + Bias * .03);
            const double Spring = Ease(T - .74, .09) - Ease(T - .83, .17);
            const double Angle = FMath::Lerp(171. - Bias * 4., 178., Settle) * Snap - 6. * Spring;
            Joint += MidTurn.RotateVector(FVector(0., -Site.Side * 600., 24. * Snap));
            Hinge = MidTurn * FQuat(Axis, FMath::DegreesToRadians(Angle));
        }
    }
    if (Descent == 0.) return Around(Rest, Part.Pivot, Joint, Hinge);

    // The folded pair slides off its joists independently of the rear panel.
    // Turn each packet about its own center, keeping the two leaves together.
    // The deeper the slide, the more of the broken frontage it covers.
    struct FLanding { double Slide, Yaw, Bank; };
    static constexpr FLanding Landings[] = {
        {535., -24., -9.}, {83., 15., 5.}, {390., 29., 8.}, {216., -12., -6.}
    };
    const auto& Landing = Landings[Pattern];
    const bool bRear = Part.Row == 2;
    const double CenterY = bRear ? 600. : 155. + 44. * Bias;
    const FVector Hub(Part.Pivot.X, Site.Center.Y + Site.Side * CenterY, Site.Height + (bRear ? 12. : 50.));
    const double Yaw = bRear ? -.47 * Landing.Yaw : Landing.Yaw;
    const double Bank = bRear ? -.52 * Landing.Bank : Landing.Bank;
    const double Free = Ease(Fall - .26, FMath::Sqrt((Level - Land) / 490.));
    const double Inset = Part.Bay == 0 ? 1. : Part.Bay == 3 ? -1. : 0.;
    const double Lateral = Inset != 0. ? Inset * (bRear ? 30. : 86.) : Bias * 64.;
    const double Slide = bRear ? 54. + 30. * Pattern : Landing.Slide;
    const double Sink = bRear ? 0. : bTall ? 40. : 15.;
    const FVector Travel(Lateral * Free, -Site.Side * Slide * Free, -Descent - Sink * Drift);
    const FQuat Swivel(FVector::UpVector, FMath::DegreesToRadians(Site.Side * Yaw * Free));
    const FQuat Slump(Axis, FMath::DegreesToRadians(Bank * Drift));
    const FQuat Turn = Swivel * Slump;
    return Around(Rest, Part.Pivot, Hub + Travel + Turn.RotateVector(Joint - Hub), Turn * Hinge);
}
}
