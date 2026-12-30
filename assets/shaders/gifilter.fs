// Smooths the bounced light without crossing edges and blends it with what was gathered in earlier frames.
in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
uniform sampler2D uDepth;
uniform sampler2D uHist;
uniform sampler2D uPrevDepth;
uniform mat4 uInvVP;
uniform mat4 uPrevVP;
uniform float uKeep;     // share of the earlier frames, 0 when there are none
float lin(float d) { const float n = .05, f = 700.; return 2. * n * f / (f + n - (d * 2. - 1.) * (f - n)); }
void main() {
    float raw = textureLod(uDepth, uv, 0.).r, z = lin(raw); vec2 px = 1. / vec2(textureSize(uTex, 0)); vec4 s = texture(uTex, uv), m1 = s, m2 = s * s; float w = 1.;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
        if (x == 0 && y == 0) continue; vec2 u = uv + vec2(x, y) * px * 1.5; float q = exp(-abs(lin(textureLod(uDepth, u, 0.).r) - z) / (z * .025 + .02)) * exp(-float(x * x + y * y) * .16);
        vec4 c = texture(uTex, u); s += c * q; w += q; m1 += c; m2 += c * c;
    }
    s /= w; m1 /= 25.; vec4 dev = sqrt(max(m2 / 25. - m1 * m1, 0.));
    if (uKeep > 0. && raw > .105) {
        vec4 wp = uInvVP * vec4(vec3(uv, raw) * 2. - 1., 1), c = uPrevVP * vec4(wp.xyz / wp.w, 1); vec2 u = c.xy / c.w * .5 + .5;
        if (c.w > 0. && u.x > 0. && u.x < 1. && u.y > 0. && u.y < 1.) {
            float pd = textureLod(uPrevDepth, u, 0.).r; if (pd > .99999 || abs(lin(pd) - c.w) < c.w * .06 + .06) s = mix(s, clamp(texture(uHist, u), s - dev * 1.6 - .01, s + dev * 1.6 + .01), uKeep);
        }
    }
    outColor = max(s, vec4(0));
}
