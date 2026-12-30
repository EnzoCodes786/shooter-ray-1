in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 vPos;
out vec2 vUV;
out vec4 vCol;
void main() { vPos = vertexPosition; vUV = vertexTexCoord; vCol = vertexColor; gl_Position = mvp * vec4(vertexPosition, 1); }
