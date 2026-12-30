// Core.h - shared maths helpers, random numbers and small utilities.
#pragma once
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

inline Vector3 V3(float x, float y, float z) { return Vector3{x, y, z}; }
inline Vector3 Flat(Vector3 v) { return Vector3{v.x, 0, v.z}; }
inline Vector3 Neg(Vector3 v) { return Vector3{-v.x, -v.y, -v.z}; }
inline Vector3 Cross(Vector3 a, Vector3 b) { return Vector3CrossProduct(a, b); }
inline float Dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Len(Vector3 a) { return sqrtf(Dot(a, a)); }
inline float Dist(Vector3 a, Vector3 b) { return Len(a - b); }
inline float DistXZ(Vector3 a, Vector3 b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
inline Vector3 Norm(Vector3 a) { float l = Len(a); return l > 1e-6f ? a * (1.0f / l) : Vector3{0, 0, 0}; }
inline Vector3 Mix(Vector3 a, Vector3 b, float t) { return a + (b - a) * t; }
inline float Mix(float a, float b, float t) { return a + (b - a) * t; }
inline float Sat(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float Smooth(float t) { t = Sat(t); return t * t * (3 - 2 * t); }
// Frame-rate independent smoothing towards a target.
inline float Damp(float a, float b, float rate, float dt) { return Mix(a, b, 1.0f - expf(-rate * dt)); }
inline Vector3 Damp(Vector3 a, Vector3 b, float rate, float dt) { return Mix(a, b, 1.0f - expf(-rate * dt)); }
inline float Approach(float a, float b, float step) { return a < b ? std::min(a + step, b) : std::max(a - step, b); }
inline float WrapAngle(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
// Yaw 0 looks along -Z; positive yaw turns right (towards +X).
inline Vector3 DirFromAngles(float yaw, float pitch) {
    return {sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)};
}
inline float YawOf(Vector3 d) { return atan2f(d.x, -d.z); }
inline Color Shade(Color c, float k) {
    auto f = [k](unsigned char v) { return (unsigned char)std::clamp(v * k, 0.0f, 255.0f); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}
inline Color Mix3(Color a, Color b, float t) { auto m = [&](int x, int y) { return (unsigned char)(x + (y - x) * t); }; return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)}; }
inline Color WithAlpha(Color c, float a) { c.a = (unsigned char)(Sat(a) * 255); return c; }

struct Spring3 { // slightly underdamped, so that things overshoot and settle
    Vector3 x{}, v{};
    void Step(Vector3 target, float k, float c, float dt) { for (int n = std::max(1, (int)ceilf(dt * 120)), i = 0; i < n; i++) { float h = dt / n; v = v + ((target - x) * k - v * c) * h; x = x + v * h; } }
};
struct Rng {
    uint32_t s = 0x9E3779B9u;
    explicit Rng(uint32_t seed = 1) { s = seed * 747796405u + 2891336453u; if (!s) s = 1; }
    uint32_t Next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float F() { return (Next() & 0xFFFFFF) / 16777216.0f; }
    float R(float a, float b) { return a + (b - a) * F(); }
    int I(int a, int b) { return a + (int)(Next() % (uint32_t)(b - a + 1)); } // inclusive
    bool Chance(float p) { return F() < p; }
    Vector3 Unit() {
        float z = R(-1, 1), a = R(0, 2 * PI), r = sqrtf(1 - z * z);
        return {r * cosf(a), z, r * sinf(a)};
    }
};
inline Rng& GRng() { static Rng r(77); return r; }

// Matrix whose local +X/+Y/+Z map to the given axes, at position p.
inline Matrix Basis(Vector3 x, Vector3 y, Vector3 z, Vector3 p) {
    Matrix m;
    m.m0 = x.x; m.m4 = y.x; m.m8 = z.x;  m.m12 = p.x;
    m.m1 = x.y; m.m5 = y.y; m.m9 = z.y;  m.m13 = p.y;
    m.m2 = x.z; m.m6 = y.z; m.m10 = z.z; m.m14 = p.z;
    m.m3 = 0;   m.m7 = 0;   m.m11 = 0;   m.m15 = 1;
    return m;
}
// Local -Z looks along dir.
inline Matrix LookBasis(Vector3 dir, Vector3 upHint, Vector3 p) {
    Vector3 z = Neg(Norm(dir));
    Vector3 x = Vector3CrossProduct(upHint, z);
    if (Len(x) < 1e-4f) x = Vector3CrossProduct(V3(0, 0, 1), z);
    if (Len(x) < 1e-4f) x = V3(1, 0, 0);
    x = Norm(x);
    return Basis(x, Vector3CrossProduct(z, x), z, p);
}
inline Vector3 XformDir(Vector3 v, const Matrix& m) {
    return {m.m0 * v.x + m.m4 * v.y + m.m8 * v.z, m.m1 * v.x + m.m5 * v.y + m.m9 * v.z,
            m.m2 * v.x + m.m6 * v.y + m.m10 * v.z};
}
inline Vector3 XformPoint(Vector3 v, const Matrix& m) { return Vector3Transform(v, m); }

namespace Paths {
// Absolute path of a file shipped with, or written by, the game.
std::string Asset(const std::string& rel);
std::string Save(const std::string& rel); void UseSaveFolder(const std::string& dir);
}
