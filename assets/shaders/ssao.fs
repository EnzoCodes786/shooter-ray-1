in vec2 uv;
out vec4 outColor;
uniform sampler2D uDepth;
uniform vec4 uProj;      // tan(fov/2)*aspect, tan(fov/2), near, far
float lin(float d) { return 2. * uProj.z * uProj.w / (uProj.w + uProj.z - (d * 2. - 1.) * (uProj.w - uProj.z)); }
vec3 pos(vec2 u) { vec2 sz = vec2(textureSize(uDepth, 0)); u = (floor(u * sz + .01) + .5) / sz; // read and rebuild at the same texel centre
    float z = lin(texture(uDepth, u).r); return vec3((u * 2. - 1.) * uProj.xy * z, -z); }
void main() {
    float raw = texture(uDepth, uv).r;
    if (raw < .105 || raw > .99995) { outColor = vec4(1); return; }
    vec3 p = pos(uv); vec2 px = 1. / vec2(textureSize(uDepth, 0));
    vec3 r = pos(uv + vec2(px.x, 0)) - p, l = p - pos(uv - vec2(px.x, 0)), t = pos(uv + vec2(0, px.y)) - p, b = p - pos(uv - vec2(0, px.y));
    vec3 n = normalize(cross(abs(r.z) < abs(l.z) ? r : l, abs(t.z) < abs(b.z) ? t : b));
    float a = bayer4(gl_FragCoord.xy) * 6.283, occ = 0., rad = .75;
    float sr = clamp(rad / (-p.z * uProj.y) * .5, .004, .16);
    for (int i = 0; i < 14; i++) {
        float f = (float(i) + .5) / 14., an = a + float(i) * 2.39996;
        vec2 o = vec2(cos(an) * uProj.y / uProj.x, sin(an)) * sqrt(f) * sr;
        vec3 v = pos(uv + o) - p; float d2 = dot(v, v);
        occ += max(dot(v, n) - .02 + p.z * .0015, 0.) / (d2 + .06) * smoothstep(rad * rad * 2.2, 0., d2) * .32;
    }
    outColor = vec4(vec3(mix(pow(sat(1. - occ * .55), 1.6), 1., smoothstep(10., 34., -p.z))), 1); // fog hides contact shadows far away
}
