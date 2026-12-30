#include "NavGrid.h"
#include <deque>
#include <queue>

void NavGrid::Build(const CollisionWorld& cw, const std::vector<Vector3>& seeds) {
    world = &cw;
    x0 = cw.bounds.min.x; z0 = cw.bounds.min.z;
    w = (int)((cw.bounds.max.x - x0) / kCell) + 1; h = (int)((cw.bounds.max.z - z0) / kCell) + 1;
    cells.assign((size_t)w * h, {});
    count = 0;
    auto fits = [&](float x, float z, float y) {
        const float r = 0.33f;
        return !cw.Overlaps({{x - r, y + 0.55f, z - r}, {x + r, y + 1.72f, z + r}}, C_MOVE, true);
    };
    std::deque<int> open;
    auto add = [&](int x, int z, float y) {
        Cell& c = cells[z * w + x];
        c.ok = true; c.y = y; count++;
        open.push_back(z * w + x);
    };
    for (Vector3 s : seeds) {
        int i = Index(s);
        if (i < 0 || cells[i].ok) continue;
        int x = i % w, z = i / w; Vector3 c{x0 + (x + 0.5f) * kCell, 0, z0 + (z + 0.5f) * kCell};
        float y = cw.GroundHeight(c.x, c.z, s.y + 0.7f);
        if (y > -900 && fits(c.x, c.z, y)) add(x, z, y);
    }
    // Flood outwards. Each edge is sampled so that only climbable steps connect.
    const int dx[4] = {1, -1, 0, 0}, dz[4] = {0, 0, 1, -1};
    while (!open.empty()) {
        int i = open.front(); open.pop_front();
        int x = i % w, z = i / w; Vector3 p = Pos(x, z);
        for (int k = 0; k < 4; k++) {
            int nx = x + dx[k], nz = z + dz[k];
            if (nx < 0 || nz < 0 || nx >= w || nz >= h || cells[nz * w + nx].ok) continue;
            float y = p.y; bool ok = true;
            for (int s = 1; s <= 5 && ok; s++) {
                float t = s / 5.0f * kCell;
                float gy = cw.GroundHeight(p.x + dx[k] * t, p.z + dz[k] * t, y + 0.45f);
                if (gy < y - 0.45f) ok = false;
                y = gy;
            }
            if (!ok || fabsf(y - p.y) > 0.75f) continue;
            if (fits(x0 + (nx + 0.5f) * kCell, z0 + (nz + 0.5f) * kCell, y)) add(nx, nz, y);
        }
    }
    for (int i = 0; i < (int)cw.boxes.size(); i++) if (cw.boxes[i].door >= 0) {
        auto& b = cw.boxes[i].box;
        for (int z = 0; z < h; z++) for (int x = 0; x < w; x++) {
            Vector3 p = Pos(x, z);
            if (p.x > b.min.x - 0.4f && p.x < b.max.x + 0.4f && p.z > b.min.z - 0.4f && p.z < b.max.z + 0.4f && p.y < b.max.y && p.y > b.min.y - 1)
                cells[z * w + x].door = (short)i;
        }
    }
    // Cover: something solid close by at crouch height, and maybe at head height.
    for (int z = 0; z < h; z++) for (int x = 0; x < w; x++) {
        Cell& c = cells[z * w + x];
        if (!c.ok || c.door >= 0) continue;
        Vector3 p = Pos(x, z);
        for (int k = 0; k < 4; k++) {
            Vector3 d{(float)dx[k], 0, (float)dz[k]};
            if (cw.Raycast(p + V3(0, 0.75f, 0), d, 1.05f, C_SHOT).hit) {
                c.cover |= 1 << k;
                if (cw.Raycast(p + V3(0, 1.55f, 0), d, 1.05f, C_SHOT).hit) c.tall |= 1 << k;
            }
        }
    }
    g.assign(cells.size(), 0); from.assign(cells.size(), -1); stamp.assign(cells.size(), 0); run = 0;
}

bool NavGrid::Nearest(Vector3 p, Vector3& out, float maxR) const {
    int cx = (int)floorf((p.x - x0) / kCell), cz = (int)floorf((p.z - z0) / kCell), n = (int)(maxR / kCell);
    float best = 1e9f;
    for (int r = 0; r <= n; r++) {
        for (int z = cz - r; z <= cz + r; z++) for (int x = cx - r; x <= cx + r; x++) {
            if (std::max(abs(x - cx), abs(z - cz)) != r || x < 0 || z < 0 || x >= w || z >= h || !cells[z * w + x].ok) continue;
            Vector3 q = Pos(x, z); float d = Dist(q, p) + fabsf(q.y - p.y) * 2;
            if (d < best) { best = d; out = q; }
        }
        if (best < r * kCell) break;
    }
    return best < 1e8f;
}
bool NavGrid::StraightWalk(Vector3 a, Vector3 b, bool doors) const {
    float d = DistXZ(a, b); int n = std::max(1, (int)(d / (kCell * 0.35f)));
    Vector3 side = Norm(V3(b.z - a.z, 0, a.x - b.x)) * 0.25f;
    float y = a.y;
    for (int i = 0; i <= n; i++) {
        Vector3 p = Mix(a, b, (float)i / n);
        for (int s = -1; s <= 1; s++) {
            int c = Index(p + side * (float)s);
            if (c < 0 || !Open(cells[c], doors)) return false;
            if (!s) { if (i && fabsf(cells[c].y - y) > 0.6f) return false; y = cells[c].y; }
        }
    }
    return true;
}
bool NavGrid::FindPath(Vector3 a, Vector3 b, std::vector<Vector3>& out, bool doors) const {
    out.clear();
    Vector3 s, e;
    if (!Nearest(a, s) || !Nearest(b, e)) return false;
    int si = Index(s), ei = Index(e);
    run++;
    using N = std::pair<float, int>;
    static thread_local std::vector<N> store;
    store.clear();
    std::priority_queue<N, std::vector<N>, std::greater<N>> q(std::greater<N>(), std::move(store));
    auto heur = [&](int i) { float dx = (float)abs(i % w - ei % w), dz = (float)abs(i / w - ei / w); return std::max(dx, dz) + 0.414f * std::min(dx, dz); };
    g[si] = 0; from[si] = -1; stamp[si] = run; q.push({heur(si), si});
    bool found = false; int guard = 0;
    while (!q.empty() && guard++ < 60000) {
        auto [f, i] = q.top(); q.pop();
        if (i == ei) { found = true; break; }
        if (f > g[i] + heur(i) + 0.01f) continue;
        int x = i % w, z = i / w;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dz) continue;
            int nx = x + dx, nz = z + dz;
            if (nx < 0 || nz < 0 || nx >= w || nz >= h) continue;
            int j = nz * w + nx;
            if (!Open(cells[j], doors) || fabsf(cells[j].y - cells[i].y) > 0.75f) continue;
            if (dx && dz && (!Open(cells[z * w + nx], doors) || !Open(cells[nz * w + x], doors))) continue;
            // Staying a little away from walls looks more natural.
            float c = g[i] + (dx && dz ? 1.414f : 1.0f) + (cells[j].cover ? 0.35f : 0);
            if (stamp[j] == run && c >= g[j]) continue;
            stamp[j] = run; g[j] = c; from[j] = i; q.push({c + heur(j), j});
        }
    }
    if (!found) return false;
    std::vector<Vector3> raw;
    for (int i = ei; i >= 0; i = from[i]) raw.push_back(Pos(i % w, i / w));
    std::reverse(raw.begin(), raw.end());
    // String pulling: skip nodes while the straight line stays walkable.
    size_t i = 0;
    while (i + 1 < raw.size()) {
        size_t j = std::min(raw.size() - 1, i + 24);
        while (j > i + 1 && !StraightWalk(raw[i], raw[j], doors)) j--;
        out.push_back(raw[j]); i = j;
    }
    if (out.empty()) out.push_back(e);
    return true;
}
