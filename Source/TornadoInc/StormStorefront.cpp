#include "StormStorefront.h"

namespace StormStorefront
{
void Build(const FSite& Site, uint32 Color, FEmit Emit)
{
    // Work in a common shop plan. Local Y runs away from the street on both sidewalks.
    constexpr uint32 Iron = 0x3d4649, Glass = 0x293d47, Bone = 0xd5ceb7, Wood = 0x76533d;
    constexpr uint32 Tin = 0x808c90, Rust = 0x984133, Yellow = 0xffbf35;
    const double Span = Site.Width * .25;
    const double H = Site.Height;
    const bool bTall = H > 650.;
    const bool bWest = Site.Center.X < 0.;
    const int32 Door = bWest == (Site.Side > 0.) ? 1 : 2;
    const uint32 Canvas = bTall ? (bWest ? Rust : 0x38554d) :
        H > 500. ? (bWest ? 0x90552c : 0x435164) : (Site.Side > 0. ? 0x466360 : Rust);
    const uint32 Membrane = bTall ? 0x595c58 : H > 500. ? 0x77756a : 0x666e71;
    auto World = [&](double X, double Y, double Z)
    {
        return Site.Center + FVector(X, Site.Side * Y, Z);
    };
    FPart Part;
    auto Box = [&](double X, double Y, double Z, FVector Size, uint32 Finish,
                   bool bStrap = false, double Slope = 0.)
    {
        Emit(Part, World(X, Y, Z), Size, Finish, FRotator(0, 0, Site.Side * Slope), bStrap);
    };
    // The first instance is the foundation retained by the camera cutaway.
    Box(0, 0, -4, {Site.Width, 1800, 32}, Iron);
    for (int32 Bay = 0; Bay < 4; ++Bay)
    {
        const double X = (Bay - 1.5) * Span;
        const bool bOuter = Bay == 0 || Bay == 3;
        const double StrapX = X + (Bay == 0 ? -1. : 1.) * (Span * .5 - 32.);
        for (int32 Row = 0; Row < 3; ++Row)
        {
            const double Y = (Row - 1) * 600.;
            Part = {ERole::Roof, Bay, Row, World(X, Y + 300., H + 12.), FVector::ZeroVector, true};
            Box(X, Y, H + 6., {Span - 1., 599, 12}, Membrane);
            Part.bPrimary = false;
            // Narrow battens bridge the panel joints. Fittings follow their parent roof.
            if (Bay > 0) Box(X - Span * .5 + 6., Y, H + 14., {12, 599, 4}, Tin);
            if (Row != 1)
                Box(X, Y + (Row == 0 ? -294. : 294.), H + 9., {Span - 2., 19, 30}, Bone);
            if (bOuter)
            {
                Box(X + (Bay == 0 ? -1. : 1.) * (Span * .5 - 8.), Y, H + 9., {17, 576, 29}, Bone);
                Box(StrapX, Y, H + 16., {32, 598, 8}, Iron, true);
                if (Row == 0) Box(StrapX, -897., H + 8., {32, 42, 23}, Iron, true);
            }
            if (Row == 2 && Bay == Door)
            {
                // Short rooftop package unit with a recessed fan well and guard bars.
                Box(X, 740, H + 47., {240, 201, 70}, Tin);
                Box(X, 740, H + 84., {198, 161, 4}, Iron);
                for (int32 Bar = -2; Bar <= 2; ++Bar)
                    Box(X + Bar * 37., 740, H + 88., {7, 165, 4}, Tin);
            }
            Part = {ERole::Deck, Bay, Row, World(X, Y, H - 14.)};
            Box(X - Span * .5 + 10., Y, H - 14., {22, 598, 28}, Wood);
            if (Bay == 3) Box(X + Span * .5 - 10., Y, H - 14., {22, 598, 28}, Wood);
            if (H > 500.) Box(X, Y, H - 10., {10, 600, 20}, Wood);
            Box(X, Y - 289., H - 14., {Span - 3., 24, 26}, Wood);
            if (Row == 2) Box(X, Y + 289., H - 14., {Span - 3., 24, 26}, Wood);
            if (bTall)
            {
                Part.Pivot = World(X, Y, 396);
                Box(X, Y, 394.5, {Span - 1., 599, 21}, Wood);
            }
        }

        // The front glazing sits behind the piers. Split the upper floor at the sill plate.
        const double Head = bTall ? 384. : H - 20.;
        Part = {ERole::Wall, Bay, 0, World(X, -880, 12), FVector(0, Site.Side, 0)};
        Box(X, -879, (Head + 302.) * .5, {Span - 4., 38, Head - 302.}, Color);
        Box(X, -865, 175, {Span - 24., 10, 254}, Glass);
        Box(X, -883, 30, {Span - 23., 39, 36}, Color);
        Box(X, -895, 49, {Span - 26., 36, 10}, Bone);
        Box(X, -882, 244, {Span - 28., 29, 10}, Bone);
        for (int32 Edge : {-1, 1})
            Box(X + Edge * (Span * .5 - 8.), -881, (Head + 12.) * .5, {16, 52, Head - 12.}, Bone);
        if (Bay == Door)
        {
            Box(X, -890, 128, {140, 29, 232}, Wood);
            Box(X, -907, 146, {114, 8, 166}, Glass);
            Box(X + 48., -915, 114, {6, 9, 39}, Tin);
        }
        else Box(X, -878, 175, {8, 26, 254}, Bone);
        Box(X, -901, Head - 12., {Span - 2., 32, 19}, Bone);

        // Individual fabric bays have a rolled valance and alternating broad or pin stripes.
        const double Stripe = bTall ? 11. : H > 500. ? 44. : 72.;
        Box(X, -963, 341, {Span - 5., 155, 12}, Canvas, false, -12.);
        Box(X, -1037, 308, {Span - 5., 10, 38}, Canvas);
        for (int32 Rib : {-1, 0, 1})
        {
            const double U = X + Rib * Span / 3.;
            Box(U, -964.5, 348., {Stripe, 155, 3}, Bone, false, -12.);
            Box(U, -1043, 308, {Stripe, 3, 38}, Bone);
        }
        const double StrapTop = bTall ? 405. : H;
        if (bOuter) Box(StrapX, -912, (12. + StrapTop) * .5, {32, 13, StrapTop - 12.}, Iron, true);
        if (bTall)
        {
            Part.Pivot = World(X, -880, 405);
            Box(X, -879, 452, {Span, 36, 94}, Color);
            Box(X, -879, (H - 20. + 699.) * .5, {Span, 36, H - 20. - 699.}, Color);
            Box(X, -866, 599, {Span - 56., 12, 200}, Glass);
            for (int32 Edge : {-1, 1})
                Box(X + Edge * (Span * .5 - 15.), -880, 599, {30, 39, 200}, Color);
            Box(X, -891, 499, {Span - 40., 36, 13}, Bone);
            Box(X, -881, 626, {Span - 60., 21, 9}, Bone);
            Box(X, -883, 599, {12, 27, 200}, Bone);
            if (bOuter) Box(StrapX, -912, (H + 405.) * .5, {32, 13, H - 405.}, Iron, true);
        }
        if (bOuter) Box(StrapX, -918, H - 53., {46, 14, 59}, Yellow, true);

        for (int32 Level = 0; Level <= int32(bTall); ++Level)
        {
            const double Bottom = Level ? 405. : 12.;
            const double Top = Level ? H - 20. : Head;
            const double Mid = (Top + Bottom) * .5;
            Part = {ERole::Wall, Bay, 2, World(X, 880, Bottom), FVector(0, -Site.Side, 0)};
            Box(X, 880, Mid, {Span, 36, Top - Bottom}, Color);
            if (!Level) Box(X, 901, Top - 42., {Span - 3., 12, 19}, Tin);
            if (!Level && Bay == Door)
            {
                Box(X, 904, 146, {249, 18, 268}, Iron);
                for (int32 Rail = 1; Rail < 5; ++Rail)
                    Box(X, 916, 12. + Rail * 54., {235, 7, 6}, Tin);
            }
            if (!bOuter) continue;
            const double End = Bay == 0 ? -1. : 1.;
            const double Wall = End * (Site.Width * .5 - 18.);
            for (int32 Row = 0; Row < 3; ++Row)
            {
                const double Y = (Row - 1) * 600.;
                Part = {ERole::Wall, Bay, Row, World(Wall, Y, Bottom), FVector(-End, 0, 0)};
                if (Level)
                {
                    // A pair of recessed vents above the shop windows.
                    Box(Wall, Y, Mid, {35, 600, Top - Bottom}, Color);
                    if (Row != 1)
                    {
                        Box(Wall + 19. * End, Y, Mid, {11, 161, 124}, Iron);
                        Box(Wall + 24. * End, Y, Mid, {12, 161, 12}, Bone);
                    }
                    continue;
                }
                const double Sill = Bottom + 120.;
                Box(Wall, Y, (Bottom + Sill) * .5, {35, 600, Sill - Bottom}, Color);
                Box(Wall, Y, (Sill + 150. + Top) * .5, {35, 600, Top - Sill - 150.}, Color);
                for (int32 Pier : {-1, 1})
                    Box(Wall, Y + Pier * 215., Sill + 75., {35, 170, 150}, Color);
                Box(Wall - 14. * End, Y, Sill + 75., {8, 260, 150}, Glass);
                Box(Wall + 14. * End, Y, Sill, {30, 291, 12}, Bone);
                Box(Wall, Y, Sill + 75., {27, 9, 150}, Bone);
                Box(Wall + 21. * End, Y - 254., Mid, {11, 15, Top - Bottom}, Tin);
            }
            for (int32 Row = 0; Row < 2; ++Row)
            {
                const double Y = (Row - .5) * 600.;
                Part = {ERole::Wall, Bay, Row, World(End * Span, Y, Bottom), FVector(-End, 0, 0)};
                Box(End * Span, Y, Mid, {24, 24, Top - Bottom}, Wood);
            }
        }
    }
}
}
