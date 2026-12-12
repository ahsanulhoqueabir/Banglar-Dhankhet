#version 330 core
// Instanced rice clumps. Growth, colour, grain and the bend of the wind are
// all worked out here, so the whole field is drawn in a single call.
layout(location = 0) in vec3 aPos;      // clump shape, unit height
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aInfo;     // x: height fraction, y: 1 = grain head
layout(location = 3) in vec4 iPosRot;   // world position and rotation (radians)
layout(location = 4) in vec4 iParams;   // height scale, shade, growth offset, phase

uniform mat4  uViewProj;
uniform vec4  uClipPlane;   // reflection pass: keep only what is above the water
uniform float uTime;
uniform float uGrowth;     // 0 seedlings, 1 green, 2 ripe
uniform float uWind;       // 0 calm .. 1 storm
uniform vec2  uWindDir;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;

void main() {
    float g = clamp(uGrowth + iParams.z, 0.0, 2.0);
    float t = clamp(g - 1.0, 0.0, 1.0);
    float heightMul = (g < 1.0) ? mix(0.36, 1.0, g) : mix(1.0, 1.08, t);
    float grain = (g < 1.0) ? max(0.0, g * 1.6 - 1.25) : 0.35 + 0.95 * t;
    float droop = (g < 1.0) ? 0.0 : t;

    vec3 stemA = vec3(0.30, 0.70, 0.20), stemB = vec3(0.20, 0.55, 0.15), stemC = vec3(0.74, 0.62, 0.24);
    vec3 leaf = (g < 1.0) ? mix(stemA, stemB, g) : mix(stemB, stemC, t);
    leaf *= iParams.y;

    vec3 p = aPos;
    float h = aInfo.x;
    if (aInfo.y > 0.5) {
        // Grain head: grows with the crop and bends over when ripe.
        p.xz *= grain;
        p.y = 1.0 + (p.y - 1.0) * grain - droop * 0.10 * (1.0 - h) * grain;
        vColor = mix(vec3(0.36, 0.56, 0.20), vec3(0.86, 0.70, 0.26), t) * iParams.y;
    } else {
        // Leaves are darker at the base, lighter at the tips.
        vColor = leaf * (0.65 + 0.45 * h);
    }

    float height = iParams.x * heightMul;
    p.y *= height;
    p.xz *= mix(0.4, 1.0, min(g, 1.0)) * (0.8 + 0.2 * height);   // young seedlings are thin

    float c = cos(iPosRot.w), s = sin(iPosRot.w);
    p.xz = vec2(c * p.x - s * p.z, s * p.x + c * p.z);
    vec3 n = aNormal;
    n.xz = vec2(c * n.x - s * n.z, s * n.x + c * n.z);

    // Wind: gusts travel across the field as waves.
    float wave = sin(uTime * (1.3 + 1.2 * uWind) + iParams.w
                     + dot(iPosRot.xz, uWindDir) * 0.35);
    float gust = 0.5 + 0.5 * sin(uTime * 0.37 + dot(iPosRot.xz, uWindDir) * 0.05);
    float bend = (0.05 + 0.18 * uWind) * (0.6 + 0.8 * gust) * wave;
    float windH = (aInfo.y > 0.5) ? 1.0 : h;
    p.xz += uWindDir * bend * windH * windH * height;

    vWorldPos = iPosRot.xyz + p;
    vNormal = normalize(n + vec3(0.0, 0.7, 0.0));
    gl_Position = uViewProj * vec4(vWorldPos, 1.0);
    gl_ClipDistance[0] = dot(vec4(vWorldPos, 1.0), uClipPlane);
}
