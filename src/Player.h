// Player.h - movement, health, armour and the first-person view model.
#pragma once
#include "Input.h"
#include "Physics.h"
#include "Weapon.h"

enum Upgrade { UP_VITALITY, UP_PLATING, UP_STEADY, UP_QUICK, UP_POCKETS, UP_LIGHT, UP_COUNT };
struct UpgradeInfo { const char* name; const char* text; };
extern const UpgradeInfo kUpgrades[UP_COUNT];

struct DamageMark { Vector3 from; float life; };

class Player {
public:
    Body body;
    Vector3 prevPos{};                      // for interpolation between fixed steps
    float yaw = 0, pitch = 0;
    float crouch = 0, sprintAmt = 0, ads = 0;
    float hp = 100, armor = 0;
    int grenades = 2;
    int upgrades[UP_COUNT]{};
    Arsenal arms;
    bool torch = false, dead = false, god = false;
    float guard = 1;                   // the same, from the energy shield
    float ward = 1;                    // damage multiplier set by the retry assist
    float hurtFlash = 0, sinceHurt = 99, deadTime = 0;
    std::vector<DamageMark> marks;
    float bobPhase = 0, landDip = 0, stepSmooth = 0, moveSpeed = 0;
    float melee = -1, throwT = -1;          // animation progress 0..1
    Vector2 recoil{}, recoilVel{};          // degrees, springs back
    float viewKick = 0;
    Vector2 swayVel{};
    Spring3 swayP, swayR, kickP, kickR;    // weapon inertia and recoil: position and rotation
    float inspectT = -1, drumA = 0;        // inspection progress; angle of a revolving magazine

    void Spawn(Vector3 p, float yaw);
    float MaxHp() const { return 100 + upgrades[UP_VITALITY] * 20.0f; }
    float MaxArmor() const { return 60 + upgrades[UP_PLATING] * 20.0f; }
    void ApplyUpgrades();

    void Look(const Input& in, float dt, float sens);
    void Step(const Input& in, const CollisionWorld& w, float dt, class AudioManager& audio); // fixed step
    void Animate(const Input& in, float dt);
    void Hurt(float dmg, Vector3 from, class AudioManager& audio);
    void AddRecoil();
    Vector3 Eye() const { return EyeAt(body.pos); }
    Vector3 EyeAt(Vector3 p) const { return p + V3(0, Mix(1.62f, 1.0f, crouch) - stepSmooth, 0); }
    Vector3 Aim() const { return DirFromAngles(yaw, pitch); }
    float NoiseRadius() const;
    float Spread() const;                   // degrees, for shots and the crosshair

    // Submits the weapon and arms. Returns the muzzle position in world space.
    Vector3 SubmitView(Renderer& r, const WeaponLibrary& lib, const Camera3D& cam) const;
    Vector3 lastMuzzle{};
private:
    float coyote = 0, jumpBuf = 0, stepDist = 0; int foot = 0;
};
