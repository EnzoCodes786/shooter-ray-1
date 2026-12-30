// Shared by every scene shader. The loader puts "#version 330" and this file in front of each stage.
#define PI 3.14159265
uniform vec3 uViewPos;
uniform vec3 uSunDir;      // towards the sun or moon
uniform vec3 uSunCol;
uniform vec3 uAmbSky;
uniform vec3 uAmbGround;
uniform vec3 uSkyTop;
uniform vec3 uSkyHorizon;
uniform vec3 uFogCol;
uniform vec4 uFog;         // density, height falloff, base height, volumetric strength
uniform float uTime;

float sat(float x) { return clamp(x, 0.0, 1.0); }
float hash12(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash12(i), hash12(i + vec2(1, 0)), f.x), mix(hash12(i + vec2(0, 1)), hash12(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float a = .5, r = 0.; for (int i = 0; i < 5; i++) { r += a * vnoise(p); p = p * 2.03 + 17.1; a *= .5; } return r; }

// Smooth sky gradient; also used as the environment term for reflections.
vec3 skyGradient(vec3 d) {
    float h = max(d.y, 0.0);
    vec3 c = mix(uSkyHorizon, uSkyTop, 1.0 - exp(-h * 3.2));
    float s = max(dot(d, uSunDir), 0.0);
    c += uSunCol * (0.10 * pow(s, 6.0) + 0.16 * pow(s, 48.0)) * (1.0 - h * .5);
    return c;
}
// Amount of fog between two points, 0..1, for exponential height fog.
float fogAmount(vec3 a, vec3 b) {
    vec3 d = b - a; float L = length(d);
    float k = uFog.y, ha = a.y - uFog.z, dy = d.y * k;
    float integ = abs(dy) > 1e-3 ? (1.0 - exp(-clamp(dy, -40.0, 40.0))) / dy : 1.0;
    return 1.0 - exp(-uFog.x * L * exp(-clamp(ha * k, -3.0, 40.0)) * integ);
}
vec3 fogColor(vec3 viewDir) {
    float s = max(dot(viewDir, uSunDir), 0.0);
    return uFogCol + uSunCol * 0.10 * pow(s, 5.0);
}

// Interleaved gradient noise, a new pattern every frame; temporal anti-aliasing averages it away.
float ign(vec2 p, float frame) { p += 5.588238 * mod(frame, 64.); return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
// Ordered 4x4 dither. blur.fs averages exactly one period, so the pattern cancels completely.
float bayer4(vec2 p) {
    ivec2 i = ivec2(p) & 3; int a = i.x ^ i.y;
    return (float(((a & 1) << 3) | ((i.y & 1) << 2) | (a & 2) | ((i.y & 2) >> 1)) + .5) / 16.;
}
