#version 330 core
// Instanced plants: palms, fruit trees, banana, bamboo, grass, reeds and
// water hyacinth. Wind bends each plant from its base and makes the leaves
// flutter; small plants shrink away smoothly in the distance.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in vec2 aWind;     // x: sway (0 base .. 1 top), y: leaf flutter
layout(location = 4) in vec4 iPosRot;   // world position, rotation about y (radians)
layout(location = 5) in vec4 iParams;   // scale, tint, phase, bendiness

uniform mat4  uViewProj;
uniform vec4  uClipPlane;
uniform vec3  uEye;
uniform float uTime;
uniform float uWind;          // 0 calm .. 1 storm
uniform vec2  uWindDir;
uniform vec2  uFade;          // shrink between these distances (metres)
uniform float uModelHeight;   // height of the model at scale 1

out vec3  vWorldPos;
out vec3  vNormal;
out vec3  vColor;
out float vLeaf;

void main() {
    float dist = distance(iPosRot.xz, uEye.xz);
    float fade = 1.0 - smoothstep(uFade.x, uFade.y, dist);
    float s = iParams.x * fade;

    float c = cos(iPosRot.w), sn = sin(iPosRot.w);
    vec3 p = aPos * s;
    p.xz = vec2(c * p.x - sn * p.z, sn * p.x + c * p.z);
    vec3 n = aNormal;
    n.xz = vec2(c * n.x - sn * n.z, sn * n.x + c * n.z);

    // Whole-plant sway: gusts roll across the land as slow waves.
    float phase = iParams.z + dot(iPosRot.xz, uWindDir) * 0.07;
    float gust = 0.6 + 0.4 * sin(uTime * 0.31 + dot(iPosRot.xz, uWindDir) * 0.02);
    float strength = 0.25 + 0.75 * uWind;
    float bend = iParams.w * strength * gust *
                 (0.6 * sin(uTime * (0.9 + 0.6 * uWind) + phase) + 0.3 + 0.7 * uWind);
    float h2 = aWind.x * aWind.x;
    p.xz += uWindDir * bend * h2 * uModelHeight * s;
    p.y  -= abs(bend) * h2 * uModelHeight * s * 0.15;       // bending lowers the top a little

    // Leaf flutter along the leaf normal.
    float fl = aWind.y * (0.015 + 0.05 * uWind) * s;
    p += n * fl * sin(uTime * (5.0 + 3.0 * uWind) + phase * 3.0 + aPos.x * 3.0 + aPos.z * 2.0);

    vWorldPos = iPosRot.xyz + p;
    vNormal = n;
    vColor = aColor * iParams.y * (0.72 + 0.28 * sqrt(clamp(aWind.x, 0.0, 1.0)));
    vLeaf = step(0.01, aWind.y);
    gl_Position = uViewProj * vec4(vWorldPos, 1.0);
    gl_ClipDistance[0] = dot(vec4(vWorldPos, 1.0), uClipPlane);
}
