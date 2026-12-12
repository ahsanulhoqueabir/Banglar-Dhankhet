#version 330 core
in vec3 vWorldPos;
in vec2 vInfo;

uniform float uTime;
uniform float uGrowth;
uniform float uRain;
uniform vec3  uSkyHorizon;
uniform vec3  uSkyZenith;
uniform float uSunStrength;
uniform sampler2D uReflection;   // the scene mirrored in the water plane
uniform int   uHasReflection;
uniform vec2  uViewport;

#include "lighting.glsl"

out vec4 fragColor;

float hash12(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

// Expanding rings where raindrops hit the surface. Returns a slope (xz).
vec2 rainRings(vec2 p, float scale, float speed, float seed) {
    vec2 q = p * scale + seed;
    vec2 id = floor(q);
    vec2 f = fract(q) - 0.5;
    float r = hash12(id + seed);
    float t = fract(uTime * speed + r);
    vec2 c = (vec2(hash12(id + 7.1), hash12(id + 3.7)) - 0.5) * 0.5;
    vec2 d = f - c;
    float len = length(d);
    float radius = t * 0.45;
    float ring = exp(-pow((len - radius) / 0.035, 2.0)) * (1.0 - t);
    return (len > 1e-3) ? d / len * ring : vec2(0.0);
}

void main() {
    int kind = int(vInfo.x + 0.5);
    // Paddy water drains away as the rice ripens, before the harvest.
    float amount = 1.0;
    if (kind == 0) {
        float g = clamp(uGrowth + vInfo.y, 0.0, 2.0);
        amount = 1.0 - smoothstep(1.35, 1.8, g);
        if (amount < 0.01) discard;
    }

    // Small moving ripples, stronger in the rain, with rain rings on top.
    vec2 p = vWorldPos.xz;
    float flow = (kind == 1) ? uTime * 0.6 : 0.0;
    vec3 n = vec3(
        0.035 * sin(p.x * 1.7 + uTime * 1.1 + flow) + 0.025 * sin(p.y * 2.3 - uTime * 0.9)
            + 0.012 * sin(p.x * 5.3 + p.y * 3.1 + uTime * 2.3),
        1.0,
        0.035 * sin(p.y * 1.9 - uTime * 1.3 + flow) + 0.025 * sin(p.x * 2.9 + uTime * 0.7)
            + 0.012 * sin(p.y * 4.7 - p.x * 2.3 - uTime * 2.1));
    if (uRain > 0.01) {
        vec2 rings = rainRings(p, 2.2, 1.3, 0.0) + rainRings(p, 3.1, 1.7, 17.0);
        n.xz += rings * 0.35 * uRain;
    }
    n = normalize(n);

    vec3 v = normalize(uEye - vWorldPos);
    float fresnel = 0.05 + 0.95 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    vec3 r = reflect(-v, n);

    // What the water reflects: the mirrored scene, nudged by the ripples.
    vec3 sky = mix(uSkyHorizon, uSkyZenith, clamp(r.y * 1.6, 0.0, 1.0));
    vec3 refl = sky;
    if (uHasReflection == 1) {
        vec2 uv = gl_FragCoord.xy / uViewport + n.xz * 0.06;
        refl = texture(uReflection, clamp(uv, vec2(0.001), vec2(0.999))).rgb;
    }

    // Water colour: muddy brown-green in the paddies, deeper green in the
    // canal, and darker towards the middle of the pond.
    vec3 body;
    float reflectAmt = 1.0;
    if (kind == 0) {
        body = vec3(0.24, 0.24, 0.16);
        reflectAmt = 0.8;
    } else if (kind == 1) {
        body = vec3(0.12, 0.19, 0.15);
        reflectAmt = 0.9;
    } else {
        body = mix(vec3(0.16, 0.24, 0.18), vec3(0.05, 0.12, 0.12), clamp(vInfo.y * 1.4, 0.0, 1.0));
    }
    body *= lightAt(vec3(0.0, 1.0, 0.0), vWorldPos);

    float spec = pow(max(dot(r, uLightDir), 0.0), 180.0) * uSunStrength * ((kind == 0) ? 0.7 : 2.0);
    vec3 rgb = mix(body, refl, fresnel * reflectAmt) + vec3(1.0, 0.95, 0.85) * spec;
    float alpha = ((kind == 0) ? 0.78 : 0.92) * amount;
    alpha = max(alpha, fresnel * amount);
    // Distance fog is already in the reflection; apply it to the surface too.
    fragColor = vec4(applyFog(rgb, vWorldPos), alpha);
}
