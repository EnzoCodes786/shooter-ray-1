in vec3 vPos;
in vec3 vNrm;
in vec2 vUV;
in vec4 vCol;
in vec2 vSurf;
out vec4 outColor;
uniform sampler2D texture0;     // albedo + roughness
uniform sampler2D texture2;     // normal + occlusion
uniform vec4 colDiffuse;
uniform sampler2D uShadow0;
uniform sampler2D uShadow1;
uniform mat4 uShadowMat0;
uniform mat4 uShadowMat1;
uniform sampler2D uOct;         // octahedral light-distance atlas
uniform int uLightCount;
uniform vec4 uLightPos[24];     // xyz, range
uniform vec4 uLightCol[24];     // rgb, atlas tile (-1 none)
uniform vec4 uTorchPos;         // xyz, on
uniform vec3 uTorchDir;
uniform float uWet;
uniform float uSnow;
uniform int uRoofCount;
uniform vec4 uRoof[8];
uniform vec4 uRoofTop[8];
uniform int uMode;
uniform int uQuality;           // 0 low, 1 medium, 2 high
uniform sampler2D uPrevColor;
uniform sampler2D uPrevDepth;
uniform mat4 uPrevVP;
uniform float uEmissive;
uniform int uScan;             // 1: photo-scanned model, metalness in the normal texture
uniform float uPom;            // relief depth in texture units, 0 = flat
uniform int uDetail;           // quality preset
uniform int uIcon;             // 1: HUD icon, tone-mapped here
uniform sampler2D uGI;         // bounced light (rgb) and ambient occlusion (a) of the last frame
uniform float uGiOn;
uniform float uFrame;          // frame number for noise; below 0 without temporal anti-aliasing

float linZ(float d) { const float n = .05, f = 700.; return 2. * n * f / (f + n - (d * 2. - 1.) * (f - n)); }
vec2 vogel(int i, float n, float turn) { float r = sqrt((float(i) + .5) / n), a = float(i) * 2.39996 + turn; return vec2(cos(a), sin(a)) * r; }
// Sun shadow that is sharp where an object touches the ground and softer with distance from it.
// size: metres covered by the map, range: metres of its depth, tn: slope of the surface against the light
float shadowSoft(sampler2D m, vec3 c, float size, float range, float tn, float turn) {
    int taps = uMode == 2 ? 7 : uDetail > 2 ? 16 : 10, search = uMode == 2 ? 5 : 8; float R = .42 / size, zb = 0., n = 0.;
    for (int i = 0; i < search; i++) { vec2 o = vogel(i, float(search), turn) * R; float d = textureLod(m, c.xy + o, 0.).r; if (d < c.z - .05 / range - length(o) * size * tn / range) { zb += d; n++; } }
    if (n < .5) return 1.;
    float r = clamp((c.z - zb / n) * range * .040, 1.3 * size / float(textureSize(m, 0).x), .42) / size, s = 0.;
    for (int i = 0; i < taps; i++) { vec2 o = vogel(i, float(taps), turn + 1.7) * r; s += step(c.z - length(o) * size * tn / range, textureLod(m, c.xy + o, 0.).r); }
    return s / float(taps);
}
// Short march through last frame's depth: small gaps and feet that the shadow map is too coarse for.
float contact(vec3 p, vec3 l, float len, float noise) {
    for (int i = 0; i < 8; i++) {
        vec3 q = p + l * len * (float(i) + noise) / 8.; vec4 c = uPrevVP * vec4(q, 1); if (c.w < .1) return 1.; vec2 u = c.xy / c.w * .5 + .5; if (min(u.x, u.y) < 0. || max(u.x, u.y) > 1.) return 1.;
        float d = textureLod(uPrevDepth, u, 0.).r; if (d < .105) continue; float gap = c.w - linZ(d); if (gap > .015 + c.w * .004 && gap < .22) return 0.;
    }
    return 1.;
}
// Analytic fit of the reflection integral (Karis, after Lazarov).
vec3 envBrdf(vec3 F0, float rough, float nv) { vec4 r = rough * vec4(-1, -.0275, -.572, .022) + vec4(1, .0425, 1.04, -.04); float a = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y; vec2 ab = vec2(-1.04, 1.04) * a + r.zw; return F0 * ab.x + ab.y; }

float shadowTap(sampler2D m, vec3 c) {
    vec2 sz = vec2(textureSize(m, 0)), t = c.xy * sz - .5, f = fract(t);
    ivec2 b = ivec2(floor(t));
    vec4 d = vec4(texelFetch(m, b, 0).r, texelFetch(m, b + ivec2(1, 0), 0).r, texelFetch(m, b + ivec2(0, 1), 0).r, texelFetch(m, b + ivec2(1, 1), 0).r);
    vec4 s = step(vec4(c.z), d);
    return mix(mix(s.x, s.y, f.x), mix(s.z, s.w, f.x), f.y);
}
float shadowPcf(sampler2D m, vec3 c) {
    if (uQuality == 0) return shadowTap(m, c);
    vec2 px = 1.0 / vec2(textureSize(m, 0));
    float s = 0.;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += shadowTap(m, c + vec3(vec2(x, y) * px * 1.2, 0));
    return s / 9.0;
}
float sunShadow(vec3 p, vec3 n) {
    float nl = sat(dot(n, uSunDir));
    if (uDetail > 1 && uFrame >= 0.) {
        float turn = ign(gl_FragCoord.xy, uFrame) * 6.2832, tn = min(sqrt(1. - nl * nl) / max(nl, .05), 2.5); vec4 a = uShadowMat0 * vec4(p + n * (.02 + .05 * (1. - nl)), 1); vec3 c = a.xyz * .5 + .5; vec2 e = abs(c.xy - .5); float edge = max(e.x, e.y), far = 1.;
        if (edge > .42) { vec4 b = uShadowMat1 * vec4(p + n * .25, 1); vec3 q = b.xyz * .5 + .5; vec2 g = abs(q.xy - .5); if (max(g.x, g.y) < .49 && q.z < 1.) far = shadowSoft(uShadow1, q - vec3(0, 0, .0006), 220., 520., tn, turn); }
        if (edge > .485 || c.z > 1.) return far; return mix(shadowSoft(uShadow0, c - vec3(0, 0, .00016), 52., 240., tn, turn), far, smoothstep(.43, .48, edge));
    }
    vec4 a = uShadowMat0 * vec4(p + n * (0.03 + 0.06 * (1. - nl)), 1); vec3 c = a.xyz * .5 + .5;
    vec2 e = abs(c.xy - .5);
    float edge = max(e.x, e.y);
    float far = 1.0;
    if (edge > .42) {
        vec4 b = uShadowMat1 * vec4(p + n * .25, 1); vec3 q = b.xyz * .5 + .5;
        vec2 g = abs(q.xy - .5);
        if (max(g.x, g.y) < .495 && q.z < 1.) far = shadowPcf(uShadow1, q - vec3(0, 0, .0008));
    }
    if (edge > .495 || c.z > 1.) return far;
    float near = shadowPcf(uShadow0, c - vec3(0, 0, .0006));
    return mix(near, far, smoothstep(.43, .49, edge));
}
vec2 octEnc(vec3 d) {
    d /= abs(d.x) + abs(d.y) + abs(d.z);
    vec2 u = d.y >= 0. ? d.xz : (1. - abs(d.zx)) * vec2(d.x >= 0. ? 1. : -1., d.z >= 0. ? 1. : -1.);
    return u * .5 + .5;
}
float octShadow(int tile, vec3 toP, float dist) {
    vec2 t = octEnc(toP) * 64.0 - .5, f = fract(t);
    ivec2 org = ivec2(tile % 8, tile / 8) * 64, b = ivec2(floor(t)), lo = ivec2(0), hi = ivec2(63);
    float r = dist - .22 - dist * .025;
    vec4 d = vec4(texelFetch(uOct, org + clamp(b, lo, hi), 0).r, texelFetch(uOct, org + clamp(b + ivec2(1, 0), lo, hi), 0).r,
                  texelFetch(uOct, org + clamp(b + ivec2(0, 1), lo, hi), 0).r, texelFetch(uOct, org + clamp(b + ivec2(1, 1), lo, hi), 0).r);
    vec4 s = smoothstep(vec4(r - .15), vec4(r + .15), d);
    return mix(mix(s.x, s.y, f.x), mix(s.z, s.w, f.x), f.y);
}
vec3 brdf(vec3 N, vec3 V, vec3 L, vec3 alb, vec3 F0, float rough, float metal) {
    float nl = sat(dot(N, L)); if (nl <= 0.) return vec3(0);
    vec3 H = normalize(V + L);
    float a = max(rough * rough, .003), a2 = a * a;
    float nh = sat(dot(N, H)), nv = max(dot(N, V), .001), vh = sat(dot(V, H));
    float d = nh * nh * (a2 - 1.) + 1., D = a2 / (PI * d * d);
    float k = (rough + 1.) * (rough + 1.) / 8.;
    float G = 1. / ((nl * (1. - k) + k) * (nv * (1. - k) + k) * 4.);
    vec3 F = F0 + (1. - F0) * pow(1. - vh, 5.);
    return ((1. - F) * (1. - metal) * alb / PI + min(D * G, 60.) * F) * nl;
}
// Marches a reflected ray through last frame's depth buffer.
vec4 screenReflection(vec3 p, vec3 r) {
    float jitter = uFrame < 0. ? hash12(gl_FragCoord.xy) : ign(gl_FragCoord.xy, uFrame), t = .25 + jitter * .3, dt = .35;
    for (int i = 0; i < 22; i++) {
        vec3 q = p + r * t;
        vec4 c = uPrevVP * vec4(q, 1);
        if (c.w <= 0.05) break;
        vec3 s = c.xyz / c.w * .5 + .5;
        if (s.x < 0. || s.x > 1. || s.y < 0. || s.y > 1.) break;
        float d = texture(uPrevDepth, s.xy).r;
        if (d > .11 && s.z > d) {
            float n = .05, f = 700.;
            float zs = 2. * n * f / (f + n - (d * 2. - 1.) * (f - n)), zr = c.w;
            if (zr - zs < dt * 2. + .4) {
                vec2 e = min(s.xy, 1. - s.xy);
                return vec4(min(texture(uPrevColor, s.xy).rgb, vec3(12)), smoothstep(0., .12, min(e.x, e.y)) * (1. - float(i) / 22.));
            }
        }
        t += dt; dt *= 1.22;
    }
    return vec4(0);
}
// Steps a ray through the height map so that brick joints and stones have real depth and hide each other.
vec2 parallax(vec2 uv, vec3 vt, float depth, vec2 gx, vec2 gy) {
    float n = mix(uDetail > 2 ? 30. : 18., 8., vt.z), dl = 1. / n, l = 0.; vec2 st = vt.xy / max(vt.z, .22) * depth / n, u = uv;
    float h = 1. - textureGrad(texture2, u, gx, gy).b, ph = h;
    for (int i = 0; i < 32 && l < h; i++) { u -= st; l += dl; ph = h; h = 1. - textureGrad(texture2, u, gx, gy).b; }
    float a = h - l, b = ph - l + dl; return u + st * (a / min(a - b, -1e-4));
}
void main() {
    vec3 V = normalize(uViewPos - vPos);
    vec2 UV = vUV, gx = dFdx(vUV), gy = dFdy(vUV);
    vec3 Ng = normalize(vNrm);
    // Tangent frame from screen-space derivatives.
    vec3 dp1 = dFdx(vPos), dp2 = dFdy(vPos); vec2 du1 = dFdx(vUV), du2 = dFdy(vUV);
    vec3 p2 = cross(dp2, Ng), p1 = cross(Ng, dp1);
    vec3 T = p2 * du1.x + p1 * du2.x, B = p2 * du1.y + p1 * du2.y;
    float im = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12)), dist = distance(uViewPos, vPos);
    if (uPom > 0. && dist < 16.) {
        vec3 vt = vec3(dot(V, T * im), dot(V, B * im), max(dot(V, Ng), .02));
        UV = parallax(vUV, vt, uPom * smoothstep(16., 9., dist), gx, gy);
    }
    vec4 tex = textureGrad(texture0, UV, gx, gy);
    vec4 ntx = textureGrad(texture2, UV, gx, gy);
    // Small mip levels thin out the leaves; scale coverage back up with distance.
    if (uMode == 2) { float mip = max(0., .5 * log2(max(dot(gx, gx), dot(gy, gy)) * 1048576.)); tex.a *= 1. + mip * .28; if (tex.a < .32) discard; }
    if (uScan == 1 && tex.a < .1) discard;
    vec3 tn; tn.xy = (ntx.xy * 2. - 1.) * (uMode == 0 && uScan == 0 ? 1.7 : 1.);
    float micro = 1.;
    if (uMode == 0 && uScan == 0 && uDetail > 1 && dist < 7.) { // a second, finer layer up close
        float f = smoothstep(7., 2., dist); vec4 dn = textureGrad(texture2, UV * 5.37, gx * 5.37, gy * 5.37); tn.xy += (dn.xy * 2. - 1.) * .9 * f; micro = mix(1., .72 + .55 * dn.b, f);
    }
    float tl = dot(tn.xy, tn.xy); if (tl > .9) tn.xy *= sqrt(.9 / tl); tn.z = sqrt(max(1. - dot(tn.xy, tn.xy), .05));
    vec3 N = normalize(T * im * tn.x + B * im * tn.y + Ng * tn.z);

    vec3 alb = pow(tex.rgb, vec3(2.2)) * pow(vCol.rgb, vec3(2.2)) * colDiffuse.rgb;
    alb *= micro;
    float rough = clamp(vSurf.x * mix(.45, 1.2, tex.a), .05, 1.), metal = vSurf.y, ao = ntx.a;
    if (uMode == 2) { rough = .78; ao = 1.; }
    if (uScan == 1) { rough = clamp(tex.a, .05, 1.); metal = ntx.b; }
    else if (uMode == 0) alb *= mix(.80, 1.14, vnoise(vPos.xz * .31 + vPos.y * .23) * .6 + vnoise(vPos.zx * 1.7 + vPos.y) * .4); // breaks up repetition
    if (uMode == 0 && uScan == 0 && abs(Ng.y) < .4) { // rain streaks and dirt on walls
        float s = abs(Ng.x) > .5 ? vPos.z : vPos.x; alb *= 1. - .38 * smoothstep(.46, .78, fbm(vec2(s * 1.6, vPos.y * .17))); alb *= mix(vec3(.72, .70, .66), vec3(1), smoothstep(0., 1.1, fract(vPos.y / 400.) * 400. + (vnoise(vec2(s * 1.3, 3.)) - .5) * .7));
    }
    // Fine normals that the pixel grid cannot resolve become roughness, so highlights do not sparkle.
    vec3 nx = dFdx(N), ny = dFdy(N); rough = sqrt(min(1., rough * rough + min(.5 * (dot(nx, nx) + dot(ny, ny)), .16)));

    float up = smoothstep(.65, .9, Ng.y);
    float open = 1.;
    for (int i = 0; i < uRoofCount; i++) if (vPos.y < uRoofTop[i].x) {
        vec2 e = min(vPos.xz - uRoof[i].xy, uRoof[i].zw - vPos.xz);
        open *= 1. - smoothstep(-.2, .9, min(e.x, e.y) + (vnoise(vPos.xz * 2.) - .5) * .8);
    }
    if (uSnow > 0. && uMode == 0) {
        float s = smoothstep(.35, .75, N.y + (vnoise(vPos.xz * .8) - .5) * .5) * uSnow * open;
        alb = mix(alb, vec3(.56, .62, .70) * (.8 + .3 * fbm(vPos.xz * .35)), s); rough = mix(rough, .75, s); metal *= 1. - s;
    }
    float puddle = 0.;
    if (uWet > 0. && uMode == 0) {
        puddle = up * smoothstep(.50, .62, fbm(vPos.xz * .22) + (1. - tex.a) * .06) * uWet;
        float damp = uWet * (.45 + .4 * up);
        alb *= mix(1., .55, damp); rough = mix(rough, rough * .62, damp);
        vec2 q = vPos.xz * 3.; float rp = 0.;
        for (int i = 0; i < 2; i++) {
            vec2 c = floor(q), f = fract(q) - .5; float h = hash12(c + float(i) * 7.), ph = fract(uTime * 1.1 + h), l = length(f + (h - .5) * .3);
            rp += sin((l - ph * .5) * 55.) * smoothstep(.09, 0., abs(l - ph * .5)) * (1. - ph); q = q * 1.3 + 4.7;
        }
        N = normalize(mix(N, normalize(vec3(rp * .07, 1., rp * .06)), puddle));
        rough = mix(rough, .06, puddle); alb = mix(alb, alb * .45, puddle);
    }
    vec3 F0 = mix(vec3(.04), alb, metal);
    vec3 col = vec3(0);

    // Occlusion and bounced light were gathered last frame; find this point there.
    vec4 gi = vec4(0, 0, 0, 1);
    if (uGiOn > .5 && uMode != 3) {
        vec4 c = uPrevVP * vec4(vPos, 1); vec2 u = c.xy / c.w * .5 + .5;
        if (c.w > 0. && min(u.x, u.y) > 0. && max(u.x, u.y) < 1.) { float d = textureLod(uPrevDepth, u, 0.).r; if (d > .105 && (d > .99999 || abs(linZ(d) - c.w) < c.w * .05 + .12)) gi = textureLod(uGI, u, 0.); }
        ao *= gi.a;
    }
    float direct = mix(1., gi.a, .45); // corners also lose some direct light
    float nl = dot(N, uSunDir);
    if (dot(uSunCol, vec3(1)) > .002) {
        float s = nl > 0. ? sunShadow(vPos, Ng) : uMode == 2 ? sunShadow(vPos, -Ng) : 0., through = s;
        if (s > 0. && uGiOn > .5 && uMode != 2 && uMode != 3 && dist < 18.) s *= mix(contact(vPos + Ng * .02, uSunDir, .35, ign(gl_FragCoord.yx + 11., uFrame)), 1., smoothstep(12., 18., dist));
        s *= direct;
        col += brdf(N, V, uSunDir, alb, F0, rough, metal) * uSunCol * s * PI;
        if (uMode == 2) col += alb * uSunCol * .9 * (.35 * sat(-nl) + .5 * pow(sat(dot(-V, uSunDir)), 4.)) * through; // light through leaves
    }
    for (int i = 0; i < uLightCount; i++) {
        vec3 l = uLightPos[i].xyz - vPos; float d2 = dot(l, l), r = uLightPos[i].w;
        if (d2 > r * r) continue;
        float d = sqrt(d2), x = d2 / (r * r), w = sat(1. - x * x); l /= max(d, 1e-3);
        if (dot(N, l) <= 0.) continue;
        float s = 1.; int tile = int(uLightCol[i].w);
        if (tile >= 0) s = octShadow(tile, -l, d);
        if (s > 0. && i < 3 && uDetail > 2 && uGiOn > .5 && uMode != 2 && uMode != 3 && dist < 14.) s *= mix(contact(vPos + Ng * .02, l, min(.6, d * .5), ign(gl_FragCoord.yx + 11., uFrame)), 1., smoothstep(9., 14., dist)); // people under a lamp
        if (s > 0.) col += brdf(N, V, l, alb, F0, rough, metal) * uLightCol[i].rgb * (w * w / (d2 + .35)) * s * direct * PI;
    }
    if (uTorchPos.w > 0.) {
        vec3 l = uTorchPos.xyz - vPos; float d2 = dot(l, l), d = sqrt(d2); l /= d;
        float c = dot(-l, uTorchDir), cone = smoothstep(.86, .965, c) * (.75 + .25 * smoothstep(.96, .985, c));
        col += brdf(N, V, l, alb, F0, rough, metal) * vec3(1., .93, .8) * cone * uTorchPos.w * 46. / (d2 + 3.) * smoothstep(48., 20., d);
    }
    // Ambient: hemisphere diffuse plus an approximate environment reflection.
    vec3 amb = mix(uAmbGround, uAmbSky, N.y * .5 + .5);
    if (uMode == 1) amb = amb * 1.4 + .004;  // figures stay readable in shade
    if (uMode == 3) { // held weapons keep their shape in dark rooms: more ambient light and a soft key from above the shoulder
        amb = amb * 2.2 + vec3(.012, .012, .014); vec3 kd = normalize(V + vec3(0, .9, 0) + cross(V, vec3(0, 1, 0)) * .5);
        col += brdf(N, V, kd, alb, F0, max(rough, .28), metal) * (amb * 1.5 + .02) * PI;
    }
    col += amb * alb * (1. - metal) * ao + gi.rgb * alb * (1. - metal);
    vec3 R = reflect(-V, N);
    float nv = sat(dot(N, V));
    vec3 Fr = F0 + (max(vec3(1. - rough), F0) - F0) * pow(1. - nv, 5.);
    if (uMode == 3) Fr = mix(F0, Fr, .15); // no outline of mirrored sky round a held weapon
    vec3 env = mix(amb, mix(uAmbGround, skyGradient(vec3(R.x, abs(R.y), R.z)), smoothstep(-.15, .2, R.y)), sat(dot(uSkyTop + uSkyHorizon, vec3(8.))) * .85);
    env += gi.rgb * .35;
    if (uQuality == 2 && uMode == 0 && rough < .42) {
        vec4 s = screenReflection(vPos + Ng * .04, R);
        env = mix(env, s.rgb, s.a * smoothstep(.42, .14, rough));
    }
    if (uDetail > 1 && uMode != 3) { float so = sat(pow(nv + ao, exp2(-16. * rough - 1.)) - 1. + ao); col += env * envBrdf(F0, rough, nv) * so; }
    else col += env * Fr * ao * (1. - rough * .55);
    col += alb * (1. - vCol.a) * 22. * uEmissive;
    vec3 vd = -V;
    if (uMode != 3) col = mix(col, fogColor(vd), fogAmount(uViewPos, vPos));
    if (uIcon == 1) { col = col * 2.6 + pow(1. - nv, 3.) * .35; col = pow(col / (col + .5), vec3(1. / 2.2)); }
    outColor = vec4(col, uIcon);
}
