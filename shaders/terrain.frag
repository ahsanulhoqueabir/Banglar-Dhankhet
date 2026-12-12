#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
in vec4 vSurface;

uniform sampler2DArray uGround;   // layers: grass, soil, mud, bank
uniform sampler2D      uMacro;    // large-scale variation
uniform float          uWetness;  // 0 dry .. 1 soaked by rain

#include "lighting.glsl"

out vec4 fragColor;

void main() {
    vec2 uv = vWorldPos.xz;
    float macro = texture(uMacro, uv / 70.0).r;
    float detail = texture(uMacro, uv / 9.0).r;

    vec3 grass = texture(uGround, vec3(uv / 3.2, 0.0)).rgb;
    vec3 soil  = texture(uGround, vec3(uv / 2.6, 1.0)).rgb;
    vec3 mud   = texture(uGround, vec3(uv / 3.0, 2.0)).rgb;
    vec3 bank  = texture(uGround, vec3(uv / 2.8, 3.0)).rgb;

    // Sharpen the blend with detail noise so edges look natural, not smeared.
    vec4 w = vSurface * (0.6 + 0.8 * vec4(detail, 1.0 - detail, detail, 1.0 - detail));
    w = pow(w, vec4(1.6));
    w /= max(w.x + w.y + w.z + w.w, 1e-4);
    vec3 albedo = grass * w.x + soil * w.y + mud * w.z + bank * w.w;

    // Large patches of slightly different tone, and darker ground when wet.
    albedo *= 0.82 + 0.36 * macro;
    albedo = mix(albedo, albedo * vec3(0.62, 0.64, 0.66), uWetness * (0.5 + 0.5 * w.y));

    vec3 n = normalize(vNormal);
    vec3 rgb = clamp(albedo * lightAt(n, vWorldPos), 0.0, 1.0);
    fragColor = vec4(applyFog(rgb, vWorldPos), 1.0);
}
