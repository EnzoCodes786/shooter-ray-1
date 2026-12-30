#include "World.h"
#include <cstring>
#include <set>
#include "ScanLibrary.h"

namespace {
struct Props { PartModel ammo, medkit, armor, tag, note, panel, charge, console, books, barrel, resonator, grenadeBox, drone, rotor; bool loaded = false; } P;
void LoadProps() {
    if (P.loaded) return; P.loaded = true;
    { MeshBuilder b; b.M(M_METAL, {84, 92, 70, 255}, 0.55f, true).Bevel({0, 0.11f, 0}, {0.36f, 0.22f, 0.2f}, 0.015f); b.M(M_METAL, {104, 112, 86, 255}, 0.5f, true).Bevel({0, 0.23f, 0}, {0.38f, 0.04f, 0.22f}, 0.01f); b.M(M_PLAIN, {222, 180, 70, 255}, 0.6f).Box({0, 0.12f, -0.102f}, {0.2f, 0.06f, 0.004f}); b.Box({0, 0.12f, 0.102f}, {0.2f, 0.06f, 0.004f}); b.M(M_METAL, {60, 62, 60, 255}, 0.4f, true).Torus({0, 0.26f, 0}, {0, 0, 1}, 0.05f, 0.008f, 14, 5); P.ammo.From(b); }
    { MeshBuilder b; b.M(M_PLAIN, {226, 224, 214, 255}, 0.5f).Bevel({0, 0.13f, 0}, {0.42f, 0.26f, 0.18f}, 0.03f); b.M(M_PLAIN, {60, 150, 110, 255}, 0.5f); for (float s : {-1.0f, 1.0f}) { b.Box({0, 0.13f, s * 0.091f}, {0.05f, 0.16f, 0.004f}); b.Box({0, 0.13f, s * 0.091f}, {0.16f, 0.05f, 0.004f}); } b.Box({0, 0.261f, 0}, {0.16f, 0.004f, 0.05f}); b.Box({0, 0.261f, 0}, {0.05f, 0.004f, 0.14f}); P.medkit.From(b); }
    { MeshBuilder b; b.M(M_METAL, {96, 110, 124, 255}, 0.45f, true).Bevel({0, 0.26f, 0}, {0.36f, 0.42f, 0.07f}, 0.03f); b.M(M_METAL, {196, 146, 50, 255}, 0.4f, true).Box({0, 0.4f, -0.037f}, {0.14f, 0.02f, 0.004f}); b.M(M_CLOTH, {50, 52, 54, 255}).Box({-0.12f, 0.46f, 0}, {0.05f, 0.1f, 0.09f}); b.Box({0.12f, 0.46f, 0}, {0.05f, 0.1f, 0.09f}); P.armor.From(b); }
    { MeshBuilder b; b.M(M_METAL, {212, 150, 70, 255}, 0.25f, true).Bevel({0, 0, 0}, {0.085f, 0.05f, 0.006f}, 0.003f); b.Torus({-0.05f, 0.012f, 0}, {0, 0, 1}, 0.012f, 0.002f, 12, 5); b.Glow({255, 180, 90, 255}, 0.08f).Box({0.004f, 0.006f, 0.0035f}, {0.055f, 0.004f, 0.001f}); b.Box({0.004f, -0.008f, 0.0035f}, {0.04f, 0.004f, 0.001f}); P.tag.From(b); }
    { MeshBuilder b; b.M(M_PLAIN, {224, 212, 180, 255}, 0.95f).Box({0, 0.006f, 0}, {0.21f, 0.004f, 0.29f}); b.Box({0.02f, 0.01f, 0.015f}, {0.21f, 0.004f, 0.29f}); b.M(M_PLAIN, {60, 54, 50, 255}); for (int i = 0; i < 8; i++) b.Box({0.02f, 0.0125f, -0.09f + i * 0.026f}, {0.15f, 0.001f, 0.005f}); P.note.From(b); }
    { MeshBuilder b; b.M(M_METAL, {110, 118, 122, 255}, 0.5f, true).Bevel({0, 1.2f, 0}, {0.6f, 0.8f, 0.2f}, 0.03f); b.M(M_METAL, {54, 58, 62, 255}, 0.5f, true).Box({0, 1.2f, 0.102f}, {0.46f, 0.62f, 0.01f}); b.M(M_PLAIN, {190, 50, 36, 255}, 0.4f).Bevel({0.1f, 1.15f, 0.14f}, {0.07f, 0.26f, 0.06f}, 0.015f); b.Glow({255, 170, 60, 255}, 0.7f).Box({-0.12f, 1.38f, 0.108f}, {0.1f, 0.05f, 0.01f}); b.glow = 0; b.M(M_RUST, {120, 120, 116, 255}).Cyl({-0.18f, 0, 0}, {-0.18f, 0.82f, 0}, 0.035f, 0.035f, 8); b.Cyl({0.18f, 1.6f, 0}, {0.18f, 2.4f, 0}, 0.035f, 0.035f, 8); P.panel.From(b); }
    { MeshBuilder b; b.M(M_CLOTH, {92, 90, 66, 255}).Bevel({0, 0.09f, 0}, {0.36f, 0.18f, 0.24f}, 0.03f); b.M(M_METAL, {60, 62, 64, 255}, 0.4f, true).Bevel({0, 0.2f, 0}, {0.18f, 0.06f, 0.12f}, 0.01f); b.Glow({255, 50, 30, 255}, 0.9f).Box({0.05f, 0.235f, 0}, {0.03f, 0.01f, 0.03f}); P.charge.From(b); }
    { MeshBuilder b; // a writing box full of ledgers, on trestles
      for (float x : {-0.5f, 0.5f}) for (float z : {-0.2f, 0.2f}) b.M(M_WOOD, {170, 140, 108, 255}, 0.9f).Cyl({x * 1.08f, 0, z * 1.35f}, {x, 0.76f, z}, 0.032f, 0.034f, 10); b.Bevel({0, 0.79f, 0}, {1.3f, 0.055f, 0.62f}, 0.012f);
      b.M(M_WALNUT, WHITE, 0.6f); b.Bevel({0, 0.93f, 0.17f}, {0.82f, 0.22f, 0.024f}, 0.006f); b.Bevel({0, 0.93f, -0.17f}, {0.82f, 0.22f, 0.024f}, 0.006f); for (float x : {-0.4f, 0.4f}) b.Bevel({x, 0.93f, 0}, {0.024f, 0.22f, 0.32f}, 0.006f);
      const Color c[] = {{120, 52, 40, 255}, {54, 72, 62, 255}, {96, 74, 48, 255}, {48, 54, 76, 255}, {110, 88, 60, 255}}; for (int k = 0; k < 9; k++) { float x = -0.33f + k * 0.082f, h = 0.24f + 0.025f * (k * 7 % 4); b.M(M_LEATHER, c[k % 5], 0.7f).Bevel({x, 0.82f + h / 2, 0}, {0.064f, h, 0.21f}, 0.008f); b.M(M_PLAIN, {222, 210, 180, 255}, 0.95f).Box({x, 0.823f + h / 2, 0.004f}, {0.048f, h + 0.001f, 0.196f}); b.M(M_GUNMETAL, {206, 164, 90, 255}, 0.35f, true).Box({x, 0.88f + h / 2, 0.1055f}, {0.050f, 0.008f, 0.002f}); }
      b.M(M_LEATHER, {120, 52, 40, 255}, 0.7f).Bevel({0.52f, 0.83f, 0.08f}, {0.2f, 0.03f, 0.27f}, 0.008f); b.M(M_PLAIN, {60, 50, 40, 255}, 0.4f).Cyl({-0.52f, 0.817f, 0.1f}, {-0.52f, 0.87f, 0.1f}, 0.028f, 0.024f, 16); P.books.From(b); }
    { MeshBuilder b; b.M(M_METAL, {74, 80, 88, 255}, 0.45f, true).Bevel({0, 0.5f, 0}, {1.3f, 1.0f, 0.55f}, 0.05f); b.M(M_METAL, {186, 128, 62, 255}, 0.35f, true).Box({0, 1.02f, 0}, {1.34f, 0.03f, 0.6f}); b.M(M_POLYMER, {70, 68, 62, 255}, 0.6f).Bevel({0, 1.28f, -0.13f}, {1.02f, 0.54f, 0.12f}, 0.03f); b.Glow({20, 34, 30, 255}, 0.02f).Bevel({-0.12f, 1.28f, -0.068f}, {0.66f, 0.40f, 0.02f}, 0.008f); b.glow = 0; // screen with a waveform
      for (int i = 0; i < 44; i++) { float h = 0.02f + 0.15f * fabsf(sinf(i * 0.71f) * sinf(i * 0.23f + 0.6f)); b.Glow({255, 176, 84, 255}, 0.16f).Box({-0.42f + i * 0.0138f, 1.29f, -0.0565f}, {0.0062f, h * 2, 0.002f}); } for (int i = 0; i < 5; i++) b.Glow({70, 200, 170, 255}, 0.03f).Box({-0.12f, 1.12f + i * 0.08f, -0.0572f}, {0.62f, 0.002f, 0.001f}); b.glow = 0;
      for (int i = 0; i < 3; i++) { b.M(M_GUNMETAL, {190, 186, 176, 255}, 0.35f, true).Cyl({0.36f, 1.14f + i * 0.14f, -0.07f}, {0.36f, 1.14f + i * 0.14f, -0.035f}, 0.042f, 0.036f, 24); b.M(M_PLAIN, {220, 210, 190, 255}, 0.5f).Box({0.36f, 1.165f + i * 0.14f, -0.033f}, {0.006f, 0.022f, 0.003f}); }
      for (float s : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, {170, 168, 160, 255}, 0.35f, true).Cyl({0.02f + s * 0.17f, 1.035f, 0.12f}, {0.02f + s * 0.17f, 1.05f, 0.12f}, 0.13f, 0.13f, 32); b.M(M_POLYMER, {54, 38, 30, 255}, 0.4f).Cyl({0.02f + s * 0.17f, 1.05f, 0.12f}, {0.02f + s * 0.17f, 1.064f, 0.12f}, 0.105f, 0.105f, 32); b.M(M_GUNMETAL, {210, 170, 100, 255}, 0.3f, true).Cyl({0.02f + s * 0.17f, 1.05f, 0.12f}, {0.02f + s * 0.17f, 1.075f, 0.12f}, 0.035f, 0.03f, 20); }
      b.M(M_METAL, {186, 128, 62, 255}, 0.35f, true); b.M(M_METAL, {186, 128, 62, 255}, 0.35f, true).Cyl({0.35f, 1.03f, 0.14f}, {0.35f, 1.2f, 0.2f}, 0.015f, 0.015f, 8); b.Ball({0.35f, 1.22f, 0.21f}, {0.04f, 0.04f, 0.04f}, 10, 7); for (int i = 0; i < 6; i++) { b.Glow(i % 2 ? Color{90, 230, 255, 255} : Color{255, 120, 50, 255}, 0.12f).Bevel({-0.52f + (i % 3) * 0.06f, 1.042f, 0.08f + (i / 3) * 0.07f}, {0.034f, 0.016f, 0.034f}, 0.004f); } b.glow = 0; P.console.From(b); }
    { MeshBuilder b; b.M(M_METAL, {164, 44, 30, 255}, 0.5f, true).Lathe({0, 0, 0}, {{0.001f, 0}, {0.29f, 0}, {0.29f, 0.29f}, {0.31f, 0.31f}, {0.29f, 0.33f}, {0.29f, 0.6f}, {0.31f, 0.62f}, {0.29f, 0.64f}, {0.29f, 0.9f}, {0.31f, 0.92f}, {0.27f, 0.93f}, {0.27f, 0.89f}, {0.001f, 0.89f}}, 18); b.M(M_PLAIN, {232, 190, 60, 255}, 0.6f).Cyl({0, 0.4f, 0}, {0, 0.53f, 0}, 0.293f, 0.293f, 18, false); P.barrel.From(b); }
    { MeshBuilder b; b.M(M_METAL, {60, 64, 70, 255}, 0.4f, true).Lathe({0, 0, 0}, {{0.6f, 0}, {0.6f, 0.2f}, {0.35f, 0.4f}, {0.001f, 0.4f}}, 20); for (int i = 0; i < 3; i++) { float a = i * 2.094f; b.Cyl({cosf(a) * 0.5f, 0.2f, sinf(a) * 0.5f}, {cosf(a) * 0.32f, 2.5f, sinf(a) * 0.32f}, 0.04f, 0.035f, 8); } b.M(M_METAL, {204, 142, 66, 255}, 0.28f, true).Lathe({0, 1.0f, 0}, {{0.5f, 0}, {0.47f, 0.06f}, {0.36f, 0.35f}, {0.3f, 0.8f}, {0.2f, 1.0f}, {0.001f, 1.05f}}, 26); b.Glow({255, 180, 80, 255}, 0.8f).Ball({0, 1.05f, 0}, {0.16f, 0.16f, 0.16f}, 12, 8); b.Torus({0, 2.4f, 0}, {0, 1, 0}, 0.34f, 0.03f, 20, 6); b.glow = 0; P.resonator.From(b); }
    { MeshBuilder b; b.M(M_WOOD, {120, 124, 90, 255}).Bevel({0, 0.09f, 0}, {0.34f, 0.18f, 0.24f}, 0.01f); for (int i = 0; i < 3; i++) b.M(M_METAL, {84, 90, 70, 255}, 0.5f, true).Ball({-0.1f + i * 0.1f, 0.2f, 0}, {0.04f, 0.05f, 0.04f}, 10, 7); P.grenadeBox.From(b); }
    { MeshBuilder b; b.M(M_POLYMER, {52, 56, 62, 255}, 0.5f).Bevel({0, 0, 0}, {0.2f, 0.075f, 0.26f}, 0.02f); b.M(M_GUNMETAL, {120, 124, 128, 255}, 0.4f, true).Cyl({0, -0.05f, -0.06f}, {0, -0.05f, -0.24f}, 0.014f, 0.012f, 8); // a small gun below
      for (float x : {-1.0f, 1.0f}) for (float z : {-1.0f, 1.0f}) { b.M(M_METAL, {90, 96, 100, 255}, 0.45f, true).Cyl({x * 0.08f, 0.01f, z * 0.1f}, {x * 0.23f, 0.03f, z * 0.23f}, 0.012f, 0.012f, 6); b.Cyl({x * 0.23f, 0.01f, z * 0.23f}, {x * 0.23f, 0.06f, z * 0.23f}, 0.022f, 0.02f, 8); }
      b.Glow({90, 230, 255, 255}, 0.7f).Ball({0, 0, -0.13f}, {0.03f, 0.024f, 0.02f}, 10, 7); P.drone.From(b); }
    { MeshBuilder b; b.M(M_POLYMER, {30, 32, 36, 255}, 0.6f).Box({0, 0, 0}, {0.24f, 0.004f, 0.022f}); P.rotor.From(b); }
}
int PersonModel(int sp) { return sp == (int)Speaker::Dov ? 0 : sp == (int)Speaker::Ilke ? 1 : 2; }
}
void World::LoadPeople() { LoadProps(); if (!peopleLoaded) { personModel[0].BuildPerson(Speaker::Dov); personModel[1].BuildPerson(Speaker::Ilke); personModel[2].BuildPerson(Speaker::Wick); peopleLoaded = true; } }
void World::UnloadPeople() {
    if (peopleLoaded) for (auto& m : personModel) m.Unload();
    if (P.loaded) for (PartModel* m : {&P.ammo, &P.medkit, &P.armor, &P.tag, &P.note, &P.panel, &P.charge, &P.console, &P.books, &P.barrel, &P.resonator, &P.grenadeBox, &P.drone, &P.rotor}) m->Unload();
    P.loaded = peopleLoaded = false;
}
void World::Reset() {
    grenades.clear(); shots.clear(); fires.clear(); bolts.clear(); feed.clear(); quiet = false; flashes.clear(); rings.clear(); smokes.clear(); fx.Clear(); enemies.Clear(); acc = aiAcc = 0; time = 0; marksmanT = 0; focus = -1; useHold = 0; kills = shotsFired = shotsHit = 0; combatHeat = 0; camera.trauma = 0; hitMarker = 0; shieldT = slowT = scanT = 0; player.guard = 1; drone = {}; strikes.clear(); onTarget = false; enemies.tier = std::clamp(level.index + difficulty - 1, 1, 8);
    people.assign(level.items.size(), {}); peopleBones.assign(level.items.size(), {}); fx.SetWeather(level.env.weather);
}
bool World::SmokeBetween(Vector3 a, Vector3 b) const { Vector3 d = Norm(b - a); float l = Dist(a, b); for (auto& s : smokes) { float t = std::clamp(Dot(s.pos + V3(0, 1, 0) - a, d), 0.0f, l); if (Dist(a + d * t, s.pos + V3(0, 1, 0)) < 1.8f) return true; } return false; }

// ------------------------------------------------------------------ combat
void World::BreakBarrel(int i) {
    Barrel& b = level.barrels[i]; if (b.dead) return;
    b.dead = true; level.world.boxes[b.collider].active = false;
    if (level.index == 8) { fx.Explosion(b.pos + V3(0, 1.2f, 0), 0.6f); fx.Sparks(b.pos + V3(0, 1.3f, 0), {0, 1, 0}, 40, {255, 200, 110, 255}); audio.PlayAt(SFX_BREAK, b.pos, 1, 90); camera.Shake(0.3f); Flash(b.pos + V3(0, 1.3f, 0), {16, 10, 4}, 14, 0.4f); }
    else Explode(b.pos + V3(0, 0.5f, 0), 6.0f, 150, false);
}
void World::Explode(Vector3 p, float radius, float dmg, bool hostile) {
    fx.Explosion(p, radius / 4.5f); Flash(p, {34, 18, 8}, radius * 3.4f, 0.35f);
    float d = Dist(p, player.Eye()); audio.PlayAt(SFX_EXPLOSION, p, 1, 130, GRng().R(0.92f, 1.05f), Occlusion(p)); camera.Shake(Sat(1 - d / 28) * 0.75f);
    auto fall = [&](Vector3 q) { float k = Sat(1 - Dist(p, q) / radius); return level.world.Clear(p + V3(0, 0.25f, 0), q, C_SHOT) ? k : k * 0.15f; };
    float k = fall(player.body.pos + V3(0, 1, 0)); if (k > 0) player.Hurt(dmg * k * (hostile ? 0.55f : 0.6f), p, audio);
    for (auto& e : enemies.pool) if (e.active && !e.dead) { Vector3 c = e.body.pos + V3(0, 1, 0); float f = fall(c); if (f > 0) enemies.Damage(*this, e, dmg * f * (e.Boss() ? 0.7f : hostile ? 0.3f : 1.0f), 0.4f, Norm(c - p + V3(0, 0.6f, 0)), c, false); }
    for (int i = 0; i < (int)level.barrels.size(); i++) { auto& b = level.barrels[i]; if (!b.dead && b.fuse < 0 && Dist(b.pos, p) < radius * 0.8f && Dist(b.pos, p) > 0.6f) { if (level.index == 8) { if ((b.hp -= dmg * 0.6f) <= 0) BreakBarrel(i); } else b.fuse = GRng().R(0.12f, 0.35f); } }
    enemies.Noise(*this, p, 60, true);
}
void World::Shockwave(Vector3 p, float speed, float mx) { rings.push_back({p, 0.5f, speed, mx, false}); fx.Ring(p + V3(0, 0.1f, 0), 0.5f, mx, (mx - 0.5f) / speed, {255, 190, 110, 255}); audio.PlayAt(SFX_SHOCK, p, 1, 110); }
Vector3 World::EnemyShot(Vector3 from, Vector3 dir, float dmg, Color tr) {
    RayHit h = level.world.Raycast(from, dir, 160, C_SHOT);
    // Player as a vertical capsule.
    Vector3 a = player.body.pos + V3(0, 0.3f, 0), b = player.body.pos + V3(0, player.body.height - 0.18f, 0); float best = 1e9f, at = 0;
    for (int i = 0; i <= 5; i++) { Vector3 c = Mix(a, b, i / 5.0f); float t = Dot(c - from, dir); if (t < 0) continue; float d = Dist(from + dir * t, c); if (d < best) { best = d; at = t; } }
    bool hit = best < 0.29f && at < h.dist && !player.dead; Vector3 end = hit ? from + dir * at : h.pos;
    fx.Tracer(from, end, tr, 0.02f);
    if (hit) { float fallen = Mix(1, 0.55f, Sat((at - 18) / 60)); player.Hurt(dmg * fallen, from, audio); camera.Shake(0.12f + dmg * 0.004f); }
    else { if (h.hit) { fx.Impact(h.pos, h.normal, h.surf); if (Dist(h.pos, player.body.pos) < 18) audio.PlayAt(h.surf == S_METAL ? SFX_IMPACT_METAL : SFX_IMPACT, h.pos, 0.4f, 30, GRng().R(0.9f, 1.15f)); } if (best < 1.6f && at < h.dist) audio.PlayAt(SFX_WHIZ, player.Eye() + GRng().Unit(), 0.5f, 20, GRng().R(0.9f, 1.2f)); }
    return end;
}
void World::FirePlayer() {
    const WeaponDef& d = Def(player.arms.cur); shotsFired++;
    Vector3 eye = player.Eye(), base = DirFromAngles(player.yaw + player.recoil.x * DEG2RAD, player.pitch + player.recoil.y * DEG2RAD); float sp = player.Spread() * DEG2RAD;
    if (player.arms.Is(WF_SCOPE) && player.ads > 0.85f) base = Norm(camera.cam.target - camera.cam.position); // what the scope shows, sway included
    if (aimAssist && (d.attack == Attack::Bullet || d.attack == Attack::Bolt || d.attack == Attack::Beam)) { // a shot that would just miss is drawn towards the nearest visible target
        float lim = (aimAssist == 2 ? 0.045f : 0.022f) * Mix(1, 0.7f, player.ads), best = lim; Vector3 to{};
        for (auto& e : enemies.pool) if (e.active && !e.dead) for (Vector3 q : {e.pose.head, Mix(e.pose.neck, e.pose.pelvis, 0.35f)}) { Vector3 v = q - eye; float l = Len(v), a = acosf(std::clamp(Dot(v * (1 / std::max(l, 0.01f)), base), -1.0f, 1.0f)); if (l > 0.5f && l < 110 && a < best && level.world.Clear(eye, q, C_SHOT)) { best = a; to = v * (1 / l); } }
        if (best < lim) base = Norm(Mix(base, to, aimAssist == 2 ? 0.85f : 0.6f));
    }
    bool any = false, killed = false, head = false, silent = d.noise < 20; Vector3 muzzle = player.lastMuzzle;
    if (d.attack != Attack::Bullet) {
        Vector3 dir = Norm(base + GRng().Unit() * (sp * sqrtf(GRng().F())));
        if (d.attack == Attack::Beam) FireBeam(eye, dir, muzzle);
        else { // projectiles leave the muzzle but fly to the point under the crosshair
            RayHit h = level.world.Raycast(eye, dir, 120, C_SHOT); Vector3 from = level.world.Clear(eye, muzzle, C_SHOT) ? muzzle : eye + dir * 0.2f, to = h.dist > 3 ? eye + dir * h.dist : eye + dir * 3;
            Vector3 v = Norm(to - from) * d.speed; if (d.attack == Attack::Grenade) v = v + V3(0, 2.0f, 0); if (d.attack == Attack::Flame) v = v + player.body.vel * 0.6f;
            shots.push_back({d.attack, player.arms.cur, from, v, d.attack == Attack::Flame ? 0.75f : 6.0f});
            if (d.attack == Attack::Rocket) { Vector3 b = eye - base * 0.8f; for (int i = 0; i < 10; i++) fx.Smoke(b - base * (i * 0.12f) + GRng().Unit() * 0.12f, 0.6f, {190, 186, 180, 90}, 1.4f); Flash(b, {18, 11, 5}, 9, 0.12f); }
            else if (d.attack == Attack::Grenade) { fx.Smoke(muzzle, 0.3f, {180, 180, 178, 80}, 0.8f); Flash(muzzle, {5, 3.2f, 1.6f}, 6, 0.05f); }
        }
        player.AddRecoil(); camera.Shake(d.shake); audio.Play(d.shot, d.attack == Attack::Flame ? 0.5f : 0.8f, GRng().R(0.96f, 1.04f)); enemies.Noise(*this, player.body.pos, d.noise, d.noise > 10); return;
    }
    quiet = silent;
    for (int i = 0; i < d.pellets; i++) {
        Vector3 dir = Norm(base + GRng().Unit() * (sp * sqrtf(GRng().F())));
        RayHit h = level.world.Raycast(eye, dir, 300, C_SHOT); EnemyHit e = enemies.Raycast(eye, dir, h.dist); Vector3 end = e.e ? e.pos : h.pos;
        if (i % 3 == 0 && Dist(muzzle, end) > 2) fx.Tracer(muzzle, end, {255, 214, 150, 255}, 0.012f);
        if (e.e) {
            float dm = d.damage * Mix(1, d.minDamage, Sat((e.dist - d.falloffStart) / (d.falloffEnd - d.falloffStart))) * (e.head ? d.headMult : e.limb ? 0.75f : 1.0f); bool was = e.e->dead;
            enemies.Damage(*this, *e.e, dm, d.pierce, dir, e.pos, e.head, e.back); fx.Impact(e.pos, Neg(dir), S_FLESH); any = true; head |= e.head; killed |= !was && e.e->dead;
        } else if (h.hit) {
            fx.Impact(h.pos, h.normal, h.surf); if (i < 2) audio.PlayAt(h.surf == S_METAL ? SFX_IMPACT_METAL : SFX_IMPACT, h.pos, 0.35f, 40, GRng().R(0.9f, 1.15f));
            for (int k = 0; k < (int)level.barrels.size(); k++) if (level.barrels[k].collider == h.collider && !level.barrels[k].dead) { any = true; if ((level.barrels[k].hp -= d.damage) <= 0) BreakBarrel(k); }
            enemies.Noise(*this, h.pos, silent ? 4.0f : 9.0f, true);
        }
    }
    quiet = false; if (any) MarkHit(head, killed);
    player.AddRecoil(); camera.Shake(d.shake); bool scope = (d.flags & WF_SCOPE) && player.ads > 0.85f; if (scope) Flash(muzzle, {8, 5.2f, 2.6f}, 9, 0.055f); else if (silent) fx.Smoke(muzzle, 0.12f, {170, 168, 164, 60}, 0.4f); else { fx.Muzzle(muzzle, base, d.pellets > 1 || d.damage > 60 ? 0.9f : 0.55f); Flash(muzzle, V3(8, 5.2f, 2.6f) * (d.damage > 60 || d.pellets > 1 ? 1.8f : 1), 9, 0.055f); }
    if (!(d.flags & (WF_PUMP | WF_BOLT | WF_NOSHELL))) { Vector3 r{cosf(player.yaw), 0, sinf(player.yaw)}; fx.Shell(muzzle - base * 0.35f + r * 0.04f, r * GRng().R(1.6f, 2.6f) + V3(0, GRng().R(1.4f, 2.2f), 0), false); }
    audio.Play(d.shot, 0.72f, GRng().R(0.97f, 1.03f)); enemies.Noise(*this, player.body.pos, d.noise, true);
}
void World::FireBeam(Vector3 eye, Vector3 dir, Vector3 muzzle) { // passes through everyone in line, stops at walls
    const WeaponDef& d = Def(W_LANCE); RayHit h = level.world.Raycast(eye, dir, 200, C_SHOT); std::set<Enemy*> seen; bool head = false, killed = false; Vector3 o = eye; float left = h.dist;
    for (int i = 0; i < 24 && left > 0.1f; i++) {
        EnemyHit e = enemies.Raycast(o, dir, left); if (!e.e) break;
        if (seen.insert(e.e).second) { bool was = e.e->dead; enemies.Damage(*this, *e.e, d.damage * (e.head ? d.headMult : 1), d.pierce, dir, e.pos, e.head, e.back); fx.Sparks(e.pos, Neg(dir), 14, {255, 200, 110, 255}); fx.Impact(e.pos, Neg(dir), S_FLESH); head |= e.head; killed |= !was && e.e->dead; }
        float step = e.dist + 0.35f; o = o + dir * step; left -= step;
    }
    if (!seen.empty()) MarkHit(head, killed);
    if (h.hit) { fx.Impact(h.pos, h.normal, h.surf); fx.Sparks(h.pos, h.normal, 30, {255, 200, 110, 255}); fx.Ring(h.pos + h.normal * 0.05f, 0.1f, 1.6f, 0.35f, {255, 200, 120, 255}); Flash(h.pos, {14, 9, 4}, 9, 0.25f); for (int k = 0; k < (int)level.barrels.size(); k++) if (level.barrels[k].collider == h.collider) BreakBarrel(k); }
    float L = std::min(h.dist, 200.0f); for (int k = 0; k < 4; k++) fx.Tracer(muzzle, eye + dir * L, k < 2 ? Color{255, 236, 200, 255} : Color{255, 170, 70, 255}, k < 2 ? 0.03f : 0.09f); for (float s = 1; s < std::min(L, 30.0f); s += 1.4f) fx.Sparks(muzzle + dir * s, GRng().Unit(), 1, {255, 190, 100, 255});
    Flash(muzzle, {16, 10, 4.5f}, 14, 0.16f);
}
void World::UpdateShots(float dt) {
    for (auto& s : shots) {
        const WeaponDef& d = Def(s.weapon); s.age += dt; s.life -= dt; float speed = Len(s.vel);
        if (s.kind == Attack::Rocket) { s.vel = s.vel * (1 + dt * 1.6f); s.spin += dt * 6; if (GRng().Chance(0.9f)) fx.Smoke(s.pos - s.vel * 0.012f, 0.42f, {196, 190, 182, 90}, 1.5f); fx.Flame(s.pos - s.vel * 0.014f, s.vel * 0.1f, 0.28f, 0.14f); fx.Flare(s.pos - s.vel * 0.01f, 0.5f, {255, 180, 90, 255}, 4); Flash(s.pos, {9, 5.5f, 2.4f}, 9, 0.04f); }
        else if (s.kind == Attack::Grenade) { s.vel.y -= 13 * dt; s.spin += dt * 14; } else if (s.kind == Attack::Bolt) s.vel.y -= 5 * dt; else if (s.kind == Attack::Flame) { s.vel = s.vel * (1 - dt * 1.5f) + V3(0, 1.2f * dt, 0); if (GRng().Chance(0.75f)) fx.Flame(s.pos + GRng().Unit() * 0.08f, s.vel * 0.55f, 0.34f + s.age * 1.9f, 0.26f); }
        Vector3 step = s.vel * dt; float l = Len(step); if (l < 1e-5f) continue; Vector3 dir = step * (1 / l); RayHit h = level.world.Raycast(s.pos, dir, l + 0.02f, C_SHOT); float reach = h.hit ? h.dist : l; EnemyHit e = enemies.Raycast(s.pos, dir, reach + 0.05f);
        if (!e.e && s.kind == Attack::Flame) { float rad = 0.25f + s.age * 1.1f; for (auto& q : enemies.pool) if (q.active && !q.dead) { Vector3 c = q.body.pos + V3(0, std::clamp(s.pos.y - q.body.pos.y, 0.3f, 1.6f), 0); if (Dist(c, s.pos) < rad + 0.3f) { e.e = &q; e.pos = c; break; } } }
        if (e.e) {
            bool was = e.e->dead;
            if (s.kind == Attack::Flame) { enemies.Damage(*this, *e.e, d.damage, d.pierce, dir, e.pos, false); e.e->burn = e.e->Boss() ? 1.5f : 3.5f; hitMarker = std::max(hitMarker, 0.08f); shotsHit++; }
            else if (s.kind == Attack::Bolt) { quiet = true; enemies.Damage(*this, *e.e, d.damage * (e.head ? d.headMult : 1), d.pierce, dir, e.pos, e.head, e.back); quiet = false; fx.Impact(e.pos, Neg(dir), S_FLESH); audio.PlayAt(SFX_IMPACT, e.pos, 0.6f, 14); MarkHit(e.head, !was && e.e->dead); level.items.size() < 400 ? (void)bolts.push_back({MatrixIdentity(), e.e->body.pos, 40}) : (void)0; }
            else { int before = kills; if (s.kind == Attack::Rocket) enemies.Damage(*this, *e.e, 90, d.pierce, dir, e.pos, false); Explode(e.pos - dir * 0.2f, d.blast, d.damage, false); MarkHit(false, kills > before); }
            s.life = -1; continue;
        }
        if (h.hit) {
            for (int k = 0; k < (int)level.barrels.size(); k++) { auto& b = level.barrels[k]; if (b.collider == h.collider && !b.dead) { if (s.kind == Attack::Flame) { if (b.fuse < 0 && level.index != 8) b.fuse = 0.7f; else if (level.index == 8 && (b.hp -= d.damage) <= 0) BreakBarrel(k); } else BreakBarrel(k); } }
            if (s.kind == Attack::Flame) { if (h.normal.y > 0.6f && fires.size() < 28) { bool near = false; for (auto& f : fires) if (Dist(f.pos, h.pos) < 0.55f) { f.life = 3.5f; near = true; } if (!near) fires.push_back({h.pos, 3.5f}); } }
            else if (s.kind == Attack::Bolt) { fx.Impact(h.pos, h.normal, h.surf); audio.PlayAt(h.surf == S_METAL ? SFX_IMPACT_METAL : SFX_IMPACT, h.pos, 0.5f, 25); enemies.Noise(*this, h.pos, 6, false); bolts.push_back({LookBasis(dir, {0, 1, 0}, h.pos - dir * 0.02f), h.pos, 60}); }
            else { int before = kills; Explode(h.pos + h.normal * 0.15f, d.blast, d.damage, false); if (kills > before) MarkHit(false, true); }
            s.life = -1; continue;
        }
        s.pos = s.pos + step; if (s.life <= 0 && (s.kind == Attack::Grenade || s.kind == Attack::Rocket)) Explode(s.pos, d.blast, d.damage, false); (void)speed;
    }
    std::erase_if(shots, [](const Projectile& s) { return s.life <= 0; });
    // Bolts can be picked up again.
    for (auto& b : bolts) { b.life -= dt; if (DistXZ(b.pos, player.body.pos) < 1.3f && fabsf(b.pos.y - player.body.pos.y) < 2.2f && player.arms.slot[W_CROSSBOW].owned && player.arms.slot[W_CROSSBOW].reserve < player.arms.MaxReserve(W_CROSSBOW)) { player.arms.slot[W_CROSSBOW].reserve++; b.life = 0; audio.Play(SFX_PICKUP, 0.4f, 1.3f); } }
    std::erase_if(bolts, [](const StuckBolt& b) { return b.life <= 0; });
    for (auto& f : fires) {
        f.life -= dt; float k = Sat(f.life); if (GRng().Chance(0.35f)) fx.Flame(f.pos + V3(GRng().R(-0.3f, 0.3f), 0.08f, GRng().R(-0.3f, 0.3f)), {0, 0.8f, 0}, 0.5f * k, 0.4f); if ((f.tick -= dt) > 0) continue; f.tick = 0.3f; Flash(f.pos + V3(0, 0.5f, 0), V3(2.2f, 1.1f, 0.4f) * k, 5, 0.32f);
        for (auto& e : enemies.pool) if (e.active && !e.dead && Dist(e.body.pos, f.pos) < 0.95f) e.burn = std::max(e.burn, 1.6f); if (Dist(player.body.pos, f.pos) < 0.7f) player.Hurt(3, f.pos, audio);
    }
    std::erase_if(fires, [](const FirePatch& f) { return f.life <= 0; });
    bool tick = (burnTick -= dt) <= 0; if (tick) burnTick = 0.25f;
    for (auto& e : enemies.pool) if (e.active && e.burn > 0) {
        e.burn -= dt; Vector3 c = e.dead ? e.pose.pelvis : e.body.pos + V3(0, GRng().R(0.3f, 1.6f), 0); if (GRng().Chance(0.45f)) fx.Flame(c + GRng().Unit() * 0.2f, V3(0, 0.9f, 0) + e.body.vel * 0.5f, 0.42f, 0.4f);
        if (tick) { Flash(e.body.pos + V3(0, 1, 0), {3, 1.6f, 0.6f}, 6, 0.27f); if (!e.dead) { bool was = e.dead; enemies.Damage(*this, e, 6.5f, 0.85f, {0, 1, 0}, c, false); if (!was && e.dead) { hitKill = 0.3f; audio.Play(SFX_KILL, 0.5f); } } }
    }
}
void World::Melee() {
    player.melee = 0; audio.Play(SFX_MELEE, 0.7f); Vector3 eye = player.Eye(), d = player.Aim(); EnemyHit h = enemies.Raycast(eye, d, 2.3f);
    if (!h.e) for (float a : {-0.25f, 0.25f, -0.45f, 0.45f}) { h = enemies.Raycast(eye, DirFromAngles(player.yaw + a, player.pitch), 2.1f); if (h.e) break; }
    if (h.e && level.world.Clear(eye, h.pos, C_SHOT)) { bool quiet = h.e->state == AIState::Patrol || h.e->state == AIState::Investigate; bool was = h.e->dead; enemies.Damage(*this, *h.e, quiet && !h.e->Boss() ? 400 : 60, 0.6f, d, h.pos, false); hitMarker = 0.16f; hitHead = false; audio.Play(SFX_IMPACT, 0.8f); camera.Shake(0.2f); if (!was && h.e->dead) hitKill = 0.3f; }
}

// ------------------------------------------------------------------ interaction
void World::Interact(const Input& in, float dt) {
    focus = -1; int loose = -1; float best = 0.82f, looseBest = 0.82f; Vector3 eye = player.Eye(), dir = player.Aim();
    const Objective* o = mission.Current(*this);
    for (int i = 0; i < (int)level.items.size(); i++) {
        Interactable& it = level.items[i]; if (it.used) continue;
        float d = Dist(it.pos, player.body.pos); if (d > 3.2f) continue;
        // Supplies are collected by walking over them, if they are needed.
        if (d < 1.25f && fabsf(it.pos.y - player.body.pos.y) < 1.5f) {
            bool took = false;
            if (it.kind == ItemKind::Ammo && player.arms.AddAmmo(it.value < 0 ? 0.13f : 0.34f)) { took = true; Feed("Ammunition"); audio.Play(SFX_PICKUP, 0.7f); }
            else if (it.kind == ItemKind::Medkit && player.hp < player.MaxHp() - 1) { player.hp = std::min(player.MaxHp(), player.hp + 50); took = true; Feed("Medical kit"); audio.Play(SFX_HEAL, 0.8f); }
            else if (it.kind == ItemKind::Armor && player.armor < player.MaxArmor() - 1) { player.armor = std::min(player.MaxArmor(), player.armor + 40); took = true; Feed("Armour plate"); audio.Play(SFX_ARMOR, 0.6f, 0.7f); }
            else if (it.kind == ItemKind::Grenade && player.grenades < 4 + player.upgrades[UP_POCKETS]) { player.grenades = std::min(4 + player.upgrades[UP_POCKETS], player.grenades + 2); took = true; Feed("Grenades"); audio.Play(SFX_PICKUP, 0.7f, 0.8f); }
            else if (it.kind == ItemKind::Weapon && it.dropped && player.arms.slot[it.value].owned && player.arms.slot[it.value].reserve < player.arms.MaxReserve(it.value)) { auto& s = player.arms.slot[it.value]; s.reserve = std::min(player.arms.MaxReserve(it.value), s.reserve + Def(it.value).mag); took = true; Feed(TextFormat("%s ammunition", Def(it.value).name)); audio.Play(SFX_PICKUP, 0.7f); }
            if (took) { it.used = true; continue; }
        }
        if (it.kind == ItemKind::Ammo || it.kind == ItemKind::Medkit || it.kind == ItemKind::Armor || it.kind == ItemKind::Grenade) continue;
        if (it.dropped && (it.falling || player.arms.slot[it.value].owned)) continue; // a weapon already carried only gives ammunition
        // Mission objects only react while their objective is active.
        if (it.tag >= 0 && it.kind != ItemKind::Weapon && !(o && ((o->kind == Objective::Use && o->tag == it.tag) || (o->kind == Objective::Choice && it.tag >= 900)))) continue;
        Vector3 c = it.pos + V3(0, it.kind == ItemKind::Switch || it.kind == ItemKind::Console || it.kind == ItemKind::Person ? 1.2f : 0.15f, 0); float dt2 = Dot(Norm(c - eye), dir);
        if (it.dropped) { if (d < 2.7f && dt2 > looseBest) { looseBest = dt2; loose = i; } } // a weapon on the ground never hides a mission object
        else if (d < 2.7f && dt2 > best) { best = dt2; focus = i; }
    }
    if (focus < 0) focus = loose;
    if (focus < 0 || !in.use) { useHold = 0; return; }
    Interactable& it = level.items[focus];
    if (it.hold > 0) { useHold += dt; if (useHold < it.hold) return; } else if (!in.usePressed) return;
    useHold = 0; it.used = true;
    switch (it.kind) {
    case ItemKind::Weapon: if (it.dropped) { auto& s = player.arms.slot[it.value]; s.owned = true; s.mag = Def(it.value).mag; s.reserve = std::min(Def(it.value).mag, player.arms.MaxReserve(it.value)); player.arms.Select(it.value); Feed(Def(it.value).name); audio.Play(SFX_PICKUP, 0.9f); break; }
        player.arms.Give(it.value, true); player.inspectT = 0; Feed(Def(it.value).name); if (Def(it.value).attack == Attack::Beam || Def(it.value).cat >= CAT_HEAVY) player.arms.slot[it.value].reserve = player.arms.MaxReserve(it.value); audio.Play(SFX_PICKUP, 0.9f); break;
    case ItemKind::NameTag: Feed(TextFormat("Name tag  +%d", Earn(25))); mission.names.push_back(focus); audio.Play(SFX_NAMETAG, 0.8f); break;
    case ItemKind::Note: it.used = false; audio.Play(SFX_UI_MOVE, 0.8f); break; // can be read again
    default: audio.Play(SFX_USE, 0.8f); break;
    }
    mission.OnUsed(*this, focus);
}

// ------------------------------------------------------------------ powers
bool World::UsePower(int id) {
    if (id < 0 || id >= PW_COUNT || powers[id] <= 0 || player.dead) return false; const PowerInfo& p = kPowers[id]; Vector3 eye = player.Eye(), aim = player.Aim();
    switch (id) {
    case PW_DRONE: if (drone.life <= 0) { drone = {}; drone.pos = eye + aim * 0.6f; drone.yaw = player.yaw; } drone.life = p.time; audio.Play(SFX_CHARGE, 0.6f, 1.4f); break;
    case PW_SWARM: {
        std::vector<std::pair<float, int>> near; for (int i = 0; i < EnemyManager::kMax; i++) { auto& e = enemies.pool[i]; if (!e.active || e.dead) continue; float d = Dist(e.body.pos, player.body.pos); if (d > 5 && d < 55 && (level.world.Clear(eye, e.pose.neck, C_SHOT) || level.world.Clear(eye + V3(0, 0.5f, 0), e.pose.neck, C_SHOT))) near.push_back({d, i}); }
        std::sort(near.begin(), near.end()); if (near.size() > 5) near.resize(5); int n = 0; for (auto& [d, i] : near) strikes.push_back({enemies.pool[i].body.pos, 0.45f + 0.18f * n++, i});
        if (near.empty()) { RayHit h = level.world.Raycast(eye, aim, 80, C_SHOT); if (!h.hit || h.dist < 7) { Feed("No target in sight"); audio.Play(SFX_DRY, 0.6f); return false; } for (int i = 0; i < 3; i++) strikes.push_back({h.pos + h.normal * 0.3f + V3(GRng().R(-1.2f, 1.2f), 0, GRng().R(-1.2f, 1.2f)), 0.45f + 0.18f * i, -1}); }
        audio.Play(SFX_ROCKET, 0.7f, 1.3f); break;
    }
    case PW_SHIELD: shieldT = p.time; audio.Play(SFX_ARMOR, 0.8f, 0.7f); break;
    case PW_SLOW: slowT = p.time; audio.Play(SFX_BELL, 0.7f, 0.7f); break;
    case PW_SCAN: scanT = p.time; audio.Play(SFX_GLINT, 0.7f); fx.Ring(player.body.pos + V3(0, 0.1f, 0), 0.5f, 30, 1.1f, {90, 220, 255, 255}); break;
    case PW_MEDIC: if (player.hp >= player.MaxHp() - 1 && player.armor >= player.MaxArmor() - 1) { Feed("Not needed now"); audio.Play(SFX_DRY, 0.6f); return false; } player.hp = player.MaxHp(); player.armor = player.MaxArmor(); audio.Play(SFX_HEAL, 0.9f); break;
    }
    powers[id]--; Feed(p.name); return true;
}
void World::UpdatePowers(float dt) {
    shieldT = std::max(0.0f, shieldT - dt); slowT = std::max(0.0f, slowT - dt); scanT = std::max(0.0f, scanT - dt); player.guard = shieldT > 0 ? 0.2f : 1.0f; if (player.dead) drone.life = 0;
    for (auto& s : strikes) {
        if (s.target >= 0) { auto& e = enemies.pool[s.target]; if (e.active && !e.dead) s.pos = e.body.pos; else s.target = -1; } // follows until it lands
        Vector3 c = s.pos + V3(0, 0.9f, 0); float before = s.t; s.t -= dt; Vector3 from = player.Eye() + V3(0, 0.8f, 0); if (s.t < 0.4f && s.t > 0) { float k = 1 - s.t / 0.4f; Vector3 q = Mix(from, c, k) + V3(0, sinf(k * PI) * 1.5f, 0); fx.Flare(q, 0.25f, {255, 190, 90, 255}, 4); fx.Smoke(q, 0.15f, {190, 186, 180, 80}, 0.6f); }
        if (before > 0 && s.t <= 0) { if (Dist(c, player.body.pos) > 3.5f) { int was = kills; Explode(c, 3.4f, 140, false); if (kills > was) MarkHit(false, true); } else fx.Explosion(c, 0.3f); }
    }
    std::erase_if(strikes, [](const Strike& s) { return s.t <= 0; });
    if (drone.life <= 0) return;
    // The drone keeps to the right shoulder and only fights enemies that have noticed the player, so it never spoils a quiet approach.
    drone.life -= dt; Vector3 eye = player.Eye(), f = DirFromAngles(player.yaw, 0), r{-f.z, 0, f.x}, want = eye + r * 1.15f + f * 2.1f + V3(0, 0.42f + 0.05f * sinf(time * 3), 0);
    if (!level.world.Clear(eye, want, C_SHOT)) want = eye + r * 0.3f + f * 0.45f + V3(0, 0.22f, 0); drone.pos = Damp(drone.pos, want, 5, dt); if (Dist(drone.pos, eye) > 8) drone.pos = want;
    drone.target = -1; float best = 42; for (int i = 0; i < EnemyManager::kMax; i++) { auto& e = enemies.pool[i]; if (!e.active || e.dead || e.shield > 0 || (e.state != AIState::Combat && e.state != AIState::Evade && e.state != AIState::Retreat)) continue; float d = Dist(e.body.pos, drone.pos); if (d < best && level.world.Clear(drone.pos, Mix(e.pose.neck, e.pose.pelvis, 0.3f), C_SHOT)) { best = d; drone.target = i; } }
    float yaw = player.yaw; if (drone.target >= 0) yaw = YawOf(enemies.pool[drone.target].body.pos - drone.pos); drone.yaw = WrapAngle(drone.yaw + WrapAngle(yaw - drone.yaw) * (1 - expf(-10 * dt)));
    drone.gap -= dt; if (drone.target < 0 || drone.gap > 0 || fabsf(WrapAngle(yaw - drone.yaw)) > 0.25f) return; drone.gap = 0.19f;
    auto& e = enemies.pool[drone.target]; Vector3 to = Mix(e.pose.neck, e.pose.pelvis, 0.3f), d = Norm(to - drone.pos + GRng().Unit() * (0.012f * best)), m = drone.pos + d * 0.25f; RayHit h = level.world.Raycast(m, d, 60, C_SHOT); EnemyHit q = enemies.Raycast(m, d, h.dist);
    fx.Tracer(m, q.e ? q.pos : h.pos, {130, 230, 255, 255}, 0.012f); Flash(m, {2, 4, 5}, 5, 0.05f); audio.PlayAt(SFX_SUPPRESSED, drone.pos, 0.5f, 40, 1.25f);
    if (q.e) { bool was = q.e->dead; enemies.Damage(*this, *q.e, 11, 0.35f, d, q.pos, false); fx.Impact(q.pos, Neg(d), S_FLESH); if (!was && q.e->dead) { hitKill = 0.3f; hitMarker = 0.16f; hitHead = false; audio.Play(SFX_KILL, 0.5f); } } else if (h.hit) fx.Impact(h.pos, h.normal, h.surf);
}
void World::UpdateDropped(float dt) { // weapons falling from the hands of the dead
    for (auto& it : level.items) if (it.falling) {
        it.air += dt; it.vel.y -= 14 * dt; Vector3 s = it.vel * dt; float l = Len(s); if (l < 1e-5f) continue; RayHit h = level.world.Raycast(it.pos, s * (1 / l), l + 0.04f, C_MOVE);
        if (h.hit && h.normal.y > 0.5f) { it.pos = h.pos; it.falling = false; audio.PlayAt(SFX_BOUNCE, it.pos, 0.6f, 25, 0.8f); }
        else if (h.hit) it.vel = Flat(h.normal) * 0.8f + V3(0, std::min(it.vel.y, 0.0f), 0); else it.pos = it.pos + s;
        if (it.falling && (it.pos.y < level.killY || it.air > 4)) { Vector3 q; it.falling = false; if (level.nav.Nearest(it.pos, q)) it.pos = q; else it.used = true; }
    }
}

// ------------------------------------------------------------------ simulation
void World::UpdateProjectiles(float dt) {
    for (auto& g : grenades) {
        g.fuse -= dt; g.vel.y -= 13 * dt; Vector3 d = g.vel * dt; float l = Len(d);
        if (l > 1e-4f) { RayHit h = level.world.Raycast(g.pos, d * (1 / l), l + 0.06f, C_MOVE); if (h.hit) { float vn = Dot(g.vel, h.normal); if (vn < -1.5f) audio.PlayAt(SFX_BOUNCE, g.pos, 0.7f, 28); g.vel = (g.vel - h.normal * (vn * 1.42f)) * 0.62f; g.pos = h.pos + h.normal * 0.065f; } else g.pos = g.pos + d; }
        if (g.fuse <= 0) Explode(g.pos, 6.5f, 165, g.hostile);
    }
    std::erase_if(grenades, [](const Grenade& g) { return g.fuse <= 0; }); UpdateShots(dt);
    for (auto& r : rings) {
        float before = r.r; r.r += r.speed * dt; float d = DistXZ(player.body.pos, r.pos);
        if (!r.hit && d > before && d <= r.r + 0.3f) { r.hit = true; if (player.body.pos.y - r.pos.y < 0.55f) { player.Hurt(difficulty == 0 ? 18 : 30, r.pos, audio); Vector3 k = Norm(Flat(player.body.pos - r.pos)); player.body.vel = player.body.vel + k * 7 + V3(0, 3.5f, 0); camera.Shake(0.5f); } }
    }
    std::erase_if(rings, [](const ShockRing& r) { return r.r > r.max; });
    for (auto& f : flashes) f.life -= dt; std::erase_if(flashes, [](const FlashLight& f) { return f.life <= 0; });
    for (auto& f : feed) f.life -= dt; std::erase_if(feed, [](const FeedLine& f) { return f.life <= 0; }); for (auto& s : smokes) s.life -= dt; std::erase_if(smokes, [](const Smoke& s) { return s.life <= 0; });
    for (int i = 0; i < (int)level.barrels.size(); i++) { auto& b = level.barrels[i]; if (!b.dead && b.fuse >= 0 && (b.fuse -= dt) < 0) BreakBarrel(i); }
}
void World::UpdateScenery(float dt) {
    for (auto& d : level.doors) {
        if (d.lockSide) { float q = (d.alongX ? player.body.pos.z - d.pos.z : player.body.pos.x - d.pos.x) * d.lockSide; if (q > 2.2f) { d.locked = true; d.lockSide = 0; level.world.boxes[d.collider].locked = true; audio.PlayAt(SFX_USE, d.pos, 1, 60, 0.8f); } }
        bool near = false; if (!d.locked) { near = DistXZ(player.body.pos, d.pos) < 3.0f && fabsf(player.body.pos.y - d.pos.y) < 3; for (auto& e : enemies.pool) if (e.active && !e.dead && DistXZ(e.body.pos, d.pos) < 2.2f) near = true; }
        float before = d.open; d.open = Approach(d.open, near ? 1.0f : 0.0f, dt * 2.6f); if ((before == 0 && d.open > 0) || (before == 1 && d.open < 1)) audio.PlayAt(SFX_DOOR, d.pos, 0.8f, 32);
        level.world.boxes[d.collider].active = d.open < 0.55f;
    }
    for (auto& v : level.vents) { if (Dist(v.pos, camera.cam.position) > 45) continue; v.timer -= dt; if (v.timer > 0) continue; v.timer = v.fire ? 0.05f : 0.16f; if (v.fire) { fx.Smoke(v.pos + V3(0, 0.9f, 0), v.size * 0.6f, {60, 56, 54, 50}, 1.8f); fx.Flare(v.pos + V3(0, 0.1f, 0), v.size * 1.3f, {255, 140, 50, 90}, 2); fx.Sparks(v.pos, {0, 1, 0}, 1, {255, 150, 60, 255}); } else fx.Smoke(v.pos + v.dir * 0.3f, v.size, {190, 196, 200, 70}, 1.6f); }
    for (auto& v : level.vents) if (v.fire && Dist(v.pos, camera.cam.position) < 45) { float t = time * 7 + v.pos.x; for (int i = 0; i < 3; i++) fx.Flare(v.pos + V3(sinf(t + i * 2) * 0.12f, 0.12f + 0.2f * i + 0.05f * sinf(t * 1.7f + i), cosf(t * 1.3f + i) * 0.12f), v.size * (0.75f - 0.17f * i), i ? Color{255, 130, 40, 230} : Color{255, 170, 80, 230}, 3); }
}
void World::Update(const Input& in, float dt, float sens) {
    dt = std::min(dt, 0.05f); time += dt;
    if (!player.dead) player.Look(in, dt, sens);
    acc += dt; Input s = in; while (acc >= kStep) { acc -= kStep; player.Step(s, level.world, kStep, audio); s.jump = false; }
    if (player.body.pos.y < level.killY && !player.dead) { bool g = player.god; player.god = false; player.Hurt(9999, player.body.pos, audio); player.god = g; }
    if (!player.dead) { // nobody gets stuck without a bullet: a few loose rounds turn up when every gun is empty
        int rounds = 0, gun = -1; for (int i = 0; i < W_COUNT; i++) if (player.arms.slot[i].owned && Def(i).attack == Attack::Bullet) { rounds += player.arms.slot[i].mag + player.arms.slot[i].reserve; if (gun < 0 || i == player.arms.cur) gun = i; }
        dryT = gun >= 0 && rounds == 0 ? dryT + dt : 0; if (dryT > 7) { dryT = 0; player.arms.slot[gun].reserve = Def(gun).mag; Feed("Loose rounds"); audio.Play(SFX_PICKUP, 0.6f); }
    }
    if (!player.dead) {
        if (in.weapon >= 0) player.arms.Select(in.weapon); if (in.category >= 0) player.arms.Select(player.arms.InCategory(in.category, Def(player.arms.want).cat == in.category)); if (in.wheel) player.arms.Cycle(in.wheel); if (in.reload) player.arms.StartReload(); if (in.torch) { player.torch = !player.torch; audio.Play(SFX_DRY, 0.5f); }
        if (in.melee && player.melee < 0 && player.throwT < 0) { player.arms.CancelReload(); Melee(); }
        if (in.grenade && player.grenades > 0 && player.throwT < 0 && player.melee < 0) { player.throwT = 0; player.grenades--; player.arms.CancelReload(); audio.Play(SFX_PIN, 0.7f); }
        float before = player.throwT; bool blocked = player.sprintAmt > 0.5f || player.melee >= 0 || player.throwT >= 0; int n = player.arms.Update(dt, in.fire, in.firePressed, blocked, audio); for (int i = 0; i < n; i++) FirePlayer();
        player.Animate(in, dt);
        if (before >= 0 && before < 0.45f && player.throwT >= 0.45f) grenades.push_back({player.Eye() + player.Aim() * 0.4f, player.Aim() * 15 + V3(0, 2.6f, 0) + player.body.vel * 0.5f, 2.3f, false});
        Interact(in, dt);
        if ((noiseT -= dt) <= 0) { noiseT = 0.3f; enemies.Noise(*this, player.body.pos, player.NoiseRadius(), false); }
        if (player.hp < player.MaxHp() * 0.3f && (heartT -= dt) <= 0) { heartT = 0.85f; audio.Play(SFX_HEART, 0.6f); }
    } else player.Animate(in, dt);
    UpdatePowers(dt); UpdateDropped(dt); float foes = dt * (slowT > 0 ? 0.35f : 1.0f);
    aiAcc += foes; int guard = 0; while (aiAcc >= 1 / 60.0f && guard++ < 4) { aiAcc -= 1 / 60.0f; enemies.Step(*this, 1 / 60.0f); }
    enemies.Animate(*this, foes); UpdateProjectiles(dt); UpdateScenery(dt); mission.Update(*this, dt);
    hitMarker -= dt; hitKill -= dt; combatHeat = Approach(combatHeat, enemies.AnyFighting() ? 1.0f : 0.0f, dt * (enemies.AnyFighting() ? 2.0f : 0.12f));
    camera.Follow(player, Alpha(), dt); fx.Update(dt, &level.world); fx.UpdateWeather(camera.cam, dt, &level.world); audio.SetListener(camera.cam.position, camera.cam.target - camera.cam.position);
}

// ------------------------------------------------------------------ drawing
void World::Submit(Renderer& r, bool first, float dt) {
    for (auto& c : level.chunks) { DrawItem d; d.mesh = &c.mesh; d.mat = c.mat; d.xf = MatrixIdentity(); d.box = c.box; d.foliage = c.mat == M_FOLIAGE || c.mat == M_NEEDLE || c.mat == M_GRASS; r.Submit(d); }
    const float reach = r.Quality().level == 0 ? 0.8f : 1.0f; // the Low preset draws props nearby only
    for (auto& p : level.placed) if (Dist(p.pos, camera.cam.position) < p.reach * reach) p.model->Submit(r, p.xf, p.only, false, false, p.tint);
    for (auto& s : level.signs) { DrawItem d; d.mesh = &s.mesh; d.mat = M_PLAIN; d.xf = MatrixIdentity(); d.box = s.box; d.texOverride = s.tex.id; d.castsShadow = false; d.glow = s.glow; r.Submit(d); }
    for (auto& d : level.doors) { float o = Smooth(d.open) * ((d.alongX ? d.size.x : d.size.z) - 0.08f); Vector3 p = d.pos + (d.alongX ? V3(o, 0, 0) : V3(0, 0, o)); d.model.Submit(r, MatrixTranslate(p.x, p.y, p.z)); Vector3 l = d.pos + V3(0, d.size.y + 0.12f, 0); Color c = d.locked ? Color{255, 60, 40, 200} : Color{90, 255, 150, 200}; for (float s : {-0.25f, 0.25f}) fx.Flare(l + (d.alongX ? V3(0, 0, s) : V3(s, 0, 0)), 0.09f, c, 4); }
    for (auto& s : level.spinners) { float a = s.swing > 0 ? sinf(time * s.speed) * s.swing : time * s.speed; s.model.Submit(r, MatrixMultiply(MatrixRotate(s.axis, a), MatrixTranslate(s.pos.x, s.pos.y, s.pos.z))); }
    for (auto& b : level.barrels) if (!b.dead) { Matrix m = MatrixTranslate(b.pos.x, b.pos.y, b.pos.z); if (level.index == 8) P.resonator.Submit(r, m); else if (auto* s = Scans().Get("barrel_01")) s->Submit(r, MatrixMultiply(MatrixMultiply(MatrixScale(1.06f, 1.06f, 1.06f), MatrixRotateY(b.pos.x * 7)), m), "", false, true, {1.5f, 1.4f, 1.4f}); else P.barrel.Submit(r, m); }
    const Objective* o = mission.Current(*this);
    for (int i = 0; i < (int)level.items.size(); i++) {
        auto& it = level.items[i]; bool sw = it.kind == ItemKind::Switch || it.kind == ItemKind::Console || it.kind == ItemKind::Person || it.kind == ItemKind::Charge; if (it.used && !sw) continue;
        if (Dist(it.pos, camera.cam.position) > 60) continue;
        Matrix m = MatrixMultiply(MatrixRotateY(-it.yaw), MatrixTranslate(it.pos.x, it.pos.y, it.pos.z)); bool active = !it.used && o && ((o->kind == Objective::Use && o->tag == it.tag) || (o->kind == Objective::Choice && it.tag >= 900)); float pulse = 0.6f + 0.4f * sinf(time * 4);
        switch (it.kind) {
        case ItemKind::Ammo: if (auto* s = Scans().Get("ammo_box")) { float k = it.value < 0 ? 1.0f : 1.5f; s->Submit(r, MatrixMultiply(MatrixScale(k, k, k), m), "", false, true, {1.7f, 1.7f, 1.6f}); } else P.ammo.Submit(r, it.value < 0 ? MatrixMultiply(MatrixScale(0.6f, 0.6f, 0.6f), m) : m); break;
        case ItemKind::Medkit: P.medkit.Submit(r, m); break; case ItemKind::Armor: P.armor.Submit(r, m); break; case ItemKind::Grenade: P.grenadeBox.Submit(r, m); break; case ItemKind::Note: P.note.Submit(r, m); fx.Flare(it.pos + V3(0, 0.05f, 0), 0.16f, {255, 230, 180, (unsigned char)(30 * pulse)}, 1); break;
        case ItemKind::NameTag: { float y = it.pos.y + 0.12f + 0.02f * sinf(time * 2 + i); P.tag.Submit(r, MatrixMultiply(MatrixMultiply(MatrixScale(1.7f, 1.7f, 1.7f), MatrixRotateY(time * 1.2f)), MatrixTranslate(it.pos.x, y, it.pos.z))); fx.Flare(V3(it.pos.x, y, it.pos.z), 0.26f, {255, 180, 90, (unsigned char)(70 * pulse)}, 1); break; }
        case ItemKind::Weapon: if (it.falling) { weapons.SubmitWorld(r, it.value, MatrixMultiply(MatrixMultiply(MatrixRotateX(it.air * 5), MatrixRotateZ(std::min(it.air * 3, PI / 2))), m)); break; }
            weapons.SubmitWorld(r, it.value, MatrixMultiply(MatrixMultiply(MatrixRotateZ(PI / 2), MatrixTranslate(0, 0.05f, 0)), m)); fx.Flare(it.pos + V3(0, 0.1f, 0), 0.35f, {255, 210, 150, (unsigned char)(50 * pulse)}, 1); break;
        case ItemKind::Switch: P.panel.Submit(r, m, it.used ? 0.1f : 1); break; case ItemKind::Console: if (strstr(it.prompt.c_str(), "ledger")) P.books.Submit(r, m, 1); else P.console.Submit(r, m, it.used ? 0.3f : 1); break;
        case ItemKind::Charge: if (it.used) { P.charge.Submit(r, m, 0.5f + pulse); fx.Flare(it.pos + V3(0, 0.25f, 0), 0.14f * pulse, {255, 60, 40, 255}, 4); } else if (active) P.charge.Submit(r, m, 0.2f, false, false, {0.5f, 0.42f, 0.2f}); break;
        case ItemKind::Person: {
            AnimInput a; a.pos = it.pos; a.height = it.person == (int)Speaker::Ilke ? 0.93f : 1.0f; Vector3 to = player.Eye() - (it.pos + V3(0, 1.5f, 0)); bool look = Len(to) < 7 && first; a.yaw = it.yaw + (look ? std::clamp(WrapAngle(YawOf(to) - it.yaw), -1.0f, 1.0f) * 0.6f : 0); a.aim = look ? Norm(to) : DirFromAngles(it.yaw, 0); a.aimAmt = 0.5f; a.time = time + i; a.unarmed = true;
            auto& b = peopleBones[i]; b.resize(B_COUNT); CharacterModel::Animate(a, people[i]); CharacterModel::Bones(people[i], b.data(), a.height); personModel[PersonModel(it.person)].Submit(r, b.data(), it.pos, 1, a.height); break;
        }
        }
        if (active && it.kind != ItemKind::Person) fx.Flare(it.pos + V3(0, it.kind == ItemKind::Switch ? 1.35f : 0.4f, 0), 0.5f, {255, 170, 70, (unsigned char)(80 * pulse)}, 2);
    }
    enemies.Submit(r, weapons, time);
    for (auto& g : grenades) { weapons.grenade.Submit(r, MatrixMultiply(MatrixRotateXYZ({time * 9, time * 7, 0}), MatrixTranslate(g.pos.x, g.pos.y, g.pos.z))); if (fmodf(g.fuse, 0.3f) < 0.15f) fx.Flare(g.pos, 0.18f, {255, 60, 40, 255}, 4); }
    if (drone.life > 0) {
        Matrix m = MatrixMultiply(MatrixMultiply(MatrixRotateZ(0.06f * sinf(time * 2.3f)), MatrixRotateY(-drone.yaw)), MatrixTranslate(drone.pos.x, drone.pos.y, drone.pos.z)); P.drone.Submit(r, m, 1, false);
        for (int i = 0; i < 4; i++) P.rotor.Submit(r, MatrixMultiply(MatrixMultiply(MatrixRotateY(time * 45 + i), MatrixTranslate(i & 1 ? 0.23f : -0.23f, 0.065f, i & 2 ? 0.23f : -0.23f)), m), 1, false); fx.Flare(XformPoint({0, 0.02f, 0.13f}, m), 0.1f, drone.life < 5 && fmodf(time, 0.4f) < 0.2f ? Color{255, 80, 50, 255} : Color{90, 230, 255, 255}, 2);
    }
    for (auto& s : shots) { Matrix m = LookBasis(s.vel, {0, 1, 0}, s.pos); if (s.kind == Attack::Rocket) weapons.rocket.Submit(r, MatrixMultiply(MatrixRotateZ(s.spin), m)); else if (s.kind == Attack::Grenade) weapons.shell40.Submit(r, MatrixMultiply(MatrixRotateX(s.spin), m)); else if (s.kind == Attack::Bolt) weapons.bolt.Submit(r, m); }
    for (auto& b : bolts) if (b.xf.m12 != 0 || b.xf.m14 != 0) weapons.bolt.Submit(r, b.xf);
    for (int i = 0; i < (int)level.lights.size(); i++) { auto& l = level.lights[i]; float k = l.on ? 1 : 0; if (l.flicker > 0) { float n = sinf(time * 13 + i * 7) * sinf(time * 7.3f + i * 3) * 0.5f + 0.5f; k *= 1 - l.flicker * n * n * 0.8f; if (l.flicker >= 0.5f && fmodf(time * 0.37f + i * 0.31f, 1.0f) < 0.06f) k *= 0.15f; } PointLight p = l.l; p.col = l.base * k; r.AddLight(p); }
    for (auto& f : flashes) { PointLight p; p.pos = f.pos; p.range = f.range; p.col = f.col * (f.life / f.max); r.AddLight(p); }
    if (first) player.lastMuzzle = player.SubmitView(r, weapons, camera.cam);
    (void)dt;
}
