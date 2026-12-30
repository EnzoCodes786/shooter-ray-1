in vec2 vUV;
uniform sampler2D texture0;
uniform int uCut;           // 1 cut-out plants, 2 scanned model with absent leaves
void main() {
    if (uCut == 0) return;
    float a = texture(texture0, vUV).a;
    if (uCut == 1) { vec2 gx = dFdx(vUV), gy = dFdy(vUV); a *= 1. + max(0., .5 * log2(max(dot(gx, gx), dot(gy, gy)) * 1048576.)) * .28; }
    if (uCut == 1 ? a < .32 : a < .1) discard;
}
