#include "CharacterModel.h"
#include <functional>

static const float THIGH = 0.43f, SHIN = 0.42f, UARM = 0.29f, FARM = 0.27f;

// Two-bone IK: returns the middle joint, bending towards the pole direction.
static Vector3 SolveIK(Vector3 root, Vector3& tip, float l1, float l2, Vector3 pole) {
    Vector3 d = tip - root; float len = Len(d), mx = (l1 + l2) * 0.998f;
    if (len > mx) { tip = root + d * (mx / len); len = mx; }
    len = std::max(len, 0.05f); d = Norm(d);
    float a = std::clamp((l1 * l1 - l2 * l2 + len * len) / (2 * len), -l1, l1), h = sqrtf(std::max(0.0f, l1 * l1 - a * a));
    Vector3 p = Norm(pole - d * Dot(pole, d));
    return root + d * a + p * h;
}

void CharacterModel::Animate(const AnimInput& in, Pose& o) {
    float H = in.height; Vector3 f = DirFromAngles(in.yaw, 0), r{-f.z, 0, f.x}, up{0, 1, 0};
    float sp = Len(Flat(in.vel)), run = Sat(sp / 4.5f), mv = Sat(sp / 1.2f); Vector3 md = sp > 0.1f ? Norm(Flat(in.vel)) : f;
    float cr = in.crouch, hipH = Mix(0.93f, 0.52f, cr) - 0.03f * run;
    float bob = (0.5f - 0.5f * cosf(in.phase * 2)) * Mix(0.035f, 0.065f, run) * mv, breathe = sinf(in.time * 1.7f) * 0.006f;
    o.pelvis = in.pos + up * ((hipH + bob) * H) - f * (0.06f * cr * H) + r * (sinf(in.phase) * 0.02f * mv * H);
    Vector3 lean = Norm(up + md * (0.16f * run) + f * (0.22f * cr + 0.05f + 0.5f * in.slam) + in.accel * 0.03f + in.hit * (in.flinch * 0.42f) - f * (in.recoil * 0.05f) + r * (sinf(in.phase) * 0.035f * mv + sinf(in.time * 9) * 0.22f * in.burn));
    o.neck = o.pelvis + lean * ((0.55f + breathe) * H);
    o.fwd = f;
    Vector3 aim = Norm(in.aim), cf = Norm(Flat(Mix(f, aim, 0.7f * in.aimAmt))), cr2{-cf.z, 0, cf.x};
    // Shooting stance turns the shoulders.
    float twist = sinf(in.phase) * mv * Mix(0.16f, 0.30f, run) * (1 - 0.6f * in.aimAmt); Vector3 sr = Norm(cr2 + cf * (0.28f * in.aimAmt + twist)), hr = Norm(r - f * (twist * 0.8f)); // hips and shoulders turn against each other
    float sw = 0.2f * in.bulk * H;
    o.shoulder[0] = o.neck - sr * sw - lean * (0.06f * H); o.shoulder[1] = o.neck + sr * sw - lean * (0.06f * H);
    Vector3 glance = r * ((1 - in.alert) * (1 - in.aimAmt) * 0.75f * sinf(in.time * 0.55f) * Smooth(0.5f + 0.9f * sinf(in.time * 0.23f))) - up * (0.3f * in.flinch); o.look = Norm(Mix(f, aim, 0.4f + 0.6f * in.aimAmt) + glance); o.head = o.neck + Norm(lean + o.look * 0.25f) * (0.13f * H);
    for (int k = 0; k < 2; k++) {
        float s = k ? 1.0f : -1.0f, ph = in.phase + k * PI;
        o.hip[k] = o.pelvis + hr * (s * 0.1f * in.bulk * H) - up * (0.03f * H);
        // Foot path: forward swing with lift, then a planted slide backwards.
        float stride = Mix(0.26f, 0.50f, run) * mv, sx = cosf(ph) * stride, lf = std::max(0.0f, -sinf(ph)), lift = powf(lf, 0.8f) * Mix(0.11f, 0.30f, run) * mv; if (cosf(ph) < 0) lift += 0.16f * run * lf; // heels come up behind a runner
        Vector3 stand = r * (s * (0.12f + 0.05f * cr) * in.bulk) + f * ((k ? -0.12f : 0.16f) * (in.aimAmt * 0.7f + cr) * (1 - mv));
        o.foot[k] = in.pos + (stand + md * sx + up * (0.08f + lift)) * H;
        o.knee[k] = SolveIK(o.hip[k], o.foot[k], THIGH * H, SHIN * H, f + r * (s * 0.18f));
    }
    o.cloth = Flat(in.vel) * -0.085f + in.accel * -0.04f + r * (0.05f * sinf(in.time * 1.9f)) + f * (0.04f * sinf(in.time * 2.7f) + 0.05f * mv * sinf(in.phase * 2));
    if (in.unarmed) {
        for (int k = 0; k < 2; k++) {
            float s = k ? 1.0f : -1.0f; o.hand[k] = o.shoulder[k] + (r * (s * 0.1f) - up * 0.5f + f * (0.08f + 0.25f * sinf(in.phase + k * PI + PI) * mv)) * H;
            o.elbow[k] = SolveIK(o.shoulder[k], o.hand[k], UARM * H, FARM * H, Neg(f) + r * (s * 0.4f));
        }
        o.weapon = MatrixIdentity(); return;
    }
    // Weapon: low ready blends to shouldered.
    Vector3 ready = Norm(f * 0.75f - up * 0.62f - r * 0.35f), wd = Norm(Mix(ready, aim, Smooth(in.aimAmt)));
    Vector3 raised = o.shoulder[1] - sr * (0.07f * H) + wd * (0.24f * H) - up * (0.015f * H), low = o.pelvis + (r * 0.12f + f * 0.24f + up * 0.2f) * H;
    if (in.hipFire) raised = o.pelvis + (sr * 0.24f + cf * 0.26f + up * 0.16f) * H;
    Vector3 wp = Mix(low, raised, Smooth(in.aimAmt)) - up * (Sat(in.reload * 4) * 0.12f * H) - wd * (in.flinch * 0.05f + in.recoil * 0.055f) + up * (sinf(in.time * 1.7f) * 0.004f + sinf(in.phase * 2) * 0.012f * mv); wd = Norm(wd + up * (in.recoil * 0.07f) + in.hit * (in.flinch * 0.25f));
    if (in.slam > 0) wp = wp + up * (sinf(in.slam * PI) * 0.7f * H);
    o.weapon = MatrixMultiply(MatrixScale(H, H, H), LookBasis(wd, up + r * (Sat(in.reload * 4) * 0.6f), wp));
    o.hand[1] = wp - wd * 0.0f; o.hand[0] = XformPoint(in.gripFore, o.weapon);
    if (in.reload > 0.01f) o.hand[0] = [&] { // old magazine out, a new one from the belt, then the bolt
        float q = 1 - in.reload; Vector3 mag = XformPoint({0, -0.12f, -0.13f}, o.weapon), belt = o.pelvis + (r * -0.2f + f * 0.1f) * H, bolt = XformPoint({0.05f, 0.08f, -0.02f}, o.weapon); auto ph2 = [&](float a, float b) { return Smooth((q - a) / (b - a)); };
        Vector3 h = Mix(o.hand[0], mag, ph2(0, 0.15f)); h = Mix(h, belt, ph2(0.2f, 0.38f)); h = Mix(h, mag, ph2(0.42f, 0.6f)); h = Mix(h, bolt, ph2(0.66f, 0.76f)); return Mix(h, o.hand[0], ph2(0.85f, 1)); }();
    if (in.burn > 0.01f) for (int k = 0; k < 2; k++) if (!k || !in.hipFire) o.hand[k] = Mix(o.hand[k], o.neck + (r * ((k ? 0.35f : -0.35f) + 0.2f * sinf(in.time * 13 + k * 2)) + f * (0.2f + 0.2f * cosf(in.time * 11 + k)) + up * (0.1f + 0.25f * sinf(in.time * 15 + k * 3))) * H, in.burn * (k ? 0.35f : 0.95f));
    o.elbow[1] = SolveIK(o.shoulder[1], o.hand[1], UARM * H, FARM * H, sr * 0.75f - up);
    o.elbow[0] = SolveIK(o.shoulder[0], o.hand[0], UARM * H, FARM * H, Neg(sr) * 0.5f - up);
}

void CharacterModel::Bones(const Pose& p, Matrix* o, float H) {
    Matrix S = MatrixScale(H, H, H); auto put = [&](int b, Matrix m) { o[b] = MatrixMultiply(S, m); };
    Vector3 spine = Norm(p.neck - p.pelvis), hr = Norm(p.hip[1] - p.hip[0]), sr = Norm(p.shoulder[1] - p.shoulder[0]);
    auto torso = [&](Vector3 right, Vector3 at) { Vector3 z = Norm(Vector3CrossProduct(right, spine)); return Basis(Vector3CrossProduct(spine, z), spine, z, at); };
    put(B_PELVIS, torso(hr, p.pelvis)); put(B_CHEST, torso(sr, p.pelvis));
    Vector3 hu = Norm(p.head - p.neck), hz = Norm(Neg(p.look) + hu * Dot(p.look, hu)); put(B_HEAD, Basis(Vector3CrossProduct(hu, hz), hu, hz, p.neck));
    auto limb = [&](Vector3 a, Vector3 b, Vector3 hint) { return LookBasis(b - a, hint, a); };
    for (int k = 0; k < 2; k++) {
        put(B_UARM_L + k, limb(p.shoulder[k], p.elbow[k], sr)); put(B_FARM_L + k, limb(p.elbow[k], p.hand[k], sr));
        put(B_THIGH_L + k, limb(p.hip[k], p.knee[k], p.fwd)); put(B_SHIN_L + k, limb(p.knee[k], p.foot[k], p.fwd));
        Vector3 sh = Norm(p.knee[k] - p.foot[k]); Vector3 ff = Norm(p.fwd - sh * Dot(p.fwd, sh) * 0.8f); put(B_FOOT_L + k, LookBasis(ff, V3(0, 1, 0), p.foot[k]));
    }
    Vector3 back = Norm(Vector3CrossProduct(sr, spine)); Vector3 down = Norm(V3(0, -1, 0) + back * 0.22f + p.cloth); put(B_CAPE, LookBasis(down, back, p.neck + back * (0.14f * H)));
}

// ------------------------------------------------------------------ body shapes
struct Ring { float at, rx, ry; };
static Ring Profile(const std::vector<Ring>& r, float t) { // smooth curve through the rings
    float x = Sat(t) * (r.size() - 1); int i = std::min((int)x, (int)r.size() - 2); float f = x - i; auto g = [&](int k) { return r[Clamp(k, 0, (int)r.size() - 1)]; };
    auto cr = [&](float a, float b, float c, float d) { return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a))); };
    Ring a = g(i - 1), b = g(i), c = g(i + 1), d = g(i + 2); return {cr(a.at, b.at, c.at, d.at), std::max(0.0f, cr(a.rx, b.rx, c.rx, d.rx)), std::max(0.0f, cr(a.ry, b.ry, c.ry, d.ry))};
}
static float Fold(float a, float along, float seed) { // 0..1 creases that wander round a sleeve
    float x = sinf(along * 62 + 1.9f * sinf(a + seed) + 0.8f * sinf(2 * a + seed * 2.3f) + seed), y = sinf(along * 37 - 1.6f * sinf(a - seed * 1.7f) + seed * 3); x = 0.5f + 0.5f * x; y = 0.5f + 0.5f * y; return x * x * 0.6f + y * y * 0.4f;
}
// A cloth tube along -Z. crease(t) says where the cloth bunches up.
static void Sleeve(MeshBuilder& b, const std::vector<Ring>& r, float seed, float amp, const std::function<float(float)>& crease, int nu = 22, int nv = 22, float seam = 0) {
    Color base = b.tint; auto fold = [=](float u, float v) { return Fold(u * 2 * PI, Profile(r, v).at, seed) * crease(v); };
    b.Surface(nu, nv, [=](float u, float v) { Ring q = Profile(r, v); float a = u * 2 * PI, d = amp * fold(u, v) - seam * expf(-powf(sinf(a * 0.5f) * 14, 2)); return V3(cosf(a) * (q.rx + d), sinf(a) * (q.ry + d), -q.at); },
        [=](float u, float v) { return Shade(base, 0.78f + 0.26f * Sat(fold(u, v) * 1.4f + 0.35f * (1 - crease(v)))); });
}
static float Bump(float a, float a0, float w) { a = (a - a0) / w; return expf(-a * a); }
// Head surface: u round the head (0 = right ear, 0.75 = face), v from the crown to the throat.
static Vector3 HeadPoint(float u, float v, float jaw, float grow) {
    float a = u * 2 * PI, ph = 0.02f + v * (PI - 0.04f), y = cosf(ph), rr = sinf(ph), side = WrapAngle(a - 1.5f * PI), front = Sat(cosf(side)), low = Sat(-y);
    float x = cosf(a) * rr * 0.077f, z = sinf(a) * rr * (sinf(a) < 0 ? 0.093f : 0.101f), h = y * 0.112f; x *= 1 - (0.30f - 0.12f * jaw) * low * low; if (low > 0) z = Mix(z, z * 0.93f - 0.006f * front, low);
    float out = 0; out += 0.0075f * Bump(y, 0.26f, 0.10f) * Bump(side, 0, 0.62f);                                                   // brow
    out -= 0.0125f * Bump(y, 0.08f, 0.12f) * (Bump(side, 0.42f, 0.21f) + Bump(side, -0.42f, 0.21f));                                      // eye sockets
    out += 0.0215f * Bump(side, 0, 0.105f + 0.07f * Sat(-y * 2.6f)) * Smooth((0.20f - y) / 0.42f) * (1 - Smooth((-y - 0.25f) / 0.075f)); // nose
    out += 0.0055f * Bump(y, -0.16f, 0.14f) * (Bump(side, 0.70f, 0.25f) + Bump(side, -0.70f, 0.25f));                                     // cheekbones
    out += 0.0060f * Bump(y, -0.50f, 0.055f) * Bump(side, 0, 0.30f) - 0.0038f * Bump(y, -0.505f, 0.014f) * Bump(side, 0, 0.27f);              // lips
    out -= 0.0040f * Bump(y, -0.62f, 0.05f) * Bump(side, 0, 0.3f); out += (0.007f + 0.004f * jaw) * Bump(y, -0.76f, 0.11f) * Bump(side, 0, 0.42f); // chin
    Vector3 n = Norm(V3(x / 0.077f, h / 0.112f * 0.4f, z / 0.093f)); return V3(x, 0.13f + h, z - 0.004f) + n * (out + grow);
}
static void Face(MeshBuilder& b, Color skin, Color hair, float jaw, float stubble, bool longHair) {
    b.M(M_LEATHER, skin, 0.6f); Color lip{(unsigned char)(skin.r * 0.86f), (unsigned char)(skin.g * 0.62f), (unsigned char)(skin.b * 0.60f), 255};
    b.Surface(72, 64, [=](float u, float v) { return HeadPoint(u, v, jaw, 0); }, [=](float u, float v) {
        float y = cosf(0.02f + v * (PI - 0.04f)), side = WrapAngle(u * 2 * PI - 1.5f * PI); Color c = skin;
        c = ColorLerp(c, lip, 0.85f * Bump(y, -0.505f, 0.05f) * Sat(1.5f * Bump(side, 0, 0.24f))); c = ColorLerp(c, Shade(skin, 0.55f), 0.5f * Bump(y, 0.08f, 0.09f) * (Bump(side, 0.42f, 0.17f) + Bump(side, -0.42f, 0.17f)));
        c = ColorLerp(c, Shade(hair, 0.6f), 0.92f * Sat(1.6f * Bump(y, 0.235f - 0.05f * powf(fabsf(side) - 0.40f, 2) * 6, 0.032f)) * Sat(1.7f * (Bump(side, 0.42f, 0.18f) + Bump(side, -0.42f, 0.18f)))); // brows
        c = ColorLerp(c, Shade(hair, 0.75f), stubble * Smooth((-0.28f - y) / 0.25f) * Sat(cosf(side) * 1.4f + 0.5f) * (1 - Bump(y, -0.505f, 0.05f) * Bump(side, 0, 0.22f))); return c; });
    for (float s : {-1.0f, 1.0f}) {
        Vector3 e{s * 0.0325f, 0.1395f, -0.0765f}; b.M(M_PLAIN, {226, 220, 212, 255}, 0.25f).Ball(e, {0.0125f, 0.0088f, 0.0110f}, 14, 9); b.M(M_PLAIN, {78, 92, 88, 255}, 0.15f).Ball(e + V3(-s * 0.001f, 0, -0.0072f), {0.0052f, 0.0052f, 0.0044f}, 12, 7); b.M(M_PLAIN, {12, 12, 14, 255}, 0.1f).Ball(e + V3(-s * 0.001f, 0, -0.0100f), {0.0024f, 0.0024f, 0.0021f}, 8, 5);
        b.M(M_LEATHER, Shade(skin, 0.80f), 0.6f).Surface(16, 6, [=](float u, float v) { float a = (u - 0.5f) * 2.1f, c = (0.15f + v * 1.05f); return e + V3(sinf(a) * 0.0152f, 0.0112f * sinf(c) - 0.0008f, -cosf(a) * 0.0137f * cosf(c) + 0.0012f); }, nullptr, true); // upper lid
        b.M(M_LEATHER, skin, 0.6f).Ball({s * 0.0785f, 0.128f, 0.008f}, {0.0085f, 0.030f, 0.0185f}, 12, 9); b.M(M_LEATHER, Shade(skin, 0.6f), 0.7f).Ball({s * 0.0835f, 0.130f, 0.004f}, {0.0052f, 0.0175f, 0.0095f}, 10, 7);
    }
    b.M(M_CLOTH, hair, 0.75f).Surface(80, 40, [=](float u, float v) {
        float side = fabsf(WrapAngle(u * 2 * PI - 1.5f * PI)), y = cosf(0.02f + v * (PI - 0.04f)), line = Mix(0.56f, longHair ? -0.80f : -0.42f, Smooth((side - 0.75f) / 0.75f)) + 0.05f * sinf(side * 13); // hairline: high in front, down behind the ears
        float in = Smooth((y - line) / 0.12f), lock = 0.5f + 0.5f * sinf(u * 2 * PI * 23 + 5 * sinf(v * 9 + u * 21)); return HeadPoint(u, v, jaw, Mix(-0.006f, (longHair ? 0.019f : 0.011f) + 0.0045f * lock * (0.4f + v), in)); },
        [=](float u, float v) { float lock = 0.5f + 0.5f * sinf(u * 2 * PI * 23 + 5 * sinf(v * 9 + u * 21)); return Shade(hair, 0.62f + 0.5f * lock); });
}
static void Helmet(MeshBuilder& b, Color c) { // a deep steel shell, cut high in front and low over the neck
    b.M(M_GUNMETAL, c, 0.45f, true).Surface(48, 26, [](float u, float v) {
        float a = u * 2 * PI, front = -sinf(a), rim = front > 0 ? Mix(0.105f, 0.162f, Smooth(front)) : Mix(0.105f, 0.062f, Smooth(-front)), k = std::min(v / 0.86f, 1.0f), t = k * (PI / 2 - 0.001f), flare = 0.020f * powf(k, 9) * (1 + 0.6f * Sat(front));
        float r = powf(std::max(sinf(t), 0.0f), 0.82f), y = Mix(rim, 0.288f, powf(cosf(t), 0.9f)), in = Sat((v - 0.86f) / 0.14f); return V3(cosf(a) * (r * 0.112f + flare - in * 0.014f), y + in * 0.004f, sinf(a) * (r * 0.130f + flare - in * 0.014f) + 0.006f); });
    b.M(M_LEATHER, {70, 60, 52, 255}, 0.8f); for (float s : {-1.0f, 1.0f}) { b.Capsule({s * 0.098f, 0.115f, 0.0f}, {s * 0.050f, 0.008f, -0.052f}, 0.0055f, 0.0055f, 7); b.M(M_GUNMETAL, {150, 150, 150, 255}, 0.4f, true).Ball({s * 0.116f, 0.175f, 0.0f}, {0.004f, 0.007f, 0.007f}, 8, 5); b.M(M_LEATHER, {70, 60, 52, 255}, 0.8f); } b.Capsule({-0.050f, 0.008f, -0.052f}, {0.050f, 0.008f, -0.052f}, 0.0055f, 0.0055f, 7);
}

// Bone space: limbs run along -Z. Torso and head: +Y up, -Z forward.
void CharacterModel::BuildLook(const Look& L) {
    MeshBuilder b; float k = L.bulk; auto bone = [&](int i) { b.extra = (float)i; };
    bone(B_PELVIS);
    Color uc = L.under, cc = L.coat; bool coat = !L.plates || L.head == 2; float seed = L.coat.r * 0.1f + L.coat.b * 0.07f;
    b.M(M_CLOTH, uc, 0.95f).Surface(28, 14, [=](float u, float v) { Ring q = Profile({{0.09f, 0.142f, 0.108f}, {0.03f, 0.150f, 0.116f}, {-0.05f, 0.155f, 0.120f}, {-0.11f, 0.118f, 0.098f}, {-0.15f, 0.0f, 0.0f}}, v); float a = u * 2 * PI; return V3(cosf(a) * q.rx * k, q.at, sinf(a) * q.ry * k); });
    { float hem = coat ? -0.21f : -0.075f, fl = coat ? 0.040f : 0.014f; b.M(M_CLOTH, cc, 0.95f).Surface(56, 14, [=](float u, float v) { // skirt of the coat, falling in folds
        float a = u * 2 * PI, w = v * v * (0.5f + 0.5f * sinf(a * 9 + seed)) * (coat ? 0.016f : 0.004f); float r = fl * v + w; return V3(cosf(a) * (0.160f * k + r), Mix(0.10f, hem, v) + 0.008f * sinf(a * 5) * v, sinf(a) * (0.122f * k + r * 1.2f)); },
        [=](float u, float v) { return Shade(cc, 0.80f + 0.24f * (1 - v * (0.5f - 0.5f * sinf(u * 2 * PI * 9 + seed)))); }, true); }
    b.M(M_LEATHER, Shade(L.trim, 0.7f), 0.7f).Surface(36, 4, [=](float u, float v) { float a = u * 2 * PI; return V3(cosf(a) * 0.166f * k, 0.095f - v * 0.046f, sinf(a) * 0.129f * k); }); // belt
    b.M(M_GUNMETAL, L.trim, 0.4f, true).Bevel({0, 0.072f, -0.130f * k}, {0.062f, 0.050f, 0.016f}, 0.006f);
    for (float s : {-1.0f, 1.0f}) { b.M(M_CLOTH, Shade(L.armor, 0.8f), 0.85f).Bevel({s * 0.15f * k, 0.02f, -0.04f}, {0.06f, 0.11f, 0.1f}, 0.012f); b.M(M_LEATHER, Shade(L.armor, 0.9f), 0.8f).Bevel({s * 0.105f * k, 0.03f, -0.13f * k}, {0.055f, 0.085f, 0.05f}, 0.012f); b.Bevel({s * 0.105f * k, 0.058f, -0.135f * k}, {0.059f, 0.034f, 0.053f}, 0.01f); }
    b.M(M_LEATHER, {96, 82, 66, 255}, 0.8f).Bevel({-0.06f * k, 0.01f, 0.15f * k}, {0.13f, 0.10f, 0.06f}, 0.02f); b.M(M_GUNMETAL, {120, 126, 116, 255}, 0.5f, true).Capsule({0.09f * k, 0.03f, 0.15f * k}, {0.09f * k, -0.07f, 0.15f * k}, 0.036f, 0.036f, 14);
    bone(B_CHEST);
    { std::vector<Ring> tr{{0.02f, 0.146f, 0.112f}, {0.10f, 0.152f, 0.114f}, {0.20f, 0.164f, 0.124f}, {0.31f, 0.182f, 0.136f}, {0.40f, 0.196f, 0.134f}, {0.47f, 0.186f, 0.114f}, {0.515f, 0.138f, 0.094f}, {0.55f, 0.082f, 0.080f}, {0.61f, 0.066f, 0.070f}};
      auto fold = [=](float u, float v) { return Fold(u * 2 * PI, v * 0.55f, seed) * (0.35f + 0.65f * Bump(v, 0.12f, 0.22f)) * (1 - Smooth((v - 0.72f) / 0.15f)); };
      b.M(M_CLOTH, cc, 0.95f).Surface(48, 40, [=](float u, float v) { Ring q = Profile(tr, v); float a = u * 2 * PI, ca = cosf(a), sa = sinf(a), d = 0.013f * fold(u, v), m = v > 0.8f ? 1.0f : 0.86f; return V3((ca < 0 ? -1 : 1) * powf(fabsf(ca), m) * (q.rx * (v > 0.85f ? Mix(k, 1, Smooth((v - 0.85f) / 0.1f)) : k) + d), q.at, (sa < 0 ? -1 : 1) * powf(fabsf(sa), m) * (q.ry * (v > 0.85f ? Mix(k, 1, Smooth((v - 0.85f) / 0.1f)) : k) + d)); },
        [=](float u, float v) { return Shade(cc, 0.80f + 0.26f * Sat(fold(u, v) * 1.5f + 0.4f * v)); }); }
    if (L.plates) {
        for (float s : {-1.0f, 1.0f}) { b.M(M_LEATHER, Shade(L.under, 1.1f), 0.8f).Bevel({s * 0.105f * k, 0.505f, -0.02f}, {0.05f, 0.03f, 0.27f * k}, 0.01f); b.M(M_GUNMETAL, L.trim, 0.4f, true).Bevel({s * 0.105f * k, 0.468f, -0.185f * k}, {0.05f, 0.035f, 0.012f}, 0.004f); b.M(M_LEATHER, Shade(L.under, 0.9f), 0.85f).Bevel({s * 0.17f * k, 0.2f, 0.0f}, {0.03f, 0.05f, 0.22f * k}, 0.008f); }
        b.M(M_POLYMER, {52, 54, 58, 255}, 0.7f).Bevel({0.12f * k, 0.42f, -0.19f * k}, {0.05f, 0.1f, 0.035f}, 0.008f); b.Cyl({0.135f * k, 0.46f, -0.19f * k}, {0.14f * k, 0.62f, -0.17f * k}, 0.004f, 0.003f, 6); for (int i = 0; i < 4; i++) b.M(M_GUNMETAL, {170, 174, 180, 255}, 0.35f, true).Ball({(i & 1 ? 0.13f : -0.13f) * k, i & 2 ? 0.46f : 0.27f, -0.187f * k}, {0.008f, 0.008f, 0.005f}, 8, 5);
        b.M(M_GUNMETAL, L.armor, 0.55f, true).Bevel({0, 0.36f, -0.14f * k}, {0.31f * k, 0.25f, 0.09f}, 0.03f); b.Bevel({0, 0.17f, -0.135f * k}, {0.25f * k, 0.13f, 0.07f}, 0.022f); b.Bevel({0, 0.33f, 0.145f * k}, {0.3f * k, 0.3f, 0.07f}, 0.028f);
        b.M(M_CLOTH, Shade(L.under, 0.8f), 0.9f); for (float x : {-0.1f, 0.0f, 0.1f}) { b.M(M_HESSIAN, Shade(L.under, 1.2f), 0.9f).Bevel({x * k, 0.17f, -0.19f * k}, {0.075f, 0.12f, 0.05f}, 0.012f); b.Bevel({x * k, 0.215f, -0.196f * k}, {0.079f, 0.045f, 0.052f}, 0.01f); b.M(M_GUNMETAL, L.trim, 0.4f, true).Ball({x * k, 0.2f, -0.224f * k}, {0.007f, 0.007f, 0.004f}, 8, 5); }
        b.M(M_GUNMETAL, L.trim, 0.4f, true).Box({-0.09f * k, 0.44f, -0.188f * k}, {0.07f, 0.02f, 0.008f});
    } else {
        auto front = [&](float y) { return 0.116f + 0.026f * Sat((y - 0.08f) / 0.24f) - 0.028f * Sat((y - 0.42f) / 0.08f); };
        b.M(M_CLOTH, Shade(cc, 0.86f), 0.95f).Surface(10, 20, [=](float u, float v) { float y = 0.02f + v * 0.47f, x = Mix(-0.022f, 0.034f, u); return V3(x, y, -(front(y) * k + 0.012f + 0.003f * sinf(u * PI))); }, nullptr, true); // button facing
        for (int i = 0; i < 5; i++) { float y = 0.07f + i * 0.09f; b.M(M_LEATHER, {54, 42, 32, 255}, 0.5f).Ball({0.006f, y, -(front(y) * k + 0.017f)}, {0.0095f, 0.0095f, 0.005f}, 12, 6); }
        for (float s : {-1.0f, 1.0f}) { b.M(M_CLOTH, Shade(cc, 0.88f), 0.95f).Bevel({s * 0.098f * k, 0.33f, -front(0.33f) * 0.93f * k}, {0.085f, 0.09f, 0.022f}, 0.009f); b.Bevel({s * 0.098f * k, 0.372f, -front(0.37f) * 0.93f * k - 0.004f}, {0.09f, 0.03f, 0.024f}, 0.008f); }
        if (L.head != 5) { b.M(M_LEATHER, {120, 92, 62, 255}, 0.75f).Surface(4, 26, [=](float u, float v) { float y = 0.07f + 0.42f * v, x = Mix(-0.13f, 0.12f, v) * k + (u - 0.5f) * 0.045f; return V3(x, y, -(front(y) * k * sqrtf(std::max(0.2f, 1 - powf(x / (0.2f * k), 2) * 0.55f)) + 0.018f)); }, nullptr, true); // bandolier
            for (int i = 0; i < 8; i++) { float v = 0.14f + i * 0.095f, y = 0.07f + 0.42f * v, x = Mix(-0.13f, 0.12f, v) * k, z = -(front(y) * k * sqrtf(std::max(0.2f, 1 - powf(x / (0.2f * k), 2) * 0.55f)) + 0.027f); b.M(M_GUNMETAL, {206, 160, 84, 255}, 0.35f, true).Capsule({x - 0.008f, y + 0.018f, z}, {x + 0.008f, y - 0.018f, z}, 0.0072f, 0.0072f, 8); }
            b.M(M_HESSIAN, {150, 136, 108, 255}, 0.95f).Bevel({0, 0.32f, 0.175f * k}, {0.27f, 0.28f, 0.11f}, 0.045f); b.M(M_CLOTH, Shade(L.trim, 0.8f), 0.95f).Capsule({-0.13f, 0.50f, 0.165f * k}, {0.13f, 0.50f, 0.165f * k}, 0.048f, 0.048f, 16); }
        b.M(M_CLOTH, L.trim, 0.95f).Surface(44, 22, [=](float u, float v) { float a = u * 2 * PI, c = v * 2 * PI + PI, r = 0.034f + 0.008f * sinf(a * 6 + c * 2 + seed) + 0.005f * sinf(a * 11 - c); return V3(cosf(a) * (0.094f + cosf(c) * r), 0.562f + sinf(c) * r * 1.35f + 0.016f * sinf(a), sinf(a) * (0.100f + cosf(c) * r)); }, [=](float u, float v) { return Shade(L.trim, 0.78f + 0.25f * (0.5f + 0.5f * sinf(u * 2 * PI * 6 + v * 4 * PI + seed))); }); // scarf
    }
    if (L.pack) { b.M(M_GUNMETAL, L.armor, 0.6f, true).Bevel({0, 0.32f, 0.27f * k}, {0.34f * k, 0.44f, 0.2f}, 0.04f); b.Glow(L.visor, 0.6f).Cyl({0, 0.32f, 0.36f * k}, {0, 0.32f, 0.385f * k}, 0.09f, 0.08f, 16); b.glow = 0; for (float s : {-1.0f, 1.0f}) b.M(M_RUST, {130, 120, 110, 255}).Cyl({s * 0.11f, 0.5f, 0.28f * k}, {s * 0.13f, 0.8f, 0.3f * k}, 0.035f, 0.045f, 9); }
    if (L.halo) { b.M(M_METAL, {200, 138, 64, 255}, 0.3f, true).Torus({0, 0.68f, 0.22f}, {0, 0, 1}, 0.42f, 0.022f, 36, 8); for (int i = 0; i < 12; i++) { float a = i * PI / 6; b.Cyl({cosf(a) * 0.42f, 0.68f + sinf(a) * 0.42f, 0.22f}, {cosf(a) * 0.52f, 0.68f + sinf(a) * 0.52f, 0.22f}, 0.014f, 0.005f, 6); } b.Glow(L.visor, 0.4f).Torus({0, 0.68f, 0.215f}, {0, 0, 1}, 0.36f, 0.007f, 36, 6); b.glow = 0; }
    if (L.antenna) { b.M(M_CLOTH, Shade(L.armor, 0.7f)).Bevel({0.04f, 0.32f, 0.21f}, {0.2f, 0.26f, 0.09f}, 0.015f); b.M(M_METAL, {40, 40, 42, 255}, 0.5f, true).Cyl({0.12f, 0.44f, 0.22f}, {0.17f, 1.1f, 0.26f}, 0.006f, 0.003f, 5); }
    for (int s = 0; s < 2; s++) { float g = s ? 1.0f : -1.0f; if (L.plates) { bone(B_UARM_L + s); b.M(M_GUNMETAL, L.armor, 0.5f, true).Ball({g * 0.02f, 0, -0.05f}, {0.085f * k, 0.08f * k, 0.105f}, 12, 8); if (s) { b.M(M_PLAIN, L.trim, 0.6f).Torus({0.02f, 0, -0.12f}, {0, 0, 1}, 0.068f * k, 0.01f, 14, 5); } } }
    bone(B_HEAD);
    Color skin{186, 146, 122, 255};
    if (L.head == 5) Face(b, skin, L.trim, L.bulk > 1 ? 1.0f : 0.1f, L.bulk > 1 ? 0.55f : 0.0f, L.bulk < 0.95f);
    else b.M(M_CLOTH, L.head == 1 ? Shade(L.trim, 0.8f) : Color{52, 54, 60, 255}, 0.9f).Surface(48, 40, [](float u, float v) { return HeadPoint(u, v, 0.6f, 0.003f); }); // cloth hood over the face
    b.M(L.head == 5 ? M_LEATHER : M_CLOTH, L.head == 5 ? skin : Shade(uc, 0.8f), 0.8f).Cyl({0, -0.02f, 0.012f}, {0, 0.07f, 0.004f}, 0.056f, 0.051f, 18, false);
    switch (L.head) {
    case 0: case 4: // steel helmet with a visor and respirator
        Helmet(b, L.armor);
        for (float s : {-1.0f, 1.0f}) { b.M(M_GUNMETAL, {90, 90, 92, 255}, 0.4f, true).Cyl({s * 0.036f, 0.132f, -0.070f}, {s * 0.040f, 0.132f, -0.112f}, 0.032f, 0.030f, 20); b.Glow(L.visor, L.visorGlow * 0.45f).Ball({s * 0.040f, 0.132f, -0.110f}, {0.024f, 0.024f, 0.007f}, 18, 8); b.glow = 0; } b.M(M_LEATHER, {60, 52, 46, 255}, 0.8f).Bevel({0, 0.132f, -0.082f}, {0.155f, 0.024f, 0.03f}, 0.008f); b.M(M_PLAIN, {34, 36, 40, 255}, 0.6f).Bevel({0, 0.055f, -0.082f}, {0.095f, 0.075f, 0.065f}, 0.02f); for (float s : {-1.0f, 1.0f}) b.M(M_METAL, {60, 62, 66, 255}, 0.5f, true).Cyl({s * 0.04f, 0.045f, -0.09f}, {s * 0.062f, 0.032f, -0.13f}, 0.024f, 0.026f, 10);
        if (L.head == 4) { b.M(M_GUNMETAL, L.armor, 0.5f, true).Bevel({0, 0.02f, -0.01f}, {0.27f, 0.12f, 0.25f}, 0.05f); }
        break;
    case 1: // wrapped head and goggles
        b.M(M_CLOTH, L.trim, 0.95f).Ball({0, 0.16f, 0.004f}, {0.1f, 0.1f, 0.113f}, 12, 9); for (int i = 0; i < 3; i++) b.Torus({0, 0.09f + i * 0.035f, 0}, {0.12f, 1, 0.1f * (i - 1)}, 0.095f, 0.016f, 16, 6);
        b.M(M_PLAIN, {40, 30, 24, 255}, 0.5f).Box({0, 0.135f, -0.09f}, {0.16f, 0.035f, 0.03f}); for (float s : {-1.0f, 1.0f}) b.M(M_PLAIN, L.visor, 0.1f).Cyl({s * 0.038f, 0.135f, -0.09f}, {s * 0.038f, 0.135f, -0.12f}, 0.028f, 0.026f, 12);
        b.M(M_CLOTH, Shade(L.under, 0.8f), 0.95f).Ball({0, 0.06f, -0.05f}, {0.075f, 0.055f, 0.07f}, 10, 7); break;
    case 2: // porcelain mask with one slit, under a hood
        b.M(M_PLAIN, {232, 230, 224, 255}, 0.18f).Ball({0, 0.125f, -0.03f}, {0.09f, 0.125f, 0.095f}, 18, 13); b.Glow(L.visor, 0.75f).Bevel({0, 0.15f, -0.118f}, {0.105f, 0.0085f, 0.022f}, 0.003f); b.glow = 0; b.M(M_METAL, {190, 132, 62, 255}, 0.35f, true).Box({0, 0.075f, -0.119f}, {0.006f, 0.085f, 0.01f});
        b.M(M_CLOTH, cc, 0.95f).Surface(44, 34, [=](float u, float v) { // hood: open round the mask, falling to the shoulders
            float a = (u - 0.5f) * 4.5f + PI / 2, t = v * 1.0f, y = Mix(0.285f, -0.02f, powf(t, 1.15f)), r = 0.128f * powf(sinf(std::min(t * 2.4f, PI / 2)), 0.8f) + 0.045f * Smooth((t - 0.72f) / 0.28f), f = 0.006f * sinf(a * 5 + t * 9 + seed) * t; return V3(cosf(a) * (r + f) * 0.93f, y, sinf(a) * (r + f) * 1.06f + 0.016f - 0.03f * (1 - t) * (1 - t)); },
            [=](float u, float v) { return Shade(cc, 0.82f + 0.2f * sinf((u - 0.5f) * 22 + v * 9 + seed) * v); }, true); break;
    case 5: break; // civilians: the face is built above
    default: break;
    }
    for (int s = 0; s < 2; s++) {
        float ar = 0.052f * sqrtf(k);
float q = sqrtf(k), sd = seed + s * 2.1f; auto ends = [](float a, float z) { return [=](float v) { return 0.22f + 0.78f * std::min(1.0f, a * Bump(v, 0.05f, 0.18f) + z * Bump(v, 0.92f, 0.24f)); }; };
        bone(B_UARM_L + s); b.M(M_CLOTH, cc, 0.95f); Sleeve(b, {{-0.062f, 0, 0}, {-0.045f, ar * 0.95f, ar * 0.95f}, {0.0f, ar * 1.20f, ar * 1.20f}, {0.08f, ar * 1.14f, ar * 1.12f}, {UARM * 0.7f, ar * 0.98f, ar * 0.98f}, {UARM, ar, ar}, {UARM + 0.042f, 0, 0}}, sd, 0.012f, ends(0.3f, 1), 24, 26);
        bone(B_FARM_L + s); b.M(M_CLOTH, cc, 0.95f); Sleeve(b, {{-0.045f, 0, 0}, {-0.02f, ar * 0.92f, ar * 0.92f}, {0.05f, ar * 1.06f, ar * 1.04f}, {FARM * 0.5f, ar * 0.95f, ar * 0.93f}, {FARM * 0.82f, ar * 0.84f, ar * 0.82f}, {FARM * 0.9f, ar * 0.6f, ar * 0.6f}}, sd + 1, 0.011f, ends(1, 0.7f), 24, 24); if (L.plates) b.M(M_GUNMETAL, L.armor, 0.5f, true).Bevel({0, 0.0f, -FARM * 0.42f}, {0.1f * sqrtf(k), 0.1f * sqrtf(k), 0.15f}, 0.025f); b.M(M_LEATHER, {84, 78, 72, 255}, 0.85f).Ball({0, 0, -FARM - 0.02f}, {0.034f, 0.042f, 0.05f}, 12, 8); b.Cyl({0, 0, -FARM * 0.82f}, {0, 0, -FARM * 0.95f}, 0.047f, 0.05f, 14, false); { float g = s ? 1.0f : -1.0f; for (int f = 0; f < 4; f++) { float fy = 0.027f - f * 0.018f; b.Capsule({g * 0.018f, fy, -FARM - 0.05f}, {-g * 0.004f, fy, -FARM - 0.085f}, 0.0105f, 0.0095f, 7); b.Capsule({-g * 0.004f, fy, -FARM - 0.085f}, {-g * 0.03f, fy, -FARM - 0.07f}, 0.0095f, 0.0085f, 7); } b.Capsule({-g * 0.024f, 0.02f, -FARM - 0.015f}, {-g * 0.036f, 0.028f, -FARM - 0.06f}, 0.012f, 0.0095f, 7); }
        bone(B_THIGH_L + s); b.M(M_CLOTH, uc, 0.95f); Sleeve(b, {{-0.07f, 0, 0}, {-0.04f, 0.066f * q, 0.070f * q}, {0.03f, 0.092f * q, 0.098f * q}, {0.14f, 0.092f * q, 0.096f * q}, {THIGH * 0.7f, 0.078f * q, 0.080f * q}, {THIGH, 0.070f * q, 0.072f * q}, {THIGH + 0.055f, 0, 0}}, sd + 2, 0.016f, ends(0.8f, 1), 28, 30);
        if (coat) { float g = s ? 1.0f : -1.0f; b.M(M_CLOTH, cc, 0.95f).Surface(26, 16, [=](float u, float v) { float a = (g > 0 ? 0.0f : PI) + (u - 0.5f) * 3.9f, r = 0.112f + 0.032f * v + 0.012f * v * sinf(a * 7 + sd); return V3(cosf(a) * r * q, sinf(a) * r * q, -(0.02f + v * 0.27f)); }, [=](float u, float v) { return Shade(cc, 0.86f + 0.16f * sinf(u * 27 + sd) * v); }, true); } // coat tail that follows the leg if (L.plates && k > 1.1f) b.M(M_GUNMETAL, L.armor, 0.5f, true).Bevel({0, 0.045f, -THIGH * 0.5f}, {0.15f, 0.09f, 0.26f}, 0.025f);
        bone(B_SHIN_L + s); b.M(M_CLOTH, uc, 0.95f); Sleeve(b, {{-0.05f, 0, 0}, {-0.02f, 0.062f * q, 0.064f * q}, {0.06f, 0.072f * q, 0.072f * q}, {0.16f, 0.074f * q, 0.076f * q}, {0.215f, 0.075f * q, 0.077f * q}, {0.235f, 0.058f, 0.058f}}, sd + 3, 0.017f, ends(1, 1), 26, 26); b.M(M_LEATHER, {92, 78, 68, 255}, 0.75f); Sleeve(b, {{0.17f, 0.060f, 0.060f}, {0.20f, 0.0655f, 0.066f}, {0.26f, 0.061f, 0.064f}, {SHIN * 0.8f, 0.051f, 0.054f}, {SHIN, 0.049f, 0.054f}, {SHIN + 0.04f, 0.044f, 0.05f}}, sd + 4, 0.006f, ends(0, 1), 26, 20); if (L.head != 5) b.M(M_GUNMETAL, L.armor, 0.5f, true).Bevel({0, 0.070f * q, -0.03f}, {0.1f, 0.045f, 0.13f}, 0.02f);
        bone(B_FOOT_L + s); auto shoe = [=](float grow, float lo, float hi) { return [=](float u, float v) { Ring p = Profile({{0.078f, 0, 0.010f}, {0.066f, 0.034f, 0.052f}, {0.02f, 0.042f, 0.075f}, {-0.05f, 0.043f, 0.050f}, {-0.12f, 0.050f, 0.026f}, {-0.165f, 0.044f, 0.018f}, {-0.192f, 0, 0.004f}}, v); float a = u * 2 * PI, c = cosf(a), sn = sinf(a), top = hi > 0 ? p.ry - 0.012f : hi, yy = sn > 0 ? Mix(-0.05f, std::max(top, -0.046f), powf(sn, 0.8f)) : Mix(-0.05f, lo, powf(-sn, 0.5f)); if (hi <= 0) yy = sn > 0 ? hi : lo; return V3((c < 0 ? -1 : 1) * powf(fabsf(c), 0.7f) * (p.rx > 0 ? p.rx + grow : 0), yy, p.at * (1 + grow * 4)); }; };
        b.M(M_LEATHER, {86, 72, 62, 255}, 0.7f).Surface(32, 30, shoe(0, -0.066f, 1)); b.M(M_POLYMER, {36, 33, 30, 255}, 0.9f).Surface(32, 24, shoe(0.0055f, -0.084f, -0.063f)); for (int i = 0; i < 4; i++) b.M(M_HESSIAN, {150, 144, 130, 255}, 0.9f).Capsule({-0.019f, 0.036f - i * 0.013f, -0.055f - i * 0.019f}, {0.019f, 0.036f - i * 0.013f, -0.055f - i * 0.019f}, 0.0035f, 0.0035f, 6);
    }
    if (L.cape) {
        bone(B_CAPE); b.M(M_CLOTH, L.coat, 0.98f); 
        b.Surface(40, 18, [=](float u, float v) { float x = u * 2 - 1; return V3(x * (0.2f + 0.15f * v), -0.05f * x * x + 0.02f + (0.010f + 0.026f * v) * sinf(x * 13 + 0.8f * sinf(v * 4)), -v * 0.97f + 0.02f * sinf(x * 6) * v); }, [=](float u, float v) { return Shade(cc, 0.82f + 0.2f * sinf((u * 2 - 1) * 13 + 0.8f * sinf(v * 4)) * (0.3f + 0.7f * v)); }, true);
    }
    model.From(b);
}
void CharacterModel::Build(EnemyType t, Faction f) {
    Look l;
    if (f == Faction::Provost) { l = {{70, 86, 104, 255}, {44, 48, 56, 255}, {92, 104, 116, 255}, {196, 146, 50, 255}, {255, 170, 60, 255}}; }
    else if (f == Faction::Ashcoat) { l = {{120, 74, 52, 255}, {74, 64, 54, 255}, {110, 84, 60, 255}, {168, 156, 136, 255}, {30, 34, 30, 255}}; l.head = 1; l.plates = false; }
    else { l = {{206, 206, 202, 255}, {70, 74, 80, 255}, {188, 192, 194, 255}, {190, 132, 62, 255}, {90, 230, 255, 255}}; l.head = 2; }
    switch (t) {
    case EnemyType::Heavy: l.bulk = 1.38f; l.plates = true; l.head = f == Faction::Choir ? 2 : 4; if (f == Faction::Ashcoat) { l.armor = {120, 90, 66, 255}; } break;
    case EnemyType::Sniper: l.cape = true; if (f == Faction::Provost) l.coat = {84, 92, 92, 255}; else if (f == Faction::Ashcoat) l.coat = {92, 86, 66, 255}; break;
    case EnemyType::Leader: l.antenna = true; l.coat = Shade(l.coat, 0.75f); l.trim = {200, 44, 34, 255}; l.visor = f == Faction::Choir ? l.visor : Color{255, 70, 40, 255}; break;
    case EnemyType::Elite: l.bulk = 1.08f; l.cape = f == Faction::Choir; if (f != Faction::Choir) { l.coat = {38, 42, 50, 255}; l.visor = {255, 70, 40, 255}; } break;
    case EnemyType::BossEke: l = {{84, 62, 44, 255}, {48, 42, 40, 255}, {172, 118, 58, 255}, {220, 170, 80, 255}, {255, 120, 30, 255}}; l.bulk = 1.6f; l.head = 4; l.pack = true; break;
    case EnemyType::BossLorne: l = {{226, 224, 218, 255}, {40, 42, 48, 255}, {60, 64, 72, 255}, {190, 132, 62, 255}, {255, 60, 60, 255}}; l.head = 2; l.cape = true; l.plates = true; break;
    case EnemyType::BossRoe: l = {{46, 40, 44, 255}, {36, 34, 38, 255}, {190, 130, 60, 255}, {232, 220, 196, 255}, {255, 190, 90, 255}}; l.bulk = 1.35f; l.head = 4; l.halo = true; l.cape = true; l.visorGlow = 0.8f; break;
    default: break;
    }
    BuildLook(l);
}
void CharacterModel::BuildPerson(Speaker w) {
    Look l; l.plates = false; l.head = 5;
    switch (w) {
    case Speaker::Dov: l.coat = {96, 104, 92, 255}; l.under = {70, 62, 54, 255}; l.trim = {150, 146, 140, 255}; l.bulk = 1.14f; break;
    case Speaker::Ilke: l.coat = {150, 108, 58, 255}; l.under = {58, 66, 80, 255}; l.trim = {84, 46, 28, 255}; l.bulk = 0.86f; break;
    default: l.coat = {110, 112, 110, 255}; l.under = {60, 60, 64, 255}; l.trim = {70, 62, 54, 255}; break;
    }
    l.armor = {90, 90, 88, 255}; BuildLook(l);
}
void CharacterModel::Submit(Renderer& r, const Matrix* bones, Vector3 p, float glow, float h) const {
    for (auto& part : model.parts) {
        DrawItem d; d.mesh = &part.mesh; d.mat = part.mat; d.xf = MatrixIdentity(); d.bones = bones; d.boneCount = B_COUNT; d.glow = glow;
        d.box = {p + V3(-1.2f, -0.3f, -1.2f) * h, p + V3(1.2f, 2.5f, 1.2f) * h}; r.Submit(d);
    }
}

// ------------------------------------------------------------------ ragdoll
// Point order follows struct Pose.
enum { P_PELVIS, P_NECK, P_HEAD, P_SHL, P_SHR, P_ELL, P_ELR, P_HAL, P_HAR, P_HIL, P_HIR, P_KNL, P_KNR, P_FOL, P_FOR };
struct Link { int a, b; float len, soft; };
static const Link kLinks[] = {
    {P_PELVIS, P_NECK, 0.55f, 1}, {P_NECK, P_HEAD, 0.13f, 1}, {P_NECK, P_SHL, 0.21f, 1}, {P_NECK, P_SHR, 0.21f, 1}, {P_SHL, P_SHR, 0.4f, 1}, {P_PELVIS, P_SHL, 0.53f, 1}, {P_PELVIS, P_SHR, 0.53f, 1},
    {P_SHL, P_ELL, UARM, 1}, {P_ELL, P_HAL, FARM, 1}, {P_SHR, P_ELR, UARM, 1}, {P_ELR, P_HAR, FARM, 1}, {P_PELVIS, P_HIL, 0.105f, 1}, {P_PELVIS, P_HIR, 0.105f, 1}, {P_HIL, P_HIR, 0.2f, 1}, {P_NECK, P_HIL, 0.59f, 1}, {P_NECK, P_HIR, 0.59f, 1},
    {P_HIL, P_KNL, THIGH, 1}, {P_KNL, P_FOL, SHIN, 1}, {P_HIR, P_KNR, THIGH, 1}, {P_KNR, P_FOR, SHIN, 1}, {P_HEAD, P_SHL, 0.28f, 0.3f}, {P_HEAD, P_SHR, 0.28f, 0.3f}};
void Ragdoll::Start(Pose& p, Vector3 vel, Vector3 imp, Vector3 hit) {
    active = true; age = 0; Vector3* q = p.Points();
    for (int i = 0; i < Pose::kPoints; i++) { float w = expf(-Dist(q[i], hit) * 3.0f); Vector3 v = vel * 0.8f + imp * (0.25f + 0.9f * w) + GRng().Unit() * 0.25f; prev[i] = q[i] - v * (1 / 60.0f); }
}
void Ragdoll::Update(Pose& p, const CollisionWorld& w, float dt, float H) {
    if (!active || age > 5) return; // settled bodies cost nothing
    age += dt; Vector3* q = p.Points(); const float h = 1 / 60.0f; (void)dt;
    for (int i = 0; i < Pose::kPoints; i++) {
        Vector3 v = (q[i] - prev[i]) * 0.985f; prev[i] = q[i]; Vector3 n = q[i] + v + V3(0, -15 * h * h, 0);
        float d = Dist(q[i], n);
        if (d > 0.002f) { RayHit r = w.Raycast(q[i], (n - q[i]) * (1 / d), d + 0.05f, C_MOVE); if (r.hit && fabsf(r.normal.y) < 0.5f) { n = r.pos + r.normal * 0.06f; prev[i] = n; } }
        q[i] = n;
    }
    for (int it = 0; it < 7; it++) {
        for (auto& l : kLinks) { Vector3 d = q[l.b] - q[l.a]; float len = std::max(Len(d), 1e-4f), e = (len - l.len * H) / len * 0.5f * l.soft; q[l.a] = q[l.a] + d * e; q[l.b] = q[l.b] - d * e; }
        for (int i = 0; i < Pose::kPoints; i++) {
            float rad = (i == P_PELVIS || i == P_NECK || i == P_HIL || i == P_HIR ? 0.12f : i == P_HEAD ? 0.09f : 0.06f) * H, g = w.GroundHeight(q[i].x, q[i].z, q[i].y + 0.35f);
            if (q[i].y < g + rad) { q[i].y = g + rad; prev[i].x = Mix(prev[i].x, q[i].x, 0.3f); prev[i].z = Mix(prev[i].z, q[i].z, 0.3f); }
        }
    }
    Vector3 sp = Norm(p.neck - p.pelvis), hr = Norm(p.hip[1] - p.hip[0]); p.fwd = Norm(Vector3CrossProduct(sp, hr)); p.look = p.fwd;
    if (Len(p.fwd) < 0.1f) p.fwd = p.look = V3(0, 0, -1);
}
