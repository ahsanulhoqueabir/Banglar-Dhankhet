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

// Total incoming light at a surface point with unit normal n.
vec3 lightAt(vec3 n, vec3 worldPos) {
    vec3 light = uSceneAmbient + uAmbient + uDiffuse * max(dot(n, uLightDir), 0.0);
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
