// Half-size pass: ambient occlusion (a) and one bounce of light gathered from the picture itself (rgb).
in vec2 uv;
out vec4 outColor;
uniform sampler2D uDepth;
uniform sampler2D uColor;
uniform vec4 uProj;      // tan(fov/2)*aspect, tan(fov/2), near, far
uniform float uFrame;
uniform int uTaps;
float lin(float d) { return 2. * uProj.z * uProj.w / (uProj.w + uProj.z - (d * 2. - 1.) * (uProj.w - uProj.z)); }
vec3 pos(vec2 u) { vec2 sz = vec2(textureSize(uDepth, 0)); u = (floor(u * sz + .01) + .5) / sz;
    float z = lin(textureLod(uDepth, u, 0.).r); return vec3((u * 2. - 1.) * uProj.xy * z, -z); }
void main() {
    float raw = textureLod(uDepth, uv, 0.).r;
    if (raw < .105 || raw > .99999) { outColor = vec4(0, 0, 0, 1); return; }
    vec3 p = pos(uv); vec2 px = 1. / vec2(textureSize(uDepth, 0));
    vec3 r = pos(uv + vec2(px.x, 0)) - p, l = p - pos(uv - vec2(px.x, 0)), t = pos(uv + vec2(0, px.y)) - p, b = p - pos(uv - vec2(0, px.y));
    vec3 n = normalize(cross(abs(r.z) < abs(l.z) ? r : l, abs(t.z) < abs(b.z) ? t : b));
    const float R = 3.4; float full = R / (-p.z * uProj.y) * .5, sr = min(full, .42), Rw = R * sr / full; // a ball of this radius, limited near the camera
    float turn = ign(gl_FragCoord.xy, uFrame) * 6.2832, jit = ign(gl_FragCoord.yx + 37., uFrame), N = float(uTaps), occ = 0.; vec3 gi = vec3(0);
    for (int i = 0; i < uTaps; i++) {
        float f = (float(i) + jit) / N, an = turn + float(i) * 2.39996; vec2 u = uv + vec2(cos(an) * uProj.y / uProj.x, sin(an)) * max(f * f * sr, 1.5 * px.y);
        if (u.x < 0. || u.y < 0. || u.x > 1. || u.y > 1.) continue;
        if (textureLod(uDepth, u, 0.).r < .105) continue; // the player's own hands
        vec3 v = pos(u) - p; float d2 = dot(v, v), d = sqrt(d2) + 1e-4, c = max(dot(v, n) / d - .06 + p.z * .0008, 0.);
        occ += c * f * smoothstep(1.35, .15, d);
        vec3 L = min(textureLod(uColor, u, 0.).rgb, vec3(7)); gi += L * c * (2. * Rw * Rw * f * f * f / (d2 + .12)) * smoothstep(R * 1.6, R * .5, d);
    }
    float ao = pow(sat(1. - occ / N * 4.2), 1.5);
    outColor = vec4(gi / N, mix(ao, 1., smoothstep(25., 70., -p.z)));
}
