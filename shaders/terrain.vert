#version 330 core
// Terrain and earthen ridges. Each vertex carries a mix of four ground
// materials: grass, dry soil, wet mud and wet bank.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aSurface;

uniform mat4 uViewProj;
uniform vec4 uClipPlane;   // reflection pass: keep only what is above the water

out vec3 vWorldPos;
out vec3 vNormal;
out vec4 vSurface;

void main() {
    vWorldPos = aPos;
    vNormal = aNormal;
    vSurface = aSurface;
    gl_Position = uViewProj * vec4(aPos, 1.0);
    gl_ClipDistance[0] = dot(vec4(aPos, 1.0), uClipPlane);
}
