// LevelBuilder.h - reusable environment components. Missions are assembled from these.
#pragma once
#include "Level.h"

struct Opening { float at, width, height = 2.5f, sill = 0; }; // "at" is metres along the wall
static const Opening kNoWall{0, 1e6f, 1e6f, 0};                // leaves the whole side open, for rooms that share a wall

class LevelBuilder {
public:
    LevelBuilder(Level& level, uint32_t seed);
    void Finish(const std::vector<Vector3>& navSeeds); // builds collision, navigation, light occlusion, GPU meshes
    std::vector<float> atlas;                          // octahedral light distances, uploaded by the caller

    Level& L;
    MeshBuilder mb;
    Rng rng;

    // --- photo-scanned objects; false when the file is missing, so that the caller can build a shape instead ---
    bool Place(const char* model, Vector3 base, float yaw, float scale = 1, const char* only = "", Vector3 tint = {1, 1, 1});
    bool Fit(const char* model, Vector3 base, Vector3 size, float yaw, const char* only = "", Vector3 tint = {1, 1, 1}); // stretched to a size
    Rng art; // for decoration only, so that layout never depends on which files are present

    // --- primitives ---
    int Block(Vector3 c, Vector3 s, Mat m, Color t = WHITE, Surface sf = S_STONE, uint8_t flags = C_ALL, float rough = 0.85f, bool metal = false);
    void Deco(Vector3 c, Vector3 s, Mat m, Color t = WHITE, float rough = 0.85f, bool metal = false);
    void Glow(Vector3 c, Vector3 s, Color t, float strength);
    void Solid(Vector3 c, Vector3 s, Surface sf = S_STONE, uint8_t flags = C_ALL) { L.world.Add(c, s, sf, flags); }
    void Floor(float x0, float z0, float x1, float z1, float y, Mat m, Color t = WHITE, Surface sf = S_STONE, float rough = 0.85f);
    void Ceiling(float x0, float z0, float x1, float z1, float y, Mat m, Color t = WHITE);
    void Wall(Vector3 a, Vector3 b, float h, float th, Mat m, Color t = WHITE, std::vector<Opening> holes = {}, Surface sf = S_STONE);
    void Room(float x0, float z0, float x1, float z1, float y, float h, Mat wall, Mat floor, Mat ceil, Color wt, Color ft,
              std::vector<Opening> north = {}, std::vector<Opening> south = {}, std::vector<Opening> west = {}, std::vector<Opening> east = {});
    void Corridor(float x0, float z0, float x1, float z1, float y, float h, Mat wall, Mat floor, Color wt, Color ft, bool alongZ);
    void Barrier(float x0, float z0, float x1, float z1); // invisible level boundary
    void Stairs(Vector3 foot, float yaw, float width, float rise, Mat m = M_CONCRETE, bool rail = true); // axis-aligned yaw
    void Catwalk(Vector3 a, Vector3 b, float width, bool rails = true);
    int AddDoor(Vector3 p, bool alongX, float w, float h, bool locked);
    int Light(Vector3 p, Vector3 col, float range, float power, int group = 0, float flicker = 0);

    // --- city ---
    void Building(float x, float z, float w, float d, float h, int style, Vector3 facing);
    void Road(float x0, float z0, float x1, float z1, bool alongZ);
    void StreetLamp(float x, float z, float yaw, bool lit);
    void Car(float x, float z, float yaw, Color c, bool burnt = false);
    void Van(float x, float z, float yaw, Color c, bool patrol = false);
    void Rubble(float x, float z, float r, int n, float y = 0);
    void Relay(float x, float z, float h);  // Carillon relay tower, collides at the legs
    void SignText(Vector3 p, float yaw, float width, const char* text, Color fg, Color bg, float glow = 0);
    void Kiosk(float x, float z, float yaw);
    void Bench(float x, float z, float yaw);

    // --- military and industry ---
    void Crate(float x, float z, float s, float y = 0, Color c = {150, 140, 110, 255});
    void CrateStack(float x, float z, int seed);
    void Container(float x, float z, bool alongX, Color c, float y = 0);
    void Jersey(float x, float z, bool alongX, int n = 1);
    void Sandbags(float x, float z, bool alongX, float len);
    void BarrelProp(float x, float z, Color c, float y = 0);
    void Explosive(float x, float z, float y = 0);
    void Fence(Vector3 a, Vector3 b, float h = 2.6f);
    void Pipe(Vector3 a, Vector3 b, float r, Color c = {120, 124, 120, 255}, bool solid = false);
    void Tank(float x, float z, float r, float h, Color c, float y = 0);
    void WatchTower(float x, float z, float h, float yaw);
    void Truck(float x, float z, float yaw);
    void Machine(float x, float z, float w, float d, float h, uint32_t seed, float y = 0);
    void Column(float x, float z, float r, float h, Mat m, Color t = WHITE, float y = 0);
    void Beam(Vector3 a, Vector3 b, float w, Mat m = M_RUST, Color t = WHITE);
    void CeilingLamp(Vector3 p, Vector3 col, float range, float power, int group = 0, float flicker = 0, bool alongX = true);
    void WallLamp(Vector3 p, Vector3 n, Vector3 col, float range, float power, int group = 0, float flicker = 0);
    void Bell(Vector3 p, float r, bool swing);

    // --- interior props ---
    void Desk(float x, float z, float yaw, bool computer, float y = 0);
    void Shelf(float x, float z, float yaw, float y = 0, float w = 2.0f);
    void ServerRack(float x, float z, float yaw, float y = 0);
    void Bed(float x, float z, float yaw, float y = 0);
    void Specimen(float x, float z, float y = 0);
    void Cabinet(float x, float z, float yaw, float y = 0);

    // --- nature ---
    void Pine(float x, float z, float h);
    void DeadTree(float x, float z, float h);
    void Boulder(float x, float z, float r, float squash = 0.7f);
    void Log(float x, float z, float yaw, float len);
    void Grass(float x, float z, float r, int n, Color c = {120, 130, 80, 255});
    void Tent(float x, float z, float yaw, bool burnt);
    void Fire(float x, float z, float y = 0);
    void Terrain(float x0, float z0, float size, float cell, Mat m, Color t, Surface sf, float (*height)(float, float));
    float Y(float x, float z) const { return L.world.terrain.Valid() ? L.world.terrain.At(x, z) : 0; }

    // --- gameplay ---
    void Enemy(EnemyType t, Faction f, Vector3 p, int group, float yaw = PI, std::vector<Vector3> patrol = {}, bool alerted = false);
    void Item(ItemKind k, Vector3 p, int value = 0, float yaw = 0);
    void Weapon(Vector3 p, int id, int tag = -1);
    void Name(Vector3 p, const char* name, const char* text);
    void Note(Vector3 p, const char* title, const char* text);
    void Use(ItemKind k, Vector3 p, float yaw, const char* prompt, int tag, float hold);
    void Person(Vector3 p, float yaw, Speaker who, const char* prompt, int tag);
    Trigger& OnEnter(Vector3 a, Vector3 b, std::vector<Event> ev, int fromObjective = 0);
    Objective& Goal(Objective::Kind k, const char* text, Vector3 target, float radius = 3);

private:
    Mesh SignMesh(float w, float h);
    void BakeLights();
};

// Short constructors for mission scripts.
inline Event Say(Speaker s, const char* t, float delay = 0) { Event e{Event::Say}; e.a = (int)s; e.text = t; e.delay = delay; return e; }
inline Event Ev(Event::Kind k, int a = 0, float delay = 0, Vector3 p = {}) { Event e{k}; e.a = a; e.delay = delay; e.p = p; return e; }

using MissionBuilder = void (*)(LevelBuilder&);
void BuildMission1(LevelBuilder&); void BuildMission2(LevelBuilder&); void BuildMission3(LevelBuilder&); void BuildMission4(LevelBuilder&);
void BuildMission5(LevelBuilder&); void BuildMission6(LevelBuilder&); void BuildMission7(LevelBuilder&); void BuildMission8(LevelBuilder&);
