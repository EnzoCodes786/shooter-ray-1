// Level.h - everything a mission consists of, as plain data.
#pragma once
#include "NavGrid.h"
#include "Renderer.h"
#include <string>

// A renderable object made of one mesh per material.
struct PartModel {
    struct Part { Mat mat; Mesh mesh; };
    std::vector<Part> parts;
    BoundingBox box{};
    void From(MeshBuilder& mb);
    void Unload();
    void Submit(Renderer& r, const Matrix& xf, float glow = 1, bool shadow = true, bool view = false, Vector3 tint = {1, 1, 1}) const;
};
BoundingBox TransformBox(const BoundingBox& b, const Matrix& m);

enum class EnemyType { Infantry, Heavy, Sniper, Leader, Elite, BossEke, BossLorne, BossRoe };
enum class Faction { Provost, Ashcoat, Choir };
enum class Speaker { Ansa, Wick, Dov, Ilke, Roe, Eke, Lorne, Provost, Ashcoat, Narrator };

struct EnemySpawn {
    EnemyType type; Faction faction; Vector3 pos; float yaw = 0; int group = 0;
    bool alerted = false;             // knows where the player is from the start
    std::vector<Vector3> patrol;
};

struct Event {
    enum Kind { Say, Spawn, Unlock, Lock, Music, Explode, Shake, Alarm, Lights, Give, Bell, Collapse, Autosave } kind;
    int a = 0;
    float delay = 0;                  // seconds after the event list starts
    Vector3 p{};
    std::string text;
};
struct Objective {
    enum Kind { Reach, Use, Kill, Hold, Choice } kind;
    std::string text;
    Vector3 target{}; float radius = 3;
    int tag = 0, count = 1;           // Use: interactable tag; Kill: enemy group
    float time = 0;                   // Hold: duration; Reach: time limit when above zero
    std::vector<Event> start, done;
    bool checkpoint = true;
};
struct Trigger { BoundingBox box; std::vector<Event> events; bool fired = false; int fromObjective = 0; };

enum class ItemKind { Weapon, Ammo, Medkit, Armor, Grenade, NameTag, Note, Switch, Charge, Person, Console };
struct Interactable {
    ItemKind kind; Vector3 pos; float yaw = 0;
    std::string prompt, title, text;  // title and text: notes, name tags
    int tag = -1, value = 0;          // value: weapon id or amount
    float hold = 0;                   // seconds the key must be held
    bool used = false;
    int person = 0;                   // Speaker shown for Person
    bool dropped = false, falling = false; Vector3 vel{}; float air = 0; // a weapon let go by a dying enemy; not part of the level
};
struct Door {
    Vector3 pos{}, size{}; bool alongX = true, locked = false, startLocked = false;
    int lockSide = 0;                 // non-zero: lock as soon as the player is well inside, on this side
    int collider = -1; float open = 0; PartModel model;
};
struct StaticLight { PointLight l; int group = 0; float flicker = 0; bool on = true; Vector3 base{}; };
struct Barrel { Vector3 pos; int collider; float hp = 40, fuse = -1; bool dead = false; };
struct Spinner { PartModel model; Vector3 pos, axis{0, 1, 0}; float speed = 1, swing = 0; }; // swing > 0: pendulum
struct Sign { Mesh mesh; Texture2D tex; BoundingBox box; float glow; };
struct Chunk { Mesh mesh; Mat mat; BoundingBox box; };
struct Placed { const struct ScanModel* model; const char* only; Matrix xf; Vector3 tint, pos; float reach; }; // a photo-scanned object; not drawn beyond reach
struct Shot { Vector3 from, to, lookFrom, lookTo; float time; std::string text; };
struct SteamVent { Vector3 pos, dir; float size, timer = 0; bool fire = false; };
struct SoundSpot { Vector3 pos; int sound; float range; };

struct Level {
    int index = 0;
    std::string title, subtitle;
    Environment env;
    CollisionWorld world;
    NavGrid nav;
    std::vector<Chunk> chunks;
    std::vector<Placed> placed;
    std::vector<StaticLight> lights;
    std::vector<Door> doors;
    std::vector<Barrel> barrels;
    std::vector<Spinner> spinners;
    std::vector<Sign> signs;
    std::vector<SteamVent> vents;
    std::vector<Interactable> items;
    std::vector<EnemySpawn> spawns;
    std::vector<Trigger> triggers;
    std::vector<Objective> objectives;
    std::vector<Shot> intro, outro;
    std::vector<Event> opening;       // lines spoken once play starts
    std::vector<Vector3> perches;     // boss positions
    Vector3 start{}; float startYaw = 0;
    int ambience = 0, music = 0;
    bool torch = false;               // torch on at the start
    float killY = -30;
    Vector3 collapseFrom{}, collapseDir{}; // direction of the bridge collapse in mission 7
    void Unload();
};
