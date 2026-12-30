in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
uniform sampler2D uAO;
uniform sampler2D uVol;
uniform sampler2D uBloom;
uniform sampler2D uDepth;
uniform vec4 uGrade;      // tint rgb, saturation
uniform vec4 uTone;       // exposure, contrast, vignette, grain
uniform vec4 uFx;         // damage, low-health, chromatic, flash
uniform float uBloomAmt;
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0., 1.); }
void main() {
    vec2 q = uv - .5; float r2 = dot(q, q); vec3 c;
    float ca = uFx.z * r2 * .03 + .0006;
    if (uFx.z > .01) c = vec3(texture(uTex, uv + q * ca).r, texture(uTex, uv).g, texture(uTex, uv - q * ca).b);
    else c = texture(uTex, uv).rgb;
    c *= texture(uAO, uv).r;
    if (texture(uDepth, uv).r > .105) c += texture(uVol, uv).rgb; // no fog in front of the player's own hands
    c += texture(uBloom, uv).rgb * uBloomAmt;
    c *= uTone.x;
    c = aces(c * uGrade.rgb);
    c = pow(c, vec3(1. / 2.2));
    c = mix(vec3(.5), c, uTone.y);
    float l = dot(c, vec3(.2126, .7152, .0722));
    c = mix(vec3(l), c, uGrade.w * (1. - uFx.y * .65));
    // Split tone: cool shadows, bronze highlights.
    c += mix(vec3(-.006, .0, .014), vec3(.016, .006, -.014), l);
    float v = smoothstep(.15, .85, r2 * 1.9);
    c *= 1. - v * uTone.z;
    c = mix(c, vec3(.42, .02, .01), sat(uFx.x) * smoothstep(.08, .42, r2) * .75);
    c = mix(c, vec3(.92, .95, .98), sat(uFx.w));
    c += (hash12(gl_FragCoord.xy + fract(uTime * 7.) * 91.) - .5) * uTone.w;
    outColor = vec4(c, 1);
}
