#include "Physics.h"

float HeightField::At(float x, float z) const {
    float fx = std::clamp((x - x0) / cell, 0.0f, w - 1.001f), fz = std::clamp((z - z0) / cell, 0.0f, h - 1.001f);
    int i = (int)fx, j = (int)fz; fx -= i; fz -= j;
    float a = y[j * w + i], b = y[j * w + i + 1], c = y[(j + 1) * w + i], d = y[(j + 1) * w + i + 1];
    // Same diagonal as the rendered triangles, so feet touch the visible surface.
    return fx + fz <= 1 ? a + (b - a) * fx + (c - a) * fz : d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
}
Vector3 HeightField::Normal(float x, float z) const {
    float e = cell * 0.5f;
    return Norm(V3(At(x - e, z) - At(x + e, z), 2 * e, At(x, z - e) - At(x, z + e)));
}

void CollisionWorld::Clear() { boxes.clear(); grid.clear(); terrain = {}; gw = gh = 0; terrainSurf = S_DIRT; }
int CollisionWorld::Add(Vector3 c, Vector3 s, Surface surf, uint8_t flags) {
    Collider k; k.box = {c - s * 0.5f, c + s * 0.5f}; k.surf = surf; k.flags = flags;
    boxes.push_back(k);
    return (int)boxes.size() - 1;
}
void CollisionWorld::Build() {
    bounds = {{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (auto& b : boxes) { bounds.min = Vector3Min(bounds.min, b.box.min); bounds.max = Vector3Max(bounds.max, b.box.max); }
    if (boxes.empty()) bounds = {{-1, -1, -1}, {1, 1, 1}};
    if (terrain.Valid()) {
        bounds.min.x = std::min(bounds.min.x, terrain.x0); bounds.min.z = std::min(bounds.min.z, terrain.z0);
        bounds.max.x = std::max(bounds.max.x, terrain.x0 + terrain.w * terrain.cell);
        bounds.max.z = std::max(bounds.max.z, terrain.z0 + terrain.h * terrain.cell);
    }
    gx = bounds.min.x - 0.5f; gz = bounds.min.z - 0.5f;
    gw = (int)((bounds.max.x - gx) / kCell) + 2; gh = (int)((bounds.max.z - gz) / kCell) + 2;
    grid.assign((size_t)gw * gh, {});
    for (int i = 0; i < (int)boxes.size(); i++) {
        auto& b = boxes[i].box;
        for (int z = (int)((b.min.z - gz) / kCell); z <= (int)((b.max.z - gz) / kCell); z++)
            for (int x = (int)((b.min.x - gx) / kCell); x <= (int)((b.max.x - gx) / kCell); x++)
                grid[z * gw + x].push_back(i);
    }
}
template <class F> void CollisionWorld::Query(const BoundingBox& b, F f) const {
    if (grid.empty()) return;
    int x0 = std::clamp((int)((b.min.x - gx) / kCell), 0, gw - 1), x1 = std::clamp((int)((b.max.x - gx) / kCell), 0, gw - 1);
    int z0 = std::clamp((int)((b.min.z - gz) / kCell), 0, gh - 1), z1 = std::clamp((int)((b.max.z - gz) / kCell), 0, gh - 1);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) for (int i : grid[z * gw + x]) {
        const Collider& c = boxes[i];
        if (!c.active) continue;
        if (c.box.min.x < b.max.x && c.box.max.x > b.min.x && c.box.min.y < b.max.y && c.box.max.y > b.min.y &&
            c.box.min.z < b.max.z && c.box.max.z > b.min.z)
            if (f(c)) return;
    }
}
bool CollisionWorld::Overlaps(const BoundingBox& b, uint8_t mask, bool ignoreDoors) const {
    bool r = false;
    Query(b, [&](const Collider& c) { if ((c.flags & mask) && !(ignoreDoors && c.door >= 0)) r = true; return r; });
    return r;
}
float CollisionWorld::GroundHeight(float x, float z, float yTop, Surface* s) const {
    float best = -1000;
    if (terrain.Valid()) { best = terrain.At(x, z); if (s) *s = terrainSurf; }
    if (grid.empty()) return best;
    int cx = (int)((x - gx) / kCell), cz = (int)((z - gz) / kCell);
    if (x < gx || z < gz || cx >= gw || cz >= gh) return best;
    for (int i : grid[cz * gw + cx]) {
        const Collider& c = boxes[i];
        if (!c.active || !(c.flags & C_MOVE)) continue;
        if (x >= c.box.min.x && x <= c.box.max.x && z >= c.box.min.z && z <= c.box.max.z && c.box.max.y <= yTop && c.box.max.y > best) {
            best = c.box.max.y; if (s) *s = c.surf;
        }
    }
    return best;
}

static bool RayBox(Vector3 o, Vector3 inv, const BoundingBox& b, float maxT, float& t, int& axis) {
    float t0 = -1e30f, t1 = maxT; axis = 1;
    const float oo[3] = {o.x, o.y, o.z}, ii[3] = {inv.x, inv.y, inv.z};
    const float lo[3] = {b.min.x, b.min.y, b.min.z}, hi[3] = {b.max.x, b.max.y, b.max.z};
    for (int k = 0; k < 3; k++) {
        float a = (lo[k] - oo[k]) * ii[k], c = (hi[k] - oo[k]) * ii[k];
        if (a > c) std::swap(a, c);
        if (a > t0) { t0 = a; axis = k; }
        t1 = std::min(t1, c);
        if (t0 > t1) return false;
    }
    if (t0 < 0) return false; // origin inside: ignore this box
    t = t0;
    return true;
}
RayHit CollisionWorld::Raycast(Vector3 o, Vector3 d, float maxDist, uint8_t mask) const {
    RayHit h; h.dist = maxDist; h.pos = o + d * maxDist;
    auto safe = [](float v) { return fabsf(v) < 1e-7f ? (v < 0 ? -1e7f : 1e7f) : 1 / v; };
    Vector3 inv{safe(d.x), safe(d.y), safe(d.z)};
    if (!grid.empty()) {
        float x = (o.x - gx) / kCell, z = (o.z - gz) / kCell;
        int cx = (int)floorf(x), cz = (int)floorf(z), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
        float tdx = fabsf(inv.x) * kCell, tdz = fabsf(inv.z) * kCell;
        float tx = (sx > 0 ? cx + 1 - x : x - cx) * tdx, tz = (sz > 0 ? cz + 1 - z : z - cz) * tdz, t = 0;
        for (int guard = 0; guard < 600 && t <= h.dist; guard++) {
            if (cx >= 0 && cz >= 0 && cx < gw && cz < gh) for (int i : grid[cz * gw + cx]) {
                const Collider& c = boxes[i];
                if (!c.active || !(c.flags & mask)) continue;
                float ht; int ax;
                if (RayBox(o, inv, c.box, h.dist, ht, ax) && ht < h.dist) {
                    h.hit = true; h.dist = ht; h.surf = c.surf; h.collider = i;
                    h.normal = ax == 0 ? V3(d.x > 0 ? -1.f : 1.f, 0, 0) : ax == 1 ? V3(0, d.y > 0 ? -1.f : 1.f, 0) : V3(0, 0, d.z > 0 ? -1.f : 1.f);
                }
            }
            if (tx < tz) { t = tx; tx += tdx; cx += sx; } else { t = tz; tz += tdz; cz += sz; }
            if ((sx > 0 ? cx >= gw : cx < 0) && (sz > 0 ? cz >= gh : cz < 0)) break;
        }
    }
    if (terrain.Valid()) {
        float prev = 0;
        for (float t = 0.4f; t < h.dist + 0.4f; t += 0.4f + t * 0.01f) {
            float tt = std::min(t, h.dist);
            Vector3 p = o + d * tt;
            if (p.y < terrain.At(p.x, p.z)) {
                float a = prev, b = tt;
                for (int i = 0; i < 8; i++) { float m = (a + b) / 2; Vector3 q = o + d * m; (q.y < terrain.At(q.x, q.z) ? b : a) = m; }
                Vector3 q = o + d * a;
                h.hit = true; h.dist = a; h.normal = terrain.Normal(q.x, q.z); h.surf = terrainSurf; h.collider = -1;
                break;
            }
            prev = tt;
        }
    }
    h.pos = o + d * h.dist;
    return h;
}

void CollisionWorld::Move(Body& b, float dt, float stepH) const {
    b.stepped = 0;
    auto box = [&](Vector3 p) { return BoundingBox{{p.x - b.radius, p.y + 0.002f, p.z - b.radius}, {p.x + b.radius, p.y + b.height, p.z + b.radius}}; };
    Vector3 delta = b.vel * dt;
    int n = std::clamp((int)ceilf(std::max(fabsf(delta.x), fabsf(delta.z)) / (b.radius * 0.8f)), 1, 8);
    for (int s = 0; s < n; s++) {
        for (int axis = 0; axis < 2; axis++) {
            float mv = (axis ? delta.z : delta.x) / n;
            if (mv == 0) continue;
            Vector3 p = b.pos; (axis ? p.z : p.x) += mv;
            float top = -1e9f, stop = mv > 0 ? 1e9f : -1e9f;
            Query(box(p), [&](const Collider& c) {
                if (!(c.flags & C_MOVE)) return false;
                top = std::max(top, c.box.max.y);
                float lo = axis ? c.box.min.z : c.box.min.x, hi = axis ? c.box.max.z : c.box.max.x;
                if (mv > 0) stop = std::min(stop, lo - b.radius - 0.001f); else stop = std::max(stop, hi + b.radius + 0.001f);
                return false;
            });
            if (top < -1e8f) { b.pos = p; continue; }
            // Low obstacle: step onto it when there is room above.
            float rise = top - b.pos.y;
            if (rise > 0 && rise <= stepH && b.vel.y <= 0.5f) {
                Vector3 up = p; up.y = top + 0.001f;
                if (!Overlaps(box(up), C_MOVE)) { b.pos = up; b.stepped += rise; b.grounded = true; continue; }
            }
            float& cur = axis ? b.pos.z : b.pos.x;
            // Never let the resolve push further than a small amount backwards.
            if (fabsf(stop - cur) < b.radius) cur = mv > 0 ? std::min(cur, stop) : std::max(cur, stop);
            (axis ? b.vel.z : b.vel.x) = 0;
        }
    }
    // Vertical.
    bool was = b.grounded;
    b.grounded = false;
    Vector3 p = b.pos; p.y += delta.y;
    if (delta.y <= 0) {
        float g = -1e9f;
        BoundingBox q = box(p); q.max.y = b.pos.y + 0.3f; q.min.y = p.y - (was && b.vel.y <= 0 ? 0.42f : 0.0f);
        Query(q, [&](const Collider& c) { if ((c.flags & C_MOVE) && c.box.max.y <= b.pos.y + 0.05f) g = std::max(g, c.box.max.y); return false; });
        if (terrain.Valid()) { float t = terrain.At(p.x, p.z); if (p.y <= t || (was && p.y - t < 0.42f)) g = std::max(g, t); }
        if (g > -1e8f && (p.y <= g + 0.001f || was)) {
            if (was) b.stepped += g - b.pos.y;
            p.y = g; b.vel.y = 0; b.grounded = true;
        }
    } else {
        float ceil = 1e9f;
        Query(box(p), [&](const Collider& c) { if ((c.flags & C_MOVE) && c.box.min.y >= b.pos.y + b.height - 0.05f) ceil = std::min(ceil, c.box.min.y); return false; });
        if (ceil < 1e8f) { p.y = std::max(b.pos.y, ceil - b.height - 0.002f); b.vel.y = 0; }
    }
    b.pos = p;
    if (terrain.Valid()) { float t = terrain.At(b.pos.x, b.pos.z); if (b.pos.y < t) { b.stepped += t - b.pos.y; b.pos.y = t; b.grounded = true; b.vel.y = std::max(b.vel.y, 0.0f); } }
}
