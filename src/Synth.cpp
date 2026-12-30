#include "Synth.h"
#include <cstring>

namespace Synth {
namespace {
struct Filter { // state variable filter
    float lp = 0, bp = 0;
    float Low(float x, float f, float q = 0.7f, int rate = RATE) { Step(x, f, q, rate); return lp; }
    float Band(float x, float f, float q, int rate = RATE) { Step(x, f, q, rate); return bp / q; }
    float High(float x, float f, int rate = RATE) { Step(x, f, 0.7f, rate); return x - lp - bp * 1.4f; }
    void Step(float x, float f, float q, int rate) {
        float k = 2 * sinf(PI * std::min(f, rate * 0.16f) / rate);
        lp += k * bp; bp += k * (x - lp - bp / q);
    }
};
float N(Rng& r) { return r.F() * 2 - 1; }
Buf Make(float sec) { return Buf((size_t)(sec * RATE), 0.0f); }
void Normalise(Buf& b, float peak) {
    float m = 1e-6f; for (float v : b) m = std::max(m, fabsf(v));
    for (float& v : b) v *= peak / m;
}
void FadeEnds(Buf& b) {
    size_t n = std::min<size_t>(b.size() / 4, 400);
    for (size_t i = 0; i < n; i++) b[b.size() - 1 - i] *= (float)i / n;
    for (size_t i = 0; i < 30 && i < b.size(); i++) b[i] *= i / 30.0f;
}

// Gunshot: sharp crack, body thump, and a filtered noise tail that suggests space.
Buf Gun(float len, float crack, float body, float bodyHz, float tail, float bright, uint32_t seed) {
    Buf b = Make(len); Rng r(seed); Filter f1, f2, f3;
    float ph = 0;
    for (size_t i = 0; i < b.size(); i++) {
        float t = (float)i / RATE, n = N(r);
        float c = f1.High(n, 1800) * expf(-t * 95) * crack;
        ph += 2 * PI * bodyHz * (1 + 2.2f * expf(-t * 45)) / RATE;
        float th = sinf(ph) * expf(-t * 22) * body;
        float mid = f2.Band(n, bright * (0.35f + expf(-t * 18)), 0.9f) * expf(-t * 26) * 1.5f;
        float ta = f3.Low(n, 900 * expf(-t * 3) + 180) * expf(-t * 5.5f / len) * tail * Sat(t * 60);
        b[i] = tanhf((c + th + mid + ta) * 2.4f);
    }
    // Two early reflections.
    for (float d : {0.043f, 0.089f}) { size_t o = (size_t)(d * RATE); for (size_t i = b.size(); i-- > o;) b[i] += b[i - o] * 0.22f * tail; }
    Normalise(b, 0.9f); FadeEnds(b);
    return b;
}
// Small mechanical clicks at given times.
Buf Mech(float len, std::vector<Vector3> hits, uint32_t seed) { // x time, y pitch, z loudness
    Buf b = Make(len); Rng r(seed);
    for (auto h : hits) {
        Filter f; float p1 = h.y, p2 = h.y * 1.73f;
        for (size_t i = (size_t)(h.x * RATE), k = 0; i < b.size(); i++, k++) {
            float t = (float)k / RATE; if (t > 0.12f) break;
            b[i] += h.z * (f.Band(N(r), p1 * 1.2f, 1.2f) * expf(-t * 90) + 0.35f * sinf(2 * PI * p1 * t) * expf(-t * 70) + 0.25f * sinf(2 * PI * p2 * t) * expf(-t * 100));
        }
    }
    Normalise(b, 0.6f); FadeEnds(b);
    return b;
}
Buf StepSound(int kind, uint32_t seed) { // 0 stone 1 metal 2 dirt 3 snow 4 water
    Buf b = Make(0.24f); Rng r(seed); Filter f, g;
    float pitch = r.R(0.9f, 1.1f);
    for (size_t i = 0; i < b.size(); i++) {
        float t = (float)i / RATE, n = N(r), v = 0, heel = expf(-t * 60), toe = t > 0.07f ? expf(-(t - 0.07f) * 55) * 0.6f : 0;
        switch (kind) {
        case 0: v = f.Band(n, 700 * pitch, 0.8f) * (heel + toe) + sinf(2 * PI * 75 * t) * expf(-t * 40) * 0.8f; break;
        case 1: v = f.Band(n, 1200 * pitch, 2) * (heel + toe) * 0.6f + (sinf(2 * PI * 310 * pitch * t) + 0.6f * sinf(2 * PI * 523 * pitch * t)) * expf(-t * 22) * 0.35f; break;
        case 2: v = f.Low(n, 520 * pitch) * (heel + toe) * 1.4f + g.High(n, 3000) * (heel + toe) * 0.12f; break;
        case 3: { float cr = (r.F() < 0.22f ? n : 0) * Sat(t * 40) * expf(-t * 16); v = f.Band(cr, 1500 * pitch, 0.8f) * 2 + g.Low(n, 300) * heel * 0.8f; break; }
        default: v = f.Band(n, 500 + 1600 * t * 5, 1.6f) * expf(-t * 14) * Sat(t * 50) + sinf(2 * PI * (320 + 900 * t) * t) * expf(-t * 30) * 0.3f; break;
        }
        b[i] = v;
    }
    Normalise(b, 0.5f); FadeEnds(b);
    return b;
}
// Bell partials, tuned like a real church bell: hum, prime, tierce, quint, nominal.
Buf BellTone(float hz, float len, float bright) {
    Buf b = Make(len);
    const float p[8] = {0.5f, 1, 1.183f, 1.506f, 2, 2.514f, 2.662f, 4.166f}, a[8] = {0.55f, 0.7f, 0.6f, 0.25f, 0.6f, 0.2f, 0.18f, 0.12f}, d[8] = {0.5f, 0.9f, 1.1f, 1.8f, 1.6f, 3, 3.4f, 5};
    Rng r(5); Filter f;
    for (int k = 0; k < 8; k++) for (size_t i = 0; i < b.size(); i++) {
        float t = (float)i / RATE;
        b[i] += a[k] * (k > 3 ? bright : 1) * sinf(2 * PI * hz * p[k] * t) * expf(-t * d[k] * 3.2f / len) * (1 + 0.15f * sinf(2 * PI * (0.7f + k * 0.31f) * t));
    }
    for (size_t i = 0; i < b.size() && i < RATE / 10; i++) b[i] += f.Band(N(r), hz * 6, 1) * expf(-(float)i / RATE * 60) * bright;
    Normalise(b, 0.8f); FadeEnds(b);
    return b;
}
Buf Sweep(float len, float f0, float f1, float noise, float decay, float peak) {
    Buf b = Make(len); Rng r(9); Filter f; float ph = 0;
    for (size_t i = 0; i < b.size(); i++) { float t = (float)i / b.size(), hz = Mix(f0, f1, t); ph += 2 * PI * hz / RATE; b[i] = (sinf(ph) * (1 - noise) + f.Band(N(r), hz * 2, 1.2f) * noise * 2) * expf(-t * decay) * Sat(t * 40); }
    Normalise(b, peak); FadeEnds(b);
    return b;
}
Buf Notes(std::vector<Vector2> n, float len, float decay, float peak) { // (time, hz)
    Buf b = Make(len);
    for (auto v : n) for (size_t i = (size_t)(v.x * RATE), k = 0; i < b.size(); i++, k++) { float t = (float)k / RATE; b[i] += (sinf(2 * PI * v.y * t) + 0.35f * sinf(2 * PI * v.y * 2.004f * t) + 0.12f * sinf(2 * PI * v.y * 3.01f * t)) * expf(-t * decay) * Sat(t * 200); }
    Normalise(b, peak); FadeEnds(b);
    return b;
}
} // namespace

Buf Effect(Sfx id) {
    switch (id) {
    case SFX_PISTOL: return Gun(0.55f, 1.0f, 0.8f, 120, 0.55f, 1900, 1);
    case SFX_HEAVY: return Gun(1.0f, 1.0f, 1.5f, 72, 1.0f, 1300, 2);
    case SFX_SMG: return Gun(0.35f, 0.9f, 0.6f, 150, 0.35f, 2300, 3);
    case SFX_RIFLE: return Gun(0.6f, 1.1f, 1.0f, 98, 0.65f, 1700, 4);
    case SFX_BURST: return Gun(0.5f, 1.2f, 0.8f, 125, 0.5f, 2600, 5);
    case SFX_SHOTGUN: return Gun(1.0f, 0.8f, 1.7f, 62, 1.1f, 1000, 6);
    case SFX_SNIPER: return Gun(1.7f, 1.4f, 1.5f, 66, 1.4f, 1500, 7);
    case SFX_ROTARY: return Gun(0.32f, 0.8f, 1.2f, 85, 0.4f, 1200, 8);
    case SFX_FAR: { Buf b = Gun(1.3f, 0.1f, 0.6f, 70, 1.5f, 500, 9); Filter f; for (float& v : b) v = f.Low(v, 700); Normalise(b, 0.7f); return b; }
    case SFX_SUPPRESSED: { Buf b = Gun(0.22f, 0.25f, 0.5f, 190, 0.15f, 900, 41), m = Mech(0.2f, {{0.012f, 1700, 0.6f}, {0.05f, 1100, 0.5f}}, 42); Filter f; for (size_t i = 0; i < b.size(); i++) b[i] = f.Low(b[i], 2400) + (i < m.size() ? m[i] * 0.55f : 0); Normalise(b, 0.55f); FadeEnds(b); return b; }
    case SFX_AUTOSHOT: return Gun(0.7f, 0.9f, 1.6f, 70, 0.8f, 1200, 43);
    case SFX_DMR: return Gun(1.1f, 1.4f, 1.2f, 84, 1.0f, 2000, 44);
    case SFX_LMG: return Gun(0.5f, 1.0f, 1.3f, 82, 0.6f, 1500, 45);
    case SFX_FLAME: { Buf b = Make(0.34f); Rng r(46); Filter f, g; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / b.size(), n = N(r); b[i] = (f.Low(n, 420) * 1.4f + g.Band(n, 1100 + 500 * sinf(t * 9), 0.8f) * 0.5f) * sinf(PI * t); } Normalise(b, 0.55f); FadeEnds(b); return b; }
    case SFX_THUMP: { Buf b = Gun(0.7f, 0.2f, 1.8f, 78, 0.5f, 500, 47), s = Sweep(0.35f, 420, 120, 0.4f, 7, 0.5f); for (size_t i = 0; i < s.size(); i++) b[i] += s[i]; Normalise(b, 0.85f); return b; }
    case SFX_ROCKET: { Buf b = Make(1.6f); Rng r(48); Filter f, g; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE, n = N(r); b[i] = tanhf(f.Low(n, 300 + 1500 * expf(-t * 2)) * 2.2f * expf(-t * 1.9f) + g.High(n, 2600) * 0.5f * expf(-t * 3) + sinf(2 * PI * 58 * t) * expf(-t * 9) * 1.4f); } Normalise(b, 0.95f); FadeEnds(b); return b; }
    case SFX_CROSSBOW: { Buf b = Mech(0.4f, {{0, 300, 1.2f}, {0.01f, 720, 0.8f}, {0.1f, 1900, 0.2f}}, 49); for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; b[i] += sinf(2 * PI * 142 * t) * expf(-t * 16) * 0.5f + sinf(2 * PI * 285 * t) * expf(-t * 24) * 0.25f; } Normalise(b, 0.6f); FadeEnds(b); return b; }
    case SFX_LANCE: { Buf b = BellTone(523, 2.2f, 1.6f), e = Sweep(0.6f, 1400, 90, 0.4f, 4, 1.0f); for (size_t i = 0; i < e.size(); i++) b[i] = b[i] * 0.6f + e[i]; Normalise(b, 0.9f); return b; }
    case SFX_CHARGE: { Buf b = Make(0.78f); for (size_t i = 0; i < b.size(); i++) { float t = (float)i / b.size(), p = 2 * PI * (180 * t + 220 * t * t * t) * 0.78f; b[i] = (sinf(p) + 0.5f * sinf(p * 2.01f) + 0.3f * sinf(p * 3.02f)) * (0.2f + 0.8f * t) * Sat(t * 30); } Normalise(b, 0.45f); FadeEnds(b); return b; }
    case SFX_WHEEL: return Mech(0.09f, {{0, 1700, 1}}, 50);
    case SFX_MAG_OUT: return Mech(0.35f, {{0.0f, 1500, 0.8f}, {0.06f, 700, 1}, {0.16f, 420, 0.4f}}, 11);
    case SFX_MAG_IN: return Mech(0.35f, {{0.0f, 600, 0.6f}, {0.09f, 1100, 1.2f}, {0.11f, 2300, 0.6f}}, 12);
    case SFX_BOLT: return Mech(0.4f, {{0.0f, 1700, 0.8f}, {0.05f, 900, 0.7f}, {0.16f, 1300, 1.2f}, {0.17f, 2600, 0.5f}}, 13);
    case SFX_PUMP: return Mech(0.45f, {{0.0f, 520, 1}, {0.02f, 1300, 0.7f}, {0.18f, 640, 1.1f}, {0.2f, 1700, 0.8f}}, 14);
    case SFX_SHELL: return Mech(0.25f, {{0.0f, 900, 0.7f}, {0.07f, 1600, 1}}, 15);
    case SFX_DRY: return Mech(0.15f, {{0.0f, 2200, 1}}, 16);
    case SFX_SWITCH: return Mech(0.3f, {{0.0f, 500, 0.5f}, {0.1f, 1200, 0.6f}}, 17);
    case SFX_STEP_STONE: return StepSound(0, 21); case SFX_STEP_STONE2: return StepSound(0, 22);
    case SFX_STEP_METAL: return StepSound(1, 23); case SFX_STEP_METAL2: return StepSound(1, 24);
    case SFX_STEP_DIRT: return StepSound(2, 25); case SFX_STEP_DIRT2: return StepSound(2, 26);
    case SFX_STEP_SNOW: return StepSound(3, 27); case SFX_STEP_SNOW2: return StepSound(3, 28);
    case SFX_STEP_WATER: return StepSound(4, 29); case SFX_STEP_WATER2: return StepSound(4, 30);
    case SFX_LAND: { Buf b = Sweep(0.28f, 110, 45, 0.45f, 6, 0.7f); return b; }
    case SFX_HURT: { Buf b = Sweep(0.3f, 170, 80, 0.5f, 5, 0.7f); return b; }
    case SFX_HIT: return Mech(0.08f, {{0, 2600, 1}}, 31);
    case SFX_KILL: return Notes({{0, 1320}, {0.05f, 880}}, 0.28f, 16, 0.5f);
    case SFX_ARMOR: return Notes({{0, 1900}, {0, 2730}, {0, 3390}}, 0.25f, 24, 0.5f);
    case SFX_IMPACT: return Gun(0.18f, 0.6f, 0.5f, 160, 0.2f, 1400, 32);
    case SFX_IMPACT_METAL: { Buf b = Notes({{0, 1250}, {0, 2140}, {0, 3570}, {0, 5100}}, 0.4f, 14, 0.6f); return b; }
    case SFX_WHIZ: return Sweep(0.18f, 2600, 900, 0.85f, 3, 0.5f);
    case SFX_EXPLOSION: {
        Buf b = Make(2.4f); Rng r(33); Filter f, g; float ph = 0;
        for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE, n = N(r); ph += 2 * PI * (32 + 90 * expf(-t * 16)) / RATE; float cr = r.F() < 0.004f ? n * 3 : 0; b[i] = tanhf((f.Low(n, 2600 * expf(-t * 5) + 110) * expf(-t * 2.2f) * 1.9f + sinf(ph) * expf(-t * 3) * 1.4f + g.Band(cr, 1200, 1) * expf(-t * 1.6f)) * 2.2f); }
        Normalise(b, 0.95f); FadeEnds(b); return b;
    }
    case SFX_PIN: return Mech(0.25f, {{0, 3000, 0.7f}, {0.1f, 2200, 1}}, 34);
    case SFX_BOUNCE: return Mech(0.2f, {{0, 1400, 1}, {0.05f, 1700, 0.3f}}, 35);
    case SFX_PICKUP: return Mech(0.3f, {{0, 800, 0.7f}, {0.07f, 1300, 1}}, 36);
    case SFX_HEAL: return Sweep(0.5f, 300, 520, 0.6f, 3, 0.4f);
    case SFX_NAMETAG: return BellTone(1046, 2.0f, 0.6f);
    case SFX_UI_MOVE: return Notes({{0, 740}}, 0.07f, 50, 0.22f);
    case SFX_UI_OK: return Notes({{0, 523}, {0.05f, 784}}, 0.3f, 14, 0.35f);
    case SFX_UI_BACK: return Notes({{0, 523}, {0.05f, 392}}, 0.25f, 16, 0.3f);
    case SFX_OBJECTIVE: return Notes({{0, 392}, {0.13f, 587}, {0.26f, 784}}, 1.0f, 5, 0.4f);
    case SFX_CHECKPOINT: return Notes({{0, 587}, {0.1f, 880}}, 0.7f, 7, 0.3f);
    case SFX_BELL: return BellTone(196, 6, 1);
    case SFX_BELL_GREAT: return BellTone(65.4f, 9, 1.2f);
    case SFX_DOOR: { Buf b = Make(0.7f); Rng r(37); Filter f; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; b[i] = f.Band(N(r), 380 + 300 * t, 2) * Sat(t * 12) * Sat((0.55f - t) * 12) + sinf(2 * PI * 92 * t) * 0.3f * Sat(t * 12) * Sat((0.55f - t) * 12) + (t > 0.55f ? sinf(2 * PI * 80 * t) * expf(-(t - 0.55f) * 40) : 0); } Normalise(b, 0.55f); FadeEnds(b); return b; }
    case SFX_ALARM: { Buf b = Make(1.6f); float ph = 0; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; ph += 2 * PI * (t < 0.8f ? 466 : 349) / RATE; b[i] = tanhf(sinf(ph) * 2 + 0.6f * sinf(ph * 2.01f)) * 0.5f; } Normalise(b, 0.5f); FadeEnds(b); return b; }
    case SFX_USE: return Mech(0.4f, {{0, 420, 1}, {0.12f, 900, 0.6f}, {0.2f, 260, 0.8f}}, 38);
    case SFX_HEART: { Buf b = Make(0.6f); for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; auto th = [&](float o) { float u = t - o; return u > 0 ? sinf(2 * PI * 52 * u) * expf(-u * 20) * Sat(u * 200) : 0.0f; }; b[i] = th(0) + 0.7f * th(0.2f); } Normalise(b, 0.8f); FadeEnds(b); return b; }
    case SFX_SHOCK: { Buf b = BellTone(98, 3, 1.4f), e = Sweep(0.9f, 260, 30, 0.35f, 3, 0.8f); for (size_t i = 0; i < e.size(); i++) b[i] = b[i] * 0.7f + e[i]; Normalise(b, 0.9f); return b; }
    case SFX_GLINT: return Notes({{0, 2093}, {0.06f, 2794}}, 0.7f, 6, 0.35f);
    case SFX_SMOKE: return Sweep(1.2f, 900, 300, 1.0f, 3.5f, 0.5f);
    case SFX_CRUMBLE: { Buf b = Make(2.2f); Rng r(39); Filter f, g; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; float cr = r.F() < 0.012f ? N(r) * 3 : 0; b[i] = f.Low(N(r), 260) * 1.2f * expf(-t * 1.4f) + g.Band(cr, 700, 0.8f) * expf(-t * 1.1f); } Normalise(b, 0.85f); FadeEnds(b); return b; }
    case SFX_MELEE: return Sweep(0.22f, 700, 180, 0.9f, 4, 0.5f);
    case SFX_BREAK: { Buf b = BellTone(311, 2.4f, 2); Rng r(40); Filter f; for (size_t i = 0; i < b.size(); i++) { float t = (float)i / RATE; b[i] += f.High(r.F() < 0.05f ? N(r) : 0, 2500) * expf(-t * 6) * 2; } Normalise(b, 0.85f); FadeEnds(b); return b; }
    default: return Make(0.05f);
    }
}

// A vowel-like fragment: pulse train through three moving formants, with a consonant burst in front.
Buf Syllable(VoiceKind v, int index, bool radio) {
    static const float F[7][3] = {{730, 1090, 2440}, {270, 2290, 3010}, {300, 870, 2240}, {530, 1840, 2480}, {570, 840, 2410}, {440, 1020, 2240}, {490, 1350, 1690}};
    const float pitch[VOICE_COUNT] = {186, 112, 82, 224, 140}, size[VOICE_COUNT] = {1.13f, 1.0f, 0.9f, 1.2f, 1.0f};
    Rng r(1000 + v * 50 + index);
    float len = r.R(0.11f, 0.2f);
    Buf b = Make(len + 0.05f); Filter f[3], c, hp, lp;
    const float* a = F[r.I(0, 6)]; const float* e = F[r.I(0, 6)];
    float cons = r.F(), ph = 0, p0 = pitch[v] * r.R(0.92f, 1.1f), slope = r.R(-0.16f, 0.1f);
    for (size_t i = 0; i < b.size(); i++) {
        float t = (float)i / RATE, u = Sat((t - 0.03f) / len);
        ph += p0 * (1 + slope * u + 0.012f * sinf(t * 34)) / RATE;
        float x = ph - floorf(ph), glot = (x < 0.6f ? sinf(PI * x / 0.6f) : 0) - 0.35f + N(r) * 0.05f, s = 0;
        if (v == VOICE_CHOIR) glot = sinf(2 * PI * ph) + 0.6f * sinf(2 * PI * ph * 1.5f) + 0.4f * sinf(2 * PI * ph * 2.01f);
        for (int k = 0; k < 3; k++) s += f[k].Band(glot, Mix(a[k], e[k], Smooth(u)) * size[v], 7 - k) * (k == 0 ? 1.0f : k == 1 ? 0.6f : 0.35f);
        float env = Sat((t - 0.02f) * 60) * Sat((len + 0.03f - t) * 28);
        float con = c.Band(N(r), cons < 0.4f ? 4800 : cons < 0.7f ? 2200 : 900, 1.2f) * expf(-t * 60) * (cons < 0.85f ? 0.9f : 0.1f);
        float o = s * env + con;
        if (radio) o = tanhf(hp.High(lp.Low(o, 2700), 420) * 2.2f) + N(r) * 0.012f;
        b[i] = o;
    }
    Normalise(b, 0.55f); FadeEnds(b);
    return b;
}

Buf AmbienceLoop(Ambience a) {
    const int R = MUSIC_RATE; const int n = R * 12, x = R * 2; // two extra seconds are cross-faded into the start
    Buf b((size_t)(n + x) * 2, 0.0f);
    for (int ch = 0; ch < 2; ch++) {
        Rng r(500 + a * 7 + ch); Filter f, g, h, k;
        for (int i = 0; i < n + x; i++) {
            float t = (float)i / R, w = N(r), v = 0;
            float s1 = 0.5f + 0.5f * sinf(t * 2 * PI / 6 + ch), s2 = 0.5f + 0.5f * sinf(t * 2 * PI / 4 + 2 * ch + 1);
            switch (a) {
            case AMB_RAIN: v = f.High(w, 2400, R) * 0.16f + g.Band(w, 700, 0.6f, R) * 0.16f + h.Band(r.F() < 0.0016f ? w * 9 : 0, 2600, 5, R) * 0.5f + k.Low(w, 110, 0.7f, R) * 0.5f * s1; break;
            case AMB_TUNNEL: v = k.Low(w, 85, 0.9f, R) * 1.1f + g.Band(w, 240, 3, R) * 0.06f * s1 + h.Band(r.F() < 0.00011f ? w * 60 : 0, 1700, 24, R) * 0.9f; break;
            case AMB_FOUNDRY: v = k.Low(w, 120, 0.8f, R) * 1.0f + 0.1f * sinf(2 * PI * 49 * t) + 0.05f * sinf(2 * PI * 98.5f * t) + f.Band(w, 380, 1, R) * 0.09f * (0.4f + s2) + g.High(w, 3500, R) * 0.03f * s1 + (fmodf(t, 3) < 0.4f ? sinf(2 * PI * 62 * t) * expf(-fmodf(t, 3) * 10) * 0.5f : 0); break;
            case AMB_FOREST: { v = f.Band(w, 480 + 220 * s1, 0.7f, R) * 0.13f * (0.35f + s2) + k.Low(w, 180, 0.7f, R) * 0.25f * s1; float c = fmodf(t + ch * 1.7f, 5.0f); if (c < 0.5f) v += sinf(2 * PI * (2500 + 500 * sinf(c * 60)) * c) * 0.028f * Sat(c * 20) * Sat((0.5f - c) * 8); break; }
            case AMB_SNOW: v = f.Band(w, 420 + 380 * s1, 2.2f, R) * 0.2f * (0.4f + s2) + k.Low(w, 160, 0.7f, R) * 0.5f * s1 + g.High(w, 3500, R) * 0.02f; break;
            case AMB_LAB: v = 0.07f * sinf(2 * PI * 60 * t) + 0.035f * sinf(2 * PI * 120 * t) + 0.012f * sinf(2 * PI * 1000 * t) * s1 + k.Low(w, 220, 0.7f, R) * 0.35f; break;
            case AMB_RIVER: v = f.Band(w, 650, 0.5f, R) * 0.17f * (0.7f + 0.3f * s2) + k.Low(w, 200, 0.7f, R) * 0.6f + g.Band(w, 380 + 200 * s1, 2, R) * 0.07f; break;
            case AMB_BELL: v = k.Low(w, 90, 0.8f, R) * 0.7f + 0.09f * sinf(2 * PI * 65.4f * t) * (0.6f + 0.4f * s1) + 0.05f * sinf(2 * PI * 98.1f * t) * s2 + 0.025f * sinf(2 * PI * 196.5f * t) * s1; break;
            default: break;
            }
            b[i * 2 + ch] = v;
        }
    }
    for (int i = 0; i < x; i++) for (int c = 0; c < 2; c++) { float k = (float)i / x; b[i * 2 + c] = b[i * 2 + c] * sqrtf(k) + b[(n + i) * 2 + c] * sqrtf(1 - k); }
    b.resize((size_t)n * 2); Normalise(b, 0.6f);
    return b;
}

// ------------------------------------------------------------------ music
namespace {
struct Theme { float root; float bpm; int prog[8]; int melody[16]; float bell; };
// Chords are scale degrees in natural minor. Melody uses scale steps, -1 = rest.
const Theme kThemes[6] = {
    {110.0f, 84, {0, 0, 5, 5, 3, 3, 4, 4}, {7, -1, -1, 4, -1, -1, 2, -1, 5, -1, 4, -1, 2, -1, 1, -1}, 1.0f},      // 0 title, city
    {98.0f, 78, {0, 0, 1, 1, 0, 0, 6, 6}, {0, -1, -1, -1, 1, -1, -1, -1, 0, -1, -1, 6, -1, -1, -1, -1}, 0.5f},      // 1 underground
    {82.4f, 104, {0, 0, 0, 5, 3, 3, 4, 4}, {-1, 7, -1, -1, 6, -1, 4, -1, -1, 5, -1, -1, 4, -1, -1, -1}, 0.6f},     // 2 industrial
    {123.5f, 72, {0, 2, 5, 5, 3, 0, 4, 4}, {4, -1, 7, -1, 6, -1, 4, -1, 2, -1, 4, -1, 1, -1, -1, -1}, 1.1f},       // 3 wood, river
    {92.5f, 96, {0, 0, 5, 3, 0, 0, 6, 4}, {7, -1, -1, 6, -1, -1, 4, -1, 7, -1, -1, 9, -1, 8, -1, -1}, 0.7f},       // 4 fort, headquarters
    {130.8f, 66, {5, 2, 0, 4, 5, 2, 3, 4}, {4, -1, 5, 7, -1, 4, -1, 2, 5, -1, 4, 2, -1, 1, 2, -1}, 1.4f},           // 5 endings
};
float Degree(float root, int d) {
    static const int sc[7] = {0, 2, 3, 5, 7, 8, 10};
    int o = d / 7, k = d % 7; if (k < 0) { k += 7; o--; }
    return root * powf(2, o + sc[k] / 12.0f);
}
}
Buf MusicLoop(int theme, bool combat) {
    const Theme& T = kThemes[std::clamp(theme, 0, 5)]; const int R = MUSIC_RATE;
    float beat = 60 / T.bpm; int n = (int)(beat * 32 * R); // eight bars of four
    Buf dry((size_t)n * 2, 0.0f);
    auto add = [&](float t0, float len, float pan, float amp, auto osc) {
        int s = (int)(t0 * R), c = (int)(len * R); float l = sqrtf(1 - pan) * amp, r = sqrtf(pan) * amp;
        for (int i = 0; i < c; i++) { float v = osc((float)i / R); int k = (s + i) % n; dry[k * 2] += v * l; dry[k * 2 + 1] += v * r; }
    };
    Rng rg(theme * 31 + combat);
    if (!combat) {
        for (int b = 0; b < 8; b++) {
            int ch = T.prog[b]; float len = beat * 4.8f;
            for (int k = 0; k < 4; k++) {
                float hz = Degree(T.root * (k == 3 ? 2 : 1), ch + (k == 3 ? 0 : k * 2)), det = rg.R(0.997f, 1.003f);
                add(b * 4 * beat, len, 0.2f + 0.2f * k, 0.075f, [&](float t) { float e = Smooth(t / 1.1f) * Smooth((len - t) / 1.2f), v = 0; for (int h = 1; h < 6; h++) v += (sinf(2 * PI * hz * h * t) + sinf(2 * PI * hz * h * det * t + h)) / (h * h * 0.8f); return v * e; });
            }
            float lo = Degree(T.root / 2, ch);
            add(b * 4 * beat, len, 0.5f, 0.16f, [&](float t) { return sinf(2 * PI * lo * t + 0.4f * sinf(2 * PI * lo * t)) * Smooth(t / 0.6f) * Smooth((len - t) / 1.0f); });
        }
        for (int i = 0; i < 16; i++) if (T.melody[i] >= 0) {
            float hz = Degree(T.root * 4, T.melody[i]);
            add(i * 2 * beat, 3.8f, rg.R(0.3f, 0.7f), 0.075f * T.bell, [&](float t) { return (sinf(2 * PI * hz * t) * expf(-t * 1.4f) + 0.5f * sinf(2 * PI * hz * 1.189f * t) * expf(-t * 2.6f) + 0.4f * sinf(2 * PI * hz * 0.5f * t) * expf(-t) + 0.3f * sinf(2 * PI * hz * 2.0f * t) * expf(-t * 4)) * Sat(t * 300) * Sat((3.8f - t) * 3); });
        }
    } else {
        for (int b = 0; b < 8; b++) for (int s = 0; s < 16; s++) {
            float t0 = (b * 4 + s * 0.25f) * beat;
            static const int kick[16] = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0}, ost[16] = {0, 0, 7, 0, 0, 3, 0, 4, 0, 0, 7, 0, 8, 7, 4, 3};
            if (kick[s]) add(t0, 0.5f, 0.5f, s == 0 ? 0.6f : 0.42f, [&](float t) { return sinf(2 * PI * (46 * t + 5.5f * (1 - expf(-t * 26)))) * expf(-t * 8); });
            if (s == 4 || s == 12) { Rng q(b * 16 + s); Filter f; add(t0, 0.35f, 0.45f, 0.26f, [&](float t) { return (f.Band(N(q), 420, 0.8f, R) * 1.6f + sinf(2 * PI * 128 * t) * 0.5f) * expf(-t * 13); }); }
            { Rng q(b * 16 + s + 400); Filter f; add(t0, 0.06f, 0.62f, s % 4 == 2 ? 0.1f : 0.045f, [&](float t) { return f.High(N(q), 5000, R) * expf(-t * 70); }); }
            float hz = Degree(T.root / 2 * (ost[s] ? 2 : 1), T.prog[b] + ost[s] % 7);
            add(t0, beat * 0.27f, 0.42f, 0.17f, [&](float t) { float v = 0; for (int h = 1; h < 8; h++) v += sinf(2 * PI * hz * h * t) / h * expf(-t * h * 3.2f); return v * Sat(t * 300) * Sat((beat * 0.27f - t) * 60); });
        }
        for (int b = 0; b < 8; b += 2) for (int k = 0; k < 3; k++) {
            float hz = Degree(T.root, T.prog[b] + k * 2), len = beat * 7.6f;
            add(b * 4 * beat, len, 0.25f + 0.25f * k, 0.06f, [&](float t) { float v = 0, op = 2 + 5 * Smooth(t / len); for (int h = 1; h < 8; h++) v += sinf(2 * PI * hz * h * t * (1 + 0.0009f * h)) / h * Sat(op - h + 1); return v * Smooth(t / 0.15f) * Smooth((len - t) / 0.5f) * (0.75f + 0.25f * sinf(2 * PI * t / beat)); });
        }
        add(0, 5, 0.5f, 0.16f, [&](float t) { float hz = T.root; return (sinf(2 * PI * hz * t) + 0.7f * sinf(2 * PI * hz * 1.183f * t) + 0.6f * sinf(2 * PI * hz * 2 * t) * expf(-t)) * expf(-t * 0.9f) * Sat(t * 200) * Sat((5 - t) * 2); });
    }
    // Circular reverb: run the network twice and keep the second pass, so the tail wraps into the start.
    Buf out = dry; float wet = combat ? 0.12f : 0.3f;
    const int cd[2][6] = {{1187, 1361, 1597, 1777, 1933, 2137}, {1213, 1399, 1621, 1801, 1973, 2179}};
    for (int c = 0; c < 2; c++) {
        std::vector<Buf> line(6); int pos[6] = {}; float lp[6] = {};
        for (int k = 0; k < 6; k++) line[k].assign(cd[c][k], 0.0f);
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
            float x = dry[i * 2 + c], s = 0;
            for (int k = 0; k < 6; k++) { float y = line[k][pos[k]]; s += y; lp[k] = lp[k] * 0.35f + y * 0.65f; line[k][pos[k]] = x * 0.4f + lp[k] * (combat ? 0.78f : 0.88f); if (++pos[k] == cd[c][k]) pos[k] = 0; }
            if (pass) out[i * 2 + c] = x + s * wet;
        }
    }
    Normalise(out, combat ? 0.8f : 0.7f);
    return out;
}

std::vector<unsigned char> ToWav(const Buf& b, int rate, int ch) {
    uint32_t bytes = (uint32_t)b.size() * 2; std::vector<unsigned char> o(44 + bytes);
    auto w32 = [&](int p, uint32_t v) { memcpy(&o[p], &v, 4); }; auto w16 = [&](int p, uint16_t v) { memcpy(&o[p], &v, 2); };
    memcpy(&o[0], "RIFF", 4); w32(4, 36 + bytes); memcpy(&o[8], "WAVEfmt ", 8); w32(16, 16); w16(20, 1); w16(22, (uint16_t)ch); w32(24, rate); w32(28, rate * ch * 2); w16(32, (uint16_t)(ch * 2)); w16(34, 16); memcpy(&o[36], "data", 4); w32(40, bytes);
    for (size_t i = 0; i < b.size(); i++) { int16_t v = (int16_t)(std::clamp(b[i], -1.0f, 1.0f) * 32000); memcpy(&o[44 + i * 2], &v, 2); }
    return o;
}
} // namespace Synth
