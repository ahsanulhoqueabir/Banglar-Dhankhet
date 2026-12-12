#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

#include "lighting.glsl"

out vec4 fragColor;

void main() {
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = vec3(-n.x, n.y, -n.z);   // thin blades, both sides lit
    vec3 rgb = clamp(vColor * lightAt(n, vWorldPos), 0.0, 1.0);
    fragColor = vec4(applyFog(rgb, vWorldPos), 1.0);
}
