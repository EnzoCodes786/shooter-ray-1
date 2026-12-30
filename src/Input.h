// Input.h - one frame of player intent, filled from the keyboard and mouse or by the autopilot.
#pragma once
#include "Core.h"
struct Input {
    Vector2 move{}, look{};          // look in radians
    bool jump = false, crouch = false, sprint = false;
    bool fire = false, firePressed = false, aim = false, reload = false;
    bool use = false, usePressed = false, grenade = false, melee = false, torch = false;
    int weapon = -1, category = -1, wheel = 0;
    bool inspect = false;
};
