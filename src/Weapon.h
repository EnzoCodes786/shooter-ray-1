// Weapon.h - data-driven weapons. To add one: extend WeaponId, add a row to kWeapons and a model in WeaponLibrary.
#pragma once
#include "Level.h"
#include "Synth.h"

enum WeaponId { W_PISTOL, W_HEAVY, W_SMG, W_RIFLE, W_BURST, W_SHOTGUN, W_SNIPER, // saved by index: only ever append
                W_WASP, W_MAGPIE, W_DMR, W_LMG, W_FLAMER, W_LAUNCHER, W_ROCKET, W_CROSSBOW, W_LANCE, W_COUNT };
enum WeaponCategory { CAT_SIDEARM, CAT_SMG, CAT_RIFLE, CAT_SHOTGUN, CAT_MARKSMAN, CAT_HEAVY, CAT_LAUNCHER, CAT_SPECIAL, CAT_COUNT };
extern const char* const kCategoryName[CAT_COUNT];
enum class Attack { Bullet, Grenade, Rocket, Bolt, Flame, Beam };
enum WeaponFlags { WF_HANDGUN = 1, WF_PUMP = 2, WF_BOLT = 4, WF_SCOPE = 8, WF_NOSHELL = 16 };
enum class FireMode { Semi, Auto, Burst };

struct WeaponDef {
    const char* name; const char* cls;
    FireMode mode;
    float damage, headMult, rpm;
    int pellets, mag, reserve;
    float reload;            // seconds; per shell when shellReload is set
    bool shellReload;
    float hipSpread, adsSpread, bloom;   // degrees
    float kick, kickSide, recover;       // degrees per shot; recovery rate
    Vector2 pattern[8];                  // recoil shape, repeated while firing
    float falloffStart, falloffEnd, minDamage; // metres, metres, fraction
    float adsFov, adsTime, weight;       // zoom factor, seconds, movement factor
    float pierce;                        // share of armour ignored
    float shake;
    Sfx shot;
    int cat; Attack attack;
    float speed, blast, noise;           // projectile m/s; explosion radius; how far enemies hear a shot, metres
    int flags;
};
const WeaponDef& Def(int id);

struct ScanModel;
struct ScanPiece { const ScanModel* model; const char* only; Matrix xf; };
// A moving part: built shapes, photo-scanned pieces, or both.
struct WeaponPart { PartModel built; std::vector<ScanPiece> scans; void Submit(Renderer& r, const Matrix& m, float glow = 1, bool shadow = true, bool view = false) const; void Unload() { built.Unload(); scans.clear(); } };
struct WeaponModel {
    WeaponPart body, mag, slide; Vector3 muzzle, fore, eject; float sightY, sightZ, slideTravel;
    Vector3 magHand{-0.004f, -0.09f, -0.13f}, magOut{-0.02f, -0.26f, 0.05f}; // reload: where the left hand grabs, how the magazine leaves
    Vector3 hip{};            // added to the usual resting position
    float sightX = 0;
    float drum = 0, drumY = 0; // radians the magazine turns per shot, and the height of its axis
    float string = 0;         // half width of a bow; zero for none
    BoundingBox box{};
};

class WeaponLibrary {
public:
    void Load();
    void Unload();
    const WeaponModel& Get(int id) const { return models[id]; }
    void SubmitWorld(Renderer& r, int id, const Matrix& m) const;
    void SubmitString(Renderer& r, const WeaponModel& w, const Matrix& m, float pull, bool view) const; // pull: 1 = drawn
    PartModel arm[2], grenade, rotary, knife, bolt, rocket, shell40, cord; // cord: a unit cylinder along -Z
    Texture2D icon[W_COUNT]{};                       // side views for the HUD
    void MakeIcons(Renderer& r);
private:
    WeaponModel models[W_COUNT];
    std::vector<RenderTexture2D> iconTargets;
    void LoadNew();
};

// Ammunition and firing state of everything the player carries.
class Arsenal {
public:
    struct Slot { bool owned = false; int mag = 0, reserve = 0; } slot[W_COUNT];
    int cur = W_PISTOL, want = W_PISTOL;
    float swap = 0;          // 1 = lowered; switches model at the bottom
    float reloadT = -1;      // progress 0..1, below zero when idle
    float charge = 0, drawn = 0;   // beam charge 0..1; seconds since the weapon came up
    int last[CAT_COUNT]{W_PISTOL, W_SMG, W_RIFLE, W_SHOTGUN, W_SNIPER, W_LMG, W_LAUNCHER, W_CROSSBOW};
    float cooldown = 0, bloom = 0, slideT = 0, pumpT = 1;
    int burstLeft = 0, patternAt = 0;
    float sinceShot = 9;
    float reloadSpeed = 1;
    float reserveScale = 1;

    void Give(int id, bool select);
    bool AddAmmo(float fraction);       // of each owned weapon's reserve; false when already full
    int MaxReserve(int id) const { return (int)(Def(id).reserve * reserveScale); }
    void Select(int id);
    void Cycle(int dir);
    int InCategory(int cat, bool next) const; // -1 when none is owned
    void StartReload();
    void CancelReload() { reloadT = -1; }
    // Advances timers. Returns the number of shots fired this frame.
    int Update(float dt, bool trigger, bool pressed, bool blocked, class AudioManager& audio);
    bool Busy() const { return swap > 0.05f || cur != want; }
    const WeaponDef& D() const { return Def(cur); }
    bool Is(int flag) const { return Def(cur).flags & flag; }
};
