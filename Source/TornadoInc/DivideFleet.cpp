#include "DivideFleet.h"

void ADivideFleet::ShowGroup(const TArray<FDividePiece>& Parts, const FTransform& Pose, bool bShow)
{
    for (const FDividePiece& Piece : Parts)
    {
        FTransform World = Piece.Original * Pose;
        if (!bShow) World.SetScale3D(FVector::ZeroVector);
        SetPiece(Piece, World);
    }
}

void ADivideFleet::BuildVehicle(FVehicle& Car, int32 Id)
{
    constexpr uint32 Paint[] = {0x8399a8, 0x583c36, 0x273642, 0xcbc7b5, 0x354e63, 0xa57944};
    const uint32 Body = Paint[Id % UE_ARRAY_COUNT(Paint)];
    const bool bWagon = Id % 3 == 1;
    Car.Parts.Add(Place({0, 0, 56}, {398, 177, 62}, Body, {}, 0, 0, 0, false, 0, .23f, .44f));
    Car.Parts.Add(Place({bWagon ? -38. : -21., 0, 111}, {bWagon ? 265. : 213., 163, 54},
        0x152c40, {}, 0, 0, 0, false, 0, .13f, .64f));
    Car.Parts.Add(Place({-34, 0, 141}, {bWagon ? 242. : 174., 158, 8}, Body));
    Car.Parts.Add(Place({114, 0, 105}, {69, 161, 8}, 0x253547, {-40, 0, 0}, 0, 0, 0, true));
    Car.Parts.Add(Place({198, 0, 51}, {6, 94, 28}, 0x131b24, {}, 0, 0, 0, true));
    for (double Side : {-1., 1.})
    {
        for (double Axle : {-126., 126.})
            Car.Parts.Add(Place({Axle, Side * 80, 34}, {67, 67, 28}, 0x111823, {0, 0, 90}, 0, 0, 0, false, 1));
        Car.Parts.Add(Place({-5, Side * 82, 111}, {10, 6, 51}, Body, {}, 0, 0, 0, true));
        Car.Parts.Add(Place({201, Side * 62, 68}, {10, 44, 17}, 0xffefcf, {}, 0, 13.f));
        Car.Parts.Add(Place({-201, Side * 62, 68}, {9, 35, 19}, 0xff3210, {}, 0, 4.f));
        Car.Brakes.Add(Place({-203, Side * 62, 82}, {9, 40, 8}, 0xff2609, {}, 0, 15.f));
        // A short specular trail fades away from the headlamp on the wet deck.
        for (int I = 0; I < 3; ++I)
            Car.Parts.Add(Place({262. + I * 95., Side * 62, 8.}, {96, 24. + I * 15., 2},
                0x786c52, {}, 0, 1.5f / float(I + 1), 0, true));
    }
    ShowGroup(Car.Parts, FTransform::Identity, false);
    ShowGroup(Car.Brakes, FTransform::Identity, false);
}

void ADivideFleet::BeginPlay()
{
    Super::BeginPlay();
    for (int Id = 0; Id < Divide::FTraffic::CarCount; ++Id)
        BuildVehicle(Vehicles.AddDefaulted_GetRef(), Id);

    // Independently lit rescue canopies remain visible when the district loses power.
    for (const auto Road : {Divide::ERoad::Bridge, Divide::ERoad::North})
    {
        const bool bBridge = Road == Divide::ERoad::Bridge;
        const auto End = bBridge ? Divide::BridgeEnd : Divide::NorthEnd;
        const auto Block = bBridge ? Divide::BridgeClosure : Divide::NorthClosure;
        const FRotator Yaw(0, bBridge ? 90. : -29., 0);
        const FVector Base(End.X * 100., End.Y * 100., 300.);
        for (double Side : {-1., 1.})
        {
            Place(Base + Yaw.RotateVector({0, Side * 338., 205}), {32, 32, 410}, 0x284452, Yaw);
            Place(Base + Yaw.RotateVector({0, Side * 312., 208}), {16, 16, 408}, 0x54f9be, Yaw, 0, 3.f);
        }
        Place(Base + FVector(0, 0, 430), {660, 740, 46}, 0x1b6964, Yaw, 2);
        Place(Base + FVector(0, 0, 454), {320, 75, 8}, 0x98ffdd, Yaw, 0, 2.f);
        Place(Base + FVector(0, 0, 455), {75, 320, 8}, 0x98ffdd, Yaw, 0, 2.f);

        FGate& Gate = Gates[bBridge ? 0 : 1];
        const FVector Position(Block.X * 100., Block.Y * 100., 300.);
        for (double Side : {-1., 1.})
            Gate.Beacon.Add(Place(Position + Yaw.RotateVector({0, 303. * Side, 127}), {40, 40, 58},
                0xff8012, Yaw, 0, 8.f, 0, false, 1));
        for (int N = 0; N < 11; ++N)
        {
            const double Along = 115. * FMath::Sin(2.1 * N);
            Gate.Barricade.Add(Place(Position + Yaw.RotateVector({Along, 51. * (N - 5), 39.}),
                {175, 98, 86}, N % 3 == 0 ? 0x94573a : 0x43424a, Yaw + FRotator(N % 4 * 9., N * 29., 4.), 4));
        }
        Gate.Barricade.Add(Place(Position + FVector(0, 0, 111), {85, 657, 39}, 0x98371e, Yaw, 2));
        ShowGroup(Gate.Beacon, FTransform::Identity, false);
        ShowGroup(Gate.Barricade, FTransform::Identity, false);
    }
    const FVector Junction(5500, 3840, 300);
    Place(Junction + FVector(0, 0, 282), {20, 20, 564}, 0x253542);
    Place(Junction + FVector(0, -220, 536), {22, 470, 20}, 0x253542);
    Place(Junction + FVector(0, -420, 481), {38, 61, 149}, 0x131b24);
    StopSignal.Add(Place(Junction + FVector(-21, -420, 527), {10, 42, 42}, 0xff3011, {}, 0, 10.f));
    GoSignal.Add(Place(Junction + FVector(-21, -420, 438), {10, 42, 42}, 0x33f7a9, {}, 0, 9.f));
    EmergencySignal.Add(Place(Junction + FVector(-21, -420, 483), {10, 42, 42}, 0xffb12d, {}, 0, 7.f));
    FlushPieces();
}

void ADivideFleet::Present(const Divide::FRun& Run, bool bHigh, TArray<FDivideLight>& Lights)
{
    SetLayerState(Run.Damage.WestPowered, Run.Damage.EastPowered, bHigh);
    Headlamps = 0;
    const auto& Traffic = Run.Traffic;
    for (int Id = 0; Id < Vehicles.Num(); ++Id)
    {
        const auto& Car = Traffic.Cars[Id];
        FVehicle& Model = Vehicles[Id];
        const bool bShow = Car.Active();
        const double Y = Car.Position.Y;
        const bool bBridge = Car.Road == Divide::ERoad::Bridge;
        const double Height = bBridge ? DivideView::DeckZ(Y) : 300.;
        const double Slope = bBridge ? (DivideView::DeckZ(Y + 2.) - DivideView::DeckZ(Y - 2.)) / 400. : 0.;
        const FVector Position(Car.Position.X * 100., Y * 100., Height);
        const FTransform Pose(FRotator(FMath::RadiansToDegrees(FMath::Atan(Slope)), Car.Yaw, 0.), Position);
        const bool bChanged = bShow && !Model.Pose.Equals(Pose);
        if (bShow != Model.bVisible || bChanged)
            ShowGroup(Model.Parts, Pose, bShow);
        const bool bBraking = bShow && Car.bBraking;
        if (bBraking != Model.bStopped || (bBraking && bChanged))
            ShowGroup(Model.Brakes, Pose, bBraking);
        Model.bVisible = bShow;
        Model.bStopped = bBraking;
        Model.Pose = Pose;
        if (Car.Headlights())
        {
            ++Headlamps;
            Lights.Add({Pose.TransformPosition({200, 0, 68}), FLinearColor(3.2f, 2.74f, 1.9f), 110.f});
        }
    }
    for (int Index = 0; Index < 2; ++Index)
    {
        auto& Gate = Gates[Index];
        const auto State = Index ? Traffic.North : Traffic.Bridge;
        if (State == Gate.Last) continue;
        Gate.Last = State;
        ShowGroup(Gate.Barricade, FTransform::Identity, State == Divide::EClosure::Blocked);
        ShowGroup(Gate.Beacon, FTransform::Identity, State != Divide::EClosure::Open);
    }
    const bool bHold = Traffic.LastCommitTick && Run.Tick - Traffic.LastCommitTick < Divide::Hz;
    const int32 Next = !Run.Damage.WestPowered ? 2 : bHold || (Run.Damage.NorthHazard && Run.Damage.BridgeHazard) ? 0 : 1;
    if (Next != Signal)
    {
        Signal = Next;
        ShowGroup(StopSignal, FTransform::Identity, Next == 0);
        ShowGroup(GoSignal, FTransform::Identity, Next == 1);
        ShowGroup(EmergencySignal, FTransform::Identity, Next == 2);
    }
    FlushPieces();
}
