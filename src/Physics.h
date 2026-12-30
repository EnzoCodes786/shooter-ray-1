// Physics.h - static collision world: boxes in a uniform grid plus an optional height field.
#pragma once
#include "Core.h"
#include "Particles.h" // Surface

enum ColliderFlags : uint8_t { C_MOVE = 1, C_SHOT = 2, C_SIGHT = 4, C_ALL = 7, C_FENCE = 1 /* blocks bodies only */, C_GLASS = 3 };

struct Collider {
    BoundingBox box{};
    uint8_t flags = C_ALL;
    Surface surf = S_STONE;
    bool active = true;
    int door = -1;       // index of the door that owns this collider
    bool locked = false; // locked doors block path finding
};
struct RayHit {
    bool hit = false;
    float dist = 0;
    Vector3 pos{}, normal{0, 1, 0};
    Surface surf = S_STONE;
    int collider = -1;
};
struct HeightField {
    float x0 = 0, z0 = 0, cell = 2; int w = 0, h = 0;
    std::vector<float> y;
    bool Valid() const { return w > 1; }
    float At(float x, float z) const;
    Vector3 Normal(float x, float z) const;
};
struct Body { // feet position
    Vector3 pos{}, vel{};
    float radius = 0.34f, height = 1.8f;
    bool grounded = false;
    float stepped = 0; // height gained by stepping up this move, used to smooth the camera
};

class CollisionWorld {
public:
    std::vector<Collider> boxes;
    HeightField terrain;
    Surface terrainSurf = S_DIRT;
    void Clear();
    int Add(Vector3 centre, Vector3 size, Surface s = S_STONE, uint8_t flags = C_ALL);
    void Build(); // call once after the last Add
    RayHit Raycast(Vector3 o, Vector3 dir, float maxDist, uint8_t mask) const;
    bool Clear(Vector3 a, Vector3 b, uint8_t mask) const { float d = Dist(a, b); return d < 0.01f || !Raycast(a, (b - a) * (1 / d), d - 0.02f, mask).hit; }
    bool Overlaps(const BoundingBox& b, uint8_t mask, bool ignoreDoors = false) const;
    float GroundHeight(float x, float z, float yTop, Surface* s = nullptr) const;
    void Move(Body& b, float dt, float stepHeight = 0.45f) const;
    BoundingBox bounds{};
private:
    static constexpr float kCell = 4.0f;
    int gw = 0, gh = 0; float gx = 0, gz = 0;
    std::vector<std::vector<int>> grid;
    template <class F> void Query(const BoundingBox& b, F f) const;
};
