// Temporal anti-aliasing. The camera is shifted by a fraction of a pixel every frame; earlier frames are moved to where their
// surfaces are now and averaged, limited to colours that occur around the pixel. Works at output size, also when the 3D picture is smaller.
in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;      // a: how much of the pixel is smoke, fire or a tracer
uniform sampler2D uVol;
uniform sampler2D uDepth;
uniform sampler2D uHist;
uniform mat4 uInvVP;
uniform mat4 uPrevVP;
uniform vec2 uJitter;
uniform float uValid;
vec3 enc(vec3 c) { c = c / (1. + max(c.r, max(c.g, c.b))); return vec3(dot(c, vec3(.25, .5, .25)), dot(c, vec3(.5, 0, -.5)), dot(c, vec3(-.25, .5, -.25))); }
vec3 dec(vec3 y) { vec3 c = max(vec3(y.x + y.y - y.z, y.x + y.z, y.x - y.y - y.z), 0.); return c / max(1. - max(c.r, max(c.g, c.b)), .008); }
vec3 history(vec2 u) { // Catmull-Rom in five reads: keeps texture detail that bilinear reads would wash out
    vec2 sz = vec2(textureSize(uHist, 0)), p = u * sz, c = floor(p - .5) + .5, f = p - c;
    vec2 w0 = f * (-.5 + f * (1. - .5 * f)), w1 = 1. + f * f * (-2.5 + 1.5 * f), w2 = f * (.5 + f * (2. - 1.5 * f)), w3 = f * f * (-.5 + .5 * f), w = w1 + w2, a = (c - 1.) / sz, m = (c + w2 / w) / sz, b = (c + 2.) / sz;
    vec4 r = vec4(texture(uHist, vec2(m.x, a.y)).rgb, 1) * w.x * w0.y + vec4(texture(uHist, vec2(a.x, m.y)).rgb, 1) * w0.x * w.y + vec4(texture(uHist, m).rgb, 1) * w.x * w.y + vec4(texture(uHist, vec2(b.x, m.y)).rgb, 1) * w3.x * w.y + vec4(texture(uHist, vec2(m.x, b.y)).rgb, 1) * w.x * w3.y;
    return max(r.rgb / r.a, 0.);
}
void main() {
    vec2 px = 1. / vec2(textureSize(uTex, 0)), su = uv + uJitter; vec3 vol = texture(uVol, uv).rgb;
    float near = 1., here = textureLod(uDepth, su, 0.).r; vec2 at = vec2(0); vec3 m1 = vec3(0), m2 = vec3(0), cur = vec3(0), lo = vec3(9), hi = vec3(-9); float react = 0.;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 o = vec2(x, y) * px; vec4 c = texture(uTex, su + o); float d = textureLod(uDepth, su + o, 0.).r; if (d < near) { near = d; at = o; }
        vec3 e = enc(min(c.rgb, vec3(120)) + (d > .105 ? vol : vec3(0))); if (x == 0 && y == 0) { cur = e; } react = max(react, c.a); m1 += e; m2 += e * e; lo = min(lo, e); hi = max(hi, e);
    }
    if (uValid < .5) { outColor = vec4(dec(cur), 1); return; }
    vec2 pu = uv;
    if (near > .105) { vec4 w = uInvVP * vec4(vec3(uv + at, near) * 2. - 1., 1), c = uPrevVP * vec4(w.xyz / w.w, 1); pu = c.xy / c.w * .5 + .5 - at; }
    if (pu.x < 0. || pu.y < 0. || pu.x > 1. || pu.y > 1.) { outColor = vec4(dec(cur), 1); return; }
    m1 /= 9.; vec3 dev = sqrt(max(m2 / 9. - m1 * m1, 0.)) * 1.15 + .0015; lo = max(lo, m1 - dev); hi = min(hi, m1 + dev);
    vec3 h = enc(history(pu)), mid = (lo + hi) * .5, ext = (hi - lo) * .5 + 1e-4, v = h - mid, a = abs(v / ext); float k = max(a.x, max(a.y, a.z)); if (k > 1.) h = mid + v / k; // clipped towards the middle
    float move = length((pu - uv) / px), blend = mix(.075, .16, sat(move / 24.)); blend = mix(blend, .55, sat(react));
    vec3 o = dec(mix(h, cur, blend)); if (!(dot(o, o) < 1e8)) o = dec(cur); outColor = vec4(o, 1);
}
