in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
in vec2 vertexTexCoord2;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 uBones[18];
uniform int uMode;          // 0 static, 1 skinned, 2 foliage, 3 view model, 4 movable prop
invariant gl_Position;
out vec3 vPos;
out vec3 vNrm;
out vec2 vUV;
out vec4 vCol;
out vec2 vSurf;             // roughness, metal
void main() {
    vec4 p = vec4(vertexPosition, 1.0);
    vec3 n = vertexNormal;
    if (uMode == 1) {
        mat4 b = uBones[int(vertexTexCoord2.x + 0.5)];
        p = b * p; n = mat3(b) * n;
    } else if (uMode == 2) {
        float w = vertexTexCoord2.x;                        // sway weight
        float gust = .55 + .75 * smoothstep(.3, .8, vnoise(p.xz * .06 + vec2(uTime * .55, uTime * .2)));
        float t = uTime * 1.3 + p.x * .35 + p.z * .27;
        p.x += w * gust * (sin(t) * .10 + sin(t * 2.7 + p.z) * .035 + sin(t * 7.1 + p.y * 3.) * .012 + .05 * gust);
        p.z += w * gust * (cos(t * .8) * .06 + cos(t * 6.3 + p.x * 2.) * .012);
        p.y -= w * gust * abs(sin(t)) * .02;
    }
    vec4 wp = matModel * p;
    vPos = wp.xyz;
    mat3 M3 = mat3(matModel); vNrm = M3 * (n / max(vec3(dot(M3[0], M3[0]), dot(M3[1], M3[1]), dot(M3[2], M3[2])), vec3(1e-8))); // correct under uneven scaling
    vUV = vertexTexCoord;
    vCol = vertexColor;
    vSurf = vec2(fract(vertexTexCoord2.y), step(1.0, vertexTexCoord2.y));
    gl_Position = mvp * p;
    // The view model lives in the first tenth of the depth range, so it never clips into walls.
    if (uMode == 3) gl_Position.z = gl_Position.z * 0.1 - 0.9 * gl_Position.w;
}
