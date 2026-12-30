#include "Weapon.h"
#include "AudioManager.h"

static const WeaponDef kWeapons[W_COUNT] = {
    {"KESTREL 9", "Pistol", FireMode::Semi, 26, 2.2f, 400, 1, 15, 105, 1.35f, false, 0.9f, 0.18f, 0.55f, 1.3f, 0.35f, 9,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.2f, 1}, {0.4f, 1}, {-0.3f, 1}, {0, 1}}, 18, 50, 0.45f, 0.86f, 0.14f, 1.0f, 0.1f, 0.1f, SFX_PISTOL, CAT_SIDEARM, Attack::Bullet, 0, 0, 55, WF_HANDGUN},
    {"TOLLER .50", "Heavy pistol", FireMode::Semi, 74, 2.3f, 150, 1, 7, 42, 1.9f, false, 1.2f, 0.12f, 1.6f, 4.6f, 0.9f, 6,
     {{0, 1}, {0.6f, 1}, {-0.5f, 1}, {0.4f, 1}, {-0.7f, 1}, {0.3f, 1}, {0, 1}, {0, 1}}, 25, 70, 0.5f, 0.8f, 0.2f, 0.95f, 0.75f, 0.32f, SFX_HEAVY, CAT_SIDEARM, Attack::Bullet, 0, 0, 60, WF_HANDGUN},
    {"ROOK 45", "Submachine gun", FireMode::Auto, 19, 1.7f, 850, 1, 32, 192, 1.75f, false, 1.5f, 0.55f, 0.16f, 0.62f, 0.42f, 10,
     {{0.2f, 1}, {0.4f, 1}, {0.7f, 0.9f}, {0.9f, 0.8f}, {0.6f, 0.8f}, {0.3f, 0.7f}, {0.7f, 0.7f}, {1.0f, 0.6f}}, 12, 38, 0.4f, 0.85f, 0.16f, 1.0f, 0.05f, 0.09f, SFX_SMG, CAT_SMG, Attack::Bullet, 0, 0, 55, 0},
    {"HR-4", "Assault rifle", FireMode::Auto, 27, 1.9f, 640, 1, 30, 180, 2.1f, false, 1.7f, 0.2f, 0.2f, 0.85f, 0.4f, 8,
     {{0, 1.1f}, {0.2f, 1}, {0.6f, 0.9f}, {0.8f, 0.7f}, {0.1f, 0.8f}, {-0.6f, 0.8f}, {-0.9f, 0.7f}, {-0.3f, 0.8f}}, 32, 90, 0.55f, 0.72f, 0.2f, 0.94f, 0.25f, 0.13f, SFX_RIFLE, CAT_RIFLE, Attack::Bullet, 0, 0, 55, 0},
    {"C7 CONCORD", "Burst rifle", FireMode::Burst, 31, 2.0f, 940, 1, 27, 162, 2.0f, false, 1.6f, 0.12f, 0.22f, 0.7f, 0.25f, 9,
     {{0, 1}, {0.2f, 0.8f}, {-0.2f, 0.7f}, {0.1f, 1}, {-0.2f, 0.8f}, {0.2f, 0.7f}, {0, 1}, {0, 0.8f}}, 40, 110, 0.6f, 0.62f, 0.22f, 0.93f, 0.4f, 0.12f, SFX_BURST, CAT_RIFLE, Attack::Bullet, 0, 0, 55, 0},
    {"DROVER 12", "Shotgun", FireMode::Semi, 13, 1.4f, 75, 9, 8, 48, 0.52f, true, 3.4f, 2.4f, 0.6f, 5.2f, 0.9f, 6,
     {{0.3f, 1}, {-0.4f, 1}, {0.5f, 1}, {-0.2f, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {0, 1}}, 8, 26, 0.18f, 0.86f, 0.2f, 0.93f, 0.1f, 0.36f, SFX_SHOTGUN, CAT_SHOTGUN, Attack::Bullet, 0, 0, 60, WF_PUMP},
    {"LONG MERROW", "Sniper rifle", FireMode::Semi, 150, 2.5f, 45, 1, 5, 30, 2.7f, false, 5.0f, 0.02f, 2.0f, 6.0f, 0.6f, 5,
     {{0.2f, 1}, {-0.2f, 1}, {0.1f, 1}, {-0.3f, 1}, {0.2f, 1}, {0, 1}, {0, 1}, {0, 1}}, 120, 300, 0.8f, 0.2f, 0.28f, 0.88f, 0.85f, 0.4f, SFX_SNIPER, CAT_MARKSMAN, Attack::Bullet, 0, 0, 70, WF_BOLT | WF_SCOPE},
    {"WASP SD", "Silenced submachine gun", FireMode::Auto, 23, 1.9f, 720, 1, 30, 180, 1.8f, false, 1.3f, 0.32f, 0.13f, 0.5f, 0.3f, 11,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 14, 42, 0.45f, 0.8f, 0.17f, 0.99f, 0.15f, 0.06f, SFX_SUPPRESSED, CAT_SMG, Attack::Bullet, 0, 0, 14, 0},
    {"MAGPIE", "Automatic shotgun", FireMode::Auto, 9, 1.4f, 230, 9, 12, 60, 2.5f, false, 3.8f, 3.0f, 0.5f, 3.4f, 1.2f, 6,
     {{0.4f, 1}, {-0.5f, 1}, {0.8f, 0.9f}, {-0.7f, 1}, {0.9f, 0.8f}, {-0.8f, 0.9f}, {0.6f, 0.8f}, {-0.3f, 1}}, 7, 22, 0.15f, 0.88f, 0.22f, 0.9f, 0.1f, 0.26f, SFX_AUTOSHOT, CAT_SHOTGUN, Attack::Bullet, 0, 0, 60, 0},
    {"SARN DMR", "Marksman rifle", FireMode::Semi, 66, 2.3f, 280, 1, 12, 72, 2.2f, false, 2.6f, 0.05f, 0.8f, 2.1f, 0.5f, 7,
     {{0.2f, 1}, {-0.3f, 1}, {0.4f, 0.9f}, {-0.2f, 1}, {0.5f, 0.9f}, {-0.4f, 1}, {0.2f, 1}, {0, 1}}, 70, 180, 0.7f, 0.36f, 0.24f, 0.92f, 0.55f, 0.2f, SFX_DMR, CAT_MARKSMAN, Attack::Bullet, 0, 0, 62, WF_SCOPE},
    {"HARROW", "Belt-fed machine gun", FireMode::Auto, 30, 1.8f, 620, 1, 100, 200, 4.4f, false, 2.8f, 0.45f, 0.09f, 0.78f, 0.7f, 7,
     {{0.3f, 1}, {-0.5f, 0.9f}, {0.7f, 0.8f}, {-0.6f, 0.9f}, {0.5f, 0.7f}, {-0.8f, 0.8f}, {0.6f, 0.7f}, {-0.2f, 0.8f}}, 40, 110, 0.6f, 0.75f, 0.36f, 0.78f, 0.4f, 0.15f, SFX_LMG, CAT_HEAVY, Attack::Bullet, 0, 0, 65, 0},
    {"KILN", "Flamethrower", FireMode::Auto, 7, 1, 900, 1, 120, 240, 3.2f, false, 2.2f, 1.6f, 0, 0.1f, 0.1f, 8,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 90, 100, 1, 0.9f, 0.25f, 0.84f, 0.5f, 0.035f, SFX_FLAME, CAT_HEAVY, Attack::Flame, 22, 0.35f, 25, WF_NOSHELL},
    {"THUMPER", "Grenade launcher", FireMode::Semi, 150, 1, 85, 1, 6, 18, 3.6f, false, 1.2f, 0.3f, 0.6f, 4.2f, 0.8f, 6,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 90, 100, 1, 0.82f, 0.26f, 0.88f, 0.4f, 0.3f, SFX_THUMP, CAT_LAUNCHER, Attack::Grenade, 27, 5.2f, 40, WF_NOSHELL},
    {"TOLL", "Rocket launcher", FireMode::Semi, 420, 1, 60, 1, 1, 6, 3.4f, false, 1.0f, 0.1f, 0, 5.0f, 1.2f, 5,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 90, 100, 1, 0.6f, 0.4f, 0.76f, 0.5f, 0.5f, SFX_ROCKET, CAT_LAUNCHER, Attack::Rocket, 34, 7.0f, 70, WF_NOSHELL},
    {"QUILL", "Silent crossbow", FireMode::Semi, 185, 2.5f, 60, 1, 1, 16, 1.7f, false, 1.4f, 0.04f, 0, 1.4f, 0.2f, 8,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 90, 100, 1, 0.42f, 0.2f, 0.98f, 0.8f, 0.08f, SFX_CROSSBOW, CAT_SPECIAL, Attack::Bolt, 75, 0, 3, WF_NOSHELL | WF_SCOPE},
    {"CHOIR LANCE", "Charged beam", FireMode::Auto, 230, 1.6f, 70, 1, 8, 32, 2.8f, false, 0.4f, 0, 0, 3.0f, 0.4f, 6,
     {{0, 1}, {0.3f, 1}, {-0.4f, 1}, {0.2f, 1}, {-0.3f, 1}, {0.4f, 1}, {-0.2f, 1}, {0, 1}}, 90, 200, 0.8f, 0.55f, 0.28f, 0.88f, 1, 0.35f, SFX_LANCE, CAT_SPECIAL, Attack::Beam, 0, 0, 60, WF_NOSHELL},
};
const char* const kCategoryName[CAT_COUNT] = {"SIDEARMS", "SUBMACHINE GUNS", "RIFLES", "SHOTGUNS", "MARKSMAN", "HEAVY", "LAUNCHERS", "SPECIAL"};
const WeaponDef& Def(int id) { return kWeapons[std::clamp(id, 0, W_COUNT - 1)]; }

// ------------------------------------------------------------------ Arsenal
void Arsenal::Give(int id, bool select) {
    Slot& s = slot[id];
    if (!s.owned) { s.owned = true; s.mag = Def(id).mag; s.reserve = MaxReserve(id) / 2; }
    else s.reserve = std::min(MaxReserve(id), s.reserve + Def(id).mag * 2);
    if (select) Select(id);
}
bool Arsenal::AddAmmo(float f) {
    bool any = false;
    for (int i = 0; i < W_COUNT; i++) if (slot[i].owned && slot[i].reserve < MaxReserve(i)) { slot[i].reserve = std::min(MaxReserve(i), slot[i].reserve + std::max(1, (int)(Def(i).reserve * f))); any = true; }
    return any;
}
void Arsenal::Select(int id) { if (id >= 0 && id < W_COUNT && slot[id].owned && id != want) { want = id; CancelReload(); burstLeft = 0; } }
void Arsenal::Cycle(int dir) { // in the order of the wheel
    int order[W_COUNT], n = 0, at = 0; for (int c = 0; c < CAT_COUNT; c++) for (int i = 0; i < W_COUNT; i++) if (Def(i).cat == c) { if (i == want) at = n; order[n++] = i; }
    for (int i = 1; i <= n; i++) { int k = order[((at + dir * i) % n + n) % n]; if (slot[k].owned) { Select(k); return; } }
}
int Arsenal::InCategory(int c, bool next) const { // the last used weapon of a category, or the one after the current weapon
    int first = -1; bool past = false; for (int i = 0; i < W_COUNT; i++) if (Def(i).cat == c && slot[i].owned) { if (first < 0) first = i; if (next && past) return i; if (i == want) past = true; }
    if (!next && first >= 0 && slot[last[c]].owned && Def(last[c]).cat == c) return last[c]; return first;
}
void Arsenal::StartReload() {
    Slot& s = slot[cur];
    if (reloadT >= 0 || Busy() || !s.owned || s.mag >= Def(cur).mag || s.reserve <= 0) return;
    reloadT = 0; burstLeft = 0;
}
int Arsenal::Update(float dt, bool trigger, bool pressed, bool blocked, AudioManager& audio) {
    const WeaponDef& d = Def(cur); Slot& s = slot[cur];
    cooldown -= dt; sinceShot += dt;
    slideT = std::max(0.0f, slideT - dt * 14); pumpT = std::min(1.0f, pumpT + dt * 2.1f);
    bloom = std::max(0.0f, bloom - dt * (sinceShot > 0.12f ? 7 : 1.5f));
    if (sinceShot > 0.35f) patternAt = 0;
    if (cur != want) {
        swap += dt * 5.5f;
        if (swap >= 1) { swap = 1; cur = want; last[Def(cur).cat] = cur; cooldown = 0.12f; pumpT = 1; charge = 0; drawn = 0; audio.Play(SFX_SWITCH, 0.6f); }
        return 0;
    }
    swap = std::max(0.0f, swap - dt * 4.5f); drawn += dt;
    if (reloadT >= 0) {
        float before = reloadT; reloadT += dt * reloadSpeed / d.reload;
        auto cross = [&](float t) { return before < t && reloadT >= t; };
        if (d.shellReload) {
            if (cross(0.55f)) { audio.Play(SFX_SHELL, 0.7f, GRng().R(0.95f, 1.05f)); s.mag++; s.reserve--; }
            if (reloadT >= 1) { reloadT = s.mag < d.mag && s.reserve > 0 && !pressed ? 0 : -1; if (reloadT < 0) { pumpT = 0; audio.Play(SFX_PUMP, 0.8f); } }
            if (pressed && s.mag > 0 && reloadT > 0.6f) reloadT = -1;
        } else {
            if (cross(0.22f)) audio.Play(SFX_MAG_OUT, 0.7f);
            if (cross(0.62f)) audio.Play(SFX_MAG_IN, 0.8f);
            if (cross(0.84f)) audio.Play(SFX_BOLT, 0.7f);
            if (reloadT >= 1) { int n = std::min(d.mag - s.mag, s.reserve); s.mag += n; s.reserve -= n; reloadT = -1; }
        }
        if (reloadT >= 0) return 0;
    }
    if (blocked || swap > 0.3f) { burstLeft = 0; charge = 0; return 0; }
    if (s.mag <= 0 && s.reserve > 0) { burstLeft = 0; charge = 0; if (cooldown <= 0) StartReload(); return 0; } // an empty weapon reloads by itself
    if (d.attack == Attack::Beam) { // hold to charge; it fires by itself when full
        bool on = trigger && s.mag > 0 && cooldown <= 0; if (on && charge == 0) audio.Play(SFX_CHARGE, 0.6f);
        charge = on ? charge + dt / 0.75f : std::max(0.0f, charge - dt * 3); if (on && charge < 1) return 0; if (on) charge = 0; else if (s.mag > 0) return 0;
    }
    bool fire = trigger || pressed; // every weapon keeps firing, at its own rate, while the button is held
    if (d.mode == FireMode::Burst) { if (fire && burstLeft == 0 && cooldown <= 0) burstLeft = 3; fire = burstLeft > 0; }
    if (!fire || cooldown > 0) return 0;
    if (s.mag <= 0) { burstLeft = 0; if (pressed) audio.Play(SFX_DRY, 0.6f); cooldown = 0.2f; return 0; }
    s.mag--; sinceShot = 0; slideT = 1; bloom = std::min(bloom + d.bloom, d.bloom * 7);
    cooldown = 60 / d.rpm;
    if (d.mode == FireMode::Burst && --burstLeft == 0) cooldown = 0.24f;
    if (d.flags & (WF_PUMP | WF_BOLT)) pumpT = -0.25f;
    patternAt++;
    return 1;
}
