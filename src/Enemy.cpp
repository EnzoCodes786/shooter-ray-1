#include "Enemy.h"
#include "EnemyAI.h"
#include "World.h"

static const Archetype kTypes[] = {
    // name, hp, armour, speed, height, bulk, weapon, damage, burst, gap, spread, view, prefer, sound
    {"Infantry", 90, 0, 3.7f, 1.0f, 1.0f, W_RIFLE, 8, 3, 5, 0.105f, 2.9f, 44, 15, SFX_RIFLE},
    {"Heavy", 210, 190, 2.3f, 1.13f, 1.38f, -1, 4.5f, 14, 26, 0.075f, 4.2f, 38, 11, SFX_ROTARY},
    {"Marksman", 80, 0, 3.2f, 1.0f, 1.0f, W_SNIPER, 46, 1, 1, 2.8f, 0.45f, 95, 45, SFX_SNIPER},
    {"Squad leader", 130, 50, 3.8f, 1.04f, 1.05f, W_BURST, 10, 3, 3, 0.07f, 1.9f, 50, 18, SFX_BURST},
    {"Elite", 135, 70, 4.7f, 1.03f, 1.08f, W_SMG, 8, 6, 9, 0.07f, 2.4f, 48, 9, SFX_SMG},
    {"WARDEN-COLONEL EKE", 1100, 500, 2.9f, 1.3f, 1.6f, -1, 4.5f, 24, 40, 0.065f, 3.6f, 90, 10, SFX_ROTARY},
    {"CAPTAIN LORNE", 700, 120, 5.4f, 1.03f, 1.0f, W_SNIPER, 44, 1, 1, 1.4f, 0.2f, 120, 30, SFX_SNIPER},
    {"HALDEN ROE, THE BELLWRIGHT", 1500, 350, 3.4f, 1.42f, 1.35f, W_BURST, 9, 6, 9, 0.09f, 2.2f, 120, 12, SFX_HEAVY},
};
const Archetype& TypeOf(EnemyType t) { return kTypes[(int)t]; }

// The weapon hierarchy. Recruits start with pistols and submachine guns; rifles, burst rifles and automatic shotguns come later.
// Leaders carry the better rifle of their time, elites the best close weapons, heavies a machine gun and then the rotary gun.
static EnemyGun MakeGun(int id) {
    switch (id) {
    case W_PISTOL: return {id, 9, 2, 3, 0.28f, 3.0f, 1, 13, SFX_PISTOL};
    case W_SMG: return {id, 6.5f, 4, 6, 0.085f, 3.3f, 1, 11, SFX_SMG};
    case W_WASP: return {id, 7, 6, 9, 0.075f, 2.5f, 1, 10, SFX_SUPPRESSED};
    case W_SHOTGUN: return {id, 4.5f, 1, 2, 0.95f, 5.0f, 6, 8, SFX_SHOTGUN};
    case W_MAGPIE: return {id, 3.4f, 2, 3, 0.34f, 5.5f, 6, 8, SFX_AUTOSHOT};
    case W_BURST: return {id, 10, 3, 3, 0.07f, 2.1f, 1, 17, SFX_BURST};
    case W_DMR: return {id, 20, 1, 2, 0.45f, 1.1f, 1, 24, SFX_DMR};
    case W_LMG: return {id, 6.5f, 10, 16, 0.095f, 3.2f, 1, 13, SFX_LMG};
    default: return {W_RIFLE, 8, 3, 5, 0.105f, 2.9f, 1, 15, SFX_RIFLE};
    }
}
static EnemyGun GunFor(EnemyType t, int tier, int seed) {
    const Archetype& a = TypeOf(t); EnemyGun own{a.weapon, a.damage, a.burstMin, a.burstMax, a.shotGap, a.spread, 1, a.prefer, a.shot}; Rng r((uint32_t)(seed + 7) * 977u + (uint32_t)tier); for (int i = 0; i < 3; i++) r.Next();
    // Three choices per tier; the first is the most common.
    static const int infantry[8][3] = {{W_PISTOL, W_PISTOL, W_SMG}, {W_SMG, W_PISTOL, W_SMG}, {W_SMG, W_SHOTGUN, W_RIFLE}, {W_RIFLE, W_SMG, W_SHOTGUN}, {W_RIFLE, W_SMG, W_SHOTGUN}, {W_RIFLE, W_BURST, W_SHOTGUN}, {W_RIFLE, W_BURST, W_MAGPIE}, {W_BURST, W_RIFLE, W_MAGPIE}};
    static const int leader[8] = {W_SMG, W_RIFLE, W_RIFLE, W_BURST, W_BURST, W_BURST, W_DMR, W_DMR};
    static const int elite[8][3] = {{W_SMG, W_SMG, W_WASP}, {W_WASP, W_SMG, W_SMG}, {W_WASP, W_SMG, W_SHOTGUN}, {W_WASP, W_SHOTGUN, W_RIFLE}, {W_WASP, W_MAGPIE, W_BURST}, {W_WASP, W_MAGPIE, W_BURST}, {W_MAGPIE, W_LMG, W_BURST}, {W_LMG, W_MAGPIE, W_BURST}};
    tier = std::clamp(tier, 1, 8); float c = r.F(); int k = c < 0.55f ? 0 : c < 0.82f ? 1 : 2; EnemyGun g = own;
    if (t == EnemyType::Infantry) g = MakeGun(infantry[tier - 1][k]); else if (t == EnemyType::Leader) g = MakeGun(leader[tier - 1]); else if (t == EnemyType::Elite) g = MakeGun(elite[tier - 1][k]);
    else if (t == EnemyType::Heavy && tier <= 4) { g = MakeGun(W_LMG); g.damage = 5.5f; g.burstMin = 12; g.burstMax = 20; g.spread = 3.9f; g.prefer = a.prefer; }
    if (t == EnemyType::Leader || t == EnemyType::Elite) g.spread *= 0.85f; // better trained
    return g;
}

void EnemyManager::Load() {
    for (int f = 0; f < 3; f++) for (int t = 0; t < 5; t++) models[{t, f}].Build((EnemyType)t, (Faction)f);
    for (int t = 5; t < 8; t++) models[{t, 0}].Build((EnemyType)t, Faction::Provost);
}
void EnemyManager::Unload() { for (auto& [k, m] : models) m.Unload(); models.clear(); }
const CharacterModel& EnemyManager::ModelFor(const Enemy& e) { return models[{(int)e.type, e.Boss() ? 0 : (int)e.faction}]; }
void EnemyManager::Clear() { for (auto& e : pool) e.active = false; squads.clear(); shooters = 0; }

Enemy* EnemyManager::Spawn(const EnemySpawn& s, int index) {
    Enemy* slot = nullptr;
    for (auto& e : pool) if (!e.active) { slot = &e; break; }
    if (!slot) { float old = 0; for (auto& e : pool) if (e.dead && e.deadTime > old) { old = e.deadTime; slot = &e; } } // reuse the oldest body
    if (!slot) return nullptr;
    *slot = Enemy{};
    Enemy& e = *slot; const Archetype& a = TypeOf(s.type);
    e.active = true; e.spawn = index; e.type = s.type; e.faction = s.faction; e.group = s.group; e.patrol = s.patrol; e.yaw = e.wantYaw = s.yaw; e.home = s.pos;
    e.body.pos = e.lastPos = s.pos; e.body.height = 1.75f * a.height; e.body.radius = 0.3f * std::max(1.0f, a.bulk * 0.95f);
    e.hp = a.hp; e.armor = a.armor; e.gun = GunFor(s.type, tier, index); e.shotsLeft = e.Boss() ? 24 : e.gun.weapon < 0 ? 70 : Def(e.gun.weapon).mag; e.senseT = GRng().F() * 0.2f; e.phase = GRng().R(0, 6);
    e.stationary = s.type == EnemyType::Sniper;
    Squad& q = squads[s.group]; q.alive++; q.total++; if (s.type == EnemyType::Leader) q.leader = q.hadLeader = true;
    if (s.alerted) { e.state = AIState::Combat; q.aware = true; e.detect = 1; }
    if (e.Boss()) { e.state = AIState::Combat; e.detect = 1; q.aware = true; }
    return slot;
}

void EnemyManager::Step(World& w, float dt) {
    // Squad knowledge first, so everybody decides on the same picture.
    for (auto& [g, s] : squads) { s.knownAge += dt; s.shoutT -= dt; }
    bool choirSees = false; Vector3 cp{};
    for (auto& e : pool) if (e.active && !e.dead) {
        EnemyAI::Sense(e, w, squads[e.group], dt);
        if (e.faction == Faction::Choir && e.sees && e.detect >= 1) { choirSees = true; cp = w.player.body.pos; }
    }
    if (choirSees) for (auto& e : pool) if (e.active && !e.dead && e.faction == Faction::Choir && Dist(e.body.pos, cp) < 45) { Squad& s = squads[e.group]; s.known = cp; s.knownAge = 0; s.aware = true; if (e.state == AIState::Patrol) { e.state = AIState::Combat; e.stateT = 0; } }
    shooters = 0;
    for (auto& e : pool) if (e.active && !e.dead && e.tactic == Tactic::Peek && e.state == AIState::Combat) shooters++;
    for (auto& e : pool) {
        if (!e.active) continue;
        if (e.dead) { e.deadTime += dt; e.rag.Update(e.pose, w.level.world, dt, TypeOf(e.type).height); if (e.deadTime > 45) e.active = false; continue; }
        // Distant, unaware enemies think at a quarter of the rate.
        if (e.Boss()) EnemyAI::UpdateBoss(e, w, squads[e.group], dt); else EnemyAI::Update(e, w, squads[e.group], dt);
        // Keep bodies apart.
        for (auto& o : pool) if (&o != &e && o.active && !o.dead) {
            Vector3 d = Flat(e.body.pos - o.body.pos); float l = Len(d);
            if (l < 0.9f && l > 0.01f && !e.stationary) { e.body.vel.x += d.x / l * (0.9f - l) * 6; e.body.vel.z += d.z / l * (0.9f - l) * 6; }
        }
        e.body.vel.y -= 17 * dt; if (!e.stationary || !e.body.grounded) w.level.world.Move(e.body, dt);
        if (e.body.pos.y < w.level.killY) Damage(w, e, 99999, 1, {0, -1, 0}, e.body.pos, false);
        float sp = Len(Flat(e.body.vel)); e.phase += sp * dt * 2.0f / TypeOf(e.type).height; e.stepD += sp * dt;
        if (e.stepD > 1.7f) { e.stepD = 0; Surface s = S_STONE; w.level.world.GroundHeight(e.body.pos.x, e.body.pos.z, e.body.pos.y + 0.1f, &s); w.audio.Footstep(s, e.body.pos, e.type == EnemyType::Heavy || e.Boss() ? 0.9f : 0.5f, false); }
    }
}
void EnemyManager::Animate(World& w, float dt) {
    for (auto& e : pool) {
        if (!e.active) continue;
        const Archetype& a = TypeOf(e.type);
        if (!e.dead) {
            e.flinch = Damp(e.flinch, 0, 7, dt); e.crouch = Damp(e.crouch, e.crouchWant, 9, dt);
            bool fight = e.state == AIState::Combat || e.state == AIState::Evade; e.aimAmt = Damp(e.aimAmt, fight && e.reload <= 0 ? 1.0f : e.state == AIState::Investigate || e.state == AIState::Search ? 0.55f : 0.0f, 8, dt);
            AnimInput in; in.pos = e.body.pos; in.vel = e.body.vel; in.yaw = e.yaw; in.height = a.height; in.bulk = a.bulk; in.aim = e.aim; in.aimAmt = e.aimAmt; in.crouch = e.crouch; in.phase = e.phase; in.flinch = e.flinch + e.stagger * 0.8f; in.time = w.time + e.phase; in.reload = e.reload > 0 ? Sat(e.reload / 2.2f) : 0.0f; in.recoil = e.recoil; in.hit = e.hitDir; in.burn = Sat(e.burn); in.alert = e.state == AIState::Patrol ? 0.0f : 1.0f; Vector3 acc = Flat(e.body.vel - e.prevVel) * (1 / std::max(dt, 0.001f)); e.prevVel = e.body.vel; float al = Len(acc); if (al > 14) acc = acc * (14 / al); e.accel = Damp(e.accel, acc, 7, dt); in.accel = e.accel; e.recoil = Damp(e.recoil, 0, 13, dt); e.hitDir = Damp(e.hitDir, V3(0, 0, 0), 5, dt); in.slam = e.slam; in.hipFire = a.weapon < 0;
            in.gripFore = e.gun.weapon < 0 ? V3(-0.05f, 0.12f, -0.18f) : w.weapons.Get(e.gun.weapon).fore;
            CharacterModel::Animate(in, e.pose);
        }
        CharacterModel::Bones(e.pose, e.bones, a.height);
    }
}
void EnemyManager::Submit(Renderer& r, const WeaponLibrary& lib, float) {
    for (auto& e : pool) {
        if (!e.active) continue;
        float glow = e.dead ? std::max(0.0f, 1 - e.deadTime * 1.5f) : 1; if (e.type == EnemyType::BossEke && !e.dead) glow = e.stagger > 0 ? 3.0f : 0.8f; if (e.type == EnemyType::BossRoe && e.shield > 0) glow = 2.4f;
        ModelFor(e).Submit(r, e.bones, e.dead ? e.pose.pelvis - V3(0, 0.6f, 0) : e.body.pos, glow, TypeOf(e.type).height);
        if (!e.dead) { bool sm = e.type == EnemyType::BossLorne && e.bossMode == 2; lib.SubmitWorld(r, sm ? W_SMG : e.gun.weapon, e.pose.weapon); }
    }
}

static bool RaySphere(Vector3 o, Vector3 d, Vector3 c, float r, float& t) { Vector3 m = o - c; float b = Dot(m, d), q = Dot(m, m) - r * r; if (q > 0 && b > 0) return false; float h = b * b - q; if (h < 0) return false; t = std::max(0.0f, -b - sqrtf(h)); return true; }
static bool RayCapsule(Vector3 o, Vector3 d, Vector3 a, Vector3 b, float r, float& t) { // sampled spheres are ample for body parts
    bool hit = false; float best = 1e9f; int n = std::max(1, (int)(Dist(a, b) / (r * 0.7f)));
    for (int i = 0; i <= n; i++) { float k; if (RaySphere(o, d, Mix(a, b, (float)i / n), r, k) && k < best) { best = k; hit = true; } }
    t = best; return hit;
}
EnemyHit EnemyManager::Raycast(Vector3 o, Vector3 d, float mx) const {
    EnemyHit h; h.dist = mx;
    for (auto& e : pool) {
        if (!e.active || e.dead) continue;
        const Archetype& a = TypeOf(e.type); float H = a.height, t;
        if (!RaySphere(o, d, e.body.pos + V3(0, 0.95f * H, 0), 1.25f * H, t) || t > h.dist) continue;
        const Pose& p = e.pose; auto take = [&](bool head, bool limb) { if (t < h.dist) { h.dist = t; h.e = const_cast<Enemy*>(&e); h.head = head; h.limb = limb; } };
        if (RaySphere(o, d, p.head + V3(0, 0.02f, 0), 0.145f * H, t)) take(true, false);
        if (RayCapsule(o, d, p.pelvis, p.neck - V3(0, 0.08f, 0), 0.2f * a.bulk * H, t)) take(false, false);
        for (int k = 0; k < 2; k++) { if (RayCapsule(o, d, p.hip[k], p.knee[k], 0.09f * H, t)) take(false, true); if (RayCapsule(o, d, p.knee[k], p.foot[k], 0.075f * H, t)) take(false, true); if (RayCapsule(o, d, p.shoulder[k], p.elbow[k], 0.07f * H, t)) take(false, true); }
    }
    if (h.e) { h.pos = o + d * h.dist; h.back = Dot(DirFromAngles(h.e->yaw, 0), d) > 0.35f; }
    return h;
}
void EnemyManager::Damage(World& w, Enemy& e, float dmg, float pierce, Vector3 dir, Vector3 at, bool head, bool back) {
    if (e.dead || !e.active) return;
    if (e.type == EnemyType::BossRoe && e.shield > 0) { w.fx.Sparks(at, Neg(dir), 6, {255, 200, 110, 255}); w.audio.PlayAt(SFX_ARMOR, at, 0.5f, 40, 0.7f); return; }
    if (e.type == EnemyType::BossEke) { if (back || e.stagger > 0) { dmg *= 2.4f; pierce = 1; } else dmg *= 0.75f; }
    { float t = Mix(0.85f, 1.35f, w.Stage()); dmg /= e.Boss() ? Mix(1, t, 0.5f) : t; } // tougher in every mission; bosses, already long fights, half as much
    e.hitDir = Norm(Flat(dir) + V3(0, 0.001f, 0));
    float soak = std::min(e.armor, dmg * 0.7f * (1 - pierce)); e.armor -= soak; e.hp -= dmg - soak;
    if (soak > 0 && !e.Boss()) w.fx.Sparks(at, Neg(dir), 3);
    if (e.type < EnemyType::Heavy || e.type == EnemyType::Leader || e.type == EnemyType::Elite) e.flinch = std::min(1.2f, e.flinch + dmg / 60);
    Squad& s = squads[e.group]; s.known = w.player.body.pos; if (!w.quiet || e.hp > 0) { s.knownAge = 0; if (!s.aware) AlertGroup(w, e.group, s.known); } // a silent kill warns nobody
    e.detect = 1; if (e.state != AIState::Combat && e.state != AIState::Evade && e.state != AIState::Retreat) { e.state = AIState::Combat; e.tactic = Tactic::Think; e.stateT = 0; }
    if (e.tactic == Tactic::Peek && dmg > 20 && !e.Boss() && e.type != EnemyType::Heavy && GRng().Chance(0.45f)) { e.tactic = Tactic::InCover; e.tacticT = 0; e.gap = GRng().R(0.6f, 1.4f); } // suppressed
    if (e.hp > 0) return;
    e.dead = true; e.state = AIState::Dead; e.deadTime = 0; w.kills++;
    { // points: by rank, more for a head shot and for a silent kill
        static const int worth[] = {10, 35, 20, 25, 25, 250, 250, 400}; int n = w.Earn(worth[(int)e.type] + (head ? 5 : 0) + (w.quiet ? 5 : 0)); w.Feed(TextFormat("%s%s  +%d", TypeOf(e.type).name, head ? ", head shot" : "", n), true);
    }
    { // the weapon leaves the hands and falls where the player can take it
        int id = e.gun.weapon >= 0 ? e.gun.weapon : W_LMG; auto& items = w.level.items; int lying = 0, oldest = -1; for (int i = 0; i < (int)items.size(); i++) if (items[i].dropped && !items[i].used) { lying++; if (oldest < 0) oldest = i; }
        if (lying >= 14) items[oldest].used = true; // few enough to stay cheap
        if (items.size() < 600) {
            Interactable it{ItemKind::Weapon, V3(e.pose.weapon.m12, e.pose.weapon.m13, e.pose.weapon.m14)}; if (Dist(it.pos, e.body.pos) > 3 || !w.level.world.Clear(e.Eye(), it.pos, C_SHOT)) it.pos = e.body.pos + V3(0, 1.1f, 0);
            it.yaw = e.yaw + GRng().R(-1, 1); it.value = id; it.prompt = "Take weapon"; it.dropped = it.falling = true; it.vel = e.body.vel * 0.5f + Norm(dir) * GRng().R(0.6f, 1.6f) + V3(GRng().R(-0.6f, 0.6f), GRng().R(1.4f, 2.4f), GRng().R(-0.6f, 0.6f)); items.push_back(it);
        }
    }
    e.rag.Start(e.pose, e.body.vel, Norm(dir) * std::min(7.0f, 1.5f + dmg * 0.045f) + V3(0, 0.8f, 0), at);
    s.alive--; if (e.type == EnemyType::Leader) { s.leader = false; for (auto& o : pool) if (o.active && !o.dead && o.group == e.group) { o.flinch = 0.8f; o.barkT = 0.3f; if (o.tactic == Tactic::Peek) o.tactic = Tactic::Think; } }
    w.audio.Bark(e.faction == Faction::Choir ? (int)Speaker::Lorne : e.faction == Faction::Ashcoat ? (int)Speaker::Ashcoat : (int)Speaker::Provost, e.body.pos);
    w.mission.OnEnemyDead(e.spawn, e.group);
    if (GRng().Chance(0.45f) && !e.Boss() && w.level.items.size() < 400) { Interactable it{ItemKind::Ammo, e.body.pos + V3(0, 0.02f, 0)}; it.prompt = "Take ammunition"; it.value = -1; w.level.items.push_back(it); }
}
void EnemyManager::AlertGroup(World& w, int g, Vector3 p) {
    Squad& s = squads[g]; s.aware = true; s.known = p; s.knownAge = 0;
    for (auto& e : pool) if (e.active && !e.dead && e.group == g && (e.state == AIState::Patrol || e.state == AIState::Investigate || e.state == AIState::Search)) { e.state = AIState::Combat; e.tactic = Tactic::Think; e.stateT = 0; e.thinkT = GRng().R(0.1f, 0.7f); e.detect = 1; }
    if (s.shoutT <= 0) { s.shoutT = 5; for (auto& e : pool) if (e.active && !e.dead && e.group == g) { w.audio.Bark(e.faction == Faction::Choir ? (int)Speaker::Lorne : e.faction == Faction::Ashcoat ? (int)Speaker::Ashcoat : (int)Speaker::Provost, e.body.pos); break; } }
}
void EnemyManager::Noise(World&, Vector3 p, float r, bool danger) {
    if (r <= 0) return;
    for (auto& e : pool) {
        if (!e.active || e.dead || Dist(e.body.pos, p) > r) continue;
        if (e.state == AIState::Patrol || e.state == AIState::Search || (e.state == AIState::Investigate && danger)) {
            Squad& s = squads[e.group]; s.known = p; if (danger) { s.aware = true; s.knownAge = std::min(s.knownAge, 3.0f); }
            if (e.state != AIState::Investigate) { e.state = AIState::Investigate; e.stateT = 0; e.path.clear(); e.goal = p; e.thinkT = GRng().R(0.3f, 0.9f); }
            e.detect = std::max(e.detect, danger ? 0.6f : 0.35f);
        } else if (e.state == AIState::Combat && danger) squads[e.group].known = Mix(squads[e.group].known, p, 0.5f);
    }
}
int EnemyManager::Alive(int g) const { int n = 0; for (auto& e : pool) if (e.active && !e.dead && (g < 0 || e.group == g)) n++; return n; }
bool EnemyManager::AnyFighting() const { for (auto& e : pool) if (e.active && !e.dead && (e.state == AIState::Combat || e.state == AIState::Evade)) return true; return false; }
float EnemyManager::Awareness() const { float m = 0; for (auto& e : pool) if (e.active && !e.dead) m = std::max(m, e.detect); return m; }
Enemy* EnemyManager::Boss() { for (auto& e : pool) if (e.active && e.Boss() && !e.dead) return &e; return nullptr; }
