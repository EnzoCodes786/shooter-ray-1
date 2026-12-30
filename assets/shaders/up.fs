in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
void main() {
    vec2 p = 1. / vec2(textureSize(uTex, 0)); vec3 c = texture(uTex, uv).rgb * 4.;
    c += (texture(uTex, uv + vec2(p.x, 0)).rgb + texture(uTex, uv - vec2(p.x, 0)).rgb + texture(uTex, uv + vec2(0, p.y)).rgb + texture(uTex, uv - vec2(0, p.y)).rgb) * 2.;
    c += texture(uTex, uv + p).rgb + texture(uTex, uv - p).rgb + texture(uTex, uv + vec2(p.x, -p.y)).rgb + texture(uTex, uv + vec2(-p.x, p.y)).rgb;
    outColor = vec4(c / 16., 1);
}
