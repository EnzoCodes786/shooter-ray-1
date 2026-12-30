#include "MissionManager.h"
#include "World.h"

const char* SpeakerName(Speaker s) { static const char* n[] = {"ANSA", "WICK", "DOV", "ILKE", "ROE", "EKE", "LORNE", "PROVOST", "ASHCOAT", ""}; return n[(int)s]; }
Color SpeakerColor(Speaker s) {
    static const Color c[] = {{232, 224, 208, 255}, {236, 178, 96, 255}, {160, 196, 150, 255}, {240, 208, 120, 255}, {214, 120, 96, 255}, {226, 120, 60, 255}, {130, 220, 240, 255}, {140, 170, 210, 255}, {200, 140, 100, 255}, {200, 196, 186, 255}};
    return c[(int)s];
}
const Objective* MissionManager::Current(const World& w) const { return objective < (int)w.level.objectives.size() ? &w.level.objectives[objective] : nullptr; }

static bool Inside(Vector3 p, const BoundingBox& b) { return p.x >= b.min.x && p.x <= b.max.x && p.y >= b.min.y && p.y <= b.max.y && p.z >= b.min.z && p.z <= b.max.z; }
void MissionManager::Say(Speaker s, const std::string& t) {
    DialogueLine l{s, t}; l.length = 1.3f + t.size() * 0.052f; lines.push_back(l);
}
void MissionManager::Apply(World& w, const Event& e, bool restore) {
    switch (e.kind) {
    case Event::Say: if (!restore) Say((Speaker)e.a, e.text); break;
    case Event::Spawn: spawned.insert(e.a); for (int i = 0; i < (int)w.level.spawns.size(); i++) if (w.level.spawns[i].group == e.a && !dead.count(i)) w.enemies.Spawn(w.level.spawns[i], i); break;
    case Event::Unlock: if (e.a < (int)w.level.doors.size()) { auto& d = w.level.doors[e.a]; d.locked = false; d.lockSide = 0; w.level.world.boxes[d.collider].locked = false; if (!restore) w.audio.PlayAt(SFX_USE, d.pos, 1, 60); } break;
    case Event::Lock: if (e.a < (int)w.level.doors.size()) { auto& d = w.level.doors[e.a]; // Never shut the player in the doorway or outside: World closes it once they are in the room with the boss.
        Vector3 boss = d.pos + V3(0, 0, -1); for (auto& s : w.level.spawns) if (s.type >= EnemyType::BossEke) boss = s.pos; d.lockSide = (d.alongX ? boss.z - d.pos.z : boss.x - d.pos.x) < 0 ? -1 : 1; } break;
    case Event::Lights: for (auto& l : w.level.lights) if (l.group == abs(e.a)) l.on = e.a > 0; break;
    case Event::Give: if (!restore) w.player.arms.Give(e.a, true); break;
    case Event::Explode: if (!restore) { w.fx.Explosion(e.p, 1.8f); w.Flash(e.p, {30, 16, 7}, 26, 0.5f); w.audio.PlayAt(SFX_EXPLOSION, e.p, 1, 140); w.camera.Shake(Sat(1 - Dist(e.p, w.player.body.pos) / 45) * 0.8f); } break;
    case Event::Shake: if (!restore) { w.camera.Shake(e.a / 100.0f); w.audio.Play(SFX_CRUMBLE, 0.8f); } break;
    case Event::Alarm: if (!restore) w.audio.Play(SFX_ALARM, 0.5f); break;
    case Event::Bell: if (!restore) { w.audio.Play(e.a ? SFX_BELL_GREAT : SFX_BELL, 0.9f); w.camera.Shake(e.a ? 0.35f : 0.1f); } break;
    case Event::Collapse: collapse = 0; break;
    default: break;
    }
}
void MissionManager::Fire(World& w, const std::vector<Event>& ev, bool restore) {
    for (auto& e : ev) if (restore) Apply(w, e, true); else if (e.delay <= 0) Apply(w, e, false); else queue.push_back({e, e.delay});
}
void MissionManager::Enter(World& w, int i) {
    objective = i; progress = 0; reachT = 0; objectiveChanged = true; bannerT = 5;
    if (auto* o = Current(w)) { timer = o->time; Fire(w, o->start, false); if (i > 0 && o->checkpoint) checkpointReached = true; }
    else complete = true;
}
void MissionManager::Begin(World& w, const Snapshot* s) {
    *this = MissionManager{};
    // Groups that any event spawns wait for it. Groups from 90 up are called by bosses.
    std::set<int> later; auto scan = [&](const std::vector<Event>& v) { for (auto& e : v) if (e.kind == Event::Spawn) later.insert(e.a); };
    for (auto& o : w.level.objectives) { scan(o.start); scan(o.done); }
    for (auto& t : w.level.triggers) scan(t.events);
    if (s) {
        dead.insert(s->dead.begin(), s->dead.end()); names = s->names; w.time = s->time; w.kills = s->kills; w.shotsFired = s->shots; w.shotsHit = s->hits;
        for (int i : s->used) if (i < (int)w.level.items.size()) w.level.items[i].used = true;
        for (int i : s->barrels) if (i < (int)w.level.barrels.size()) { w.level.barrels[i].dead = true; w.level.world.boxes[w.level.barrels[i].collider].active = false; }
    }
    for (int i = 0; i < (int)w.level.spawns.size(); i++) { int g = w.level.spawns[i].group; if (g < 90 && !later.count(g) && !dead.count(i)) w.enemies.Spawn(w.level.spawns[i], i); if (g < 90 && !later.count(g)) spawned.insert(g); }
    if (!s) { Fire(w, w.level.opening, false); Enter(w, 0); return; }
    for (int i : s->fired) if (i < (int)w.level.triggers.size()) { w.level.triggers[i].fired = true; Fire(w, w.level.triggers[i].events, true); }
    for (int i = 0; i < s->objective && i < (int)w.level.objectives.size(); i++) { Fire(w, w.level.objectives[i].start, true); Fire(w, w.level.objectives[i].done, true); }
    Enter(w, s->objective); checkpointReached = false;
    // Count interactables of this objective that were already used.
    if (auto* o = Current(w)) if (o->kind == Objective::Use) for (auto& it : w.level.items) if (it.used && it.tag == o->tag) progress++;
    w.player.Spawn(s->pos, s->yaw); w.player.hp = std::max(s->hp, w.player.MaxHp() * 0.5f); w.player.armor = s->armor; w.player.grenades = s->grenades; w.player.torch = s->torch;
    for (int i = 0; i < W_COUNT; i++) w.player.arms.slot[i] = s->slot[i];
    w.player.arms.cur = w.player.arms.want = s->weapon;
}
Snapshot MissionManager::Capture(const World& w) const {
    Snapshot s; s.valid = true; s.mission = w.level.index; s.objective = objective; const Player& p = w.player;
    s.pos = p.body.pos; s.yaw = p.yaw; s.hp = p.hp; s.armor = p.armor; s.grenades = p.grenades; s.torch = p.torch; s.weapon = p.arms.want; s.time = w.time; s.kills = w.kills; s.shots = w.shotsFired; s.hits = w.shotsHit;
    for (int i = 0; i < W_COUNT; i++) s.slot[i] = p.arms.slot[i];
    s.dead.assign(dead.begin(), dead.end()); s.names = names;
    for (int i = 0; i < (int)w.level.items.size(); i++) if (w.level.items[i].used && !w.level.items[i].dropped && !(w.level.items[i].kind == ItemKind::Ammo && w.level.items[i].value < 0)) s.used.push_back(i); // dropped ammunition is not part of the level
    for (int i = 0; i < (int)w.level.triggers.size(); i++) if (w.level.triggers[i].fired) s.fired.push_back(i);
    for (int i = 0; i < (int)w.level.barrels.size(); i++) if (w.level.barrels[i].dead) s.barrels.push_back(i);
    return s;
}
void MissionManager::OnUsed(World& w, int i) {
    const Interactable& it = w.level.items[i]; auto* o = Current(w);
    if (o && o->kind == Objective::Use && it.tag == o->tag) progress++;
    if (o && o->kind == Objective::Choice && (it.tag == 900 || it.tag == 901)) { choice = it.tag - 900; progress = 1; }
}
void MissionManager::Update(World& w, float dt) {
    bannerT -= dt;
    std::vector<Event> due; for (auto it = queue.begin(); it != queue.end();) { if ((it->t -= dt) <= 0) { due.push_back(it->e); it = queue.erase(it); } else ++it; }
    for (auto& e : due) Apply(w, e, false);
    if (!lines.empty()) {
        auto& l = lines.front(); if (l.time == 0) w.audio.Speak((int)l.who, l.text, l.who == Speaker::Wick || l.who == Speaker::Roe || l.who == Speaker::Eke || l.who == Speaker::Lorne);
        l.time += dt; if (l.time > l.length) lines.pop_front();
    }
    for (int i = 0; i < (int)w.level.triggers.size(); i++) { auto& t = w.level.triggers[i]; if (!t.fired && objective >= t.fromObjective && Inside(w.player.body.pos + V3(0, 0.9f, 0), t.box)) { t.fired = true; Fire(w, t.events, false); } }
    if (collapse >= 0 && !complete) { // the structure breaks up behind the player
        float before = collapse; collapse += dt; if ((int)(before / 0.8f) != (int)(collapse / 0.8f)) { Vector3 q = w.level.collapseFrom + w.level.collapseDir * (collapse * 2.4f) + V3(GRng().R(-5, 5), 0, GRng().R(-3, 3)); w.fx.Explosion(q, 1.3f); w.Flash(q, {18, 10, 5}, 20, 0.4f); w.audio.PlayAt(GRng().Chance(0.5f) ? SFX_EXPLOSION : SFX_CRUMBLE, q, 1, 110); w.camera.Shake(0.22f); }
        if (Dot(w.player.body.pos - w.level.collapseFrom, w.level.collapseDir) < collapse * 2.4f - 9) w.player.Hurt(dt * 45, w.player.body.pos, w.audio);
    }
    auto* o = Current(w);
    if (!o || complete || w.player.dead) return;
    bool done = false;
    switch (o->kind) {
    case Objective::Reach: done = DistXZ(w.player.body.pos, o->target) < o->radius && fabsf(w.player.body.pos.y - o->target.y) < 4; if (o->time > 0 && !done && (timer -= dt) <= 0) { failed = true; w.player.god = false; w.player.Hurt(9999, w.player.body.pos, w.audio); } break;
    case Objective::Use: done = progress >= o->count; break;
    case Objective::Kill: reachT += dt; done = reachT > 0.5f && spawned.count(o->tag) && w.enemies.Alive(o->tag) == 0; break;
    case Objective::Hold: timer -= dt; done = timer <= 0; break;
    case Objective::Choice: done = progress > 0; break;
    }
    if (!done) return;
    w.audio.Play(SFX_OBJECTIVE, 0.6f); Fire(w, o->done, false); Enter(w, objective + 1);
}
bool MissionManager::Marker(const World& w, Vector3& out) const {
    auto* o = Current(w); if (!o) return false;
    if (o->kind == Objective::Use || o->kind == Objective::Choice) {
        float best = 1e9f; for (auto& i : w.level.items) if (!i.used && (o->kind == Objective::Choice ? (i.tag == 900 || i.tag == 901) : i.tag == o->tag)) { float d = Dist(i.pos, w.player.body.pos); if (d < best) { best = d; out = i.pos + V3(0, 1.0f, 0); } }
        return best < 1e8f;
    }
    if (o->kind == Objective::Kill) { float best = 1e9f; if (w.enemies.Alive(o->tag) <= 3) for (auto& e : w.enemies.pool) if (e.active && !e.dead && e.group == o->tag) { float d = Dist(e.body.pos, w.player.body.pos); if (d < best) { best = d; out = e.body.pos + V3(0, 2.2f, 0); } } if (best < 1e8f) return true; }
    if (Len(o->target) < 0.01f) return false;
    out = o->target + V3(0, 1.2f, 0); return true;
}
