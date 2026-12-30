#include "TextureFactory.h"
#include "ScanLibrary.h"

namespace {
const int N = 1024;

uint32_t Hash(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 1274126177u;
    h = (h ^ (h >> 13)) * 1103515245u;
    return h ^ (h >> 16);
}
float H01(int x, int y, uint32_t s) { return (Hash(x, y, s) & 0xFFFF) / 65535.0f; }
int Wrap(int a, int p) { a %= p; return a < 0 ? a + p : a; }

// Tileable value noise: u,v in 0..1, p = lattice cells across the tile.
float Noise(float u, float v, int p, uint32_t s) {
    float x = u * p, y = v * p;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = Smooth(x - ix), fy = Smooth(y - iy);
    int x0 = Wrap(ix, p), x1 = Wrap(ix + 1, p), y0 = Wrap(iy, p), y1 = Wrap(iy + 1, p);
    return Mix(Mix(H01(x0, y0, s), H01(x1, y0, s), fx), Mix(H01(x0, y1, s), H01(x1, y1, s), fx), fy);
}
float Fbm(float u, float v, int p, int oct, uint32_t s) {
    float a = 0.5f, r = 0, t = 0;
    for (int i = 0; i < oct; i++) { r += a * Noise(u, v, p, s + i); t += a; a *= 0.5f; p *= 2; }
    return r / t;
}
// Tileable cellular noise: distance to nearest point (x) and gap to the second (y).
Vector2 Cell(float u, float v, int p, uint32_t s) {
    float x = u * p, y = v * p;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float d1 = 9, d2 = 9;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int cx = Wrap(ix + i, p), cy = Wrap(iy + j, p);
        float px = ix + i + H01(cx, cy, s), py = iy + j + H01(cx, cy, s + 9);
        float d = sqrtf((px - x) * (px - x) + (py - y) * (py - y));
        if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
    return {d1, d2 - d1};
}
float Step(float a, float b, float x) { return Smooth((x - a) / (b - a)); }
// Distance to the nearest edge of a repeating cell, 0 at the edge.
float EdgeDist(float x) { x -= floorf(x); return std::min(x, 1 - x); }

struct Px { Vector3 c; float rough, h; };
Vector3 Rgb(int r, int g, int b) { return {r / 255.0f, g / 255.0f, b / 255.0f}; }

Px Sample(int m, float u, float v) {
    switch (m) {
    case M_CONCRETE: {
        float f = Fbm(u, v, 4, 6, 11), g = Fbm(u, v, 32, 3, 12), st = Fbm(u, v * 0.25f, 16, 3, 13);
        Vector2 cr = Cell(u + f * 0.06f, v + g * 0.03f, 3, 14);
        float crack = 1 - Step(0.0f, 0.022f, cr.y);
        crack *= Step(0.45f, 0.62f, Fbm(u, v, 3, 2, 15));
        float pit = Step(0.72f, 0.82f, g);
        float k = 0.62f + 0.35f * f - 0.16f * st - 0.35f * crack - 0.14f * pit;
        return {Rgb(158, 156, 150) * k, 0.86f - 0.12f * f, 0.5f + 0.18f * f - 0.35f * crack - 0.2f * pit};
    }
    case M_PANEL: {
        float ex = EdgeDist(u * 2), ey = EdgeDist(v * 2);
        float seam = Step(0.006f, 0.02f, std::min(ex, ey));
        float f = Fbm(u, v, 6, 5, 21), drip = Fbm(u, v * 0.12f, 24, 3, 22);
        float bx = std::min(fabsf(ex - 0.06f), 1.0f), by = std::min(fabsf(ey - 0.06f), 1.0f);
        float bolt = 1 - Step(0.008f, 0.014f, sqrtf(bx * bx + by * by));
        float k = 0.68f + 0.26f * f - 0.22f * drip * drip;
        return {Rgb(150, 152, 152) * (k * Mix(0.35f, 1, seam) * (1 - 0.4f * bolt)), 0.78f - 0.1f * f, 0.45f * seam + 0.1f * f - 0.2f * bolt + 0.2f};
    }
    case M_BRICK: {
        const int rows = 16, cols = 6;
        float y = v * rows; int r = (int)floorf(y);
        float x = u * cols + (r & 1) * 0.5f; int c = (int)floorf(x);
        float ex = EdgeDist(x) * 2.4f / cols, ey = EdgeDist(y) * 2.4f / rows; // metres
        float f = Fbm(u, v, 24, 4, 31);
        float body = Step(0.006f, 0.017f, std::min(ex, ey) + (f - 0.5f) * 0.012f);
        float id = H01(Wrap(c, cols), Wrap(r, rows), 33);
        Vector3 b = Mix(Rgb(108, 58, 44), Rgb(146, 86, 62), id);
        if (id > 0.86f) b = Rgb(74, 52, 48);
        b = b * (0.7f + 0.5f * f);
        Vector3 mortar = Rgb(120, 114, 106) * (0.6f + 0.4f * f);
        float soot = 0.72f + 0.28f * Fbm(u, v, 3, 4, 34);
        return {Mix(mortar, b, body) * soot, 0.88f - 0.08f * id, 0.2f + 0.5f * body + 0.18f * f * body + 0.08f * id};
    }
    case M_ASPHALT: {
        float g = Noise(u, v, 180, 41), g2 = Noise(u, v, 90, 42), f = Fbm(u, v, 4, 5, 43);
        Vector2 cr = Cell(u + f * 0.08f, v + f * 0.05f, 4, 44);
        float crack = (1 - Step(0, 0.018f, cr.y)) * Step(0.42f, 0.6f, Fbm(u, v, 3, 2, 45));
        float k = 0.55f + 0.3f * g * g2 + 0.3f * f - 0.3f * crack;
        return {Rgb(82, 82, 86) * k, 0.9f - 0.22f * f, 0.4f + 0.2f * g + 0.15f * g2 - 0.35f * crack};
    }
    case M_METAL: {
        float br = Fbm(u * 0.25f, v, 64, 3, 51), f = Fbm(u, v, 5, 5, 52);
        float scr = Step(0.77f, 0.8f, Noise(u * 0.3f + v * 0.05f, v, 110, 53)) * Step(0.5f, 0.7f, Noise(u, v, 7, 54));
        float k = 0.78f + 0.2f * br + 0.14f * scr - 0.18f * f;
        return {Rgb(176, 178, 182) * k, 0.62f + 0.3f * f - 0.12f * scr, 0.5f + 0.05f * br - 0.05f * scr + 0.05f * f};
    }
    case M_RUST: {
        float f = Fbm(u, v, 5, 6, 61), g = Fbm(u, v, 26, 4, 62), dr = Fbm(u, v * 0.15f, 20, 3, 63);
        float r = Step(0.36f, 0.62f, f * 0.7f + dr * 0.4f);
        Vector3 paint = Rgb(118, 122, 118) * (0.75f + 0.3f * g);
        Vector3 rust = Mix(Rgb(84, 44, 26), Rgb(156, 86, 42), g) * (0.6f + 0.5f * f);
        return {Mix(paint, rust, r), Mix(0.55f, 0.95f, r), 0.55f - 0.16f * r + 0.22f * g * r};
    }
    case M_WOOD: {
        float y = v * 6; int r = (int)floorf(y);
        float ey = EdgeDist(y), id = H01(0, Wrap(r, 6), 71);
        float gr = Fbm(u * 0.5f + id, v, 72, 3, 72), f = Fbm(u, v, 5, 4, 73);
        float ring = 0.5f + 0.5f * sinf((v * 60 + 5 * Noise(u, v, 4, 74)) * 2 * PI * 0.5f);
        float seam = Step(0.012f, 0.05f, ey);
        float k = (0.55f + 0.38f * gr + 0.08f * ring + 0.15f * f) * (0.75f + 0.35f * id);
        return {Rgb(146, 108, 74) * (k * Mix(0.3f, 1, seam)), 0.82f, 0.25f + 0.4f * seam + 0.2f * gr};
    }
    case M_GROUND: {
        float f = Fbm(u, v, 4, 6, 81), g = Fbm(u, v, 40, 3, 82), bl = Noise(u, v, 170, 83);
        Vector2 st = Cell(u, v, 22, 84);
        float leaf = Step(0.32f, 0.2f, st.x) * Step(0.55f, 0.7f, Noise(u, v, 11, 85));
        Vector3 soil = Mix(Rgb(62, 48, 36), Rgb(92, 76, 56), g);
        Vector3 moss = Mix(Rgb(48, 62, 34), Rgb(84, 94, 50), bl);
        Vector3 c = Mix(soil, moss, Step(0.42f, 0.6f, f));
        c = Mix(c, Rgb(112, 74, 40) * (0.6f + 0.6f * bl), leaf * 0.8f);
        return {c * (0.72f + 0.4f * g), 0.95f, 0.3f + 0.3f * g + 0.15f * bl + 0.15f * leaf};
    }
    case M_SNOW: {
        float f = Fbm(u, v, 5, 5, 91), g = Noise(u, v, 200, 92), d = Fbm(u, v * 0.4f, 12, 4, 93);
        return {Mix(Rgb(196, 208, 224), Rgb(240, 244, 250), f) * (0.9f + 0.1f * d), 0.72f - 0.3f * g * g, 0.4f + 0.3f * d + 0.05f * g};
    }
    case M_ROCK: {
        float w = Fbm(u, v, 4, 5, 101);
        Vector2 c = Cell(u + w * 0.15f, v + w * 0.15f, 5, 102), c2 = Cell(u, v + w * 0.1f, 14, 103);
        float g = Fbm(u, v, 30, 3, 104);
        float h = 0.25f + 0.35f * Step(0, 0.3f, c.y) + 0.15f * Step(0, 0.25f, c2.y) + 0.25f * w;
        return {Mix(Rgb(82, 82, 86), Rgb(140, 136, 128), w * 0.6f + g * 0.4f) * (0.55f + 0.55f * h), 0.9f, h + 0.08f * g};
    }
    case M_TILE: {
        float ex = EdgeDist(u * 8), ey = EdgeDist(v * 8);
        int cx = (int)(u * 8), cy = (int)(v * 8);
        float b = Step(0.02f, 0.06f, std::min(ex, ey)), id = H01(cx, cy, 111), f = Fbm(u, v, 5, 5, 112);
        float grime = Step(0.5f, 0.8f, f);
        Vector3 c = Rgb(206, 212, 208) * (0.88f + 0.12f * id - 0.18f * grime);
        return {Mix(Rgb(96, 94, 88), c, b), Mix(0.9f, 0.22f + 0.4f * grime, b), 0.2f + 0.5f * b};
    }
    case M_PLASTER: {
        float f = Fbm(u, v, 4, 6, 121), g = Fbm(u, v, 48, 3, 122), dr = Fbm(u, v * 0.1f, 18, 3, 123);
        float peel = Step(0.63f, 0.67f, f);
        Vector3 c = Mix(Rgb(178, 172, 158) * (0.82f + 0.2f * g - 0.22f * dr), Rgb(112, 100, 88) * (0.7f + 0.4f * g), peel);
        return {c, 0.92f, 0.6f - 0.25f * peel + 0.1f * g};
    }
    case M_FOLIAGE: {
        float g = Noise(u, v, 60, 131), f = Fbm(u, v, 6, 4, 132);
        return {Mix(Rgb(38, 56, 34), Rgb(86, 104, 56), g * 0.6f + f * 0.4f), 0.85f, 0.3f + 0.6f * g};
    }
    case M_GRATE: {
        float ex = EdgeDist(u * 12), ey = EdgeDist(v * 3), f = Fbm(u, v, 6, 4, 141);
        float bar = std::max(Step(0.22f, 0.3f, ex), Step(0.44f, 0.47f, ey));
        bar = std::max(1 - Step(0.18f, 0.25f, ex), 1 - Step(0.03f, 0.05f, ey));
        return {Rgb(134, 136, 138) * (Mix(0.08f, 0.9f, bar) * (0.7f + 0.4f * f)), Mix(1.0f, 0.55f, bar), bar * 0.8f};
    }
    case M_CLOTH: {
        float a = sinf(u * 2 * PI * 64), b = sinf(v * 2 * PI * 64), f = Fbm(u, v, 5, 5, 151);
        float w = 0.5f + 0.25f * a * b + 0.15f * a;
        return {Rgb(220, 218, 214) * (0.66f + 0.18f * w + 0.22f * f), 0.95f, 0.3f + 0.25f * w + 0.35f * f};
    }
    case M_PAVING: {
        float y = v * 4; int r = (int)floorf(y);
        float x = u * 3 + (r & 1) * 0.5f; int c = (int)floorf(x);
        float e = std::min(EdgeDist(x) * 0.66f, EdgeDist(y) * 0.5f), f = Fbm(u, v, 12, 5, 161);
        float b = Step(0.006f, 0.022f, e + (f - 0.5f) * 0.01f), id = H01(Wrap(c, 3), Wrap(r, 4), 162);
        return {Rgb(134, 132, 128) * (Mix(0.3f, 0.72f + 0.3f * id, b) * (0.7f + 0.4f * f)), 0.84f - 0.15f * id, 0.15f + 0.5f * b + 0.1f * id + 0.1f * f};
    }
    case M_MARBLE: {
        float ex = EdgeDist(u * 2), ey = EdgeDist(v * 2), w = Fbm(u, v, 3, 6, 181), w2 = Fbm(u, v, 5, 5, 182);
        float seam = Step(0.003f, 0.009f, std::min(ex, ey)), vein = 1 - Step(0.0f, 0.035f, fabsf(w - 0.5f)), fine = 1 - Step(0.0f, 0.02f, fabsf(w2 - 0.46f));
        Vector3 c = Mix(Rgb(158, 156, 158), Rgb(206, 202, 196), Fbm(u, v, 4, 4, 183)); c = Mix(c, Rgb(92, 88, 90), vein * 0.55f + fine * 0.25f);
        return {c * Mix(0.45f, 1, seam), Mix(0.8f, 0.24f + 0.12f * w2, seam), 0.2f + 0.5f * seam};
    }
    case M_GUNMETAL: { // blued steel: fine grain, handling scratches, worn patches
        float g = Noise(u, v, 512, 201), f = Fbm(u, v, 5, 5, 202), br = Fbm(u * 0.12f, v, 200, 2, 203);
        float s1 = Step(0.80f, 0.86f, Noise(u * 0.25f + v * 0.4f, v, 150, 204)) * Step(0.52f, 0.7f, Noise(u, v, 9, 205)), s2 = Step(0.83f, 0.88f, Noise(u + v * 0.2f, v * 0.3f, 170, 206)) * Step(0.55f, 0.75f, Noise(u, v, 7, 207));
        float wear = Step(0.60f, 0.78f, f) * (0.4f + 0.6f * g), k = 0.72f + 0.10f * g + 0.10f * br + 0.22f * wear + 0.30f * std::max(s1, s2) - 0.16f * Step(0.4f, 0.2f, f);
        return {Rgb(214, 216, 220) * k, Sat(0.60f + 0.22f * f + 0.12f * g - 0.22f * wear - 0.2f * std::max(s1, s2)), 0.5f + 0.05f * g - 0.12f * std::max(s1, s2)};
    }
    case M_POLYMER: { // moulded grip texture
        Vector2 c = Cell(u, v, 72, 211); float d = Step(0.55f, 0.15f, c.x), f = Fbm(u, v, 5, 4, 212), g = Noise(u, v, 400, 213), sm = Step(0.62f, 0.72f, f);
        return {Rgb(206, 208, 210) * (0.78f + 0.16f * d * (1 - sm) + 0.08f * g + 0.10f * sm), 0.88f - 0.22f * sm - 0.08f * g, 0.35f + 0.4f * d * (1 - 0.7f * sm)};
    }
    case M_WALNUT: {
        float w = Fbm(u, v * 0.3f, 6, 4, 221), r = 0.5f + 0.5f * sinf((u * 26 + w * 7) * PI), g = Fbm(u, v * 0.08f, 220, 2, 222);
        return {Rgb(168, 142, 122) * (0.6f + 0.25f * r + 0.3f * g), 0.62f, 0.5f + 0.2f * g};
    }
    case M_LEATHER: { Vector2 c = Cell(u, v, 46, 231); float f = Fbm(u, v, 5, 5, 232), e = Step(0, 0.22f, c.y); return {Rgb(190, 184, 178) * (0.6f + 0.25f * e + 0.25f * f), 0.7f - 0.15f * f, 0.3f + 0.45f * e}; }
    case M_BARK: { float w = Fbm(u, v, 5, 4, 241); Vector2 c = Cell(u + w * 0.1f, v * 0.5f + w * 0.1f, 9, 242); float e = Step(0, 0.3f, c.y), g = Fbm(u, v, 40, 3, 243); return {Rgb(134, 116, 100) * (0.35f + 0.5f * e + 0.25f * g), 0.95f, 0.15f + 0.6f * e + 0.2f * g}; }
    case M_HESSIAN: { float a = fabsf(sinf(u * PI * 60)), b = fabsf(sinf(v * PI * 60)), f = Fbm(u, v, 6, 4, 251), t = std::max(a, b); return {Rgb(176, 160, 132) * (0.45f + 0.35f * t + 0.3f * f), 0.95f, 0.2f + 0.6f * t}; }
    default: {
        float f = Fbm(u, v, 8, 4, 171);
        return {V3(1, 1, 1) * (0.9f + 0.1f * f), 0.8f, 0.5f + 0.05f * f};
    }
    }
}
const float kBump[M_COUNT] = {2.2f, 3, 4, 3, 0.8f, 2.5f, 2.5f, 4, 2, 6, 2.2f, 2, 3, 0.4f, 4, 1.6f, 3.5f, 1.2f, 1.2f, 3, 2, 3.5f, 6, 3, 1, 1};

unsigned char B(float v) { return (unsigned char)(Sat(v) * 255); }

void Make(int m, Image& alb, Image& nor) {
    std::vector<float> h(N * N);
    auto* a = (unsigned char*)MemAlloc(N * N * 4);
    auto* n = (unsigned char*)MemAlloc(N * N * 4);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        Px p = Sample(m, (x + 0.5f) / N, (y + 0.5f) / N);
        int i = y * N + x;
        h[i] = p.h;
        a[i * 4] = B(p.c.x); a[i * 4 + 1] = B(p.c.y); a[i * 4 + 2] = B(p.c.z); a[i * 4 + 3] = B(p.rough);
    }
    auto H = [&](int x, int y) { return h[Wrap(y, N) * N + Wrap(x, N)]; };
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float dx = (H(x + 1, y) - H(x - 1, y)) * kBump[m], dy = (H(x, y + 1) - H(x, y - 1)) * kBump[m];
        Vector3 v = Norm(V3(-dx, -dy, 1));
        float around = (H(x + 4, y) + H(x - 4, y) + H(x, y + 4) + H(x, y - 4)) * 0.25f;
        int i = (y * N + x) * 4;
        n[i] = B(v.x * 0.5f + 0.5f); n[i + 1] = B(v.y * 0.5f + 0.5f); n[i + 2] = B(H(x, y));
        n[i + 3] = B(1 - std::max(0.0f, around - H(x, y)) * 1.6f);
    }
    alb = {a, N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    nor = {n, N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}

// Cut-out plants. Alpha is coverage; the shader gives them a fixed roughness. v runs from the root to the tip.
void MakePlant(bool grass, Image& alb, Image& nor) {
    std::vector<Vector3> col(N * N, grass ? Rgb(96, 104, 58) : Rgb(48, 66, 42)); std::vector<float> cov(N * N, 0), tilt(N * N, 0); Rng r(grass ? 901 : 902);
    auto stroke = [&](float x0, float y0, float x1, float y1, float w0, float w1, float bend, Vector3 c) { // tapering, curved
        int n = (int)(Dist({x0, y0, 0}, {x1, y1, 0}) * N * 1.3f) + 2; float dx = x1 - x0, dy = y1 - y0;
        for (int i = 0; i <= n; i++) {
            float t = (float)i / n, b = bend * t * t, x = (x0 + dx * t - dy * b) * N, y = (y0 + dy * t + dx * b) * N, w = Mix(w0, w1, t) * N;
            for (int py = (int)(y - w - 1); py <= (int)(y + w + 1); py++) for (int px = (int)(x - w - 1); px <= (int)(x + w + 1); px++) {
                if (px < 0 || py < 0 || px >= N || py >= N) continue; float d = sqrtf((px + 0.5f - x) * (px + 0.5f - x) + (py + 0.5f - y) * (py + 0.5f - y)), a = Sat(w - d + 0.5f); int k = py * N + px;
                if (a > cov[k] || a > 0.8f) { cov[k] = std::max(cov[k], a); col[k] = c * (0.7f + 0.5f * t) * (1.05f - 0.35f * d / std::max(w, 0.5f)); tilt[k] = (px + 0.5f - x) / std::max(w, 0.6f); }
            }
        }
    };
    if (grass) for (int i = 0; i < 46; i++) { float x = r.R(0.12f, 0.88f), h = r.R(0.45f, 0.97f), dry = r.F(); stroke(x, 0, std::clamp(x + r.R(-0.16f, 0.16f), 0.04f, 0.96f), h, r.R(0.007f, 0.012f), 0.0012f, r.R(-0.25f, 0.25f), Mix(Rgb(92, 112, 52), Rgb(158, 140, 84), dry * dry) * r.R(0.7f, 1.1f)); }
    else {
        auto twig = [&](float x0, float y0, float x1, float y1, float len) {
            stroke(x0, y0, x1, y1, 0.0045f, 0.0018f, 0, Rgb(86, 66, 48)); int n = (int)(Dist({x0, y0, 0}, {x1, y1, 0}) * 190); float an = atan2f(y1 - y0, x1 - x0);
            for (int i = 0; i < n; i++) { float t = (i + r.F()) / n; for (float s : {-1.0f, 1.0f}) { float a = an + s * r.R(0.55f, 1.05f), l = len * r.R(0.75f, 1.1f) * (1 - 0.45f * t), x = Mix(x0, x1, t), y = Mix(y0, y1, t); stroke(x, y, x + cosf(a) * l, y + sinf(a) * l, 0.0024f, 0.0010f, s * 0.15f, Mix(Rgb(38, 62, 40), Rgb(98, 122, 70), r.F() * 0.5f + 0.4f * t) * r.R(0.75f, 1.1f)); } }
        };
        for (int i = 0; i < 9; i++) for (float s : {-1.0f, 1.0f}) { float y = 0.06f + i * 0.095f, l = 0.43f * (1 - i * 0.085f) * r.R(0.85f, 1.05f); twig(0.5f, y, 0.5f + s * l, std::min(0.97f, y + l * 0.62f), 0.075f); }
        twig(0.5f, 0, 0.5f, 0.98f, 0.085f);
    }
    auto* a = (unsigned char*)MemAlloc(N * N * 4); auto* n = (unsigned char*)MemAlloc(N * N * 4);
    for (int i = 0; i < N * N; i++) { a[i * 4] = B(col[i].x); a[i * 4 + 1] = B(col[i].y); a[i * 4 + 2] = B(col[i].z); a[i * 4 + 3] = B(cov[i]); n[i * 4] = B(0.5f + 0.3f * tilt[i]); n[i * 4 + 1] = 128; n[i * 4 + 2] = 128; n[i * 4 + 3] = 255; }
    alb = {a, N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8}; nor = {n, N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}
// Scanned replacement for each material; nullptr where the generated one is meant to be used.
const char* const kScan[M_COUNT] = {"concrete", "panel", "brick", "asphalt", "metal", "rust", "wood", "ground", "snow", "rock", "tile", "plaster", nullptr, nullptr, nullptr, "cloth", "paving", "marble", nullptr, nullptr, "walnut", "leather", "bark", "hessian", nullptr, nullptr};

// Tiles: 0 smoke, 1 soft glow, 2 spark, 3 star flash, 4 ring, 5 bullet hole, 6 scorch, 7 blood,
//        8 snowflake, 9 leaf, 10 shard, 11 streak, 12 dust, 13 fire, 14 ripple, 15 solid
Image MakeAtlas() {
    const int T = 256, W = T * 4;
    auto* d = (unsigned char*)MemAlloc(W * W * 4);
    for (int t = 0; t < 16; t++) for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) {
        float u = (x + 0.5f) / T, v = (y + 0.5f) / T, dx = u * 2 - 1, dy = v * 2 - 1;
        float r = sqrtf(dx * dx + dy * dy), an = atan2f(dy, dx);
        float f = Fbm(u, v, 4, 5, 300 + t), al = 0, l = 1, soft = Smooth(1 - r);
        switch (t) {
        case 0: al = Step(0.12f, 0.75f, soft * (0.35f + 1.1f * f)); l = 0.65f + 0.5f * f; break;
        case 1: al = soft * soft; break;
        case 2: al = powf(Sat(1 - r), 3) * 1.4f; break;
        case 3: { float s = 0.35f + 0.65f * powf(fabsf(cosf(an * 2.5f + 0.6f)), 5); al = Smooth((s * (0.75f + 0.5f * f) - r) * 2.2f); break; }
        case 4: al = Smooth(1 - fabsf(r - 0.82f) / 0.14f); break;
        case 5: { float s = r + (f - 0.5f) * 0.25f; al = 1 - Step(0.4f, 0.72f, s); l = Mix(0.03f, 0.55f, Step(0.16f, 0.36f, s)); break; }
        case 6: al = Step(0.15f, 0.7f, soft * (0.5f + f)); l = 0.05f + 0.12f * f; break;
        case 7: { float s = r + (f - 0.5f) * 1.1f + 0.12f * sinf(an * 7); al = 1 - Step(0.42f, 0.55f, s); l = 0.5f + 0.4f * f; break; }
        case 8: al = Smooth(1 - r) ; break;
        case 9: al = 1 - Step(0.75f, 0.85f, fabsf(dx) * 1.0f + dy * dy * 1.6f); l = 0.7f + 0.3f * f; break;
        case 10: al = (fabsf(dx) * 1.5f + fabsf(dy + dx * 0.4f) < 0.8f) ? 1.0f : 0.0f; l = 0.6f + 0.4f * f; break;
        case 11: al = Smooth(1 - fabsf(dx)) * Smooth(1 - fabsf(dy)); al *= al; break;
        case 12: al = soft * (0.3f + 0.7f * f) * 0.8f; break;
        case 13: al = Step(0.2f, 0.62f, soft * (0.25f + 1.4f * f)); l = 0.6f + 0.6f * f; break;
        case 14: al = Smooth(1 - fabsf(r - 0.7f) / 0.1f) + 0.5f * Smooth(1 - fabsf(r - 0.4f) / 0.08f); break;
        default: al = 1; break;
        }
        int i = ((t / 4 * T + y) * W + (t % 4) * T + x) * 4;
        d[i] = d[i + 1] = d[i + 2] = B(l);
        d[i + 3] = B(al);
    }
    return {d, W, W, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}
} // namespace

void TextureFactory::Generate(bool half) {
    LoadParallel(M_COUNT + 1, [&](int i) {
        if (i == M_COUNT) { atlasImg = MakeAtlas(); return; }
        if (kScan[i]) {
            std::string p = Paths::Asset(std::string("textures/") + kScan[i]); albedoImg[i] = LoadSurfaceImage(p + "_a.png", half); normalImg[i] = LoadSurfaceImage(p + "_n.png", half);
            if (albedoImg[i].data && normalImg[i].data) { scanned[i] = true; return; }
            if (albedoImg[i].data) UnloadImage(albedoImg[i]); if (normalImg[i].data) UnloadImage(normalImg[i]);
        }
        if (i == M_NEEDLE || i == M_GRASS) MakePlant(i == M_GRASS, albedoImg[i], normalImg[i]); else Make(i, albedoImg[i], normalImg[i]);
    });
    int missing = 0; for (int i = 0; i < M_COUNT; i++) missing += kScan[i] && !scanned[i];
    if (missing) TraceLog(LOG_WARNING, "TEXTURE: %d scanned surfaces missing, using generated ones", missing);
}
void TextureFactory::Upload() {
    for (int i = 0; i < M_COUNT; i++) { surf[i].albedo = UploadSurface(albedoImg[i]); surf[i].normal = UploadSurface(normalImg[i]); if (i == M_NEEDLE || i == M_GRASS) SetTextureWrap(surf[i].albedo, TEXTURE_WRAP_CLAMP); }
    particleAtlas = LoadTextureFromImage(atlasImg);
    UnloadImage(atlasImg);
    atlasImg = {};
    SetTextureFilter(particleAtlas, TEXTURE_FILTER_BILINEAR);
}

void TextureFactory::Unload() {
    for (auto& s : surf) { UnloadTexture(s.albedo); UnloadTexture(s.normal); s = {}; }
    UnloadTexture(particleAtlas);
    particleAtlas = {};
}
