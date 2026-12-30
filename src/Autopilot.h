// Autopilot.h - plays missions without a human. It is the regression test for every level.
#pragma once
#include "World.h"
class Autopilot {
public:
    Input Think(World& w, float dt);
    void Reset() { *this = Autopilot{}; }
    int stuckCount = 0;
private:
    std::vector<Vector3> path; size_t at = 0; float repath = 0, stuck = 0, fireT = 0, side = 1, sideT = 0, hide = 0; Vector3 shelter{}; Vector3 last{}; bool held = false;
};
