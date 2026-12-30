// MeshBuilder.h - procedural geometry. Everything visible in the game is built through this class.
#pragma once
#include "Core.h"
#include <map>
#include <functional>

enum Mat : uint8_t {
    M_CONCRETE, M_PANEL, M_BRICK, M_ASPHALT, M_METAL, M_RUST, M_WOOD, M_GROUND, M_SNOW, M_ROCK,
    M_TILE, M_PLASTER, M_FOLIAGE, M_PLAIN, M_GRATE, M_CLOTH, M_PAVING, M_MARBLE,
    M_GUNMETAL, M_POLYMER, M_WALNUT, M_LEATHER, M_BARK, M_HESSIAN, M_NEEDLE, M_GRASS, M_COUNT // NEEDLE and GRASS are cut-out textures
};

// CPU-side vertex streams. uv2.x is a bone index (characters) or sway weight (foliage);
// uv2.y is roughness, plus 1 when the surface is metallic. Colour alpha below 255 means emissive.
struct MeshData {
    std::vector<float> pos, nrm, uv, uv2;
    std::vector<unsigned char> col;
    int VertexCount() const { return (int)pos.size() / 3; }
    Mesh Upload() const;
    BoundingBox Bounds() const;
};

class MeshBuilder {
public:
    MeshBuilder() : xf(MatrixIdentity()) {}
    // --- state applied to the primitives that follow ---
    Matrix xf;
    Mat mat = M_PLAIN;
    Color tint = WHITE;
    float rough = 0.75f;
    bool metal = false;
    float glow = 0;     // emissive strength 0..1
    float extra = 0;    // bone index or sway weight
    float uvScale = 1;

    MeshBuilder& M(Mat m, Color c = WHITE, float r = 0.8f, bool met = false) {
        mat = m; tint = c; rough = r; metal = met; glow = 0; return *this;
    }
    MeshBuilder& Glow(Color c, float g) { mat = M_PLAIN; tint = c; glow = g; metal = false; rough = 0.5f; return *this; }
    void At(Vector3 p, float yaw = 0) { xf = MatrixMultiply(MatrixRotateY(-yaw), MatrixTranslate(p.x, p.y, p.z)); }
    void Reset() { xf = MatrixIdentity(); }

    void BeginAt(Vector3 localCentre) { Begin(localCentre); } // choose the output chunk for TriN calls
    void Tri(Vector3 a, Vector3 b, Vector3 c);
    void TriN(Vector3 a, Vector3 b, Vector3 c, Vector3 na, Vector3 nb, Vector3 nc);
    void TriC(const Vector3 p[3], const Vector3 n[3], const Color c[3], const Vector2 t[3]) { Color keep = tint; for (int i = 0; i < 3; i++) { tint = c[i]; Vert(p[i], n[i]); cur->uv.push_back(t[i].x); cur->uv.push_back(t[i].y); } tint = keep; } // after BeginAt
    // A smooth surface from a function of (u around 0..1, v along 0..1). `sheet`: open and visible from both sides. `col` may be null.
    void Surface(int nu, int nv, const std::function<Vector3(float, float)>& f, const std::function<Color(float, float)>& col = nullptr, bool sheet = false);
    void Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d); // counter-clockwise
    void Card(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n, float swayBase, float swayTip); // whole texture once; c and d are the tip
    void Box(Vector3 c, Vector3 size);
    void Bevel(Vector3 c, Vector3 size, float b);
    void Wedge(Vector3 c, Vector3 size);                              // ramp rising towards -Z
    void Cyl(Vector3 a, Vector3 b, float ra, float rb, int seg = 12, bool caps = true);
    void Ball(Vector3 c, Vector3 r, int seg = 12, int rings = 8);
    void Capsule(Vector3 a, Vector3 b, float ra, float rb, int seg = 10);
    void Rock(Vector3 c, Vector3 r, uint32_t seed);
    void Torus(Vector3 c, Vector3 axis, float R, float r, int seg = 24, int sides = 8);
    void Lathe(Vector3 base, const std::vector<Vector2>& profile, int seg = 20); // profile = (radius, height)

    // Output: one stream (models) or one stream per material and grid cell (levels).
    struct Key { int mat, cx, cz; bool operator<(const Key& o) const {
        return mat != o.mat ? mat < o.mat : (cx != o.cx ? cx < o.cx : cz < o.cz); } };
    std::map<Key, MeshData> streams;
    float cell = 0; // 0 = no spatial split

private:
    MeshData* cur = nullptr;
    void Begin(Vector3 localCentre);
    void Vert(Vector3 p, Vector3 n);
};
