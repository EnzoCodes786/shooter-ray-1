in vec3 vPos;
in vec2 vUV;
in vec4 vCol;
out vec4 outColor;
uniform sampler2D texture0;
uniform sampler2D uPrevDepth;
uniform mat4 uPrevVP;
uniform float uSoft;         // 1: last frame's depth is available
// Fades where the sprite meets a surface, so that smoke has no hard cut line.
float soften() {
    if (uSoft < .5) return 1.; vec4 c = uPrevVP * vec4(vPos, 1); vec2 u = c.xy / c.w * .5 + .5; if (c.w <= 0. || min(u.x, u.y) < 0. || max(u.x, u.y) > 1.) return 1.;
    float d = textureLod(uPrevDepth, u, 0.).r; if (d < .105) return 1.; const float n = .05, f = 700.; float z = 2. * n * f / (f + n - (d * 2. - 1.) * (f - n)); return z < c.w - .6 ? 1. : sat((z - c.w) / .45 + .12);
}
// The whole part of u selects the blend: 0 = lit alpha, n = additive with strength n.
void main() {
    float add = floor(vUV.x);
    vec4 t = texture(texture0, vec2(vUV.x - add, vUV.y));
    vec3 c = pow(vCol.rgb, vec3(2.2)); float a = t.a * vCol.a; if (add < 1. && vCol.a < .97) a *= soften(); // decals are opaque and stay whole
    float fog = fogAmount(uViewPos, vPos);
    if (add > 0.) { outColor = vec4(c * mix(t.rgb, vec3(1), .5) * a * add * (1. - fog), uSoft * .3 * a); return; } // the last number tells temporal anti-aliasing that this moves
    vec3 l = c * t.rgb * (uAmbSky * 1.1 + uAmbGround + uSunCol * .35);
    l = mix(l, fogColor(normalize(vPos - uViewPos)), fog);
    outColor = vec4(l * a, a);
}
