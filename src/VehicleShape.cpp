// VehicleShape.cpp - lofted bodywork for cars, vans and trucks.
#include "VehicleShape.h"

void LoftBody(MeshBuilder& mb, const std::vector<BodyStation>& st, Mat m, Color paint, float rough, bool burnt) {
    const int R = 13; int n = (int)st.size(); std::vector<Vector3> P((size_t)n * R);
    auto at = [&](int i, int j) -> Vector3& { return P[i * R + j]; };
    for (int i = 0; i < n; i++) { // half ring on the right, mirrored
        const BodyStation& s = st[i]; float w = s.w, mid = Mix(s.y0, s.belt, 0.55f);
        Vector2 r[7] = {{w * 0.93f, s.y0}, {w, s.y0 + (s.belt - s.y0) * 0.22f}, {w * 1.012f, mid}, {w * 0.955f, s.belt}, {s.rw, s.top - 0.035f}, {s.rw * 0.86f, s.top}, {0, s.top + 0.022f}};
        for (int k = 0; k < 7; k++) { at(i, k) = {r[k].x, r[k].y, s.z}; at(i, 12 - k) = {-r[k].x, r[k].y, s.z}; }
    }
    auto faceN = [&](int i, int j) { Vector3 k = Norm(Cross(at(i, j + 1) - at(i + 1, j), at(i + 1, j + 1) - at(i, j))), c = (at(i, j) + at(i + 1, j + 1)) * 0.5f; return Dot(k, c - V3(0, st[i].belt * 0.8f, c.z)) < 0 ? k * -1.0f : k; };
    auto vertN = [&](int i, int j, Vector3 f) { Vector3 s{}; for (int a = i - 1; a <= i; a++) for (int b = j - 1; b <= j; b++) if (a >= 0 && a < n - 1 && b >= 0 && b < R - 1) { Vector3 q = faceN(a, b); if (Dot(q, f) > 0.6f) s = s + q; } return Len(s) > 0.01f ? Norm(s) : f; };
    Color glass = burnt ? Color{12, 10, 10, 255} : Color{16, 22, 27, 255};
    for (int i = 0; i + 1 < n; i++) for (int j = 0; j + 1 < R; j++) {
        bool side = (j == 3 || j == 8) && st[i].cabin && st[i + 1].cabin, screen = j >= 4 && j <= 7 && st[i].screen;
        if (side || screen) mb.M(M_PLAIN, glass, 0.06f); else mb.M(m, paint, rough);
        Vector3 a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1), f = faceN(i, j); mb.BeginAt((a + c) * 0.5f);
        Vector3 na = vertN(i, j, f), nb = vertN(i + 1, j, f), nc = vertN(i + 1, j + 1, f), nd = vertN(i, j + 1, f);
        bool flip = Dot(Cross(b - a, c - a), f) < 0; // counter-clockwise seen from outside
        if (flip) { mb.TriN(a, c, b, na, nc, nb); mb.TriN(a, d, c, na, nd, nc); } else { mb.TriN(a, b, c, na, nb, nc); mb.TriN(a, c, d, na, nc, nd); }
    }
    mb.M(m, paint, rough); // ends
    for (int e = 0; e < 2; e++) { int i = e ? n - 1 : 0; for (int j = 1; j + 1 < R; j++) { if (e) mb.Tri(at(i, 0), at(i, j), at(i, j + 1)); else mb.Tri(at(i, 0), at(i, j + 1), at(i, j)); } }
}
void Wheel(MeshBuilder& mb, float x, float z, float r, float width, bool burnt) {
    float s = x > 0 ? 1.0f : -1.0f, in = x - s * width;
    mb.M(M_PLAIN, {8, 8, 9, 255}, 0.95f).Cyl({x - s * (width + 0.03f), r + 0.02f, z}, {x - s * 0.012f, r + 0.02f, z}, r * 1.17f, r * 1.17f, 28); // arch
    mb.M(M_PLAIN, burnt ? Color{44, 36, 32, 255} : Color{26, 26, 28, 255}, 0.88f).Cyl({in, r, z}, {x - s * 0.02f, r, z}, r, r, 28); mb.Torus({x - s * 0.035f, r, z}, {1, 0, 0}, r * 0.82f, r * 0.165f, 28, 8);
    mb.M(burnt ? M_RUST : M_METAL, burnt ? Color{130, 110, 100, 255} : Color{150, 152, 156, 255}, 0.35f, true).Cyl({x - s * 0.05f, r, z}, {x - s * 0.02f, r, z}, r * 0.66f, r * 0.62f, 24); mb.Torus({x - s * 0.02f, r, z}, {1, 0, 0}, r * 0.62f, r * 0.045f, 24, 6);
    mb.Cyl({x - s * 0.03f, r, z}, {x + s * 0.01f, r, z}, r * 0.2f, r * 0.16f, 14);
    for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5; mb.Ball({x - s * 0.01f, r + sinf(a) * r * 0.32f, z + cosf(a) * r * 0.32f}, {0.012f, 0.018f, 0.018f}, 6, 4); mb.M(M_PLAIN, {10, 10, 10, 255}, 0.9f); float b = a + PI / 5; mb.Ball({x - s * 0.018f, r + sinf(b) * r * 0.46f, z + cosf(b) * r * 0.46f}, {0.006f, 0.04f, 0.04f}, 8, 5); mb.M(burnt ? M_RUST : M_METAL, {150, 152, 156, 255}, 0.35f, true); }
}
