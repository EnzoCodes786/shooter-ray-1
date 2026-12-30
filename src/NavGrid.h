// NavGrid.h - walkable grid built from the collision world: path finding and cover search.
#pragma once
#include "Physics.h"

class NavGrid {
public:
    static constexpr float kCell = 0.7f;
    void Build(const CollisionWorld& w, const std::vector<Vector3>& seeds);
    // False when no route exists. The path excludes the start and ends near the goal.
    bool FindPath(Vector3 a, Vector3 b, std::vector<Vector3>& out, bool throughDoors = false) const;
    bool Nearest(Vector3 p, Vector3& out, float maxR = 6) const;
    bool Walkable(Vector3 p) const { int i = Index(p); return i >= 0 && cells[i].ok; }
    bool StraightWalk(Vector3 a, Vector3 b, bool throughDoors = false) const;

    struct Cover { Vector3 pos; bool low; };
    // Calls f for every cover cell around p that shields against a threat.
    template <class F> void ForCover(Vector3 p, float r, Vector3 threat, F f) const {
        int cx = (int)((p.x - x0) / kCell), cz = (int)((p.z - z0) / kCell), n = (int)(r / kCell);
        for (int z = std::max(0, cz - n); z <= std::min(h - 1, cz + n); z++)
            for (int x = std::max(0, cx - n); x <= std::min(w - 1, cx + n); x++) {
                const Cell& c = cells[z * w + x];
                if (!c.ok || !c.cover) continue;
                Vector3 q = Pos(x, z), d = Norm(Flat(threat - q));
                float dots[4] = {d.x, -d.x, d.z, -d.z};
                for (int k = 0; k < 4; k++) if ((c.cover & (1 << k)) && dots[k] > 0.62f) { f(Cover{q, !(c.tall & (1 << k))}); break; }
            }
    }
    int Width() const { return w; } int Height() const { return h; } bool Free(int x, int z) const { return cells[z * w + x].ok; } Vector2 Origin() const { return {x0, z0}; }
    int WalkableCount() const { return count; }
private:
    struct Cell { float y = 0; bool ok = false; uint8_t cover = 0, tall = 0; short door = -1; };
    std::vector<Cell> cells;
    int w = 0, h = 0, count = 0; float x0 = 0, z0 = 0;
    const CollisionWorld* world = nullptr;
    mutable std::vector<float> g; mutable std::vector<int> from; mutable std::vector<uint32_t> stamp; mutable uint32_t run = 0;
    Vector3 Pos(int x, int z) const { return {x0 + (x + 0.5f) * kCell, cells[z * w + x].y, z0 + (z + 0.5f) * kCell}; }
    int Index(Vector3 p) const { int x = (int)floorf((p.x - x0) / kCell), z = (int)floorf((p.z - z0) / kCell); return x < 0 || z < 0 || x >= w || z >= h ? -1 : z * w + x; }
    bool Open(const Cell& c, bool doors) const { return c.ok && (c.door < 0 || doors || !world->boxes[c.door].locked); }
};
