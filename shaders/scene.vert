#version 330 core
// Scene geometry arrives already in world space (see DrawList).
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec3 aEmission;

uniform mat4  uViewProj;
uniform vec4  uClipPlane;   // reflection pass: keep only what is above the water
uniform float uPointSize;

out vec3 vWorldPos;
out vec3 vNormal;
out vec4 vColor;
out vec3 vEmission;

void main() {
    vWorldPos   = aPos;
    vNormal     = aNormal;
    vColor      = aColor;
    vEmission   = aEmission;
    gl_Position = uViewProj * vec4(aPos, 1.0);
    gl_ClipDistance[0] = dot(vec4(aPos, 1.0), uClipPlane);
    gl_PointSize = uPointSize;
}
