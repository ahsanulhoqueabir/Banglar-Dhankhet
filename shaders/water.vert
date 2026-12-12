#version 330 core
// Water surfaces: flooded paddy plots, the canal, the ditch and the pond.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aInfo;   // x: kind (0 paddy, 1 canal, 2 pond), y: growth offset

uniform mat4 uViewProj;

out vec3 vWorldPos;
out vec2 vInfo;

void main() {
    vWorldPos = aPos;
    vInfo = aInfo;
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
