in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
uniform float uAmount;
uniform float uSharp;
float L(vec2 u) { return dot(texture(uTex, u).rgb, vec3(.299, .587, .114)); }
// Contrast-adaptive sharpening: strongest on faint texture detail, weakest on hard edges.
vec3 sharpen(vec3 c) {
    if (uSharp <= 0.) return c; vec2 p = 1. / vec2(textureSize(uTex, 0));
    vec3 a = texture(uTex, uv + vec2(p.x, 0)).rgb, b = texture(uTex, uv - vec2(p.x, 0)).rgb, d = texture(uTex, uv + vec2(0, p.y)).rgb, e = texture(uTex, uv - vec2(0, p.y)).rgb;
    vec3 mn = min(c, min(min(a, b), min(d, e))), mx = max(c, max(max(a, b), max(d, e))); float k = sqrt(clamp(min(mn.g, 1. - mx.g) / max(mx.g, .02), 0., 1.)) * .20 * uSharp;
    return clamp((c - (a + b + d + e) * k) / (1. - 4. * k), mn * .85, mx * 1.1 + .01);
}
void main() {
    vec2 p = 1. / vec2(textureSize(uTex, 0)); vec3 m = texture(uTex, uv).rgb;
    if (uAmount < .5) { outColor = vec4(sharpen(m), 1); return; }
    float nw = L(uv - p), ne = L(uv + vec2(p.x, -p.y)), sw = L(uv + vec2(-p.x, p.y)), se = L(uv + p), c = dot(m, vec3(.299, .587, .114));
    float mn = min(c, min(min(nw, ne), min(sw, se))), mx = max(c, max(max(nw, ne), max(sw, se)));
    if (mx - mn < max(.035, mx * .11)) { outColor = vec4(sharpen(m), 1); return; }
    vec2 d = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));
    float k = max((nw + ne + sw + se) * .03125, .0078125);
    d = clamp(d / (min(abs(d.x), abs(d.y)) + k), -8., 8.) * p;
    vec3 a = .5 * (texture(uTex, uv + d * (1. / 3. - .5)).rgb + texture(uTex, uv + d * (2. / 3. - .5)).rgb);
    vec3 b = a * .5 + .25 * (texture(uTex, uv - d * .5).rgb + texture(uTex, uv + d * .5).rgb);
    float lb = dot(b, vec3(.299, .587, .114));
    outColor = vec4(lb < mn || lb > mx ? a : b, 1);
}
