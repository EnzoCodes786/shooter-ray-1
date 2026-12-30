// WeaponTest.cpp - fires every weapon at a live enemy and photographs it. Run with: Carillon.exe --weapontest FOLDER
#include "Game.h"

int Game::RunWeapons() {
    int bad = 0; const float dt = 1 / 60.0f; LoadMission(5, nullptr, false); world.level.triggers.clear(); world.player.god = true; const Vector3 stand = world.level.start; Player& p = world.player; const bool shots = opt.shotEvery >= 0;
    // An open direction to shoot in.
    float yaw = 0, far = 0; for (int i = 0; i < 64; i++) { float y = i * PI / 32, d = 99; for (float h : {0.4f, 1.0f, 1.6f}) for (float o : {-0.05f, 0.0f, 0.05f}) d = std::min(d, world.level.world.Raycast(stand + V3(0, h, 0), DirFromAngles(y + o, 0), 60, C_MOVE).dist); if (d > far) { far = d; yaw = y; } }
    for (int id = 0; id < W_COUNT; id++) {
        const WeaponDef& d = Def(id); world.Reset(); p.Spawn(stand, yaw); p.pitch = 0; for (auto& s : p.arms.slot) s = {}; p.arms.Give(id, true); p.arms.cur = p.arms.want = id; p.arms.swap = 1; p.hp = p.MaxHp(); p.god = true; p.torch = false; auto& sl = p.arms.slot[id]; sl.reserve = p.arms.MaxReserve(id);
        auto step = [&](Input in, int n = 1) { for (int i = 0; i < n; i++) { world.Update(in, dt, 1); in.firePressed = in.reload = in.inspect = false; } };
        auto photo = [&](const char* what) { if (!shots) return; clock = world.time; for (int i = 0; i < 2; i++) RenderOffscreen(true, true); Screenshot(opt.shots + TextFormat("/w%02d_%s.png", id, what)); };
        step({}, 60); photo("hip"); { Input in; in.inspect = true; step(in, 40); photo("inspect"); step({}, 140); } { Input in; in.aim = true; step(in, 40); photo("ads"); }
        const float range = std::min(far - 1.5f, 9.0f); EnemySpawn es{EnemyType::Heavy, Faction::Provost, stand + DirFromAngles(yaw, 0) * range}; es.pos.y = stand.y; es.group = 70; Enemy* e = world.enemies.Spawn(es, -1); if (!e) { printf("  FAIL no target\n"); bad++; continue; }
        float hp0 = e->hp + e->armor, t = 0; int mag0 = sl.mag, fired = 0; bool snapped = false; float kill = -1;
        for (int i = 0; i < 60 * 12 && !e->dead; i++) { // stands still, so that only the weapon is measured
            e->body.pos = es.pos; e->body.vel = {}; e->gap = 9; Input in; in.aim = i > 10; Vector3 to = e->body.pos + V3(0, d.attack == Attack::Grenade ? 0.9f : 1.15f, 0) - p.Eye(); p.yaw = YawOf(to); p.pitch = atan2f(to.y, Len(Flat(to))) - p.recoil.y * DEG2RAD * 0.7f; in.fire = i > 40; in.firePressed = in.fire && i % 9 == 0;
            int m = sl.mag; step(in); if (sl.mag < m) { fired++; if (!snapped && (d.mode != FireMode::Auto || fired > 3 || d.attack == Attack::Beam)) { snapped = true; photo("fire"); } } t += dt; if (e->dead) kill = t - 0.68f; }
        bool hit = e->hp + e->armor < hp0; step({}, 30);
        // Reload from whatever is left.
        sl.mag = 0; int res = sl.reserve; Input in; in.reload = true; step(in); bool began = p.arms.reloadT >= 0; bool half = false; for (int i = 0; i < 60 * 9 && (p.arms.reloadT >= 0 || i < 5); i++) { step({}); if (!half && p.arms.reloadT > 0.36f) { half = true; photo("reload"); } }
        bool full = sl.mag == d.mag && sl.reserve == res - d.mag, ok = fired > 0 && hit && began && full && mag0 == d.mag; if (!ok) bad++;
        printf("  %s  %-12s %-24s fired %3d, target down in %5.2f s, reload %s\n", ok ? "ok  " : "FAIL", d.name, d.cls, fired, kill, full ? "full" : "INCOMPLETE"); fflush(stdout);
    }
    // Quiet weapons must not wake a guard who has his back turned; loud ones must.
    for (int id : {W_CROSSBOW, W_RIFLE}) {
        world.Reset(); p.Spawn(stand, yaw); for (auto& s : p.arms.slot) s = {}; p.arms.Give(id, true); p.arms.cur = id; p.arms.swap = 0; EnemySpawn es{EnemyType::Infantry, Faction::Provost, stand + DirFromAngles(yaw, 0) * std::min(far - 1.5f, 12.0f)}; es.yaw = yaw; es.group = 71; es.pos.y = stand.y; Enemy* e = world.enemies.Spawn(es, -1); if (!e) continue; p.yaw = yaw + PI; p.pitch = 0.5f; Input in; for (int i = 0; i < 30; i++) world.Update(in, dt, 1); in.fire = in.firePressed = true; world.Update(in, dt, 1); in = {}; for (int i = 0; i < 40; i++) world.Update(in, dt, 1);
        bool calm = e->state == AIState::Patrol, ok = calm == (id == W_CROSSBOW); if (!ok) bad++; printf("  %s  %s %s a guard nearby\n", ok ? "ok  " : "FAIL", Def(id).name, calm ? "does not alert" : "alerts"); }
    printf("%s: %d problem(s)\n", bad ? "FAILED" : "PASSED", bad); return bad;
}
