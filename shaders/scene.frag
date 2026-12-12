#version 330 core
// Lighting model: a directional sun/moon light, a soft ambient term, an
// optional lantern point light with distance attenuation, emission for
// glowing objects and linear distance fog. Thin surfaces (leaves, fronds)
// are lit from both sides.
in vec3 vWorldPos;
in vec3 vNormal;
in vec4 vColor;
in vec3 vEmission;

uniform int   uLit;          // 1 = apply lighting
uniform int   uFog;          // 1 = apply fog
uniform int   uRoundPoints;  // 1 = draw points as soft discs

uniform vec3  uEye;
uniform vec3  uAmbient;      // sun/moon ambient colour
uniform vec3  uDiffuse;      // sun/moon diffuse colour
uniform vec3  uLightDir;     // unit vector towards the main light
uniform vec3  uSceneAmbient; // constant fill light

uniform int   uLanternOn;
uniform vec3  uLanternPos;
uniform vec3  uLanternColor;
uniform vec3  uLanternAtten; // constant, linear, quadratic

uniform vec3  uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

out vec4 fragColor;

void main() {
    vec4 base = vColor;
    if (uRoundPoints == 1) {
        vec2 d = gl_PointCoord - vec2(0.5);
        float r2 = dot(d, d);
        if (r2 > 0.25) discard;
        base.a *= smoothstep(0.25, 0.12, r2);
    }

    vec3 rgb = base.rgb;
    if (uLit == 1) {
        vec3 n = normalize(vNormal);
        if (!gl_FrontFacing) n = -n;               // two-sided lighting
        vec3 light = uSceneAmbient + uAmbient
                   + uDiffuse * max(dot(n, uLightDir), 0.0);
        if (uLanternOn == 1) {
            vec3 toL = uLanternPos - vWorldPos;
            float d = length(toL);
            float att = 1.0 / (uLanternAtten.x + uLanternAtten.y * d
                               + uLanternAtten.z * d * d);
            light += uLanternColor * max(dot(n, toL / max(d, 1e-4)), 0.0) * att;
        }
        rgb = clamp(base.rgb * light + vEmission, 0.0, 1.0);
    } else {
        rgb = clamp(base.rgb + vEmission, 0.0, 1.0);
    }

    if (uFog == 1) {
        float dist = length(vWorldPos - uEye);
        float f = clamp((uFogEnd - dist) / (uFogEnd - uFogStart), 0.0, 1.0);
        rgb = mix(uFogColor, rgb, f);
    }
    fragColor = vec4(rgb, base.a);
}
