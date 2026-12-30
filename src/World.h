// World.h - the running mission: owns gameplay objects and offers shared services to them.
#pragma once
#include "AudioManager.h"
#include "CameraController.h"
#include "Enemy.h"
#include "MissionManager.h"
#include "Particles.h"
#include "Player.h"
#include "Powers.h"

struct Grenade { Vector3 pos, vel; float fuse; bool hostile; };
struct FlashLight { Vector3 pos, col; float range, life, max; };
struct ShockRing { Vector3 pos; float r, speed, max; bool hit; };
struct Projectile { Attack kind; int weapon; Vector3 pos, vel; float life, age = 0, spin = 0; };
struct FirePatch { Vector3 pos; float life, tick = 0; };
struct StuckBolt { Matrix xf; Vector3 pos; float life; };
struct FeedLine { std::string text; float life; bool kill; };
struct Smoke { Vector3 pos; float life; };
struct Drone { float life = 0, gap = 0, yaw = 0; Vector3 pos{}; int target = -1; };
struct Strike { Vector3 pos; float t; int target; }; // target: enemy in the pool, or -1 for a fixed point

class World {
public:
    World(AudioManager& a, Particles& p, WeaponLibrary& l) : audio(a), fx(p), weapons(l) {}
    Level level; Player player; EnemyManager enemies; MissionManager mission; CameraController camera;
    AudioManager& audio; Particles& fx; WeaponLibrary& weapons;
    float marksmanT = 0;               // earliest time the next marksman may take aim: they fire in turn
    int difficulty = 1;                 // 0 easy, 1 normal, 2 hard, 3 nightmare
    int aimAssist = 0;                  // 0 off, 1 normal, 2 strong
    bool onTarget = false;              // an enemy is under the crosshair
    // Points and powers of this attempt. Game keeps the saved copy and updates it at checkpoints, so dying gives nothing away twice.
    int points = 0, powers[PW_COUNT]{}; int Earn(int n) { n = std::max(1, (int)roundf(n * kDifficulty[std::clamp(difficulty, 0, 3)].points)); points = std::min(points + n, 99999); return n; }
    float shieldT = 0, slowT = 0, scanT = 0; Drone drone; std::vector<Strike> strikes;
    bool UsePower(int id);              // false when it cannot be used here; then nothing is spent
    // Every mission is harder than the one before: 0 in the first, 1 in the last. Works on top of the difficulty setting.
    float Stage() const { return std::clamp((level.index - 1) / 7.0f, 0.0f, 1.0f); }
    float time = 0, hitMarker = 0, hitKill = 0, combatHeat = 0;
    bool hitHead = false;
    std::vector<Grenade> grenades; std::vector<FlashLight> flashes; std::vector<ShockRing> rings; std::vector<Smoke> smokes;
    std::vector<Projectile> shots; std::vector<FirePatch> fires; std::vector<StuckBolt> bolts;
    bool quiet = false;                 // set while a silent weapon deals damage
    float burnTick = 0;
    float dryT = 0; // seconds with no bullets at all
    std::vector<FeedLine> feed; void Feed(std::string t, bool kill = false) { feed.push_back({std::move(t), 4.5f, kill}); if (feed.size() > 6) feed.erase(feed.begin()); }
    int focus = -1; float useHold = 0;  // interactable under the crosshair
    int kills = 0, shotsFired = 0, shotsHit = 0;

    void Reset();
    void Update(const Input& in, float dt, float sens);
    void Submit(Renderer& r, bool firstPerson, float dt);
    void Flash(Vector3 p, Vector3 col, float range, float life) { flashes.push_back({p, col, range, life, life}); }
    void Explode(Vector3 p, float radius, float damage, bool hostile);
    void Shockwave(Vector3 p, float speed, float max);
    void BreakBarrel(int i);
    // Hitscan used by enemies. Returns the end point.
    Vector3 EnemyShot(Vector3 from, Vector3 dir, float damage, Color tracer);
    float Occlusion(Vector3 p) const { return level.world.Clear(p, player.Eye(), C_SIGHT) ? 0.0f : 1.0f; }
    bool SmokeBetween(Vector3 a, Vector3 b) const;
    float Alpha() const { return acc / kStep; }
    friend class Game; // the line-up still poses people directly
private:
    static constexpr float kStep = 1 / 120.0f;
    float acc = 0, aiAcc = 0, noiseT = 0, heartT = 0, ventT = 0;
    std::vector<Pose> people; std::vector<std::vector<Matrix>> peopleBones;
    CharacterModel personModel[3]; bool peopleLoaded = false;
    void FirePlayer(); void Interact(const Input& in, float dt); void UpdateProjectiles(float dt); void UpdateScenery(float dt); void Melee(); void UpdateShots(float dt); void UpdatePowers(float dt); void UpdateDropped(float dt); void FireBeam(Vector3 eye, Vector3 dir, Vector3 muzzle);
    void MarkHit(bool head, bool killed) { shotsHit++; hitMarker = 0.16f; hitHead = head; audio.Play(SFX_HIT, 0.5f, head ? 1.35f : 1); if (killed) { hitKill = 0.3f; audio.Play(SFX_KILL, 0.5f); } }
public:
    void LoadPeople(); void UnloadPeople();
};
