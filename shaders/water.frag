#version 330 core
in vec3 vWorldPos;
in vec2 vInfo;

uniform float uTime;
uniform float uGrowth;
uniform float uRain;
uniform vec3  uSkyHorizon;
uniform vec3  uSkyZenith;
uniform float uSunStrength;

#include "lighting.glsl"

out vec4 fragColor;

void main() {
    int kind = int(vInfo.x + 0.5);
    // Paddy water drains away as the rice ripens, before the harvest.
    float amount = 1.0;
    if (kind == 0) {
        float g = clamp(uGrowth + vInfo.y, 0.0, 2.0);
        amount = 1.0 - smoothstep(1.35, 1.8, g);
        if (amount < 0.01) discard;
    }

    // Small moving ripples, stronger in the rain.
    vec2 p = vWorldPos.xz;
    float flow = (kind == 1) ? uTime * 0.6 : 0.0;
    vec3 n = normalize(vec3(
        0.04 * sin(p.x * 1.7 + uTime * 1.1 + flow) + 0.03 * sin(p.y * 2.3 - uTime * 0.9)
            + uRain * 0.08 * sin(p.x * 9.0 + uTime * 7.0),
        1.0,
        0.04 * sin(p.y * 1.9 - uTime * 1.3 + flow) + 0.03 * sin(p.x * 2.9 + uTime * 0.7)
            + uRain * 0.08 * sin(p.y * 8.0 - uTime * 6.0)));

    vec3 v = normalize(uEye - vWorldPos);
    float fresnel = 0.06 + 0.94 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    vec3 r = reflect(-v, n);
    vec3 sky = mix(uSkyHorizon, uSkyZenith, clamp(r.y * 1.6, 0.0, 1.0));

    vec3 body = (kind == 0) ? vec3(0.26, 0.27, 0.18)
              : (kind == 1) ? vec3(0.13, 0.20, 0.16) : vec3(0.08, 0.17, 0.16);
    body *= lightAt(vec3(0.0, 1.0, 0.0), vWorldPos);

    float spec = pow(max(dot(r, uLightDir), 0.0), 180.0) * uSunStrength * ((kind == 0) ? 0.7 : 2.0);
    vec3 rgb = mix(body, sky, fresnel) + vec3(1.0, 0.95, 0.85) * spec;
    float alpha = ((kind == 0) ? 0.72 : 0.90) * amount;
    alpha = max(alpha, fresnel * amount);
    fragColor = vec4(applyFog(rgb, vWorldPos), alpha);
}
