// Shared lighting and fog, included by every lit shader.
// Directional sun/moon light, ambient fill, an optional lantern point light
// with distance attenuation, and linear distance fog.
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

uniform sampler2DShadow uShadowMap;   // depth seen from the sun or moon (unit 7)
uniform int   uShadowOn;
uniform mat4  uShadowMatrix;
uniform float uShadowStrength;
uniform float uShadowTexel;

// 1 = in the light, 0 = in shadow, softened by a few taps of the map.
float shadowAt(vec3 worldPos, vec3 n) {
    if (uShadowOn == 0) return 1.0;
    // Move the lookup a little along the normal to avoid self-shadowing.
    vec4 s = uShadowMatrix * vec4(worldPos + n * 0.07, 1.0);
    vec3 c = s.xyz * 0.5 + 0.5;
    if (c.z >= 1.0) return 1.0;
    float edge = min(min(c.x, 1.0 - c.x), min(c.y, 1.0 - c.y));
    float fadeEdge = smoothstep(0.0, 0.1, edge);          // no hard cut at the map border
    if (fadeEdge <= 0.0) return 1.0;
    float lit = 0.0;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i)
            lit += texture(uShadowMap, vec3(c.xy + vec2(i, j) * uShadowTexel * 1.2, c.z - 0.0004));
    lit /= 9.0;
    return mix(1.0, lit, fadeEdge * uShadowStrength);
}

// Total incoming light at a surface point with unit normal n.
vec3 lightAt(vec3 n, vec3 worldPos) {
    float facing = max(dot(n, uLightDir), 0.0);
    float shadow = (facing > 0.0) ? shadowAt(worldPos, n) : 1.0;
    vec3 light = uSceneAmbient + uAmbient + uDiffuse * facing * shadow;
    if (uLanternOn == 1) {
        vec3 toL = uLanternPos - worldPos;
        float d = length(toL);
        float att = 1.0 / (uLanternAtten.x + uLanternAtten.y * d + uLanternAtten.z * d * d);
        light += uLanternColor * max(dot(n, toL / max(d, 1e-4)), 0.0) * att;
    }
    return light;
}

vec3 applyFog(vec3 rgb, vec3 worldPos) {
    float dist = length(worldPos - uEye);
    float f = clamp((uFogEnd - dist) / (uFogEnd - uFogStart), 0.0, 1.0);
    return mix(uFogColor, rgb, f);
}
