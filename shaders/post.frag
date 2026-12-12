#version 330 core
// Post-processing: bright-pass, blur and the final composite (soft bloom,
// a gentle contrast curve, slight colour boost and a light vignette).
in vec2 vUV;
out vec4 oColor;

uniform sampler2D uTex;       // scene, or the bloom buffer for the composite
uniform sampler2D uBloom;
uniform int   uMode;          // 0 bright-pass, 1 blur, 2 composite
uniform vec2  uTexel;         // 1 / size of uTex
uniform vec2  uDir;           // blur direction
uniform float uBloomStrength;
uniform float uNight;

void main() {
    if (uMode == 0) {
        vec3 c = texture(uTex, vUV).rgb;
        float l = max(c.r, max(c.g, c.b));
        float k = smoothstep(0.72, 1.0, l);
        oColor = vec4(c * k, 1.0);
    } else if (uMode == 1) {
        const float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
        vec3 s = texture(uTex, vUV).rgb * w[0];
        for (int i = 1; i < 5; ++i) {
            vec2 o = uDir * uTexel * float(i) * 1.5;
            s += texture(uTex, vUV + o).rgb * w[i];
            s += texture(uTex, vUV - o).rgb * w[i];
        }
        oColor = vec4(s, 1.0);
    } else {
        vec3 c = texture(uTex, vUV).rgb;
        c += texture(uBloom, vUV).rgb * uBloomStrength;
        c = mix(c, c * c * (3.0 - 2.0 * c), 0.22);            // soft S-curve
        float g = dot(c, vec3(0.299, 0.587, 0.114));
        c = mix(vec3(g), c, 1.08);                              // a little more colour
        vec2 d = vUV - 0.5;
        c *= 1.0 - 0.35 * dot(d, d);                            // vignette
        oColor = vec4(clamp(c, 0.0, 1.0), 1.0);
    }
}
