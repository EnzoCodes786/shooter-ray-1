#include "Autopilot.h"

Input Autopilot::Think(World& w, float dt) {
    Input in; Player& p = w.player; const Objective* o = w.mission.Current(w); if (!o || p.dead) return in;
    repath -= dt; fireT += dt; sideT -= dt;
    // Pick a target.
    Enemy* foe = nullptr; float best = 60;
    for (auto& e : w.enemies.pool) if (e.active && !e.dead && !(e.shield > 0)) { float d = Dist(e.body.pos, p.body.pos); if (d < best && w.level.world.Clear(p.Eye(), e.pose.neck, C_SHOT)) { best = d; foe = &e; } }
    Vector3 shootAt{}; bool shoot = false;
    if (foe) { shootAt = foe->Boss() ? foe->pose.neck : Mix(foe->pose.neck, foe->pose.pelvis, 0.3f); if (!w.level.world.Clear(p.Eye(), shootAt, C_SHOT)) shootAt = Mix(foe->pose.neck, foe->pose.head, 0.4f); shoot = true; } // over a railing, aim at what shows
    if (!foe && w.level.index == 8) for (auto& b : w.level.barrels) if (!b.dead && w.enemies.Boss()) { Vector3 c = b.pos + V3(0, 0.46f, 0); RayHit h = w.level.world.Raycast(p.Eye(), Norm(c - p.Eye()), 80, C_SHOT); if (h.hit && h.collider == b.collider) { shootAt = c; shoot = true; break; } }
    // Where to go.
    Vector3 goal = o->target; bool have = w.mission.Marker(w, goal), item = false; int use = -1;
    if (o->kind == Objective::Use || o->kind == Objective::Choice) { float bd = 1e9f; for (int i = 0; i < (int)w.level.items.size(); i++) { auto& it = w.level.items[i]; if (it.used || !(o->kind == Objective::Choice ? it.tag == 900 + (w.difficulty == 0) : it.tag == o->tag)) continue; float d = Dist(it.pos, p.body.pos); if (d < bd) { bd = d; use = i; goal = it.pos; } } item = use >= 0; have = item; }
    if (o->kind == Objective::Kill) { float bd = 1e9f; for (auto& e : w.enemies.pool) if (e.active && !e.dead && e.group == o->tag) { float d = Dist(e.body.pos, p.body.pos); if (d < bd) { bd = d; goal = e.body.pos; have = true; if (e.stationary && d < 16 && !foe) goal = goal + Norm(Flat(w.level.start - goal)) * 24; } } } // step back to see a marksman on a tower
    if (!foe && w.level.index == 8 && w.enemies.Boss()) for (auto& b : w.level.barrels) if (!b.dead) { goal = b.pos; have = true; break; }
    // Look after itself: hide when badly hurt, fetch medkits when nobody is shooting.
    hide -= dt; float hp = p.hp / p.MaxHp(); if (!p.god && hp < 0.5f && p.sinceHurt < 2 && hide < -2 && foe && !(o->kind == Objective::Reach && o->time > 0)) {
        float bd = 1e9f; w.level.nav.ForCover(p.body.pos, 14, foe->body.pos, [&](const NavGrid::Cover& c) { float d = Dist(c.pos, p.body.pos) + (c.low ? 3.0f : 0.0f); if (d < bd && !w.level.world.Clear(c.pos + V3(0, 1.0f, 0), foe->Eye(), C_SHOT)) { bd = d; shelter = c.pos; } });
        if (bd < 1e8f) { hide = 6; repath = 0; }
    }
    if (hide > 0) { goal = shelter; have = true; if (Dist(goal, p.body.pos) > 1 || (foe && best > 9)) { shoot = false; } }
    else if (!p.god && hp < 0.7f && !foe) { float bd = 45; for (auto& i : w.level.items) if (i.kind == ItemKind::Medkit && !i.used) { float d = Dist(i.pos, p.body.pos); if (d < bd) { bd = d; goal = i.pos; have = true; use = -1; item = false; } } }
    if (!foe && hide <= 0) for (int i = 0; i < (int)w.level.items.size(); i++) { auto& it = w.level.items[i]; if (it.kind == ItemKind::Weapon && !it.used && !it.dropped && !p.arms.slot[it.value].owned && Dist(it.pos, p.body.pos) < 14) { goal = it.pos; use = i; item = have = true; } }
    if (have && repath <= 0) { repath = 1.0f; at = 0; w.level.nav.FindPath(p.body.pos, goal, path, true); }
    Vector3 look = p.Eye() + p.Aim(); Vector3 mv{};
    bool closeFight = shoot && foe && best < 30 && !(o->kind == Objective::Reach && o->time > 0);
    if (at < path.size()) { if (DistXZ(path[at], p.body.pos) < 0.45f) at++; }
    if (hide > 0) closeFight = false;
    if (at < path.size() && !closeFight) mv = Norm(Flat(path[at] - p.body.pos));
    if (closeFight) { if (sideT <= 0) { sideT = 1.1f; side = -side; } Vector3 f = Norm(Flat(foe->body.pos - p.body.pos)); Vector3 r = V3(-f.z, 0, f.x) * side; mv = w.level.nav.Walkable(p.body.pos + r * 1.2f) ? r : (best > 12 ? f : V3(0, 0, 0)); }
    if (shoot) look = shootAt; else if (Len(mv) > 0.1f) look = p.Eye() + mv * 4;
    if (item && !shoot && Dist(w.level.items[use].pos, p.body.pos) < 2.4f) { auto& it = w.level.items[use]; look = it.pos + V3(0, it.kind == ItemKind::Switch || it.kind == ItemKind::Console || it.kind == ItemKind::Person ? 1.2f : 0.15f, 0); if (w.focus == use) { in.use = true; in.usePressed = !held; held = true; if (it.hold > 0) mv = {}; } } else held = false;
    // Turn at a human speed.
    Vector3 d = look - p.Eye(); float wy = YawOf(d), wp = atan2f(d.y, Len(Flat(d))); float ty = WrapAngle(wy - (p.yaw + p.recoil.x * DEG2RAD)), tp = wp - (p.pitch + p.recoil.y * DEG2RAD), k = 1 - expf(-14 * dt); in.look = {ty * k, -tp * k};
    Vector3 f = DirFromAngles(p.yaw, 0), r{-f.z, 0, f.x}; in.move = {Dot(mv, r), Dot(mv, f)}; in.sprint = !shoot; in.aim = shoot && best > 7; in.crouch = hide > 0 && DistXZ(p.body.pos, shelter) < 1;
    auto& a = p.arms;
    if (shoot && fabsf(ty) < 0.06f && fabsf(tp) < 0.06f) { in.fire = true; if (fireT > 0.14f) { in.firePressed = true; fireT = 0; } }
    if (a.slot[a.cur].mag == 0 && a.reloadT < 0) { if (a.slot[a.cur].reserve > 0) in.reload = true; else for (int i = W_COUNT - 1; i >= 0; i--) if (a.slot[i].owned && a.slot[i].mag + a.slot[i].reserve > 0 && Def(i).cat != CAT_HEAVY && !(Def(i).flags & WF_SCOPE) && Def(i).attack == Attack::Bullet) { in.weapon = i; break; } }
    if (Def(a.want).attack != Attack::Bullet || Def(a.want).cat == CAT_HEAVY || (Def(a.want).flags & WF_SCOPE)) for (int i : {W_RIFLE, W_SMG, W_WASP, W_BURST, W_PISTOL}) if (a.slot[i].owned && a.slot[i].mag + a.slot[i].reserve > 0) { in.weapon = i; break; } // it plays best with plain automatic weapons
    for (auto& rg : w.rings) if (!rg.hit && DistXZ(rg.pos, p.body.pos) - rg.r < 2.6f) in.jump = true;
    if (Len(mv) > 0.1f && DistXZ(p.body.pos, last) < 0.6f * dt) stuck += dt; else stuck = std::max(0.0f, stuck - dt); last = p.body.pos;
    if (stuck > 0.6f) { in.jump = true; in.move.x += side; } if (stuck > 1.6f) { stuck = 0; stuckCount++; side = -side; repath = 0; }
    return in;
}
