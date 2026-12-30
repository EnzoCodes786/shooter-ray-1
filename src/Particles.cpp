#include "Particles.h"
#include "Physics.h"

static Rng& R() { return GRng(); }

void Particles::Clear() {
    count = 0; lines.clear(); rings.clear(); lasers.clear(); flares.clear(); drops.clear();
    for (auto& d : decals) d.life = 0;
}
Particles::P* Particles::New() {
    if (count >= kMax || (count > 200 && count >= kMax * amount)) return &pool[R().I(0, count - 1)]; // recycle when full
    return &pool[count++];
}
void Particles::AddDecal(Vector3 p, Vector3 n, float size, uint8_t tile, Color c, float life) {
    Decal& d = decals[decalNext];
    decalNext = (decalNext + 1) % kDecals;
    Vector3 u = Norm(Vector3CrossProduct(fabsf(n.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0), n));
    Vector3 w = Vector3CrossProduct(n, u);
    float a = R().R(0, 6.28f);
    d = {p + n * (0.008f + 0.004f * R().F()), (u * cosf(a) + w * sinf(a)) * size, (w * cosf(a) - u * sinf(a)) * size, c, tile, life};
}

void Particles::Update(float dt, const CollisionWorld* world) {
    clock += dt;
    for (int i = 0; i < count;) {
        P& p = pool[i];
        p.life -= dt;
        if (p.life <= 0) { pool[i] = pool[--count]; continue; }
        p.v.y -= p.grav * dt;
        p.v = p.v * expf(-p.drag * dt);
        Vector3 q = p.p + p.v * dt;
        if (p.bounce && world) {
            float f = world->GroundHeight(p.p.x, p.p.z, p.p.y + 0.1f);
            if (q.y < f + 0.02f) { q.y = f + 0.02f; p.v = V3(p.v.x * 0.5f, -p.v.y * 0.35f, p.v.z * 0.5f); p.spin *= 0.4f; }
        }
        p.p = q; p.rot += p.spin * dt;
        i++;
    }
    for (auto& d : decals) if (d.life > 0) d.life -= dt;
    std::erase_if(lines, [dt](Line& l) { return (l.life -= dt) <= 0; });
    std::erase_if(rings, [dt](RingFx& l) { return (l.life -= dt) <= 0; });
    alive = count;
}

void Particles::UpdateWeather(const Camera3D& cam, float dt, const CollisionWorld* world) {
    int want = 0;
    switch (weather) {
    case Weather::Rain: want = 700; break;
    case Weather::Snow: want = 900; break;
    case Weather::Ash: want = 450; break;
    case Weather::Embers: want = 260; break;
    case Weather::Motes: want = 220; break;
    case Weather::Drips: want = 60; break;
    default: break;
    }
    want = (int)(want * amount);
    const float Rw = weather == Weather::Rain ? 16.0f : 13.0f;
    auto place = [&](Drop& d, bool any) {
        d.p = cam.position + V3(R().R(-Rw, Rw), any ? R().R(-4, 11) : R().R(6, 11), R().R(-Rw, Rw));
        d.seed = R().F();
        d.speed = weather == Weather::Rain ? R().R(17, 23) : weather == Weather::Snow ? R().R(1.0f, 2.2f)
                : weather == Weather::Ash ? R().R(0.4f, 1.0f) : weather == Weather::Embers ? R().R(-1.2f, -0.3f)
                : weather == Weather::Drips ? R().R(6, 9) : R().R(-0.05f, 0.05f);
        // Anything under a roof has a ceiling above it: hide that drop until it is replaced.
        d.floor = -1000;
        if (world && weather != Weather::Motes && weather != Weather::Embers && weather != Weather::Drips) {
            float top = world->GroundHeight(d.p.x, d.p.z, 60);
            d.floor = top;
        } else if (world) d.floor = world->GroundHeight(d.p.x, d.p.z, d.p.y);
    };
    if ((int)drops.size() != want) { drops.resize(want); for (auto& d : drops) place(d, true); }
    for (auto& d : drops) {
        d.p.y -= d.speed * dt;
        if (weather == Weather::Snow || weather == Weather::Ash || weather == Weather::Embers || weather == Weather::Motes) {
            d.p.x += sinf(clock * 0.9f + d.seed * 40) * dt * 0.7f + (weather == Weather::Motes ? 0 : dt * 0.8f);
            d.p.z += cosf(clock * 0.7f + d.seed * 60) * dt * 0.6f;
        } else if (weather == Weather::Rain) d.p.x += dt * 1.8f;
        bool hit = d.p.y < d.floor;
        if (hit && weather == Weather::Rain && d.p.y > d.floor - 1.2f && Dist(d.p, cam.position) < 10 && R().Chance(0.4f)) {
            P* s = New();
            *s = {V3(d.p.x, d.floor + 0.02f, d.p.z), V3(0, 0.6f, 0), 0.16f, 0.16f, 0.03f, 0.09f, 0, 0, 3, 0, {150, 165, 185, 90}, T_DUST, 0, false, false};
        }
        Vector3 rel = d.p - cam.position;
        if (hit || fabsf(rel.x) > Rw + 1 || fabsf(rel.z) > Rw + 1 || rel.y < -7 || rel.y > 13) {
            if (hit || rel.y < -7 || rel.y > 13) place(d, d.speed < 0 || weather == Weather::Motes || rel.y < -7);
            else { // wrap sideways, keeps density when running
                if (rel.x > Rw) d.p.x -= 2 * Rw; else if (rel.x < -Rw) d.p.x += 2 * Rw;
                if (rel.z > Rw) d.p.z -= 2 * Rw; else if (rel.z < -Rw) d.p.z += 2 * Rw;
                if (world && weather != Weather::Motes && weather != Weather::Embers) d.floor = world->GroundHeight(d.p.x, d.p.z, weather == Weather::Drips ? d.p.y : 60.0f);
            }
        }
    }
}

// ------------------------------------------------------------------ drawing
static void QuadV(Vector3 a, Vector3 b, Vector3 c, Vector3 d, int tile, int add, Color col) {
    const float in = 0.004f;
    float u0 = (tile % 4) * 0.25f + in + add, v0 = (tile / 4) * 0.25f + in, u1 = u0 + 0.25f - 2 * in, v1 = v0 + 0.25f - 2 * in;
    rlColor4ub(col.r, col.g, col.b, col.a);
    rlTexCoord2f(u0, v1); rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(u1, v1); rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(u1, v0); rlVertex3f(c.x, c.y, c.z);
    rlTexCoord2f(u0, v0); rlVertex3f(d.x, d.y, d.z);
}
static void Beam(Vector3 cam, Vector3 a, Vector3 b, float w, int tile, int add, Color c) {
    Vector3 s = Norm(Vector3CrossProduct(b - a, cam - a)) * w;
    QuadV(a - s, a + s, b + s, b - s, tile, add, c);
}
void Particles::Draw(const Camera3D& cam, Texture2D atlas) {
    Vector3 f = Norm(cam.target - cam.position), r = Norm(Vector3CrossProduct(f, cam.up)), u = Vector3CrossProduct(r, f);
    auto bill = [&](Vector3 p, float s, float rot, int tile, int add, Color c) {
        Vector3 x = (r * cosf(rot) + u * sinf(rot)) * s, y = (u * cosf(rot) - r * sinf(rot)) * s;
        QuadV(p - x - y, p + x - y, p + x + y, p - x + y, tile, add, c);
    };
    rlSetTexture(atlas.id);
    rlBegin(RL_QUADS);
    auto room = [] { rlCheckRenderBatchLimit(4); };
    for (auto& d : decals) if (d.life > 0 && Dot(d.p - cam.position, f) > -1 && Dist(d.p, cam.position) < 60) {
        room();
        QuadV(d.p - d.u - d.w, d.p + d.u - d.w, d.p + d.u + d.w, d.p - d.u + d.w, d.tile, 0, WithAlpha(d.c, d.c.a / 255.0f * Sat(d.life / 4)));
    }
    if (weather != Weather::None) for (auto& d : drops) {
        if (Dot(d.p - cam.position, f) < 0.2f || d.p.y < d.floor) continue;
        room();
        switch (weather) {
        case Weather::Rain: Beam(cam.position, d.p, d.p + V3(-0.045f, 0.5f, 0), 0.006f, T_STREAK, 0, {190, 205, 225, 105}); break;
        case Weather::Drips: Beam(cam.position, d.p, d.p + V3(0, 0.18f, 0), 0.006f, T_STREAK, 0, {170, 190, 200, 150}); break;
        case Weather::Snow: bill(d.p, 0.018f + d.seed * 0.02f, 0, T_FLAKE, 0, {250, 252, 255, 230}); break;
        case Weather::Ash: bill(d.p, 0.014f + d.seed * 0.022f, clock * (d.seed - 0.5f) * 3, T_SHARD, 0, {165, 160, 155, 190}); break;
        case Weather::Embers: bill(d.p, 0.012f + d.seed * 0.012f, 0, T_SPARK, 6, {255, 130, 40, (unsigned char)(120 + 100 * sinf(clock * 5 + d.seed * 50))}); break;
        case Weather::Motes: bill(d.p, 0.006f + d.seed * 0.006f, 0, T_GLOW, 1, {200, 200, 190, 90}); break;
        default: break;
        }
    }
    // Alpha-blended smoke first, additive light on top.
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < count; i++) {
        P& p = pool[i];
        if ((p.add > 0) != (pass == 1)) continue;
        float t = 1 - p.life / p.max, s = Mix(p.s0, p.s1, sqrtf(t));
        float a = p.c.a / 255.0f * (p.add ? 1 - t * t : std::min(1.0f, (1 - t) * 1.6f) * std::min(1.0f, t * 10 + 0.3f));
        room();
        if (p.stretch) Beam(cam.position, p.p - p.v * 0.022f, p.p + p.v * 0.008f, s, T_STREAK, p.add, WithAlpha(p.c, a));
        else bill(p.p, s, p.rot, p.tile, p.add, WithAlpha(p.c, a));
    }
    for (auto& l : lines) { room(); Beam(cam.position, l.a, l.b, l.w, T_STREAK, 9, WithAlpha(l.c, l.life / l.max)); }
    for (auto& l : lasers) { room(); Beam(cam.position, l.a, l.b, l.w, T_SOLID, 3, l.c); }
    for (auto& g : flares) { room(); bill(g.p, g.s, 0, T_GLOW, std::max(1, (int)g.k), g.c); }
    for (auto& g : rings) {
        float t = 1 - g.life / g.max, rad = Mix(g.r0, g.r1, t);
        const int N = 48;
        for (int i = 0; i < N; i++) {
            float a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N;
            Vector3 d0{cosf(a0), 0, sinf(a0)}, d1{cosf(a1), 0, sinf(a1)};
            Vector3 A = g.p + d0 * rad, B = g.p + d1 * rad, h{0, 0.75f, 0};
            room(); QuadV(A, B, B + h, A + h, T_GLOW, 5, WithAlpha(g.c, 1 - t));
            room(); QuadV(A - d0 * 0.9f, B - d1 * 0.9f, B, A, T_SOLID, 3, WithAlpha(g.c, (1 - t) * 0.4f));
        }
    }
    rlEnd();
    rlSetTexture(0);
    lasers.clear(); flares.clear();
}

// ------------------------------------------------------------------ effects
void Particles::Sparks(Vector3 p, Vector3 n, int c, Color col) {
    for (int i = 0; i < c; i++) {
        Vector3 v = Norm(n + R().Unit() * 0.9f) * R().R(2, 8);
        *New() = {p, v, R().R(0.12f, 0.5f), 0.5f, 0.012f, 0.006f, 0, 0, 12, 1.5f, col, T_STREAK, 9, false, true};
    }
}
void Particles::Smoke(Vector3 p, float s, Color c, float life) {
    *New() = {p, V3(R().R(-0.3f, 0.3f), R().R(0.3f, 0.8f), R().R(-0.3f, 0.3f)), life, life, s * 0.5f, s * 1.6f, R().R(0, 6), R().R(-0.4f, 0.4f), 0, 0.6f, c, T_SMOKE, 0, false, false};
}
void Particles::Impact(Vector3 p, Vector3 n, Surface s) {
    auto puff = [&](Color c, float size, int k) {
        for (int i = 0; i < k; i++) { float l = R().R(0.4f, 0.9f); *New() = {p + n * 0.05f, n * R().R(0.4f, 1.8f) + R().Unit() * 0.5f, l, l, size * 0.4f, size * 1.5f, R().R(0, 6), R().R(-1, 1), -0.2f, 3, c, T_SMOKE, 0, false, false}; }
    };
    auto chips = [&](Color c, int k) {
        for (int i = 0; i < k; i++) { float l = R().R(0.5f, 1.1f); *New() = {p + n * 0.03f, Norm(n + R().Unit() * 0.8f) * R().R(1.5f, 4.5f), l, l, 0.018f, 0.014f, R().R(0, 6), R().R(-12, 12), 10, 0.4f, c, T_SHARD, 0, true, false}; }
    };
    switch (s) {
    case S_METAL: Sparks(p, n, 9); AddDecal(p, n, 0.045f, T_HOLE, {200, 200, 200, 230}); *New() = {p + n * 0.05f, {}, 0.06f, 0.06f, 0.2f, 0.12f, R().R(0, 6), 0, 0, 0, {255, 200, 130, 220}, T_STAR, 6, false, false}; break;
    case S_WOOD: puff({120, 90, 60, 120}, 0.18f, 3); chips({150, 110, 70, 255}, 6); AddDecal(p, n, 0.05f, T_HOLE, {160, 120, 80, 255}); break;
    case S_DIRT: puff({90, 74, 56, 170}, 0.3f, 5); chips({80, 64, 46, 255}, 6); break;
    case S_SNOW: puff({225, 232, 240, 190}, 0.32f, 6); break;
    case S_WATER: puff({150, 170, 180, 140}, 0.2f, 5); break;
    case S_GLASS: chips({190, 215, 220, 200}, 10); Sparks(p, n, 2, {200, 220, 255, 255}); break;
    case S_FLESH: Blood(p, n); break;
    default: puff({150, 146, 138, 150}, 0.24f, 4); chips({130, 126, 118, 255}, 5); Sparks(p, n, 2); AddDecal(p, n, 0.055f, T_HOLE, {190, 186, 178, 255}); break;
    }
}
void Particles::Blood(Vector3 p, Vector3 d) {
    for (int i = 0; i < 6; i++) { float l = R().R(0.25f, 0.6f); *New() = {p, d * R().R(0.5f, 2.5f) + R().Unit() * 0.9f, l, l, 0.04f, 0.16f, R().R(0, 6), 0, 4, 1.5f, {96, 12, 10, 190}, i < 3 ? (uint8_t)T_BLOOD : (uint8_t)T_SMOKE, 0, false, false}; }
}
void Particles::Muzzle(Vector3 p, Vector3 d, float k) {
    *New() = {p + d * 0.08f, d * 2.0f, 0.045f, 0.045f, 0.13f * k, 0.2f * k, R().R(0, 6), 0, 0, 0, {255, 196, 120, 255}, T_STAR, 12, false, false};
    *New() = {p + d * 0.22f * k, d * 3.0f, 0.035f, 0.035f, 0.07f * k, 0.13f * k, R().R(0, 6), 0, 0, 0, {255, 170, 90, 255}, T_FIRE, 10, false, false};
    *New() = {p, d * 1.4f + V3(0, 0.3f, 0), 0.5f, 0.5f, 0.05f * k, 0.26f * k, R().R(0, 6), 0.6f, -0.3f, 2, {170, 168, 164, 46}, T_SMOKE, 0, false, false};
    for (int i = 0; i < 2; i++) *New() = {p, Norm(d + R().Unit() * 0.3f) * R().R(6, 12), 0.09f, 0.09f, 0.008f, 0.004f, 0, 0, 5, 1, {255, 190, 110, 255}, T_STREAK, 8, false, true};
}
void Particles::Flame(Vector3 p, Vector3 v, float size, float life) {
    *New() = {p, v, life, life, size * 0.35f, size, R().R(0, 6), R().R(-3, 3), -2.2f, 1.6f, {255, (unsigned char)R().I(120, 175), 60, 235}, T_FIRE, 5, false, false};
    if (R().Chance(0.25f)) *New() = {p, v * 0.6f + V3(0, 0.8f, 0), life * 2.2f, life * 2.2f, size * 0.5f, size * 1.7f, R().R(0, 6), 0.5f, -1.2f, 1.5f, {40, 37, 35, 70}, T_SMOKE, 0, false, false};
}
void Particles::Tracer(Vector3 a, Vector3 b, Color c, float w) {
    if ((int)lines.size() < kLines) lines.push_back({a, b, c, w, 0.07f, 0.07f});
}
void Particles::Explosion(Vector3 p, float k) {
    *New() = {p, {}, 0.12f, 0.12f, 1.2f * k, 2.6f * k, 0, 0, 0, 0, {255, 220, 170, 255}, T_GLOW, 14, false, false};
    for (int i = 0; i < 16; i++) { float l = R().R(0.25f, 0.6f); *New() = {p + R().Unit() * 0.3f * k, R().Unit() * R().R(1, 5) * k + V3(0, 1.5f, 0), l, l, 0.35f * k, 1.2f * k, R().R(0, 6), R().R(-2, 2), -2, 3, {255, 140, 50, 255}, T_FIRE, 7, false, false}; }
    for (int i = 0; i < 18; i++) { float l = R().R(1.6f, 3.8f); unsigned char g = (unsigned char)R().I(36, 74); *New() = {p + R().Unit() * 0.5f * k, R().Unit() * R().R(0.8f, 3.2f) * k + V3(0, 1.2f, 0), l, l, 0.6f * k, 2.3f * k, R().R(0, 6), R().R(-0.6f, 0.6f), -0.7f, 1.8f, {g, g, g, 200}, T_SMOKE, 0, false, false}; }
    for (int i = 0; i < 16; i++) { float l = R().R(1.0f, 2.2f); *New() = {p, Norm(R().Unit() + V3(0, 1, 0)) * R().R(4, 12), l, l, 0.05f, 0.03f, 0, R().R(-14, 14), 12, 0.2f, {60, 54, 48, 255}, T_SHARD, 0, true, false}; }
    Sparks(p, V3(0, 1, 0), 26);
    AddDecal(V3(p.x, p.y - 0.2f, p.z), V3(0, 1, 0), 1.5f * k, T_SCORCH, {60, 56, 52, 220});
    Ring(p, 0.4f, 4.5f * k, 0.25f, {255, 190, 130, 90});
}
void Particles::Ring(Vector3 p, float r0, float r1, float life, Color c) { rings.push_back({p, r0, r1, life, life, c}); }
void Particles::Shell(Vector3 p, Vector3 v, bool big) {
    float s = big ? 0.02f : 0.011f;
    *New() = {p, v, 1.6f, 1.6f, s, s, R().R(0, 6), R().R(-22, 22), 10, 0.1f, big ? Color{170, 50, 40, 255} : Color{214, 168, 84, 255}, T_SHARD, 0, true, false};
}
void Particles::Laser(Vector3 a, Vector3 b, Color c, float w) { lasers.push_back({a, b, c, w, 1, 1}); }
void Particles::Flare(Vector3 p, float s, Color c, float k) { flares.push_back({p, s, c, k}); }
