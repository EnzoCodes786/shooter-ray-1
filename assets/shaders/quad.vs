in vec3 vertexPosition;
in vec2 vertexTexCoord;
out vec2 uv;
void main() { uv = vertexPosition.xy * .5 + .5; gl_Position = vec4(vertexPosition.xy, 0.9999999, 1); }
