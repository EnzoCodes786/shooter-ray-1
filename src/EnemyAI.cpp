#include "EnemyAI.h"
#include "World.h"

static float RR(float a, float b) { return GRng().R(a, b); }
static float Skill(const World& w) { return (w.difficulty == 0 ? 0.6f : w.difficulty == 1 ? 1.0f : w.difficulty == 2 ? 1.35f : 1.65f) * Mix(0.85f, 1.2f, w.Stage()); }

namespace EnemyAI {

void Face(Enemy& e, Vector3 p, float dt, float rate) {
    Vector3 d = p - e.Eye(); e.wantYaw = YawOf(d);
    e.yaw = WrapAngle(e.yaw + WrapAngle(e.wantYaw - e.yaw) * (1 - expf(-rate * dt)));
    e.aim = Norm(Damp(e.aim, Norm(d), rate * 1.6f, dt));
}
bool GoTo(Enemy& e, World& w, Vector3 p) {
    if (e.stationary) return false;
    e.pathAt = 0; e.repath = 1.5f; e.stuckT = 0;
    if (!w.level.nav.FindPath(e.body.pos, p, e.path)) { e.path.clear(); return false; }
    e.goal = e.path.back();
    return true;
}
bool Follow(Enemy& e, World& w, float speed, float dt) {
    if (e.pathAt >= e.path.size() || e.stationary) { e.body.vel.x = Damp(e.body.vel.x, 0, 12, dt); e.body.vel.z = Damp(e.body.vel.z, 0, 12, dt); return true; }
    Vector3 t = e.path[e.pathAt], d = Flat(t - e.body.pos); float l = Len(d);
    if (l < 0.4f) { e.pathAt++; return e.pathAt >= e.path.size(); }
    Vector3 v = d * (speed / l); e.body.vel.x = Damp(e.body.vel.x, v.x, 9, dt); e.body.vel.z = Damp(e.body.vel.z, v.z, 9, dt);
    // Blocked: plan again, then give up on this goal.
    if (Dist(e.body.pos, e.lastPos) < speed * dt * 0.25f) e.stuckT += dt; else e.stuckT = std::max(0.0f, e.stuckT - dt * 2);
    e.lastPos = e.body.pos;
    if (e.stuckT > 0.7f) { Vector3 g = e.goal; e.stuckT = 0; if (!GoTo(e, w, g) || GRng().Chance(0.3f)) { e.path.clear(); return true; } }
    return false;
}

void Sense(Enemy& e, World& w, Squad& s, float dt) {
    const Player& p = w.player; e.seenT += dt;
    if ((e.senseT -= dt) <= 0) {
        e.senseT = 0.12f + 0.05f * GRng().F();
        Vector3 eye = e.Eye(), to = p.Eye() - eye; float d = Len(to);
        bool fight = e.state == AIState::Combat || e.Boss();
        float range = TypeOf(e.type).view * (fight ? 1.5f : Mix(1.0f, 0.62f, p.crouch) * (p.torch ? 1.15f : 1.0f)); range = std::min(range, 1.9f / std::max(w.level.env.fogDensity, 0.001f));
        float cone = Dot(Norm(to), DirFromAngles(e.yaw, 0));
        e.sees = !p.dead && d < range && (cone > (fight ? -0.1f : 0.42f) || d < 1.8f) && !w.SmokeBetween(eye, p.Eye()) &&
                 (w.level.world.Clear(eye, p.Eye(), C_SIGHT) || w.level.world.Clear(eye, p.body.pos + V3(0, 0.8f, 0), C_SIGHT));
        if (e.sees) e.seenT = 0;
        // Bumping into someone's back is noticed as well.
        if (!p.dead && d < 1.3f) e.detect = 1;
    }
    if (e.sees) {
        float d = Dist(e.body.pos, p.body.pos), rate = Mix(3.2f, 0.45f, Sat(d / TypeOf(e.type).view)) * (0.8f + 0.3f * w.difficulty) * Mix(0.85f, 1.25f, w.Stage());
        e.detect = std::min(1.0f, e.detect + dt * rate);
        if (e.detect >= 1) { bool first = !s.aware; s.known = p.body.pos; s.knownAge = 0; s.aware = true; if (first || e.state == AIState::Patrol || e.state == AIState::Investigate || e.state == AIState::Search) w.enemies.AlertGroup(w, e.group, p.body.pos); }
        else if (e.detect > 0.45f && e.state == AIState::Patrol) { e.state = AIState::Investigate; e.stateT = 0; e.goal = p.body.pos; e.thinkT = 0.4f; e.path.clear(); }
    } else if (e.state != AIState::Combat) e.detect = std::max(0.0f, e.detect - dt * 0.12f);
}

void Shoot(Enemy& e, World& w, float spread, float dmg, Sfx snd, int pellets) {
    static const float hurt[4] = {0.3f, 0.55f, 0.75f, 0.95f}; dmg *= hurt[w.difficulty] * Mix(0.8f, 1.3f, w.Stage());
    Vector3 muzzle = XformPoint(e.gun.weapon < 0 ? V3(0, 0.03f, -0.9f) : w.weapons.Get(e.gun.weapon).muzzle, e.pose.weapon);
    // Aim at the centre of the body from the real muzzle; the error comes from the spread alone.
    Vector3 tgt = w.player.body.pos + V3(0, Mix(1.25f, 0.75f, w.player.crouch), 0), d = Norm(tgt - muzzle);
    if (Dot(d, e.aim) < 0.75f) d = e.aim;
    float s = spread * DEG2RAD / std::max(0.5f, Skill(w)); Vector3 mid = d; d = Norm(mid + GRng().Unit() * (s * sqrtf(GRng().F())));
    if (!w.level.world.Clear(e.Eye(), muzzle, C_SHOT)) muzzle = e.Eye(); // barrel through a wall
    Color tr = e.faction == Faction::Choir ? Color{120, 230, 255, 255} : Color{255, 180, 96, 255};
    w.EnemyShot(muzzle, d, dmg, tr); for (int i = 1; i < pellets; i++) w.EnemyShot(muzzle, Norm(mid + GRng().Unit() * (s * sqrtf(GRng().F()))), dmg, tr);
    w.fx.Muzzle(muzzle, d, 1.0f); w.Flash(muzzle, e.faction == Faction::Choir ? V3(2, 5, 6) : V3(7, 4.4f, 2), 7, 0.05f);
    w.audio.PlayAt(snd, muzzle, 0.85f, 75, RR(0.95f, 1.05f), w.Occlusion(muzzle));
    w.enemies.Noise(w, e.body.pos, 30, true);
}

// Picks a firing position. Flankers prefer a wide angle to the line between squad and player.
static bool PickCover(Enemy& e, World& w, Squad& s, bool flank, bool far) {
    Vector3 threat = s.known, me = e.body.pos, best{}; float bestS = -1e9f; bool low = false;
    float prefer = e.gun.prefer * (far ? 1.8f : 1); Vector3 centre{}; int n = 0;
    for (auto& o : w.enemies.pool) if (o.active && !o.dead && o.group == e.group && &o != &e) { centre = centre + o.body.pos; n++; }
    Vector3 axis = Norm(Flat(threat - (n ? centre * (1.0f / n) : me)));
    w.level.nav.ForCover(me, flank ? 20.0f : 13.0f, threat + V3(0, 1, 0), [&](NavGrid::Cover c) {
        float dt = DistXZ(c.pos, threat), dm = DistXZ(c.pos, me); if (dt < 4) return;
        float sc = -fabsf(dt - prefer) * 0.55f - dm * 0.42f + (c.low ? 1.6f : 0) + GRng().F() * 1.5f; if (fabsf(c.pos.y - me.y) > 3) sc -= 3;
        if (flank) sc += (1 - fabsf(Dot(Norm(Flat(threat - c.pos)), axis))) * 9; if (far) sc += dt * 0.6f;
        if (sc < bestS) return;
        for (auto& o : w.enemies.pool) if (o.active && !o.dead && &o != &e && (DistXZ(o.cover, c.pos) < 1.6f || DistXZ(o.body.pos, c.pos) < 1.3f)) sc -= 6;
        if (sc > bestS) { bestS = sc; best = c.pos; low = c.low; }
    });
    if (bestS < -1e8f) return false;
    e.cover = best; e.lowCover = low; e.peek = best;
    if (!low) { // tall cover: find a side step with a view
        Vector3 d = Norm(Flat(threat - best)), r{-d.z, 0, d.x}; bool ok = false;
        for (float k : {1.0f, -1.0f, 1.6f, -1.6f}) { Vector3 q = best + r * k; if (w.level.nav.Walkable(q) && w.level.world.Clear(q + V3(0, 1.5f, 0), threat + V3(0, 1.3f, 0), C_SIGHT)) { e.peek = q; ok = true; break; } }
        if (!ok) e.lowCover = false;
    }
    return true;
}
static void StartBurst(Enemy& e) { e.burst = GRng().I(e.gun.burstMin, e.gun.burstMax); e.gap = RR(0.16f, 0.4f); }
static bool FireBurst(Enemy& e, World& w, float dt, bool wild) { // true when finished
    if (e.reload > 0) return true;
    e.gap -= dt; if (e.gap > 0) return false;
    if (e.burst <= 0) return true;
    const EnemyGun& a = e.gun; e.exposed += a.gap;
    if (!e.sees && !wild) return true;
    float sp = a.spread * (wild ? 2.6f : 1) * Mix(1.7f, 0.85f, Sat(e.exposed / 2.2f)) * (1 + w.player.moveSpeed * 0.07f) * (1 + e.flinch);
    Shoot(e, w, sp, a.damage, a.shot, a.pellets); e.recoil = 1; e.burst--; e.gap = a.gap;
    if (--e.shotsLeft <= 0) { e.shotsLeft = a.weapon < 0 ? 70 : Def(a.weapon).mag; e.reload = a.weapon < 0 || a.weapon == W_LMG ? 3.2f : 2.1f; w.audio.PlayAt(SFX_MAG_OUT, e.body.pos, 0.6f, 22); }
    return e.burst <= 0;
}
static void SniperLogic(Enemy& e, World& w, Squad& s, float dt) {
    Face(e, e.sees ? w.player.Eye() - V3(0, 0.25f, 0) : s.known + V3(0, 1.2f, 0), dt, 4.5f); e.crouchWant = 0;
    if (!e.sees) { e.glint = -1; e.gap = 1.2f; return; }
    if (e.gap > 0) { e.gap -= dt; return; }
    // Telegraph: a laser that tightens and a glint, then the shot.
    if (e.glint < 0) { if (w.time < w.marksmanT) return; w.marksmanT = w.time + 3.2f - 0.5f * w.difficulty; e.glint = 0; w.audio.PlayAt(SFX_GLINT, e.Eye(), 0.9f, 120); }
    e.glint += dt; Vector3 m = XformPoint(w.weapons.Get(W_SNIPER).muzzle, e.pose.weapon); float T = std::max(0.8f, 1.9f - 0.3f * w.difficulty - 0.4f * w.Stage());
    RayHit h = w.level.world.Raycast(m, e.aim, 140, C_SHOT); w.fx.Laser(m, h.pos, {255, 40, 24, (unsigned char)(50 + 150 * Sat(e.glint / T))}, 0.007f); w.fx.Flare(m, 0.25f + 0.55f * Sat(e.glint / T), {255, 200, 170, 255}, 4);
    if (e.glint > T) { Shoot(e, w, TypeOf(e.type).spread + w.player.moveSpeed * 0.17f, TypeOf(e.type).damage, SFX_SNIPER); e.glint = -1; e.gap = RR(1.8f, 3.0f); e.flinch = 0.5f; }
}

void Update(Enemy& e, World& w, Squad& s, float dt) {
    const Archetype& a = TypeOf(e.type); const Player& p = w.player;
    e.stateT += dt; e.tacticT += dt; e.thinkT -= dt; e.reload = std::max(0.0f, e.reload - dt); e.repath -= dt; e.barkT -= dt;
    // Reacting to grenades beats everything else.
    if (e.state != AIState::Evade && e.body.grounded && !e.stationary) for (auto& g : w.grenades) if (!g.hostile && Dist(g.pos, e.body.pos) < 5.5f && g.fuse < 2.2f) {
        Vector3 away = Norm(Flat(e.body.pos - g.pos) + GRng().Unit() * 0.3f); Vector3 q; if (w.level.nav.Nearest(e.body.pos + away * 7, q) && GoTo(e, w, q)) { e.state = AIState::Evade; e.stateT = 0; w.enemies.AlertGroup(w, e.group, p.body.pos); w.audio.Bark((int)Speaker::Provost, e.body.pos); }
        break;
    }
    switch (e.state) {
    case AIState::Patrol: {
        e.crouchWant = 0; Vector3 look = e.body.pos + Flat(e.body.vel) * 3; if (Len(Flat(e.body.vel)) > 0.4f) Face(e, look + V3(0, 1.5f, 0), dt, 4); else { e.yaw += sinf(w.time * 0.5f + e.home.x) * 0.25f * dt; e.aim = DirFromAngles(e.yaw, 0); }
        if (Follow(e, w, 1.35f, dt)) { e.idleT -= dt; if (e.idleT <= 0 && !e.patrol.empty()) { e.patrolAt = (e.patrolAt + 1) % (int)e.patrol.size(); GoTo(e, w, e.patrol[e.patrolAt]); e.idleT = RR(1.5f, 4.5f); } }
        break;
    }
    case AIState::Investigate:
        e.crouchWant = 0; Face(e, (Len(Flat(e.body.vel)) > 0.5f ? e.body.pos + Flat(e.body.vel) * 3 : e.goal) + V3(0, 1.4f, 0), dt, 5);
        if (e.thinkT > 0) { Follow(e, w, 0, dt); break; }
        if (e.path.empty() && e.stateT < 1.2f) { if (e.barkT <= 0) { w.audio.Bark((int)(e.faction == Faction::Ashcoat ? Speaker::Ashcoat : Speaker::Provost), e.body.pos); e.barkT = 6; } if (!GoTo(e, w, e.goal)) e.stateT = 1.3f; }
        if (Follow(e, w, 2.3f, dt)) { e.yaw += sinf(e.stateT * 1.8f) * 1.3f * dt; if (e.stateT > 7) { e.state = AIState::Patrol; e.path.clear(); e.idleT = 0; if (e.patrol.empty()) GoTo(e, w, e.home); } }
        break;
    case AIState::Search:
        e.crouchWant = 0; Face(e, e.body.pos + (Len(Flat(e.body.vel)) > 0.5f ? Flat(e.body.vel) * 3 : DirFromAngles(e.yaw, 0) * 4) + V3(0, 1.4f, 0), dt, 5);
        if (Follow(e, w, 2.7f, dt) && e.thinkT <= 0) { e.thinkT = RR(1, 2.5f); Vector3 q; if (w.level.nav.Nearest(s.known + V3(RR(-11, 11), 0, RR(-11, 11)), q)) GoTo(e, w, q); }
        if (e.stateT > 24) { e.state = AIState::Patrol; e.path.clear(); e.detect = 0.2f; s.aware = false; if (e.patrol.empty()) GoTo(e, w, e.home); }
        break;
    case AIState::Evade:
        e.crouchWant = 0; Face(e, e.body.pos + Flat(e.body.vel) + V3(0, 1.4f, 0), dt, 10);
        if (Follow(e, w, a.speed * 1.35f, dt) || e.stateT > 3) { e.state = AIState::Combat; e.tactic = Tactic::Think; e.thinkT = 0; }
        break;
    case AIState::Retreat:
        Face(e, e.body.pos + Flat(e.body.vel) + V3(0, 1.4f, 0), dt, 8); e.crouchWant = 0;
        if (Follow(e, w, a.speed * 1.2f, dt)) { e.state = AIState::Combat; e.tactic = Tactic::InCover; e.tacticT = 0; e.gap = RR(2, 4); }
        break;
    case AIState::Combat: {
        if (e.stationary) { SniperLogic(e, w, s, dt); break; }
        // Enemies sent after the player keep a rough idea of the position.
        const bool hunter = e.spawn >= 0 && e.spawn < (int)w.level.spawns.size() && w.level.spawns[e.spawn].alerted;
        if (hunter && s.knownAge > 3) { s.known = p.body.pos; s.knownAge = 1; }
        if (s.knownAge > 9 && e.seenT > 9) { e.state = AIState::Search; e.stateT = 0; e.thinkT = 0; e.path.clear(); GoTo(e, w, s.known); break; }
        // Morale: a hurt soldier without a leader falls back once.
        if (!e.retreated && e.faction != Faction::Choir && (e.type == EnemyType::Infantry) && e.hp < a.hp * 0.4f && !s.leader && (s.hadLeader || e.faction == Faction::Ashcoat || s.alive <= 1)) { e.retreated = true; if (PickCover(e, w, s, false, true) && GoTo(e, w, e.cover)) { e.state = AIState::Retreat; e.stateT = 0; w.audio.Bark((int)Speaker::Provost, e.body.pos); break; } }
        Vector3 look = (e.sees ? p.Eye() - V3(0, 0.3f, 0) : s.known + V3(0, 1.3f, 0)); float d = DistXZ(e.body.pos, p.body.pos);
        int tokens = std::max(2, 1 + w.difficulty + (s.leader ? 1 : 0)) + (w.level.index >= 5 ? 1 : 0); // how many may shoot at once
        if (e.type == EnemyType::Heavy) { // walks forward behind a wall of fire
            Face(e, look, dt, 3.2f); e.crouchWant = 0;
            if (e.repath <= 0) { if (d > a.prefer || !e.sees) GoTo(e, w, s.known); else e.path.clear(); e.repath = 1.2f; }
            Follow(e, w, e.burst > 0 ? a.speed * 0.55f : a.speed, dt);
            if (e.burst > 0) FireBurst(e, w, dt, s.knownAge < 2.5f); else if ((e.sees || s.knownAge < 2) && e.tacticT > 1.1f && e.reload <= 0) { StartBurst(e); e.gap = 0.55f; e.tacticT = 0; e.exposed = 0; w.audio.PlayAt(SFX_BOLT, e.body.pos, 0.9f, 35, 0.7f); }
            break;
        }
        switch (e.tactic) {
        case Tactic::Think: {
            Face(e, look, dt); Follow(e, w, a.speed, dt);
            // Fire back while standing in the open.
            if (e.sees && e.burst > 0) FireBurst(e, w, dt, false);
            if (e.thinkT > 0) break;
            e.thinkT = RR(0.3f, 0.6f); int flankers = 0; for (auto& o : w.enemies.pool) if (o.active && !o.dead && o.group == e.group && o.flanker) flankers++;
            bool brave = e.type == EnemyType::Elite || e.faction == Faction::Ashcoat; e.flanker = (s.leader || brave) && s.alive >= 2 && flankers < (s.leader ? 2 : 1) && GRng().Chance(0.55f);
            if (e.faction == Faction::Ashcoat && !e.flanker && GRng().Chance(0.3f) && d > 9) { if (GoTo(e, w, s.known)) { e.tactic = Tactic::Hold; e.tacticT = 0; StartBurst(e); break; } }
            if (PickCover(e, w, s, e.flanker, false) && GoTo(e, w, e.cover)) { e.tactic = Tactic::Move; e.tacticT = 0; if (e.flanker && e.barkT <= 0) { w.audio.Bark((int)Speaker::Provost, e.body.pos); e.barkT = 5; } }
            else { if (!e.sees) GoTo(e, w, s.known); e.tactic = Tactic::Hold; e.tacticT = 0; StartBurst(e); }
            break;
        }
        case Tactic::Move: {
            bool fire = e.sees && e.faction != Faction::Provost ? true : e.sees && d < 12; e.crouchWant = 0;
            if (fire) { Face(e, look, dt, 7); if (e.burst <= 0) { StartBurst(e); e.gap = 0.5f; e.exposed = 0; } FireBurst(e, w, dt, false); } else Face(e, e.body.pos + Flat(e.body.vel) * 2 + V3(0, 1.4f, 0), dt, 8);
            if (Follow(e, w, a.speed * (fire ? 0.75f : 1.15f), dt)) { e.tactic = Tactic::InCover; e.tacticT = 0; e.gap = RR(0.3f, 1.1f); e.flanker = false; }
            if (e.tacticT > 9) e.tactic = Tactic::Think;
            break;
        }
        case Tactic::InCover: {
            Follow(e, w, a.speed, dt); Face(e, look, dt); e.crouchWant = 1; e.gap -= dt; e.exposed = 0;
            // The cover is useless once the player walked around it.
            if (e.sees && e.seenT < 0.1f && d < 30 && e.tacticT > 0.5f && w.level.world.Clear(e.body.pos + V3(0, 0.7f, 0), p.Eye(), C_SIGHT)) { e.tactic = GRng().Chance(0.5f) ? Tactic::Peek : Tactic::Think; e.tacticT = 0; e.thinkT = 0; StartBurst(e); break; }
            if (e.gap <= 0 && e.reload <= 0) {
                if (w.enemies.shooters < tokens) { e.tactic = Tactic::Peek; e.tacticT = 0; w.enemies.shooters++; StartBurst(e); if (!e.lowCover && DistXZ(e.peek, e.cover) > 0.3f) GoTo(e, w, e.peek); }
                else e.gap = RR(0.3f, 0.8f);
            }
            if ((e.type == EnemyType::Leader || (e.type == EnemyType::Elite && GRng().Chance(0.002f))) && e.tacticT > 2.5f && e.barkT <= 0 && d > 8 && d < 26 && s.knownAge < 6) { // flush the player out
                Vector3 o = e.Eye(), t = s.known - o; float T = 1.15f; w.grenades.push_back({o, V3(t.x / T, t.y / T + 0.5f * 13 * T, t.z / T), 2.6f, true}); w.audio.PlayAt(SFX_PIN, o, 1, 40); w.audio.Bark((int)Speaker::Provost, o); e.barkT = 13; e.flinch = 0.6f;
            }
            if (e.tacticT > 7) { e.tactic = Tactic::Think; e.thinkT = 0; }
            break;
        }
        case Tactic::Peek: {
            Face(e, look, dt, 8); e.crouchWant = 0; bool there = Follow(e, w, a.speed * 0.8f, dt); bool wild = !e.sees && s.knownAge < 4;
            if ((there || e.sees) && FireBurst(e, w, dt, wild)) {
                if (e.sees && e.tacticT < 2.6f && e.reload <= 0) StartBurst(e);
                else { bool move = GRng().Chance(e.type == EnemyType::Elite ? 0.6f : 0.3f) || e.seenT > 3; e.tactic = move ? Tactic::Think : Tactic::InCover; e.thinkT = 0; e.tacticT = 0; e.gap = RR(0.9f, 2.3f) / Skill(w); if (!move && !e.lowCover) GoTo(e, w, e.cover); }
            }
            if (e.tacticT > 5) { e.tactic = Tactic::Think; e.thinkT = 0; }
            break;
        }
        case Tactic::Hold:
            Face(e, look, dt, 7); e.crouchWant = e.path.empty() || e.pathAt >= e.path.size() ? 0.5f : 0; if (e.sees && d < 7) e.path.clear();
            Follow(e, w, a.speed, dt); if (e.sees && FireBurst(e, w, dt, false)) { if (GRng().Chance(0.5f)) StartBurst(e); }
            if (e.tacticT > 3.2f) { e.tactic = Tactic::Think; e.thinkT = 0; }
            break;
        }
        break;
    }
    default: break;
    }
}

// ------------------------------------------------------------------ bosses
static void Summon(World& w, int group) { for (int i = 0; i < (int)w.level.spawns.size(); i++) if (w.level.spawns[i].group == group && !w.mission.IsDead(i)) w.enemies.Spawn(w.level.spawns[i], i); }

static void Eke(Enemy& e, World& w, Squad&, float dt) {
    const Archetype& a = TypeOf(e.type); Player& p = w.player; float hp = e.hp / a.hp, d = DistXZ(e.body.pos, p.body.pos);
    if (e.bossPhase == 0 && hp < 0.6f) { e.bossPhase = 1; Summon(w, 90); w.mission.Say(Speaker::Eke, "To me! Shield the furnace!"); }
    if (e.bossPhase == 1 && hp < 0.3f) { e.bossPhase = 2; Summon(w, 91); w.mission.Say(Speaker::Eke, "I will not remember it. You hear me? I will not!"); }
    e.bossT -= dt; e.stagger = std::max(0.0f, e.stagger - dt); e.crouchWant = e.stagger > 0 ? 0.8f : 0;
    if (e.stagger > 0) { Follow(e, w, 0, dt); e.slam = 0; if (GRng().Chance(0.3f)) w.fx.Smoke(e.pose.neck, 0.5f, {90, 80, 70, 120}, 1.2f); return; }
    switch (e.bossMode) {
    case 0: // advance
        Face(e, p.Eye(), dt, 2.4f); if (e.repath <= 0) { GoTo(e, w, p.body.pos); e.repath = 0.8f; } Follow(e, w, a.speed, dt);
        if (d < 5.5f) { e.bossMode = 2; e.bossT = 0.95f; w.audio.PlayAt(SFX_ALARM, e.body.pos, 0.6f, 60, 1.5f); }
        else if (e.bossT <= 0 && e.sees) { e.bossMode = 1; e.bossT = 3.4f; e.gap = 0.7f; e.exposed = 0; w.audio.PlayAt(SFX_BOLT, e.body.pos, 1, 60, 0.6f); }
        break;
    case 1: // sweeping fire: tracks slowly, so running sideways works
        Face(e, p.Eye() - V3(0, 0.3f, 0), dt, 1.5f); if (e.repath <= 0) { GoTo(e, w, p.body.pos); e.repath = 1; } Follow(e, w, 1.1f, dt); e.gap -= dt;
        if (e.gap <= 0) { e.gap = a.shotGap; e.exposed += a.shotGap; Shoot(e, w, a.spread * Mix(1.8f, 0.8f, Sat(e.exposed / 2)), a.damage, SFX_ROTARY); }
        if (e.bossT <= 0) { e.bossMode = d < 9 ? 2 : 0; e.bossT = e.bossMode == 2 ? 0.95f : 1.4f - 0.3f * e.bossPhase; }
        break;
    case 2: // ground slam: telegraphed, leaves the furnace exposed
        Follow(e, w, 0, dt); Face(e, p.Eye(), dt, 2); e.slam = Sat(1 - e.bossT / 0.95f);
        if (e.bossT <= 0) { e.slam = 0; w.Shockwave(e.body.pos, 11, 13); w.fx.Explosion(e.body.pos + V3(0, 0.3f, 0) + e.aim * 1.2f, 0.7f); w.audio.PlayAt(SFX_EXPLOSION, e.body.pos, 0.9f, 80, 0.8f); w.camera.Shake(0.5f); e.stagger = 3.0f - 0.4f * e.bossPhase; e.bossMode = 0; e.bossT = 1.2f; }
        break;
    }
}
static void Lorne(Enemy& e, World& w, Squad& s, float dt) {
    const Archetype& a = TypeOf(e.type); Player& p = w.player; float hp = e.hp / a.hp, d = DistXZ(e.body.pos, p.body.pos); auto& per = w.level.perches;
    auto vanish = [&](bool rush) {
        for (int i = 0; i < 26; i++) w.fx.Smoke(e.body.pos + V3(RR(-1, 1), RR(0.1f, 1.9f), RR(-1, 1)), 1.6f, {214, 218, 222, 220}, 2.6f); w.audio.PlayAt(SFX_SMOKE, e.body.pos, 1, 60); w.smokes.push_back({e.body.pos, 2.5f});
        if (rush || per.empty()) return;
        int best = 0; float bs = -1e9f; for (int i = 0; i < (int)per.size(); i++) { float q = RR(0, 14) + (Dist(per[i], e.body.pos) > 6 ? 20 : 0) + std::min(24.0f, DistXZ(per[i], p.body.pos)); if (q > bs) { bs = q; best = i; } }
        e.body.pos = e.lastPos = per[best]; e.body.vel = {}; e.body.grounded = false; e.path.clear(); e.sees = false; e.seenT = 1; for (int i = 0; i < 10; i++) w.fx.Smoke(e.body.pos + V3(0, 1, 0), 1.2f, {214, 218, 222, 200}, 1.5f);
    };
    if (e.bossPhase == 0 && hp < 0.66f) { e.bossPhase = 1; Summon(w, 90); vanish(false); e.bossMode = 0; e.gap = 1.2f; w.mission.Say(Speaker::Lorne, "You keep making me count, stranger."); }
    if (e.bossPhase == 1 && hp < 0.33f) { e.bossPhase = 2; Summon(w, 91); vanish(false); e.bossMode = 0; e.gap = 1.0f; w.mission.Say(Speaker::Lorne, "Ten. Nine. Why do I know that? Why do I know that?"); }
    if (e.bossMode == 2) { // close assault
        e.stationary = false; Face(e, p.Eye() - V3(0, 0.3f, 0), dt, 8); if (e.repath <= 0) { Vector3 off = V3(RR(-5, 5), 0, RR(-5, 5)); GoTo(e, w, p.body.pos + off); e.repath = 0.7f; } Follow(e, w, a.speed, dt);
        e.gap -= dt; if (e.gap <= 0 && e.sees) { Shoot(e, w, 3.0f, 7, SFX_SMG); e.gap = (e.burst-- > 0) ? 0.075f : 0.7f; if (e.burst < 0) e.burst = 7; }
        e.bossT -= dt; if (e.bossT <= 0) { vanish(false); e.bossMode = 0; e.gap = 1.0f; }
        return;
    }
    Follow(e, w, 0, dt); Face(e, e.sees ? p.Eye() - V3(0, 0.2f, 0) : s.known + V3(0, 1, 0), dt, 6); e.gap -= dt; if (e.sees || d < 60) s.known = p.body.pos;
    if (e.glint < 0) { if (e.gap <= 0 && e.sees) { e.glint = 0; w.audio.PlayAt(SFX_GLINT, e.Eye(), 1, 140); } else if (e.gap < -4) { vanish(false); e.gap = 1; } }
    else {
        e.glint += dt; float T = 1.45f - 0.22f * e.bossPhase; Vector3 m = XformPoint(w.weapons.Get(W_SNIPER).muzzle, e.pose.weapon); RayHit h = w.level.world.Raycast(m, e.aim, 140, C_SHOT);
        w.fx.Laser(m, h.pos, {90, 230, 255, (unsigned char)(50 + 170 * Sat(e.glint / T))}, 0.008f); w.fx.Flare(m, 0.3f + 0.7f * Sat(e.glint / T), {190, 240, 255, 255}, 5);
        if (e.glint > T) { Shoot(e, w, a.spread + p.moveSpeed * 0.15f, a.damage, SFX_SNIPER); e.glint = -1; e.shotsLeft = (e.shotsLeft + 1) % 3; if (e.shotsLeft == 0) { bool rush = e.bossPhase > 0 && GRng().Chance(0.6f); vanish(rush); if (rush) { e.bossMode = 2; e.bossT = 6; e.burst = 7; Vector3 q; if (w.level.nav.Nearest(p.body.pos + V3(RR(-9, 9), 0, RR(-9, 9)), q, 9)) { e.body.pos = e.lastPos = q; } } } e.gap = 1.0f - 0.2f * e.bossPhase; }
    }
    if (d < 5 && e.bossMode == 0) { e.bossMode = 2; e.bossT = 4; e.burst = 7; }
}
static void Roe(Enemy& e, World& w, Squad&, float dt) {
    const Archetype& a = TypeOf(e.type); Player& p = w.player; float hp = e.hp / a.hp, d = DistXZ(e.body.pos, p.body.pos);
    // Shield holds while any resonator (explosive prop) of the current phase stands.
    int alive = 0; for (auto& b : w.level.barrels) if (!b.dead) alive++;
    int gate = e.bossPhase == 0 ? 4 : e.bossPhase == 1 ? 2 : 0; bool wanted = (e.bossPhase == 0 && alive > 2) || (e.bossPhase == 1 && alive > 0); (void)gate;
    if (wanted) e.shield = 1; else if (e.shield > 0) { e.shield = 0; e.stagger = 5; w.audio.PlayAt(SFX_BREAK, e.body.pos, 1, 120, 0.7f); w.camera.Shake(0.4f); w.mission.Say(Speaker::Ansa, e.bossPhase == 0 ? "His shield is down!" : "Down again. Now!"); }
    if (e.bossPhase == 0 && hp < 0.55f) { e.bossPhase = 1; e.stagger = 0; Summon(w, 90); w.mission.Say(Speaker::Roe, "Three daughters, Sergeant. I can still hear the youngest laugh. That is the price of being the one who remembers."); }
    if (e.bossPhase == 1 && hp < 0.25f) { e.bossPhase = 2; e.stagger = 0; Summon(w, 91); w.mission.Say(Speaker::Roe, "Then ring it yourself! Tell them all what you did!"); }
    if (e.bossPhase == 1 && e.shield > 0 && hp < 0.55f) e.hp = std::max(e.hp, a.hp * 0.3f);
    if (e.shield > 0) { float t = w.time; for (auto& b : w.level.barrels) if (!b.dead) w.fx.Laser(b.pos + V3(0, 1.3f, 0), e.pose.neck, {255, 180, 80, (unsigned char)(70 + 40 * sinf(t * 9))}, 0.03f); w.fx.Flare(e.pose.neck, 1.6f, {255, 180, 90, 120}, 1); }
    e.stagger = std::max(0.0f, e.stagger - dt); e.crouchWant = e.stagger > 0 ? 0.7f : 0; if (e.stagger > 0) { Follow(e, w, 0, dt); return; }
    e.bossT -= dt;
    switch (e.bossMode) {
    case 0:
        Face(e, p.Eye() - V3(0, 0.3f, 0), dt, 4); if (e.repath <= 0) { Vector3 q = p.body.pos + Norm(Flat(e.body.pos - p.body.pos)) * a.prefer; GoTo(e, w, q + V3(RR(-4, 4), 0, RR(-4, 4))); e.repath = 1.4f; } Follow(e, w, a.speed, dt);
        e.gap -= dt; if (e.gap <= 0 && e.sees) { if (e.burst <= 0) e.burst = GRng().I(a.burstMin, a.burstMax); Shoot(e, w, a.spread, a.damage, SFX_BURST); e.gap = --e.burst > 0 ? a.shotGap : 1.1f - 0.25f * e.bossPhase; }
        if (e.bossT <= 0) { e.bossMode = 1; e.bossT = 1.15f; w.audio.PlayAt(SFX_BELL, e.body.pos, 1, 120, 0.6f); }
        break;
    case 1: // resonance: rings along the floor, jump them
        Follow(e, w, 0, dt); Face(e, p.Eye(), dt, 3); e.slam = Sat(1 - e.bossT / 1.15f); w.fx.Flare(e.pose.neck, 1 + 2 * e.slam, {255, 200, 120, 200}, 3);
        if (e.bossT <= 0) { e.slam = 0; w.Shockwave(e.body.pos, 12 + 2.0f * e.bossPhase, 40); w.camera.Shake(0.35f); e.burst = 0; if (++e.patrolAt % (e.bossPhase + 1) == 0) { e.bossMode = 0; e.bossT = RR(5, 7) - e.bossPhase; } else e.bossT = 1.15f; }
        break;
    }
    (void)d;
}
void UpdateBoss(Enemy& e, World& w, Squad& s, float dt) {
    e.stateT += dt; e.repath -= dt; s.known = w.player.body.pos; s.knownAge = 0;
    if (e.type == EnemyType::BossEke) Eke(e, w, s, dt); else if (e.type == EnemyType::BossLorne) Lorne(e, w, s, dt); else Roe(e, w, s, dt);
}
} // namespace EnemyAI
