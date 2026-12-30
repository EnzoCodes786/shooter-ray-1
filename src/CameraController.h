// CameraController.h - first-person camera feel and cinematic shots.
#pragma once
#include "Level.h"
#include "Player.h"

class CameraController {
public:
    Camera3D cam{};
    float trauma = 0;               // 0..1, decays; shake = trauma squared
    float baseFov = 75;
    void Shake(float amount) { trauma = std::min(1.0f, trauma + amount); }
    // alpha blends the last two fixed steps.
    void Follow(const Player& p, float alpha, float dt);
    // Plays a list of shots; returns false once they are over.
    bool Cinematic(const std::vector<Shot>& shots, float time);
    static float Length(const std::vector<Shot>& s) { float t = 0; for (auto& x : s) t += x.time; return t; }
private:
    float roll = 0, clock = 0, fov = 75;
};
