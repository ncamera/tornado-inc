#include "DivideCity.h"

namespace CityBridge
{
    constexpr uint32 Asphalt = 0x343c45;
    constexpr uint32 Strip = 0xe9e5cc;
    constexpr uint32 Pole = 0x334353;
    constexpr uint32 Amber = 0xffb659;
}

void ADivideCity::FBlock::Include(FDividePiece Piece)
{
    if (Parts.IsEmpty()) Bounds.Init();
    Bounds += FBox(FVector(-50.), FVector(50.)).TransformBy(Piece.Original);
    Parts.Add(Piece);
}

bool ADivideCity::FBlock::Intersects(const FVector& Eye, const FVector& Ground, double Clearance) const
{
    if (!FMath::LineBoxIntersection(Bounds.ExpandBy(Clearance * 2.), Eye, Ground, Ground - Eye)) return false;
    // Test the rotated shapes, not the empty triangles between the stays.
    for (const FDividePiece& Part : Parts)
    {
        const FTransform& Pose = Part.Original;
        const FVector Extent = Pose.GetScale3D() * 50. + FVector(Clearance);
        const FVector A = Pose.InverseTransformPositionNoScale(Eye);
        const FVector B = Pose.InverseTransformPositionNoScale(Ground);
        if (FMath::LineBoxIntersection(FBox(-Extent, Extent), A, B, B - A)) return true;
    }
    return false;
}

bool ADivideCity::BridgeSightlineClear(const FVector& Eye, Divide::FPoint At) const
{
    const FVector Ground = DivideView::Contact(At);
    for (int32 Index = 0; Index < BridgeBlocks; ++Index)
    {
        const FBlock& Group = Blocks[Index];
        const bool bFloor = Divide::OnBridge(At) && Group.bRoadbed;
        if (bFloor && Group.bHidden) return false;
        for (const FDividePiece& Piece : Group.Parts)
        {
            FTransform Pose;
            if (!Piece.Batch->GetInstanceTransform(Piece.Index, Pose)) return false;
            if (Pose.GetScale3D().IsNearlyZero() != Group.bHidden) return false;
            if (Group.bHidden || bFloor) continue;
            const FVector Start = Pose.InverseTransformPosition(Eye);
            const FVector End = Pose.InverseTransformPosition(Ground);
            if (FMath::LineBoxIntersection(FBox(FVector(-50.), FVector(50.)), Start, End, End-Start)) return false;
        }
    }
    return BridgeBlocks > 0;
}

void ADivideCity::Road(FVector Start, FVector End, double Width, double Offset, FBlock* Span)
{
    using namespace CityBridge;
    const FVector Delta = End - Start;
    const FRotator Rotation = Delta.Rotation();
    const FVector Right = Rotation.RotateVector(FVector::RightVector);
    const FVector Mid = (Start + End) * .5 + FVector(0, 0, Offset);
    const double Length = Delta.Size();
    const auto Track = [Span](FDividePiece Piece) { if (Span) Span->Include(Piece); };
    Track(Place(Mid - FVector(0, 0, 8), {Length+16, Width, 16}, Asphalt, Rotation, 3, 0, 0, false, 0, .23f));
    for (int32 Side : {-1, 1})
    {
        const FVector Edge = Mid + Side * (Width * .5 - 43.) * Right;
        Track(Place(Edge + FVector(0, 0, 1), {Length, 11, 1}, Strip, Rotation));
        Track(Place(Mid + Side * Width * .245 * Right + FVector(0, 0, 1), {Length * .44, 10, 1}, Strip, Rotation));
    }
}

void ADivideCity::Mast(FVector Base, int32 Circuit)
{
    using namespace CityBridge;
    const FVector Head = Base + FVector(0, 0, 595);
    Place(Base + FVector(0, 0, 290), {14, 14, 580}, Pole);
    Place(Base + FVector(0, 0, 50), {28, 28, 100}, Pole, {}, 0, 0, 0, true);
    Place(Head, {69, 45, 35}, Amber, {}, 0, 7.f, Circuit);
    Place(Head + FVector(0, 0, 21), {82, 51, 9}, Pole, {}, 0, 0, 0, true);
}

void ADivideCity::BuildRoads()
{
    using namespace CityBridge;
    using Divide::ERoad;
    using Divide::FTraffic;

    // The axial avenue runs between the opposing warehouse eaves.
    for (int32 I = -23; I < 16; ++I)
    {
        const double X = I * 600.;
        Road({X, 0, 300}, {X+600, 0, 300}, 1500, I % 2 == 0 ? 0. : .2);
        for (int32 Side : {-1, 1})
            Place({X+300., Side * 12., 301.5}, {600, 12, 2}, 0xffbe4c);
    }
    // Use the gaps between warehouse pairs for through streets. Preserve
    // the dark trail down Main when a whole pair has lost power.
    for (int32 Row = -1; Row <= 3; ++Row)
    {
        const double X = -6000. + Row * 4800.;
        const double Top = Row == 3 ? 2160. : Row <= 0 ? 3700. : 3030.;
        Place({X, (Top - 3080.) * .5, 291}, {830, Top + 3080., 16}, Asphalt, {}, 3, 0, 0, false, 0, .23f);
        for (int32 Side : {-1, 1})
        {
            const FVector Base(X + Side * 510., Side * 812., 300.);
            if (Row < 3)
            {
                Place({X+2400., Side * 866., 299}, {3970, 232, 24}, 0x77828a, {}, 4);
                Place({X+2400., Side * 752., 305}, {3970, 14, 20}, 0xc2c0b8, {}, 4, 0, 0, true);
                for (int32 Panel = 0; Panel < 17; ++Panel)
                {
                    const double Along = X+516.+Panel*235.;
                    Place({Along, Side * 866., 311.}, {4, 212, 2}, 0x414c56, {}, 0, 0, 0, true);
                    if (Panel % 6 == 1)
                        Place({Along, Side * 720., 301.}, {86,39,2}, Pole, {}, 2, 0, 0, true);
                }
                // Pool of light at the loading doors, independent of the intersection.
                const FVector Loading(X+2400.,Side*814.,308.);
                Mast(Loading, 1);
                Pool(Loading + FVector(0,0,472), 1, false);
                for (double Sign : {-1.,1.})
                {
                    const FVector Post = Loading + FVector(Sign*380.,0,57.);
                    Place(Post, {21,21,115}, Pole, {}, 0, 0, 0, true, 1);
                    Place(Post + FVector(0,0,35), {23,23,16}, 0xf9ba4d, {}, 0, 0, 0, true, 1);
                }
            }
            Mast(Base, 1);
            Pool(Base + FVector(0, 0, 505), 1, Side < 0);
            for (int32 Band = 0; Band < 7; ++Band)
                Place({X + (Band-3) * 113., Side * 615., 302}, {55, 160, 1}, Strip, {}, 0, 0, 0, true);
        }
    }

    // Follow the actual centreline, including the two arcs of the approach.
    for (ERoad Branch : {ERoad::Approach, ERoad::North})
    {
        const double Start = Branch == ERoad::Approach ? -FTraffic::ApproachLength : 0.;
        const double End = FTraffic::EndDistance(Branch);
        const int32 Count = FMath::CeilToInt((End - Start) / 5.);
        for (int32 I = 0; I < Count; ++I)
        {
            const double D = Start + I * 5.;
            const FVector A = DivideView::Contact(FTraffic::PointAt(Branch, D));
            const FVector B = DivideView::Contact(FTraffic::PointAt(Branch, FMath::Min(End, D + 5.)));
            Road(A, B, 860., I % 2 == 0 ? 1. : 1.3);
            if (I % 3 != 1 || FMath::Abs(D) < 11. || End - D < 10.) continue;
            const FVector Base = A + FVector::CrossProduct(FVector::UpVector, B - A).GetSafeNormal() * 462.;
            if (FVector::Dist2D(Base, FVector(5000,4800,300)) < 800.) continue;
            if (FVector::Dist2D(Base, FVector(7800,2400,300)) < 700.) continue;
            Mast(Base, 1);
            Pool(Base + FVector(0,0,508), 1, I % 2 == 0);
        }
    }

    // Eastern perimeter and yard service road.
    for (int32 I = 0; I < 9; ++I)
    {
        const double Y = 22400. + 500. * I;
        Road({6000,Y,300}, {6000,Y+500.,300}, I < 2 ? 920 : 1080, I % 2 == 0 ? .5 : .7);
        if (I % 3 != 2) continue;
        const FVector Base(6610,Y,300);
        Mast(Base, 2);
        Pool(Base + FVector(0,0,502), 2, I % 2 == 0);
    }
}

void ADivideCity::BuildBridge()
{
    using namespace CityBridge;
    constexpr uint32 Pylon = 0xb4bcc4;
    constexpr uint32 Strand = 0xffe3b7;
    // Span boundaries include each end of both ramps, matching the tyre path.
    const double Limits[] = {34., 55., 92., 137., 182., 219., 224.};
    for (int32 Segment = 0; Segment < 6; ++Segment)
    {
        const double Start = Limits[Segment], End = Limits[Segment+1];
        const int32 Count = FMath::CeilToInt((End - Start) / 5.);
        const double Width = Segment == 0 || Segment == 5 ? 900. : 1400.;
        const int32 Circuit = Segment < 3 ? 1 : 2;
        for (int32 I = 0; I < Count; ++I)
        {
            const double Y0 = FMath::Lerp(Start, End, double(I)/Count);
            const double Y1 = FMath::Lerp(Start, End, double(I+1)/Count);
            const FVector A(6000, Y0 * 100., DivideView::DeckZ(Y0));
            const FVector B(6000, Y1 * 100., DivideView::DeckZ(Y1));
            const FVector Mid = (A+B) * .5;
            const FRotator Rotation = (B-A).Rotation();
            const double Length = (B-A).Size();
            FBlock& Span = Blocks.AddDefaulted_GetRef();
            const int32 SpanIndex = Blocks.Num()-1;
            Span.bRoadbed = true;
            Road(A, B, Width, I % 2 == 0 ? 2. : 2.2, &Span);
            if (Width < 1000.) continue;
            Span.Include(Place(Mid - FVector(0,0,89), {Length + 11., Width, 140}, 0x596877, Rotation, 4));
            for (int32 Side : {-1, 1})
            {
                const FVector Rail = Mid + FVector(Side * 674.,0.,0.);
                FBlock& Edge = Blocks.AddDefaulted_GetRef();
                Edge.Support = SpanIndex;
                Edge.Include(Place(Rail + FVector(0,0,28), {Length + 4., 45, 60}, Pylon, Rotation));
                Edge.Include(Place(Rail + FVector(0,0,103), {Length, 13, 12}, Pole, Rotation, 0, 0, 0, true));
                Edge.Include(Place(Rail + FVector(0,0,77), {9, 13, 45}, Pole, {}, 0, 0, 0, true));
                Edge.Include(Place(Rail - FVector(0,0,41), {Length * .96, 54, 14}, Amber, Rotation, 0, 1.6f, Circuit));
                if (I % 2 != 0) continue;
                const FVector Lamp = Rail + FVector(0,0,115);
                Edge.Include(Place(Lamp, {38, 82, 30}, Amber, Rotation, 0, 6.f, Circuit));
                Reflections.Add(FSource{{Lamp, FLinearColor(2.5f,1.05f,.22f), 150.f}, Circuit, Blocks.Num()-1});
                if (I % 4 == 0 && Side < 0) Pool(Lamp + FVector(275,0,127), Circuit, false, Blocks.Num()-1);
            }
        }
    }

    for (double Y : {9800., 17600.})
    {
        const int32 Circuit = Y < 13700. ? 1 : 2;
        FBlock& Pier = Blocks.AddDefaulted_GetRef();
        Pier.Include(Place({6000,Y,15}, {2120, 880, 220}, 0x586473, {}, 4));
        Pier.Include(Place({6000,Y,578}, {1800, 506, 288}, Pylon, {}, 4));
        for (int32 Side : {-1, 1})
        {
            const double X = 6000. + Side * 649.;
            FBlock& Tower = Blocks.AddDefaulted_GetRef();
            const int32 TowerIndex = Blocks.Num()-1;
            Tower.Include(Place({X,Y,362}, {355, 400, 620}, Pylon, {}, 4));
            Tower.Include(Place({X,Y,2510}, {176, 235, 3670}, Pylon, {}, 4));
            Tower.Include(Place({X,Y,2410}, {180, 133, 3140}, Strand, {}, 0, 1.25f, Circuit));
            const FVector Beacon(X,Y,4390);
            Tower.Include(Place(Beacon, {151, 196, 75}, Strand, {}, 0, 5.f, Circuit));
            Reflections.Add(FSource{{Beacon,FLinearColor(5.f,3.f,1.f), 330.f}, Circuit, Blocks.Num()-1});
            Pool({X,Y,1150.}, Circuit, false, TowerIndex);
            // The fan of stays meets the deck at actual stations on the ramp.
            for (int32 Direction : {-1,1})
            {
                for (int32 Index = 0; Index < 9; ++Index)
                {
                    const double At = Y + Direction * (645. + 340. * Index);
                    const FVector Upper(X,Y,2910. + Index * 168.);
                    const FVector Anchor(X,At,DivideView::DeckZ(At * .01) + 62.);
                    const FVector Delta = Upper-Anchor;
                    FBlock& Stay = Blocks.AddDefaulted_GetRef();
                    Stay.Support = TowerIndex;
                    Stay.Include(Place((Upper+Anchor) * .5, {Delta.Size(), 12, 12},
                        Strand, Delta.Rotation(), 0, 1.18f, Circuit, Index % 2 != 0));
                    Stay.Include(Place(Anchor, {44, 88, 69}, Pole, {}, 0, 0, 0, true));
                }
            }
        }
    }
}
