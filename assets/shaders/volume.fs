in vec2 uv;
out vec4 outColor;
uniform sampler2D uDepth;
uniform mat4 uInvVP;
uniform sampler2D uShadow0;
uniform sampler2D uShadow1;
uniform mat4 uShadowMat0;
uniform mat4 uShadowMat1;
uniform int uLightCount;
uniform vec4 uLightPos[24];
uniform vec4 uLightCol[24];
uniform vec4 uTorchPos;
uniform vec3 uTorchDir;
uniform int uSteps;
float vis(vec3 p) {
    vec4 a = uShadowMat0 * vec4(p, 1); vec3 c = a.xyz * .5 + .5;
    if (max(abs(c.x - .5), abs(c.y - .5)) < .49) return c.z > 1. ? 1. : step(c.z - .001, texture(uShadow0, c.xy).r);
    a = uShadowMat1 * vec4(p, 1); c = a.xyz * .5 + .5;
    if (max(abs(c.x - .5), abs(c.y - .5)) < .49) return c.z > 1. ? 1. : step(c.z - .001, texture(uShadow1, c.xy).r);
    return 1.;
}
void main() {
    float d = texture(uDepth, uv).r; if (d < .105) d = .9995;
    vec4 w = uInvVP * vec4(vec3(uv, d) * 2. - 1., 1); vec3 P = w.xyz / w.w, r = P - uViewPos; float L = min(length(r), 70.); r = normalize(r);
    vec3 acc = vec3(0); float j = bayer4(gl_FragCoord.xy);
    if (dot(uSunCol, vec3(1)) > .002 && uSteps > 0) {
        float g = .62, c = dot(r, uSunDir), ph = (1. - g * g) / (4. * PI * pow(1. + g * g - 2. * g * c, 1.5)), T = 0.;
        float dt = L / float(uSteps);
        for (int i = 0; i < uSteps; i++) {
            vec3 p = uViewPos + r * (float(i) + j) * dt;
            T += vis(p) * exp(-clamp((p.y - uFog.z) * uFog.y, -2., 30.)) * exp(-uFog.x * (float(i) + j) * dt);
        }
        acc += uSunCol * T * dt * ph * uFog.x * 2.2;
    }
    // Closed-form in-scatter of each point light along the view ray.
    for (int i = 0; i < uLightCount; i++) {
        vec3 q = uViewPos - uLightPos[i].xyz; float b = dot(r, q), c = dot(q, q), h = sqrt(max(c - b * b, 0.) + .4);
        if (h > uLightPos[i].w) continue;
        float s = (atan((L + b) / h) - atan(b / h)) / h, e = sat(1. - h / uLightPos[i].w);
        acc += uLightCol[i].rgb * s * e * e * .012 * (.4 + uFog.x * 16.);
    }
    if (uTorchPos.w > 0.) {
        float T = 0.; for (int i = 0; i < 10; i++) { float t = (float(i) + j) * min(L, 16.) / 10.; vec3 p = uViewPos + r * t, l = p - uTorchPos.xyz; float dd = length(l);
            T += smoothstep(.88, .97, dot(l / max(dd, .01), uTorchDir)) / (dd * dd + 3.); }
        acc += vec3(1., .93, .8) * T * min(L, 16.) / 10. * uFog.x * 1.5 * uTorchPos.w;
    }
    outColor = vec4(min(acc * uFog.w, vec3(8)), 1);
}
