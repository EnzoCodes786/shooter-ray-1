// UiTest.cpp - drives the real frame loop with injected key events: menus, saving, death, endings.
// Run with: Carillon.exe --uitest FOLDER   (saves and screenshots go to FOLDER, never to your own saves)
#include "Game.h"
#include <fstream>

int Game::RunUi() {
    int bad = 0; const float dt = 1 / 60.0f; const int KEY_UP_EVENT = 1, KEY_DOWN_EVENT = 2;
    auto check = [&](const char* what, bool ok) { printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); fflush(stdout); if (!ok) bad++; };
    auto frames = [&](int n) { for (int i = 0; i < n && !quit; i++) Frame(dt); };
    auto send = [&](int type, int key) { AutomationEvent e{}; e.type = (unsigned)type; e.params[0] = key; PlayAutomationEvent(e); };
    auto tap = [&](int key, int times = 1) { while (times-- > 0) { send(KEY_DOWN_EVENT, key); frames(2); send(KEY_UP_EVENT, key); frames(2); } };
    auto shot = [&](std::string n) { frames(1); DrawWorld(state == State::Play || state == State::Paused || state == State::Reading, 0); BeginDrawing(); DrawUi(0); rlDrawRenderBatchActive(); Image i{rlReadScreenPixels(GetScreenWidth(), GetScreenHeight()), GetScreenWidth(), GetScreenHeight(), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8}; EndDrawing(); ExportImage(i, (opt.uiDir + "/ui_" + n + ".png").c_str()); UnloadImage(i); };
    auto skipFade = [&] { frames(70); };

    printf("menus\n"); LoadMenu(); skipFade(); check("starts at the main menu", state == State::Menu && !profile.unlocked); shot("menu");
    tap(KEY_DOWN); tap(KEY_ENTER); check("Continue is refused without a save", state == State::Menu);
    tap(KEY_DOWN, 4); tap(KEY_ENTER); check("Credits open", state == State::Credits); shot("credits"); tap(KEY_ESCAPE);
    tap(KEY_DOWN, 4); tap(KEY_ENTER); check("Settings open", state == State::Settings);
    int q0 = cfg.quality; float s0 = cfg.sensitivity; tap(KEY_DOWN, 3); tap(KEY_LEFT); tap(KEY_DOWN, 5); tap(KEY_RIGHT, 3); shot("settings");
    { Settings r; SaveSystem::Load(r); check("settings changed and written to disk", cfg.quality != q0 && fabsf(cfg.sensitivity - s0 - 0.3f) < 0.01f && r.quality == cfg.quality && fabsf(r.sensitivity - cfg.sensitivity) < 0.01f); }
    tap(KEY_UP, 5); tap(KEY_RIGHT); tap(KEY_ESCAPE); check("Settings close", state == State::Menu && cfg.quality == q0);

    printf("play\n"); tap(KEY_ENTER); check("New Game asks for the difficulty", state == State::Difficulty); frames(5); shot("difficulty"); tap(KEY_DOWN); tap(KEY_ENTER); check("and keeps the choice", cfg.difficulty == 2 && world.difficulty == 2); cfg.difficulty = 1; ApplySettings(); check("New Game shows the introduction", state == State::Intro && world.level.index == 1); frames(90); shot("intro");
    tap(KEY_SPACE); check("Space skips to play", state == State::Play); skipFade(); check("the mission starts unarmed", !world.player.arms.slot[W_PISTOL].owned); shot("play_unarmed");
    Vector3 p0 = world.player.body.pos; send(KEY_DOWN_EVENT, KEY_W); frames(60); float walk = Dist(p0, world.player.body.pos); p0 = world.player.body.pos; send(KEY_DOWN_EVENT, KEY_LEFT_SHIFT); frames(60); float run = Dist(p0, world.player.body.pos); send(KEY_UP_EVENT, KEY_W); send(KEY_UP_EVENT, KEY_LEFT_SHIFT); frames(20);
    printf("        walked %.1f m, sprinted %.1f m in one second\n", walk, run); check("walk and sprint", walk > 2 && run > walk * 1.2f);
    float y0 = world.player.body.pos.y, top = y0; send(KEY_DOWN_EVENT, KEY_SPACE); for (int i = 0; i < 60; i++) { frames(1); top = std::max(top, world.player.body.pos.y); } send(KEY_UP_EVENT, KEY_SPACE); check("jump rises and lands", top > y0 + 0.5f && fabsf(world.player.body.pos.y - y0) < 0.1f);
    send(KEY_DOWN_EVENT, KEY_C); frames(40); float low = world.player.Eye().y; send(KEY_UP_EVENT, KEY_C); frames(40); check("crouch lowers the view", low < world.player.Eye().y - 0.3f);
    bool torch = world.player.torch; tap(KEY_F); check("torch toggles", world.player.torch != torch);
    for (auto& i : world.level.items) if (i.kind == ItemKind::Weapon && i.tag == 1) { world.player.body.pos = i.pos + V3(0, 0.05f, 1.1f); world.player.yaw = 0; world.player.pitch = -0.95f; } frames(5); tap(KEY_E); frames(30); check("E picks up the pistol and advances the objective", world.player.arms.slot[W_PISTOL].owned && world.mission.objective == 1); world.player.pitch = 0; frames(60); shot("play_pistol");
    check("a checkpoint was written", profile.snap.valid && profile.snap.objective == 1);
    int mag = world.player.arms.slot[W_PISTOL].mag; AutomationEvent mb{}; mb.type = 6; mb.params[0] = 0; PlayAutomationEvent(mb); frames(2); mb.type = 5; PlayAutomationEvent(mb); frames(2); check("the pistol fires", world.player.arms.slot[W_PISTOL].mag == mag - 1); tap(KEY_R); frames(150); check("reload fills the magazine", world.player.arms.slot[W_PISTOL].mag >= mag);
    { auto& pistol = world.player.arms.slot[W_PISTOL]; pistol.reserve = 60; int full = pistol.mag; AutomationEvent b{}; b.type = 6; b.params[0] = 0; PlayAutomationEvent(b); frames(60); int fired = full - pistol.mag; check("holding the button keeps a single-shot weapon firing", fired >= 3); int low = 99; bool refilled = false; for (int i = 0; i < 900 && !refilled; i++) { frames(1); low = std::min(low, pistol.mag); refilled = low == 0 && pistol.mag > 1; } b.type = 5; PlayAutomationEvent(b); frames(2); printf("        %d shots in the first second\n", fired); check("an empty magazine reloads by itself", refilled); frames(120); }

    printf("points, powers and dropped weapons\n"); {
        world.player.god = true; Enemy* foe = nullptr; for (auto& o : world.enemies.pool) if (o.active && !o.dead && !o.Boss()) foe = &o; int pts = world.points, lying = 0; if (foe) world.enemies.Damage(world, *foe, 9999, 1, {0, 0, -1}, foe->pose.neck, false);
        check("a kill earns points", foe && foe->dead && world.points > pts); for (auto& i : world.level.items) lying += i.dropped && !i.used; check("and the enemy drops the weapon", lying == 1); frames(150); bool rest = true; for (auto& i : world.level.items) if (i.dropped) rest &= !i.falling; check("which comes to rest on the ground", rest);
        world.points = 500; for (int& n : world.powers) n = 0; tap(KEY_T); frames(12); check("T opens the powers and frees the mouse", powerOn && wantCursor); float t1 = world.time; frames(60); check("time slows meanwhile", world.time - t1 < 0.3f); shot("powers");
        tap(KEY_ONE); check("1 buys and starts the drone", !powerOn && world.drone.life > 25 && world.points == 500 - kPowers[PW_DRONE].cost); frames(60); shot("drone"); tap(KEY_T); tap(KEY_FIVE); check("5 shows every enemy", world.scanT > 0); frames(30); shot("recon"); world.points = 0; tap(KEY_T); tap(KEY_THREE); check("without points nothing happens", world.shieldT <= 0 && powerOn); tap(KEY_ESCAPE); check("Escape closes the powers, not the game", !powerOn && state == State::Play);
        world.powers[PW_SHIELD] = 1; tap(KEY_T); tap(KEY_THREE); world.player.god = false; float hp0 = world.player.hp + world.player.armor; world.player.Hurt(20, world.player.body.pos + V3(0, 0, 3), world.audio); float lost = hp0 - world.player.hp - world.player.armor; check("the shield takes most of the damage", world.shieldT > 0 && lost < 6); world.player.hp = world.player.MaxHp(); world.scanT = world.shieldT = world.drone.life = 0; frames(20);
        world.points = 200; Commit(); tap(KEY_ESCAPE); tap(KEY_DOWN, 3); tap(KEY_ENTER); check("the shop opens from the pause menu", state == State::Shop); int own = world.powers[PW_DRONE]; tap(KEY_ENTER); check("and sells a drone", world.powers[PW_DRONE] == own + 1 && world.points == 200 - kPowers[PW_DRONE].cost); shot("shop"); tap(KEY_ESCAPE); tap(KEY_ESCAPE); check("back to play", state == State::Play); SaveCheckpoint("test"); Profile r; check("points and powers are saved", SaveSystem::Load(r) && r.credits == world.points && r.powers[PW_DRONE] == own + 1); frames(30);
    }

    printf("weapon wheel and minimap\n"); {
        auto& arms = world.player.arms; world.player.god = true; bool had[W_COUNT]; for (int i = 0; i < W_COUNT; i++) { had[i] = arms.slot[i].owned; arms.Give(i, false); }
        auto mouse = [&](float dx, float dy) { AutomationEvent e{}; e.type = 7; Vector2 m = GetMousePosition(); e.params[0] = (int)(m.x + dx); e.params[1] = (int)(m.y + dy); PlayAutomationEvent(e); };
        auto scroll = [&](int n) { AutomationEvent e{}; e.type = 8; e.params[0] = 0; e.params[1] = n; PlayAutomationEvent(e); };
        send(KEY_DOWN_EVENT, KEY_Q); frames(12); check("holding Q opens the wheel", wheelOn && wheelT > 0.9f); float t1 = world.time; frames(60); check("time slows while it is open", world.time - t1 < 0.3f); shot("wheel_open");
        int seen = 0; for (int c = 0; c < CAT_COUNT; c++) { float a = c * PI / 4; wheelAim = {}; mouse(sinf(a) * 200, -cosf(a) * 200); frames(1); if (wheelCat == c && wheelPick >= 0 && Def(wheelPick).cat == c) seen++; } check("the mouse reaches all eight categories", seen == CAT_COUNT);
        int pick0 = wheelPick; scroll(1); frames(2); check("the scroll wheel changes the variant", wheelPick != pick0 && Def(wheelPick).cat == Def(pick0).cat); shot("wheel_pick"); int want = wheelPick; send(KEY_UP_EVENT, KEY_Q); frames(90); check("releasing Q draws the chosen weapon", !wheelOn && arms.cur == want);
        int ok = 0; for (int c = 0; c < CAT_COUNT; c++) { tap(KEY_ONE + c); frames(4); int a = arms.want; tap(KEY_ONE + c); frames(4); int b = arms.want; if (Def(a).cat == c && Def(b).cat == c && a != b) ok++; } check("keys 1 to 8 choose a type and, again, its other weapon", ok == CAT_COUNT); frames(90);
        tap(KEY_X); frames(20); check("X inspects the weapon", world.player.inspectT > 0); shot("inspect"); frames(180);
        Enemy* e = nullptr; for (auto& o : world.enemies.pool) if (o.active && !o.dead && (!e || DistXZ(o.body.pos, world.player.body.pos) > DistXZ(e->body.pos, world.player.body.pos))) e = &o;
        if (e) { Vector3 at = e->body.pos; ui.PrepareMap(world); int base = ui.enemiesOnMap; bool far = DistXZ(at, world.player.body.pos) > 18; e->body.pos = world.player.body.pos + V3(0, 0, 17); ui.PrepareMap(world); int in = ui.enemiesOnMap; e->body.pos = world.player.body.pos + V3(0, 0, 19); ui.PrepareMap(world); int out = ui.enemiesOnMap; e->body.pos = at; check("the minimap shows an enemy at 17 m but not at 19 m", far && in == base + 1 && out == base); } else check("an enemy to test the minimap with", false);
        for (int i = 0; i < W_COUNT; i++) arms.slot[i].owned = had[i]; arms.Select(W_PISTOL); frames(90); world.player.god = false;
    }

    printf("pause\n"); tap(KEY_ESCAPE); check("Escape pauses", state == State::Paused); float t0 = world.time; frames(30); check("time stands still", world.time == t0); shot("pause");
    tap(KEY_DOWN, 5); tap(KEY_ENTER); check("Settings open from the pause menu", state == State::Settings); tap(KEY_ESCAPE); check("and return to it", state == State::Paused); tap(KEY_ESCAPE); check("Resume", state == State::Play);

    printf("death and saving\n"); world.player.Hurt(9999, world.player.body.pos, world.audio); frames(150); check("the player dies", world.player.dead && state == State::Play); shot("death"); tap(KEY_SPACE); check("and returns at the checkpoint", !world.player.dead && world.player.hp > 0 && world.mission.objective == 1);
    skipFade(); world.player.body.pos = world.player.body.pos + V3(1.5f, 0, 0); frames(30); Vector3 at = world.player.body.pos; tap(KEY_F5); check("F5 saves", profile.snap.valid && Dist(profile.snap.pos, at) < 0.3f);
    LoadMenu(); profile = {}; check("the save file loads", SaveSystem::Load(profile) && profile.snap.valid); skipFade(); shot("menu_continue"); tap(KEY_DOWN); tap(KEY_ENTER); check("Continue returns to the same place", state == State::Play && Dist(world.player.body.pos, at) < 0.5f && world.mission.objective == 1 && world.player.arms.slot[W_PISTOL].owned);
    skipFade(); tap(KEY_F5);
    { std::string f = Paths::Save("campaign.sav"); std::string text; { std::ifstream in(f, std::ios::binary); text.assign(std::istreambuf_iterator<char>(in), {}); } size_t k = text.find("unlocked="); text[k + 9] = '7'; { std::ofstream o(f, std::ios::binary); o << text; } Profile r; bool ok = SaveSystem::Load(r); check("a damaged save falls back to the backup", ok && r.unlocked == 1 && r.snap.valid); { std::ofstream o(f, std::ios::binary); o << text.substr(0, 40); } ok = SaveSystem::Load(r); check("a truncated save does too", ok && r.unlocked == 1); }

    printf("all missions\n"); world.player.god = true;
    for (int m = 1; m <= 8; m++) {
        if (m > 1) { check(TextFormat("mission %d introduction", m), state == State::Intro && world.level.index == m); frames(30); tap(KEY_SPACE); skipFade(); }
        check(TextFormat("mission %d plays", m), state == State::Play && world.level.index == m); shot(TextFormat("m%d", m));
        world.player.god = true; world.mission.ClearLines(); world.mission.choice = 0; world.mission.complete = true; frames(3);
        if (m < 8) { check("closing scene", state == State::Outro); frames(30); tap(KEY_SPACE); check("debrief", state == State::Debrief); int pts = profile.points, row = (m - 1) % UP_COUNT; tap(KEY_DOWN, row); tap(KEY_ENTER); check("an upgrade can be bought", profile.points == pts - 1); if (m == 1) { frames(20); shot("debrief"); } tap(KEY_UP, row + 1); tap(KEY_ENTER); }
        else { check("ending", state == State::Ending); frames(150); shot("ending"); tap(KEY_SPACE); check("credits after the ending", state == State::Credits); }
    }
    Profile r; check("the finished campaign is on disk", SaveSystem::Load(r) && r.completed == 255 && r.unlocked == 8 && r.ending == 1); tap(KEY_ESCAPE); tap(KEY_DOWN, 2); tap(KEY_ENTER); check("Mission Select opens", state == State::Missions); frames(60); shot("missions");
    tap(KEY_DOWN, 3); tap(KEY_ENTER); check("and starts the chosen mission", state == State::Intro && world.level.index == 4); frames(30); tap(KEY_SPACE); skipFade();
    for (int i = 0; i < (int)world.level.items.size(); i++) if (world.level.items[i].kind == ItemKind::Note) { reading = i; Go(State::Reading); break; } frames(20); shot("note"); tap(KEY_E); check("a note opens and closes", state == State::Play);
    LoadMission(8, nullptr, false); skipFade(); world.player.god = true; world.mission.choice = 1; world.mission.complete = true; frames(3); check("the other ending", state == State::Ending && profile.ending == 3); frames(150); shot("ending_ring"); LoadMission(4, nullptr, false); skipFade();
    tap(KEY_ESCAPE); tap(KEY_UP); tap(KEY_ENTER); check("Main Menu from pause", state == State::Menu); tap(KEY_UP); tap(KEY_ENTER); check("Exit quits", quit);
    printf("%s: %d problem(s)\n", bad ? "FAILED" : "PASSED", bad); return bad;
}
