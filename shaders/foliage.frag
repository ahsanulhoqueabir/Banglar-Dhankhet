#version 330 core
in vec3  vWorldPos;
in vec3  vNormal;
in vec3  vColor;
in float vLeaf;

#include "lighting.glsl"

out vec4 fragColor;

void main() {
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;                  // thin leaves are lit on both sides
    vec3 light = lightAt(n, vWorldPos);
    // Sunlight shining through leaves from behind.
    light += vLeaf * uDiffuse * max(-dot(n, uLightDir), 0.0) * 0.45;
    vec3 rgb = clamp(vColor * light, 0.0, 1.0);
    fragColor = vec4(applyFog(rgb, vWorldPos), 1.0);
}
