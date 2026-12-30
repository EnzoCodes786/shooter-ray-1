#include "UIManager.h"
#include "LevelManager.h"
#include <cstring>

static const Color INK{11, 14, 18, 255}, BONE{232, 224, 208, 255}, DIM{150, 146, 136, 255}, BRONZE{214, 152, 74, 255}, ALERT{206, 62, 44, 255}, STEELB{134, 164, 190, 255};
static UIManager* gUi = nullptr;
Font& SignFont() { static Font fb = GetFontDefault(); return gUi ? gUi->body : fb; }

void UIManager::Load() {
    gUi = this;
    std::vector<int> cp; for (int i = 32; i < 256; i++) cp.push_back(i); for (int c : {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2026}) cp.push_back(c);
    auto load = [&](const char* f, int size, bool& own) {
        std::string p = Paths::Asset(std::string("fonts/") + f); Font r{};
        if (FileExists(p.c_str())) r = LoadFontEx(p.c_str(), size, cp.data(), (int)cp.size());
        own = r.texture.id > 0 && r.texture.id != GetFontDefault().texture.id && r.glyphCount > 0;
        if (!own) { TraceLog(LOG_WARNING, "UI: font %s missing, using the built-in font", f); return GetFontDefault(); }
        GenTextureMipmaps(&r.texture); SetTextureFilter(r.texture, TEXTURE_FILTER_TRILINEAR); return r;
    };
    title = load("Cinzel.ttf", 120, ownTitle); body = load("BarlowCondensed-Medium.ttf", 72, ownBody);
}
void UIManager::Unload() { if (ownTitle) UnloadFont(title); if (ownBody) UnloadFont(body); if (map.id) UnloadRenderTexture(map); if (navTex.id) UnloadTexture(navTex); map = {}; navTex = {}; gUi = nullptr; }
void UIManager::Begin(int w, int h, bool m, float d) { W = w; H = h; s = std::min(h / 1080.0f, w / 1600.0f); mouse = m; dt = d; clock += d; Vector2 md = GetMouseDelta(); moved = m && (fabsf(md.x) + fabsf(md.y) > 0); }
void UIManager::Text(Font& f, const char* t, float x, float y, float size, Color c, int al, float sp) {
    size *= s; sp *= s; if (al) { float w = MeasureTextEx(f, t, size, sp).x; x -= al == 1 ? w / 2 : w; }
    DrawTextEx(f, t, {roundf(x), roundf(y)}, size, sp, c);
}
float UIManager::Wrap(Font& f, const std::string& t, float x, float y, float width, float size, Color c, int al, bool draw) {
    std::string line, word; float yy = y; auto flush = [&] { if (draw && !line.empty()) Text(f, line.c_str(), x, yy, size, c, al, 0.6f); yy += size * s * 1.22f; line.clear(); };
    for (size_t i = 0; i <= t.size(); i++) {
        char ch = i < t.size() ? t[i] : ' ';
        if (ch == ' ' || ch == '\n') { std::string tryl = line.empty() ? word : line + " " + word; if (!line.empty() && MeasureTextEx(f, tryl.c_str(), size * s, 0.6f * s).x > width) { flush(); line = word; } else line = tryl; word.clear(); if (ch == '\n') flush(); }
        else word += ch;
    }
    if (!line.empty()) flush();
    return yy - y;
}
bool UIManager::Hover(float x, float y, float w, float h) const { return mouse && CheckCollisionPointRec(GetMousePosition(), {x, y, w, h}); }
void UIManager::Panel(float x, float y, float w, float h, float a) { DrawRectangleRec({x, y, w, h}, WithAlpha(INK, a)); DrawRectangleRec({x, y, w, 2 * s}, WithAlpha(BRONZE, a)); }
void UIManager::Nav(int n, AudioManager& a) {
    int old = sel; if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN) || IsKeyPressed(KEY_S)) sel++; if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP) || IsKeyPressed(KEY_W)) sel--;
    if (n > 0) sel = (sel % n + n) % n; if (sel != old) a.Play(SFX_UI_MOVE); count = 0;
}
bool UIManager::Item(const char* label, float x, float y, float w, AudioManager& a, bool en, const char* right) {
    int id = count++; float h = 50 * s; bool hov = Hover(x, y, w, h); if (hov && moved && sel != id) { sel = id; a.Play(SFX_UI_MOVE); }
    bool on = sel == id; if (on) { DrawRectangleGradientH((int)x, (int)y, (int)w, (int)h, WithAlpha(BRONZE, 0.24f), WithAlpha(BRONZE, 0.0f)); DrawRectangleRec({x, y + 9 * s, 3 * s, h - 18 * s}, BRONZE); }
    Color c = !en ? WithAlpha(DIM, 0.45f) : on ? BONE : WithAlpha(BONE, 0.72f); Text(body, label, x + 20 * s, y + 8 * s, 34, c, 0, 1);
    if (right) Text(body, right, x + w - 16 * s, y + 8 * s, 34, on ? BRONZE : DIM, 2, 1);
    bool go = on && (IsKeyPressed(KEY_ENTER) || (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))); if (go) a.Play(en ? SFX_UI_OK : SFX_DRY, 0.8f);
    return go && en;
}
int UIManager::Adjust(float x, float y, float w) {
    if (sel != count - 1) return 0; if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT) || IsKeyPressed(KEY_A)) return -1; if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT) || IsKeyPressed(KEY_D)) return 1;
    if (Hover(x, y, w, 50 * s) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return GetMousePosition().x < x + w * 0.72f ? -1 : 1;
    if (Hover(x, y, w, 50 * s) && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) return -1;
    return 0;
}

// ------------------------------------------------------------------ menus
UiAction UIManager::MainMenu(const Profile& p, AudioManager& a) {
    DrawRectangleGradientH(0, 0, (int)(W * 0.62f), H, WithAlpha(INK, 0.9f), WithAlpha(INK, 0));
    float x = 130 * s, y = 170 * s; Text(title, "CARILLON", x, y, 118, BONE, 0, 14); DrawRectangleRec({x + 6 * s, y + 132 * s, 690 * s, 2 * s}, BRONZE);
    Text(body, "Every dusk the bells ring, and the valley forgets who it lost.", x + 6 * s, y + 148 * s, 30, DIM, 0, 1);
    Nav(7, a); y += 250 * s; float w = 430 * s, h = 58 * s; UiAction r = UiAction::None;
    const char* label = p.snap.valid ? TextFormat("%s", LevelManager::Title(p.snap.mission)) : p.unlocked ? LevelManager::Title(p.unlocked) : nullptr; bool can = p.unlocked > 0;
    if (Item("New Game", x, y, w, a)) r = UiAction::NewGame;
    if (Item("Continue", x, y + h, w, a, can)) r = UiAction::Continue;
    if (can && label) Text(body, label, x + w + 14 * s, y + h + 12 * s, 26, sel == 1 ? BRONZE : DIM, 0, 1);
    if (Item("Mission Select", x, y + 2 * h, w, a, can)) r = UiAction::OpenMissions;
    if (Item("Powers Shop", x, y + 3 * h, w, a, can)) r = UiAction::OpenShop;
    if (can) Text(body, TextFormat("%d points", p.credits), x + w + 14 * s, y + 3 * h + 12 * s, 26, sel == 3 ? BRONZE : DIM, 0, 1);
    if (Item("Settings", x, y + 4 * h, w, a)) r = UiAction::OpenSettings;
    if (Item("Credits", x, y + 5 * h, w, a)) r = UiAction::OpenCredits;
    if (Item("Exit", x, y + 6 * h, w, a)) r = UiAction::Exit;
    Text(body, "Created by Aryan Qayum", x + 6 * s, H - 104 * s, 30, BONE, 0, 1); Text(body, "Indie developer", x + 6 * s, H - 70 * s, 24, BRONZE, 0, 1);
    return r;
}
UiAction UIManager::MissionSelect(const Profile& p, AudioManager& a, int& m) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.72f)); float x = 130 * s, y = 90 * s; Text(title, "Missions", x, y, 64, BONE, 0, 4); Nav(9, a); y += 120 * s; UiAction r = UiAction::None;
    for (int i = 1; i <= 8; i++) { bool en = i <= p.unlocked, done = p.completed & (1 << (i - 1)); if (Item(TextFormat("%d   %s", i, en ? LevelManager::Title(i) : "Not yet reached"), x, y + (i - 1) * 74 * s, 880 * s, a, en, done ? "Completed" : nullptr)) { m = i; r = UiAction::StartMission; } if (en) Text(body, LevelManager::Place(i), x + 54 * s, y + ((i - 1) * 74 + 44) * s, 22, DIM, 0, 0.6f); }
    if (Item("Back", x, y + 8.2f * 74 * s, 880 * s, a) || IsKeyPressed(KEY_ESCAPE)) r = UiAction::Back;
    return r;
}
UiAction UIManager::SettingsMenu(Settings& c, AudioManager& a, bool) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.8f)); float x = 130 * s, y = 60 * s, w = 980 * s, h = 50 * s; Text(title, "Settings", x, y, 60, BONE, 0, 4); y += 90 * s; Nav(16, a); UiAction r = UiAction::None; float d; int row = 0;
    auto adj = [&](const char* n, const char* v) { float yy = y + row++ * h; bool e = Item(n, x, yy, w, a, true, v); int k = Adjust(x, yy, w); if (k) { a.Play(SFX_UI_MOVE); return (float)k; } return e && IsKeyPressed(KEY_ENTER) ? 1.0f : 0.0f; };
    static const int res[][2] = {{1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}}; int ri = 0; for (int i = 0; i < 6; i++) if (res[i][0] <= c.width) ri = i;
    static const char* ql[] = {"Low", "Medium", "High", "Ultra"}; static const char* as[] = {"Off", "Normal", "Strong"}; auto onoff = [](bool b) { return b ? "On" : "Off"; };
    auto pct = [](float v) { return TextFormat("%d%%", (int)roundf(v * 100)); };
    if ((d = adj("Resolution", TextFormat("%d x %d", c.width, c.height)))) { ri = (ri + (int)d + 6) % 6; c.width = res[ri][0]; c.height = res[ri][1]; r = UiAction::DisplayChanged; }
    if ((d = adj("Fullscreen", onoff(c.fullscreen)))) { c.fullscreen = !c.fullscreen; r = UiAction::DisplayChanged; }
    if ((d = adj("VSync", onoff(c.vsync)))) { c.vsync = !c.vsync; r = UiAction::DisplayChanged; }
    if ((d = adj("Graphics quality", ql[c.quality]))) { c.quality = (c.quality + (int)d + 4) % 4; r = UiAction::SettingsChanged; }
    if ((d = adj("Smooth frame rate", c.dynamic ? "Automatic" : "Off"))) { c.dynamic = !c.dynamic; r = UiAction::SettingsChanged; }
    static const int fl[] = {0, 60, 72, 90, 120, 144}; int fi = 0; for (int i = 0; i < 6; i++) if (fl[i] <= c.fpsLimit) fi = i;
    if ((d = adj("Frame rate limit", c.fpsLimit ? TextFormat("%d", c.fpsLimit) : "None"))) { fi = (fi + (int)d + 6) % 6; c.fpsLimit = fl[fi]; r = UiAction::SettingsChanged; }
    if ((d = adj("Field of view", TextFormat("%d", (int)c.fov)))) { c.fov = std::clamp(c.fov + d * 5, 60.0f, 110.0f); r = UiAction::SettingsChanged; }
    if ((d = adj("Difficulty", kDifficulty[c.difficulty].name))) { c.difficulty = (c.difficulty + (int)d + 4) % 4; r = UiAction::SettingsChanged; }
    if ((d = adj("Mouse sensitivity", TextFormat("%.1f", c.sensitivity)))) { c.sensitivity = std::clamp(c.sensitivity + d * 0.1f, 0.1f, 4.0f); r = UiAction::SettingsChanged; }
    if ((d = adj("Aim assist", as[c.aimAssist]))) { c.aimAssist = (c.aimAssist + (int)d + 3) % 3; r = UiAction::SettingsChanged; }
    if ((d = adj("Invert vertical look", onoff(c.invertY)))) { c.invertY = !c.invertY; r = UiAction::SettingsChanged; }
    if ((d = adj("Master volume", pct(c.master)))) { c.master = Sat(c.master + d * 0.05f); r = UiAction::SettingsChanged; }
    if ((d = adj("Music volume", pct(c.music)))) { c.music = Sat(c.music + d * 0.05f); r = UiAction::SettingsChanged; }
    if ((d = adj("Effects volume", pct(c.sfx)))) { c.sfx = Sat(c.sfx + d * 0.05f); r = UiAction::SettingsChanged; }
    if ((d = adj("Subtitles", onoff(c.subtitles)))) { c.subtitles = !c.subtitles; r = UiAction::SettingsChanged; }
    bool back = Item("Back", x, y + (row + 0.4f) * h, w, a);
    Text(body, "Left and right arrows, or click either side of a value, to change it.", x + 20 * s, y + (row + 1.5f) * h, 24, DIM, 0, 0.6f);
    if (back || IsKeyPressed(KEY_ESCAPE)) r = UiAction::Back;
    return r;
}
UiAction UIManager::Pause(AudioManager& a, bool canSave, const char* note, int diff, int points) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.66f)); float x = 130 * s, y = 200 * s; Text(title, "Paused", x, y, 72, BONE, 0, 5); Nav(7, a); y += 140 * s; float h = 58 * s, w = 560 * s; UiAction r = UiAction::None;
    if (Item("Resume", x, y, w, a)) r = UiAction::Resume; if (Item("Restart Checkpoint", x, y + h, w, a)) r = UiAction::Restart; if (Item("Save Game", x, y + 2 * h, w, a, canSave, nullptr)) r = UiAction::SaveGame;
    if (Item("Powers Shop", x, y + 3 * h, w, a, true, TextFormat("%d points", points))) r = UiAction::OpenShop; if (Item("Difficulty", x, y + 4 * h, w, a, true, kDifficulty[std::clamp(diff, 0, 3)].name)) r = UiAction::Difficulty;
    if (Item("Settings", x, y + 5 * h, w, a)) r = UiAction::OpenSettings; if (Item("Main Menu", x, y + 6 * h, w, a)) r = UiAction::MainMenu;
    if (note && *note) Text(body, note, x + 20 * s, y + 7.4f * h, 28, BRONZE, 0, 1); else if (!canSave) Text(body, "You cannot save during a fight.", x + 20 * s, y + 7.4f * h, 26, DIM, 0, 1);
    if (IsKeyPressed(KEY_ESCAPE)) r = UiAction::Resume;
    return r;
}
UiAction UIManager::Shop(AudioManager& a, int& points, int* owned) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.84f)); float x = 130 * s, y = 90 * s, w = W - 2 * x; Text(title, "Powers", x, y, 64, BONE, 0, 4); Text(body, TextFormat("%d points", points), x + w, y + 14 * s, 44, BRONZE, 2, 1); y += 150 * s; Nav(PW_COUNT + 1, a); UiAction r = UiAction::None;
    for (int i = 0; i < PW_COUNT; i++) {
        float yy = y + i * 84 * s; bool full = owned[i] >= kMaxPower, can = !full && points >= kPowers[i].cost;
        if (Item(kPowers[i].name, x, yy, w, a, can, full ? "Full" : TextFormat("%d points", kPowers[i].cost))) { points -= kPowers[i].cost; owned[i]++; a.Play(SFX_PICKUP, 0.8f); r = UiAction::Upgrade; }
        Text(body, kPowers[i].text, x + 290 * s, yy + 12 * s, 28, DIM, 0, 0.6f); Text(body, TextFormat("You have %d", owned[i]), x + w - 220 * s, yy + 12 * s, 28, owned[i] ? BONE : WithAlpha(DIM, 0.6f), 2, 0.6f);
    }
    if (Item("Back", x, y + (PW_COUNT * 84 + 30) * s, 430 * s, a) || IsKeyPressed(KEY_ESCAPE)) r = UiAction::Back;
    Text(body, "Kills, name tags and finished missions earn points. In a mission, press T to use a power.", x + 20 * s, y + (PW_COUNT * 84 + 104) * s, 26, DIM, 0, 0.6f);
    return r;
}
int UIManager::ChooseDifficulty(AudioManager& a, int cur) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.8f)); float x = 130 * s, y = 170 * s, w = 1180 * s; Text(title, "Choose the difficulty", x, y, 64, BONE, 0, 4); y += 150 * s; Nav(5, a); int r = -1;
    for (int i = 0; i < 4; i++) { float yy = y + i * 84 * s; if (Item(kDifficulty[i].name, x, yy, w, a, true, i == cur ? "Current" : nullptr)) r = i; Text(body, kDifficulty[i].text, x + 290 * s, yy + 12 * s, 28, DIM, 0, 0.6f); }
    if (Item("Back", x, y + 366 * s, 430 * s, a) || IsKeyPressed(KEY_ESCAPE)) r = -2; Text(body, "Every mission is harder than the one before. You can change the difficulty at any time in the pause menu.", x + 20 * s, y + 440 * s, 26, DIM, 0, 0.6f);
    return r;
}
bool UIManager::Confirm(AudioManager& a, const char* q, bool& yes) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.7f)); float w = 760 * s, h = 270 * s, x = (W - w) / 2, y = (H - h) / 2; Panel(x, y, w, h, 0.96f); Wrap(body, q, x + 40 * s, y + 34 * s, w - 80 * s, 32, BONE); Nav(2, a); yes = false;
    if (Item("Cancel", x + 20 * s, y + 140 * s, w - 40 * s, a) || IsKeyPressed(KEY_ESCAPE)) return true; if (Item("Start over", x + 20 * s, y + 196 * s, w - 40 * s, a)) { yes = true; return true; } return false;
}
UiAction UIManager::Debrief(Profile& p, AudioManager& a, const World& w, int m, int nn, int total, int& up) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.82f)); float x = 130 * s, y = 90 * s; Text(body, TextFormat("Mission %d complete", m), x + 4 * s, y, 30, BRONZE, 0, 1); Text(title, LevelManager::Title(m), x, y + 34 * s, 64, BONE, 0, 4); y += 160 * s;
    int acc = w.shotsFired ? w.shotsHit * 100 / w.shotsFired : 0; Text(body, TextFormat("Time  %d:%02d", (int)w.time / 60, (int)w.time % 60), x + 4 * s, y, 30, BONE, 0, 1); Text(body, TextFormat("Accuracy  %d%%", acc), x + 230 * s, y, 30, BONE, 0, 1); Text(body, TextFormat("Name tags  %d of %d", nn, total), x + 480 * s, y, 30, BONE, 0, 1);
    y += 70 * s; Text(body, TextFormat("Upgrade points: %d", p.points), x + 4 * s, y, 34, p.points ? BRONZE : DIM, 0, 1); y += 56 * s; Nav(UP_COUNT + 2, a); UiAction r = UiAction::None;
    for (int i = 0; i < UP_COUNT; i++) { float yy = y + i * 70 * s; if (Item(kUpgrades[i].name, x, yy, 900 * s, a, p.points > 0 && p.upgrades[i] < 3)) { up = i; r = UiAction::Upgrade; } Text(body, kUpgrades[i].text, x + 290 * s, yy + 12 * s, 26, DIM, 0, 0.6f); for (int k = 0; k < 3; k++) { Rectangle q{x + (770 + k * 40) * s, yy + 18 * s, 28 * s, 12 * s}; if (k < p.upgrades[i]) DrawRectangleRec(q, BRONZE); else DrawRectangleLinesEx(q, 1.5f * s, WithAlpha(DIM, 0.6f)); } }
    if (Item("Powers Shop", x, y + ((int)UP_COUNT + 0.3f) * 70 * s, 900 * s, a, true, TextFormat("%d points", p.credits))) r = UiAction::OpenShop;
    if (Item(m < 8 ? "Next mission" : "Main menu", x, y + ((int)UP_COUNT + 1.2f) * 70 * s, 900 * s, a)) r = UiAction::NextMission;
    return r;
}
UiAction UIManager::Credits(AudioManager& a, float) {
    DrawRectangleRec({0, 0, (float)W, (float)H}, WithAlpha(INK, 0.84f)); float x = 130 * s, y = 110 * s; Text(title, "Credits", x, y, 64, BONE, 0, 4); y += 130 * s;
    const char* c[][2] = {{"Created by", "Aryan Qayum, indie developer"}, {"Photo-scanned surfaces and props", "Poly Haven and its artists (CC0): see README.md for every name"}, {"Characters, vehicles, animation", "Generated in code"}, {"Weapons", "Generated in code; Kestrel 9 and Long Merrow from Poly Haven scans"}, {"Music, voices, effects", "Synthesised in code"}, {"Engine library", "raylib 5.5 by Ramon Santamaria and contributors (zlib licence)"}, {"Typefaces", "Cinzel, The Cinzel Project Authors (SIL OFL 1.1)"}, {"", "Barlow Condensed, The Barlow Project Authors (SIL OFL 1.1)"}};
    for (auto& l : c) { Text(body, l[0], x + 4 * s, y, 30, BRONZE, 0, 1); Text(body, l[1], x + 420 * s, y, 30, BONE, 0, 1); y += 56 * s; }
    Text(body, "For everyone whose name was read aloud.", x + 4 * s, y + 40 * s, 30, DIM, 0, 1); Nav(1, a);
    return Item("Back", x, H - 140 * s, 430 * s, a) || IsKeyPressed(KEY_ESCAPE) ? UiAction::Back : UiAction::None;
}
void UIManager::Loading(int m, float) {
    ClearBackground(INK); float x = 130 * s, y = H * 0.38f;
    if (m <= 0) { Text(title, "CARILLON", x, y, 90, BONE, 0, 10); Text(body, "A game by Aryan Qayum", x + 4 * s, y + 116 * s, 32, BRONZE, 0, 1); Text(body, "Casting the bells...", x + 4 * s, y + 166 * s, 28, DIM, 0, 1); return; }
    static const char* tip[8] = {"Sappers count from ten. It keeps the hands steady.", "The deep tunnels are the only quiet place in Orsholt.", "Every bell carries the name of the town it was cast for. None carries a person's.", "Ilke writes the names each morning, before she forgets why.", "Provosts look to their officer. Without one, they look for the door.", "The Choir does not retreat. There is nobody left inside to be afraid.", "4,112 people were on the bridge.", "Somebody had to remember why."};
    Text(body, TextFormat("Mission %d", m), x + 4 * s, y, 32, BRONZE, 0, 1); Text(title, LevelManager::Title(m), x, y + 38 * s, 84, BONE, 0, 6); Text(body, LevelManager::Place(m), x + 4 * s, y + 144 * s, 32, DIM, 0, 1); Text(body, tip[m - 1], x + 4 * s, H - 130 * s, 30, DIM, 0, 1);
}

// ------------------------------------------------------------------ overlays
void UIManager::Fade(float a, Color c) { if (a > 0) DrawRectangle(0, 0, W, H, WithAlpha(c, a)); }
void UIManager::TitleCard(const char* sm, const char* big, float a) { Text(body, sm, W / 2.0f, H * 0.40f, 34, WithAlpha(BRONZE, a), 1, 3); Text(title, big, W / 2.0f, H * 0.44f, 92, WithAlpha(BONE, a), 1, 8); }
void UIManager::Cinematic(const char* t, float a, float bars, bool skip) {
    float b = H * 0.11f * bars; DrawRectangleRec({0, 0, (float)W, b}, BLACK); DrawRectangleRec({0, H - b, (float)W, b + 1}, BLACK);
    if (t && *t) { float w = 1100 * s, h = Wrap(body, t, 0, 0, w, 36, BONE, 1, false), y = H - H * 0.11f - h - 34 * s; Wrap(body, t, W / 2.0f + 2 * s, y + 2 * s, w, 36, WithAlpha(BLACK, a * 0.8f), 1); Wrap(body, t, W / 2.0f, y, w, 36, WithAlpha(BONE, a), 1); }
    if (skip) Text(body, "Space: skip", W - 40 * s, H - 52 * s, 24, WithAlpha(DIM, 0.8f), 2, 0.6f);
}
void UIManager::Death(float t, const char* why) { float a = Smooth((t - 0.6f) / 1.2f); Fade(a * 0.72f, {30, 4, 2, 255}); Text(title, "Forgotten", W / 2.0f, H * 0.4f, 96, WithAlpha(BONE, a), 1, 8); Text(body, why, W / 2.0f, H * 0.53f, 32, WithAlpha(DIM, a), 1, 1); if (t > 1.6f) Text(body, "Space: return to the last checkpoint", W / 2.0f, H * 0.62f, 30, BRONZE, 1, 1); }
void UIManager::Note(const Interactable& n) {
    Fade(0.55f, INK); float w = 780 * s, tw = w - 130 * s, h = Wrap(body, n.text, 0, 0, tw, 32, INK, 0, false) + 210 * s, x = (W - w) / 2, y = (H - h) / 2; DrawRectangleRec({x + 8 * s, y + 10 * s, w, h}, {0, 0, 0, 120}); DrawRectangleRec({x, y, w, h}, {222, 211, 182, 255}); DrawRectangleRec({x + 40 * s, y + 104 * s, w - 80 * s, 1.5f * s}, {120, 90, 60, 160});
    Text(title, n.title.c_str(), x + 60 * s, y + 44 * s, 40, {52, 40, 32, 255}, 0, 1); Wrap(body, n.text, x + 64 * s, y + 128 * s, tw, 32, {58, 48, 40, 255}); Text(body, "E: close", x + w - 44 * s, y + h - 46 * s, 24, {130, 104, 80, 255}, 2, 0.6f);
}
void UIManager::NameToast(const Interactable& n, float t) { float a = Smooth(t * 2) * Smooth((7 - t) * 1.2f), w = 520 * s, h = Wrap(body, n.text, 0, 0, w - 56 * s, 27, BONE, 0, false) + 92 * s, x = W - w - 40 * s, y = H * 0.36f; Panel(x, y, w, h, 0.88f * a); Text(title, n.title.c_str(), x + 28 * s, y + 20 * s, 34, WithAlpha(BRONZE, a), 0, 1); Wrap(body, n.text, x + 28 * s, y + 66 * s, w - 56 * s, 27, WithAlpha(BONE, a)); }
void UIManager::Toast(const char* t, float a) { Text(body, t, 44 * s, H * 0.17f, 28, WithAlpha(BRONZE, a), 0, 1); }
