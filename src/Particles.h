// Particles.h - pooled particles, decals, tracers, shock rings and weather.
#pragma once
#include "Core.h"
#include "Renderer.h"

enum Tile { T_SMOKE, T_GLOW, T_SPARK, T_STAR, T_RING, T_HOLE, T_SCORCH, T_BLOOD, T_FLAKE, T_LEAF, T_SHARD, T_STREAK, T_DUST, T_FIRE, T_RIPPLE, T_SOLID };
enum Surface : uint8_t { S_STONE, S_METAL, S_WOOD, S_DIRT, S_SNOW, S_FLESH, S_WATER, S_GLASS };

class CollisionWorld;

class Particles {
public:
    void Clear();
    void Update(float dt, const CollisionWorld* world);
    void Draw(const Camera3D& cam, Texture2D atlas);
    float amount = 1;                                       // share of rain, snow and sparks, lower on the Low preset
    void SetWeather(Weather w) { weather = w; }
    // roofCheck decides whether rain or snow falls around the camera (false when indoors).
    void UpdateWeather(const Camera3D& cam, float dt, const CollisionWorld* world);

    // --- effects ---
    void Impact(Vector3 p, Vector3 n, Surface s);
    void Muzzle(Vector3 p, Vector3 d, float scale);
    void Tracer(Vector3 a, Vector3 b, Color c, float width = 0.018f);
    void Explosion(Vector3 p, float scale);
    void Flame(Vector3 p, Vector3 v, float size, float life);
    void Blood(Vector3 p, Vector3 d);
    void Sparks(Vector3 p, Vector3 n, int count, Color c = {255, 190, 110, 255});
    void Smoke(Vector3 p, float size, Color c, float life = 2.5f);
    void Ring(Vector3 p, float r0, float r1, float life, Color c); // flat shock ring
    void Shell(Vector3 p, Vector3 v, bool big);
    void Laser(Vector3 a, Vector3 b, Color c, float w);     // drawn for one frame
    void Flare(Vector3 p, float size, Color c, float strength); // drawn for one frame
    int Alive() const { return alive; }

private:
    struct P {
        Vector3 p, v; float life, max, s0, s1, rot, spin, grav, drag; Color c; uint8_t tile, add; bool bounce, stretch;
    };
    struct Decal { Vector3 p, u, w; Color c; uint8_t tile; float life; };
    struct Line { Vector3 a, b; Color c; float w, life, max; };
    struct RingFx { Vector3 p; float r0, r1, life, max; Color c; };
    struct Drop { Vector3 p; float speed, floor, seed; };
    static const int kMax = 3000, kDecals = 320, kLines = 128;
    P pool[kMax]; int count = 0;
    Decal decals[kDecals]; int decalNext = 0;
    std::vector<Line> lines;
    std::vector<RingFx> rings;
    std::vector<Line> lasers;
    struct FlareFx { Vector3 p; float s; Color c; float k; };
    std::vector<FlareFx> flares;
    std::vector<Drop> drops;
    Weather weather = Weather::None;
    int alive = 0;
    float clock = 0;
    P* New();
    void AddDecal(Vector3 p, Vector3 n, float size, uint8_t tile, Color c, float life = 60);
};
