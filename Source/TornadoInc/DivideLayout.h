#pragma once

#include <array>
#include <cmath>

namespace Divide
{
    // District coordinates are in metres. The scene converts them to Unreal units.
    struct FPoint
    {
        double X = 0;
        double Y = 0;

        bool operator==(const FPoint&) const = default;
    };

    inline double Distance(FPoint A, FPoint B)
    {
        const double X = A.X - B.X;
        const double Y = A.Y - B.Y;
        return std::sqrt(X * X + Y * Y);
    }

    inline constexpr int Hz = 120;
    inline constexpr double Dt = 1.0 / Hz;
    inline constexpr int DurationTicks = 180 * Hz;
    inline constexpr FPoint Spawn{-120, 0};
    inline constexpr FPoint Fork{60, 34};
    inline constexpr FPoint BridgeEnd{60, 224};
    inline constexpr FPoint NorthEnd{160, -8};
    inline constexpr FPoint BridgeClosure{60, 55};
    inline constexpr FPoint NorthClosure{78, 24};
    inline constexpr int NorthBlocker = 7;
    inline constexpr int WestFeeder = 8;
    inline constexpr int EastFeeder = 9;
    inline constexpr int FirstWing = 10;
    inline constexpr std::array<FPoint, 12> Sites{{
        {-84, -10}, {-84, 10}, {-36, -10}, {-36, 10},
        {12, -10}, {12, 10}, {60, -10}, {60, 10},
        {50, 48}, {50, 228}, {36, 248}, {84, 248}
    }};

    inline constexpr double HalfRiver = 62;
    inline constexpr double StationSpacing = 10;
    inline constexpr double HalfDeck = 7;

    inline double Channel(double X)
    {
        const auto Station = [](double At) { return 137.0 + 10.0 * std::sin((At - Fork.X) / 90.0); };
        const double Lower = StationSpacing * std::floor(X / StationSpacing);
        return std::lerp(Station(Lower), Station(Lower + StationSpacing), (X - Lower) / StationSpacing);
    }

    inline bool OverWater(FPoint Point)
    {
        return std::abs(Point.Y - Channel(Point.X)) < HalfRiver;
    }

    inline bool OnBridge(FPoint Point)
    {
        return std::abs(Point.X - Fork.X) <= HalfDeck && Point.Y >= Fork.Y && Point.Y <= BridgeEnd.Y;
    }

    inline bool InRiver(FPoint Point)
    {
        return OverWater(Point) && !OnBridge(Point);
    }
}
