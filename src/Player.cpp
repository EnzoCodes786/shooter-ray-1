#include "Player.h"
#include "AudioManager.h"

const UpgradeInfo kUpgrades[UP_COUNT] = {
    {"Vitality", "+20 maximum health"}, {"Plating", "+20 maximum armour"}, {"Steady Hands", "-15% recoil and sway"},
    {"Quick Hands", "+15% reload speed"}, {"Deep Pockets", "+25% ammunition, +1 grenade"}, {"Light Step", "-20% noise, +4% speed"}};

void Player::Spawn(Vector3 p, float y) {
    body = {}; body.pos = prevPos = p; yaw = y; pitch = 0; body.height = 1.78f;
    crouch = sprintAmt = ads = 0; dead = false; deadTime = 0; hurtFlash = 0; sinceHurt = 99; marks.clear();
    recoil = recoilVel = {}; melee = throwT = -1; stepSmooth = landDip = 0; swayP = swayR = kickP = kickR = {}; inspectT = -1; arms.charge = 0; arms.CancelReload(); arms.cur = arms.want; arms.swap = 1; arms.burstLeft = 0;
}
void Player::ApplyUpgrades() {
    arms.reloadSpeed = 1 + 0.15f * upgrades[UP_QUICK];
    arms.reserveScale = 1 + 0.25f * upgrades[UP_POCKETS];
}
void Player::Look(const Input& in, float dt, float) {
    yaw = WrapAngle(yaw + in.look.x); pitch = std::clamp(pitch - in.look.y, -1.5f, 1.5f);
    swayVel.x = Damp(swayVel.x, in.look.x / std::max(dt, 0.001f), 12, dt); swayVel.y = Damp(swayVel.y, in.look.y / std::max(dt, 0.001f), 12, dt);
}
float Player::NoiseRadius() const {
    if (!body.grounded || moveSpeed < 0.6f) return 0;
    return (crouch > 0.5f ? 2.2f : sprintAmt > 0.5f ? 14.0f : 7.5f) * (1 - 0.2f * upgrades[UP_LIGHT]);
}
float Player::Spread() const {
    const WeaponDef& d = Def(arms.cur);
    float s = Mix(d.hipSpread, d.adsSpread, ads) + arms.bloom * (1 - ads * 0.6f);
    s += moveSpeed * 0.16f * (1 - ads * 0.7f) + (body.grounded ? 0 : 1.8f);
    return s * Mix(1.0f, 0.75f, crouch) * Mix(0.85f, 0.7f, ads);
}

void Player::Step(const Input& in, const CollisionWorld& w, float dt, AudioManager& audio) {
    prevPos = body.pos;
    if (dead) { body.vel.x = body.vel.z = 0; body.vel.y -= 19 * dt; w.Move(body, dt); return; }
    // Crouching. Standing up needs head room.
    bool wantC = in.crouch;
    if (!wantC && crouch > 0.05f) { Vector3 p = body.pos; if (w.Overlaps({{p.x - 0.3f, p.y + 1.1f, p.z - 0.3f}, {p.x + 0.3f, p.y + 1.8f, p.z + 0.3f}}, C_MOVE)) wantC = true; }
    crouch = Approach(crouch, wantC ? 1.0f : 0.0f, dt * 6.5f);
    body.height = Mix(1.78f, 1.12f, crouch);

    Vector3 f = DirFromAngles(yaw, 0), r{-f.z, 0, f.x};
    Vector3 wish = f * in.move.y + r * in.move.x; float wl = Len(wish); if (wl > 1) wish = wish * (1 / wl);
    bool sprint = in.sprint && in.move.y > 0.4f && crouch < 0.3f && !in.aim && arms.reloadT < 0 && melee < 0;
    sprintAmt = Approach(sprintAmt, sprint && wl > 0.1f ? 1.0f : 0.0f, dt * 5);
    float speed = Mix(Mix(4.3f, 6.8f, sprintAmt), 2.2f, crouch) * Mix(1, 0.62f, ads) * Def(arms.cur).weight * (1 + 0.04f * upgrades[UP_LIGHT]);
    Vector3 v = Flat(body.vel), target = wish * speed;
    float accel = body.grounded ? (wl > 0.1f ? 46.0f : 38.0f) : 11.0f;
    Vector3 dv = target - v; float dl = Len(dv), mx = accel * dt;
    v = dl <= mx ? target : v + dv * (mx / dl);
    body.vel.x = v.x; body.vel.z = v.z;

    coyote = body.grounded ? 0.1f : coyote - dt;
    jumpBuf = in.jump ? 0.12f : jumpBuf - dt;
    if (jumpBuf > 0 && coyote > 0 && crouch < 0.6f) { body.vel.y = 6.1f; body.grounded = false; jumpBuf = coyote = 0; }
    body.vel.y = std::max(body.vel.y - 17.5f * dt, -40.0f);
    float fall = body.vel.y; bool was = body.grounded; Vector3 before = body.pos;
    w.Move(body, dt);
    // The camera catches up with stairs smoothly.
    if (fabsf(body.stepped) > 0.02f) stepSmooth = std::clamp(stepSmooth + body.stepped, -0.5f, 0.5f);
    stepSmooth = Damp(stepSmooth, 0, 13, dt);
    if (!was && body.grounded && fall < -3.5f) {
        landDip = std::min(0.22f, -fall * 0.017f); audio.Play(SFX_LAND, Sat(-fall / 12));
        if (fall < -13.5f) Hurt((-fall - 13.5f) * 11, body.pos, audio);
    }
    moveSpeed = DistXZ(before, body.pos) / dt;
    if (body.grounded) {
        float d = moveSpeed * dt; bobPhase += d * (crouch > 0.5f ? 2.4f : sprintAmt > 0.5f ? 1.55f : 1.95f); stepDist += d;
        if (stepDist > (sprintAmt > 0.5f ? 2.0f : 1.6f)) { stepDist = 0; foot ^= 1; Surface s = S_STONE; w.GroundHeight(body.pos.x, body.pos.z, body.pos.y + 0.1f, &s); audio.Footstep(s, body.pos, crouch > 0.5f ? 0.12f : sprintAmt > 0.5f ? 0.5f : 0.3f, true); }
    }
}

void Player::Animate(const Input& in, float dt) {
    const WeaponDef& d = Def(arms.cur);
    bool can = in.aim && arms.reloadT < 0 && !arms.Busy() && sprintAmt < 0.6f && melee < 0 && throwT < 0 && !dead;
    ads = Approach(ads, can ? 1.0f : 0.0f, dt / (d.adsTime * 0.78f));
    landDip = Damp(landDip, 0, 9, dt); viewKick = Damp(viewKick, 0, 16, dt);
    // Recoil: fast rise, spring return.
    recoil.x += recoilVel.x * dt; recoil.y += recoilVel.y * dt;
    recoilVel.x = Damp(recoilVel.x, 0, 24, dt); recoilVel.y = Damp(recoilVel.y, 0, 24, dt);
    if (arms.sinceShot > 0.07f) { recoil.x = Damp(recoil.x, 0, d.recover, dt); recoil.y = Damp(recoil.y, 0, d.recover, dt); }
    hurtFlash = Damp(hurtFlash, 0, 3.2f, dt); sinceHurt += dt;
    for (auto& m : marks) m.life -= dt;
    std::erase_if(marks, [](const DamageMark& m) { return m.life <= 0; });
    if (melee >= 0) { melee += dt * 2.6f; if (melee > 1) melee = -1; }
    if (throwT >= 0) { throwT += dt * 2.0f; if (throwT > 1) throwT = -1; }
    if (dead) deadTime += dt;
    // Weapon inertia: it lags behind the view, leans into a strafe and lifts in a fall.
    Vector3 fw = DirFromAngles(yaw, 0), side{-fw.z, 0, fw.x}; float st = Dot(body.vel, side), fo = Dot(body.vel, fw), vy = body.grounded ? 0 : std::clamp(body.vel.y, -7.0f, 7.0f), lx = std::clamp(swayVel.x, -6.f, 6.f), ly = std::clamp(swayVel.y, -6.f, 6.f), mass = Mix(1.25f, 0.6f, Sat((d.weight - 0.75f) * 4));
    swayP.Step({-lx * 0.0062f - st * 0.0014f, ly * 0.005f - vy * 0.0035f - landDip * 0.5f, fo * 0.0012f}, 150 / mass, 13, dt); swayR.Step({-ly * 0.015f + vy * 0.012f - landDip * 0.9f, -lx * 0.017f, -lx * 0.02f - st * 0.011f}, 130 / mass, 12, dt);
    kickP.Step({}, 260, 21, dt); kickR.Step({}, 230, 19, dt);
    if (inspectT >= 0) { inspectT += dt / 2.6f; if (inspectT > 1 || in.fire || in.aim || in.reload || in.melee || in.grenade || sprintAmt > 0.3f || arms.Busy() || arms.reloadT >= 0) inspectT = -1; }
    else if (in.inspect && !arms.Busy() && arms.reloadT < 0 && ads < 0.1f) inspectT = 0;
    drumA = Damp(drumA, (float)arms.slot[arms.cur].mag, 16, dt);
    if (arms.charge > 0) { float k = arms.charge * dt * 60; kickP.v = kickP.v + GRng().Unit() * (0.018f * k); kickR.v = kickR.v + GRng().Unit() * (0.05f * k); }
    // Health returns only up to the next third, so mistakes still cost something.
    if (!dead && sinceHurt > 4) { float seg = MaxHp() / 3, cap = std::min(MaxHp(), ceilf(hp / seg - 0.001f) * seg); if (hp < cap) hp = std::min(cap, hp + dt * 14); }
}
void Player::Hurt(float dmg, Vector3 from, AudioManager& audio) {
    if (dead || god) return;
    dmg *= ward * guard;
    float soak = std::min(armor, dmg * 0.65f); armor -= soak; dmg -= soak;
    hp -= dmg; sinceHurt = 0; hurtFlash = std::min(1.0f, hurtFlash + dmg / 45);
    marks.push_back({from, 1.4f}); if (marks.size() > 6) marks.erase(marks.begin());
    recoilVel.x += GRng().R(-18, 18); recoilVel.y += GRng().R(5, 22);
    audio.Play(soak > dmg ? SFX_ARMOR : SFX_HURT, 0.6f, GRng().R(0.92f, 1.08f));
    if (hp <= 0) { hp = 0; dead = true; deadTime = 0; audio.Play(SFX_BELL_GREAT, 0.7f); }
}
void Player::AddRecoil() {
    const WeaponDef& d = Def(arms.cur); Vector2 p = d.pattern[(arms.patternAt - 1) & 7];
    float k = 0.8f * (1 - 0.15f * upgrades[UP_STEADY]) * Mix(1, 0.72f, ads) * Mix(1, 0.82f, crouch);
    recoilVel.x += p.x * d.kickSide * k * 24; recoilVel.y += p.y * d.kick * k * 24;
    // Part of the climb is permanent, the player has to pull it back down.
    pitch = std::min(1.5f, pitch + d.kick * k * 0.22f * DEG2RAD); yaw = WrapAngle(yaw + p.x * d.kickSide * k * 0.35f * DEG2RAD);
    viewKick = std::min(1.6f, viewKick + 0.55f + d.kick * 0.13f);
    float a = Mix(1, 0.45f, ads), h = d.attack == Attack::Flame ? 0.12f : 0.42f + d.kick * 0.13f; auto& g = GRng(); inspectT = -1;
    kickP.v = kickP.v + V3(g.R(-0.14f, 0.14f) * a, g.R(0.05f, 0.2f) * a, 1.05f) * h; kickR.v = kickR.v + V3(2.1f * a, g.R(-0.6f, 0.6f) * a, g.R(-1.1f, 1.1f) * a) * h;
}

Vector3 Player::SubmitView(Renderer& r, const WeaponLibrary& lib, const Camera3D& cam) const {
    const WeaponModel& w = lib.Get(arms.cur); const WeaponDef& d = Def(arms.cur); const Arsenal::Slot& sl = arms.slot[arms.cur];
    bool hand = d.flags & WF_HANDGUN, bolt = d.flags & WF_BOLT, pump = d.flags & WF_PUMP;
    float t = (float)GetTime(), a = Smooth(ads), hip = 1 - a, mv = Sat(moveSpeed / 4.3f) * (body.grounded ? 1 : 0) * (hip * 0.92f + 0.08f);
    auto phase = [](float x, float s0, float s1) { return Smooth((x - s0) / (s1 - s0)); };
    // Pose in camera space: x right, y up, -z forward.
    Vector3 p = Mix(V3(0.125f, -0.155f, -0.32f) + w.hip, V3(-w.sightX, -w.sightY, -0.21f - w.sightZ), a), e{0, 0, 0}; // e: pitch, yaw, roll
    float arc = sinf(a * PI); p.y -= arc * 0.012f; e.z -= arc * 0.07f;
    // Steps trace a figure of eight; breathing never stops.
    float bp = bobPhase; p.x += sinf(bp) * 0.013f * mv; p.y += (sinf(bp * 2 + 0.6f) * 0.0075f - 0.003f) * mv; e.z += sinf(bp) * 0.022f * mv; e.x += cosf(bp * 2) * 0.012f * mv; e.y += cosf(bp) * 0.014f * mv;
    float steady = 1 - 0.15f * upgrades[UP_STEADY], br = (hip * 0.8f + 0.2f) * steady; p.x += sinf(t * 0.9f) * 0.0022f * br; p.y += sinf(t * 1.55f) * 0.0030f * br; e.x += sinf(t * 1.55f + 0.7f) * 0.006f * br * hip; e.z += sinf(t * 0.63f) * 0.007f * hip;
    p = p + swayP.x * ((hip * 0.82f + 0.18f) * steady); e = e + swayR.x * ((hip * 0.9f + 0.1f) * steady);
    // Sprint: heavy weapons are carried low, the others across the body.
    float sp = Smooth(sprintAmt) * (arms.sinceShot > 0.25f ? 1 : 0);
    if (sp > 0) { float s1 = sinf(bp), c2 = cosf(bp * 2); if (hand) { p = p + V3(-0.02f, 0.03f, 0.05f) * sp; e.x += 0.62f * sp; e.z += (0.12f + s1 * 0.06f) * sp; } else { p = p + V3(0.01f, -0.095f, 0.0f) * sp; e.y += (0.62f + s1 * 0.05f) * sp; e.x += -0.30f * sp; e.z += (0.24f + s1 * 0.05f) * sp; } p.x += s1 * 0.026f * sp; p.y += c2 * 0.014f * sp; e.x += c2 * 0.035f * sp; }
    // Shot kick, from springs.
    p = p + kickP.x * Mix(1, 0.75f, a); e = e + kickR.x * Mix(1, 0.3f, a);
    // Lowering and raising.
    float sw = Smooth(arms.swap); if (hand) { p.y -= sw * 0.2f; e.x -= sw * 0.9f; e.z -= sw * 0.5f; } else { p = p + V3(0.05f, -0.27f, 0.06f) * sw; e.x -= sw * 0.75f; e.y -= sw * 0.35f; e.z += sw * 0.45f; }

    // Reload choreography.
    float R = arms.reloadT; Vector3 left = w.fore, magOff{0, 0, 0}; float slide = arms.slideT * w.slideTravel, magTurn = 0; bool showMag = sl.mag > 0 || (d.attack != Attack::Rocket && d.attack != Attack::Bolt), leftGone = false;
    if (R >= 0 && !d.shellReload) {
        float k = phase(R, 0, 0.14f) * (1 - phase(R, 0.86f, 1)), out = phase(R, 0.18f, 0.30f), back = phase(R, 0.44f, 0.61f), drop = out * (1 - back);
        if (d.attack == Attack::Rocket) { e.x += 0.34f * k; e.y -= 0.25f * k; p = p + V3(-0.05f, -0.07f, 0.12f) * k; }
        else if (d.attack == Attack::Bolt) { e.x -= 0.26f * k; e.y += 0.2f * k; p = p + V3(-0.03f, 0.03f, -0.03f) * k; }
        else if (d.cat == CAT_HEAVY) { e.z += 0.5f * k; e.x += 0.3f * k; p = p + V3(-0.03f, 0.05f, 0.05f) * k; }
        else if (w.drum > 0) { e.z -= 0.55f * k; e.x += 0.3f * k; p = p + V3(-0.02f, 0.05f, 0.04f) * k; }
        else { e.z += 0.44f * k; e.x += 0.24f * k; e.y += 0.1f * k; p = p + V3(-0.02f, 0.035f, 0.03f) * k; }
        magOff = w.magOut * drop; magTurn = drop * 0.6f; float grab = phase(R, 0.04f, 0.16f) * (1 - phase(R, 0.63f, 0.73f)); left = Mix(left, w.magHand + magOff, grab);
        if (w.drum > 0) { magOff = w.magOut * (out * (1 - phase(R, 0.62f, 0.72f))); magTurn = 0; left = Mix(w.fore, w.magHand + w.magOut * 0.8f + V3(0.03f * sinf(R * 60), 0.02f * cosf(R * 47), 0.12f * fabsf(sinf(R * 34))), grab); } // loads the chambers one by one
        else if (d.attack == Attack::Rocket || d.attack == Attack::Bolt) showMag = R > 0.42f; else showMag = drop < 0.97f;
        // Seating the magazine jolts the weapon; then the bolt is worked.
        if (R > 0.60f && R < 0.72f) { float j = sinf((R - 0.60f) / 0.12f * PI); p.y += j * 0.014f; e.x += j * 0.05f; } if (R > 0.18f && R < 0.28f) { float j = sinf((R - 0.18f) / 0.10f * PI); p.y -= j * 0.008f; e.z += j * 0.05f; }
        if (w.slideTravel > 0) { float rack = phase(R, 0.73f, 0.79f) * (1 - phase(R, 0.87f, 0.93f)), pull = phase(R, 0.79f, 0.84f) * (1 - phase(R, 0.855f, 0.88f)); left = Mix(left, w.eject + V3(-0.03f, 0.03f, 0.02f + pull * w.slideTravel), rack); slide = std::max(slide, w.slideTravel * pull); e.y -= pull * 0.06f; p.z += pull * 0.012f; }
    } else if (R >= 0) {
        float in1 = Smooth(std::min(R * 5, 1.0f)), g = phase(R, 0, 0.5f) * (1 - phase(R, 0.62f, 0.95f)); e.z += 0.5f * in1; e.x += 0.18f; p.y += 0.02f; if (R > 0.5f && R < 0.68f) p.y += sinf((R - 0.5f) / 0.18f * PI) * 0.008f;
        left = Mix(V3(-0.05f, -0.16f, 0.05f), V3(0, -0.005f, -0.07f), g); showMag = R < 0.58f; magOff = Mix(V3(-0.05f, -0.15f, 0.12f), V3(0, 0, 0), g);
    } else if (d.shellReload) showMag = false;
    if (pump || bolt) {
        float q = arms.pumpT, pull = phase(q, 0.0f, 0.35f) * (1 - phase(q, 0.5f, 0.9f)); slide = pull * w.slideTravel;
        if (pump) { if (R < 0) left.z += slide; e.x += pull * 0.09f; e.z -= pull * 0.05f; p.z += pull * 0.015f; } else { e.z += pull * 0.26f; e.x += pull * 0.05f; p.y -= pull * 0.02f; p.x += pull * 0.01f; }
    }
    // Inspection: show one side, then the other, then a glance at the magazine.
    if (inspectT >= 0) { float q = inspectT, s1 = phase(q, 0, 0.16f) * (1 - phase(q, 0.40f, 0.52f)), s2 = phase(q, 0.44f, 0.56f) * (1 - phase(q, 0.84f, 1)); p = p + V3(-0.05f, 0.045f, 0.02f) * (s1 + s2); e.y += 0.85f * s1 - 0.75f * s2; e.z += 0.45f * s1 - 0.6f * s2; e.x += 0.12f * (s1 + s2) + 0.03f * sinf(q * 22) * (s1 + s2); left = Mix(left, left + V3(-0.12f, -0.22f, 0.1f), s1); }
    float knife = 0; Vector3 kp{}; float kr = 0;
    if (melee >= 0) { // the weapon swings aside while the left hand cuts across
        float m = sinf(Sat(melee * 1.25f) * PI), q = Smooth(Sat(melee * 1.5f)); p = p + V3(0.08f, -0.07f, 0.07f) * m; e.y -= 0.5f * m; e.z -= 0.55f * m; knife = m; kp = V3(Mix(-0.34f, 0.10f, q), Mix(-0.02f, -0.13f, q), -0.36f - 0.16f * sinf(q * PI)); kr = Mix(1.1f, -1.3f, q); leftGone = true;
    }
    if (throwT >= 0) { float m = sinf(throwT * PI), q = Smooth(throwT); p = p + V3(0.04f, -0.12f, 0.03f) * m; e.x -= 0.3f * m; e.z -= 0.25f * m; left = Mix(left, V3(-0.24f + 0.12f * q, 0.10f + 0.16f * sinf(q * PI), Mix(0.12f, -0.38f, q)), Sat(m * 1.8f)); }
    if (dead) { float k = Smooth(deadTime * 1.6f); p.y -= k * 0.4f; e.z += k * 0.8f; e.x -= k * 0.5f; }

    Vector3 f = Norm(cam.target - cam.position), rt = Norm(Vector3CrossProduct(f, cam.up)), up = Vector3CrossProduct(rt, f);
    Matrix camM = Basis(rt, up, Neg(f), cam.position);
    Matrix local = MatrixMultiply(MatrixMultiply(MatrixRotateZ(e.z), MatrixMultiply(MatrixRotateX(e.x), MatrixRotateY(e.y))), MatrixTranslate(p.x, p.y, p.z));
    Matrix m = MatrixMultiply(local, camM); bool scoped = (d.flags & WF_SCOPE) && ads > 0.85f;
    if (!scoped && sl.owned) {
        float glow = d.attack == Attack::Beam ? 0.55f + 0.15f * sinf(t * 3) + arms.charge * arms.charge * 3.4f + arms.slideT * 2 : d.attack == Attack::Flame ? 0.75f + 0.25f * sinf(t * 31) * sinf(t * 17) : 1;
        w.body.Submit(r, m, glow, false, true); w.slide.Submit(r, MatrixMultiply(MatrixTranslate(0, 0, slide), m), 1, false, true);
        if (showMag) {
            Matrix x = MatrixTranslate(magOff.x, magOff.y, magOff.z); if (w.drum > 0) x = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -w.drumY, 0), MatrixRotateZ(drumA * w.drum)), MatrixTranslate(0, w.drumY, 0)), x); else if (magTurn > 0) x = MatrixMultiply(MatrixRotateX(magTurn), x);
            if (arms.cur == W_LMG) x = MatrixMultiply(x, MatrixTranslate(0, arms.slideT * 0.003f, 0)); w.mag.Submit(r, MatrixMultiply(x, m), glow, false, true);
        }
        lib.SubmitString(r, w, m, R >= 0 ? phase(R, 0.14f, 0.38f) : sl.mag > 0 ? 1.0f : 0.06f * sinf(std::min(arms.sinceShot, 0.5f) * 90) * std::max(0.0f, 1 - arms.sinceShot * 2), true);
        lib.arm[1].Submit(r, MatrixMultiply(MatrixMultiply(MatrixRotateX(0.28f), MatrixTranslate(0, -0.012f, 0.012f)), m), 1, false, true);
        if (!leftGone) lib.arm[0].Submit(r, MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixRotateX(-0.15f), MatrixRotateZ(hand ? 0.1f : 0.55f)), MatrixTranslate(left.x, left.y - 0.008f, left.z)), m), 1, false, true);
    }
    if (knife > 0.01f) { Matrix k = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixRotateZ(0.5f), MatrixRotateY(kr)), MatrixTranslate(kp.x, kp.y - 0.25f * (1 - knife), kp.z)), camM); lib.knife.Submit(r, k, 1, false, true); lib.arm[0].Submit(r, MatrixMultiply(MatrixRotateX(-0.2f), k), 1, false, true); }
    return XformPoint(w.muzzle, m);
}
