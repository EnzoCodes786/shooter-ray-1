// CharacterModel.h - rigidly skinned humanoids posed by joint positions (IK when alive, verlet when dead).
#pragma once
#include "Level.h"

enum Bone { B_PELVIS, B_CHEST, B_HEAD, B_UARM_L, B_UARM_R, B_FARM_L, B_FARM_R, B_THIGH_L, B_THIGH_R, B_SHIN_L, B_SHIN_R, B_FOOT_L, B_FOOT_R, B_CAPE, B_COUNT };

struct Pose { // index 0 = left, 1 = right
    Vector3 pelvis, neck, head, shoulder[2], elbow[2], hand[2], hip[2], knee[2], foot[2];
    Vector3 fwd{0, 0, -1}, look{0, 0, -1};
    Matrix weapon{}; Vector3 cloth{};            // cloth: how far coat tails and capes swing
    Vector3* Points() { return &pelvis; }
    static constexpr int kPoints = 15;
};

struct AnimInput {
    Vector3 pos{}, vel{}; float yaw = 0, height = 1;     // height scales the whole body
    Vector3 aim{0, 0, -1}; float aimAmt = 0;              // 0 = weapon lowered, 1 = shouldered
    float crouch = 0, phase = 0, flinch = 0, time = 0, bulk = 1, reload = 0, slam = 0;
    Vector3 gripFore{0, 0.03f, -0.3f};                    // left hand position on the weapon
    Vector3 accel{}, hit{}; float recoil = 0, burn = 0, alert = 0; // smoothed acceleration; direction of the last hit; 0..1 values
    bool hipFire = false, unarmed = false;
};

class CharacterModel {
public:
    void Build(EnemyType type, Faction f);
    void BuildPerson(Speaker who);
    void Unload() { model.Unload(); }
    void Submit(Renderer& r, const Matrix* bones, Vector3 pos, float glow, float height) const;
    static void Animate(const AnimInput& in, Pose& out);
    static void Bones(const Pose& p, Matrix* out, float height);
private:
    struct Look { Color coat, under, armor, trim, visor; float bulk = 1; int head = 0; bool plates = true, cape = false, pack = false, halo = false, antenna = false; float visorGlow = 0.5f; };
    PartModel model;
    void BuildLook(const Look& l);
};

struct Ragdoll {
    Vector3 prev[Pose::kPoints]; bool active = false; float age = 0;
    void Start(Pose& p, Vector3 bodyVel, Vector3 impulse, Vector3 hitPoint);
    void Update(Pose& p, const CollisionWorld& w, float dt, float height);
};
