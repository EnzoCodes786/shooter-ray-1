#include "CameraController.h"

void CameraController::Follow(const Player& p, float alpha, float dt) {
    clock += dt; trauma = std::max(0.0f, trauma - dt * 1.3f);
    Vector3 pos = p.EyeAt(Mix(p.prevPos, p.body.pos, alpha));
    float mv = Sat(p.moveSpeed / 4.3f) * (p.body.grounded ? 1 : 0) * (1 - p.ads * 0.75f);
    Vector3 f0 = DirFromAngles(p.yaw, 0), r{-f0.z, 0, f0.x};
    pos = pos + r * (sinf(p.bobPhase) * 0.022f * mv) + V3(0, -fabsf(cosf(p.bobPhase)) * 0.034f * mv - p.landDip, 0);
    float yaw = p.yaw + p.recoil.x * DEG2RAD, pitch = p.pitch + p.recoil.y * DEG2RAD;
    if (p.arms.Is(WF_SCOPE) && p.ads > 0.5f) { // breathing
        float k = 0.55f * p.ads * (1 - 0.15f * p.upgrades[UP_STEADY]) * Mix(1, 0.45f, p.crouch); yaw += sinf(clock * 0.9f) * 0.0032f * k; pitch += sinf(clock * 1.37f) * 0.0028f * k;
    }
    yaw += sinf(p.bobPhase) * 0.0016f * mv + sinf(clock * 0.53f) * 0.0009f; pitch += sinf(p.bobPhase * 2) * 0.0013f * mv * (1 + p.sprintAmt) + sinf(clock * 0.81f) * 0.0010f - p.landDip * 0.22f + p.kickR.x.x * 0.03f * (1 - p.ads * 0.5f);
    float s = trauma * trauma; auto n = [&](float o) { return sinf(clock * 37 + o) * 0.6f + sinf(clock * 61 + o * 2.3f) * 0.4f; };
    yaw += n(0) * s * 0.05f; pitch += n(2) * s * 0.05f;
    Vector3 side = Flat(p.body.vel); float strafe = Dot(side, r);
    roll = Damp(roll, -strafe * 0.0058f * (1 - p.ads * 0.8f), 8, dt);
    float rl = roll + n(4) * s * 0.05f + sinf(p.bobPhase) * 0.0035f * mv * (1 + p.sprintAmt) + p.kickR.x.z * 0.05f - (p.melee >= 0 ? sinf(p.melee * PI) * 0.035f : 0);
    if (p.dead) { float k = Smooth(p.deadTime * 1.4f); pos.y -= k * 1.2f; rl += k * 0.9f; pitch = Mix(pitch, 0.2f, k); }
    Vector3 f = DirFromAngles(yaw, std::clamp(pitch, -1.53f, 1.53f));
    Vector3 rt = Norm(Vector3CrossProduct(f, V3(0, 1, 0))), up = Vector3CrossProduct(rt, f);
    cam.position = pos; cam.target = pos + f; cam.up = Norm(up * cosf(rl) + rt * sinf(rl)); cam.projection = CAMERA_PERSPECTIVE;
    float want = baseFov * (1 + 0.09f * p.sprintAmt) * Mix(1, Def(p.arms.cur).adsFov, Smooth(p.ads));
    fov = Damp(fov, want, 22, dt); cam.fovy = 2 * atanf(tanf(fov * DEG2RAD * 0.5f) * 0.78f) * RAD2DEG; // setting is roughly horizontal at 4:3
}
bool CameraController::Cinematic(const std::vector<Shot>& shots, float t) {
    for (size_t i = 0; i < shots.size(); i++) {
        const Shot& s = shots[i];
        if (t < s.time || i + 1 == shots.size()) {
            float k = Smooth(0.08f + 0.84f * Sat(t / s.time));
            cam.position = Mix(s.from, s.to, k); cam.target = Mix(s.lookFrom, s.lookTo, k); cam.up = {0, 1, 0}; cam.fovy = 48; cam.projection = CAMERA_PERSPECTIVE;
            return t < s.time;
        }
        t -= s.time;
    }
    return false;
}
