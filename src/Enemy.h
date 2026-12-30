// Enemy.h - enemy state, squads and the manager that owns them.
#pragma once
#include "CharacterModel.h"
#include "Weapon.h"
#include <map>

enum class AIState { Patrol, Investigate, Combat, Search, Retreat, Evade, Dead };
enum class Tactic { Think, Move, InCover, Peek, Hold };

struct Archetype {
    const char* name; float hp, armor, speed, height, bulk;
    int weapon;                         // WeaponId, -1 = rotary gun
    float damage; int burstMin, burstMax; float shotGap; float spread; // degrees at the first shot
    float view, prefer; Sfx shot;
};
const Archetype& TypeOf(EnemyType t);

// What an enemy carries. Better ranks and later missions bring better weapons, see GunFor.
struct EnemyGun { int weapon = 3; float damage = 8; int burstMin = 3, burstMax = 5; float gap = 0.1f, spread = 2.9f; int pellets = 1; float prefer = 15; Sfx shot = SFX_RIFLE; };
struct Enemy {
    bool active = false; int spawn = -1;
    EnemyType type{}; Faction faction{}; int group = 0;
    Body body; float yaw = 0, wantYaw = 0; Vector3 home{}; std::vector<Vector3> patrol; int patrolAt = 0;
    EnemyGun gun;
    float hp = 1, armor = 0; bool dead = false; float deadTime = 0;
    AIState state = AIState::Patrol; Tactic tactic = Tactic::Think;
    float stateT = 0, tacticT = 0, thinkT = 0, senseT = 0, detect = 0, idleT = 0;
    bool sees = false; float seenT = 99;
    std::vector<Vector3> path; size_t pathAt = 0; float repath = 0, stuckT = 0; Vector3 goal{}, lastPos{};
    Vector3 cover{}, peek{}; bool lowCover = false, flanker = false, stationary = false, retreated = false;
    int burst = 0, shotsLeft = 24; float gap = 0, reload = 0, exposed = 0, flinch = 0, crouch = 0, crouchWant = 0, aimAmt = 0; Vector3 aim{0, 0, -1};
    float phase = 0, moveWant = 0, barkT = 0, glint = -1, stepD = 0;
    float bossT = 0, slam = 0, shield = 0, stagger = 0; int bossPhase = 0, bossMode = 0; Vector3 sweep{};
    Vector3 prevVel{}, accel{}, hitDir{}; float recoil = 0; // for animation
    float burn = 0;                      // seconds left on fire
    Pose pose{}; Ragdoll rag; Matrix bones[B_COUNT]{};
    bool Boss() const { return type >= EnemyType::BossEke; }
    Vector3 Eye() const { return body.pos + V3(0, Mix(1.6f, 1.02f, crouch) * TypeOf(type).height, 0); }
};

struct Squad { Vector3 known{}; float knownAge = 999; bool aware = false; int alive = 0, total = 0; bool leader = false, hadLeader = false; float shoutT = 0; };

struct EnemyHit { Enemy* e = nullptr; float dist = 0; bool head = false, back = false, limb = false; Vector3 pos{}; };

class World;
class EnemyManager {
public:
    static const int kMax = 40;
    Enemy pool[kMax];
    std::map<int, Squad> squads;             // keyed by group
    int tier = 1;                            // 1..8: mission and difficulty, decides the weapons
    int shooters = 0;                        // attack tokens in use
    void Load(); void Unload();
    void Clear();
    Enemy* Spawn(const EnemySpawn& s, int index);
    void Step(World& w, float dt);           // fixed 60 Hz
    void Animate(World& w, float dt);
    void Submit(Renderer& r, const WeaponLibrary& lib, float glowTime);
    EnemyHit Raycast(Vector3 o, Vector3 d, float maxDist) const;
    void Damage(World& w, Enemy& e, float dmg, float pierce, Vector3 dir, Vector3 at, bool head, bool back = false);
    void Noise(World& w, Vector3 p, float radius, bool danger);
    void AlertGroup(World& w, int group, Vector3 p);
    int Alive(int group) const;              // -1 = every group
    bool AnyFighting() const;
    float Awareness() const;                 // 0..1, for the detection indicator
    Enemy* Boss();
private:
    std::map<std::pair<int, int>, CharacterModel> models;
    const CharacterModel& ModelFor(const Enemy& e);
};
