#pragma once

namespace etu::camera {

struct FrameDelays {
    int first;
    int second;
};

int FlickPixels(double degrees, double sensitivity, bool camFix);
double FlickDegrees(int pixels, double sensitivity, bool camFix);
int SpeedglitchPixels(double sensitivity, bool camFix);
int WallWalkPixels(double sensitivity, bool camFix);
int QuarterTurnPixels(double sensitivity, bool camFix);
FrameDelays FrameDelaysFor(int fps);

}