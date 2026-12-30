#include "MeshBuilder.h"
#include <cstring>

Mesh MeshData::Upload() const {
    Mesh m = {};
    m.vertexCount = VertexCount();
    m.triangleCount = m.vertexCount / 3;
    auto dup = [](const auto& v) {
        size_t bytes = v.size() * sizeof(v[0]);
        void* p = MemAlloc((unsigned)bytes);
        memcpy(p, v.data(), bytes);
        return p;
    };
    m.vertices = (float*)dup(pos);
    m.normals = (float*)dup(nrm);
    m.texcoords = (float*)dup(uv);
    m.texcoords2 = (float*)dup(uv2);
    m.colors = (unsigned char*)dup(col);
    UploadMesh(&m, false);
    // The GPU has its own copy now; free the CPU one.
    MemFree(m.vertices); MemFree(m.normals); MemFree(m.texcoords); MemFree(m.texcoords2); MemFree(m.colors);
    m.vertices = m.normals = m.texcoords = m.texcoords2 = nullptr;
    m.colors = nullptr;
    return m;
}

BoundingBox MeshData::Bounds() const {
    BoundingBox b{{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    for (size_t i = 0; i + 2 < pos.size(); i += 3) {
        Vector3 p{pos[i], pos[i + 1], pos[i + 2]};
        b.min = Vector3Min(b.min, p);
        b.max = Vector3Max(b.max, p);
    }
    return b;
}

// Metres covered by one repeat of each material's texture.
static const float kTile[M_COUNT] = {2.4f, 2.4f, 1.3f, 3, 2, 2, 1.8f, 2.4f, 3, 3.2f, 2.0f, 2.2f, 1.5f, 2, 1, 0.5f, 2, 2.2f, 0.3f, 0.16f, 0.7f, 0.4f, 1.4f, 0.4f, 1, 1};
float TileMetres(int m) { return kTile[m]; }

void MeshBuilder::Begin(Vector3 localCentre) {
    Key k{mat, 0, 0};
    if (cell > 0) {
        Vector3 w = XformPoint(localCentre, xf);
        k.cx = (int)floorf(w.x / cell);
        k.cz = (int)floorf(w.z / cell);
    }
    cur = &streams[k];
}

void MeshBuilder::Vert(Vector3 p, Vector3 n) {
    Vector3 w = XformPoint(p, xf);
    Vector3 wn = Norm(XformDir(n, xf));
    MeshData& d = *cur;
    d.pos.insert(d.pos.end(), {w.x, w.y, w.z});
    d.nrm.insert(d.nrm.end(), {wn.x, wn.y, wn.z});
    d.uv2.push_back(extra);
    d.uv2.push_back(std::clamp(rough, 0.04f, 0.99f) + (metal ? 1.0f : 0.0f));
    d.col.insert(d.col.end(), {tint.r, tint.g, tint.b, (unsigned char)(255 - (int)(Sat(glow) * 255))});
}

void MeshBuilder::TriN(Vector3 a, Vector3 b, Vector3 c, Vector3 na, Vector3 nb, Vector3 nc) {
    if (!cur) Begin(a);
    // Planar UVs from the dominant world axis, shared by the whole triangle.
    Vector3 A = XformPoint(a, xf), B = XformPoint(b, xf), C = XformPoint(c, xf);
    Vector3 fn = Vector3CrossProduct(B - A, C - A);
    float ax = fabsf(fn.x), ay = fabsf(fn.y), az = fabsf(fn.z);
    float s = uvScale / kTile[mat];
    auto put = [&](Vector3 w) {
        float u, v;
        if (ay >= ax && ay >= az) { u = w.x; v = w.z; }
        else if (ax >= az) { u = w.z; v = -w.y; }
        else { u = w.x; v = -w.y; }
        cur->uv.push_back(u * s);
        cur->uv.push_back(v * s);
    };
    Vert(a, na); put(A);
    Vert(b, nb); put(B);
    Vert(c, nc); put(C);
}
void MeshBuilder::Tri(Vector3 a, Vector3 b, Vector3 c) {
    Begin((a + b + c) * (1 / 3.0f));
    Vector3 n = Norm(Vector3CrossProduct(b - a, c - a));
    TriN(a, b, c, n, n, n);
}
void MeshBuilder::Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d) {
    Begin((a + c) * 0.5f);
    Vector3 n = Norm(Vector3CrossProduct(b - a, c - a));
    TriN(a, b, c, n, n, n);
    TriN(a, c, d, n, n, n);
}
void MeshBuilder::Card(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n, float s0, float s1) {
    Begin((a + c) * 0.5f); const float in = 0.01f; float keep = extra;
    auto put = [&](Vector3 p, float u, float v, float s) { extra = s; Vert(p, n); cur->uv.push_back(u); cur->uv.push_back(v); };
    put(a, in, in, s0); put(b, 1 - in, in, s0); put(c, 1 - in, 1 - in, s1); put(a, in, in, s0); put(c, 1 - in, 1 - in, s1); put(d, in, 1 - in, s1); extra = keep;
}
void MeshBuilder::Box(Vector3 c, Vector3 s) {
    Vector3 h = s * 0.5f;
    Vector3 v[8];
    for (int i = 0; i < 8; i++) v[i] = c + V3((i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y, (i & 4) ? h.z : -h.z);
    Begin(c);
    auto q = [&](int a, int b, int cc, int d, Vector3 n) { TriN(v[a], v[b], v[cc], n, n, n); TriN(v[a], v[cc], v[d], n, n, n); };
    q(4, 5, 7, 6, {0, 0, 1}); q(1, 0, 2, 3, {0, 0, -1});
    q(5, 1, 3, 7, {1, 0, 0}); q(0, 4, 6, 2, {-1, 0, 0});
    q(6, 7, 3, 2, {0, 1, 0}); q(0, 1, 5, 4, {0, -1, 0});
}
void MeshBuilder::Bevel(Vector3 c, Vector3 s, float b) { // box with rounded edges and smooth normals
    Vector3 h = s * 0.5f; float m = std::min(h.x, std::min(h.y, h.z)); b = std::min(b, m * 0.95f); if (b <= 0.0005f) { Box(c, s); return; }
    Begin(c); Vector3 in = h - V3(b, b, b); const int R = cell == 0 && m > 0.011f ? 2 : 1; // steps per half edge: finer on weapons and hand-held props
    const float* ih = &in.x; float t[10]; int n = 0; for (int i = 0; i <= R; i++) t[n++] = -1 + (float)i / R; for (int i = 0; i <= R; i++) t[n++] = (float)i / R + 0.0f; // -1..0 is the first rounding, 0..1 the second; the flat part lies between
    for (int ax = 0; ax < 3; ax++) for (int sg = -1; sg <= 1; sg += 2) {
        int u = (ax + 1) % 3, v = (ax + 2) % 3; Vector3 P[10][10], Q[10][10];
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
            float d[3]; d[ax] = (float)sg; d[u] = tanf(t[i] * PI / 4); d[v] = tanf(t[j] * PI / 4); Vector3 q = Norm({d[0], d[1], d[2]}); float k[3]; k[ax] = (float)sg * ih[ax]; k[u] = (i <= R ? -1 : 1) * ih[u]; k[v] = (j <= R ? -1 : 1) * ih[v];
            Q[i][j] = q; P[i][j] = c + V3(k[0], k[1], k[2]) + q * b;
        }
        for (int i = 0; i + 1 < n; i++) for (int j = 0; j + 1 < n; j++) { if (sg > 0) { TriN(P[i][j], P[i + 1][j], P[i + 1][j + 1], Q[i][j], Q[i + 1][j], Q[i + 1][j + 1]); TriN(P[i][j], P[i + 1][j + 1], P[i][j + 1], Q[i][j], Q[i + 1][j + 1], Q[i][j + 1]); } else { TriN(P[i][j], P[i + 1][j + 1], P[i + 1][j], Q[i][j], Q[i + 1][j + 1], Q[i + 1][j]); TriN(P[i][j], P[i][j + 1], P[i + 1][j + 1], Q[i][j], Q[i][j + 1], Q[i + 1][j + 1]); } }
    }
}
void MeshBuilder::Wedge(Vector3 c, Vector3 s) {
    Vector3 h = s * 0.5f;
    Vector3 a = c + V3(-h.x, -h.y, h.z), b = c + V3(h.x, -h.y, h.z);
    Vector3 d = c + V3(-h.x, -h.y, -h.z), e = c + V3(h.x, -h.y, -h.z);
    Vector3 f = c + V3(-h.x, h.y, -h.z), g = c + V3(h.x, h.y, -h.z);
    Quad(a, b, g, f); Quad(e, d, f, g); Tri(b, e, g); Tri(d, a, f); Quad(d, e, b, a);
}
void MeshBuilder::Surface(int nu, int nv, const std::function<Vector3(float, float)>& f, const std::function<Color(float, float)>& col, bool sheet) {
    std::vector<Vector3> P((nu + 1) * (nv + 1)), N(P.size()); std::vector<Color> C(P.size(), tint); const float e = 0.0015f;
    auto normal = [&](float u, float v) { float v0 = std::max(v - e, 0.0f), v1 = std::min(v + e, 1.0f); return Vector3CrossProduct((f(u + e, v) - f(u - e, v)) * (1 / e), (f(u, v1) - f(u, v0)) * (1 / e)); };
    Vector3 mid{0, 0, 0}; for (int i = 0; i < 8; i++) mid = mid + f(i / 8.0f, 0.5f) * 0.125f;
    float around = 0, along = 0; for (int i = 0; i < 16; i++) { around += Dist(f(i / 16.0f, 0.5f), f((i + 1) / 16.0f, 0.5f)); along += Dist(f(0.25f, i / 16.0f), f(0.25f, (i + 1) / 16.0f)); }
    float tu = uvScale * around / kTile[mat], tv = uvScale * along / kTile[mat]; if (!sheet) tu = std::max(1.0f, roundf(tu)); // whole repeats: no seam
    auto uv = [&](size_t k) { return Vector2{(k % (nu + 1)) * tu / nu, (k / (nu + 1)) * tv / nv}; };
    float sign = 0; for (int i = 0; i < 8; i++) sign += Dot(Norm(normal(i / 8.0f, 0.5f)), Norm(f(i / 8.0f, 0.5f) - mid)); sign = sign < 0 ? -1.0f : 1.0f;
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, v = (float)j / nv; size_t k = j * (nu + 1) + i; P[k] = f(u, v); Vector3 n = normal(u, v);
        if (!(Len(n) > 1e-4f)) n = normal(u, v < 0.5f ? v + 0.02f : v - 0.02f); // a pole: look just beside it
        if (!(Len(n) > 1e-6f)) n = (P[k] - mid) * sign; N[k] = Norm(n * (sign * 100 / std::max(Len(n), 1e-6f))); if (col) C[k] = col(u, v);
    }
    BeginAt(mid);
    auto tri = [&](size_t a, size_t b, size_t c) {
        Vector3 g = Vector3CrossProduct(P[b] - P[a], P[c] - P[a]); if (!(Len(g) > 1e-10f)) return; if (Dot(g, N[a] + N[b] + N[c]) < 0) std::swap(b, c);
        Vector3 p[3]{P[a], P[b], P[c]}, n[3]{N[a], N[b], N[c]}; Color q[3]{C[a], C[b], C[c]}; Vector2 t[3]{uv(a), uv(b), uv(c)}; TriC(p, n, q, t);
        if (sheet) { Vector3 p2[3]{P[a], P[c], P[b]}, n2[3]{Neg(N[a]), Neg(N[c]), Neg(N[b])}; Color q2[3]{C[a], C[c], C[b]}; Vector2 t2[3]{t[0], uv(c), uv(b)}; TriC(p2, n2, q2, t2); }
    };
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { size_t a = j * (nu + 1) + i, b = a + 1, c = a + nu + 1, d = c + 1; tri(a, b, d); tri(a, d, c); }
}
void MeshBuilder::Cyl(Vector3 a, Vector3 b, float ra, float rb, int seg, bool caps) {
    Vector3 ax = Norm(b - a);
    Vector3 u = Norm(Vector3CrossProduct(fabsf(ax.y) < 0.95f ? V3(0, 1, 0) : V3(1, 0, 0), ax));
    Vector3 w = Vector3CrossProduct(ax, u);
    Begin((a + b) * 0.5f);
    float slope = (ra - rb) / std::max(Dist(a, b), 1e-4f);
    for (int i = 0; i < seg; i++) {
        float t0 = 2 * PI * i / seg, t1 = 2 * PI * (i + 1) / seg;
        Vector3 d0 = u * cosf(t0) + w * sinf(t0), d1 = u * cosf(t1) + w * sinf(t1);
        Vector3 n0 = Norm(d0 + ax * slope), n1 = Norm(d1 + ax * slope);
        TriN(a + d0 * ra, a + d1 * ra, b + d1 * rb, n0, n1, n1);
        TriN(a + d0 * ra, b + d1 * rb, b + d0 * rb, n0, n1, n0);
        if (caps) {
            Vector3 na = Neg(ax);
            if (ra > 0.001f) TriN(a, a + d1 * ra, a + d0 * ra, na, na, na);
            if (rb > 0.001f) TriN(b, b + d0 * rb, b + d1 * rb, ax, ax, ax);
        }
    }
}
void MeshBuilder::Ball(Vector3 c, Vector3 r, int seg, int rings) {
    Begin(c);
    auto P = [&](int i, int j) {
        float a = 2 * PI * i / seg, b = PI * j / rings;
        return V3(sinf(b) * cosf(a), cosf(b), sinf(b) * sinf(a));
    };
    auto nrm = [&](Vector3 d) { return Norm(V3(d.x / r.x, d.y / r.y, d.z / r.z)); };
    for (int j = 0; j < rings; j++) for (int i = 0; i < seg; i++) {
        Vector3 a = P(i, j), b = P(i + 1, j), d = P(i, j + 1), e = P(i + 1, j + 1);
        if (j > 0) TriN(c + a * r, c + b * r, c + e * r, nrm(a), nrm(b), nrm(e));
        if (j < rings - 1) TriN(c + a * r, c + e * r, c + d * r, nrm(a), nrm(e), nrm(d));
    }
}
void MeshBuilder::Capsule(Vector3 a, Vector3 b, float ra, float rb, int seg) {
    Cyl(a, b, ra, rb, seg, false);
    Ball(a, {ra, ra, ra}, seg, 6);
    Ball(b, {rb, rb, rb}, seg, 6);
}
void MeshBuilder::Rock(Vector3 c, Vector3 r, uint32_t seed) {
    Begin(c);
    const int S = 8, N = 6;
    Vector3 p[S + 1][N + 1];
    Rng g(seed);
    for (int j = 0; j <= N; j++) for (int i = 0; i <= S; i++) {
        float a = 2 * PI * i / S, b = PI * j / N;
        float k = g.R(0.78f, 1.12f);
        if (j == 0 || j == N) k = 0.9f;
        p[i][j] = c + V3(sinf(b) * cosf(a) * r.x, cosf(b) * r.y, sinf(b) * sinf(a) * r.z) * k;
    }
    for (int j = 0; j <= N; j++) p[S][j] = p[0][j];
    for (int j = 0; j < N; j++) for (int i = 0; i < S; i++) {
        auto t = [&](Vector3 A, Vector3 B, Vector3 C) {
            Vector3 n = Norm(Vector3CrossProduct(B - A, C - A));
            TriN(A, B, C, n, n, n);
        };
        if (j > 0) t(p[i][j], p[i + 1][j], p[i + 1][j + 1]);
        if (j < N - 1) t(p[i][j], p[i + 1][j + 1], p[i][j + 1]);
    }
}
void MeshBuilder::Torus(Vector3 c, Vector3 axis, float R, float r, int seg, int sides) {
    axis = Norm(axis);
    Vector3 u = Norm(Vector3CrossProduct(fabsf(axis.y) < 0.95f ? V3(0, 1, 0) : V3(1, 0, 0), axis));
    Vector3 w = Vector3CrossProduct(axis, u);
    Begin(c);
    auto N = [&](int i, int j) {
        float a = 2 * PI * i / seg, b = 2 * PI * j / sides;
        return (u * cosf(a) + w * sinf(a)) * cosf(b) + axis * sinf(b);
    };
    auto P = [&](int i, int j) {
        float a = 2 * PI * i / seg;
        return c + (u * cosf(a) + w * sinf(a)) * R + N(i, j) * r;
    };
    for (int i = 0; i < seg; i++) for (int j = 0; j < sides; j++) {
        TriN(P(i, j), P(i + 1, j), P(i + 1, j + 1), N(i, j), N(i + 1, j), N(i + 1, j + 1));
        TriN(P(i, j), P(i + 1, j + 1), P(i, j + 1), N(i, j), N(i + 1, j + 1), N(i, j + 1));
    }
}
void MeshBuilder::Lathe(Vector3 base, const std::vector<Vector2>& pr, int seg) {
    Begin(base);
    for (size_t k = 0; k + 1 < pr.size(); k++) {
        Vector2 a = pr[k], b = pr[k + 1];
        Vector2 e{b.x - a.x, b.y - a.y};
        float l = std::max(sqrtf(e.x * e.x + e.y * e.y), 1e-5f);
        float nr = e.y / l, ny = -e.x / l;
        for (int i = 0; i < seg; i++) {
            float t0 = 2 * PI * i / seg, t1 = 2 * PI * (i + 1) / seg;
            Vector3 d0{cosf(t0), 0, sinf(t0)}, d1{cosf(t1), 0, sinf(t1)};
            Vector3 n0 = d0 * nr + V3(0, ny, 0), n1 = d1 * nr + V3(0, ny, 0);
            Vector3 A0 = base + d0 * a.x + V3(0, a.y, 0), A1 = base + d1 * a.x + V3(0, a.y, 0);
            Vector3 B0 = base + d0 * b.x + V3(0, b.y, 0), B1 = base + d1 * b.x + V3(0, b.y, 0);
            if (a.x > 1e-4f) TriN(A0, B1, A1, n0, n1, n1);
            if (b.x > 1e-4f) TriN(A0, B0, B1, n0, n0, n1);
        }
    }
}
