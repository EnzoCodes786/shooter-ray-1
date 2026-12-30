in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
uniform float uFirst;
vec3 s(vec2 o) { vec3 c = texture(uTex, uv + o / vec2(textureSize(uTex, 0))).rgb; return min(c, vec3(30)); }
void main() {
    vec3 c = s(vec2(0)) * .25 + (s(vec2(-1, -1)) + s(vec2(1, -1)) + s(vec2(-1, 1)) + s(vec2(1, 1))) * .125
           + (s(vec2(-2, 0)) + s(vec2(2, 0)) + s(vec2(0, -2)) + s(vec2(0, 2))) * .0625;
    if (uFirst > .5) { float l = max(c.r, max(c.g, c.b)); c *= smoothstep(.7, 2.2, l); }
    outColor = vec4(c, 1);
}
