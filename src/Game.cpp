#include "Game.h"
#include "Story.h"
#include "ScanLibrary.h"

// Used by the benchmark to include GPU time; raylib does not wrap this call.
extern "C" __declspec(dllimport) void __stdcall glFinish(void);
static void GpuFinish() { glFinish(); }

bool Game::Boot(bool hidden) {
    SetTraceLogLevel(hidden ? LOG_WARNING : LOG_INFO);
    const bool ui_ = !opt.uiDir.empty(); if (ui_) { Paths::UseSaveFolder(opt.uiDir); cfg.master = 0; cfg.vsync = false; cfg.width = 1280; cfg.height = 720; }
    if (!hidden && !ui_) SaveSystem::Load(cfg);
    if (opt.w) { cfg.width = opt.w; cfg.height = opt.h; } if (opt.quality >= 0) cfg.quality = opt.quality;
    SetConfigFlags((hidden || ui_ ? FLAG_WINDOW_HIDDEN : 0) | (cfg.vsync && !hidden ? FLAG_VSYNC_HINT : 0));
    if (hidden) InitWindow(640, 360, "CARILLON test"); else { InitWindow(1280, 720, "CARILLON"); SetWindowState(FLAG_WINDOW_RESIZABLE); }
    if (!IsWindowReady()) return false;
    if (!hidden && !ui_ && opt.quality < 0 && !FileExists(Paths::Save("settings.ini").c_str())) cfg.quality = GuessQuality();
    SetExitKey(KEY_NULL);
    if (!hidden && !ui_) ApplyDisplay();
    ui.Load();
    auto splash = [&] { if (hidden) return; ui.Begin(GetScreenWidth(), GetScreenHeight(), false, 0); BeginDrawing(); ui.Loading(0, 0); EndDrawing(); };
    splash();
    audio.Init(hidden); textures.Generate(cfg.quality == 0); splash(); Scans().Load(cfg.quality == 0); splash(); audio.GenerateAll(); audio.UploadAll(); textures.Upload();
    if (!renderer.Init(&textures)) { TraceLog(LOG_ERROR, "RENDER: shaders failed to build. A GPU with OpenGL 3.3 is required."); return false; }
    weapons.Load(); weapons.MakeIcons(renderer); world.enemies.Load(); world.LoadPeople();
    offscreen = hidden; if (offscreen) target = LoadRenderTexture(cfg.width, cfg.height);
    ApplySettings(); if (!hidden && !ui_) SaveSystem::Load(profile);
    return true;
}
void Game::Shutdown() {
    world.level.Unload(); world.enemies.Unload(); world.UnloadPeople(); weapons.Unload(); Scans().Unload(); renderer.Shutdown(); textures.Unload(); ui.Unload(); audio.Shutdown(); if (offscreen) UnloadRenderTexture(target); CloseWindow();
}
void Game::ApplyDisplay() {
    bool full = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE); int mon = GetCurrentMonitor();
    if (cfg.fullscreen != full) ToggleBorderlessWindowed();
    if (!cfg.fullscreen) { int w = std::min(cfg.width, GetMonitorWidth(mon)), h = std::min(cfg.height, GetMonitorHeight(mon) - 40); SetWindowSize(w, h); Vector2 p = GetMonitorPosition(mon); SetWindowPosition((int)p.x + (GetMonitorWidth(mon) - w) / 2, (int)p.y + std::max(30, (GetMonitorHeight(mon) - h) / 2)); }
    if (cfg.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT);
}
void Game::ApplySettings() { audio.SetVolumes(cfg.master, cfg.music, cfg.sfx); world.difficulty = cfg.difficulty; world.aimAssist = cfg.aimAssist; world.camera.baseFov = cfg.fov; renderer.Resize(offscreen ? cfg.width : GetScreenWidth(), offscreen ? cfg.height : GetScreenHeight(), cfg.quality); }
void Game::Cursor(bool v) { if (offscreen || v == wantCursor) return; wantCursor = v; if (v) EnableCursor(); else DisableCursor(); }
void Game::Go(State s) { state = s; stateT = 0; ui.ResetFocus(s == State::Difficulty ? cfg.difficulty : 0); wheelOn = powerOn = false; fireLock = true; slowSum = 0; slowN = 0; }

// ------------------------------------------------------------------ mission flow
void Game::LoadMission(int m, const Snapshot* from, bool intro) {
    Snapshot keep; if (from) { keep = *from; from = &keep; } // the caller may pass our own member
    if (!offscreen) { ui.Begin(GetScreenWidth(), GetScreenHeight(), false, 0); BeginDrawing(); ui.Loading(m, 0); EndDrawing(); }
    LevelManager::Load(world.level, m, renderer, audio); PaceReset(); renderer.dense = m == 4; renderer.Resize(offscreen ? cfg.width : GetScreenWidth(), offscreen ? cfg.height : GetScreenHeight(), cfg.quality);
    for (int i = 0; i < UP_COUNT; i++) world.player.upgrades[i] = profile.upgrades[i];
    world.player.ApplyUpgrades();
    totalNames = 0; for (auto& i : world.level.items) if (i.kind == ItemKind::NameTag) { totalNames++; }
    nameT = -1; toastT = 0;
    if (from || !intro || world.level.intro.empty()) { BeginPlay(from); return; }
    world.Reset(); world.player.dead = false; shots = world.level.intro; fade = 1; Go(State::Intro);
    // Enemies on patrol are already visible in the establishing shots.
    world.mission.Begin(world, nullptr); world.mission.ClearLines();
}
void Game::BeginPlay(const Snapshot* from) {
    world.Reset(); world.points = profile.credits; for (int i = 0; i < PW_COUNT; i++) world.powers[i] = profile.powers[i]; powerOn = false; powerT = 0;
    Player& p = world.player; p.ward = 1; for (auto& i : world.level.items) i.used = false; for (auto& t : world.level.triggers) t.fired = false;
    std::erase_if(world.level.items, [](const Interactable& i) { return i.dropped || (i.kind == ItemKind::Ammo && i.value < 0); });
    for (auto& b : world.level.barrels) { b.dead = false; b.hp = 40; b.fuse = -1; world.level.world.boxes[b.collider].active = true; } for (auto& d : world.level.doors) { d.open = 0; d.lockSide = 0; d.locked = d.startLocked; world.level.world.boxes[d.collider].locked = d.locked; }
    if (!from) {
        p.Spawn(world.level.start, world.level.startYaw); p.hp = p.MaxHp(); p.armor = std::max(p.armor, 0.0f); p.grenades = std::max(p.grenades, 2); p.torch = world.level.torch;
        for (int i = 0; i < W_COUNT; i++) { p.arms.slot[i] = profile.slot[i]; if (p.arms.slot[i].owned) { p.arms.slot[i].mag = Def(i).mag; p.arms.slot[i].reserve = std::max(p.arms.slot[i].reserve, p.arms.MaxReserve(i) / 2); } } p.arms.cur = p.arms.want = profile.weapon;
    }
    world.mission.Begin(world, from);
    if (from) { // a checkpoint taken at the end of a hard fight must still be playable
        p.hp = std::max(p.hp, p.MaxHp() * 0.75f); auto& s = p.arms.slot[p.arms.cur]; if (s.owned) s.reserve = std::max(s.reserve, Def(p.arms.cur).mag * 2); auto& g = p.arms.slot[W_PISTOL]; if (g.owned) g.reserve = std::max(g.reserve, Def(W_PISTOL).mag * 2);
    }
    wheelOn = false; wheelT = 0; bot.Reset(); fade = 1; Go(State::Play);
    if (!from) { checkpoint = world.mission.Capture(world); if (!offscreen) { profile.snap = checkpoint; SaveSystem::Save(profile); } } else checkpoint = *from;
}
void Game::Commit() { profile.credits = world.points; for (int i = 0; i < PW_COUNT; i++) profile.powers[i] = world.powers[i]; }
// Retry assist: on Easy and Normal, each death after the first at one checkpoint lowers damage taken by 12 %,
// down to 40 %, and issues some armour. It ends at the next checkpoint. Hard and Nightmare never use it.
void Game::Retry() {
    int at = world.level.index * 100 + checkpoint.objective; if (at != retryAt) { retryAt = at; retries = 0; } retries++;
    BeginPlay(&checkpoint); if (world.difficulty > 1 || retries < 2) return;
    world.player.ward = std::max(0.4f, 1 - 0.12f * (retries - 1)); world.player.armor = std::max(world.player.armor, 50.0f);
    toast = TextFormat("Retry assist: damage taken reduced by %d%%", (int)roundf(100 - 100 * world.player.ward)); toastT = 4;
}
void Game::LoadMenu() { LevelManager::Load(world.level, 1, renderer, audio); world.Reset(); world.mission = MissionManager{}; world.player.dead = false; world.player.torch = false; fade = 1; Go(State::Menu); Cursor(true); }
void Game::SaveCheckpoint(const char* note) {
    checkpoint = world.mission.Capture(world); if (offscreen) return;
    Commit(); profile.snap = checkpoint; bool ok = SaveSystem::Save(profile); toast = ok ? note : "Could not write the save file"; toastT = 3; audio.Play(SFX_CHECKPOINT, 0.5f);
}
void Game::Carry() { for (int i = 0; i < W_COUNT; i++) profile.slot[i] = world.player.arms.slot[i]; profile.weapon = world.player.arms.want; }
void Game::FinishMission() {
    int m = world.level.index; world.Earn(100 + 20 * m); Commit(); Carry(); newNames = (int)world.mission.names.size(); if (!(profile.completed & (1 << (m - 1)))) profile.points += 2; profile.completed |= 1 << (m - 1); profile.unlocked = std::max(profile.unlocked, std::min(8, m + 1));
    for (int i : world.mission.names) profile.names.insert(m * 1000 + i); int earned = (int)profile.names.size() / 3; profile.points += std::max(0, earned - profile.namesSpent); profile.namesSpent = std::max(profile.namesSpent, earned);
    if (m == 8) profile.ending |= world.mission.choice == 1 ? 2 : 1;
    profile.snap = {}; if (!offscreen) SaveSystem::Save(profile);
}
std::vector<Shot> Game::EndingShots(int c) const { // reuses the camera moves of the level with the ending's text
    std::vector<Shot> r; const auto& o = world.level.outro; if (o.empty()) return r; for (int i = 0; i < 5; i++) { Shot s = o[i % o.size()]; s.text = c == 1 ? kEndingRing[i] : kEndingSilence[i]; s.time = 9.5f; r.push_back(s); } return r;
}

Input Game::ReadInput(float dt) {
    Input in; float k = 0.0021f * cfg.sensitivity * Mix(1, Def(world.player.arms.cur).adsFov, world.player.ads); Vector2 d = GetMouseDelta(); in.look = {d.x * k, d.y * k * (cfg.invertY ? -1.f : 1.f)};
    in.move = {(float)IsKeyDown(KEY_D) - IsKeyDown(KEY_A), (float)IsKeyDown(KEY_W) - IsKeyDown(KEY_S)}; in.jump = IsKeyPressed(KEY_SPACE); in.crouch = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_C); in.sprint = IsKeyDown(KEY_LEFT_SHIFT);
    in.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT); in.firePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT); in.aim = IsMouseButtonDown(MOUSE_BUTTON_RIGHT); in.reload = IsKeyPressed(KEY_R); in.use = IsKeyDown(KEY_E); in.usePressed = IsKeyPressed(KEY_E); in.grenade = IsKeyPressed(KEY_G); in.melee = IsKeyPressed(KEY_V); in.torch = IsKeyPressed(KEY_F);
    for (int i = 0; i < CAT_COUNT; i++) if (IsKeyPressed(KEY_ONE + i)) in.category = i; in.inspect = IsKeyPressed(KEY_X); float w = GetMouseWheelMove(); in.wheel = w > 0 ? -1 : w < 0 ? 1 : 0;
    if (!in.fire) fireLock = false; if (fireLock) in.fire = in.firePressed = false; // the click that closed a menu does not fire
    AimAssist(in, dt); return in;
}
// Aim help for the mouse. Near a visible enemy the view turns a little more slowly, and while aiming or firing it is drawn gently
// towards the target; Strong also swings the sights onto an enemy close to the crosshair. It never fires and never turns to an
// enemy far from the crosshair. Off, Normal and Strong in Settings.
void Game::AimAssist(Input& in, float dt) {
    if (in.aim && !wasAim) snapT = cfg.aimAssist == 2 ? 0.25f : 0; wasAim = in.aim; snapT -= dt; world.onTarget = false; const bool strong = cfg.aimAssist == 2;
    const Player& p = world.player; if (p.dead || wheelOn || powerOn) return; Vector3 eye = p.Eye(); float best = 1, off = 1e9f, yaw = 0, pitch = 0, dist = 1; bool found = false;
    for (auto& e : world.enemies.pool) {
        if (!e.active || e.dead) continue; Vector3 t = Mix(e.pose.neck, e.pose.pelvis, strong ? 0.15f : 0.3f), v = t - eye; float d = Len(v); if (d < 1 || d > 90) continue;
        float dy = WrapAngle(YawOf(v) - p.yaw), dp = asinf(std::clamp(v.y / d, -1.0f, 1.0f)) - p.pitch, a = sqrtf(dy * dy + dp * dp), cone = std::max(0.06f, 0.95f / d) * (strong ? 1.4f : 0.9f); if (a / cone > best) continue;
        if (!world.level.world.Clear(eye, t, C_SHOT)) continue; best = a / cone; off = a; yaw = dy; pitch = dp; dist = d; found = true;
    }
    if (!found) return; world.onTarget = off < std::max(0.012f, 0.34f / dist); if (!cfg.aimAssist) return;
    float near = Sat(1.3f - best), slow = strong ? 0.45f : 0.25f; in.look.x *= 1 - slow * near; in.look.y *= 1 - slow * near;
    bool moving = Vector2Length(in.move) > 0.1f || Vector2Length(in.look) > 0.0004f; if (!(in.fire || in.aim) || off < 0.003f || (!strong && !in.fire && !moving)) return;
    float rate = snapT > 0 && in.aim ? 16.0f : in.aim ? (strong ? 5.0f : 2.0f) : (strong ? 3.0f : 1.2f), pull = (1 - expf(-dt * rate)) * near; in.look.x += yaw * pull; in.look.y -= pitch * pull;
}
// T opens the powers and slows time. A click or a number key uses one, or buys and uses it when none is left.
void Game::UpdatePowers(Input& in) {
    bool key = IsKeyPressed(KEY_T); if (world.player.dead) powerOn = false;
    if (powerOn) {
        int pick = -1; for (int i = 0; i < PW_COUNT; i++) if (IsKeyPressed(KEY_ONE + i) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), ui.PowerTile(i)))) pick = i;
        if (key || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) powerOn = false;
        else if (pick >= 0) {
            bool bought = world.powers[pick] == 0 && world.points >= kPowers[pick].cost; if (bought) { world.points -= kPowers[pick].cost; world.powers[pick]++; }
            if (world.powers[pick] == 0) audio.Play(SFX_DRY, 0.7f);
            else { if (!world.UsePower(pick) && bought) { world.points += kPowers[pick].cost; world.powers[pick]--; } powerOn = false; }
        }
        if (!powerOn) fireLock = true; in = {};
    } else if (key && !wheelOn && !world.player.dead) { powerOn = true; audio.Play(SFX_WHEEL, 0.5f, 0.8f); in = {}; }
    if (powerT > 0) in.look = {}; // the cursor moved, not the head
}
// Keeps the game at 60 pictures per second, or at the limit the player has set. When the graphics card needs longer than that allows, the 3D picture gets a little
// smaller (the interface stays sharp); when there is room again it grows back. Expensive effects are given up last.
void Game::PaceReset() { slowSum = 0; slowN = easy = 0; if (offscreen) return; if (!cfg.dynamic) { renderer.adapt = 1; renderer.save = 0; } }
void Game::KeepPace() {
    if (offscreen || !cfg.dynamic) return; if (state != State::Play || stateT < 1 || wheelOn || powerOn) { slowSum = 0; slowN = 0; return; }
    double ms = renderer.GpuTime(); if (ms <= 0 || ms > 150) return; slowSum += ms; if (++slowN < 40) return; double avg = slowSum / slowN; slowSum = 0; slowN = 0;
    const double limit = 14.2 * 60 / (cfg.fpsLimit > 0 ? cfg.fpsLimit : 60); auto apply = [&] { ApplySettings(); easy = 0; };
    if (avg > limit) { if (renderer.adapt > 0.62f) { renderer.adapt = std::max(0.6f, renderer.adapt * (avg > limit * 1.5 ? 0.78f : 0.9f)); apply(); } else if (renderer.save < 2) { renderer.save++; apply(); } return; }
    if (avg < limit * 0.68 && (renderer.adapt < 1 || renderer.save > 0)) { if (++easy >= 5) { if (renderer.save > 0) renderer.save--; else renderer.adapt = std::min(1.0f, renderer.adapt / 0.9f); apply(); } } else easy = 0;
}
// The first start picks a preset for the graphics card; the player can change it.
int Game::GuessQuality() {
    std::string gpu = Renderer::GpuName(); auto has = [&](const char* s) { return gpu.find(s) != std::string::npos; };
    int q = has("RTX") || has("RX 6") || has("RX 7") || has("RX 9") || has("Arc") ? 3 : has("GTX") || has("RX ") ? 2 : has("NVIDIA") || has("GeForce") || has("Radeon") ? 1 : has("Intel") ? 0 : 1;
    TraceLog(LOG_INFO, "RENDER: %s, starting preset %d", gpu.c_str(), q); return q;
}
// Hold Q: time slows, the mouse picks a category, the wheel a variant, and letting go equips it.
void Game::UpdateWheel(Input& in, float dt) {
    auto& a = world.player.arms; bool hold = (IsKeyDown(KEY_Q) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) && !world.player.dead;
    if (hold && !wheelOn) { wheelOn = true; wheelAim = {}; wheelCat = Def(a.want).cat; wheelPick = a.slot[a.want].owned ? a.want : -1; audio.Play(SFX_WHEEL, 0.5f, 0.8f); }
    if (wheelOn && hold) {
        Vector2 d = GetMouseDelta(); wheelAim.x += d.x / 160; wheelAim.y += d.y / 160; float l = sqrtf(wheelAim.x * wheelAim.x + wheelAim.y * wheelAim.y); if (l > 1) { wheelAim.x /= l; wheelAim.y /= l; }
        if (l > 0.35f) { int c = ((int)floorf((atan2f(wheelAim.x, -wheelAim.y) * RAD2DEG + 382.5f) / 45)) % CAT_COUNT; if (c != wheelCat) { wheelCat = c; wheelPick = a.InCategory(c, false); audio.Play(SFX_WHEEL, 0.5f, wheelPick < 0 ? 0.7f : 1); } }
        if (in.wheel && wheelPick >= 0) { int first = -1, next = -1; bool past = false; for (int n = 0; n < W_COUNT; n++) { int i = in.wheel > 0 ? n : W_COUNT - 1 - n; if (Def(i).cat != wheelCat || !a.slot[i].owned) continue; if (first < 0) first = i; if (past && next < 0) next = i; if (i == wheelPick) past = true; } next = next < 0 ? first : next; if (next != wheelPick) { wheelPick = next; audio.Play(SFX_WHEEL, 0.5f, 1.2f); } }
        in.look = {}; in.wheel = 0; in.fire = in.firePressed = false;
    } else if (wheelOn) { wheelOn = false; if (wheelPick >= 0 && !world.player.dead) in.weapon = wheelPick; }
    wheelT = Approach(wheelT, wheelOn ? 1.0f : 0.0f, dt * 7);
}
void Game::UpdatePlay(float dt) {
    Input in = ReadInput(dt); if (stateT < 0.15f) { in.look = {}; in.firePressed = in.usePressed = in.jump = false; }
    UpdatePowers(in); if (!powerOn) UpdateWheel(in, dt); powerT = Approach(powerT, powerOn ? 1.0f : 0.0f, dt * 7); int focus = world.focus; world.Update(in, dt * Mix(1, 0.18f, Smooth(std::max(wheelT, powerT))), cfg.sensitivity);
    if (in.usePressed && focus >= 0 && world.focus == focus && world.level.items[focus].kind == ItemKind::Note && !world.player.dead) { reading = focus; Go(State::Reading); return; }
    if (!world.mission.names.empty() && (nameItem != world.mission.names.back() || nameT < 0) && world.mission.names.size() > (size_t)newNames) { newNames = (int)world.mission.names.size(); nameItem = world.mission.names.back(); nameT = 0; }
    if (nameT >= 0 && (nameT += dt) > 7) nameT = 7;
    if (world.mission.checkpointReached && world.player.body.grounded && !world.player.dead) { world.mission.checkpointReached = false; world.player.ward = 1; SaveCheckpoint("Checkpoint reached"); }
    if (world.player.dead) { if (world.player.deadTime > 1.6f && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))) { newNames = (int)checkpoint.names.size(); Retry(); } }
    else if (world.mission.complete && !world.mission.Line()) { FinishMission(); shots = world.level.index == 8 ? EndingShots(world.mission.choice) : world.level.outro; if (shots.empty()) Go(State::Debrief); else Go(world.level.index == 8 ? State::Ending : State::Outro); return; }
    if (IsKeyPressed(KEY_F5) && !world.player.dead && world.combatHeat < 0.4f && world.player.body.grounded) SaveCheckpoint("Game saved");
    if (powerOn && IsKeyPressed(KEY_ESCAPE)) { powerOn = false; fireLock = true; } else if (IsKeyPressed(KEY_ESCAPE) || (!IsWindowFocused() && !offscreen && opt.uiDir.empty())) { if (!world.player.dead) Go(State::Paused); }
}

// ------------------------------------------------------------------ frame
void Game::DrawWorld(bool first, float dt) {
    const Player& p = world.player; const int lv = renderer.Quality().level; fx.amount = lv == 0 ? 0.6f : lv == 3 ? 1.5f : 1.0f; renderer.Begin(world.camera.cam, world.level.env, clock); world.Submit(renderer, first && !p.dead, dt);
    Torch t; if (p.torch && first && !p.dead) { t.on = 1; Vector3 f = Norm(world.camera.cam.target - world.camera.cam.position); t.dir = f; t.pos = world.camera.cam.position + V3(0, -0.18f, 0) + V3(-f.z, 0, f.x) * -0.15f; }
    PostFx fxp; if (first) { fxp.damage = p.hurtFlash; fxp.lowHealth = p.dead ? 1 : Sat((0.35f - p.hp / p.MaxHp()) * 3); fxp.chroma = Sat(p.hurtFlash + world.camera.trauma * 0.6f); }
    renderer.Render(fx, t, fxp, 58, offscreen ? target.id : 0);
}
void Game::RenderOffscreen(bool first, bool hud) {
    DrawWorld(first, 1 / 60.0f); if (hud) ui.PrepareMap(world); BeginTextureMode(target); ui.Begin(cfg.width, cfg.height, false, 1 / 60.0f); if (hud) ui.Hud(world, cfg, 0); EndTextureMode(); rlDrawRenderBatchActive();
}
void Game::Screenshot(const std::string& n) { Image i = LoadImageFromTexture(target.texture); ImageFlipVertical(&i); ImageFormat(&i, PIXELFORMAT_UNCOMPRESSED_R8G8B8); ExportImage(i, n.c_str()); UnloadImage(i); }

void Game::DrawUi(float dt) {
    ui.Begin(GetScreenWidth(), GetScreenHeight(), wantCursor, dt); int pick = 0;
    switch (state) {
    case State::Menu: switch (ui.MainMenu(profile, audio)) {
        case UiAction::NewGame: Go(profile.unlocked ? State::Confirm : State::Difficulty); break; case UiAction::OpenShop: shopBack = State::Menu; Go(State::Shop); break;
        case UiAction::Continue: { bool cp = profile.snap.valid; newNames = cp ? (int)profile.snap.names.size() : 0; int m = cp ? profile.snap.mission : profile.unlocked; if (cp) LoadMission(m, &profile.snap, false); else LoadMission(m, nullptr, true); break; }
        case UiAction::OpenMissions: Go(State::Missions); break; case UiAction::OpenSettings: settingsBack = State::Menu; Go(State::Settings); break; case UiAction::OpenCredits: Go(State::Credits); break; case UiAction::Exit: quit = true; break; default: break; } break;
    case State::Confirm: { bool yes; if (ui.Confirm(audio, "Starting a new game erases your current progress.", yes)) { Go(yes ? State::Difficulty : State::Menu); } break; }
    case State::Difficulty: { int d = stateT < 0.05f ? -1 : ui.ChooseDifficulty(audio, cfg.difficulty); if (d == -2) Go(State::Menu); else if (d >= 0) { cfg.difficulty = d; ApplySettings(); SaveSystem::Save(cfg); profile = {}; profile.unlocked = 1; newNames = 0; LoadMission(1, nullptr, true); } break; }
    case State::Shop: { // during a mission it trades with the running attempt, otherwise with the saved profile
        bool live = shopBack == State::Paused; auto r = ui.Shop(audio, live ? world.points : profile.credits, live ? world.powers : profile.powers); if (r == UiAction::Upgrade && !live) SaveSystem::Save(profile); if (r == UiAction::Back) Go(shopBack); break; }
    case State::Missions: { auto r = ui.MissionSelect(profile, audio, pick); if (r == UiAction::Back) Go(State::Menu); else if (r == UiAction::StartMission) { newNames = 0; LoadMission(pick, nullptr, true); } break; }
    case State::Settings: { int q0 = cfg.quality; bool dyn = cfg.dynamic; auto r = ui.SettingsMenu(cfg, audio, settingsBack == State::Paused); if (cfg.quality != q0 || cfg.dynamic != dyn) PaceReset(); if (r == UiAction::DisplayChanged) ApplyDisplay(); if (r == UiAction::DisplayChanged || r == UiAction::SettingsChanged) { ApplySettings(); SaveSystem::Save(cfg); } if (r == UiAction::Back) Go(settingsBack); break; }
    case State::Credits: if (ui.Credits(audio, stateT) == UiAction::Back) Go(State::Menu); break;
    case State::Intro: case State::Outro: case State::Ending: {
        float t = stateT, total = CameraController::Length(shots); const char* txt = ""; float a = 0, acc = 0; for (auto& s : shots) { if (t < acc + s.time) { txt = s.text.c_str(); float u = t - acc; a = Smooth(u * 1.6f) * Smooth((s.time - u) * 1.8f); break; } acc += s.time; }
        float cut = 0; acc = 0; for (auto& s : shots) { acc += s.time; cut = std::max(cut, 1 - fabsf(t - acc) / 0.35f); } ui.Fade(Sat(cut)); ui.Cinematic(txt, a, Smooth(t * 1.5f), true);
        if (state == State::Intro) ui.TitleCard(TextFormat("Mission %d", world.level.index), world.level.title.c_str(), Smooth(t * 1.2f) * Smooth((4.2f - t) * 1.2f));
        if (t > total || (t > 0.4f && IsKeyPressed(KEY_SPACE))) { if (state == State::Intro) BeginPlay(nullptr); else if (state == State::Outro) Go(State::Debrief); else { LoadMenu(); Go(State::Credits); } } break; }
    case State::Play: ui.PrepareMap(world); ui.Hud(world, cfg, std::max(wheelT, powerT)); ui.Wheel(world, wheelT, wheelCat, wheelPick, wheelAim); ui.Powers(world, powerT); if (nameT >= 0 && nameT < 7 && nameItem < (int)world.level.items.size() && nameItem >= 0) ui.NameToast(world.level.items[nameItem], nameT); if (toastT > 0) ui.Toast(toast.c_str(), Sat(toastT)); if (world.player.dead) ui.Death(world.player.deadTime, world.mission.failed ? "You ran out of time." : "Nobody will read your name."); break;
    case State::Reading: ui.Note(world.level.items[reading]); if (stateT > 0.1f && (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE))) Go(State::Play); break;
    case State::Paused: { bool can = world.combatHeat < 0.4f && world.player.body.grounded; switch (stateT < 0.05f ? UiAction::None : ui.Pause(audio, can, saveNoteT > 0 ? saveNote.c_str() : "", cfg.difficulty, world.points)) {
        case UiAction::OpenShop: shopBack = State::Paused; Go(State::Shop); break; case UiAction::Difficulty: cfg.difficulty = (cfg.difficulty + 1) % 4; ApplySettings(); SaveSystem::Save(cfg); break;
        case UiAction::Resume: Go(State::Play); break; case UiAction::Restart: newNames = (int)checkpoint.names.size(); BeginPlay(&checkpoint); break; case UiAction::SaveGame: SaveCheckpoint("Game saved"); saveNote = toast; saveNoteT = 3; break; case UiAction::OpenSettings: settingsBack = State::Paused; Go(State::Settings); break; case UiAction::MainMenu: LoadMenu(); break; default: break; } break; }
    case State::Debrief: { int up = 0; auto r = ui.Debrief(profile, audio, world, world.level.index, (int)world.mission.names.size(), totalNames, up); if (r == UiAction::Upgrade && profile.points > 0) { profile.points--; profile.upgrades[up]++; SaveSystem::Save(profile); } if (r == UiAction::OpenShop) { shopBack = State::Debrief; Go(State::Shop); break; } if (r == UiAction::NextMission) { newNames = 0; int m = world.level.index; if (m < 8) LoadMission(m + 1, nullptr, true); else LoadMenu(); } break; }
    }
    if (fade > 0) ui.Fade(Smooth(fade));
}
void Game::Frame(float dt) {
    clock += dt; stateT += dt; fade = std::max(0.0f, fade - dt * 1.1f); toastT -= dt; saveNoteT -= dt; world.camera.baseFov = cfg.fov;
    if (opt.uiDir.empty()) { // menus need no more than 60 pictures per second: less heat, so more speed left for the game
        bool still = state == State::Menu || state == State::Paused || state == State::Settings || state == State::Shop || state == State::Missions || state == State::Difficulty || state == State::Credits; int want = still ? 60 : cfg.fpsLimit;
        if (want != fpsNow) { fpsNow = want; SetTargetFPS(want); }
    }
    KeepPace(); if (IsWindowResized()) renderer.Resize(GetScreenWidth(), GetScreenHeight(), cfg.quality);
    if (IsKeyPressed(KEY_F11)) { cfg.fullscreen = !cfg.fullscreen; ApplyDisplay(); ApplySettings(); SaveSystem::Save(cfg); }
    Cursor(!(state == State::Play || state == State::Intro || state == State::Outro || state == State::Ending || state == State::Reading) || (state == State::Play && powerOn));
    bool first = false, paused = false; auto idle = [&] { world.time += dt; fx.Update(dt, &world.level.world); fx.UpdateWeather(world.camera.cam, dt, &world.level.world); world.enemies.Animate(world, dt); audio.SetListener(world.camera.cam.position, world.camera.cam.target - world.camera.cam.position); };
    switch (state) {
    case State::Play: UpdatePlay(dt); first = state == State::Play || state == State::Paused || state == State::Reading; break;
    case State::Paused: case State::Reading: first = true; paused = true; break;
    case State::Settings: case State::Shop: case State::Difficulty:
        if ((state == State::Settings && settingsBack == State::Paused) || (state == State::Shop && shopBack == State::Paused)) { first = true; paused = true; break; }
        if (state == State::Shop && shopBack == State::Debrief) { world.camera.Cinematic(shots.empty() ? world.level.intro : shots, 2); idle(); break; }
        [[fallthrough]];
    case State::Menu: case State::Missions: case State::Credits: case State::Confirm: { static float a = 0; a += dt; Shot s{V3(5.2f, 3.0f, 24), V3(3.4f, 4.2f, -6), V3(-1, 7.0f, -40), V3(-2, 9.0f, -60), 60, ""}; world.camera.Cinematic({s}, 30 - 30 * cosf(a * 0.05f)); idle(); break; }
    case State::Intro: case State::Outro: case State::Ending: world.camera.Cinematic(shots, stateT); idle(); break;
    case State::Debrief: world.camera.Cinematic(shots.empty() ? world.level.intro : shots, 2 + stateT * 0.2f); idle(); break;
    }
    audio.Update(dt, state == State::Play ? world.combatHeat : 0, paused);
    DrawWorld(first, dt); BeginDrawing(); DrawUi(dt); EndDrawing();
}
static void GiveAll(Profile& p, int m);
int Game::Run() {
    bool test = opt.testMission || opt.bench || opt.tour || opt.validate || opt.weapons; if (!Boot(test)) return 1; int r = 0;
    if (opt.validate) { for (int m = 1; m <= 8; m++) { LevelManager::Load(world.level, m, renderer, audio); int b = LevelManager::Validate(world.level); printf("mission %d: colliders %d, lights %d, nav %d, enemies %d, items %d, problems %d\n", m, (int)world.level.world.boxes.size(), (int)world.level.lights.size(), world.level.nav.WalkableCount(), (int)world.level.spawns.size(), (int)world.level.items.size(), b); r += b; } }
    else if (opt.weapons) r = RunWeapons(); else if (opt.tour) r = RunTour(); else if (opt.bench) r = RunBench(); else if (opt.testMission) r = RunTest();
    else if (!opt.uiDir.empty()) r = RunUi();
    else { if (opt.mission) { profile.unlocked = std::max(profile.unlocked, opt.mission); bool armed = false; for (auto& s : profile.slot) armed |= s.owned; if (!armed && opt.mission > 1) GiveAll(profile, opt.mission); LoadMission(opt.mission, nullptr, true); } else LoadMenu(); while (!quit && !WindowShouldClose()) Frame(std::min(GetFrameTime(), 0.1f)); if (state == State::Play && !world.player.dead && world.combatHeat < 0.4f && world.player.body.grounded) SaveCheckpoint("Game saved"); }
    Shutdown(); return r ? 2 : 0;
}

// ------------------------------------------------------------------ test modes
static void GiveAll(Profile& p, int m) { static const int from[W_COUNT] = {2, 7, 2, 4, 6, 3, 5, 2, 3, 5, 4, 4, 6, 8, 3, 7}; for (int i = 0; i < W_COUNT; i++) if (m >= from[i]) p.slot[i] = {true, Def(i).mag, Def(i).reserve}; p.weapon = m >= 4 ? W_RIFLE : m >= 2 ? W_SMG : W_PISTOL; }
int Game::RunTest() {
    int m = opt.testMission; GiveAll(profile, m); world.difficulty = opt.difficulty; LoadMission(m, nullptr, false); world.player.god = !opt.mortal; int deaths = 0; std::map<int, int> where; const float dt = 1 / 60.0f; float next = 1; int shot = 0, last = -1, restored = -1, bad = 0;
    while (world.time < opt.maxTime && !world.mission.complete) {
        Input in = bot.Think(world, dt); world.Update(in, dt, 1);
        if (opt.mortal) { // dies and returns like a player would
            if (world.mission.checkpointReached) { world.mission.checkpointReached = false; world.player.ward = 1; checkpoint = world.mission.Capture(world); }
            if (world.player.dead && world.player.deadTime > 1.6f) { deaths++; where[world.mission.objective]++; float t = world.time; Retry(); world.time = t; if (deaths > 60) break; }
        }
        for (auto& s : world.player.arms.slot) if (s.owned) s.reserve = std::max(s.reserve, 60); // the bot tests progress, not thrift
        if (world.mission.objective != last) { last = world.mission.objective; auto* o = world.mission.Current(world); printf("  %6.1fs  objective %d: %s  (enemies alive %d, bot stuck %d)\n", world.time, last, o ? o->text.c_str() : "done", world.enemies.Alive(-1), bot.stuckCount); fflush(stdout);
            // Round-trip every checkpoint through the save format, as Continue would.
            if (opt.restore && last > 0 && last != restored && o) { restored = last; float t = world.time; Snapshot a = world.mission.Capture(world); BeginPlay(&a); world.time = t; world.player.god = true; Snapshot b = world.mission.Capture(world); if (a.objective != b.objective || Dist(a.pos, b.pos) > 0.5f || a.dead != b.dead || a.used != b.used) { printf("  RESTORE MISMATCH at objective %d\n", last); bad++; } } }
        if (opt.shotEvery > 0 && world.time >= next) { next += opt.shotEvery; clock = world.time; for (int i = 0; i < 16; i++) RenderOffscreen(true, true); Screenshot(opt.shots + TextFormat("/m%d_%03d.png", m, shot++)); }
    }
    if (opt.mortal) { printf("mission %d, difficulty %d: %d deaths", m, world.difficulty, deaths); for (auto [o, n] : where) printf("  [objective %d: %d]", o, n); printf("\n"); }
    if (!world.mission.complete) { printf("  player at %.1f %.1f %.1f\n", world.player.body.pos.x, world.player.body.pos.y, world.player.body.pos.z); printf("  health %.0f, ammunition:", world.player.hp); for (int i = 0; i < W_COUNT; i++) if (world.player.arms.slot[i].owned) printf(" %s %d+%d", Def(i).name, world.player.arms.slot[i].mag, world.player.arms.slot[i].reserve); printf("\n"); for (auto& e : world.enemies.pool) if (e.active && !e.dead) printf("  alive: type %d group %d state %d at %.1f %.1f %.1f, path %d\n", (int)e.type, e.group, (int)e.state, e.body.pos.x, e.body.pos.y, e.body.pos.z, (int)e.path.size()); }
    printf("mission %d: %s in %.0f s, kills %d, accuracy %d%%, bot stuck %d\n", m, world.mission.complete ? "COMPLETED" : "FAILED", world.time, world.kills, world.shotsFired ? world.shotsHit * 100 / world.shotsFired : 0, bot.stuckCount);
    return (world.mission.complete ? 0 : 1) + bad;
}
int Game::RunTour() { // a still from every cinematic shot
    if (opt.mission == 9) { // character line-up on the Fort Calder road
        LoadMission(5, nullptr, false); world.enemies.Clear(); const EnemyType t[] = {EnemyType::Infantry, EnemyType::Leader, EnemyType::Heavy, EnemyType::Sniper, EnemyType::Elite, EnemyType::BossEke, EnemyType::BossLorne, EnemyType::BossRoe}; const Faction f[] = {Faction::Provost, Faction::Ashcoat, Faction::Choir};
        for (int page = 0; page < 6; page++) {
            world.enemies.Clear(); std::vector<EnemySpawn> s;
            if (page < 3) for (int i = 0; i < 5; i++) s.push_back({t[i], f[page], V3(-3.2f + i * 1.6f, 0, 58), PI, 70}); else if (page == 3) for (int i = 5; i < 8; i++) s.push_back({t[i], i == 6 ? Faction::Choir : Faction::Provost, V3(-2.4f + (i - 5) * 2.4f, 0, 58), PI, 70});
            for (auto& q : s) world.enemies.Spawn(q, -1);
            if (page == 5) for (int i = 2; i < 5; i++) world.enemies.Spawn({t[i], f[i - 2], V3(-1.6f + (i - 2) * 1.6f, 0, 59), 0, 70}, -1); // from behind
            if (page == 4) for (int i = 0; i < 2; i++) { Interactable p{ItemKind::Person, V3(-0.8f + i * 1.6f, 0, 59)}; p.yaw = PI; p.person = (int)(i ? Speaker::Ilke : Speaker::Dov); world.level.items.push_back(p); world.people.push_back({}); world.peopleBones.push_back({}); }
            world.camera.Cinematic({{V3(0.6f, 1.5f, 63.5f), V3(0.6f, 1.5f, 63.5f), V3(0, 1.0f, 58), V3(0, 1.0f, 58), 4, ""}}, 1);
            for (int i = 0; i < 20; i++) world.enemies.Animate(world, 0.05f);
            for (int i = 0; i < 24; i++) RenderOffscreen(false, false);
            Screenshot(opt.shots + TextFormat("/lineup_%d.png", page));
        }
        return 0;
    }
    for (int m = opt.mission ? opt.mission : 1; m <= (opt.mission ? opt.mission : 8); m++) { LoadMission(m, nullptr, false); int n = 0; for (auto* l : {&world.level.intro, &world.level.outro}) for (auto& s : *l) { world.camera.Cinematic({s}, s.time * 0.5f); for (int i = 0; i < 40; i++) { world.time += 0.05f; fx.Update(0.05f, &world.level.world); fx.UpdateWeather(world.camera.cam, 0.05f, &world.level.world); world.enemies.Animate(world, 0.05f); } clock = world.time; for (int i = 0; i < 24; i++) RenderOffscreen(false, false); Screenshot(opt.shots + TextFormat("/tour%d_%d.png", m, n++)); } }
    return 0;
}
int Game::RunBench() {
    for (int m = opt.mission ? opt.mission : 1; m <= (opt.mission ? opt.mission : 8); m++) { GiveAll(profile, m); LoadMission(m, nullptr, false); world.player.god = true; double sim = 0, tot = 0; int n = 0; std::vector<double> ft;
        for (int f = 0; f < (opt.frames ? opt.frames : 900); f++) { double t0 = GetTime(); world.Update(bot.Think(world, 1 / 60.0f), 1 / 60.0f, 1); double t1 = GetTime(); RenderOffscreen(true, true); rlEnableFramebuffer(target.id); GpuFinish(); rlDisableFramebuffer(); double t2 = GetTime(); if (f > 30) { sim += t1 - t0; tot += t2 - t0; n++; ft.push_back(t2 - t0); } if (world.mission.complete) break; }
        std::sort(ft.begin(), ft.end()); printf("mission %d: avg %.2f ms (%.0f fps), 99th %.2f ms, simulation %.2f ms, drawn %d, culled %d, shadow draws %d, lights %d\n", m, tot / n * 1000, n / tot, ft[ft.size() * 99 / 100] * 1000, sim / n * 1000, renderer.stats.drawn, renderer.stats.culled, renderer.stats.shadow, renderer.stats.lights); }
    return 0;
}
