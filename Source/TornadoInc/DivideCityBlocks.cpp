#include "DivideCity.h"

void ADivideCity::Building(double X, double Y, double Width, double Depth, double Height, int32 Circuit)
{
    constexpr uint32 Coping = 0x859198, Dark = 0x253342, Mechanical = 0x637580;
    constexpr uint32 Roofs[] = {0x455160, 0x576878, 0x696e72};
    constexpr uint32 Glazing[] = {0x354760, 0x314658, 0x485569};
    constexpr uint32 Masonry[] = {0x76554a, 0x615557, 0x82624e};
    const int32 Style = Stream.RandRange(0, 2);
    const uint32 Slate = Roofs[Stream.RandRange(0, 2)];
    const bool bTower = Height > 3200.;
    const bool bLocal = FMath::Abs(X) < 33500. && Y > -20500. && Y < 47000.;
    const double Top = 300. + Height;
    FBlock& B = Blocks.AddDefaulted_GetRef();
    B.Bounds = FBox(FVector(X - Width * .5 - 35., Y - Depth * .5 - 35., 290.),
                    FVector(X + Width * .5 + 35., Y + Depth * .5 + 35., Top + 430.));
    const auto Add = [&](FVector Offset, FVector Size, uint32 Color, int32 Detail = 0, bool bFine = false)
    {
        B.Parts.Add(Place(FVector(X,Y,0) + Offset, Size, Color, {}, Detail, 0, 0, bFine));
    };
    // A dark shell casts the shadow. A separate fitted glazing layer can
    // switch its emission instantly without touching the tower silhouette.
    const double Podium = bTower ? 440. : 285.;
    const uint32 Skin = bTower ? Glazing[Style] : Masonry[Style];
    const float Power = bTower ? (Stream.FRand() < .35f ? 12.f : 6.f) : 3.2f;
    const FVector Center(X, Y, 300. + Height * .5);
    B.Parts.Add(Place(Center, {Width - 16., Depth - 16., Height}, Slate, {}, 4));
    B.Parts.Add(Place(Center + FVector(0,0,Podium*.5), {Width, Depth, Height - Podium},
        Skin, {}, 5, Power, Circuit, false, 0, .24f, .3f));
    Add({0,0,300.+Podium*.5}, {Width+20.,Depth+20.,Podium}, bTower ? Coping : 0x855745, bTower ? 4 : 1);
    Add({0,0,300.+Podium}, {Width+48., Depth+48., 42}, Dark);
    Add({0,0,Top+15.}, {Width+37., Depth+37., 36}, Slate, 4);
    if (bTower)
    {
        // A recessed mechanical crown and setbacks break up the skyline.
        const double Setback = .53 + Style * .13;
        Add({0,0,Top+190.}, {Width*Setback, Depth*.63, 315}, Mechanical, 2);
        Add({0,0,Top+350.}, {Width*Setback+21., Depth*.65, 31}, Slate);
        if (Style == 1)
            B.Parts.Add(Place({X,Y,Top+331.}, {Width*Setback+24., Depth*.65, 15}, 0xffc790, {}, 0, 1.f, Circuit));
        if (bLocal)
        {
            for (int32 Side : {-1,1})
            {
                Add({0, Side * Depth * .5, Top+70.}, {Width, 29, 84}, Coping);
                for (int32 Corner : {-1,1})
                    Add({Corner * Width*.5, Side * Depth*.5, Top-Height*.5}, {47,47,Height+140.}, Coping);
            }
            if (Y < 27000.)
            {
                for (double H : {.48, .8})
                    Reflections.Add(FSource{{FVector(X, Y-Depth*.5, 300.+Height*H),
                        FLinearColor(1.0f,.65f,.31f) * (Power/12.f), 520.f}, Circuit, Blocks.Num()-1});
            }
        }
        if (Height > 8200.)
        {
            Add({0,0,Top+778}, {33,33,920}, Mechanical, 0, true);
            B.Parts.Add(Place({X,Y,Top+1250.}, {34,34,28}, 0xff4135, {}, 0, 3.f, Circuit, true));
        }
    }
    if (!bLocal) return;

    if (!bTower)
    {
        // Rooftop stairwells, ducts and pilasters distinguish the short brick blocks.
        Add({Width*.31,Depth*.24,Top+175.}, {Width*.27,Depth*.3,290}, Skin, 1);
        Add({Width*.31,Depth*.24,Top+328.}, {Width*.27+26.,Depth*.3+26.,25}, Slate, 4);
        Add({-Width*.11,Depth*.24,Top+66.}, {Width*.56,86,64}, Mechanical, 2, true);
        for (int32 Bay = -2; Bay <= 2; ++Bay)
            for (int32 Sign : {-1,1})
                Add({Bay*Width*.237,Sign*Depth*.5,300.+Height*.5}, {43,53,Height}, Skin, 1, true);
    }

    for (int32 Face : {-1,1})
    {
        Add({Face*Width*.5,0,Top+57}, {29,Depth+22,69}, Mechanical, 0, true);
        Add({0,Face*Depth*.5,Top+57}, {Width+22,29,69}, Mechanical, 0, true);
        // Service doors, shop lights and metal awnings below the window grid.
        for (int32 Bay = -1; Bay <= 1; ++Bay)
        {
            const double Front = Face * (Depth * .5 + 15.);
            const double Offset = Bay*Width*.28;
            Add({Offset,Front,422}, {Width*.23,20,238}, Dark, 2, true);
            B.Parts.Add(Place({X+Offset,Y+Front,543.}, {Width*.23,34,34}, 0xffbc70, {}, 0, 2.f, Circuit));
            Add({Offset,Front+Face*43.,590.}, {Width*.25,145,18}, Mechanical, 2, true);
        }
    }
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const double A = Width * (Index - 1) * .25;
        const double Z = Top + (bTower ? 360. : 40.);
        const double Vent = Depth * Stream.FRandRange(-.19f,.19f);
        Add({A,Vent,Z+58}, {233,156,115}, Mechanical, 2, true);
        Add({A,Vent,Z+119}, {131,118,10}, Dark, 0, true);
        Add({A,Vent+Depth*.09,Z+20}, {45,Depth*.22,44}, Mechanical, 0, true);
    }
}

void ADivideCity::BuildSkyline()
{
    // Reserve the foreground for the twelve structural sites, safe exits and
    // through streets. Taller buildings stand inland on the eastern bank.
    for (int32 I = -15; I <= 15; ++I)
    {
        const double X = I * 4800. + 1200.;
        const double Width = Stream.FRandRange(2850.f,3640.f);
        const double Quay = Divide::Channel(X*.01) * 100.;
        for (int32 J = 0; J < 9; ++J)
        {
            const double Back = 4800. + 4260. * J;
            const double Height = Stream.FRandRange(800.f, J > 3 ? 4750.f : 2150.f);
            const double Depth = Stream.FRandRange(1850.f, 2920.f);
            const double Front = -Back + Stream.FRandRange(-80.f,80.f);
            if (Stream.FRand() < .36f)
            {
                Building(X-960., Front, 1560., Depth, Height, 1);
                Building(X+906., Front, 1490., Depth*.84, Height*.67, 1);
            }
            else
                Building(X, Front, Stream.FRandRange(2120.f,3650.f), Depth, Height, 1);
            const double Rise = Stream.FRandRange(1780.f, J > 2 ? 13100.f : 8680.f);
            Building(X + Stream.FRandRange(-160.f,160.f), 23900.+Back,
                Stream.FRandRange(1930.f,3370.f), Depth, Rise, 2);
        }
        // Set the line of towers back from the curved shore. Leave space for
        // both target wings and two open blocks framing the cable bridge.
        if (I < 0 || I > 2)
        {
            const double Height = Stream.FRandRange(2000.f,8350.f);
            Building(X, Quay + 9100., Width, 2660., Height, 2);
        }
        if (I < -3 || I > 3)
        {
            Building(X, -1390., Width, 2110., Stream.FRandRange(890.f,1850.f), 1);
            Building(X, 1280., Width, 1880., Stream.FRandRange(850.f,1640.f), 1);
        }
        if (I != 1)
        {
            // Preserve the tangent approach, including its outside shoulder.
            const bool bAlongApproach = I >= -3 && I <= 0;
            const double Waterfront = bAlongApproach ? 5150. : Quay - 8200.;
            Building(X, Waterfront, Width, bAlongApproach ? 1200. : 1510.,
                Stream.FRandRange(810.f,1420.f), 1);
        }
    }
    Building(470., 22500., 1900., 2000., 4830., 2);
    Building(11500., 23400., 1920., 1830., 7240., 2);

    // A low-cost silhouette beyond the active grid masks the finite banks.
    for (int32 Side : {-1,1})
    {
        const int32 Circuit = Side < 0 ? 1 : 2;
        Place({Side*129000.,0,145.}, {88000,330000,306}, 0x434e5b, {}, 4);
        for (int32 Row = 0; Row < 14; ++Row)
        {
            const double Offset = 45900. + 7300. * Row;
            for (int32 Column = -22; Column <= 22; ++Column)
            {
                const double X = Column*7120. + Stream.FRandRange(-1350.f,1350.f);
                const double Y = Side*(Offset+Stream.FRandRange(-960.f,960.f)) + (Side > 0 ? 23900. : 0.);
                if (FMath::Abs(X) < 80400. && Row >= 10) continue;
                const double H = Stream.FRandRange(1850.f,Side > 0 ? 16600.f : 10900.f);
                Place({X,Y,295.+H*.5}, {4260,5270,H}, 0x354760, {}, 5, 4.f, Circuit);
            }
        }
        for (int32 Row = 0; Row < 10; ++Row)
            for (int32 Column = -8; Column <= 8; ++Column)
            {
                const double X = Side * (79200. + 6900.*Row);
                const double Y = 12000. + Column*6100.;
                if (Row == 0 && FMath::Abs(Column) <= 1) continue;
                const double H = Stream.FRandRange(2300.f,11400.f);
                Place({X,Y,295.+H*.5}, {Stream.FRandRange(3400.f,5700.f),5140,H}, 0x354760, {}, 5,
                    4.f, Column < 0 ? 1 : 2);
            }
    }

    // Distant boulevards and the streets between city blocks carry the
    // power state all the way to the edge of the aerial view.
    for (int32 Side : {-1,1})
    {
        const int32 Circuit = Side < 0 ? 1 : 2;
        for (int32 I = -15; I < 15; ++I)
        {
            const double X = I * 4800. + 3600.;
            Place({X, Side*21900. + (Side > 0 ? 23900. : 0.),292.},
                {780,37400,15}, 0x343c45, {}, 3, 0, 0, false, 0, .23f);
        }
        for (int32 Row = 0; Row < 9; ++Row)
        {
            const double Y = Side * (6930. + Row * 4260.) + (Side > 0 ? 23900. : 0.);
            Place({0,Y,293.}, {150000,1090,14}, 0x343c45, {}, 3, 0, 0, false, 0, .23f);
            for (int32 Column = -19; Column <= 19; ++Column)
            {
                const double X = Column * 3070.;
                Place({X,Y,302}, {650,12,2}, 0xe9e5cc, {}, 0, 0, 0, true);
                Place({X,Y+520.,856.}, {47,54,33}, 0xffb659, {}, 0, 6.f, Circuit);
                Place({X,Y+520.,575.}, {13,13,555}, 0x334353, {}, 0, 0, 0, true);
                if (Row < 4 && FMath::Abs(X) < 29000. && Column % 3 == 0)
                    Pool({X,Y+420.,735.}, Circuit, true);
            }
        }
        // Short riverside groves leave clear sightlines to the crossing.
        for (int32 N = -26; N <= 26; ++N)
        {
            const double X = N * 1160. + Stream.FRandRange(-165.f,165.f);
            if (FMath::Abs(X - 6000.) < 1350.) continue;
            const double Y = Divide::Channel(X * .01) * 100. + Side * 6630.;
            const FVector Trunk(X,Y,300.);
            Place(Trunk + FVector(0,0,175), {33,37,383}, 0x524642);
            for (int32 Leaf = 0; Leaf < 3; ++Leaf)
            {
                const double Radius = Stream.FRandRange(230.f,345.f);
                const FVector Crown(Leaf * 118. - 118., Stream.FRandRange(-60.f,60.f),
                    Stream.FRandRange(340.f,498.f));
                Place(Trunk + Crown, {Radius, Radius*.86, Radius*1.13}, Leaf ? 0x596939 : 0x314535,
                    {}, 4, 0, 0, Leaf > 0, 2);
            }
        }
    }
}
