// Hud.cpp - everything drawn over the game while playing: minimap, compass, vitals, ammunition, weapon wheel.
#include "UIManager.h"

static const Color INK{11, 14, 18, 255}, BONE{232, 224, 208, 255}, DIM{150, 146, 136, 255}, BRONZE{214, 152, 74, 255}, ALERT{216, 62, 44, 255}, STEELB{134, 174, 206, 255}, HEAL{112, 190, 140, 255};
static const int MAP = 512;                         // pixels of the map texture
static constexpr float kMapRange = 32, kEnemyRange = 18; // metres shown; enemies appear only inside the second

// ------------------------------------------------------------------ minimap
static Vector2 OnMap(const Player& p, Vector3 q, float scale) { // forward is up
    float dx = q.x - p.body.pos.x, dz = q.z - p.body.pos.z, c = cosf(p.yaw), n = sinf(p.yaw); return {MAP / 2.0f + (dx * c + dz * n) * scale, MAP / 2.0f + (-dx * n + dz * c) * scale};
}
void UIManager::PrepareMap(const World& w) {
    if (!map.id) { map = LoadRenderTexture(MAP, MAP); SetTextureFilter(map.texture, TEXTURE_FILTER_BILINEAR); }
    const Player& p = w.player; const NavGrid& nav = w.level.nav; float k = MAP / 2.0f / kMapRange;
    if (navLevel != w.level.index * 100000 + nav.WalkableCount()) { // the floor plan, one texel per navigation cell
        navLevel = w.level.index * 100000 + nav.WalkableCount(); if (navTex.id) UnloadTexture(navTex); navTex = {};
        if (nav.Width() > 0) { Image i = GenImageColor(nav.Width(), nav.Height(), BLANK); for (int z = 0; z < nav.Height(); z++) for (int x = 0; x < nav.Width(); x++) if (nav.Free(x, z)) ImageDrawPixel(&i, x, z, {118, 130, 138, 120}); navTex = LoadTextureFromImage(i); UnloadImage(i); SetTextureFilter(navTex, TEXTURE_FILTER_BILINEAR); }
    }
    BeginTextureMode(map); ClearBackground({15, 19, 24, 205}); float deg = -p.yaw * RAD2DEG; Vector2 mid{MAP / 2.0f, MAP / 2.0f};
    if (navTex.id) { Vector2 o = nav.Origin(); float sc = NavGrid::kCell * k; DrawTexturePro(navTex, {0, 0, (float)navTex.width, (float)navTex.height}, {mid.x, mid.y, navTex.width * sc, navTex.height * sc}, {(p.body.pos.x - o.x) * k, (p.body.pos.z - o.y) * k}, deg, WHITE); }
    // Walls at the player's height. Drawing them enlarged first leaves one outline around joined pieces.
    for (int pass = 0; pass < 2; pass++) for (auto& col : w.level.world.boxes) { const BoundingBox& b = col.box;
        if (!col.active || !(col.flags & C_SHOT) || b.max.y < p.body.pos.y + 0.45f || b.min.y > p.body.pos.y + 1.5f) continue;
        Vector3 c = (b.min + b.max) * 0.5f, h = (b.max - b.min) * 0.5f; if (fabsf(c.x - p.body.pos.x) - h.x > kMapRange * 1.05f || fabsf(c.z - p.body.pos.z) - h.z > kMapRange * 1.05f) continue;
        bool low = b.max.y < p.body.pos.y + 1.35f; float e = pass ? 0 : 3.0f; Vector2 q = OnMap(p, c, k); float sw = 2 * h.x * k + 2 * e, sh = 2 * h.z * k + 2 * e;
        DrawRectanglePro({q.x, q.y, sw, sh}, {sw / 2, sh / 2}, deg, pass ? (low ? Color{74, 80, 84, 255} : Color{36, 42, 48, 255}) : (low ? Color{128, 132, 130, 255} : Color{190, 184, 168, 255}));
    }
    for (auto& d : w.level.doors) if (fabsf(d.pos.y - p.body.pos.y) < 2.5f && DistXZ(d.pos, p.body.pos) < kMapRange * 1.3f) { Vector2 q = OnMap(p, d.pos, k); float sw = std::max(d.size.x, 0.35f) * k, sh = std::max(d.size.z, 0.35f) * k; DrawRectanglePro({q.x, q.y, sw, sh}, {sw / 2, sh / 2}, deg, d.locked ? ALERT : HEAL); }
    // View cone and the edge of enemy detection.
    DrawCircleSector(mid, MAP * 0.36f, -90 - 34, -90 + 34, 24, {232, 224, 208, 20}); for (int i = 0; i < 40; i++) { float a = i * 9 + deg; DrawRing(mid, kEnemyRange * k - 1.2f, kEnemyRange * k + 0.8f, a, a + 4, 3, {214, 152, 74, 95}); }
    for (auto& b : w.level.barrels) if (!b.dead && DistXZ(b.pos, p.body.pos) < kMapRange) { Vector2 q = OnMap(p, b.pos, k); DrawCircleV(q, 8, INK); DrawRing(q, 3.5f, 7, 0, 360, 16, {232, 130, 50, 255}); }
    for (auto& it : w.level.items) {
        if (it.used || DistXZ(it.pos, p.body.pos) > kMapRange || fabsf(it.pos.y - p.body.pos.y) > 3) continue; Vector2 q = OnMap(p, it.pos, k);
        switch (it.kind) {
        case ItemKind::Weapon: DrawCircleV(q, 17, INK); DrawRing(q, 14, 16, 0, 360, 24, BRONZE); DrawRectangleRec({q.x - 9, q.y - 5, 19, 6}, BRONZE); DrawRectangleRec({q.x - 7, q.y, 5, 8}, BRONZE); break;
        case ItemKind::Ammo: DrawRectangleRec({q.x - 7, q.y - 7, 14, 14}, INK); DrawRectangleRec({q.x - 5, q.y - 5, 10, 10}, {212, 188, 108, 255}); break;
        case ItemKind::Medkit: DrawRectangleRec({q.x - 11, q.y - 11, 22, 22}, INK); DrawRectangleRec({q.x - 3, q.y - 9, 6, 18}, HEAL); DrawRectangleRec({q.x - 9, q.y - 3, 18, 6}, HEAL); break;
        case ItemKind::Armor: DrawPoly(q, 6, 13, 0, INK); DrawPoly(q, 6, 10, 0, STEELB); break; case ItemKind::Grenade: DrawCircleV(q, 10, INK); DrawCircleV(q, 7, HEAL); break;
        case ItemKind::NameTag: DrawPoly(q, 4, 14, 0, INK); DrawPoly(q, 4, 10, 0, {255, 206, 130, 255}); break; case ItemKind::Person: DrawCircleV(q, 9, INK); DrawCircleV(q, 6.5f, STEELB); break; default: break; }
    }
    for (auto& g : w.grenades) if (DistXZ(g.pos, p.body.pos) < kMapRange) DrawCircleV(OnMap(p, g.pos, k), fmodf(g.fuse, 0.3f) < 0.15f ? 8.0f : 5.0f, g.hostile ? ALERT : BONE);
    enemiesOnMap = 0;
    for (auto& e : w.enemies.pool) {
        if (!e.active || e.dead) continue; float d = DistXZ(e.body.pos, p.body.pos); if (d > kEnemyRange) continue; enemiesOnMap++;
        float a = Sat((kEnemyRange - d) / 3), dy = e.body.pos.y - p.body.pos.y; Vector2 q = OnMap(p, e.body.pos, k); bool fight = e.state == AIState::Combat || e.state == AIState::Evade; Color c = fight ? ALERT : Color{236, 176, 74, 255}; float r = e.Boss() ? 27.0f : 20.0f, f = WrapAngle(e.yaw - p.yaw);
        if (fight) DrawCircleV(q, r * (1.35f + 0.25f * sinf(clock * 7)), WithAlpha(c, 0.2f * a)); auto at = [&](float ang, float l) { return Vector2{q.x + sinf(f + ang) * l, q.y - cosf(f + ang) * l}; };
        for (int o = 0; o < 2; o++) { float g = o ? 1 : 1.35f; Color z = WithAlpha(o ? c : INK, a); DrawTriangle(at(0, r * g), at(-2.5f, r * g), at(PI, r * 0.35f), z); DrawTriangle(at(0, r * g), at(PI, r * 0.35f), at(2.5f, r * g), z); }
        if (fabsf(dy) > 1.8f) { float u = dy > 0 ? -1.0f : 1.0f; Vector2 t{q.x + r + 6, q.y}; DrawLineEx({t.x - 7, t.y - u * 4}, {t.x, t.y + u * 5}, 4, WithAlpha(c, a)); DrawLineEx({t.x, t.y + u * 5}, {t.x + 7, t.y - u * 4}, 4, WithAlpha(c, a)); } // above or below
    }
    for (int o = 0; o < 2; o++) { float g = o ? 1 : 1.3f; Color z = o ? BONE : INK; DrawTriangle({mid.x, mid.y - 24 * g}, {mid.x - 16 * g, mid.y + 17 * g}, {mid.x, mid.y + 9 * g}, z); DrawTriangle({mid.x, mid.y - 24 * g}, {mid.x, mid.y + 9 * g}, {mid.x + 16 * g, mid.y + 17 * g}, z); }
    EndTextureMode();
}
static void Disc(const Texture2D& t, Vector2 c, float r) { // a round cut-out of a render texture
    rlSetTexture(t.id); rlBegin(RL_QUADS); rlColor4ub(255, 255, 255, 255); const int N = 72;
    for (int i = 0; i < N; i += 2) { float a[3] = {i * 2 * PI / N, (i + 1) * 2 * PI / N, (i + 2) * 2 * PI / N}; rlTexCoord2f(0.5f, 0.5f); rlVertex2f(c.x, c.y); for (int k = 2; k >= 0; k--) { rlTexCoord2f(0.5f + cosf(a[k]) * 0.5f, 0.5f - sinf(a[k]) * 0.5f); rlVertex2f(c.x + cosf(a[k]) * r, c.y + sinf(a[k]) * r); } }
    rlEnd(); rlSetTexture(0);
}
void UIManager::DrawMap(const World& w, float cx, float cy, float r) {
    const Player& p = w.player; DrawCircleV({cx, cy}, r + 9 * s, WithAlpha(INK, 0.55f)); Disc(map.texture, {cx, cy}, r);
    float danger = 0; for (auto& e : w.enemies.pool) if (e.active && !e.dead && e.state == AIState::Combat) danger = std::max(danger, Sat(1 - (DistXZ(e.body.pos, p.body.pos) - 6) / (kEnemyRange - 6)));
    DrawRing({cx, cy}, r - 1 * s, r + 3 * s, 0, 360, 72, Mix3(BRONZE, ALERT, danger * (0.7f + 0.3f * sinf(clock * 6)))); DrawRing({cx, cy}, r + 7 * s, r + 9 * s, 0, 360, 72, WithAlpha(BRONZE, 0.4f));
    static const char* dir[4] = {"N", "E", "S", "W"}; for (int i = 0; i < 4; i++) { float a = i * PI / 2 - p.yaw; Vector2 q{cx + sinf(a) * (r + 5 * s), cy - cosf(a) * (r + 5 * s)}; DrawCircleV(q, 12 * s, INK); Text(body, dir[i], q.x, q.y - 11 * s, 22, i ? DIM : BRONZE, 1); }
    Vector3 m; if (w.mission.Current(w) && w.mission.Marker(w, m)) { Vector2 q = OnMap(p, m, r / kMapRange); Vector2 v{q.x - MAP / 2.0f, q.y - MAP / 2.0f}; float l = sqrtf(v.x * v.x + v.y * v.y), mx = r - 12 * s; if (l > mx) { v.x *= mx / l; v.y *= mx / l; } float z = (8 + 1.5f * sinf(clock * 4)) * s; DrawPoly({cx + v.x, cy + v.y}, 4, z + 3 * s, 0, INK); DrawPoly({cx + v.x, cy + v.y}, 4, z, 0, BRONZE); }
}

// ------------------------------------------------------------------ pieces
void UIManager::Icon(const World& w, int id, float cx, float cy, float width, Color c) { const Texture2D& t = w.weapons.icon[id]; if (!t.id) return; float h = width * t.height / t.width; DrawTexturePro(t, {0, 0, (float)t.width, -(float)t.height}, {cx - width / 2, cy - h / 2, width, h}, {0, 0}, 0, c); }
static void Slab(float x, float y, float w, float h, float cut, Color c) { DrawTriangle({x + cut, y}, {x, y + h}, {x + cut, y + h}, c); DrawRectangleRec({x + cut, y, w - 2 * cut, h}, c); DrawTriangle({x + w - cut, y}, {x + w - cut, y + h}, {x + w, y}, c); } // leaning bar
void UIManager::Compass(const World& w, float cx, float y) {
    const Player& p = w.player; float half = 300 * s, deg = p.yaw * RAD2DEG; DrawRectangleGradientH((int)(cx - half), (int)y, (int)half, (int)(34 * s), WithAlpha(INK, 0), WithAlpha(INK, 0.62f)); DrawRectangleGradientH((int)cx, (int)y, (int)half, (int)(34 * s), WithAlpha(INK, 0.62f), WithAlpha(INK, 0));
    auto place = [&](float a, float& x) { float d = fmodf(a - deg + 540 + 720, 360) - 180; x = cx + d * 3.6f * s; return fabsf(d) < 82 ? Sat((82 - fabsf(d)) / 26) : 0.0f; };
    static const char* n[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}; float x;
    for (int i = 0; i < 24; i++) { float k = place(i * 15.0f, x); if (k <= 0) continue; if (i % 3 == 0) Text(body, n[i / 3], x, y + 3 * s, i % 6 ? 21 : 28, WithAlpha(i ? (i % 6 ? DIM : BONE) : BRONZE, k), 1); else DrawRectangleRec({x - 0.8f * s, y + 12 * s, 1.6f * s, 9 * s}, WithAlpha(DIM, 0.7f * k)); }
    Vector3 m; if (w.mission.Current(w) && w.mission.Marker(w, m)) { float a = YawOf(m - p.body.pos) * RAD2DEG, k = place(a, x); if (k <= 0) { float d = fmodf(a - deg + 540 + 720, 360) - 180; x = cx + (d > 0 ? 1 : -1) * 286 * s; k = 0.8f; } DrawPoly({x, y + 38 * s}, 4, 9 * s, 0, INK); DrawPoly({x, y + 38 * s}, 4, 6.5f * s, 0, WithAlpha(BRONZE, k)); }
    DrawTriangle({cx - 6 * s, y - 4 * s}, {cx, y + 5 * s}, {cx + 6 * s, y - 4 * s}, BONE);
}

// ------------------------------------------------------------------ HUD
void UIManager::Hud(const World& w, const Settings& cfg, float wheel) {
    const Player& p = w.player; const Camera3D& cam = w.camera.cam; float cx = W / 2.0f, cy = H / 2.0f; if (p.dead) { hpLag = 0; return; }
    const WeaponDef& d = Def(p.arms.cur); const Arsenal::Slot& sl = p.arms.slot[p.arms.cur]; bool scoped = (d.flags & WF_SCOPE) && p.ads > 0.85f;
    auto shadowed = [&](const char* t, float xx, float yy, float sz, Color c, int al) { Text(body, t, xx + 1.5f * s, yy + 1.5f * s, sz, WithAlpha(BLACK, 0.75f * c.a / 255), al, 1); Text(body, t, xx, yy, sz, c, al, 1); };
    if (scoped) {
        float R = H * 0.42f; DrawRing({cx, cy}, R, (float)W, 0, 360, 72, BLACK); DrawRing({cx, cy}, R - 5 * s, R, 0, 360, 72, {20, 20, 22, 255}); for (int i = 0; i < 10; i++) DrawRing({cx, cy}, R - (5 + i * 7) * s, R, 0, 360, 72, {0, 0, 0, 26}); Color k{8, 8, 8, 235};
        DrawRectangleRec({cx - R, cy - s, R * 0.93f, 2 * s}, k); DrawRectangleRec({cx + R * 0.07f, cy - s, R * 0.93f, 2 * s}, k); DrawRectangleRec({cx - s, cy + R * 0.07f, 2 * s, R * 0.93f}, k); DrawRectangleRec({cx - s, cy - R, 2 * s, R * 0.93f}, k); DrawRectangleRec({cx - R, cy - 3 * s, R * 0.55f, 6 * s}, k); DrawRectangleRec({cx + R * 0.45f, cy - 3 * s, R * 0.55f, 6 * s}, k); DrawRectangleRec({cx - 3 * s, cy + R * 0.6f, 6 * s, R * 0.4f}, k);
        for (int i = 1; i < 6; i++) DrawRectangleRec({cx - (14 - i * 1.6f) * s, cy + R * 0.1f * i, (28 - i * 3.2f) * s, 1.5f * s}, k); DrawCircleV({cx, cy}, 2 * s, ALERT);
    } else if (sl.owned) { // crosshair: opens with the real spread, and its shape tells the kind of weapon
        float a = (1 - Sat(p.ads * 1.6f)) * (1 - p.sprintAmt) * (1 - wheel), g = tanf(p.Spread() * DEG2RAD) / tanf(cam.fovy * DEG2RAD / 2) * cy + 5 * s, l = 11 * s; if (d.attack == Attack::Flame) g = 60 * s;
        for (int pass = 0; pass < 2 && a > 0; pass++) {
            Color c = pass ? WithAlpha(w.onTarget ? ALERT : BONE, 0.92f * a) : WithAlpha(BLACK, 0.5f * a); float o = pass ? 0 : s;
            if (d.pellets > 1 || d.attack == Attack::Flame) { for (int i = 0; i < 4; i++) DrawRing({cx + o, cy + o}, g, g + 2 * s, i * 90 + 20, i * 90 + 70, 12, c); }
            else if (d.attack == Attack::Grenade || d.attack == Attack::Rocket) { for (int i = 0; i < 4; i++) DrawRing({cx + o, cy + o}, 26 * s, 28 * s, i * 90 + 58, i * 90 + 122, 10, c); if (d.attack == Attack::Grenade) for (int i = 1; i < 4; i++) DrawRectangleRec({cx - (16 - i * 3) * s + o, cy + i * 20 * s + o, (32 - i * 6) * s, 2 * s}, c); }
            else { DrawRectangleRec({cx - g - l + o, cy - s + o, l, 2 * s}, c); DrawRectangleRec({cx + g + o, cy - s + o, l, 2 * s}, c); DrawRectangleRec({cx - s + o, cy + g + o, 2 * s, l}, c); if (d.attack != Attack::Bolt) DrawRectangleRec({cx - s + o, cy - g - l + o, 2 * s, l}, c); }
        }
        DrawCircleV({cx, cy}, 1.6f * s, WithAlpha(w.onTarget ? ALERT : BONE, 0.85f * a));
    }
    if (p.arms.charge > 0) { DrawRing({cx, cy}, 40 * s, 45 * s, -90, 270, 40, WithAlpha(INK, 0.4f)); DrawRing({cx, cy}, 40 * s, 45 * s, -90, -90 + 360 * p.arms.charge, 40, BRONZE); }
    if (w.hitMarker > 0) { float k = Sat(w.hitMarker / 0.16f), o = (w.hitKill > 0 ? 12 : 8) + 6 * k; Color c = WithAlpha(w.hitKill > 0 ? ALERT : w.hitHead ? BRONZE : BONE, k); for (int i = 0; i < 4; i++) { float x = i & 1 ? 1.f : -1.f, y = i & 2 ? 1.f : -1.f; DrawLineEx({cx + x * o * s, cy + y * o * s}, {cx + x * (o + 10) * s, cy + y * (o + 10) * s}, 2.8f * s, c); } }
    for (auto& m : p.marks) { Vector3 v = m.from - p.body.pos; if (Len(Flat(v)) < 0.3f) continue; float a = WrapAngle(YawOf(v) - p.yaw) * RAD2DEG - 90, k = Sat(m.life); DrawRing({cx, cy}, 168 * s, 180 * s, a - 17 * k, a + 17 * k, 14, WithAlpha(ALERT, k * 0.85f)); DrawRing({cx, cy}, 184 * s, 187 * s, a - 24 * k, a + 24 * k, 14, WithAlpha(ALERT, k * 0.5f)); }
    // A grenade close by: where it is and how close.
    for (auto& g : w.grenades) if (g.hostile && Dist(g.pos, p.body.pos) < 7.5f) { float a = WrapAngle(YawOf(g.pos - p.body.pos) - p.yaw); Vector2 q{cx + sinf(a) * 130 * s, cy - cosf(a) * 130 * s}; float b = fmodf(clock * 5, 1) < 0.5f ? 1.0f : 0.55f; DrawCircleV(q, 19 * s, WithAlpha(INK, 0.75f)); DrawCircleV({q.x, q.y + 2 * s}, 8 * s, WithAlpha(ALERT, b)); DrawRectangleRec({q.x - 3 * s, q.y - 12 * s, 6 * s, 6 * s}, WithAlpha(ALERT, b)); Vector2 t{sinf(a), -cosf(a)}, u{-t.y, t.x}; DrawTriangle({q.x + t.x * 32 * s, q.y + t.y * 32 * s}, {q.x + t.x * 23 * s - u.x * 8 * s, q.y + t.y * 23 * s - u.y * 8 * s}, {q.x + t.x * 23 * s + u.x * 8 * s, q.y + t.y * 23 * s + u.y * 8 * s}, WithAlpha(ALERT, b)); }
    float aw = w.enemies.Awareness(); if (aw > 0.05f && aw < 1 && w.combatHeat < 0.5f) { DrawRing({cx, cy}, 60 * s, 64 * s, -90 - 60, -90 + 60, 24, WithAlpha(BONE, 0.2f)); DrawRing({cx, cy}, 60 * s, 64 * s, -90 - 60 * aw, -90 + 60 * aw, 24, aw > 0.6f ? BRONZE : BONE); }

    // Vitals, bottom left. A pale bar trails behind the real one so that every hit can be read.
    float x = 44 * s, y = H - 118 * s, bw = 330 * s, hp = Sat(p.hp / p.MaxHp()), ar = Sat(p.armor / p.MaxArmor()); hpLag = hpLag < hp ? hp : Approach(hpLag, hp, dt * 0.45f); hpShow = Damp(hpShow, hp, 14, dt); arShow = Damp(arShow, ar, 12, dt);
    float pulse = hp < 0.34f ? 0.6f + 0.4f * sinf(clock * 7) : 1; Color hc = hp < 0.34f ? ALERT : BONE; DrawRectangleGradientH(0, (int)(y - 14 * s), (int)(470 * s), (int)(98 * s), WithAlpha(INK, 0.66f), WithAlpha(INK, 0)); DrawRectangleRec({0, y - 14 * s, 5 * s, 98 * s}, hp < 0.34f ? WithAlpha(ALERT, pulse) : BRONZE);
    DrawRectangleRec({x, y + 9 * s, 24 * s, 8 * s}, WithAlpha(hc, pulse)); DrawRectangleRec({x + 8 * s, y + 1 * s, 8 * s, 24 * s}, WithAlpha(hc, pulse)); shadowed(TextFormat("%d", (int)ceilf(p.hp)), x + 36 * s, y - 14 * s, 50, hc, 0);
    float seg = (bw - 8 * s) / 3; for (int i = 0; i < 3; i++) { float xx = x + i * (seg + 4 * s), yy = y + 38 * s, hh = 14 * s, c = 5 * s; Slab(xx, yy, seg, hh, c, WithAlpha(BLACK, 0.55f)); float lag = Sat(hpLag * 3 - i), v = Sat(hpShow * 3 - i); if (lag > 0.04f) Slab(xx, yy, seg * lag, hh, c, {255, 196, 160, 170}); if (v > 0.04f) Slab(xx, yy, seg * v, hh, c, WithAlpha(hc, pulse)); }
    if (p.armor > 0 || arShow > 0.02f) { Vector2 q{x + 172 * s, y + 11 * s}; DrawPoly(q, 6, 12 * s, 30, STEELB); DrawPoly(q, 6, 7 * s, 30, INK); shadowed(TextFormat("%d", (int)ceilf(p.armor)), q.x + 20 * s, y - 4 * s, 34, STEELB, 0); }
    for (int i = 0; i < 10; i++) { float sw = (bw - 9 * 3 * s) / 10; DrawRectangleRec({x + i * (sw + 3 * s), y + 60 * s, sw, 6 * s}, WithAlpha(BLACK, 0.5f)); DrawRectangleRec({x + i * (sw + 3 * s), y + 60 * s, sw * Sat(arShow * 10 - i), 6 * s}, STEELB); }

    // Points, and the powers that are running.
    shadowed(TextFormat("%d", w.points), x + bw, y - 4 * s, 34, BRONZE, 2); { float nx = x + bw - MeasureTextEx(body, TextFormat("%d", w.points), 34 * s, s).x - 15 * s; DrawPoly({nx, y + 13 * s}, 4, 8 * s, 0, BRONZE); }
    { float tx = x, ty = y - 52 * s; const float left[4] = {w.drone.life, w.shieldT, w.slowT, w.scanT}; static const char* nm[4] = {"Drone", "Shield", "Bell time", "Recon"}; for (int i = 0; i < 4; i++) if (left[i] > 0) { const char* t = TextFormat("%s %d", nm[i], (int)ceilf(left[i])); shadowed(t, tx, ty, 26, left[i] < 4 ? ALERT : STEELB, 0); tx += MeasureTextEx(body, t, 26 * s, s).x + 22 * s; } }
    if (w.shieldT > 0) DrawRing({cx, cy}, H * 0.485f, H * 0.485f + 4 * s, 0, 360, 72, WithAlpha(STEELB, 0.35f + 0.15f * sinf(clock * 5)));
    if (w.scanT > 0 && !scoped) { // recon pulse: everyone, through walls
        Vector3 f = Norm(cam.target - cam.position), rr = Norm(Vector3CrossProduct(f, cam.up)), uu = Vector3CrossProduct(rr, f); float k = cy / tanf(cam.fovy * DEG2RAD / 2);
        for (auto& e : w.enemies.pool) if (e.active && !e.dead) { Vector3 v = e.body.pos + V3(0, 1.0f, 0) - cam.position; float z = Dot(v, f), l = Len(v); if (z < 0.3f || l > 90) continue; Vector2 c{cx + Dot(v, rr) * k / z, cy - Dot(v, uu) * k / z}; float hh = std::max(12 * s, 0.95f * k / z), ww = hh * 0.5f; Color q = WithAlpha(ALERT, 0.85f); float t = 2.5f * s, g = ww * 0.6f; for (float sx : {-1.0f, 1.0f}) for (float sy : {-1.0f, 1.0f}) { DrawLineEx({c.x + sx * ww, c.y + sy * hh}, {c.x + sx * (ww - g), c.y + sy * hh}, t, q); DrawLineEx({c.x + sx * ww, c.y + sy * hh}, {c.x + sx * ww, c.y + sy * (hh - g)}, t, q); } }
    }

    // Weapon, bottom right.
    float rx = W - 44 * s, py = H - 156 * s; DrawRectangleGradientH((int)(W - 560 * s), (int)py, (int)(560 * s), (int)(136 * s), WithAlpha(INK, 0), WithAlpha(INK, 0.7f)); DrawRectangleRec({W - 5 * s, py, 5 * s, 136 * s}, BRONZE);
    if (sl.owned) {
        bool low = sl.mag <= d.mag / 4 && d.mag > 1; if (p.arms.cur != iconFor) { iconFor = p.arms.cur; iconT = 0; } iconT = std::min(1.0f, iconT + dt * 4); float k = Smooth(iconT);
        Icon(w, p.arms.cur, rx - (352 + 30 * (1 - k)) * s, py + (54 - (p.arms.slideT) * 3) * s, 236 * s, WithAlpha(WHITE, k));
        shadowed(TextFormat("%d", sl.mag), rx - 86 * s, py + 4 * s, 78, sl.mag == 0 || low ? ALERT : BONE, 2); DrawLineEx({rx - 76 * s, py + 62 * s}, {rx - 62 * s, py + 22 * s}, 2 * s, WithAlpha(DIM, 0.8f)); shadowed(TextFormat("%d", sl.reserve), rx, py + 26 * s, 42, sl.reserve ? DIM : ALERT, 2);
        shadowed(d.name, rx, py + 76 * s, 29, BONE, 2); static const char* mode[3] = {"SINGLE", "AUTO", "BURST"}; const char* mt = d.attack == Attack::Beam ? "CHARGE" : d.flags & (WF_PUMP | WF_BOLT) ? "MANUAL" : mode[(int)d.mode]; shadowed(mt, rx - 470 * s + 6 * s, py + 80 * s, 21, WithAlpha(BRONZE, 0.95f), 0);
        // The magazine, one mark per round; very large ones as a bar.
        float mw = 230 * s, mx = rx - 470 * s; if (d.mag <= 40) { float u = std::min(12 * s, mw / d.mag); for (int i = 0; i < d.mag; i++) DrawRectangleRec({mx + i * u, py + 108 * s, std::max(1.5f, u - 2.5f * s), 11 * s}, i < sl.mag ? (low ? ALERT : BONE) : WithAlpha(BLACK, 0.55f)); } else { DrawRectangleRec({mx, py + 108 * s, mw, 11 * s}, WithAlpha(BLACK, 0.55f)); DrawRectangleRec({mx, py + 108 * s, mw * sl.mag / d.mag, 11 * s}, low ? ALERT : BONE); }
        if (p.arms.reloadT >= 0) { DrawRing({cx, cy}, 50 * s, 54 * s, -90, 270, 48, WithAlpha(INK, 0.5f)); DrawRing({cx, cy}, 50 * s, 54 * s, -90, -90 + 360 * p.arms.reloadT, 48, BONE); } else if (sl.mag == 0) shadowed(sl.reserve ? "R: reload" : "No ammunition", cx, cy + 66 * s, 28, WithAlpha(ALERT, 0.7f + 0.3f * sinf(clock * 8)), 1);
        // Categories one to eight.
        for (int c = 0; c < CAT_COUNT; c++) { bool own = false; for (int i = 0; i < W_COUNT; i++) own |= Def(i).cat == c && p.arms.slot[i].owned; bool on = Def(p.arms.want).cat == c; float qx = rx - (CAT_COUNT - 1 - c) * 31 * s - 13 * s, qy = py - 34 * s; DrawRectangleRec({qx - 13 * s, qy, 26 * s, 26 * s}, on ? BRONZE : WithAlpha(INK, own ? 0.6f : 0.3f)); Text(body, TextFormat("%d", c + 1), qx, qy + 1 * s, 24, on ? INK : WithAlpha(own ? BONE : DIM, own ? 0.9f : 0.3f), 1); }
    }
    for (int i = 0; i < p.grenades; i++) { float gx = rx - 9 * s - i * 26 * s, gy = py + 123 * s; DrawEllipse((int)gx, (int)gy, 7.5f * s, 9 * s, BRONZE); DrawRectangleRec({gx - 3 * s, gy - 13 * s, 6 * s, 5 * s}, BRONZE); DrawRing({gx + 6 * s, gy - 11 * s}, 2.5f * s, 4 * s, 0, 360, 10, BRONZE); }

    if (!scoped) { float r = 122 * s; DrawMap(w, W - 48 * s - r, 52 * s + r, r); } Compass(w, cx, 22 * s);
    // What was picked up and who fell.
    float fy = 330 * s; for (int i = (int)w.feed.size() - 1; i >= 0 && !scoped; i--) { auto& f = w.feed[i]; float a = Sat(f.life * 1.5f) * Sat((4.5f - f.life) * 6); shadowed(f.text.c_str(), W - 44 * s + (1 - Sat((4.5f - f.life) * 6)) * 40 * s, fy, 27, WithAlpha(f.kill ? Color{230, 130, 110, 255} : BONE, a), 2); fy += 32 * s * Sat(f.life * 3); }

    // Objective, top left.
    if (auto* o = w.mission.Current(w)) {
        bool fresh = w.mission.bannerT > 0; float tw = MeasureTextEx(body, o->text.c_str(), (fresh ? 36 : 31) * s, s).x; DrawRectangleGradientH(0, (int)(38 * s), (int)(tw + 160 * s), (int)(54 * s), WithAlpha(INK, 0.6f), WithAlpha(INK, 0)); DrawPoly({x + 8 * s, 65 * s}, 4, 9 * s, 0, BRONZE); shadowed(o->text.c_str(), x + 30 * s, 46 * s, fresh ? 36 : 31, fresh ? BONE : WithAlpha(BONE, 0.88f), 0); float yy = 96 * s;
        if (o->kind == Objective::Use && o->count > 1) shadowed(TextFormat("%d of %d", w.mission.progress, o->count), x + 30 * s, yy, 27, BRONZE, 0);
        if (o->kind == Objective::Kill) { int n = w.enemies.Alive(o->tag); if (n && !w.enemies.pool[0].Boss()) shadowed(TextFormat("%d remaining", n), x + 30 * s, yy, 27, BRONZE, 0); }
        if (o->time > 0) { int t = (int)ceilf(std::max(0.0f, w.mission.timer)); shadowed(TextFormat("%d:%02d", t / 60, t % 60), x + 30 * s, yy, 38, t < 15 && o->kind == Objective::Reach ? ALERT : BRONZE, 0); }
        Vector3 m; if (w.mission.Marker(w, m)) { // clamped to the screen edge when out of view
            Vector3 f = Norm(cam.target - cam.position), rr = Norm(Vector3CrossProduct(f, cam.up)), uu = Vector3CrossProduct(rr, f), v = m - cam.position; float z = Dot(v, f), k = cy / tanf(cam.fovy * DEG2RAD / 2), dist = Len(v); float sx = Dot(v, rr) * k, sy = -Dot(v, uu) * k; float mx = cx - 330 * s, my = cy - 170 * s;
            if (z > 0.1f) { sx /= z; sy /= z; } if (z <= 0.1f || fabsf(sx) > mx || fabsf(sy) > my) { if (z <= 0.1f) sy = fabsf(sy) + 1; float q = std::min(mx / std::max(fabsf(sx), 1.0f), my / std::max(fabsf(sy), 1.0f)); sx *= q; sy *= q; }
            Vector2 c{cx + sx, cy + sy}; float r = (8 + sinf(clock * 3)) * s, a = dist < 3 ? 0.25f : 0.9f; DrawPoly(c, 4, r + 2 * s, 0, WithAlpha(BLACK, 0.5f * a)); DrawPoly(c, 4, r, 0, WithAlpha(BRONZE, a)); if (dist > 4) shadowed(TextFormat("%d m", (int)dist), c.x, c.y + 12 * s, 23, WithAlpha(BONE, a), 1); }
    }
    for (auto& e : w.enemies.pool) if (e.active && !e.dead && e.Boss()) { const Archetype& a = TypeOf(e.type); float bx = cx - 360 * s, by = 84 * s, f = Sat(e.hp / a.hp); bossLag = bossLag < f ? f : Approach(bossLag, f, dt * 0.2f); shadowed(a.name, cx, by - 4 * s, 32, BONE, 1); Slab(bx, by + 36 * s, 720 * s, 13 * s, 5 * s, WithAlpha(INK, 0.75f)); if (bossLag > 0.02f) Slab(bx, by + 36 * s, 720 * s * bossLag, 13 * s, 5 * s, {255, 196, 160, 150}); if (f > 0.02f) Slab(bx, by + 36 * s, 720 * s * f, 13 * s, 5 * s, e.shield > 0 ? BRONZE : ALERT); if (a.armor > 0) DrawRectangleRec({bx, by + 53 * s, 720 * s * Sat(e.armor / a.armor), 4 * s}, STEELB); if (e.shield > 0) shadowed("Shielded: break the resonators", cx, by + 60 * s, 26, BRONZE, 1); else if (e.stagger > 0) shadowed("Exposed", cx, by + 60 * s, 26, BONE, 1); break; }
    if (w.focus >= 0 && w.focus < (int)w.level.items.size()) {
        auto& it = w.level.items[w.focus]; bool gun = it.kind == ItemKind::Weapon; std::string t = gun ? std::string("Take ") + Def(it.value).name : it.prompt; float tw = MeasureTextEx(body, t.c_str(), 30 * s, s).x, px = cx - tw / 2, pyy = cy + 112 * s; DrawRectangleRec({px - 58 * s, pyy - 10 * s, tw + 82 * s, 52 * s}, WithAlpha(INK, 0.6f)); DrawRectangleRec({px - 46 * s, pyy - 1 * s, 34 * s, 34 * s}, WithAlpha(INK, 0.8f)); DrawRectangleLinesEx({px - 46 * s, pyy - 1 * s, 34 * s, 34 * s}, 1.5f * s, BRONZE); Text(body, "E", px - 29 * s, pyy + 1 * s, 30, BONE, 1); shadowed(t.c_str(), px, pyy, 30, BONE, 0);
        if (gun) { Text(body, Def(it.value).cls, cx, pyy + 44 * s, 25, BRONZE, 1, 0.6f); Icon(w, it.value, cx, pyy - 68 * s, 270 * s, WHITE); }
        if (it.hold > 0) { DrawRectangleRec({px - 46 * s, pyy + 38 * s, tw + 46 * s, 4 * s}, WithAlpha(INK, 0.6f)); DrawRectangleRec({px - 46 * s, pyy + 38 * s, (tw + 46 * s) * Sat(w.useHold / it.hold), 4 * s}, BRONZE); }
    }
    if (cfg.subtitles && wheel < 0.3f) if (auto* l = w.mission.Line()) { std::string n = SpeakerName(l->who); float sw = 760 * s, h = Wrap(body, l->text, 0, 0, sw, 33, BONE, 1, false), yy = H - 190 * s - h; float tw = std::min(sw, MeasureTextEx(body, l->text.c_str(), 33 * s, 0.6f * s).x); DrawRectangleRec({cx - tw / 2 - 26 * s, yy - 40 * s, tw + 52 * s, h + 48 * s}, WithAlpha(INK, 0.5f)); Text(body, n.c_str(), cx, yy - 34 * s, 25, SpeakerColor(l->who), 1, 2); Wrap(body, l->text, cx, yy, sw, 33, BONE, 1); }
}

// ------------------------------------------------------------------ weapon wheel
// ------------------------------------------------------------------ powers
Rectangle UIManager::PowerTile(int i) const { float w = 400 * s, h = 214 * s, g = 22 * s; return {W / 2.0f - 1.5f * w - g + (i % 3) * (w + g), H / 2.0f - h - g / 2 + (i / 3) * (h + g), w, h}; }
void UIManager::Powers(const World& w, float open) {
    if (open <= 0) return; float k = Smooth(open); Fade(0.5f * k, INK); Rectangle f = PowerTile(0); Text(title, "Powers", f.x, f.y - 92 * s, 52, WithAlpha(BONE, k), 0, 3); Text(body, TextFormat("%d points", w.points), PowerTile(2).x + f.width, f.y - 72 * s, 40, WithAlpha(BRONZE, k), 2, 1);
    for (int i = 0; i < PW_COUNT; i++) {
        Rectangle r = PowerTile(i); int n = w.powers[i]; bool buy = n == 0 && w.points >= kPowers[i].cost, can = n > 0 || buy; DrawRectangleRec(r, WithAlpha(can ? Color{44, 36, 28, 255} : INK, 0.92f * k)); DrawRectangleLinesEx(r, 2 * s, WithAlpha(can ? BRONZE : DIM, (can ? 0.9f : 0.3f) * k));
        bool on = CheckCollisionPointRec(GetMousePosition(), r); if (on) DrawRectangleRec(r, WithAlpha(BRONZE, 0.16f * k)); Text(body, TextFormat("%d", i + 1), r.x + r.width - 20 * s, r.y + 14 * s, 34, WithAlpha(can ? BRONZE : DIM, k), 2, 1);
        Text(body, kPowers[i].name, r.x + 22 * s, r.y + 16 * s, 38, WithAlpha(can ? BONE : DIM, k), 0, 1); Wrap(body, kPowers[i].text, r.x + 22 * s, r.y + 66 * s, r.width - 44 * s, 28, WithAlpha(DIM, k));
        Text(body, n > 0 ? TextFormat("Use   (%d left)", n) : buy ? TextFormat("Buy and use:  %d points", kPowers[i].cost) : TextFormat("%d points needed", kPowers[i].cost), r.x + 22 * s, r.y + r.height - 48 * s, 32, WithAlpha(can ? BRONZE : DIM, k), 0, 1);
    }
    Text(body, "Click a power or press its number.    T: close", W / 2.0f, PowerTile(3).y + f.height + 24 * s, 28, WithAlpha(BONE, 0.85f * k), 1, 0.6f);
}

void UIManager::Wheel(const World& w, float open, int cat, int pick, Vector2 aim) {
    if (open <= 0) return; const Arsenal& a = w.player.arms; float k = Smooth(open), cx = W / 2.0f, cy = H / 2.0f, r0 = 168 * s * (0.8f + 0.2f * k), r1 = 418 * s * (0.8f + 0.2f * k); Fade(0.42f * k, INK);
    for (int c = 0; c < CAT_COUNT; c++) {
        float mid = c * 45.0f - 90, m = mid * DEG2RAD; bool on = c == cat; int own[4], n = 0; for (int i = 0; i < W_COUNT && n < 4; i++) if (Def(i).cat == c && a.slot[i].owned) own[n++] = i;
        float out = on && n ? 14 * s : 0; DrawRing({cx, cy}, r0, r1 + out, mid - 21.6f, mid + 21.6f, 24, on && n ? WithAlpha({74, 54, 30, 255}, 0.9f * k) : WithAlpha(INK, (n ? 0.80f : 0.5f) * k)); DrawRing({cx, cy}, r1 + out, r1 + out + 4 * s, mid - 21.6f, mid + 21.6f, 24, WithAlpha(on && n ? BRONZE : DIM, (on ? 1.0f : n ? 0.45f : 0.15f) * k)); if (Def(a.want).cat == c) DrawRing({cx, cy}, r0, r0 + 5 * s, mid - 21.6f, mid + 21.6f, 24, WithAlpha(BONE, k));
        float ix = cx + cosf(m) * (r0 + r1) * 0.5f, iy = cy + sinf(m) * (r0 + r1) * 0.5f; Text(body, TextFormat("%d", c + 1), cx + cosf(m) * (r0 + 22 * s), cy + sinf(m) * (r0 + 22 * s) - 11 * s, 22, WithAlpha(n ? BRONZE : DIM, (n ? 0.9f : 0.3f) * k), 1);
        if (!n) { Text(body, kCategoryName[c], ix, iy - 12 * s, 21, WithAlpha(DIM, 0.4f * k), 1, 1); continue; }
        int show = on && pick >= 0 ? pick : a.InCategory(c, false); if (show < 0) show = own[0]; const WeaponDef& d = Def(show); auto& sl = a.slot[show]; bool dry = sl.mag + sl.reserve == 0; Icon(w, show, ix, iy - 10 * s, (on ? 205 : 176) * s, WithAlpha(dry ? Color{200, 110, 100, 255} : WHITE, (on ? 1.0f : 0.82f) * k));
        Text(body, d.name, ix, iy + 24 * s, 23, WithAlpha(on ? BONE : DIM, k), 1, 0.6f); Text(body, dry ? "EMPTY" : TextFormat("%d / %d", sl.mag, sl.reserve), ix, iy + 48 * s, 21, WithAlpha(dry ? ALERT : on ? BRONZE : DIM, k), 1, 0.6f);
        if (n > 1) for (int i = 0; i < n; i++) DrawCircleV({ix + (i - (n - 1) / 2.0f) * 14 * s, iy - 50 * s}, (own[i] == show ? 4.5f : 3.0f) * s, WithAlpha(own[i] == show ? BRONZE : DIM, k));
    }
    DrawCircleV({cx, cy}, r0 - 8 * s, WithAlpha(INK, 0.9f * k)); DrawRing({cx, cy}, r0 - 10 * s, r0 - 8 * s, 0, 360, 72, WithAlpha(BRONZE, 0.6f * k)); float l = sqrtf(aim.x * aim.x + aim.y * aim.y); if (l > 0.05f) { float g = atan2f(aim.y, aim.x); Vector2 t{cx + cosf(g) * (r0 - 12 * s), cy + sinf(g) * (r0 - 12 * s)}; DrawPoly(t, 3, 11 * s * Sat(l * 2), g * RAD2DEG, WithAlpha(BRONZE, k)); }
    int id = pick >= 0 ? pick : a.want; if (!a.slot[id].owned) { Text(body, "No weapon yet", cx, cy - 14 * s, 28, WithAlpha(DIM, k), 1); return; } const WeaponDef& d = Def(id);
    Text(body, d.name, cx, cy - 112 * s, 38, WithAlpha(BONE, k), 1, 1); Text(body, d.cls, cx, cy - 72 * s, 23, WithAlpha(BRONZE, k), 1, 0.4f);
    float dmg = d.damage * d.pellets * (d.attack == Attack::Flame ? 2.2f : 1), v[4] = {Sat(sqrtf(dmg / 300)), Sat(d.rpm / 900), Sat((d.attack == Attack::Bullet || d.attack == Attack::Beam ? d.falloffEnd : d.attack == Attack::Flame ? 11.0f : 80.0f) / 180), Sat(1 - d.kick / 6.5f)}; static const char* nm[4] = {"Damage", "Rate", "Range", "Control"};
    for (int i = 0; i < 4; i++) { float yy = cy + (-36 + i * 27) * s; Text(body, nm[i], cx - 14 * s, yy - 2 * s, 21, WithAlpha(DIM, k), 2, 0.4f); DrawRectangleRec({cx - 2 * s, yy + 6 * s, 104 * s, 7 * s}, WithAlpha(BLACK, 0.6f * k)); DrawRectangleRec({cx - 2 * s, yy + 6 * s, 104 * s * v[i] * k, 7 * s}, WithAlpha(BONE, k)); }
    if (d.noise < 20) Text(body, "SILENCED", cx, cy + 78 * s, 21, WithAlpha(HEAL, k), 1, 1); Text(body, "Mouse: choose    Scroll: variant    Release Q: equip", cx, cy + r1 + 26 * s, 25, WithAlpha(BONE, 0.85f * k), 1, 0.6f);
}
