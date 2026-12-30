// WeaponModels.cpp - geometry of every weapon, the arms and thrown objects.
#include "Weapon.h"
#include "ScanLibrary.h"

void WeaponPart::Submit(Renderer& r, const Matrix& m, float glow, bool shadow, bool view) const {
    built.Submit(r, m, glow, shadow, view); for (auto& s : scans) s.model->Submit(r, MatrixMultiply(s.xf, m), s.only, view, true, {1.25f, 1.25f, 1.25f}, shadow);
}
// ------------------------------------------------------------------ models
// Convention: metres, barrel along -Z, origin at the right hand's grip.
static const Color STEEL{192, 190, 186, 255}, DARK{138, 135, 131, 255}, POLY{74, 76, 80, 255}, BRONZE{226, 160, 84, 255}, WALNUT{150, 108, 80, 255}, OLIVE{122, 130, 96, 255};

static void Grip(MeshBuilder& b, Color c, Mat m = M_POLYMER) {
    Matrix keep = b.xf;
    b.xf = MatrixMultiply(MatrixMultiply(MatrixRotateX(0.28f), MatrixTranslate(0, -0.035f, 0.012f)), keep);
    b.M(m, c, 0.8f).Bevel({0, 0, 0}, {0.032f, 0.115f, 0.05f}, 0.012f);
    b.xf = keep;
    b.M(M_GUNMETAL, STEEL, 0.5f, true).Box({0, 0.0f, -0.055f}, {0.008f, 0.006f, 0.06f}); b.Box({0, 0.018f, -0.083f}, {0.008f, 0.04f, 0.006f}); b.Box({0, 0.02f, -0.045f}, {0.006f, 0.026f, 0.007f});
}
static void RedDot(MeshBuilder& b, float y, float z) {
    b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, y - 0.032f, z}, {0.034f, 0.02f, 0.06f}, 0.004f);
    for (float s : {-1.0f, 1.0f}) b.Bevel({s * 0.0205f, y, z}, {0.003f, 0.05f, 0.026f}, 0.0012f);
    b.Bevel({0, y + 0.0255f, z}, {0.044f, 0.0034f, 0.026f}, 0.0014f);
    b.Glow({255, 60, 30, 255}, 0.9f).Ball({0, y, z - 0.012f}, {0.0011f, 0.0011f, 0.0011f}, 6, 5); b.glow = 0;
}
static void Rail(MeshBuilder& b, float y, float z0, float z1) {
    b.M(M_GUNMETAL, DARK, 0.5f, true).Box({0, y, (z0 + z1) / 2}, {0.02f, 0.008f, fabsf(z1 - z0)});
    for (float z = std::min(z0, z1) + 0.006f; z < std::max(z0, z1); z += 0.012f) b.Box({0, y + 0.005f, z}, {0.022f, 0.005f, 0.006f});
}
static void Finish(WeaponModel& w, MeshBuilder& body, MeshBuilder& mag, MeshBuilder& slide) { w.body.built.From(body); w.mag.built.From(mag); w.slide.built.From(slide); w.box = w.body.built.box; }

// Details shared by the frames.
static void Pins(MeshBuilder& b, float half, std::initializer_list<Vector2> at, float r = 0.0032f) { for (auto p : at) for (float s : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, STEEL, 0.35f, true).Cyl({s * half, p.x, p.y}, {s * (half + 0.0012f), p.x, p.y}, r, r * 0.85f, 10); b.M(M_PLAIN, {12, 12, 13, 255}, 0.8f).Box({s * (half + 0.0013f), p.x, p.y}, {0.0006f, r * 0.35f, r * 1.3f}); } }
static void Tube(MeshBuilder& b, float y, float z0, float z1, float r, int seg = 20) { // hollow end
    b.Cyl({0, y, z0}, {0, y, z1}, r, r, seg, false); b.Torus({0, y, z1}, {0, 0, 1}, r * 0.88f, r * 0.12f, seg, 6); Mat m = b.mat; Color c = b.tint; float k = b.rough; bool t = b.metal; b.M(M_PLAIN, {6, 6, 7, 255}, 0.95f).Cyl({0, y, z1 + 0.002f}, {0, y, z1 + 0.001f}, r * 0.82f, r * 0.82f, seg); b.M(m, c, k, t); }
static void Vents(MeshBuilder& b, float y, float z0, float step, int n, float half, float h) { for (int i = 0; i < n; i++) b.M(M_PLAIN, {8, 8, 9, 255}, 0.9f).Bevel({0, y, z0 - step * i}, {half * 2 + 0.0015f, h, step * 0.55f}, 0.0015f); }
static void Scope(MeshBuilder& b, float y, float z0, float z1, float r, float bell) {
    b.M(M_GUNMETAL, DARK, 0.45f, true).Cyl({0, y, z0 - 0.045f}, {0, y, z1 + 0.05f}, r, r, 24, false); b.Cyl({0, y, z0}, {0, y, z0 - 0.045f}, r * 1.35f, r, 24, false); b.Cyl({0, y, z1 + 0.05f}, {0, y, z1}, r, bell, 24, false); b.Cyl({0, y, z1}, {0, y, z1 - 0.03f}, bell, bell, 24, false);
    b.Torus({0, y, z0}, {0, 0, 1}, r * 1.3f, 0.0022f, 24, 6); b.Torus({0, y, z1 - 0.03f}, {0, 0, 1}, bell * 0.97f, 0.0024f, 24, 6); float m = (z0 + z1) / 2;
    b.Cyl({0, y, m}, {0, y + r + 0.012f, m}, 0.0095f, 0.0095f, 16); b.Cyl({0, y, m}, {r + 0.012f, y, m}, 0.0095f, 0.0095f, 16); for (int i = 0; i < 12; i++) { float a = i * PI / 6; b.Box({cosf(a) * 0.0095f, y + r + 0.008f, m + sinf(a) * 0.0095f}, {0.0016f, 0.007f, 0.0016f}); }
    for (float z : {m + 0.045f, m - 0.045f}) { b.Torus({0, y, z}, {0, 0, 1}, r + 0.001f, 0.0035f, 20, 6); b.Bevel({0, y - r - 0.008f, z}, {0.022f, 0.02f, 0.014f}, 0.003f); }
}
static void Attach(WeaponPart& p, const char* only, const Matrix& x, const char* file) { p.scans.push_back({Scans().Get(file), only, x}); }

void WeaponLibrary::Load() {
    if (Scans().Get("service_pistol")) { // Kestrel 9, photo-scanned
        MeshBuilder b, m, s; Matrix x = MatrixMultiply(MatrixTranslate(0.024f, 0.0f, 0), MatrixRotateY(PI / 2)); x = MatrixMultiply(x, MatrixTranslate(0, -0.006f, 0)); const char* f = "service_pistol";
        s.Glow({120, 255, 160, 255}, 0.25f).Box({0, 0.0705f, -0.176f}, {0.0022f, 0.0022f, 0.001f}); s.glow = 0;
        WeaponModel& w = models[W_PISTOL]; w.muzzle = {0, 0.056f, -0.205f}; w.fore = {-0.012f, -0.035f, -0.005f}; w.eject = {0.02f, 0.065f, -0.05f}; w.sightY = 0.0745f; w.sightZ = 0.02f; w.slideTravel = 0.032f; w.magHand = {-0.004f, -0.09f, 0.02f}; Finish(w, b, m, s);
        Attach(w.body, "service_pistol_pistol_a", x, f); Attach(w.body, "service_pistol_trigger_a", x, f); Attach(w.body, "service_pistol_hammer_a", x, f); Attach(w.slide, "service_pistol_slide_a", x, f); w.box = {{-0.02f, -0.06f, -0.2f}, {0.02f, 0.08f, 0.05f}};
    } else { // Kestrel 9
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.03f, -0.07f}, {0.03f, 0.026f, 0.17f}, 0.005f); b.Bevel({0, 0.012f, -0.12f}, {0.024f, 0.014f, 0.07f}, 0.003f);
        s.M(M_GUNMETAL, STEEL, 0.32f, true).Bevel({0, 0.058f, -0.065f}, {0.03f, 0.034f, 0.195f}, 0.006f);
        for (int i = 0; i < 6; i++) s.M(M_GUNMETAL, DARK, 0.5f, true).Box({0, 0.058f, 0.004f + i * 0.005f}, {0.0312f, 0.026f, 0.0022f});
        s.M(M_PLAIN, DARK).Box({0, 0.079f, -0.155f}, {0.004f, 0.009f, 0.006f}); for (float k : {-0.008f, 0.008f}) s.Box({k, 0.079f, 0.022f}, {0.007f, 0.009f, 0.006f});
        s.Glow({120, 255, 160, 255}, 0.25f).Box({0, 0.0805f, -0.1515f}, {0.0026f, 0.0035f, 0.001f}); s.glow = 0;
        b.M(M_GUNMETAL, BRONZE, 0.4f, true).Cyl({0, 0.056f, -0.15f}, {0, 0.056f, -0.168f}, 0.0075f, 0.0075f, 12);
        m.M(M_GUNMETAL, DARK, 0.5f, true).Box({0, -0.05f, 0.016f}, {0.02f, 0.11f, 0.032f}); m.Box({0, -0.105f, 0.018f}, {0.027f, 0.01f, 0.044f});
        WeaponModel& w = models[W_PISTOL]; w.muzzle = {0, 0.056f, -0.18f}; w.fore = {-0.012f, -0.035f, -0.005f}; w.eject = {0.02f, 0.065f, -0.05f}; w.sightY = 0.0825f; w.sightZ = 0.02f; w.slideTravel = 0.035f; Finish(w, b, m, s);
    }
    { // Toller .50
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_GUNMETAL, {120, 122, 126, 255}, 0.28f, true).Bevel({0, 0.03f, -0.09f}, {0.036f, 0.03f, 0.22f}, 0.006f);
        s.M(M_GUNMETAL, {136, 138, 142, 255}, 0.25f, true).Bevel({0, 0.066f, -0.095f}, {0.038f, 0.044f, 0.27f}, 0.009f); s.M(M_GUNMETAL, BRONZE, 0.35f, true).Box({0, 0.066f, -0.02f}, {0.0395f, 0.012f, 0.07f});
        for (int i = 0; i < 5; i++) s.M(M_POLYMER, POLY).Box({0, 0.0885f, -0.16f + i * 0.014f}, {0.012f, 0.002f, 0.007f});
        s.M(M_PLAIN, DARK).Box({0, 0.093f, -0.22f}, {0.005f, 0.012f, 0.01f}); for (float k : {-0.009f, 0.009f}) s.Box({k, 0.093f, 0.03f}, {0.008f, 0.012f, 0.008f});
        b.M(M_GUNMETAL, DARK, 0.4f, true).Cyl({0, 0.066f, -0.22f}, {0, 0.066f, -0.245f}, 0.011f, 0.011f, 12);
        m.M(M_GUNMETAL, DARK, 0.5f, true).Box({0, -0.05f, 0.016f}, {0.022f, 0.115f, 0.036f}); m.M(M_GUNMETAL, BRONZE, 0.4f, true).Box({0, -0.108f, 0.018f}, {0.03f, 0.012f, 0.05f});
        WeaponModel& w = models[W_HEAVY]; w.muzzle = {0, 0.066f, -0.255f}; w.fore = {-0.012f, -0.035f, -0.005f}; w.eject = {0.024f, 0.08f, -0.05f}; w.sightY = 0.0985f; w.sightZ = 0.03f; w.slideTravel = 0.045f; Finish(w, b, m, s);
    }
    { // Rook 45
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.055f, -0.07f}, {0.042f, 0.062f, 0.26f}, 0.01f);
        b.M(M_GUNMETAL, STEEL, 0.45f, true).Cyl({0, 0.058f, -0.2f}, {0, 0.058f, -0.36f}, 0.02f, 0.02f, 14); for (int i = 0; i < 6; i++) b.M(M_POLYMER, POLY).Cyl({0, 0.058f, -0.215f - i * 0.023f}, {0, 0.058f, -0.224f - i * 0.023f}, 0.0205f, 0.0205f, 14, false);
        b.M(M_GUNMETAL, DARK, 0.45f, true).Cyl({0, 0.058f, -0.36f}, {0, 0.058f, -0.385f}, 0.012f, 0.012f, 12);
        b.M(M_GUNMETAL, STEEL, 0.5f, true).Cyl({0.014f, 0.066f, 0.05f}, {0.014f, 0.05f, 0.24f}, 0.006f, 0.006f, 7); b.Cyl({-0.014f, 0.066f, 0.05f}, {-0.014f, 0.05f, 0.24f}, 0.006f, 0.006f, 7); b.Bevel({0, 0.028f, 0.245f}, {0.036f, 0.1f, 0.014f}, 0.005f);
        b.M(M_POLYMER, POLY).Bevel({0, 0.005f, -0.26f}, {0.03f, 0.075f, 0.036f}, 0.01f); Rail(b, 0.09f, 0.03f, -0.17f); RedDot(b, 0.132f, -0.05f); Pins(b, 0.021f, {{0.04f, 0.02f}, {0.04f, -0.09f}, {0.07f, -0.18f}});
        m.M(M_GUNMETAL, STEEL, 0.5f, true).Box({0, -0.055f, -0.135f}, {0.024f, 0.19f, 0.036f}); m.Box({0, -0.15f, -0.135f}, {0.028f, 0.01f, 0.042f});
        s.M(M_GUNMETAL, BRONZE, 0.4f, true).Box({0.026f, 0.072f, -0.09f}, {0.018f, 0.01f, 0.014f});
        WeaponModel& w = models[W_SMG]; w.muzzle = {0, 0.058f, -0.4f}; w.fore = {0, -0.005f, -0.26f}; w.eject = {0.026f, 0.066f, -0.06f}; w.sightY = 0.132f; w.sightZ = -0.05f; w.slideTravel = 0.05f; Finish(w, b, m, s);
    }
    auto rifle = [&](int id, Color furn, Mat fm, bool burst) {
        MeshBuilder b, m, s; Grip(b, burst ? POLY : furn, burst ? M_POLYMER : fm);
        b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.05f, -0.07f}, {0.044f, 0.07f, 0.25f}, 0.01f); b.Bevel({0, 0.008f, -0.135f}, {0.034f, 0.05f, 0.08f}, 0.006f);
        b.M(fm, furn, 0.7f).Bevel({0, 0.055f, -0.315f}, {0.05f, 0.056f, 0.25f}, 0.014f);
        for (int i = 0; i < 5; i++) for (float k : {-1.0f, 1.0f}) b.M(M_POLYMER, POLY).Box({k * 0.025f, 0.06f, -0.225f - i * 0.043f}, {0.002f, 0.014f, 0.026f});
        b.M(M_GUNMETAL, STEEL, 0.4f, true).Cyl({0, 0.058f, -0.43f}, {0, 0.058f, -0.6f}, 0.0095f, 0.0085f, 12); b.M(M_GUNMETAL, DARK, 0.45f, true).Cyl({0, 0.058f, -0.59f}, {0, 0.058f, -0.655f}, 0.014f, 0.014f, 12);
        for (int i = 0; i < 3; i++) b.M(M_POLYMER, POLY).Box({0, 0.058f, -0.605f - i * 0.016f}, {0.0285f, 0.008f, 0.006f});
        b.M(M_GUNMETAL, DARK, 0.45f, true).Cyl({0, 0.06f, 0.05f}, {0, 0.055f, 0.14f}, 0.016f, 0.016f, 12);
        b.M(fm, furn, 0.75f).Bevel({0, 0.03f, 0.2f}, {0.038f, 0.105f, 0.16f}, 0.014f); b.M(M_POLYMER, POLY).Bevel({0, 0.028f, 0.285f}, {0.04f, 0.115f, 0.018f}, 0.006f);
        Pins(b, 0.022f, {{0.035f, 0.03f}, {0.03f, -0.03f}, {0.066f, -0.17f}}); b.M(M_PLAIN, {10, 10, 11, 255}, 0.8f).Box({0.0222f, 0.064f, -0.06f}, {0.001f, 0.022f, 0.07f}); b.M(M_GUNMETAL, STEEL, 0.4f, true).Bevel({-0.0235f, 0.03f, -0.015f}, {0.004f, 0.005f, 0.018f}, 0.0015f); b.Cyl({0.023f, 0.045f, 0.012f}, {0.028f, 0.045f, 0.012f}, 0.006f, 0.005f, 12); // selector and bolt release
        for (float k : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({k * 0.026f, 0.055f, -0.315f}, {0.004f, 0.012f, 0.2f}, 0.0015f); }
        Rail(b, 0.09f, 0.04f, -0.42f); b.M(M_GUNMETAL, DARK, 0.5f, true).Box({0, 0.1f, -0.41f}, {0.008f, 0.03f, 0.01f});
        if (burst) {
            b.M(M_GUNMETAL, DARK, 0.4f, true).Cyl({0, 0.138f, 0.02f}, {0, 0.138f, -0.015f}, 0.021f, 0.024f, 18, false); b.Cyl({0, 0.138f, -0.015f}, {0, 0.138f, -0.1f}, 0.024f, 0.024f, 18, false); b.Torus({0, 0.138f, 0.02f}, {0, 0, 1}, 0.0215f, 0.0025f, 20, 6); b.Torus({0, 0.138f, -0.1f}, {0, 0, 1}, 0.0235f, 0.0025f, 20, 6);
            b.Bevel({0, 0.107f, -0.04f}, {0.026f, 0.022f, 0.07f}, 0.004f); b.Glow({255, 70, 30, 255}, 0.9f).Ball({0, 0.138f, -0.06f}, {0.0012f, 0.0012f, 0.0012f}, 6, 5); b.glow = 0;
            b.M(M_GUNMETAL, BRONZE, 0.35f, true).Box({0.0232f, 0.062f, -0.09f}, {0.002f, 0.018f, 0.09f});
        } else RedDot(b, 0.134f, -0.05f);
        Matrix t = MatrixMultiply(MatrixRotateX(burst ? -0.05f : -0.16f), MatrixTranslate(0, -0.075f, -0.142f)); m.xf = t;
        m.M(M_GUNMETAL, burst ? POLY : STEEL, 0.5f, true).Bevel({0, 0.02f, 0}, {0.024f, 0.1f, 0.058f}, 0.004f); m.xf = MatrixMultiply(MatrixMultiply(MatrixRotateX(burst ? 0.0f : -0.16f), MatrixTranslate(0, -0.07f, burst ? 0 : -0.006f)), t);
        m.Bevel({0, 0, 0}, {0.024f, 0.09f, 0.057f}, 0.004f); m.Box({0, -0.045f, 0}, {0.028f, 0.008f, 0.062f});
        s.M(M_GUNMETAL, STEEL, 0.35f, true).Box({0.024f, 0.066f, -0.06f}, {0.014f, 0.012f, 0.02f});
        WeaponModel& w = models[id]; w.muzzle = {0, 0.058f, -0.67f}; w.fore = {0, 0.03f, -0.31f}; w.eject = {0.026f, 0.064f, -0.06f}; w.sightY = burst ? 0.138f : 0.134f; w.sightZ = -0.04f; w.slideTravel = 0.06f; Finish(w, b, m, s);
    };
    rifle(W_RIFLE, OLIVE, M_POLYMER, false);
    rifle(W_BURST, {178, 180, 182, 255}, M_GUNMETAL, true);
    { // Drover 12
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_GUNMETAL, STEEL, 0.4f, true).Bevel({0, 0.05f, -0.06f}, {0.042f, 0.064f, 0.22f}, 0.01f);
        b.Cyl({0, 0.066f, -0.16f}, {0, 0.066f, -0.64f}, 0.0135f, 0.0125f, 14); b.Cyl({0, 0.034f, -0.16f}, {0, 0.034f, -0.56f}, 0.0125f, 0.0125f, 12); b.M(M_GUNMETAL, BRONZE, 0.4f, true).Torus({0, 0.05f, -0.54f}, {0, 0, 1}, 0.026f, 0.004f, 14, 6); b.Ball({0, 0.082f, -0.63f}, {0.004f, 0.004f, 0.004f}, 8, 6);
        b.M(M_POLYMER, POLY).Box({0.0215f, 0.055f, -0.07f}, {0.002f, 0.022f, 0.07f}); b.M(M_GUNMETAL, DARK, 0.4f, true).Box({-0.006f, 0.086f, 0.03f}, {0.005f, 0.008f, 0.008f}); b.Box({0.006f, 0.086f, 0.03f}, {0.005f, 0.008f, 0.008f});
        b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.03f, 0.16f}, {0.038f, 0.085f, 0.24f}, 0.016f); b.M(M_POLYMER, POLY).Bevel({0, 0.028f, 0.285f}, {0.04f, 0.1f, 0.016f}, 0.006f);
        for (int i = 0; i < 4; i++) b.M(M_PLAIN, {150, 40, 32, 255}, 0.5f).Cyl({-0.03f, 0.03f, -0.02f - i * 0.024f}, {-0.03f, 0.078f, -0.02f - i * 0.024f}, 0.0095f, 0.0095f, 9);
        s.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.034f, -0.36f}, {0.044f, 0.042f, 0.16f}, 0.014f); for (int i = 0; i < 6; i++) s.M(M_PLAIN, {60, 38, 26, 255}).Box({0, 0.034f, -0.3f - i * 0.022f}, {0.0455f, 0.026f, 0.004f});
        m.M(M_PLAIN, {150, 40, 32, 255}, 0.5f).Cyl({0, 0.012f, -0.1f}, {0, 0.012f, -0.05f}, 0.0095f, 0.0095f, 9); m.M(M_GUNMETAL, BRONZE, 0.4f, true).Cyl({0, 0.012f, -0.05f}, {0, 0.012f, -0.036f}, 0.0102f, 0.0102f, 9);
        WeaponModel& w = models[W_SHOTGUN]; w.muzzle = {0, 0.066f, -0.65f}; w.fore = {0, 0.012f, -0.36f}; w.eject = {0.026f, 0.055f, -0.07f}; w.sightY = 0.0885f; w.sightZ = 0.03f; w.slideTravel = 0.09f; Finish(w, b, m, s);
    }
    if (Scans().Get("bolt_action_rifle_7_62")) { // Long Merrow, photo-scanned
        MeshBuilder b, m, s; Matrix x = MatrixMultiply(MatrixTranslate(0.30f, 0.034f, 0), MatrixRotateY(PI / 2)); const char* f = "bolt_action_rifle_7_62";
        m.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, -0.004f, -0.14f}, {0.024f, 0.05f, 0.07f}, 0.004f);
        WeaponModel& w = models[W_SNIPER]; w.muzzle = {0, 0.075f, -0.9f}; w.fore = {0, 0.012f, -0.32f}; w.eject = {0.024f, 0.08f, -0.06f}; w.sightY = 0.13f; w.sightZ = 0.1f; w.slideTravel = 0.08f; Finish(w, b, m, s);
        Attach(w.body, "bolt_action_rifle_7_62_trigger", x, f); Attach(w.body, "bolt_action_rifle_7_62_scope", x, f); Attach(w.body, "bolt_action_rifle_7_62_wrap", x, f); Attach(w.slide, "bolt_action_rifle_7_62_bolt", x, f); w.box = {{-0.03f, -0.08f, -0.9f}, {0.03f, 0.16f, 0.34f}};
        Attach(w.body, "=bolt_action_rifle_7_62", x, f);
    } else { // Long Merrow
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_WALNUT, WALNUT, 0.5f).Bevel({0, 0.028f, -0.2f}, {0.046f, 0.05f, 0.52f}, 0.016f); b.Bevel({0, 0.03f, 0.18f}, {0.04f, 0.1f, 0.26f}, 0.018f); b.Bevel({0, 0.084f, 0.17f}, {0.032f, 0.03f, 0.14f}, 0.012f); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.318f}, {0.042f, 0.11f, 0.02f}, 0.007f);
        b.M(M_GUNMETAL, DARK, 0.35f, true).Bevel({0, 0.062f, -0.08f}, {0.036f, 0.034f, 0.24f}, 0.008f); b.Cyl({0, 0.066f, -0.2f}, {0, 0.066f, -0.82f}, 0.0145f, 0.0105f, 14); b.Cyl({0, 0.066f, -0.81f}, {0, 0.066f, -0.9f}, 0.018f, 0.018f, 12); for (int i = 0; i < 3; i++) b.M(M_POLYMER, POLY).Box({0, 0.066f, -0.83f - i * 0.022f}, {0.0365f, 0.012f, 0.008f});
        b.M(M_GUNMETAL, DARK, 0.35f, true).Cyl({0, 0.12f, 0.06f}, {0, 0.12f, -0.2f}, 0.0155f, 0.0155f, 16); b.Cyl({0, 0.12f, 0.06f}, {0, 0.12f, 0.115f}, 0.0165f, 0.0215f, 16); b.Cyl({0, 0.12f, -0.2f}, {0, 0.12f, -0.27f}, 0.0165f, 0.027f, 16); b.Cyl({0, 0.12f, -0.07f}, {0, 0.15f, -0.07f}, 0.011f, 0.011f, 10); b.Cyl({0, 0.12f, -0.07f}, {0.03f, 0.12f, -0.07f}, 0.011f, 0.011f, 10);
        for (float z : {0.0f, -0.15f}) b.Bevel({0, 0.095f, z}, {0.022f, 0.036f, 0.02f}, 0.004f); b.M(M_PLAIN, {70, 110, 150, 255}, 0.06f).Cyl({0, 0.12f, -0.268f}, {0, 0.12f, -0.27f}, 0.0255f, 0.0255f, 16);
        m.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, -0.012f, -0.13f}, {0.026f, 0.06f, 0.075f}, 0.004f);
        s.M(M_GUNMETAL, STEEL, 0.25f, true).Cyl({0, 0.068f, 0.05f}, {0, 0.068f, -0.02f}, 0.01f, 0.01f, 10); s.Cyl({0, 0.066f, 0.035f}, {0.05f, 0.046f, 0.045f}, 0.005f, 0.005f, 8); s.Ball({0.052f, 0.045f, 0.045f}, {0.01f, 0.01f, 0.01f}, 10, 7);
        WeaponModel& w = models[W_SNIPER]; w.muzzle = {0, 0.066f, -0.92f}; w.fore = {0, 0.004f, -0.3f}; w.eject = {0.024f, 0.07f, -0.05f}; w.sightY = 0.12f; w.sightZ = 0.1f; w.slideTravel = 0.09f; Finish(w, b, m, s);
    }
    // Arms: the hand sits at the origin, the forearm runs back towards the elbow.
    for (int k = 0; k < 2; k++) {
        MeshBuilder b; float s = k ? 1.0f : -1.0f; Color glove{92, 78, 66, 255}, sleeve{66, 74, 74, 255};
        b.M(M_LEATHER, glove, 0.8f).Bevel({s * 0.024f, -0.018f, 0.018f}, {0.034f, 0.08f, 0.074f}, 0.014f);
        for (int f = 0; f < 4; f++) { float y = 0.012f - f * 0.021f; b.Capsule({s * 0.032f, y, -0.012f}, {s * 0.012f, y - 0.002f, -0.036f}, 0.0105f, 0.01f, 7); b.Capsule({s * 0.012f, y - 0.002f, -0.036f}, {-s * 0.016f, y - 0.004f, -0.028f}, 0.01f, 0.009f, 7); }
        b.Capsule({s * 0.014f, 0.022f, 0.022f}, {-s * 0.018f, 0.03f, -0.018f}, 0.0125f, 0.01f, 7);
        b.M(M_GUNMETAL, BRONZE, 0.4f, true).Box({s * 0.042f, -0.012f, 0.012f}, {0.004f, 0.034f, 0.04f});
        Vector3 wrist{s * 0.03f, -0.036f, 0.06f}, elbow{s * 0.13f, -0.19f, 0.34f};
        b.M(M_LEATHER, glove, 0.85f).Capsule(wrist, Mix(wrist, elbow, 0.2f), 0.033f, 0.037f, 12); { Vector3 w0 = Mix(wrist, elbow, 0.16f), ax = Norm(elbow - w0), ux = Norm(Cross(ax, V3(0.2f, 1, 0.1f))), vx = Cross(ax, ux); float L = Dist(w0, elbow); auto fold = [=](float u, float v) { float a = u * 2 * PI, x = 0.5f + 0.5f * sinf(v * L * 150 + 1.8f * sinf(a + s) + 0.9f * sinf(2 * a)); return x * x * (1 - 0.6f * v); };
          b.M(M_CLOTH, sleeve, 0.95f).Surface(36, 60, [=](float u, float v) { float a = u * 2 * PI, r = Mix(0.042f, 0.060f, v) + 0.0065f * fold(u, v); return w0 + ax * (L * v) + (ux * cosf(a) + vx * sinf(a)) * r; }, [=](float u, float v) { return Shade(sleeve, 0.78f + 0.36f * fold(u, v)); }); } // creased sleeve b.M(M_CLOTH, Shade(sleeve, 0.7f), 0.95f).Cyl(Mix(wrist, elbow, 0.17f), Mix(wrist, elbow, 0.26f), 0.047f, 0.049f, 14);
        arm[k].From(b);
    }
    { MeshBuilder b; b.M(M_GUNMETAL, OLIVE, 0.5f, true).Ball({0, 0, 0}, {0.036f, 0.045f, 0.036f}, 12, 9); b.M(M_GUNMETAL, STEEL, 0.4f, true).Cyl({0, 0.04f, 0}, {0, 0.066f, 0}, 0.012f, 0.012f, 10); b.Box({0.016f, 0.045f, 0}, {0.006f, 0.05f, 0.012f}); b.Torus({-0.02f, 0.06f, 0}, {0, 0, 1}, 0.012f, 0.002f, 12, 5); b.M(M_PLAIN, BRONZE).Torus({0, 0, 0}, {0, 1, 0}, 0.036f, 0.003f, 16, 5); grenade.From(b); }
    { MeshBuilder b; b.M(M_GUNMETAL, DARK, 0.4f, true).Cyl({0, 0.03f, 0.12f}, {0, 0.03f, -0.22f}, 0.085f, 0.085f, 16); for (int i = 0; i < 6; i++) { float a = i * PI / 3; b.M(M_GUNMETAL, STEEL, 0.35f, true).Cyl({cosf(a) * 0.048f, 0.03f + sinf(a) * 0.048f, -0.2f}, {cosf(a) * 0.048f, 0.03f + sinf(a) * 0.048f, -0.85f}, 0.014f, 0.014f, 8); } for (float z : {-0.45f, -0.8f}) b.M(M_GUNMETAL, BRONZE, 0.35f, true).Torus({0, 0.03f, z}, {0, 0, 1}, 0.062f, 0.012f, 18, 6); b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, -0.1f, -0.02f}, {0.1f, 0.14f, 0.2f}, 0.02f); Grip(b, POLY); rotary.From(b); }
    LoadNew();
}

void WeaponLibrary::LoadNew() {
    const Color JET{9, 9, 10, 255}, BRASS{230, 176, 92, 255}, CRIMSON{190, 48, 36, 255}, SAND{178, 158, 118, 255};
    { // Wasp SD: a slim gun built around a long suppressor
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.052f, -0.06f}, {0.038f, 0.056f, 0.24f}, 0.009f); b.Bevel({0, 0.016f, -0.115f}, {0.03f, 0.03f, 0.07f}, 0.005f); Pins(b, 0.019f, {{0.036f, 0.02f}, {0.034f, -0.08f}, {0.066f, -0.15f}});
        b.M(M_POLYMER, POLY, 0.8f).Bevel({0, 0.05f, -0.25f}, {0.044f, 0.05f, 0.14f}, 0.014f); for (int i = 0; i < 6; i++) b.M(M_PLAIN, JET, 0.9f).Bevel({0, 0.032f, -0.2f - i * 0.018f}, {0.0455f, 0.005f, 0.008f}, 0.001f);
        b.M(M_GUNMETAL, {78, 80, 84, 255}, 0.65f, true); Tube(b, 0.056f, -0.31f, -0.54f, 0.0215f, 28); for (float z : {-0.325f, -0.4f, -0.53f}) b.Torus({0, 0.056f, z}, {0, 0, 1}, 0.0215f, 0.0014f, 28, 6); for (int i = 0; i < 14; i++) { float a = i * 2 * PI / 14; b.Box({cosf(a) * 0.0215f, 0.056f + sinf(a) * 0.0215f, -0.335f}, {0.0022f, 0.0022f, 0.018f}); }
        b.M(M_GUNMETAL, STEEL, 0.4f, true); for (float k : {-1.0f, 1.0f}) b.Cyl({k * 0.013f, 0.062f, 0.05f}, {k * 0.013f, 0.05f, 0.2f}, 0.0048f, 0.0048f, 10); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.21f}, {0.034f, 0.1f, 0.018f}, 0.007f);
        Rail(b, 0.084f, 0.04f, -0.16f); RedDot(b, 0.126f, -0.04f); b.M(M_PLAIN, JET, 0.8f).Box({0.0192f, 0.06f, -0.05f}, {0.001f, 0.018f, 0.055f});
        for (int i = 0; i < 5; i++) { float t = i / 4.0f; m.xf = MatrixMultiply(MatrixRotateX(-0.12f - 0.16f * t), MatrixTranslate(0, -0.012f - t * 0.13f, -0.116f - t * t * 0.03f)); m.M(M_GUNMETAL, STEEL, 0.45f, true).Bevel({0, 0, 0}, {0.021f, 0.04f, 0.034f}, 0.003f); } m.Bevel({0, -0.018f, 0}, {0.025f, 0.008f, 0.04f}, 0.002f); m.xf = MatrixIdentity();
        s.M(M_GUNMETAL, STEEL, 0.4f, true).Bevel({-0.024f, 0.068f, -0.17f}, {0.014f, 0.008f, 0.012f}, 0.002f);
        WeaponModel& w = models[W_WASP]; w.muzzle = {0, 0.056f, -0.55f}; w.fore = {0, 0.024f, -0.25f}; w.eject = {0.024f, 0.062f, -0.05f}; w.sightY = 0.126f; w.sightZ = -0.04f; w.slideTravel = 0.05f; w.magHand = {-0.004f, -0.1f, -0.12f}; Finish(w, b, m, s);
    }
    { // Magpie: drum-fed automatic shotgun
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.052f, -0.08f}, {0.05f, 0.072f, 0.3f}, 0.011f); Pins(b, 0.025f, {{0.035f, 0.04f}, {0.034f, -0.04f}, {0.07f, -0.2f}, {0.034f, -0.2f}}); b.M(M_PLAIN, JET, 0.8f).Box({0.0252f, 0.062f, -0.07f}, {0.001f, 0.028f, 0.09f});
        b.M(M_POLYMER, SAND, 0.8f).Bevel({0, 0.046f, -0.31f}, {0.056f, 0.062f, 0.17f}, 0.016f); for (int i = 0; i < 4; i++) for (float k : {-1.0f, 1.0f}) b.M(M_PLAIN, JET, 0.9f).Bevel({k * 0.0275f, 0.052f, -0.255f - i * 0.036f}, {0.003f, 0.018f, 0.022f}, 0.002f);
        b.M(M_GUNMETAL, STEEL, 0.4f, true); Tube(b, 0.064f, -0.39f, -0.6f, 0.0165f, 24); b.M(M_GUNMETAL, DARK, 0.5f, true); Tube(b, 0.064f, -0.56f, -0.64f, 0.022f, 24); Vents(b, 0.064f, -0.578f, 0.017f, 3, 0.0215f, 0.012f); b.M(M_GUNMETAL, DARK, 0.5f, true).Cyl({0, 0.032f, -0.39f}, {0, 0.032f, -0.52f}, 0.009f, 0.009f, 14); b.Bevel({0, 0.048f, -0.52f}, {0.02f, 0.05f, 0.016f}, 0.004f);
        b.M(M_POLYMER, SAND, 0.8f).Bevel({0, 0.028f, 0.19f}, {0.04f, 0.11f, 0.19f}, 0.017f); b.M(M_PLAIN, JET, 0.9f).Bevel({0, 0.02f, 0.19f}, {0.042f, 0.045f, 0.09f}, 0.012f); b.M(M_POLYMER, POLY).Bevel({0, 0.026f, 0.29f}, {0.044f, 0.12f, 0.022f}, 0.008f); Rail(b, 0.092f, 0.05f, -0.38f);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Torus({0, 0.118f, -0.02f}, {0, 0, 1}, 0.011f, 0.0024f, 20, 6); b.Bevel({0, 0.1f, -0.02f}, {0.01f, 0.014f, 0.012f}, 0.002f); b.Bevel({0, 0.104f, -0.37f}, {0.004f, 0.026f, 0.01f}, 0.001f); b.Glow({255, 120, 50, 255}, 0.4f).Ball({0, 0.118f, -0.368f}, {0.0022f, 0.0022f, 0.0022f}, 8, 6); b.glow = 0;
        m.M(M_GUNMETAL, {104, 106, 110, 255}, 0.55f, true).Cyl({0, -0.062f, -0.185f}, {0, -0.062f, -0.095f}, 0.066f, 0.066f, 36); for (float z : {-0.187f, -0.093f}) { m.Torus({0, -0.062f, z}, {0, 0, 1}, 0.06f, 0.005f, 36, 6); for (int i = 0; i < 8; i++) { float a = i * PI / 4; m.Bevel({cosf(a) * 0.036f, -0.062f + sinf(a) * 0.036f, z}, {0.008f, 0.008f, 0.007f}, 0.002f); } m.Cyl({0, -0.062f, z - 0.003f}, {0, -0.062f, z + 0.003f}, 0.018f, 0.018f, 18); } m.Bevel({0, 0.008f, -0.14f}, {0.036f, 0.04f, 0.07f}, 0.005f);
        s.M(M_GUNMETAL, STEEL, 0.35f, true).Bevel({0.031f, 0.074f, -0.09f}, {0.02f, 0.012f, 0.016f}, 0.003f);
        WeaponModel& w = models[W_MAGPIE]; w.muzzle = {0, 0.064f, -0.65f}; w.fore = {0, 0.016f, -0.31f}; w.eject = {0.03f, 0.062f, -0.07f}; w.sightY = 0.118f; w.sightZ = 0.0f; w.slideTravel = 0.07f; w.magHand = {-0.02f, -0.12f, -0.14f}; w.magOut = {-0.04f, -0.32f, 0.04f}; Finish(w, b, m, s);
    }
    { // Sarn DMR: walnut and steel, medium scope
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.054f, -0.08f}, {0.042f, 0.06f, 0.28f}, 0.009f); b.Bevel({0, 0.012f, -0.135f}, {0.032f, 0.036f, 0.085f}, 0.005f); Pins(b, 0.021f, {{0.036f, 0.035f}, {0.032f, -0.06f}, {0.068f, -0.19f}}); b.M(M_PLAIN, JET, 0.8f).Box({0.0212f, 0.064f, -0.06f}, {0.001f, 0.02f, 0.075f});
        b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.044f, -0.36f}, {0.044f, 0.05f, 0.3f}, 0.017f); Vents(b, 0.056f, -0.27f, 0.036f, 6, 0.022f, 0.008f);
        b.M(M_GUNMETAL, STEEL, 0.4f, true); Tube(b, 0.062f, -0.5f, -0.76f, 0.0095f, 20); b.Cyl({0, 0.04f, -0.5f}, {0, 0.04f, -0.6f}, 0.006f, 0.006f, 12); b.Bevel({0, 0.052f, -0.6f}, {0.014f, 0.036f, 0.02f}, 0.003f); b.M(M_GUNMETAL, DARK, 0.45f, true); Tube(b, 0.062f, -0.74f, -0.81f, 0.0145f, 20); Vents(b, 0.062f, -0.756f, 0.014f, 4, 0.0142f, 0.007f); b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.082f, -0.7f}, {0.004f, 0.03f, 0.01f}, 0.001f);
        b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.03f, 0.2f}, {0.04f, 0.1f, 0.23f}, 0.018f); b.Bevel({0, 0.082f, 0.19f}, {0.032f, 0.022f, 0.12f}, 0.01f); b.M(M_LEATHER, {110, 74, 52, 255}, 0.8f).Bevel({0, 0.055f, 0.2f}, {0.044f, 0.055f, 0.1f}, 0.014f); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.32f}, {0.043f, 0.108f, 0.018f}, 0.007f);
        Rail(b, 0.088f, 0.04f, -0.2f); Scope(b, 0.13f, 0.05f, -0.16f, 0.0145f, 0.021f); b.M(M_PLAIN, {90, 120, 160, 255}, 0.05f).Cyl({0, 0.13f, -0.186f}, {0, 0.13f, -0.187f}, 0.0195f, 0.0195f, 20);
        for (float k : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, DARK, 0.5f, true).Cyl({k * 0.012f, 0.03f, -0.48f}, {k * 0.016f, 0.026f, -0.3f}, 0.0045f, 0.0045f, 10); b.Ball({k * 0.012f, 0.03f, -0.485f}, {0.007f, 0.007f, 0.007f}, 10, 6); } // folded bipod
        m.xf = MatrixTranslate(0, -0.05f, -0.14f); m.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0, 0}, {0.024f, 0.11f, 0.075f}, 0.005f); for (int i = 0; i < 4; i++) m.Bevel({0, -0.035f + i * 0.02f, 0}, {0.0265f, 0.005f, 0.06f}, 0.001f); m.Bevel({0, -0.056f, 0}, {0.029f, 0.008f, 0.08f}, 0.002f); m.xf = MatrixIdentity();
        s.M(M_GUNMETAL, STEEL, 0.3f, true).Bevel({0.027f, 0.066f, -0.09f}, {0.018f, 0.01f, 0.014f}, 0.002f);
        WeaponModel& w = models[W_DMR]; w.muzzle = {0, 0.062f, -0.82f}; w.fore = {0, 0.016f, -0.36f}; w.eject = {0.026f, 0.066f, -0.06f}; w.sightY = 0.13f; w.sightZ = 0.05f; w.slideTravel = 0.065f; Finish(w, b, m, s);
    }
    { // Harrow: belt-fed, with a cooling shroud and a folded bipod
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.05f, -0.1f}, {0.062f, 0.078f, 0.36f}, 0.01f); b.M(M_GUNMETAL, {110, 114, 120, 255}, 0.45f, true).Bevel({0, 0.098f, -0.1f}, {0.058f, 0.024f, 0.3f}, 0.008f); for (int i = 0; i < 7; i++) b.Bevel({0, 0.111f, -0.0f - i * 0.035f}, {0.044f, 0.004f, 0.012f}, 0.001f); Pins(b, 0.031f, {{0.03f, 0.05f}, {0.03f, -0.05f}, {0.07f, -0.24f}, {0.025f, -0.24f}, {0.08f, 0.05f}}, 0.0042f);
        b.M(M_GUNMETAL, {84, 86, 92, 255}, 0.6f, true); Tube(b, 0.062f, -0.28f, -0.62f, 0.027f, 28); for (int r = 0; r < 8; r++) for (int i = 0; i < 9; i++) { float a = r * PI / 4 + (i & 1) * PI / 8; b.M(M_PLAIN, JET, 0.9f).Ball({cosf(a) * 0.0262f, 0.062f + sinf(a) * 0.0262f, -0.305f - i * 0.034f}, {0.006f, 0.006f, 0.011f}, 8, 5); }
        b.M(M_GUNMETAL, STEEL, 0.4f, true); Tube(b, 0.062f, -0.6f, -0.78f, 0.012f, 20); b.M(M_GUNMETAL, DARK, 0.5f, true).Cyl({0, 0.062f, -0.74f}, {0, 0.062f, -0.8f}, 0.013f, 0.022f, 24, false); b.Torus({0, 0.062f, -0.8f}, {0, 0, 1}, 0.021f, 0.0018f, 24, 6); b.Cyl({0, 0.026f, -0.28f}, {0, 0.026f, -0.6f}, 0.01f, 0.01f, 14); b.Bevel({0, 0.04f, -0.6f}, {0.018f, 0.06f, 0.02f}, 0.004f);
        b.M(M_GUNMETAL, STEEL, 0.5f, true); b.Cyl({-0.02f, 0.10f, -0.2f}, {-0.066f, 0.125f, -0.22f}, 0.0055f, 0.0055f, 10); b.Cyl({-0.015f, 0.085f, -0.36f}, {-0.066f, 0.125f, -0.34f}, 0.0055f, 0.0055f, 10); b.M(M_WALNUT, WALNUT, 0.55f).Cyl({-0.068f, 0.127f, -0.21f}, {-0.068f, 0.127f, -0.35f}, 0.012f, 0.012f, 16); // carry handle
        for (float k : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, DARK, 0.5f, true).Cyl({k * 0.016f, 0.03f, -0.6f}, {k * 0.03f, 0.018f, -0.34f}, 0.006f, 0.005f, 12); b.Bevel({k * 0.031f, 0.016f, -0.335f}, {0.014f, 0.01f, 0.026f}, 0.003f); }
        b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.03f, 0.19f}, {0.046f, 0.12f, 0.22f}, 0.02f); b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.03f, 0.305f}, {0.05f, 0.128f, 0.014f}, 0.005f); b.Bevel({0, 0.125f, 0.0f}, {0.02f, 0.02f, 0.01f}, 0.002f); for (float k : {-1.0f, 1.0f}) b.Bevel({k * 0.0075f, 0.138f, 0.0f}, {0.005f, 0.012f, 0.008f}, 0.001f); b.Bevel({0, 0.114f, -0.58f}, {0.004f, 0.056f, 0.012f}, 0.001f);
        m.M(M_GUNMETAL, {128, 136, 104, 255}, 0.7f, true).Bevel({-0.015f, -0.065f, -0.13f}, {0.1f, 0.12f, 0.16f}, 0.008f); for (int i = 0; i < 3; i++) m.Bevel({-0.015f, -0.095f + i * 0.03f, -0.13f}, {0.103f, 0.006f, 0.162f}, 0.002f); m.M(M_PLAIN, SAND, 0.7f).Box({-0.0657f, -0.05f, -0.13f}, {0.0008f, 0.03f, 0.1f});
        for (int i = 0; i < 8; i++) { float t = i / 7.0f, x = -0.052f + 0.02f * t, y = 0.0f + 0.062f * t - 0.0f; m.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl({x - 0.012f * sinf(t * PI), y, -0.10f}, {x - 0.012f * sinf(t * PI), y, -0.145f}, 0.0052f, 0.0052f, 10); m.Cyl({x - 0.012f * sinf(t * PI), y, -0.145f}, {x - 0.012f * sinf(t * PI), y, -0.166f}, 0.004f, 0.001f, 10); m.M(M_GUNMETAL, DARK, 0.5f, true).Box({x - 0.012f * sinf(t * PI), y + 0.004f, -0.12f}, {0.012f, 0.006f, 0.012f}); }
        s.M(M_GUNMETAL, STEEL, 0.35f, true).Bevel({0.042f, 0.05f, -0.06f}, {0.026f, 0.012f, 0.016f}, 0.003f);
        WeaponModel& w = models[W_LMG]; w.muzzle = {0, 0.062f, -0.82f}; w.fore = {0, 0.014f, -0.36f}; w.eject = {0.036f, 0.04f, -0.1f}; w.sightY = 0.142f; w.sightZ = 0.02f; w.slideTravel = 0.09f; w.magHand = {-0.04f, -0.11f, -0.13f}; w.magOut = {-0.08f, -0.34f, 0.06f}; w.hip = {0.01f, -0.02f, 0.02f}; Finish(w, b, m, s);
    }
    { // Kiln: twin tanks, brass nozzle, pilot flame
        MeshBuilder b, m, s; Grip(b, POLY);
        b.M(M_GUNMETAL, DARK, 0.55f, true).Bevel({0, 0.042f, -0.08f}, {0.05f, 0.05f, 0.3f}, 0.012f); Pins(b, 0.025f, {{0.045f, 0.04f}, {0.045f, -0.2f}}, 0.004f); b.M(M_RUST, {214, 190, 170, 255}, 0.7f).Cyl({0, 0.05f, -0.2f}, {0, 0.05f, -0.52f}, 0.017f, 0.017f, 20, false);
        for (int i = 0; i < 9; i++) b.M(M_GUNMETAL, {150, 128, 110, 255}, 0.5f, true).Torus({0, 0.05f, -0.34f - i * 0.018f}, {0, 0, 1}, 0.021f, 0.0036f, 20, 6);
        b.M(M_GUNMETAL, BRASS, 0.35f, true).Cyl({0, 0.05f, -0.5f}, {0, 0.05f, -0.56f}, 0.018f, 0.03f, 24, false); b.Cyl({0, 0.05f, -0.56f}, {0, 0.05f, -0.605f}, 0.03f, 0.024f, 24, false); b.Torus({0, 0.05f, -0.605f}, {0, 0, 1}, 0.022f, 0.003f, 24, 6); b.M(M_PLAIN, JET, 0.95f).Cyl({0, 0.05f, -0.602f}, {0, 0.05f, -0.603f}, 0.021f, 0.021f, 20);
        b.M(M_GUNMETAL, STEEL, 0.4f, true).Cyl({0, 0.012f, -0.3f}, {0, 0.014f, -0.6f}, 0.0045f, 0.0045f, 10); b.Cyl({0, 0.014f, -0.6f}, {0, 0.028f, -0.62f}, 0.0045f, 0.006f, 10); b.Glow({255, 150, 50, 255}, 0.9f).Ball({0, 0.034f, -0.628f}, {0.006f, 0.008f, 0.01f}, 10, 7); b.glow = 0;
        b.M(M_POLYMER, POLY).Bevel({0, -0.012f, -0.24f}, {0.032f, 0.09f, 0.04f}, 0.012f); b.M(M_GUNMETAL, STEEL, 0.45f, true).Cyl({0, 0.09f, 0.03f}, {0, 0.06f, 0.18f}, 0.008f, 0.008f, 12); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.2f}, {0.04f, 0.11f, 0.022f}, 0.009f);
        b.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl({0.03f, 0.075f, -0.02f}, {0.045f, 0.08f, -0.02f}, 0.018f, 0.018f, 20); b.M(M_PLAIN, {236, 232, 220, 255}, 0.4f).Cyl({0.045f, 0.08f, -0.02f}, {0.0458f, 0.08f, -0.02f}, 0.0155f, 0.0155f, 20); b.M(M_PLAIN, CRIMSON, 0.4f).Box({0.0464f, 0.084f, -0.017f}, {0.0006f, 0.011f, 0.0018f}); // pressure gauge
        for (int i = 0; i < 10; i++) { float t = i / 10.0f, u = (i + 1) / 10.0f; auto h = [](float k) { return V3(-0.03f - 0.03f * sinf(k * PI), 0.03f - 0.07f * k, 0.02f - 0.2f * k); }; b.M(M_POLYMER, {40, 40, 42, 255}, 0.7f).Cyl(h(t), h(u), 0.0075f, 0.0075f, 10, false); } // hose
        for (float k : {-1.0f, 1.0f}) { m.M(M_RUST, k < 0 ? Color{226, 120, 90, 255} : Color{200, 190, 150, 255}, 0.6f).Cyl({k * 0.034f, -0.045f, -0.02f}, {k * 0.034f, -0.045f, -0.19f}, 0.032f, 0.032f, 24, false); m.Ball({k * 0.034f, -0.045f, -0.02f}, {0.032f, 0.032f, 0.022f}, 24, 10); m.Ball({k * 0.034f, -0.045f, -0.19f}, {0.032f, 0.032f, 0.022f}, 24, 10); for (float z : {-0.04f, -0.17f}) m.M(M_GUNMETAL, DARK, 0.5f, true).Torus({k * 0.034f, -0.045f, z}, {0, 0, 1}, 0.0325f, 0.003f, 24, 6); }
        s.M(M_GUNMETAL, BRASS, 0.35f, true).Torus({0, 0.078f, -0.14f}, {0, 1, 0}, 0.014f, 0.003f, 18, 6);
        WeaponModel& w = models[W_FLAMER]; w.muzzle = {0, 0.05f, -0.62f}; w.fore = {0, -0.012f, -0.24f}; w.eject = {0.02f, 0.09f, -0.12f}; w.sightY = 0.15f; w.sightZ = 0.05f; w.slideTravel = 0; w.magHand = {-0.04f, -0.08f, -0.1f}; w.magOut = {-0.08f, -0.34f, 0.06f}; w.hip = {0, -0.03f, 0}; Finish(w, b, m, s);
    }
    { // Thumper: six-shot drum launcher
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.05f, -0.005f}, {0.05f, 0.075f, 0.1f}, 0.012f); b.Bevel({0, 0.124f, -0.14f}, {0.03f, 0.014f, 0.34f}, 0.004f); b.Bevel({0, 0.095f, -0.27f}, {0.05f, 0.07f, 0.024f}, 0.008f); Pins(b, 0.025f, {{0.06f, 0.02f}, {0.035f, -0.02f}}, 0.004f); b.Cyl({0, 0.045f, -0.02f}, {0, 0.045f, -0.29f}, 0.009f, 0.009f, 14);
        b.M(M_GUNMETAL, {104, 108, 112, 255}, 0.5f, true); Tube(b, 0.084f, -0.27f, -0.54f, 0.0295f, 32); for (float z : {-0.29f, -0.41f, -0.53f}) b.Torus({0, 0.084f, z}, {0, 0, 1}, 0.0295f, 0.003f, 32, 6); b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.04f, -0.38f}, {0.046f, 0.042f, 0.15f}, 0.016f); for (int i = 0; i < 6; i++) b.M(M_PLAIN, {40, 24, 16, 255}, 0.9f).Box({0, 0.036f, -0.325f - i * 0.02f}, {0.0475f, 0.022f, 0.003f});
        b.M(M_WALNUT, WALNUT, 0.55f).Bevel({0, 0.032f, 0.15f}, {0.042f, 0.1f, 0.21f}, 0.018f); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.262f}, {0.046f, 0.112f, 0.02f}, 0.008f); Rail(b, 0.134f, 0.02f, -0.24f);
        b.M(M_GUNMETAL, DARK, 0.5f, true); for (float k : {-1.0f, 1.0f}) b.Bevel({k * 0.013f, 0.168f, -0.08f}, {0.004f, 0.05f, 0.012f}, 0.001f); for (int i = 0; i < 4; i++) b.Box({0, 0.155f + i * 0.012f, -0.08f}, {0.024f, 0.0014f, 0.003f}); b.Bevel({0, 0.142f, -0.52f}, {0.004f, 0.06f, 0.01f}, 0.001f);
        const float ay = 0.045f; m.M(M_GUNMETAL, STEEL, 0.4f, true).Cyl({0, ay, -0.065f}, {0, ay, -0.25f}, 0.068f, 0.068f, 36); // the drum turns about y = ay
        for (int i = 0; i < 6; i++) { float a = PI / 2 + i * PI / 3, c = cosf(a), q = sinf(a); m.M(M_PLAIN, JET, 0.9f).Cyl({c * 0.041f, ay + q * 0.041f, -0.2505f}, {c * 0.041f, ay + q * 0.041f, -0.2515f}, 0.0195f, 0.0195f, 20); m.M(M_PLAIN, {216, 170, 70, 255}, 0.45f).Ball({c * 0.041f, ay + q * 0.041f, -0.244f}, {0.016f, 0.016f, 0.013f}, 14, 8); m.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl({c * 0.041f, ay + q * 0.041f, -0.0635f}, {c * 0.041f, ay + q * 0.041f, -0.06f}, 0.019f, 0.019f, 18); float e = a + PI / 6; m.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({cosf(e) * 0.066f, ay + sinf(e) * 0.066f, -0.16f}, {0.014f, 0.014f, 0.13f}, 0.004f); }
        WeaponModel& w = models[W_LAUNCHER]; w.muzzle = {0, 0.084f, -0.56f}; w.fore = {0, 0.016f, -0.38f}; w.eject = {-0.03f, 0.08f, -0.05f}; w.sightY = 0.172f; w.sightZ = 0.02f; w.slideTravel = 0; w.magHand = {-0.05f, 0.0f, -0.16f}; w.magOut = {-0.16f, -0.05f, 0.02f}; w.drum = PI / 3; w.drumY = ay; Finish(w, b, m, s);
    }
    { // Toll: shoulder-fired rocket tube
        MeshBuilder b, m, s; Grip(b, POLY); const float y = 0.1f;
        b.M(M_GUNMETAL, {128, 138, 104, 255}, 0.65f, true); Tube(b, y, 0.42f, -0.56f, 0.05f, 36); b.Cyl({0, y, 0.42f}, {0, y, 0.54f}, 0.05f, 0.078f, 36, false); b.Cyl({0, y, 0.54f}, {0, y, 0.42f}, 0.074f, 0.046f, 36, false); b.Torus({0, y, 0.54f}, {0, 0, 1}, 0.076f, 0.004f, 36, 6);
        for (float z : {-0.54f, -0.4f, -0.12f, 0.12f, 0.38f}) b.M(M_GUNMETAL, DARK, 0.5f, true).Torus({0, y, z}, {0, 0, 1}, 0.0505f, 0.005f, 36, 8); b.M(M_WALNUT, WALNUT, 0.55f).Cyl({0, y, 0.02f}, {0, y, 0.3f}, 0.0555f, 0.0555f, 32); for (float z : {0.02f, 0.3f}) b.M(M_GUNMETAL, BRASS, 0.35f, true).Torus({0, y, z}, {0, 0, 1}, 0.055f, 0.003f, 32, 6);
        b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.034f, -0.06f}, {0.034f, 0.04f, 0.17f}, 0.008f); Pins(b, 0.017f, {{0.034f, 0.0f}, {0.034f, -0.12f}}); b.M(M_POLYMER, POLY).Bevel({0, 0.0f, -0.3f}, {0.034f, 0.1f, 0.042f}, 0.013f); b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0, 0.045f, -0.3f}, {0.04f, 0.02f, 0.06f}, 0.004f);
        b.Bevel({-0.062f, y + 0.02f, -0.12f}, {0.03f, 0.05f, 0.03f}, 0.006f); b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({-0.08f, y + 0.026f, -0.12f}, {0.03f, 0.012f, 0.12f}, 0.003f); for (float z : {-0.07f, -0.175f}) { b.Torus({-0.08f, y + 0.058f, z}, {0, 0, 1}, z > -0.1f ? 0.02f : 0.024f, 0.0032f, 28, 8); b.Bevel({-0.08f, y + 0.034f, z}, {0.012f, 0.014f, 0.01f}, 0.002f); } for (int i = 0; i < 4; i++) b.Box({-0.08f, y + 0.050f - i * 0.006f, -0.175f}, {0.016f - i * 0.003f, 0.0009f, 0.001f}); b.Glow({255, 90, 40, 255}, 0.9f).Ball({-0.08f, y + 0.058f, -0.176f}, {0.0012f, 0.0012f, 0.0012f}, 6, 5); b.glow = 0; // open ring sight
        b.M(M_PLAIN, {216, 176, 60, 255}, 0.6f).Cyl({0, y, -0.45f}, {0, y, -0.47f}, 0.0512f, 0.0512f, 36, false); b.Box({0.0512f, y, -0.26f}, {0.0008f, 0.014f, 0.16f});
        m.M(M_GUNMETAL, {150, 156, 120, 255}, 0.55f, true).Cyl({0, y, -0.5f}, {0, y, -0.6f}, 0.036f, 0.044f, 28, false); m.Cyl({0, y, -0.6f}, {0, y, -0.67f}, 0.044f, 0.03f, 28, false); m.M(M_PLAIN, CRIMSON, 0.4f).Cyl({0, y, -0.67f}, {0, y, -0.73f}, 0.03f, 0.008f, 28, false); m.M(M_GUNMETAL, BRASS, 0.3f, true).Ball({0, y, -0.732f}, {0.009f, 0.009f, 0.012f}, 14, 8);
        WeaponModel& w = models[W_ROCKET]; w.muzzle = {0, y, -0.74f}; w.fore = {0, -0.002f, -0.3f}; w.eject = {0, y, 0.2f}; w.sightY = y + 0.058f; w.sightZ = 0.0f; w.sightX = -0.08f; w.slideTravel = 0; w.magHand = {-0.03f, y - 0.02f, -0.62f}; w.magOut = {-0.14f, -0.42f, -0.3f}; w.hip = {0.05f, -0.03f, 0.03f}; Finish(w, b, m, s);
    }
    { // Quill: crossbow
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT);
        b.M(M_WALNUT, WALNUT, 0.5f).Bevel({0, 0.036f, -0.2f}, {0.04f, 0.04f, 0.46f}, 0.014f); b.Bevel({0, 0.03f, 0.16f}, {0.038f, 0.095f, 0.22f}, 0.018f); b.M(M_POLYMER, POLY).Bevel({0, 0.03f, 0.275f}, {0.042f, 0.104f, 0.018f}, 0.007f); b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.048f, -0.03f}, {0.044f, 0.034f, 0.13f}, 0.007f); Pins(b, 0.022f, {{0.048f, 0.015f}, {0.048f, -0.07f}});
        for (float k : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, STEEL, 0.35f, true).Bevel({k * 0.009f, 0.061f, -0.23f}, {0.006f, 0.008f, 0.36f}, 0.002f); // rails, then the limbs
            Vector3 p{k * 0.02f, 0.05f, -0.405f}; for (int i = 0; i < 12; i++) { float t = (i + 1) / 12.0f; Vector3 q{k * (0.02f + 0.2f * t), 0.05f, -0.405f - 0.03f * sinf(t * 2.4f) + 0.075f * t * t}; float w = Mix(0.012f, 0.0055f, t); b.M(M_GUNMETAL, i < 2 ? DARK : Color{120, 84, 60, 255}, 0.4f, true).Cyl(p, q, w * 1.05f, w, 10, false); p = q; }
            b.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl(p - V3(0, 0.007f, 0), p + V3(0, 0.007f, 0), 0.011f, 0.011f, 18); }
        b.M(M_GUNMETAL, DARK, 0.45f, true).Bevel({0, 0.044f, -0.41f}, {0.05f, 0.044f, 0.036f}, 0.009f); b.Torus({0, 0.022f, -0.462f}, {0, 1, 0}, 0.032f, 0.0045f, 20, 6); // foot stirrup
        Rail(b, 0.072f, 0.03f, -0.07f); Scope(b, 0.112f, 0.045f, -0.105f, 0.013f, 0.018f); b.M(M_PLAIN, {90, 120, 160, 255}, 0.05f).Cyl({0, 0.112f, -0.131f}, {0, 0.112f, -0.132f}, 0.0165f, 0.0165f, 18);
        for (int i = 0; i < 3; i++) { float z = -0.16f + i * 0.0f, x = 0.03f + i * 0.0085f; b.M(M_POLYMER, {60, 60, 64, 255}, 0.6f).Cyl({x, 0.03f, z}, {x, 0.03f, z - 0.2f}, 0.003f, 0.003f, 8); b.M(M_PLAIN, CRIMSON, 0.6f).Box({x, 0.03f, z + 0.012f}, {0.0012f, 0.014f, 0.026f}); } b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({0.036f, 0.03f, -0.2f}, {0.03f, 0.014f, 0.02f}, 0.003f); // quiver
        m.M(M_POLYMER, {40, 40, 44, 255}, 0.5f).Cyl({0, 0.069f, -0.06f}, {0, 0.069f, -0.41f}, 0.0036f, 0.0036f, 10); m.M(M_GUNMETAL, STEEL, 0.25f, true).Cyl({0, 0.069f, -0.41f}, {0, 0.069f, -0.445f}, 0.0065f, 0.0008f, 8); for (int i = 0; i < 3; i++) { float a = PI / 2 + i * 2 * PI / 3; Vector3 o{cosf(a) * 0.009f, 0.069f + sinf(a) * 0.009f, -0.085f}; m.M(M_PLAIN, CRIMSON, 0.6f).Box(o, {i ? 0.013f : 0.0012f, i ? 0.0012f : 0.013f, 0.04f}); }
        WeaponModel& w = models[W_CROSSBOW]; w.muzzle = {0, 0.069f, -0.46f}; w.fore = {0, 0.012f, -0.26f}; w.eject = {0, 0.07f, -0.08f}; w.sightY = 0.112f; w.sightZ = 0.045f; w.slideTravel = 0; w.magHand = {0.0f, 0.075f, -0.1f}; w.magOut = {-0.1f, -0.25f, 0.12f}; w.string = 0.22f; Finish(w, b, m, s);
    }
    { // Choir Lance: a tuned bronze resonator
        MeshBuilder b, m, s; Grip(b, WALNUT, M_WALNUT); const float y = 0.066f; const Color GLOW{255, 190, 100, 255};
        b.M(M_GUNMETAL, DARK, 0.4f, true).Bevel({0, 0.05f, -0.06f}, {0.05f, 0.07f, 0.22f}, 0.014f); Pins(b, 0.025f, {{0.04f, 0.02f}, {0.04f, -0.1f}}, 0.004f);
        b.M(M_GUNMETAL, BRASS, 0.28f, true).Lathe({0, 0, 0}, {{0.001f, 0}}, 3);
        for (int i = 0; i < 5; i++) { float z = -0.2f - i * 0.075f, r = 0.034f - i * 0.0028f; b.M(M_GUNMETAL, BRASS, 0.28f, true).Torus({0, y, z}, {0, 0, 1}, r, 0.0062f, 32, 10); b.Glow(GLOW, 0.22f).Torus({0, y, z - 0.02f}, {0, 0, 1}, r * 0.55f, 0.0028f, 24, 6); b.glow = 0; }
        for (int i = 0; i < 3; i++) { float a = PI / 2 + i * 2 * PI / 3; b.M(M_GUNMETAL, STEEL, 0.3f, true).Cyl({cosf(a) * 0.038f, y + sinf(a) * 0.038f, -0.14f}, {cosf(a) * 0.026f, y + sinf(a) * 0.026f, -0.66f}, 0.005f, 0.0035f, 12); }
        b.Glow(GLOW, 0.3f).Cyl({0, y, -0.15f}, {0, y, -0.56f}, 0.007f, 0.004f, 14, false); b.glow = 0; b.M(M_GUNMETAL, BRASS, 0.25f, true).Cyl({0, y, -0.56f}, {0, y, -0.6f}, 0.012f, 0.024f, 28, false); b.Cyl({0, y, -0.6f}, {0, y, -0.66f}, 0.024f, 0.034f, 28, false); b.Torus({0, y, -0.66f}, {0, 0, 1}, 0.034f, 0.003f, 28, 6); // bell mouth
        b.M(M_WALNUT, WALNUT, 0.45f).Bevel({0, 0.03f, -0.27f}, {0.04f, 0.034f, 0.17f}, 0.014f); b.Bevel({0, 0.034f, 0.15f}, {0.04f, 0.095f, 0.22f}, 0.02f); b.M(M_GUNMETAL, BRASS, 0.3f, true).Bevel({0, 0.034f, 0.262f}, {0.044f, 0.104f, 0.012f}, 0.005f); b.Bevel({0, 0.09f, -0.06f}, {0.02f, 0.012f, 0.2f}, 0.004f);
        b.M(M_GUNMETAL, DARK, 0.4f, true).Torus({0, 0.125f, -0.04f}, {0, 0, 1}, 0.018f, 0.0028f, 28, 6); b.Bevel({0, 0.1f, -0.04f}, {0.008f, 0.02f, 0.01f}, 0.002f); b.Glow({255, 200, 120, 255}, 0.8f).Ball({0, 0.125f, -0.04f}, {0.0011f, 0.0011f, 0.0011f}, 6, 5); b.glow = 0;
        m.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl({0, 0.012f, -0.1f}, {0, -0.07f, -0.1f}, 0.021f, 0.021f, 24); m.Glow(GLOW, 0.3f).Cyl({0, -0.012f, -0.1f}, {0, -0.052f, -0.1f}, 0.0216f, 0.0216f, 24, false); m.glow = 0; for (int i = 0; i < 6; i++) { float a = i * PI / 3; m.M(M_GUNMETAL, DARK, 0.4f, true).Bevel({cosf(a) * 0.022f, -0.032f, -0.1f + sinf(a) * 0.022f}, {0.004f, 0.044f, 0.004f}, 0.001f); }
        s.M(M_GUNMETAL, STEEL, 0.3f, true).Bevel({0.03f, 0.062f, -0.03f}, {0.016f, 0.01f, 0.02f}, 0.003f);
        WeaponModel& w = models[W_LANCE]; w.muzzle = {0, y, -0.67f}; w.fore = {0, 0.012f, -0.27f}; w.eject = {0.03f, 0.07f, -0.05f}; w.sightY = 0.125f; w.sightZ = -0.02f; w.slideTravel = 0.04f; w.magHand = {-0.004f, -0.07f, -0.1f}; Finish(w, b, m, s);
    }
    { MeshBuilder b; b.M(M_GUNMETAL, STEEL, 0.25f, true).Bevel({0, 0, -0.13f}, {0.004f, 0.03f, 0.17f}, 0.0015f); b.Tri({0.002f, 0.015f, -0.215f}, {0.002f, -0.015f, -0.215f}, {0, -0.012f, -0.25f}); b.Tri({-0.002f, -0.015f, -0.215f}, {-0.002f, 0.015f, -0.215f}, {0, -0.012f, -0.25f}); b.M(M_GUNMETAL, BRASS, 0.35f, true).Bevel({0, 0, -0.045f}, {0.014f, 0.055f, 0.012f}, 0.004f); b.M(M_WALNUT, WALNUT, 0.6f).Bevel({0, 0, 0.015f}, {0.02f, 0.03f, 0.11f}, 0.009f); knife.From(b); }
    { MeshBuilder b; b.M(M_POLYMER, {40, 40, 44, 255}, 0.5f).Cyl({0, 0, 0.38f}, {0, 0, 0.035f}, 0.006f, 0.006f, 10); b.M(M_GUNMETAL, STEEL, 0.25f, true).Cyl({0, 0, 0.035f}, {0, 0, 0}, 0.011f, 0.001f, 10); for (int i = 0; i < 3; i++) { float a = i * 2 * PI / 3; b.M(M_PLAIN, CRIMSON, 0.6f).Bevel({cosf(a) * 0.014f, sinf(a) * 0.014f, 0.34f}, {0.006f, 0.02f, 0.06f}, 0.001f); } bolt.From(b); }
    { MeshBuilder b; b.M(M_GUNMETAL, {150, 156, 120, 255}, 0.55f, true).Cyl({0, 0, 0.35f}, {0, 0, 0}, 0.032f, 0.044f, 24, false); b.Cyl({0, 0, 0}, {0, 0, -0.08f}, 0.044f, 0.03f, 24, false); b.M(M_PLAIN, CRIMSON, 0.4f).Cyl({0, 0, -0.08f}, {0, 0, -0.15f}, 0.03f, 0.006f, 24, false); for (int i = 0; i < 4; i++) { float a = i * PI / 2 + PI / 4; b.M(M_GUNMETAL, DARK, 0.5f, true).Bevel({cosf(a) * 0.05f, sinf(a) * 0.05f, 0.3f}, {0.05f, 0.05f, 0.08f}, 0.02f); } b.Glow({255, 190, 90, 255}, 1).Cyl({0, 0, 0.35f}, {0, 0, 0.36f}, 0.028f, 0.02f, 18); rocket.From(b); }
    { MeshBuilder b; b.M(M_GUNMETAL, BRASS, 0.3f, true).Cyl({0, 0, 0.05f}, {0, 0, 0}, 0.02f, 0.02f, 18); b.M(M_PLAIN, {216, 170, 70, 255}, 0.45f).Ball({0, 0, 0}, {0.02f, 0.02f, 0.035f}, 16, 10); shell40.From(b); }
    { MeshBuilder b; b.M(M_POLYMER, {200, 190, 170, 255}, 0.7f).Cyl({0, 0, 0}, {0, 0, -1}, 0.0022f, 0.0022f, 8, false); cord.From(b); }
}
void WeaponLibrary::Unload() {
    for (auto& m : models) { m.body.Unload(); m.mag.Unload(); m.slide.Unload(); }
    for (auto* p : {&arm[0], &arm[1], &grenade, &rotary, &knife, &bolt, &rocket, &shell40, &cord}) p->Unload();
    for (auto& t : iconTargets) UnloadRenderTexture(t); iconTargets.clear();
}
static void Cord(Renderer& r, const PartModel& cord, Vector3 a, Vector3 b, const Matrix& m, bool view) { Vector3 d = b - a; float l = Len(d); if (l > 1e-4f) cord.Submit(r, MatrixMultiply(MatrixMultiply(MatrixScale(1, 1, l), LookBasis(d, {0, 1, 0}, a)), m), 1, false, view); }
void WeaponLibrary::SubmitString(Renderer& r, const WeaponModel& w, const Matrix& m, float pull, bool view) const { if (w.string <= 0) return; Vector3 n{0, 0.067f, Mix(-0.335f, -0.075f, pull)}; for (float k : {-1.0f, 1.0f}) Cord(r, cord, {k * (w.string + 0.004f), 0.052f, -0.345f}, n, m, view); }
void WeaponLibrary::SubmitWorld(Renderer& r, int id, const Matrix& m) const {
    if (id < 0) { rotary.Submit(r, m); return; }
    const WeaponModel& w = models[id]; w.body.Submit(r, m); w.slide.Submit(r, m, 1, false); if (id != W_SHOTGUN) w.mag.Submit(r, m, 1, false); SubmitString(r, w, m, 1, false);
}
void WeaponLibrary::MakeIcons(Renderer& r) {
    for (int i = 0; i < W_COUNT; i++) {
        const WeaponModel& w = models[i]; BoundingBox b = w.body.scans.empty() ? w.body.built.box : w.box; for (auto* p : {&w.mag.built, &w.slide.built}) if (!p->parts.empty()) { b.min = Vector3Min(b.min, p->box.min); b.max = Vector3Max(b.max, p->box.max); }
        Vector3 c = (b.min + b.max) * 0.5f; c.x = 0; float width = std::max((b.max.z - b.min.z) * 1.06f, (b.max.y - b.min.y) * 1.1f * 512 / 192);
        iconTargets.push_back(r.Icon(512, 192, [&] { Matrix m = MatrixIdentity(); w.body.Submit(r, m, 1, false, true); w.slide.Submit(r, m, 1, false, true); if (i != W_SHOTGUN) w.mag.Submit(r, m, 1, false, true); SubmitString(r, w, m, 1, true); }, c, width)); icon[i] = iconTargets.back().texture; SetTextureFilter(icon[i], TEXTURE_FILTER_BILINEAR);
    }
}
