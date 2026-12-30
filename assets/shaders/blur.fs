in vec2 uv;
out vec4 outColor;
uniform sampler2D uTex;
void main() {
    vec2 px = 1. / vec2(textureSize(uTex, 0)); vec4 s = vec4(0);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) s += texture(uTex, uv + (vec2(x, y) - 1.5) * px);
    outColor = s / 16.;
}
