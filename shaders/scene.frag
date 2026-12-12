#version 330 core
// Coloured geometry from the DrawList: buildings, trees, the farmer, sky
// and effects. Thin surfaces (leaves, fronds) are lit from both sides.
in vec3 vWorldPos;
in vec3 vNormal;
in vec4 vColor;
in vec3 vEmission;

uniform int uLit;          // 1 = apply lighting
uniform int uFog;          // 1 = apply fog
uniform int uRoundPoints;  // 1 = draw points as soft discs

#include "lighting.glsl"

out vec4 fragColor;

void main() {
    vec4 base = vColor;
    if (uRoundPoints == 1) {
        vec2 d = gl_PointCoord - vec2(0.5);
        float r2 = dot(d, d);
        if (r2 > 0.25) discard;
        base.a *= smoothstep(0.25, 0.12, r2);
    }
    vec3 rgb;
    if (uLit == 1) {
        vec3 n = normalize(vNormal);
        if (!gl_FrontFacing) n = -n;               // two-sided lighting
        rgb = clamp(base.rgb * lightAt(n, vWorldPos) + vEmission, 0.0, 1.0);
    } else {
        rgb = clamp(base.rgb + vEmission, 0.0, 1.0);
    }
    if (uFog == 1) rgb = applyFog(rgb, vWorldPos);
    fragColor = vec4(rgb, base.a);
}
