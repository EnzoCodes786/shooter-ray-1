#include "LevelBuilder.h"
#include "ScanLibrary.h"
#include "VehicleShape.h"
#include <atomic>
#include <cstring>
#include <thread>

// ------------------------------------------------------------------ PartModel / Level
void PartModel::From(MeshBuilder& mb) {
    box = {{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (auto& [k, d] : mb.streams) {
        if (!d.VertexCount()) continue;
        BoundingBox b = d.Bounds();
        box.min = Vector3Min(box.min, b.min); box.max = Vector3Max(box.max, b.max);
        parts.push_back({(Mat)k.mat, d.Upload()});
    }
    mb.streams.clear();
}
void PartModel::Unload() { for (auto& p : parts) UnloadMesh(p.mesh); parts.clear(); }
BoundingBox TransformBox(const BoundingBox& b, const Matrix& m) {
    BoundingBox r{{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (int i = 0; i < 8; i++) {
        Vector3 p = XformPoint(V3(i & 1 ? b.max.x : b.min.x, i & 2 ? b.max.y : b.min.y, i & 4 ? b.max.z : b.min.z), m);
        r.min = Vector3Min(r.min, p); r.max = Vector3Max(r.max, p);
    }
    return r;
}
void PartModel::Submit(Renderer& r, const Matrix& xf, float glow, bool shadow, bool view, Vector3 tint) const {
    BoundingBox b = TransformBox(box, xf);
    for (auto& p : parts) {
        DrawItem d; d.mesh = &p.mesh; d.mat = p.mat; d.xf = xf; d.box = b; d.glow = glow; d.castsShadow = shadow; d.tint = tint; d.movable = true;
        if (view) r.SubmitView(d); else r.Submit(d);
    }
}
void Level::Unload() {
    for (auto& c : chunks) UnloadMesh(c.mesh);
    for (auto& d : doors) d.model.Unload();
    for (auto& s : spinners) s.model.Unload();
    for (auto& s : signs) { UnloadMesh(s.mesh); UnloadTexture(s.tex); }
    *this = Level{};
}

// ------------------------------------------------------------------ finishing
LevelBuilder::LevelBuilder(Level& level, uint32_t seed) : L(level), rng(seed), art(seed * 31 + 7) { mb.cell = 24; }
bool LevelBuilder::Fit(const char* name, Vector3 p, Vector3 size, float yaw, const char* only, Vector3 tint) {
    const ScanModel* m = Scans().Get(name); if (!m) return false; BoundingBox b = m->Box(only); Vector3 s = b.max - b.min;
    Matrix x = MatrixMultiply(MatrixTranslate(-(b.min.x + b.max.x) / 2, -b.min.y, -(b.min.z + b.max.z) / 2), MatrixScale(size.x / s.x, size.y / s.y, size.z / s.z));
    x = MatrixMultiply(MatrixMultiply(x, MatrixRotateY(-yaw)), MatrixTranslate(p.x, p.y, p.z)); L.placed.push_back({m, only, x, tint, p, 25 + 65 * std::max({size.x, size.y, size.z})}); return true;
}
bool LevelBuilder::Place(const char* name, Vector3 p, float yaw, float k, const char* only, Vector3 tint) { const ScanModel* m = Scans().Get(name); if (!m) return false; BoundingBox b = m->Box(only); return Fit(name, p, (b.max - b.min) * k, yaw, only, tint); }

static Vector3 OctDecode(float u, float v) { // inverse of octEnc() in lit.fs
    float x = u * 2 - 1, z = v * 2 - 1, y = 1 - fabsf(x) - fabsf(z);
    if (y < 0) { float ox = x; x = (1 - fabsf(z)) * (ox >= 0 ? 1.f : -1.f); z = (1 - fabsf(ox)) * (z >= 0 ? 1.f : -1.f); }
    return Norm(V3(x, y, z));
}
void LevelBuilder::BakeLights() {
    atlas.assign(512 * 512, 1000.0f);
    int n = std::min((int)L.lights.size(), 64);
    for (auto& c : L.world.boxes) if (c.door >= 0) c.active = false;
    std::atomic<int> next{0};
    auto work = [&] {
        for (int t; (t = next++) < n;) {
            auto& l = L.lights[t].l;
            int ox = (t % 8) * 64, oy = (t / 8) * 64;
            for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
                RayHit h = L.world.Raycast(l.pos, OctDecode((x + 0.5f) / 64, (y + 0.5f) / 64), l.range + 2, C_SIGHT);
                atlas[(oy + y) * 512 + ox + x] = h.hit ? h.dist : 1000.0f;
            }
        }
    };
    std::vector<std::thread> pool;
    for (int i = 0; i < std::max(1, (int)std::thread::hardware_concurrency() - 1); i++) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    for (int i = 0; i < n; i++) L.lights[i].l.tile = i;
    for (auto& c : L.world.boxes) if (c.door >= 0) c.active = true;
}
void LevelBuilder::Finish(const std::vector<Vector3>& seeds) {
    L.world.Build();
    L.nav.Build(L.world, seeds);
    // Scattered props may land on a spawn point. Move the enemy, not the scenery, to the nearest free cell.
    auto free = [&](Vector3& p) { BoundingBox q{p + V3(-0.42f, 0.5f, -0.42f), p + V3(0.42f, 1.7f, 0.42f)}; Vector3 n; if (L.world.Overlaps(q, C_MOVE, true) && L.nav.Nearest(p, n)) { TraceLog(LOG_INFO, "LEVEL %d: moved a blocked spawn from %.1f,%.1f to %.1f,%.1f", L.index, p.x, p.z, n.x, n.z); p = n; } };
    for (auto& e : L.spawns) if (e.type != EnemyType::Sniper) { free(e.pos); for (auto& q : e.patrol) free(q); }
    BakeLights();
    for (auto& [k, d] : mb.streams) if (d.VertexCount()) L.chunks.push_back({d.Upload(), (Mat)k.mat, d.Bounds()});
    mb.streams.clear();
}

// ------------------------------------------------------------------ primitives
int LevelBuilder::Block(Vector3 c, Vector3 s, Mat m, Color t, Surface sf, uint8_t flags, float rough, bool metal) {
    mb.M(m, t, rough, metal).Box(c, s);
    return L.world.Add(c, s, sf, flags);
}
void LevelBuilder::Deco(Vector3 c, Vector3 s, Mat m, Color t, float rough, bool metal) { mb.M(m, t, rough, metal).Box(c, s); }
void LevelBuilder::Glow(Vector3 c, Vector3 s, Color t, float k) { mb.Glow(t, k).Box(c, s); mb.glow = 0; }
void LevelBuilder::Floor(float x0, float z0, float x1, float z1, float y, Mat m, Color t, Surface sf, float rough) {
    if (x0 > x1) std::swap(x0, x1);
    if (z0 > z1) std::swap(z0, z1);
    mb.M(m, t, rough);
    for (float z = z0; z < z1 - 0.01f; z += 12) for (float x = x0; x < x1 - 0.01f; x += 12) {
        float xe = std::min(x + 12, x1), ze = std::min(z + 12, z1);
        mb.Quad({x, y, ze}, {xe, y, ze}, {xe, y, z}, {x, y, z});
    }
    L.world.Add({(x0 + x1) / 2, y - 0.5f, (z0 + z1) / 2}, {x1 - x0, 1, z1 - z0}, sf);
}
void LevelBuilder::Ceiling(float x0, float z0, float x1, float z1, float y, Mat m, Color t) {
    if (x0 > x1) std::swap(x0, x1);
    if (z0 > z1) std::swap(z0, z1);
    L.env.roofs.push_back({{x0, z0, x1, z1}, y + 0.1f});
    mb.M(m, t, 0.9f);
    for (float z = z0; z < z1 - 0.01f; z += 12) for (float x = x0; x < x1 - 0.01f; x += 12) {
        float xe = std::min(x + 12, x1), ze = std::min(z + 12, z1);
        mb.Box({(x + xe) / 2, y + 0.15f, (z + ze) / 2}, {xe - x, 0.3f, ze - z});
    }
    L.world.Add({(x0 + x1) / 2, y + 0.15f, (z0 + z1) / 2}, {x1 - x0, 0.3f, z1 - z0});
}
void LevelBuilder::Wall(Vector3 a, Vector3 b, float h, float th, Mat m, Color t, std::vector<Opening> holes, Surface sf) {
    bool ax = fabsf(b.x - a.x) > fabsf(b.z - a.z);
    if ((ax ? b.x < a.x : b.z < a.z)) std::swap(a, b);
    if (!holes.empty() && holes[0].width > 1e5f) return;
    float len = ax ? b.x - a.x : b.z - a.z;
    std::sort(holes.begin(), holes.end(), [](const Opening& p, const Opening& q) { return p.at < q.at; });
    auto seg = [&](float s0, float s1, float y0, float y1) {
        if (s1 - s0 < 0.02f || y1 - y0 < 0.02f) return;
        L.world.Add(ax ? V3(a.x + (s0 + s1) / 2, a.y + (y0 + y1) / 2, a.z) : V3(a.x, a.y + (y0 + y1) / 2, a.z + (s0 + s1) / 2),
                    ax ? V3(s1 - s0, y1 - y0, th) : V3(th, y1 - y0, s1 - s0), sf);
        for (float s = s0; s < s1 - 0.01f; s += 12) { // split for culling
            float e = std::min(s + 12, s1);
            mb.M(m, t, 0.88f).Box(ax ? V3(a.x + (s + e) / 2, a.y + (y0 + y1) / 2, a.z) : V3(a.x, a.y + (y0 + y1) / 2, a.z + (s + e) / 2),
                                  ax ? V3(e - s, y1 - y0, th) : V3(th, y1 - y0, e - s));
        }
    };
    float pos = 0;
    for (auto& o : holes) {
        float s0 = std::max(0.0f, o.at - o.width / 2), s1 = std::min(len, o.at + o.width / 2);
        seg(pos, s0, 0, h);
        seg(s0, s1, 0, o.sill);
        seg(s0, s1, o.sill + o.height, h);
        // Frame.
        Color fc = Shade(t, 0.55f);
        for (int k = 0; k < 2; k++) {
            float s = k ? s1 - 0.05f : s0 + 0.05f;
            Deco(ax ? V3(a.x + s, a.y + o.sill + o.height / 2, a.z) : V3(a.x, a.y + o.sill + o.height / 2, a.z + s),
                 ax ? V3(0.1f, o.height, th + 0.08f) : V3(th + 0.08f, o.height, 0.1f), M_METAL, fc, 0.6f, true);
        }
        pos = s1;
    }
    seg(pos, len, 0, h);
}
void LevelBuilder::Room(float x0, float z0, float x1, float z1, float y, float h, Mat wall, Mat floor, Mat ceil, Color wt, Color ft,
                        std::vector<Opening> n, std::vector<Opening> s, std::vector<Opening> w, std::vector<Opening> e) {
    if (x0 > x1) std::swap(x0, x1);
    if (z0 > z1) std::swap(z0, z1); // z0 is the north side
    const float t = 0.3f;
    Floor(x0, z0, x1, z1, y, floor, ft);
    Ceiling(x0, z0, x1, z1, y + h, ceil, Shade(wt, 0.7f));
    Wall({x0, y, z0}, {x1, y, z0}, h, t, wall, wt, n);
    Wall({x0, y, z1}, {x1, y, z1}, h, t, wall, wt, s);
    Wall({x0, y, z0}, {x0, y, z1}, h, t, wall, wt, w);
    Wall({x1, y, z0}, {x1, y, z1}, h, t, wall, wt, e);
}
void LevelBuilder::Corridor(float x0, float z0, float x1, float z1, float y, float h, Mat w, Mat f, Color wt, Color ft, bool az) {
    if (az) Room(x0, z0, x1, z1, y, h, w, f, w, wt, ft, {kNoWall}, {kNoWall}); else Room(x0, z0, x1, z1, y, h, w, f, w, wt, ft, {}, {}, {kNoWall}, {kNoWall});
}
void LevelBuilder::Barrier(float x0, float z0, float x1, float z1) {
    L.world.Add({(x0 + x1) / 2, 15, (z0 + z1) / 2}, {std::max(fabsf(x1 - x0), 0.5f), 70, std::max(fabsf(z1 - z0), 0.5f)}, S_STONE, C_MOVE);
}
void LevelBuilder::Stairs(Vector3 f, float yaw, float width, float rise, Mat m, bool rail) {
    int n = std::max(1, (int)ceilf(rise / 0.2f)); float r = rise / n, run = 0.32f;
    Vector3 d = DirFromAngles(yaw, 0); bool ax = fabsf(d.x) > 0.5f;
    for (int i = 0; i < n; i++) {
        float top = r * (i + 1);
        Vector3 c = f + d * (run * (i + 0.5f)) + V3(0, top / 2, 0);
        Block(c, ax ? V3(run, top, width) : V3(width, top, run), m, Shade(WHITE, 0.9f));
        Deco(c + V3(0, top / 2 - 0.02f, 0) - d * (run / 2), ax ? V3(0.05f, 0.05f, width) : V3(width, 0.05f, 0.05f), M_METAL, {190, 170, 90, 255}, 0.6f);
    }
    if (rail) for (int s = -1; s <= 1; s += 2) {
        Vector3 side = (ax ? V3(0, 0, 1) : V3(1, 0, 0)) * (s * (width / 2 - 0.06f));
        Vector3 a = f + side + V3(0, 1, 0), b = f + side + d * (run * n) + V3(0, rise + 1, 0);
        mb.M(M_METAL, {90, 94, 96, 255}, 0.5f, true).Cyl(a, b, 0.03f, 0.03f, 6);
        for (int i = 0; i <= n; i += 4) { Vector3 q = f + side + d * (run * i); mb.Cyl(q + V3(0, r * i, 0), q + V3(0, r * i + 1, 0), 0.025f, 0.025f, 6); }
    }
}
void LevelBuilder::Catwalk(Vector3 a, Vector3 b, float w, bool rails) {
    bool ax = fabsf(b.x - a.x) > fabsf(b.z - a.z);
    Vector3 c = (a + b) * 0.5f; float len = ax ? fabsf(b.x - a.x) : fabsf(b.z - a.z);
    Block(c - V3(0, 0.06f, 0), ax ? V3(len, 0.12f, w) : V3(w, 0.12f, len), M_GRATE, {150, 150, 150, 255}, S_METAL, C_ALL, 0.6f, true);
    if (!rails) return;
    for (int s = -1; s <= 1; s += 2) {
        Vector3 o = (ax ? V3(0, 0, 1) : V3(1, 0, 0)) * (s * w / 2);
        L.world.Add(c + o + V3(0, 0.5f, 0), ax ? V3(len, 1.05f, 0.06f) : V3(0.06f, 1.05f, len), S_METAL, C_MOVE);
        mb.M(M_METAL, {160, 140, 70, 255}, 0.55f, true);
        for (float y : {0.55f, 1.05f}) mb.Cyl(V3(ax ? c.x - len / 2 : a.x, c.y + y, ax ? a.z : c.z - len / 2) + o, V3(ax ? c.x + len / 2 : a.x, c.y + y, ax ? a.z : c.z + len / 2) + o, 0.025f, 0.025f, 6);
        for (float t = 0; t <= len; t += 1.6f) { Vector3 q = V3(ax ? c.x - len / 2 + t : a.x, c.y, ax ? a.z : c.z - len / 2 + t) + o; mb.Cyl(q, q + V3(0, 1.05f, 0), 0.022f, 0.022f, 6); }
    }
}
int LevelBuilder::AddDoor(Vector3 p, bool ax, float w, float h, bool locked) {
    Door d; d.pos = p; d.alongX = ax; d.locked = locked; d.size = ax ? V3(w, h, 0.14f) : V3(0.14f, h, w);
    d.collider = L.world.Add(p + V3(0, h / 2, 0), d.size, S_METAL);
    L.world.boxes[d.collider].door = (int)L.doors.size();
    L.world.boxes[d.collider].locked = locked;
    MeshBuilder m;
    m.xf = ax ? MatrixIdentity() : MatrixRotateY(PI / 2);
    m.M(M_METAL, {104, 116, 124, 255}, 0.55f, true).Bevel({0, h / 2, 0}, {w, h, 0.12f}, 0.02f);
    m.M(M_METAL, {70, 78, 84, 255}, 0.6f, true);
    for (int s = -1; s <= 1; s += 2) {
        m.Bevel({0, h * 0.28f, s * 0.07f}, {w * 0.8f, h * 0.36f, 0.04f}, 0.015f);
        m.Bevel({0, h * 0.74f, s * 0.07f}, {w * 0.8f, h * 0.3f, 0.04f}, 0.015f);
        m.M(M_PLAIN, {196, 146, 50, 255}, 0.7f).Box({0, h * 0.5f, s * 0.075f}, {w * 0.8f, 0.09f, 0.02f});
        m.M(M_METAL, {70, 78, 84, 255}, 0.6f, true);
    }
    d.startLocked = d.locked; d.model.From(m);
    Deco(p + V3(0, h + 0.12f, 0), ax ? V3(w + 0.3f, 0.24f, 0.42f) : V3(0.42f, 0.24f, w + 0.3f), M_METAL, {70, 76, 80, 255}, 0.6f, true);
    L.doors.push_back(std::move(d));
    return (int)L.doors.size() - 1;
}
int LevelBuilder::Light(Vector3 p, Vector3 col, float range, float power, int group, float flicker) {
    StaticLight s; s.l.pos = p; s.l.range = range; s.base = col * power; s.l.col = s.base; s.group = group; s.flicker = flicker;
    L.lights.push_back(s);
    return (int)L.lights.size() - 1;
}

// ------------------------------------------------------------------ city
void LevelBuilder::Building(float x, float z, float w, float d, float h, int style, Vector3 face) {
    static const Mat wallMat[4] = {M_BRICK, M_PLASTER, M_PANEL, M_CONCRETE};
    static const Color wallCol[4] = {{205, 190, 180, 255}, {170, 172, 165, 255}, {165, 172, 178, 255}, {180, 178, 172, 255}};
    Mat m = wallMat[style & 3]; Color t = Shade(wallCol[style & 3], rng.R(0.75f, 1.0f));
    // Chunked per storey pair so tall buildings keep even texture lighting and cull well.
    Block({x, h / 2, z}, {w, h, d}, m, t);
    Color trim = Shade(t, 0.62f);
    Deco({x, 0.45f, z}, {w + 0.16f, 0.9f, d + 0.16f}, M_CONCRETE, Shade(t, 0.6f));
    Deco({x, h + 0.2f, z}, {w + 0.5f, 0.45f, d + 0.5f}, M_CONCRETE, trim);
    Deco({x, 4.1f, z}, {w + 0.26f, 0.28f, d + 0.26f}, M_CONCRETE, trim);
    for (int i = 0; i < 3; i++) { // roof clutter
        float s = rng.R(0.8f, 2.2f);
        Deco({x + rng.R(-w / 3, w / 3), h + 0.4f + s / 2, z + rng.R(-d / 3, d / 3)}, {s, s, s * 1.4f}, M_METAL, {110, 112, 112, 255});
    }
    int floors = std::max(1, (int)((h - 4.4f) / 3.3f));
    auto side = [&](Vector3 n, float len) {
        Vector3 r = V3(-n.z, 0, n.x); // along the facade
        float off = fabsf(n.x) > 0.5f ? w / 2 : d / 2;
        Vector3 o = V3(x, 0, z) + n * off;
        bool alongX = fabsf(r.x) > 0.5f;
        auto sz = [&](float a, float y, float dp) { return alongX ? V3(a, y, dp) : V3(dp, y, a); };
        int cols = std::max(1, (int)(len / 2.7f)); float gap = len / cols;
        for (int f = 0; f < floors; f++) for (int c = 0; c < cols; c++) {
            Vector3 p = o + r * ((c + 0.5f) * gap - len / 2) + V3(0, 5.9f + f * 3.3f, 0);
            if (p.y > h - 1.2f) continue;
            bool lit = rng.Chance(0.07f), board = rng.Chance(0.16f);
            Deco(p, sz(1.35f, 1.9f, 0.1f), M_CONCRETE, trim);
            if (lit) Glow(p + n * 0.03f, sz(1.1f, 1.62f, 0.1f), {255, 190, 110, 255}, rng.R(0.02f, 0.06f));
            else if (board) Deco(p + n * 0.05f, sz(1.2f, 1.5f, 0.1f), M_WOOD, {150, 130, 110, 255});
            else Deco(p + n * 0.03f, sz(1.1f, 1.62f, 0.1f), M_PLAIN, {22, 28, 36, 255}, 0.12f);
            if (!board) { Deco(p + n * 0.07f, sz(0.06f, 1.62f, 0.06f), M_PLAIN, trim); Deco(p + n * 0.07f + V3(0, 0.2f, 0), sz(1.1f, 0.06f, 0.06f), M_PLAIN, trim); }
            Deco(p + n * 0.12f - V3(0, 1.0f, 0), sz(1.5f, 0.12f, 0.3f), M_CONCRETE, trim);
            if (art.Chance(0.10f) && n.z != 0) { if (!Place("exterior_aircon_unit", p + n * 0.34f - V3(0, 1.75f, 0), n.z > 0 ? 0 : PI, 1, "exterior_aircon_unit_rusted", {1.3f, 1.3f, 1.3f})) Deco(p + n * 0.35f - V3(0, 0.55f, 0), sz(0.8f, 0.55f, 0.6f), M_METAL, {150, 152, 150, 255}); }
            else if (art.Chance(0.13f)) { // balcony
                Deco(p + n * 0.55f - V3(0, 1.12f, 0), sz(gap * 0.8f, 0.12f, 1.1f), M_CONCRETE, trim); mb.M(M_METAL, {40, 44, 44, 255}, 0.6f, true); float bw = gap * 0.4f - 0.05f;
                for (int k = 0; k <= 14; k++) { Vector3 q = p + n * 1.05f + r * (-bw + 2 * bw * k / 14) - V3(0, 1.06f, 0); mb.Cyl(q, q + V3(0, 0.95f, 0), 0.011f, 0.011f, 5, false); } for (float s : {-1.0f, 1.0f}) for (int k = 0; k < 5; k++) { Vector3 q = p + n * (0.15f + k * 0.2f) + r * (s * bw) - V3(0, 1.06f, 0); mb.Cyl(q, q + V3(0, 0.95f, 0), 0.011f, 0.011f, 5, false); }
                Deco(p + n * 1.05f - V3(0, 0.1f, 0), sz(gap * 0.8f, 0.05f, 0.05f), M_METAL, {40, 44, 44, 255}, 0.6f, true); for (float s : {-1.0f, 1.0f}) Deco(p + n * 0.55f + r * (s * bw) - V3(0, 0.1f, 0), sz(0.05f, 0.05f, 1.05f), M_METAL, {40, 44, 44, 255}, 0.6f, true);
            }
        }
        // Ground floor: shutters, a doorway, shop fronts.
        for (int c = 0; c < cols; c++) {
            Vector3 p = o + r * ((c + 0.5f) * gap - len / 2);
            float k = rng.F();
            if (k < 0.4f) {
                Deco(p + V3(0, 1.75f, 0), sz(gap * 0.82f, 2.7f, 0.12f), M_RUST, {150, 155, 150, 255}, 0.7f);
                for (int s = 0; s < 8; s++) Deco(p + n * 0.05f + V3(0, 0.6f + s * 0.32f, 0), sz(gap * 0.8f, 0.05f, 0.1f), M_METAL, {90, 95, 95, 255});
            } else if (k < 0.7f) {
                Deco(p + V3(0, 1.8f, 0), sz(gap * 0.8f, 2.2f, 0.1f), M_PLAIN, {18, 24, 30, 255}, 0.1f);
                Deco(p + V3(0, 3.2f, 0) + n * 0.3f, sz(gap * 0.95f, 0.12f, 0.9f), M_CLOTH, rng.Chance(0.5f) ? Color{120, 50, 44, 255} : Color{60, 82, 80, 255});
            } else if (k < 0.85f) {
                Deco(p + V3(0, 1.3f, 0), sz(1.3f, 2.6f, 0.14f), M_CONCRETE, trim);
                Deco(p + n * 0.03f + V3(0, 1.2f, 0), sz(1.0f, 2.35f, 0.14f), M_WOOD, {110, 90, 76, 255});
            }
        }
        for (int f = 1; f <= floors; f++) if (4.2f + f * 3.3f < h - 0.6f) Deco(o + V3(0, 4.2f + f * 3.3f, 0), sz(len + 0.14f, 0.1f, 0.14f), M_CONCRETE, trim); // string courses
        if (style != 2) for (int e = -1; e <= 1; e += 2) for (float yy = 0.95f; yy < h - 0.4f; yy += 0.62f) { bool lng = ((int)(yy / 0.62f)) & 1; Deco(o + r * (e * (len / 2 - (lng ? 0.36f : 0.24f))) + V3(0, yy + 0.29f, 0), sz(lng ? 0.76f : 0.52f, 0.56f, 0.12f), M_CONCRETE, Shade(t, 0.8f)); } // corner stones
        // Street clutter close to the wall, without collision.
        for (int i = 0; i < (int)(len / 7); i++) {
            Vector3 q = o + n * 0.36f + r * art.R(-len / 2 + 0.8f, len / 2 - 0.8f); q.y = Y(q.x, q.z); float yw = art.R(0, 6.28f); int k = art.I(0, 6);
            if (k < 2) { Place("trashbag", q, yw, 1.2f); if (k) Place("trashbag", q + r * 0.55f, yw + 2, 1.05f); } else if (k == 2) Place("metal_trash_can", q, yw, 1, "metal_trash_can_rust"); else if (k == 3) Place("utility_box_01", q - n * 0.12f, YawOf(n) + PI); else if (k == 4) { Place("cardboard_box_01", q, yw, 1.2f); Place("cardboard_box_01", q + r * 0.5f, yw + 1, 1.0f); } else Place("old_tyre", q, yw, 1);
        }
        // Drain pipe.
        Vector3 q = o + n * 0.12f + r * (len / 2 - 0.35f);
        mb.M(M_RUST, {130, 130, 128, 255}, 0.7f).Cyl(q, q + V3(0, h, 0), 0.07f, 0.07f, 7, false);
    };
    if (face.x != 0 || face.y > 0) { if (face.x > 0 || face.y > 0) side({1, 0, 0}, d); if (face.x < 0 || face.y > 0) side({-1, 0, 0}, d); }
    if (face.z != 0 || face.y > 0) { if (face.z > 0 || face.y > 0) side({0, 0, 1}, w); if (face.z < 0 || face.y > 0) side({0, 0, -1}, w); }
}
void LevelBuilder::Road(float x0, float z0, float x1, float z1, bool alongZ) {
    Floor(x0, z0, x1, z1, 0, M_ASPHALT, {215, 215, 220, 255});
    if (z0 > z1) std::swap(z0, z1);
    float len = alongZ ? z1 - z0 : x1 - x0;
    for (float t = 1.5f; t < len - 1; t += 5) if (!rng.Chance(0.2f)) {
        Vector3 c = alongZ ? V3((x0 + x1) / 2, 0.006f, z0 + t) : V3(x0 + t, 0.006f, (z0 + z1) / 2);
        Vector3 h = alongZ ? V3(0.07f, 0, 1.1f) : V3(1.1f, 0, 0.07f);
        mb.M(M_ASPHALT, {255, 255, 250, 255}, 0.7f); mb.tint = {255, 255, 250, 255}; mb.uvScale = 3;
        mb.Quad(c + V3(-h.x, 0, h.z), c + V3(h.x, 0, h.z), c + V3(h.x, 0, -h.z), c + V3(-h.x, 0, -h.z));
        mb.uvScale = 1;
    }
    for (float t = 8; t < len; t += 21) {
        Vector3 c = alongZ ? V3((x0 + x1) / 2 + 1.6f, 0.01f, z0 + t) : V3(x0 + t, 0.01f, (z0 + z1) / 2 + 1.6f);
        mb.M(M_METAL, {80, 80, 82, 255}, 0.5f, true).Cyl(c - V3(0, 0.02f, 0), c, 0.42f, 0.42f, 14);
    }
}
void LevelBuilder::StreetLamp(float x, float z, float yaw, bool lit) {
    float y = Y(x, z);
    mb.At({x, y, z}, yaw);
    mb.M(M_METAL, {58, 66, 66, 255}, 0.5f, true);
    mb.Lathe({0, 0, 0}, {{0.2f, 0}, {0.18f, 0.5f}, {0.09f, 0.7f}, {0.07f, 4.9f}}, 10);
    mb.Cyl({0, 4.85f, 0}, {0, 5.25f, -1.3f}, 0.05f, 0.04f, 7);
    mb.Bevel({0, 5.24f, -1.6f}, {0.34f, 0.14f, 0.8f}, 0.04f);
    if (lit) { mb.Glow({255, 186, 104, 255}, 0.75f).Box({0, 5.155f, -1.6f}, {0.24f, 0.03f, 0.6f}); }
    else mb.M(M_PLAIN, {60, 60, 58, 255}, 0.3f).Box({0, 5.155f, -1.6f}, {0.24f, 0.03f, 0.6f});
    mb.glow = 0;
    Vector3 lp = XformPoint({0, 5.0f, -1.6f}, mb.xf);
    mb.Reset();
    if (lit) Light(lp, {1.0f, 0.62f, 0.3f}, 15, 15, 0, rng.Chance(0.3f) ? 0.5f : 0.0f);
    L.world.Add({x, y + 2.5f, z}, {0.24f, 5, 0.24f}, S_METAL);
}
static void Wheels(MeshBuilder& mb, float hw, float z0, float z1, float r, bool burnt = false) { for (float s : {-1.0f, 1.0f}) for (float z : {z0, z1}) Wheel(mb, s * hw, z, r, 0.22f, burnt); }
static void Lamps(MeshBuilder& mb, float hw, float y, float front, float rear, bool burnt) {
    for (float s : {-1.0f, 1.0f}) {
        mb.M(M_METAL, {60, 62, 64, 255}, 0.3f, true).Bevel({s * hw, y, front}, {0.36f, 0.19f, 0.06f}, 0.02f); mb.M(M_PLAIN, burnt ? Color{40, 38, 36, 255} : Color{214, 214, 204, 255}, 0.08f).Bevel({s * hw, y, front - 0.02f}, {0.31f, 0.14f, 0.05f}, 0.02f);
        mb.M(M_PLAIN, burnt ? Color{40, 24, 22, 255} : Color{132, 18, 14, 255}, 0.12f).Bevel({s * hw, y + 0.04f, rear}, {0.34f, 0.15f, 0.06f}, 0.02f); mb.M(M_PLAIN, {186, 96, 24, 255}, 0.15f).Box({s * (hw - 0.11f), y + 0.04f, rear + 0.028f}, {0.08f, 0.11f, 0.01f});
    }
}
void LevelBuilder::Car(float x, float z, float yaw, Color c, bool burnt) {
    float y = Y(x, z); bool ax = fabsf(sinf(yaw)) > 0.7f;
    L.world.Add({x, y + 0.5f, z}, ax ? V3(4.3f, 1.0f, 1.8f) : V3(1.8f, 1.0f, 4.3f), S_METAL);
    L.world.Add({x, y + 1.2f, z}, ax ? V3(2.2f, 0.5f, 1.5f) : V3(1.5f, 0.5f, 2.2f), S_METAL);
    if (!burnt && art.Chance(0.3f) && Place("covered_car", {x, y, z}, yaw)) return;
    mb.At({x, y, z}, yaw); if (burnt) c = {150, 112, 96, 255};
    LoftBody(mb, {{-2.15f, 0.74f, 0.40f, 0.66f, 0.70f, 0.62f}, {-2.08f, 0.82f, 0.30f, 0.74f, 0.79f, 0.70f}, {-1.8f, 0.87f, 0.27f, 0.82f, 0.87f, 0.76f}, {-1.2f, 0.89f, 0.27f, 0.88f, 0.94f, 0.79f}, {-0.82f, 0.90f, 0.27f, 0.90f, 0.97f, 0.80f, false, true},
        {-0.22f, 0.90f, 0.27f, 0.91f, 1.38f, 0.64f, true}, {0.0f, 0.90f, 0.27f, 0.91f, 1.42f, 0.64f, true}, {0.42f, 0.90f, 0.27f, 0.91f, 1.44f, 0.64f, false}, {0.50f, 0.90f, 0.27f, 0.91f, 1.44f, 0.64f, true}, {0.98f, 0.90f, 0.27f, 0.92f, 1.41f, 0.63f, true, true},
        {1.52f, 0.89f, 0.28f, 0.93f, 1.01f, 0.76f}, {1.9f, 0.87f, 0.30f, 0.93f, 0.98f, 0.76f}, {2.08f, 0.83f, 0.34f, 0.88f, 0.92f, 0.72f}, {2.15f, 0.76f, 0.42f, 0.76f, 0.80f, 0.64f}}, burnt ? M_RUST : M_PLAIN, c, burnt ? 0.95f : 0.22f, burnt);
    Lamps(mb, 0.58f, 0.60f, -2.15f, 2.14f, burnt);
    mb.M(M_METAL, {118, 120, 122, 255}, 0.3f, true).Bevel({0, 0.42f, -2.17f}, {1.72f, 0.14f, 0.12f}, 0.04f); mb.Bevel({0, 0.42f, 2.17f}, {1.72f, 0.14f, 0.12f}, 0.04f);
    mb.M(M_PLAIN, {18, 18, 20, 255}, 0.6f).Box({0, 0.60f, -2.152f}, {0.72f, 0.14f, 0.02f}); mb.M(M_METAL, {130, 132, 134, 255}, 0.3f, true); for (int i = 0; i < 4; i++) mb.Box({0, 0.55f + i * 0.034f, -2.165f}, {0.7f, 0.008f, 0.012f});
    mb.M(M_PLAIN, {196, 190, 160, 255}, 0.5f).Box({0, 0.60f, 2.165f}, {0.46f, 0.11f, 0.01f}); mb.M(M_PLAIN, {30, 30, 30, 255}).Box({0, 0.60f, 2.171f}, {0.34f, 0.05f, 0.004f});
    for (float s : {-1.0f, 1.0f}) {
        mb.M(M_PLAIN, {14, 14, 15, 255}, 0.8f); for (float g : {-0.86f, 0.44f, 1.28f}) mb.Box({s * 0.905f, 0.62f, g}, {0.012f, 0.5f, 0.012f}); mb.Box({s * 0.90f, 0.31f, 0.1f}, {0.03f, 0.06f, 2.2f});
        mb.M(M_METAL, {150, 152, 156, 255}, 0.25f, true); mb.Bevel({s * 0.915f, 0.79f, 0.28f}, {0.025f, 0.028f, 0.16f}, 0.008f); mb.Bevel({s * 0.915f, 0.79f, 1.12f}, {0.025f, 0.028f, 0.16f}, 0.008f); mb.Box({s * 0.872f, 0.915f, 0.36f}, {0.014f, 0.014f, 1.9f});
        mb.M(burnt ? M_RUST : M_PLAIN, c, 0.3f).Bevel({s * 0.99f, 0.98f, -0.55f}, {0.2f, 0.13f, 0.09f}, 0.03f);
    }
    Wheels(mb, 0.90f, -1.32f, 1.36f, 0.33f, burnt); mb.Reset();
}
void LevelBuilder::Van(float x, float z, float yaw, Color c, bool patrol) {
    float y = Y(x, z); mb.At({x, y, z}, yaw);
    LoftBody(mb, {{-2.68f, 0.82f, 0.42f, 0.86f, 0.92f, 0.74f}, {-2.58f, 0.93f, 0.34f, 0.98f, 1.06f, 0.84f}, {-2.1f, 0.97f, 0.32f, 1.16f, 1.24f, 0.88f, false, true}, {-1.42f, 0.99f, 0.32f, 1.24f, 2.08f, 0.84f, true}, {-1.2f, 0.99f, 0.32f, 1.25f, 2.20f, 0.86f, true}, {-0.55f, 0.99f, 0.32f, 1.25f, 2.26f, 0.88f}, {-0.45f, 0.99f, 0.32f, 1.5f, 2.27f, 0.90f}, {2.3f, 0.99f, 0.32f, 1.5f, 2.27f, 0.90f}, {2.48f, 0.96f, 0.36f, 1.5f, 2.20f, 0.86f}, {2.52f, 0.92f, 0.42f, 1.5f, 2.10f, 0.80f}}, M_PLAIN, c, 0.24f, false);
    Lamps(mb, 0.68f, 0.78f, -2.66f, 2.53f, false);
    mb.M(M_PLAIN, {28, 29, 31, 255}, 0.7f).Bevel({0, 0.46f, -2.68f}, {1.92f, 0.24f, 0.18f}, 0.05f); mb.Bevel({0, 0.44f, 2.56f}, {1.92f, 0.18f, 0.16f}, 0.05f); mb.Box({0, 0.78f, -2.675f}, {0.8f, 0.17f, 0.03f});
    mb.M(M_PLAIN, {12, 12, 13, 255}, 0.8f).Box({0, 1.3f, 2.522f}, {0.014f, 1.6f, 0.012f}); for (float s : {-0.45f, 0.45f}) mb.M(M_PLAIN, {16, 22, 27, 255}, 0.06f).Bevel({s, 1.68f, 2.515f}, {0.62f, 0.5f, 0.03f}, 0.01f);
    mb.M(M_METAL, {150, 152, 156, 255}, 0.3f, true).Bevel({0.12f, 1.2f, 2.54f}, {0.03f, 0.2f, 0.04f}, 0.01f);
    for (float s : {-1.0f, 1.0f}) {
        mb.M(M_PLAIN, {12, 12, 13, 255}, 0.8f); for (float g : {-1.62f, -0.52f, 0.9f}) mb.Box({s * 0.995f, 1.0f, g}, {0.014f, 1.2f, 0.012f}); mb.Box({s * 1.0f, 1.52f, 0.95f}, {0.02f, 0.025f, 2.9f}); mb.Box({s * 0.99f, 0.36f, 0}, {0.05f, 0.08f, 2.4f});
        mb.M(M_METAL, {150, 152, 156, 255}, 0.3f, true).Bevel({s * 1.01f, 1.12f, -0.68f}, {0.03f, 0.03f, 0.16f}, 0.008f); mb.Bevel({s * 1.01f, 1.12f, -0.36f}, {0.03f, 0.16f, 0.03f}, 0.008f);
        mb.M(M_PLAIN, {24, 24, 26, 255}, 0.5f).Bevel({s * 1.14f, 1.38f, -1.66f}, {0.22f, 0.3f, 0.09f}, 0.03f);
        if (patrol) { mb.M(M_PLAIN, {206, 152, 50, 255}, 0.4f).Box({s * 1.004f, 0.92f, 0.5f}, {0.014f, 0.15f, 3.9f}); for (int i = 0; i < 9; i++) mb.M(M_PLAIN, {226, 224, 216, 255}, 0.4f).Box({s * 1.004f, 0.78f, -1.2f + i * 0.4f}, {0.014f, 0.09f, 0.2f}); }
    }
    if (patrol) {
        mb.M(M_PLAIN, {24, 25, 27, 255}, 0.5f).Bevel({0, 2.33f, -0.9f}, {1.5f, 0.09f, 0.34f}, 0.03f);
        mb.Glow({60, 110, 255, 255}, 0.45f).Bevel({-0.45f, 2.42f, -0.9f}, {0.52f, 0.12f, 0.24f}, 0.04f); mb.Glow({255, 60, 40, 255}, 0.45f).Bevel({0.45f, 2.42f, -0.9f}, {0.52f, 0.12f, 0.24f}, 0.04f); mb.glow = 0;
    }
    Wheels(mb, 1.0f, -1.7f, 1.6f, 0.38f); mb.Reset();
    bool ax = fabsf(sinf(yaw)) > 0.7f;
    L.world.Add({x, y + 1.15f, z}, ax ? V3(5.0f, 2.3f, 2.0f) : V3(2.0f, 2.3f, 5.0f), S_METAL);
}
void LevelBuilder::Truck(float x, float z, float yaw) {
    float y = Y(x, z); mb.At({x, y, z}, yaw); Color c{98, 106, 84, 255};
    LoftBody(mb, {{-4.05f, 0.86f, 0.72f, 1.18f, 1.26f, 0.74f}, {-3.95f, 0.95f, 0.62f, 1.3f, 1.40f, 0.82f}, {-3.4f, 1.0f, 0.6f, 1.42f, 1.52f, 0.88f, false, true}, {-3.02f, 1.12f, 0.6f, 1.5f, 2.32f, 0.96f, true}, {-2.8f, 1.13f, 0.6f, 1.5f, 2.44f, 0.98f, true}, {-2.02f, 1.13f, 0.6f, 1.5f, 2.48f, 0.98f}, {-1.78f, 1.12f, 0.6f, 1.5f, 2.46f, 0.98f}}, M_PLAIN, c, 0.5f, false);
    Lamps(mb, 0.74f, 1.02f, -4.02f, 3.58f, false);
    mb.M(M_PLAIN, {28, 30, 28, 255}, 0.7f); for (int i = 0; i < 7; i++) mb.Box({-0.42f + i * 0.14f, 1.0f, -4.06f}, {0.05f, 0.34f, 0.03f}); mb.Bevel({0, 0.68f, -4.12f}, {2.3f, 0.24f, 0.2f}, 0.04f);
    for (float s : {-1.0f, 1.0f}) {
        mb.M(M_PLAIN, {16, 17, 16, 255}, 0.8f); mb.Box({s * 1.13f, 1.05f, -3.0f}, {0.014f, 0.84f, 0.014f}); mb.Box({s * 1.13f, 1.05f, -1.98f}, {0.014f, 0.84f, 0.014f}); mb.M(M_METAL, {90, 92, 88, 255}, 0.5f, true).Bevel({s * 1.15f, 1.36f, -2.2f}, {0.03f, 0.03f, 0.16f}, 0.008f);
        mb.Bevel({s * 1.34f, 1.75f, -3.1f}, {0.24f, 0.42f, 0.06f}, 0.02f); mb.Cyl({s * 1.1f, 1.7f, -3.1f}, {s * 1.3f, 1.75f, -3.1f}, 0.015f, 0.015f, 6); mb.M(M_METAL, {70, 74, 68, 255}, 0.6f, true).Bevel({s * 0.98f, 0.72f, -0.6f}, {0.36f, 0.46f, 1.0f}, 0.05f); // fuel tanks
        mb.M(M_WOOD, {150, 146, 120, 255}, 0.9f); for (int i = 0; i < 3; i++) mb.Box({s * 1.17f, 1.12f + i * 0.2f, 0.95f}, {0.04f, 0.17f, 5.0f}); mb.M(M_METAL, {76, 82, 70, 255}, 0.6f, true); for (int i = 0; i < 6; i++) mb.Box({s * 1.2f, 1.32f, -1.45f + i * 0.96f}, {0.04f, 0.66f, 0.07f});
    }
    mb.M(M_METAL, {60, 64, 60, 255}, 0.7f, true).Box({0, 0.92f, 0.9f}, {2.34f, 0.12f, 5.2f}); mb.Box({0.45f, 0.75f, 0}, {0.12f, 0.24f, 7.0f}); mb.Box({-0.45f, 0.75f, 0}, {0.12f, 0.24f, 7.0f});
    // Canvas over hoops: it sags between them.
    auto ring = [&](int i, int k) { float t = i / 20.0f, a = PI * k / 14.0f, h = 0.5f + 0.5f * cosf(t * 2 * PI * 5), bx = cosf(a), by = powf(std::max(0.0f, sinf(a)), 0.55f); return V3(1.19f * (fabsf(bx) < 0.02f ? 0 : (bx > 0 ? 1.0f : -1.0f) * powf(fabsf(bx), 0.45f)) * (0.97f + 0.03f * h), 1.72f + by * (1.28f + 0.07f * h), -1.52f + t * 4.95f); };
    Color canvas{122, 124, 98, 255};
    for (int i = 0; i < 20; i++) for (int k = 0; k < 14; k++) { Vector3 a = ring(i, k), b = ring(i + 1, k), d = ring(i + 1, k + 1), e = ring(i, k + 1); mb.M(M_HESSIAN, canvas, 0.95f).BeginAt(a); auto n = [&](int p, int q) { p = std::clamp(p, 1, 19); q = std::clamp(q, 1, 13); Vector3 k = Norm(Cross(ring(p + 1, q) - ring(p - 1, q), ring(p, q - 1) - ring(p, q + 1))); return Dot(k, ring(p, q) - V3(0, 1.9f, ring(p, q).z)) < 0 ? k * -1.0f : k; }; Vector3 na = n(i, k); bool f = Dot(Cross(b - a, d - a), na) < 0; if (f) { mb.TriN(a, d, b, na, n(i + 1, k + 1), n(i + 1, k)); mb.TriN(a, e, d, na, n(i, k + 1), n(i + 1, k + 1)); } else { mb.TriN(a, b, d, na, n(i + 1, k), n(i + 1, k + 1)); mb.TriN(a, d, e, na, n(i + 1, k + 1), n(i, k + 1)); } }
    for (int e : {0, 20}) for (int k = 0; k < 14; k++) { Vector3 o{0, 1.72f, ring(e, 0).z}; mb.M(M_HESSIAN, Shade(canvas, 0.8f), 0.95f); if (e) mb.Tri(o, ring(e, k), ring(e, k + 1)); else mb.Tri(o, ring(e, k + 1), ring(e, k)); }
    Wheels(mb, 1.12f, -3.0f, 1.0f, 0.5f); Wheels(mb, 1.12f, 2.3f, 2.3f, 0.5f); mb.Reset();
    bool ax = fabsf(sinf(yaw)) > 0.7f;
    L.world.Add({x, y + 1.55f, z}, ax ? V3(7.8f, 3.1f, 2.4f) : V3(2.4f, 3.1f, 7.8f), S_METAL);
}
void LevelBuilder::Rubble(float x, float z, float r, int n, float y) {
    y += Y(x, z);
    for (int i = 0; i < n; i++) {
        float a = rng.R(0, 6.28f), d = r * sqrtf(rng.F()), s = rng.R(0.12f, 0.55f) * (1.3f - d / r);
        Vector3 p{x + cosf(a) * d, y + s * 0.3f, z + sinf(a) * d};
        mb.xf = MatrixMultiply(MatrixRotateXYZ({rng.R(-0.5f, 0.5f), rng.R(0, 6), rng.R(-0.5f, 0.5f)}), MatrixTranslate(p.x, p.y, p.z));
        if (rng.Chance(0.6f)) mb.M(rng.Chance(0.5f) ? M_CONCRETE : M_BRICK, Shade(WHITE, rng.R(0.6f, 0.95f))).Box({0, 0, 0}, {s * 1.6f, s, s * 1.2f});
        else if (uint32_t k = rng.Next(); !Fit("rock_07", {p.x, p.y - s * 0.6f, p.z}, {s * 2, s * 1.3f, s * 2}, k * 0.001f)) mb.M(M_CONCRETE, Shade(WHITE, 0.7f)).Rock({0, 0, 0}, {s, s * 0.7f, s}, k);
        if (rng.Chance(0.12f)) mb.M(M_RUST).Cyl({0, 0, 0}, {rng.R(-0.5f, 0.5f), rng.R(0.6f, 1.3f), rng.R(-0.5f, 0.5f)}, 0.015f, 0.015f, 5);
        mb.Reset();
    }
}
void LevelBuilder::Bell(Vector3 p, float r, bool swing) {
    MeshBuilder m;
    std::vector<Vector2> out = {{r, 0}, {r * 0.97f, r * 0.1f}, {r * 0.78f, r * 0.42f}, {r * 0.64f, r * 0.95f}, {r * 0.6f, r * 1.35f}, {r * 0.42f, r * 1.6f}, {0.001f, r * 1.68f}};
    std::vector<Vector2> in = {{0.001f, r * 1.5f}, {r * 0.5f, r * 1.3f}, {r * 0.56f, r * 0.9f}, {r * 0.7f, r * 0.4f}, {r * 0.9f, 0}, {r, 0}};
    Vector3 o{0, -r * 1.9f, 0};
    m.M(M_METAL, {196, 134, 62, 255}, 0.4f, true).Lathe(o, out, 32); m.Lathe(o, in, 32);
    for (float h : {0.16f, 0.5f, 1.2f}) m.Torus(o + V3(0, r * h, 0), {0, 1, 0}, r * (h < 0.3f ? 0.93f : h < 0.8f ? 0.75f : 0.61f), r * 0.025f, 32, 6);
    m.Cyl({0, -r * 0.5f, 0}, {0, -r * 1.7f, 0}, r * 0.04f, r * 0.05f, 8); m.Ball({0, -r * 1.78f, 0}, {r * 0.15f, r * 0.15f, r * 0.15f});
    m.Torus({0, -r * 0.12f, 0}, {1, 0, 0}, r * 0.14f, r * 0.04f, 12, 6);
    Spinner s; s.model.From(m); s.pos = p; s.axis = {1, 0, 0}; s.swing = swing ? 0.22f : 0.03f; s.speed = 6.0f / sqrtf(std::max(r, 0.2f)) * 0.35f;
    L.spinners.push_back(std::move(s));
}
void LevelBuilder::Relay(float x, float z, float h) {
    float y = Y(x, z), b = 2.6f;
    mb.At({x, y, z});
    mb.M(M_METAL, {74, 82, 88, 255}, 0.5f, true);
    int n = (int)(h / 3.2f);
    auto corner = [&](int c, float t) { float w = Mix(b, 0.9f, t); return V3((c == 0 || c == 3) ? -w : w, t * h, c < 2 ? -w : w); };
    for (int i = 0; i < n; i++) for (int c = 0; c < 4; c++) {
        float t0 = (float)i / n, t1 = (float)(i + 1) / n; int d = (c + 1) & 3;
        mb.Cyl(corner(c, t0), corner(c, t1), 0.11f, 0.11f, 6, false);
        mb.Cyl(corner(c, t0), corner(d, t1), 0.045f, 0.045f, 5, false); mb.Cyl(corner(d, t0), corner(c, t1), 0.045f, 0.045f, 5, false);
        mb.Cyl(corner(c, t1), corner(d, t1), 0.06f, 0.06f, 5, false);
    }
    mb.M(M_CONCRETE, {150, 150, 146, 255});
    for (int c = 0; c < 4; c++) mb.Bevel(corner(c, 0) + V3(0, 0.35f, 0), {1.0f, 0.7f, 1.0f}, 0.08f);
    // Crown: bronze ring, horn emitters and a warning light.
    mb.M(M_METAL, {196, 134, 62, 255}, 0.35f, true).Torus({0, h + 0.8f, 0}, {0, 1, 0}, 2.0f, 0.16f, 28, 8);
    mb.Torus({0, h + 2.6f, 0}, {0, 1, 0}, 1.5f, 0.12f, 28, 8);
    for (int i = 0; i < 8; i++) { float a = i * PI / 4; Vector3 d{cosf(a), 0, sinf(a)}; mb.Cyl(d * 0.7f + V3(0, h + 1.7f, 0), d * 2.1f + V3(0, h + 1.7f, 0), 0.12f, 0.45f, 12, false); mb.Cyl(d * 1.5f + V3(0, h + 2.6f, 0), d * 2.0f + V3(0, h + 0.8f, 0), 0.05f, 0.05f, 5); }
    mb.M(M_METAL, {74, 82, 88, 255}, 0.5f, true).Cyl({0, h, 0}, {0, h + 5, 0}, 0.16f, 0.05f, 8);
    mb.Glow({255, 50, 30, 255}, 0.9f).Ball({0, h + 5.1f, 0}, {0.16f, 0.16f, 0.16f}, 8, 6);
    mb.Glow({255, 170, 70, 255}, 0.25f).Torus({0, h + 1.7f, 0}, {0, 1, 0}, 0.72f, 0.07f, 24, 6);
    mb.glow = 0; mb.Reset();
    for (int c = 0; c < 4; c++) { Vector3 k = corner(c, 0); L.world.Add({x + k.x, y + 1.6f, z + k.z}, {0.9f, 3.2f, 0.9f}, S_METAL); }
}
Mesh LevelBuilder::SignMesh(float w, float h) {
    Mesh m = {}; m.vertexCount = 6; m.triangleCount = 2;
    auto f = [](int n) { return (float*)MemAlloc(n * 4); };
    m.vertices = f(18); m.normals = f(18); m.texcoords = f(12); m.texcoords2 = f(12); m.colors = (unsigned char*)MemAlloc(24);
    const float q[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 6; i++) {
        m.vertices[i * 3] = q[i][0] * w / 2; m.vertices[i * 3 + 1] = q[i][1] * h / 2; m.vertices[i * 3 + 2] = 0;
        m.normals[i * 3] = 0; m.normals[i * 3 + 1] = 0; m.normals[i * 3 + 2] = 1;
        m.texcoords[i * 2] = q[i][0] * 0.5f + 0.5f; m.texcoords[i * 2 + 1] = 0.5f - q[i][1] * 0.5f;
        m.texcoords2[i * 2] = 0; m.texcoords2[i * 2 + 1] = 0.7f;
        for (int k = 0; k < 4; k++) m.colors[i * 4 + k] = 255;
    }
    return m;
}
Font& SignFont(); // provided by UIManager
void LevelBuilder::SignText(Vector3 p, float yaw, float width, const char* text, Color fg, Color bg, float glow) {
    const int H = 96;
    Font& f = SignFont();
    Vector2 sz = MeasureTextEx(f, text, H * 0.72f, 3);
    int W = (int)sz.x + 60, HH = (int)sz.y + 28;
    Image img = GenImageColor(W, HH, bg);
    ImageDrawRectangleLines(&img, {5, 5, (float)W - 10, (float)HH - 10}, 4, fg);
    ImageDrawTextEx(&img, f, text, {30, 14}, H * 0.72f, 3, fg);
    // Weathering.
    for (int i = 0; i < W * HH / 260; i++) { int x = rng.I(0, W - 1), y = rng.I(0, HH - 1); ImageDrawRectangle(&img, x, y, rng.I(1, 4), rng.I(1, 3), Shade(bg, rng.R(0.5f, 0.9f))); }
    Sign s; s.tex = LoadTextureFromImage(img); UnloadImage(img);
    GenTextureMipmaps(&s.tex); SetTextureFilter(s.tex, TEXTURE_FILTER_TRILINEAR);
    float h = width * HH / W;
    s.mesh = SignMesh(width, h);
    if (glow > 0) for (int i = 0; i < 6; i++) s.mesh.colors[i * 4 + 3] = (unsigned char)(255 - glow * 255);
    Matrix m = MatrixMultiply(MatrixRotateY(-yaw), MatrixTranslate(p.x, p.y, p.z));
    s.box = {{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (int i = 0; i < 6; i++) {
        Vector3 v = XformPoint({s.mesh.vertices[i * 3], s.mesh.vertices[i * 3 + 1], 0.012f}, m), n = XformDir({0, 0, 1}, m);
        memcpy(&s.mesh.vertices[i * 3], &v, 12); memcpy(&s.mesh.normals[i * 3], &n, 12);
        s.box.min = Vector3Min(s.box.min, v); s.box.max = Vector3Max(s.box.max, v);
    }
    UploadMesh(&s.mesh, false);
    s.glow = 1;
    L.signs.push_back(s);
    // Backing board (local +Z is the readable side).
    mb.At(p, yaw); mb.M(M_METAL, {80, 82, 84, 255}, 0.6f, true).Box({0, 0, -0.03f}, {width + 0.06f, h + 0.06f, 0.06f}); mb.Reset();
}
void LevelBuilder::Kiosk(float x, float z, float yaw) {
    mb.At({x, Y(x, z), z}, yaw);
    mb.M(M_METAL, {70, 96, 92, 255}, 0.6f, true).Bevel({0, 0.6f, 0}, {2.4f, 1.2f, 1.7f}, 0.05f);
    for (float sx : {-1.12f, 1.12f}) for (float sz : {-0.78f, 0.78f}) mb.Box({sx, 1.7f, sz}, {0.1f, 1.1f, 0.1f});
    mb.Bevel({0, 2.35f, 0}, {2.9f, 0.2f, 2.2f}, 0.06f);
    mb.M(M_CLOTH, {146, 62, 50, 255}, 0.9f).Box({0, 2.18f, -1.1f}, {2.8f, 0.3f, 0.04f});
    mb.M(M_PLAIN, {190, 180, 150, 255}, 0.9f); for (int i = 0; i < 6; i++) mb.Box({-0.9f + i * 0.36f, 1.24f, -0.5f}, {0.28f, 0.06f, 0.4f});
    mb.Reset();
    bool ax = fabsf(sinf(yaw)) > 0.7f;
    L.world.Add({x, Y(x, z) + 0.62f, z}, ax ? V3(1.7f, 1.24f, 2.4f) : V3(2.4f, 1.24f, 1.7f), S_METAL);
    L.world.Add({x, Y(x, z) + 2.35f, z}, ax ? V3(2.2f, 0.2f, 2.9f) : V3(2.9f, 0.2f, 2.2f), S_METAL);
}
void LevelBuilder::Bench(float x, float z, float yaw) {
    mb.At({x, Y(x, z), z}, yaw);
    mb.M(M_WOOD, {180, 150, 120, 255}); for (int i = 0; i < 3; i++) { mb.Box({0, 0.45f, -0.18f + i * 0.16f}, {1.8f, 0.05f, 0.13f}); } mb.Box({0, 0.75f, 0.24f}, {1.8f, 0.3f, 0.05f});
    mb.M(M_METAL, {50, 54, 56, 255}, 0.6f, true); for (float s : {-0.75f, 0.75f}) { mb.Box({s, 0.22f, 0}, {0.07f, 0.44f, 0.46f}); mb.Box({s, 0.6f, 0.24f}, {0.07f, 0.7f, 0.06f}); }
    mb.Reset();
    bool ax = fabsf(sinf(yaw)) > 0.7f;
    L.world.Add({x, Y(x, z) + 0.45f, z}, ax ? V3(0.55f, 0.9f, 1.8f) : V3(1.8f, 0.9f, 0.55f), S_WOOD);
}

// ------------------------------------------------------------------ military and industry
void LevelBuilder::Crate(float x, float z, float s, float y, Color c) {
    y += Y(x, z); mb.At({x, y, z}); float e = s * 0.47f, w = s * 0.1f, pl = s * 0.94f / 5;
    mb.M(M_PLAIN, {26, 22, 18, 255}, 1).Box({0, s / 2, 0}, {s * 0.90f, s * 0.90f, s * 0.90f});
    for (int i = 0; i < 5; i++) { mb.M(M_WOOD, Shade(c, art.R(0.95f, 1.25f)), 0.95f); float o = (i - 2) * pl; mb.Bevel({0, s / 2 + o, 0}, {s * 0.94f, pl * 0.94f, s * 0.94f}, 0.006f); mb.Box({o, s * 0.955f, 0}, {pl * 0.94f, s * 0.03f, s * 0.92f}); }
    mb.M(M_WOOD, Shade(c, 0.85f), 0.95f);
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) { mb.Bevel({a * e, s / 2, b * e}, {w, s, w}, 0.008f); mb.Bevel({0, s / 2 + a * e, b * e}, {s, w, w}, 0.008f); mb.Bevel({a * e, s / 2 + b * e, 0}, {w, w, s}, 0.008f); }
    mb.M(M_METAL, {96, 94, 90, 255}, 0.6f, true); for (int i = 0; i < 8; i++) { Vector3 q{(i & 1 ? 1 : -1) * e, s / 2 + (i & 2 ? 1 : -1) * e, (i & 4 ? 1 : -1) * e}; mb.Bevel(q, {w * 1.12f, w * 1.6f, w * 1.12f}, 0.006f); for (int k = -1; k <= 1; k += 2) mb.Ball(q + V3(0, k * w * 0.5f, (i & 4 ? 1 : -1) * w * 0.57f), {0.012f, 0.012f, 0.008f}, 6, 4); }
    mb.Reset(); L.world.Add({x, y + s / 2, z}, {s, s, s}, S_WOOD);
}
void LevelBuilder::CrateStack(float x, float z, int seed) {
    Rng r(seed); Color c = r.Chance(0.5f) ? Color{140, 134, 100, 255} : Color{160, 130, 96, 255};
    Crate(x, z, 1.15f, 0, c); Crate(x + 1.25f, z + r.R(-0.2f, 0.2f), 1.15f, 0, c); Crate(x + r.R(0.2f, 0.7f), z + 0.05f, 1.0f, 1.15f, Shade(c, 0.9f));
    if (r.Chance(0.5f)) Crate(x + 0.2f, z - 1.2f, 0.95f, 0, Shade(c, 1.1f));
    float g = Y(x, z); Vector3 t{1.4f, 1.4f, 1.3f}; Place("old_military_crate", {x + 0.45f, g + 2.15f, z + 0.05f}, art.R(-0.3f, 0.3f), 1, "*_a", t);
    if (art.Chance(0.6f)) Place("old_military_crate", {x - 0.85f, g, z + art.R(-0.3f, 0.3f)}, PI / 2 + art.R(-0.2f, 0.2f), 1, "*_a", t);
    if (art.Chance(0.6f)) Place("metal_jerrycan_green", {x + 2.05f, Y(x + 2.05f, z), z + 0.2f}, art.R(0, 6), 1, "", t);
    if (art.Chance(0.5f)) Place("wooden_crate_01", {x + 0.9f, Y(x + 0.9f, z + 0.9f), z + 0.88f}, art.R(-0.3f, 0.3f), 1, "", t);
    if (art.Chance(0.4f)) Place("cardboard_box_01", {x - 0.2f, g, z + 0.9f}, art.R(0, 6));
}
void LevelBuilder::Container(float x, float z, bool ax, Color c, float y) {
    y += Y(x, z);
    float l = 6.0f, w = 2.4f, h = 2.6f;
    Vector3 s = ax ? V3(l, h, w) : V3(w, h, l);
    mb.M(M_RUST, c, 0.75f).Box({x, y + h / 2, z}, s * 0.985f);
    mb.M(M_METAL, Shade(c, 0.8f), 0.7f, true);
    for (float t = -l / 2 + 0.25f; t < l / 2; t += 0.42f) for (int k = -1; k <= 1; k += 2)
        mb.Box(ax ? V3(x + t, y + h / 2, z + k * w / 2) : V3(x + k * w / 2, y + h / 2, z + t), ax ? V3(0.14f, h - 0.3f, 0.07f) : V3(0.07f, h - 0.3f, 0.14f));
    for (int i = 0; i < 4; i++) { float a = (i & 1) ? 1.f : -1.f, b = (i & 2) ? 1.f : -1.f; mb.Box({x + a * (s.x / 2 - 0.07f), y + h / 2, z + b * (s.z / 2 - 0.07f)}, {0.18f, h, 0.18f}); }
    L.world.Add({x, y + h / 2, z}, s, S_METAL);
}
void LevelBuilder::Jersey(float x, float z, bool ax, int n) {
    for (int i = 0; i < n; i++) {
        float o = (i - (n - 1) / 2.0f) * 2.15f, px = x + (ax ? o : 0), pz = z + (ax ? 0 : o), y = Y(px, pz);
        if (Fit("concrete_road_barrier", {px, y, pz}, {2.12f, 1.05f, 0.7f}, (ax ? 0 : PI / 2) + (i & 1 ? PI : 0), "", {1.25f, 1.25f, 1.25f})) { L.world.Add({px, y + 0.52f, pz}, ax ? V3(2.15f, 1.04f, 0.5f) : V3(0.5f, 1.04f, 2.15f)); continue; }
        mb.At({px, y, pz}, ax ? 0 : PI / 2);
        mb.M(M_CONCRETE, {205, 203, 196, 255}).Bevel({0, 0.2f, 0}, {2.1f, 0.4f, 0.62f}, 0.1f); mb.Bevel({0, 0.68f, 0}, {2.1f, 0.72f, 0.28f}, 0.05f);
        mb.M(M_PLAIN, {190, 120, 40, 255}, 0.8f); for (int k = 0; k < 4; k++) mb.Box({-0.75f + k * 0.5f, 0.8f, 0}, {0.24f, 0.13f, 0.295f});
        mb.Reset();
        L.world.Add({px, y + 0.52f, pz}, ax ? V3(2.15f, 1.04f, 0.5f) : V3(0.5f, 1.04f, 2.15f));
    }
}
void LevelBuilder::Sandbags(float x, float z, bool ax, float len) {
    float y = Y(x, z);
    int n = (int)(len / 0.55f);
    for (int r = 0; r < 4; r++) for (int i = 0; i < n - (r & 1); i++) {
        float o = (i - (n - 1) / 2.0f + ((r & 1) ? 0.5f : 0)) * 0.55f;
        Vector3 p{x + (ax ? o : rng.R(-0.04f, 0.04f)), y + 0.13f + r * 0.235f, z + (ax ? rng.R(-0.04f, 0.04f) : o)};
        mb.M(M_HESSIAN, Shade({206, 192, 160, 255}, rng.R(0.75f, 1.0f)), 0.95f); mb.At(p, art.R(-0.09f, 0.09f)); // tied sack, a rounded box
        { Vector3 h = ax ? V3(0.31f, 0.135f, 0.2f) : V3(0.2f, 0.135f, 0.31f); const int U = 14, V = 8; auto P = [&](int u, int v) { float a = 2 * PI * u / U, b = PI * v / V - PI / 2; auto q = [](float k, float e) { return (k < 0 ? -1.0f : 1.0f) * powf(fabsf(k), e); }; float cb = q(cosf(b), 0.55f), lx = q(cosf(a), 0.7f) * cb, lz = q(sinf(a), 0.7f) * cb, l = ax ? lx : lz; return V3(lx * h.x, q(sinf(b), 0.75f) * h.y * (1 - 0.35f * l * l * l * l), lz * h.z); };
          mb.BeginAt({0, 0, 0}); auto N = [&](int u, int v) { v = std::clamp(v, 1, V - 1); return Norm(Cross(P(u, v + 1) - P(u, v - 1), P(u + 1, v) - P(u - 1, v))); };
          for (int v = 0; v < V; v++) for (int u = 0; u < U; u++) { Vector3 a = P(u, v), b = P(u + 1, v), c = P(u + 1, v + 1), d = P(u, v + 1); mb.TriN(a, d, c, N(u, v), N(u, v + 1), N(u + 1, v + 1)); mb.TriN(a, c, b, N(u, v), N(u + 1, v + 1), N(u + 1, v)); } }
        mb.Reset();
    }
    L.world.Add({x, y + 0.5f, z}, ax ? V3(len, 1.0f, 0.5f) : V3(0.5f, 1.0f, len), S_DIRT);
}
static void Drum(MeshBuilder& mb, Color c) {
    mb.M(M_RUST, c, 0.65f).Lathe({0, 0, 0}, {{0.001f, 0.0f}, {0.29f, 0.0f}, {0.29f, 0.29f}, {0.31f, 0.31f}, {0.29f, 0.33f}, {0.29f, 0.6f}, {0.31f, 0.62f}, {0.29f, 0.64f}, {0.29f, 0.9f}, {0.31f, 0.92f}, {0.27f, 0.93f}, {0.27f, 0.89f}, {0.001f, 0.89f}}, 16);
}
void LevelBuilder::BarrelProp(float x, float z, Color c, float y) {
    y += Y(x, z); if (float k = art.R(0, 6); !Place("barrel_03", {x, y, z}, k, 1, "", {0.6f + c.r / 200.0f, 0.6f + c.g / 200.0f, 0.6f + c.b / 200.0f})) { mb.At({x, y, z}); Drum(mb, c); mb.Reset(); }
    L.world.Add({x, y + 0.46f, z}, {0.56f, 0.92f, 0.56f}, S_METAL);
}
void LevelBuilder::Explosive(float x, float z, float y) {
    y += Y(x, z);
    Barrel b; b.pos = {x, y, z}; b.collider = L.world.Add({x, y + 0.46f, z}, {0.56f, 0.92f, 0.56f}, S_METAL);
    L.barrels.push_back(b); // drawn dynamically, because it can disappear
}
void LevelBuilder::Fence(Vector3 a, Vector3 b, float h) {
    bool ax = fabsf(b.x - a.x) > fabsf(b.z - a.z); float len = Dist(a, b);
    mb.M(M_METAL, {120, 124, 124, 255}, 0.5f, true);
    Vector3 d = Norm(b - a);
    for (float t = 0; t <= len + 0.01f; t += 2.5f) { Vector3 p = a + d * t; p.y = Y(p.x, p.z); mb.Cyl(p, p + V3(0, h, 0), 0.045f, 0.045f, 6); }
    for (float t = 0; t < len; t += 2.5f) {
        Vector3 p = a + d * t, q = a + d * std::min(t + 2.5f, len); p.y = Y(p.x, p.z); q.y = Y(q.x, q.z);
        for (float y = 0.1f; y <= h; y += h / 7.0f) mb.Cyl(p + V3(0, y, 0), q + V3(0, y, 0), 0.008f, 0.008f, 3, false);
        for (int k = 1; k < 10; k++) { Vector3 m = Mix(p, q, k / 10.0f); mb.Cyl(m, m + V3(0, h, 0), 0.006f, 0.006f, 3, false); }
    }
    Vector3 c = (a + b) * 0.5f; float y = Y(c.x, c.z);
    L.world.Add({c.x, y + h / 2 + 0.6f, c.z}, ax ? V3(len, h + 3, 0.12f) : V3(0.12f, h + 3, len), S_METAL, C_FENCE);
}
void LevelBuilder::Pipe(Vector3 a, Vector3 b, float r, Color c, bool solid) {
    mb.M(M_RUST, c, 0.6f).Cyl(a, b, r, r, 10, true);
    Vector3 d = Norm(b - a); float len = Dist(a, b);
    for (float t = 1.5f; t < len; t += 3) mb.Cyl(a + d * (t - 0.06f), a + d * (t + 0.06f), r * 1.25f, r * 1.25f, 10);
    if (solid) L.world.Add((a + b) * 0.5f, {fabsf(b.x - a.x) + 2 * r, fabsf(b.y - a.y) + 2 * r, fabsf(b.z - a.z) + 2 * r}, S_METAL);
}
void LevelBuilder::Tank(float x, float z, float r, float h, Color c, float y) {
    y += Y(x, z); mb.At({x, y, z});
    mb.M(M_RUST, c, 0.6f).Lathe({0, 0, 0}, {{r, 0}, {r, h * 0.92f}, {r * 0.8f, h}, {0.001f, h * 1.04f}}, 24);
    mb.M(M_METAL, Shade(c, 0.6f), 0.5f, true); for (float t : {0.08f, 0.35f, 0.65f, 0.9f}) mb.Torus({0, h * t, 0}, {0, 1, 0}, r, 0.05f, 24, 6);
    for (float t = 0.3f; t < h; t += 0.35f) mb.Box({0, t, -r - 0.12f}, {0.45f, 0.035f, 0.035f});
    mb.Box({-0.24f, h / 2, -r - 0.12f}, {0.04f, h, 0.04f}); mb.Box({0.24f, h / 2, -r - 0.12f}, {0.04f, h, 0.04f});
    mb.Reset();
    L.world.Add({x, y + h / 2, z}, {r * 1.78f, h, r * 1.78f}, S_METAL);
}
void LevelBuilder::WatchTower(float x, float z, float h, float yaw) {
    float y = Y(x, z); mb.At({x, y, z}, yaw);
    mb.M(M_WOOD, {130, 114, 96, 255});
    for (int i = 0; i < 4; i++) {
        float a = (i & 1) ? 1.f : -1.f, b = (i & 2) ? 1.f : -1.f;
        mb.Cyl({a * 1.7f, 0, b * 1.7f}, {a * 1.35f, h, b * 1.35f}, 0.12f, 0.1f, 7);
        mb.Cyl({a * 1.35f, h, b * 1.35f}, {a * 1.35f, h + 2.2f, b * 1.35f}, 0.07f, 0.07f, 6);
    }
    for (int s = -1; s <= 1; s += 2) { mb.Cyl({-1.65f, 0.4f, s * 1.65f}, {1.45f, h * 0.8f, s * 1.45f}, 0.06f, 0.06f, 5); mb.Cyl({s * 1.65f, 0.4f, 1.65f}, {s * 1.45f, h * 0.8f, -1.45f}, 0.06f, 0.06f, 5); }
    mb.Box({0, h, 0}, {3.4f, 0.14f, 3.4f});
    for (int s = -1; s <= 1; s += 2) { mb.Box({0, h + 0.55f, s * 1.6f}, {3.3f, 0.9f, 0.08f}); mb.Box({s * 1.6f, h + 0.55f, 0}, {0.08f, 0.9f, 3.3f}); }
    mb.M(M_RUST, {130, 126, 120, 255}).Wedge({0, h + 2.45f, 0}, {4.0f, 0.5f, 4.0f});
    mb.Reset();
    L.world.Add({x, y + h - 0.0f, z}, {3.4f, 0.16f, 3.4f}, S_WOOD);
    for (int s = -1; s <= 1; s += 2) { L.world.Add({x, y + h + 0.55f, z + s * 1.6f}, {3.3f, 0.9f, 0.1f}, S_WOOD); L.world.Add({x + s * 1.6f, y + h + 0.55f, z}, {0.1f, 0.9f, 3.3f}, S_WOOD); }
    for (int i = 0; i < 4; i++) L.world.Add({x + ((i & 1) ? 1.6f : -1.6f), y + h / 2, z + ((i & 2) ? 1.6f : -1.6f)}, {0.3f, h, 0.3f}, S_WOOD);
}
void LevelBuilder::Machine(float x, float z, float w, float d, float h, uint32_t seed, float y) {
    Rng r(seed); y += Y(x, z); mb.At({x, y, z});
    Color c = r.Chance(0.5f) ? Color{92, 112, 108, 255} : Color{128, 112, 74, 255};
    mb.M(M_RUST, c, 0.65f).Bevel({0, h * 0.4f, 0}, {w, h * 0.8f, d}, 0.08f);
    mb.M(M_METAL, {96, 100, 104, 255}, 0.5f, true).Bevel({0, 0.12f, 0}, {w + 0.2f, 0.24f, d + 0.2f}, 0.05f);
    mb.Bevel({r.R(-0.2f, 0.2f) * w, h * 0.88f, 0}, {w * 0.55f, h * 0.24f, d * 0.7f}, 0.05f);
    for (int i = 0; i < 3; i++) { float px = r.R(-0.4f, 0.4f) * w; mb.Cyl({px, h * 0.8f, r.R(-0.3f, 0.3f) * d}, {px, h * r.R(1.0f, 1.25f), r.R(-0.3f, 0.3f) * d}, 0.09f, 0.09f, 8); }
    for (int s = -1; s <= 1; s += 2) {
        mb.M(M_METAL, {70, 74, 78, 255}, 0.5f, true).Bevel({-w * 0.2f, h * 0.45f, s * d / 2}, {w * 0.4f, h * 0.35f, 0.08f}, 0.02f);
        for (int i = 0; i < 4; i++) mb.Box({w * 0.22f, h * (0.3f + i * 0.09f), s * (d / 2 + 0.01f)}, {w * 0.32f, 0.03f, 0.03f});
        mb.Glow(r.Chance(0.5f) ? Color{90, 255, 120, 255} : Color{255, 150, 40, 255}, 0.35f); for (int i = 0; i < 3; i++) mb.Box({-w * 0.3f + i * 0.13f, h * 0.55f, s * (d / 2 + 0.045f)}, {0.05f, 0.05f, 0.02f}); mb.glow = 0;
    }
    mb.Reset();
    L.world.Add({x, y + h / 2, z}, {w, h, d}, S_METAL);
}
void LevelBuilder::Column(float x, float z, float r, float h, Mat m, Color t, float y) {
    y += Y(x, z);
    mb.M(m, t, 0.85f).Lathe({x, y, z}, {{r * 1.35f, 0}, {r * 1.35f, 0.25f}, {r, 0.45f}, {r, h - 0.5f}, {r * 1.3f, h - 0.25f}, {r * 1.3f, h}}, 16);
    L.world.Add({x, y + h / 2, z}, {r * 1.9f, h, r * 1.9f});
}
void LevelBuilder::Beam(Vector3 a, Vector3 b, float w, Mat m, Color t) {
    Matrix k = LookBasis(b - a, {0, 1, 0}, (a + b) * 0.5f); float len = Dist(a, b);
    mb.xf = k; mb.M(m, t, 0.7f);
    mb.Box({0, w * 0.45f, 0}, {w, w * 0.12f, len}); mb.Box({0, -w * 0.45f, 0}, {w, w * 0.12f, len}); mb.Box({0, 0, 0}, {w * 0.14f, w * 0.8f, len});
    mb.Reset();
}
void LevelBuilder::CeilingLamp(Vector3 p, Vector3 col, float range, float power, int group, float flicker, bool ax) {
    Deco(p - V3(0, 0.05f, 0), ax ? V3(1.5f, 0.1f, 0.3f) : V3(0.3f, 0.1f, 1.5f), M_METAL, {130, 134, 136, 255}, 0.5f);
    float m = std::max(col.x, std::max(col.y, col.z));
    Glow(p - V3(0, 0.115f, 0), ax ? V3(1.35f, 0.04f, 0.18f) : V3(0.18f, 0.04f, 1.35f), {(unsigned char)(255 * col.x / m), (unsigned char)(255 * col.y / m), (unsigned char)(255 * col.z / m), 255}, 0.55f);
    Light(p - V3(0, 0.35f, 0), col, range, power, group, flicker);
}
void LevelBuilder::WallLamp(Vector3 p, Vector3 n, Vector3 col, float range, float power, int group, float flicker) {
    float m = std::max(col.x, std::max(col.y, col.z));
    mb.M(M_METAL, {70, 74, 76, 255}, 0.5f, true).Bevel(p + n * 0.06f, V3(0.26f, 0.34f, 0.26f), 0.05f);
    mb.Glow({(unsigned char)(255 * col.x / m), (unsigned char)(255 * col.y / m), (unsigned char)(255 * col.z / m), 255}, 0.6f).Ball(p + n * 0.2f, {0.1f, 0.13f, 0.1f}, 10, 7); mb.glow = 0;
    Light(p + n * 0.45f, col, range, power, group, flicker);
}

// ------------------------------------------------------------------ interiors
static Vector3 RotSize(Vector3 s, float yaw) { return fabsf(sinf(yaw)) > 0.7f ? V3(s.z, s.y, s.x) : s; }
void LevelBuilder::Desk(float x, float z, float yaw, bool pc, float y) {
    mb.At({x, y, z}, yaw);
    mb.M(M_WOOD, {150, 126, 104, 255}).Bevel({0, 0.74f, 0}, {1.7f, 0.06f, 0.8f}, 0.015f);
    mb.M(M_METAL, {92, 98, 104, 255}, 0.6f, true).Box({-0.6f, 0.36f, 0}, {0.42f, 0.7f, 0.7f}); mb.Box({0.8f, 0.36f, 0}, {0.05f, 0.72f, 0.7f}); mb.Box({0, 0.5f, -0.36f}, {1.5f, 0.4f, 0.03f});
    if (pc) {
        mb.M(M_PLAIN, {46, 48, 50, 255}, 0.6f).Bevel({0.1f, 1.02f, -0.18f}, {0.52f, 0.42f, 0.36f}, 0.04f); mb.Box({0.1f, 0.79f, 0.2f}, {0.44f, 0.03f, 0.16f});
        mb.Glow({90, 200, 170, 255}, 0.05f).Box({0.1f, 1.03f, 0.005f}, {0.42f, 0.31f, 0.01f}); mb.glow = 0;
    }
    mb.M(M_PLAIN, {206, 200, 184, 255}, 0.95f).Box({-0.45f, 0.785f, 0.1f}, {0.22f, 0.03f, 0.3f});
    if (!pc) { Vector3 q = XformPoint({0.2f, 0.77f, 0}, mb.xf); Place("vintage_radio_transceiver", q, yaw, 1.3f, "", {1.3f, 1.3f, 1.3f}); }
    mb.Reset();
    L.world.Add({x, y + 0.4f, z}, RotSize({1.7f, 0.8f, 0.8f}, yaw), S_WOOD);
}
void LevelBuilder::Shelf(float x, float z, float yaw, float y, float w) {
    mb.At({x, y, z}, yaw);
    mb.M(M_METAL, {100, 104, 104, 255}, 0.6f, true); for (float sx : {-w / 2, w / 2}) for (float sz : {-0.22f, 0.22f}) mb.Box({sx, 1.05f, sz}, {0.04f, 2.1f, 0.04f});
    for (int s = 0; s < 5; s++) {
        mb.M(M_METAL, {110, 114, 112, 255}, 0.6f, true).Box({0, 0.1f + s * 0.48f, 0}, {w, 0.03f, 0.48f});
        for (float t = -w / 2 + 0.12f; s < 4 && t < w / 2 - 0.1f;) {
            float bw = rng.R(0.06f, 0.34f), bh = rng.R(0.16f, 0.36f);
            if (rng.Chance(0.75f)) mb.M(rng.Chance(0.4f) ? M_CLOTH : M_PLAIN, Color{(unsigned char)rng.I(90, 170), (unsigned char)rng.I(80, 140), (unsigned char)rng.I(60, 120), 255}, 0.9f).Box({t + bw / 2, 0.12f + s * 0.48f + bh / 2, 0}, {bw * 0.92f, bh, 0.36f});
            t += bw;
        }
    }
    mb.Reset();
    L.world.Add({x, y + 1.05f, z}, RotSize({w, 2.1f, 0.5f}, yaw), S_METAL);
}
void LevelBuilder::ServerRack(float x, float z, float yaw, float y) {
    mb.At({x, y, z}, yaw);
    mb.M(M_METAL, {48, 52, 58, 255}, 0.45f, true).Bevel({0, 1.1f, 0}, {0.8f, 2.2f, 0.9f}, 0.03f);
    for (int i = 0; i < 12; i++) {
        mb.M(M_METAL, {72, 78, 86, 255}, 0.4f, true).Box({0, 0.25f + i * 0.16f, 0.455f}, {0.7f, 0.13f, 0.02f});
        mb.Glow(rng.Chance(0.75f) ? Color{255, 164, 70, 255} : Color{80, 220, 255, 255}, 0.3f); for (int k = 0; k < 3; k++) if (rng.Chance(0.7f)) mb.Box({-0.28f + k * 0.07f, 0.25f + i * 0.16f, 0.468f}, {0.03f, 0.025f, 0.01f});
        mb.glow = 0;
    }
    mb.Reset();
    L.world.Add({x, y + 1.1f, z}, RotSize({0.8f, 2.2f, 0.9f}, yaw), S_METAL);
}
void LevelBuilder::Bed(float x, float z, float yaw, float y) {
    mb.At({x, y, z}, yaw);
    mb.M(M_METAL, {170, 176, 178, 255}, 0.35f, true);
    for (float sx : {-0.45f, 0.45f}) for (float sz : {-1.0f, 1.0f}) mb.Cyl({sx, 0, sz}, {sx, sz < 0 ? 1.1f : 0.8f, sz}, 0.022f, 0.022f, 6);
    mb.Cyl({-0.45f, 1.1f, -1}, {0.45f, 1.1f, -1}, 0.022f, 0.022f, 6); mb.Cyl({-0.45f, 0.8f, 1}, {0.45f, 0.8f, 1}, 0.022f, 0.022f, 6); mb.Box({0, 0.42f, 0}, {0.94f, 0.05f, 2.0f});
    mb.M(M_CLOTH, {214, 216, 210, 255}).Bevel({0, 0.54f, 0}, {0.92f, 0.18f, 1.95f}, 0.06f); mb.Bevel({0, 0.68f, -0.72f}, {0.6f, 0.12f, 0.36f}, 0.05f);
    mb.M(M_CLOTH, {124, 142, 146, 255}).Bevel({0, 0.62f, 0.35f}, {0.98f, 0.1f, 1.2f}, 0.04f);
    mb.M(M_METAL, {60, 60, 62, 255}, 0.6f, true); for (float s : {-0.48f, 0.48f}) mb.Box({s, 0.68f, -0.1f}, {0.05f, 0.06f, 0.2f});
    mb.Reset();
    L.world.Add({x, y + 0.4f, z}, RotSize({0.98f, 0.8f, 2.05f}, yaw), S_WOOD);
}
void LevelBuilder::Specimen(float x, float z, float y) {
    mb.At({x, y, z});
    mb.M(M_METAL, {150, 156, 160, 255}, 0.3f, true).Lathe({0, 0, 0}, {{0.72f, 0}, {0.72f, 0.4f}, {0.6f, 0.5f}, {0.001f, 0.5f}}, 20); mb.Lathe({0, 2.4f, 0}, {{0.6f, 0}, {0.72f, 0.12f}, {0.72f, 0.4f}, {0.001f, 0.45f}}, 20);
    mb.Glow({60, 190, 180, 255}, 0.035f).Cyl({0, 0.5f, 0}, {0, 2.4f, 0}, 0.54f, 0.54f, 20, false); mb.glow = 0;
    mb.M(M_METAL, {196, 134, 62, 255}, 0.35f, true); for (int i = 0; i < 6; i++) { float a = i * PI / 3; mb.Cyl({cosf(a) * 0.58f, 0.5f, sinf(a) * 0.58f}, {cosf(a) * 0.58f, 2.4f, sinf(a) * 0.58f}, 0.025f, 0.025f, 5); }
    mb.Reset();
    L.world.Add({x, y + 1.4f, z}, {1.25f, 2.8f, 1.25f}, S_GLASS);
}
void LevelBuilder::Cabinet(float x, float z, float yaw, float y) {
    mb.At({x, y, z}, yaw);
    mb.M(M_METAL, {118, 128, 124, 255}, 0.5f, true).Bevel({0, 0.72f, 0}, {0.55f, 1.44f, 0.62f}, 0.02f);
    for (int i = 0; i < 4; i++) { mb.M(M_METAL, {134, 144, 140, 255}, 0.5f, true).Bevel({0, 0.2f + i * 0.35f, 0.315f}, {0.49f, 0.31f, 0.03f}, 0.01f); mb.M(M_METAL, {200, 196, 180, 255}, 0.3f, true).Box({0, 0.26f + i * 0.35f, 0.34f}, {0.16f, 0.03f, 0.03f}); }
    mb.Reset();
    L.world.Add({x, y + 0.72f, z}, RotSize({0.55f, 1.44f, 0.62f}, yaw), S_METAL);
}

// ------------------------------------------------------------------ nature
void LevelBuilder::Pine(float x, float z, float h) {
    float y = Y(x, z), r = h * 0.024f + 0.06f; mb.At({x, y - 0.2f, z}, rng.R(0, 6.28f));
    mb.M(M_BARK, {190, 176, 166, 255}, 0.95f).Cyl({0, 0, 0}, {0, 0.7f, 0}, r * 1.5f, r, 12, false); mb.Cyl({0, 0.7f, 0}, {0, h * 0.95f, 0}, r, r * 0.15f, 10, false);
    int layers = (int)(h / 0.40f); float y0 = h * rng.R(0.12f, 0.24f);
    for (int i = 0; i < 4; i++) { float a = art.R(0, 6.28f), yy = art.R(1.0f, std::max(1.2f, y0)); mb.Cyl({0, yy, 0}, {cosf(a) * art.R(0.3f, 0.9f), yy - 0.1f, sinf(a) * art.R(0.3f, 0.9f)}, 0.02f, 0.006f, 5, false); } // dead twigs
    for (int i = 0; i < layers; i++) {
        float t = (float)i / layers, yy = Mix(y0, h * 0.95f, t), rad = (h * 0.20f + 0.35f) * (1 - t * 0.88f) * art.R(0.85f, 1.15f); int n = std::max(4, (int)(8 * (1 - t * 0.45f))); float a0 = i * 2.4f, sh = art.R(0.72f, 1.0f) * Mix(0.72f, 1.05f, t);
        for (int k = 0; k < n; k++) { // each branch is a photo-like cut-out card that droops from the trunk
            float a = a0 + 2 * PI * k / n + art.R(-0.2f, 0.2f), l = rad * art.R(0.8f, 1.2f), wd = l * 0.62f, roll = art.R(-0.35f, 0.35f), droop = Mix(0.42f, -0.12f, t) + art.R(-0.1f, 0.1f);
            Vector3 d = Norm(V3(cosf(a), -droop, sinf(a))), s = Norm(V3(-sinf(a), roll, cosf(a))), root{0, yy + 0.1f, 0}, nn = Norm(d * 0.55f + V3(0, 0.85f, 0));
            mb.M(M_NEEDLE, Shade(WHITE, std::min(1.0f, sh * art.R(0.8f, 1.1f))), 0.9f); mb.Card(root - s * wd, root + s * wd, root + s * wd + d * l, root - s * wd + d * l, nn, 0.05f + t * 0.35f, 0.25f + t * 0.55f);
            Vector3 v = Norm(Cross(d, s)) * (wd * 0.55f); mb.Card(root - v, root + v, root + v + d * l, root - v + d * l, Norm(d + V3(0, 0.4f, 0)), 0.05f + t * 0.35f, 0.25f + t * 0.55f); // upright, so that it is not a flat plate from the side
        }
    }
    for (int k = 0; k < 2; k++) { float a = k * PI / 2; Vector3 s{cosf(a) * 0.45f, 0, sinf(a) * 0.45f}, b{0, h * 0.88f, 0}, u{0, h * 0.13f + 0.3f, 0}; mb.M(M_NEEDLE, WHITE, 0.9f); mb.Card(b - s, b + s, b + s + u, b - s + u, {0, 1, 0}, 0.4f, 0.8f); }
    mb.Reset();
    L.world.Add({x, y + 3, z}, {r * 1.7f, 6.4f, r * 1.7f}, S_WOOD);
}
void LevelBuilder::DeadTree(float x, float z, float h) {
    float y = Y(x, z), r = 0.05f + h * 0.022f;
    mb.M(M_BARK, {190, 184, 180, 255}, 0.95f);
    Vector3 p{x, y - 0.2f, z}, d{0, 1, 0};
    for (int i = 0; i < 5; i++) {
        Vector3 q = p + Norm(d) * (h / 5); float r1 = r * (1 - (i + 1) * 0.17f), r0 = r * (1 - i * 0.17f);
        mb.Cyl(p, q, r0, r1, 12, false);
        if (i > 1) for (int k = 0; k < 2; k++) { Vector3 e = Norm(V3(rng.R(-1, 1), rng.R(0.2f, 0.9f), rng.R(-1, 1))), b = q + e * rng.R(0.5f, 1.5f); mb.Cyl(q, b, r1 * 0.5f, 0.012f, 5, false); mb.Cyl(Mix(q, b, 0.6f), Mix(q, b, 0.6f) + Norm(e + rng.Unit() * 0.7f) * 0.6f, r1 * 0.22f, 0.008f, 4, false); }
        p = q; d = d + V3(rng.R(-0.2f, 0.2f), 0, rng.R(-0.2f, 0.2f));
    }
    L.world.Add({x, y + 2, z}, {r * 1.8f, 4.4f, r * 1.8f}, S_WOOD);
}
void LevelBuilder::Boulder(float x, float z, float r, float sq) {
    float y = Y(x, z);
    float sh = rng.R(0.75f, 1.0f), rz = r * rng.R(0.8f, 1.1f); uint32_t k = rng.Next();
    if (!Fit(k & 1 ? "rock_07" : "rock_09", {x, y - r * sq * 0.35f, z}, {r * 2.1f, r * sq * 1.95f, rz * 2.1f}, (k % 628) * 0.01f, "", k & 1 ? V3(1.2f * sh, 1.22f * sh, 1.28f * sh) : V3(0.82f * sh, 1.05f * sh, 1.32f * sh))) mb.M(M_ROCK, Shade(WHITE, sh), 0.9f).Rock({x, y + r * sq * 0.45f, z}, {r, r * sq, rz}, k);
    L.world.Add({x, y + r * sq * 0.55f, z}, {r * 1.5f, r * sq * 1.6f, r * 1.5f});
}
void LevelBuilder::Log(float x, float z, float yaw, float len) {
    float y = Y(x, z); mb.At({x, y + 0.34f, z}, yaw);
    mb.M(M_BARK, {215, 205, 196, 255}, 0.95f).Cyl({0, 0, -len / 2}, {0, 0, len / 2}, 0.42f, 0.36f, 18, false); for (float s : {-1.0f, 1.0f}) mb.M(M_WOOD, {190, 160, 130, 255}, 0.95f).Cyl({0, 0, s * (len / 2 - 0.02f)}, {0, 0, s * (len / 2 + 0.004f)}, s < 0 ? 0.42f : 0.36f, s < 0 ? 0.42f : 0.36f, 18); for (int i = 0; i < 4; i++) { float o = art.R(-len * 0.4f, len * 0.4f), a = art.R(0.3f, 2.8f); Vector3 q{cosf(a) * 0.36f, sinf(a) * 0.36f, o}; mb.M(M_BARK, {200, 190, 180, 255}, 0.95f).Cyl(q, q + V3(cosf(a), sinf(a), art.R(-0.4f, 0.4f)) * art.R(0.15f, 0.7f), 0.06f, 0.03f, 8); } mb.M(M_FOLIAGE, {150, 170, 120, 255}).Ball({0, 0.3f, len * 0.1f}, {0.3f, 0.12f, len * 0.25f}, 8, 5);
    mb.Reset();
    L.world.Add({x, y + 0.45f, z}, RotSize({0.8f, 0.9f, len}, yaw), S_WOOD);
}
void LevelBuilder::Grass(float x, float z, float r, int n, Color c) {
    Vector3 tint{Mix(c.r / 150.0f, 1, 0.45f), Mix(c.g / 150.0f, 1, 0.45f), Mix(c.b / 130.0f, 1, 0.45f)};
    for (int i = 0; i < n * 3; i++) {
        float a = art.R(0, 6.28f), d = r * sqrtf(art.F()), px = x + cosf(a) * d, pz = z + sinf(a) * d, y = Y(px, pz), h = art.R(0.28f, 0.62f), w = art.R(0.3f, 0.5f), sh = art.R(0.65f, 1.0f), a0 = art.R(0, 3.14f);
        mb.M(M_GRASS, {(unsigned char)(255 * std::min(1.0f, tint.x * sh)), (unsigned char)(255 * std::min(1.0f, tint.y * sh)), (unsigned char)(255 * std::min(1.0f, tint.z * sh)), 255}, 0.95f);
        for (int k = 0; k < 3; k++) { float b = a0 + k * PI / 3; Vector3 s{cosf(b) * w, 0, sinf(b) * w}, o{px, y - 0.03f, pz}, up{art.R(-0.1f, 0.1f), h, art.R(-0.1f, 0.1f)}; mb.Card(o - s, o + s, o + s + up, o - s + up, {0, 1, 0}, 0, 0.45f); }
    }
    if (n >= 9 && art.Chance(0.3f)) { const char* v[3] = {"fern_02_a", "fern_02_b", "fern_02_c"}; float px = x + art.R(-r, r), pz = z + art.R(-r, r); Place("fern_02", {px, Y(px, pz) - 0.03f, pz}, art.R(0, 6.28f), art.R(0.9f, 1.5f), v[art.I(0, 2)]); }
    if (n >= 9 && art.Chance(0.14f)) { float px = x + art.R(-r, r), pz = z + art.R(-r, r); if (art.Chance(0.75f)) Place("dry_branches_medium_01", {px, Y(px, pz) - 0.02f, pz}, art.R(0, 6.28f), art.R(1.0f, 1.8f), "dry_branches_medium_01_a"); else Place("rock_07", {px, Y(px, pz) - 0.08f, pz}, art.R(0, 6.28f), art.R(1.5f, 4.0f)); }
}
void LevelBuilder::Tent(float x, float z, float yaw, bool burnt) {
    float y = Y(x, z); mb.At({x, y, z}, yaw);
    Color c = burnt ? Color{58, 50, 46, 255} : Color{124, 122, 94, 255};
    mb.M(M_HESSIAN, c, 0.95f);
    if (!burnt) { Place("old_military_crate", {x + 1.9f * cosf(yaw), Y(x + 1.9f * cosf(yaw), z + 1.9f * sinf(yaw)), z + 1.9f * sinf(yaw)}, yaw + PI / 2, 1, "*_a", {1.4f, 1.4f, 1.3f}); }
    Vector3 A{-1.4f, 0, 1.7f}, B{1.4f, 0, 1.7f}, C{0, 1.8f, 1.7f}, D{-1.4f, 0, -1.7f}, E{1.4f, 0, -1.7f}, F{0, burnt ? 0.7f : 1.8f, -1.7f};
    mb.Quad(A, C, F, D); mb.Quad(D, F, C, A); mb.Quad(B, E, F, C); mb.Quad(C, F, E, B); mb.Tri(E, D, F); mb.Tri(F, D, E);
    mb.M(M_WOOD, {90, 74, 60, 255}).Cyl({0, 0, 1.7f}, {0, 1.95f, 1.7f}, 0.03f, 0.03f, 6);
    mb.Reset();
    L.world.Add({x, y + 0.7f, z}, RotSize({1.7f, 1.4f, 3.3f}, yaw), S_DIRT);
}
void LevelBuilder::Fire(float x, float z, float y) {
    y += Y(x, z);
    mb.M(M_WOOD, {50, 40, 36, 255}, 1); for (int i = 0; i < 5; i++) { float a = i * 1.26f; mb.Cyl({x + cosf(a) * 0.4f, y + 0.02f, z + sinf(a) * 0.4f}, {x, y + 0.35f, z}, 0.05f, 0.04f, 6); }
    mb.M(M_ROCK).M(M_ROCK, {150, 146, 140, 255}); for (int i = 0; i < 9; i++) { float a = i * 0.7f; mb.Rock({x + cosf(a) * 0.6f, y + 0.06f, z + sinf(a) * 0.6f}, {0.14f, 0.11f, 0.14f}, i + 3); }
    L.vents.push_back({{x, y + 0.2f, z}, {0, 1, 0}, 0.5f, 0, true});
    Light({x, y + 0.9f, z}, {1.0f, 0.48f, 0.16f}, 12, 9, 0, 0.35f);
}
void LevelBuilder::Terrain(float x0, float z0, float size, float cell, Mat m, Color t, Surface sf, float (*height)(float, float)) {
    HeightField& f = L.world.terrain; f.x0 = x0; f.z0 = z0; f.cell = cell; f.w = f.h = (int)(size / cell) + 1;
    f.y.resize((size_t)f.w * f.h);
    for (int j = 0; j < f.h; j++) for (int i = 0; i < f.w; i++) f.y[j * f.w + i] = height(x0 + i * cell, z0 + j * cell);
    L.world.terrainSurf = sf;
    mb.M(m, t, 0.92f);
    auto P = [&](int i, int j) { return V3(x0 + i * cell, f.y[j * f.w + i], z0 + j * cell); };
    auto N = [&](int i, int j) { Vector3 p = P(i, j); return f.Normal(std::clamp(p.x, x0 + cell, x0 + size - cell), std::clamp(p.z, z0 + cell, z0 + size - cell)); };
    for (int j = 0; j + 1 < f.h; j++) for (int i = 0; i + 1 < f.w; i++) {
        Vector3 a = P(i, j), b = P(i + 1, j), c = P(i, j + 1), d = P(i + 1, j + 1);
        // Tri() selects the output chunk; TriN() then appends smooth-shaded triangles to it.
        float steep = 1 - f.Normal(a.x + cell / 2, a.z + cell / 2).y;
        mb.M(steep > 0.2f ? M_ROCK : m, t, 0.92f);
        mb.BeginAt((a + d) * 0.5f);
        mb.TriN(a, c, b, N(i, j), N(i, j + 1), N(i + 1, j)); mb.TriN(b, c, d, N(i + 1, j), N(i, j + 1), N(i + 1, j + 1));
    }
}

// ------------------------------------------------------------------ gameplay
void LevelBuilder::Enemy(EnemyType t, Faction f, Vector3 p, int group, float yaw, std::vector<Vector3> patrol, bool alerted) {
    if (L.world.terrain.Valid() && p.y == 0) p.y = Y(p.x, p.z);
    for (auto& q : patrol) if (L.world.terrain.Valid() && q.y == 0) q.y = Y(q.x, q.z);
    L.spawns.push_back({t, f, p, yaw, group, alerted, std::move(patrol)});
}
void LevelBuilder::Item(ItemKind k, Vector3 p, int v, float yaw) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{k, p}; i.value = v; i.yaw = yaw;
    i.prompt = k == ItemKind::Ammo ? "Take ammunition" : k == ItemKind::Medkit ? "Use medical kit" : k == ItemKind::Armor ? "Take armour plate" : "Take grenades";
    L.items.push_back(i);
}
void LevelBuilder::Weapon(Vector3 p, int id, int tag) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{ItemKind::Weapon, p}; i.value = id; i.tag = tag; i.prompt = "Take weapon"; L.items.push_back(i);
}
void LevelBuilder::Name(Vector3 p, const char* n, const char* t) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{ItemKind::NameTag, p}; i.title = n; i.text = t; i.prompt = "Take name tag"; L.items.push_back(i);
}
void LevelBuilder::Note(Vector3 p, const char* n, const char* t) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{ItemKind::Note, p}; i.title = n; i.text = t; i.prompt = "Read"; L.items.push_back(i);
}
void LevelBuilder::Use(ItemKind k, Vector3 p, float yaw, const char* pr, int tag, float hold) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{k, p}; i.yaw = yaw; i.prompt = pr; i.tag = tag; i.hold = hold; L.items.push_back(i);
}
void LevelBuilder::Person(Vector3 p, float yaw, Speaker who, const char* pr, int tag) {
    if (p.y == 0) p.y = Y(p.x, p.z);
    Interactable i{ItemKind::Person, p}; i.yaw = yaw; i.person = (int)who; i.prompt = pr; i.tag = tag; L.items.push_back(i);
}
Trigger& LevelBuilder::OnEnter(Vector3 a, Vector3 b, std::vector<Event> ev, int from) {
    L.triggers.push_back({{Vector3Min(a, b), Vector3Max(a, b)}, std::move(ev), false, from});
    return L.triggers.back();
}
Objective& LevelBuilder::Goal(Objective::Kind k, const char* t, Vector3 p, float r) {
    if (L.world.terrain.Valid() && p.y == 0) p.y = Y(p.x, p.z);
    Objective o{k}; o.text = t; o.target = p; o.radius = r;
    L.objectives.push_back(std::move(o));
    return L.objectives.back();
}
