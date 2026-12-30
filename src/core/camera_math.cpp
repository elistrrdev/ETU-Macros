#include "core/camera_math.hpp"

namespace etu::camera {

namespace {

constexpr double kHalfTurn = 360.0;
constexpr double kCamFixHalfTurn = 500.0;
constexpr double kLowestSensitivity = 0.01;
constexpr double kPixelLimit = 1000000.0;
constexpr double kDegreesPerHalfTurn = 180.0;
constexpr double kSpinShare = (359.0 / 360.0) * (359.0 / 360.0);
constexpr double kWallWalkShare = 0.13;
constexpr float kMillisecondsPerSecond = 1000.0f;
constexpr float kLowRest = 0.33f - 0.008f;
constexpr float kHighRest = 0.66f + 0.008f;

double HalfTurn(bool camFix) {
    return camFix ? kCamFixHalfTurn : kHalfTurn;
}

double Usable(double sensitivity) {
    return sensitivity >= kLowestSensitivity ? sensitivity : kLowestSensitivity;
}

int ToPixels(double value) {
    return static_cast<int>(std::lround(std::clamp(value, -kPixelLimit, kPixelLimit)));
}

}

int FlickPixels(double degrees, double sensitivity, bool camFix) {
    return ToPixels(degrees * HalfTurn(camFix) / (kDegreesPerHalfTurn * Usable(sensitivity)));
}

double FlickDegrees(int pixels, double sensitivity, bool camFix) {
    return pixels * Usable(sensitivity) * kDegreesPerHalfTurn / HalfTurn(camFix);
}

int SpeedglitchPixels(double sensitivity, bool camFix) {
    return ToPixels(HalfTurn(camFix) / Usable(sensitivity) * kSpinShare);
}

int WallWalkPixels(double sensitivity, bool camFix) {
    return ToPixels(HalfTurn(camFix) / Usable(sensitivity) * kWallWalkShare);
}

int QuarterTurnPixels(double sensitivity, bool camFix) {
    return static_cast<int>(HalfTurn(camFix) / 2.0 / Usable(sensitivity));
}

FrameDelays FrameDelaysFor(int fps) {
    const float frame = kMillisecondsPerSecond / static_cast<float>(std::max(fps, 1));
    const int whole = std::max(static_cast<int>(frame), 1);
    const float rest = frame - static_cast<float>(whole);
    return {rest > kHighRest ? whole + 1 : whole, rest < kLowRest ? whole : whole + 1};
}

}