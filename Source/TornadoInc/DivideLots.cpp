#include "DivideLots.h"

namespace DivideWorks
{
    constexpr uint32 Steel = 0x697d89, Frame = 0x263441, Glass = 0x17283b, Sill = 0x929495;
    constexpr uint32 Timber = 0xbb8e60, Zinc = 0x92a3ac, Amber = 0xffb357, Ivory = 0xffdea3;
    constexpr uint32 Safety = 0xe38c25, Slab = 0x41454a, Concrete = 0xafaea6;
    constexpr uint32 Bricks[] = {0x8c4935, 0xae6448, 0x844231, 0x9f503a};
    constexpr double Floor = 318.;
}

void ADivideLots::BeginPlay()
{
    Super::BeginPlay();
    for (int32 Id = 0; Id < int32(Divide::Sites.size()); ++Id) BuildSite(Id);
}

ADivideLots::FSection& ADivideLots::Joint(int32 Site, EMotion Motion, FVector Anchor, FVector Inward)
{
    FSection& Group = Sections.AddDefaulted_GetRef();
    Group.Motion = Motion;
    Group.Site = Site;
    Group.Pattern = (Sections.Num() * 37 + Site * 11) % 101;
    Group.Anchor = Anchor;
    Group.Inward = Inward;
    return Group;
}

void ADivideLots::Part(FSection& Group, FVector Center, FVector Size, uint32 Color, int32 Detail,
                       FRotator Rotation, bool bFine, int32 Shape, float Glow)
{
    const bool bMetal = Detail == 2 || Color == DivideWorks::Zinc || Color == DivideWorks::Steel;
    const int32 Bank = Group.Site < Divide::EastFeeder ? 1 : 2;
    FDividePiece Piece = Place(Center, Size, Color, Rotation, Detail, Glow, Glow ? Bank : 0, bFine, Shape,
        bMetal ? .28f : Color == DivideWorks::Glass ? .12f : .47f, bMetal ? .66f : .05f);
    (Glow ? Group.Bulbs : Group.Parts).Add(Piece);
    Group.Bounds += FBox(FVector(-50.), FVector(50.)).TransformBy(Piece.Original);
}

void ADivideLots::BuildSite(int32 Site)
{
    using namespace DivideWorks;
    const auto& Address = Divide::Sites[Site];
    const bool bWarehouse = Site < Divide::WestFeeder;
    const bool bYard = Site >= Divide::FirstWing;
    const bool bShort = Site == Divide::NorthBlocker;
    const int32 Bays = bShort ? 5 : bWarehouse ? 7 : bYard ? 6 : 3;
    const double Width = bShort ? 2500. : bWarehouse ? 3280. : bYard ? 3020. : 884.;
    const double Depth = bShort ? 1040. : bWarehouse ? 1240. : bYard ? 2200. : 810.;
    const double Height = bWarehouse ? 814. + 67. * ((Site * 7) % 4) : bYard ? 1290. : 475.;
    const double Bay = Width / Bays;
    const double Street = bWarehouse && Address.Y < 0. ? 1. : -1.;
    const FVector Base(Address.X * 100., Address.Y * 100. - (bWarehouse ? Street * Depth * .5 : 0.), Floor);
    const uint32 Body = bWarehouse ? Bricks[Site % UE_ARRAY_COUNT(Bricks)] : Concrete;
    const int32 Finish = bWarehouse ? 1 : 4;
    Place(Base - FVector(0., 0., 10.), {Width + 86., Depth + 70., 20.}, Slab, {}, 4);

    for (int32 I = 0; I < Bays; ++I)
    {
        const FVector Foot = Base + FVector((I + .5) * Bay - Width * .5, 0., 0.);
        const FVector Ridge = Foot + FVector(0., 0., Height);
        for (double S : {-1., 1.})
        {
            const FVector Out(0., S, 0.);
            const FVector Heel = Foot + Out * (Depth * .5 - 15.);
            FSection& Wall = Joint(Site, EMotion::Wall, Heel, -Out);
            Part(Wall, Heel + FVector(0., 0., Height * .5), {Bay, 30., Height}, Body, Finish);
            Part(Wall, Heel + FVector(-Bay * .5 + 21., S * 12., Height * .5),
                 {42., 44., Height}, bWarehouse ? Body : Sill, Finish);
            Part(Wall, Heel + FVector(0., S * 10., Height - 28.), {Bay, 55., 42.}, Sill);
            const bool bDoor = S == Street && (bYard || (I + Site) % 3 == 1);
            const double DoorH = bYard ? 665. : 344.;
            if (bDoor)
            {
                Part(Wall, Heel + FVector(0., S * 21., DoorH * .5), {Bay * .74, 18., DoorH}, Frame, 2);
                Part(Wall, Heel + FVector(0., S * 44., DoorH + 15.), {Bay * .84, 105., 19.}, Steel);
                for (double Edge : {-1., 1.})
                    Part(Wall, Heel + FVector(Edge * Bay * .38, S * 26., 55.), {20., 20., 110.}, Safety);
            }
            // Recessed double-height factory glazing and overlaid mullions.
            const int32 Floors = bYard ? 3 : bWarehouse ? 2 : 1;
            for (int32 Row = 0; Row < Floors; ++Row)
            {
                const double Z = Height * (.55 + Row) / Floors;
                if (bDoor && Z < DoorH + 125.) continue;
                const FVector Pane = Heel + FVector(5., S * 18., Z);
                Part(Wall, Pane, {Bay * .68, 12., 205.}, Glass);
                if ((I + Row * 2 + Site + int32(S)) % 3)
                    Part(Wall, Pane + Out * 7., {Bay * .64, 4., 184.}, (I + Site) % 2 ? Amber : Ivory,
                         0, {}, false, 0, .85f);
                Part(Wall, Pane + FVector(0., S * 12., -105.), {Bay * .73, 26., 13.}, Sill);
                Part(Wall, Pane + Out * 12., {Bay * .68, 6., 11.}, Frame, 0, {}, true);
                for (int32 Bar = -1; Bar <= 1; ++Bar)
                    Part(Wall, Pane + FVector(Bar * Bay * .16, S * 13., 0.), {7., 6., 203.}, Frame, 0, {}, true);
            }
            if (I % 2 == 0)
            {
                const FVector Lamp = Heel + FVector(-Bay * .44, S * 44., 325.);
                Part(Wall, Lamp + FVector(0., 0., 12.), {56., 40., 17.}, Frame);
                Part(Wall, Lamp, {44., 35., 12.}, Ivory, 0, {}, false, 0, 7.f);
            }
            if (bYard && bDoor)
            {
                const FVector Top = Heel + FVector(0., S * 37., DoorH);
                const int32 WallIndex = Sections.Num() - 1;
                FSection& Gate = Joint(Site, EMotion::Gate, Top, -Out);
                Gate.Mount = WallIndex;
                Part(Gate, Top - FVector(0., 0., DoorH * .5), {Bay * .73, 10., DoorH}, Zinc, 2);
                Part(Gate, Top + FVector(0., S * 7., 26. - DoorH), {Bay * .73, 10., 52.}, Safety);
            }
        }

        // Triangular members remain visible between the loss of the roof skin
        // and the failure of the frame. The truss carries both eaves.
        FSection& Truss = Joint(Site, EMotion::Truss, Ridge, {0., Street, 0.});
        const double Eave = Height + 22.;
        const double Rise = bWarehouse ? 146. : 0.;
        const double Slope = FMath::RadiansToDegrees(FMath::Atan2(Rise, Depth * .5));
        const double Length = FMath::Sqrt(Rise * Rise + Depth * Depth * .25);
        const uint32 Wood = bWarehouse ? Timber : Sill;
        Part(Truss, Ridge - FVector(0., 0., 26.), {34., Depth, 38.}, Wood);
        for (double S : {-1., 1.})
        {
            Part(Truss, Foot + FVector(0., S * Depth * .25, Height + Rise * .5), {31., Length, 28.},
                 Wood, 0, FRotator(0., 0., S * Slope));
            Part(Truss, Ridge + FVector(0., S * Depth * .25, -62.), {Bay, 22., 30.}, Steel);
        }
        if (bWarehouse) Part(Truss, Ridge + FVector(0., 0., 58.), {28., 29., 168.}, Timber);
        for (double S : {-1., 1.})
        {
            const FVector Hub = Foot + FVector(0., 0., Eave + Rise);
            const FRotator Angle(0., 0., S * Slope);
            const FVector Deck = Foot + FVector(0., S * Depth * .25, Eave + Rise * .5);
            FSection& Sheet = Joint(Site, EMotion::Sheet, Hub, {0., S, 0.});
            Part(Sheet, Deck, {Bay - 1., Length + 8., 16.}, I % 3 ? Steel : Zinc, 2, Angle);
            Part(Sheet, Deck + FVector(-Bay * .5 + 5., 0., 12.), {11., Length, 12.}, Frame, 0, Angle, true);
            Part(Sheet, Foot + FVector(0., S * Depth * .5, Eave), {Bay, 28., 24.}, Frame);
            if (bWarehouse && (I + Site) % 3 == 0 && S != Street)
            {
                const FVector Vent = Deck + FVector(0., 0., 70.);
                Part(Sheet, Vent, {158., 140., 121.}, Sill, 2);
                Part(Sheet, Vent + FVector(0., 0., 69.), {171., 151., 19.}, Frame);
                Part(Sheet, Vent + FVector(0., 0., 83.), {114., 114., 8.}, Steel, 0, {}, false, 1);
                for (int32 Blade = 0; Blade < 3; ++Blade)
                    Part(Sheet, Vent + FVector(0., 0., 89.), {104., 17., 5.}, Frame, 0,
                         FRotator(0., 60. * Blade, 0.), true);
            }
            if (bYard)
            {
                const FVector Outer = Deck + FVector(0., S * Depth * .25, 28.);
                const int32 SheetIndex = Sections.Num() - 1;
                FSection& Armor = Joint(Site, EMotion::Armor, Outer, {0., -S, 0.});
                Armor.Mount = SheetIndex;
                Part(Armor, Deck + FVector(0., 0., 28.), {Bay - 24., Length, 34.}, Concrete, 4);
                Part(Armor, Deck + FVector(0., S * (95. - Depth * .25), 50.), {Bay - 24., 81., 15.}, Safety);
            }
        }
        if (!bYard && !bWarehouse)
        {
            FSection& Coil = Joint(Site, EMotion::Truss, Ridge, {0., -1., 0.});
            Part(Coil, Ridge + FVector(0., 0., 118.), {171., 380., 178.}, Frame, 2);
            for (double S : {-1., 1.})
            {
                Part(Coil, Ridge + FVector(0., S * 130., 250.), {35., 35., 135.}, Safety, 0, {}, false, 1);
                for (int32 Ring = 0; Ring < 4; ++Ring)
                    Part(Coil, Ridge + FVector(0., S * 130., 216. + Ring * 25.), {74., 74., 10.},
                         Sill, 0, {}, true, 1);
                Part(Coil, Ridge + FVector(0., S * 130., 319.), {Bay, 19., 20.}, Amber, 0, {}, false, 0, 2.f);
            }
        }
    }

    for (double S : {-1., 1.})
    {
        for (double Side : {-1., 1.})
        {
            const FVector End = Base + FVector(S * (Width * .5 - 14.), Side * Depth * .25, 0.);
            FSection& Wall = Joint(Site, EMotion::Wall, End, {-S, 0., 0.});
            Part(Wall, End + FVector(0., 0., Height * .5), {27., Depth * .5, Height}, Body, Finish);
            Part(Wall, End + FVector(S * 8., 0., Height * .45), {33., Depth * .5, 43.}, Sill);
            for (int32 FloorIndex = 0; FloorIndex < 2; ++FloorIndex)
            {
                const FVector Window = End + FVector(S * 21., 0., Height * (.25 + FloorIndex * .45));
                Part(Wall, Window, {15., Depth * .34, Height * .24}, Glass);
                if ((Site + FloorIndex + int32(Side)) % 2)
                    Part(Wall, Window + FVector(S * 9., 0., 0.), {5., Depth * .32, Height * .21},
                         Amber, 0, {}, false, 0, .85f);
                for (int32 J = -1; J <= 1; ++J)
                    Part(Wall, Window + FVector(S * 15., J * Depth * .083, 0.), {7., 11., Height * .24},
                         Frame, 0, {}, true);
            }
        }
    }
    FRandomStream Stream(8809 + Site);
    for (int32 J = 0; J < 56; ++J)
    {
        const FVector Start = Base + FVector(Stream.FRandRange(-.45f, .45f) * Width,
            Stream.FRandRange(-.38f, .38f) * Depth, Height * Stream.FRandRange(.5f, 1.f));
        FSection& Chip = Joint(Site, EMotion::Fragment, Start, {0., Street, 0.});
        Part(Chip, Start, {Stream.FRandRange(21.f, 120.f), Stream.FRandRange(12.f, 43.f), 18.},
             J % 3 ? Body : Timber, 0, {}, J >= 18);
    }
}
