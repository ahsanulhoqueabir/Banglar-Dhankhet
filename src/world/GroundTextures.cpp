#include "world/GroundTextures.h"

#include "core/MathUtil.h"
#include "core/Noise.h"

namespace dk {
namespace {

using Rgb = float[3];

unsigned char toByte(float v) {
    return static_cast<unsigned char>(clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

// Fill one layer with a function of the texel position in [0,1).
template <typename F>
std::vector<unsigned char> makeLayer(F shade) {
    const int N = GROUND_TEX_SIZE;
    std::vector<unsigned char> px(static_cast<size_t>(N) * N * 4);
    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < N; ++x) {
            float c[3];
            shade(x / static_cast<float>(N), y / static_cast<float>(N), c);
            size_t i = (static_cast<size_t>(y) * N + x) * 4;
            px[i + 0] = toByte(c[0]);
            px[i + 1] = toByte(c[1]);
            px[i + 2] = toByte(c[2]);
            px[i + 3] = 255;
        }
    }
    return px;
}

// Tiling fbm at a frequency of 'cells' noise cells across the texture.
float tfbm(float u, float v, int cells, int octaves, float seed = 0.0f) {
    return fbm2(u * cells + seed * 17.0f, v * cells + seed * 31.0f, octaves, cells);
}

void mix3(const float a[3], const float b[3], float t, float out[3]) { lerp3(a, b, clampf(t, 0.0f, 1.0f), out); }

} // namespace

std::vector<std::vector<unsigned char>> generateGroundLayers() {
    std::vector<std::vector<unsigned char>> layers;

    // 0: grass - mixed green with blade-like streaks and a few dry patches.
    layers.push_back(makeLayer([](float u, float v, float *c) {
        const float lush[3] = {0.24f, 0.42f, 0.12f}, dry[3] = {0.48f, 0.47f, 0.22f};
        const float dark[3] = {0.13f, 0.27f, 0.08f};
        float base = tfbm(u, v, 8, 4, 1.0f);
        float blades = tfbm(u * 1.0f, v * 4.0f, 64, 2, 2.0f);
        float fine = tfbm(u, v, 128, 2, 3.0f);
        float tmp[3];
        mix3(lush, dry, smooth01((base - 0.58f) / 0.2f) * 0.6f, tmp);
        mix3(tmp, dark, smooth01((0.45f - blades) / 0.25f) * 0.7f, c);
        float k = 0.8f + 0.4f * fine;
        for (int i = 0; i < 3; ++i) c[i] *= k;
    }));

    // 1: dry soil - packed light brown earth with pebbles and footprints.
    layers.push_back(makeLayer([](float u, float v, float *c) {
        const float a[3] = {0.60f, 0.48f, 0.32f}, b[3] = {0.47f, 0.36f, 0.23f};
        float base = tfbm(u, v, 6, 4, 4.0f);
        float grit = tfbm(u, v, 96, 2, 5.0f);
        float pebble = tfbm(u, v, 48, 1, 6.0f);
        mix3(a, b, base, c);
        float k = 0.88f + 0.24f * grit;
        if (pebble > 0.78f) k *= 1.18f;
        if (pebble < 0.16f) k *= 0.82f;
        for (int i = 0; i < 3; ++i) c[i] *= k;
    }));

    // 2: wet mud - dark grey-brown paddy floor, smooth with glossy puddles.
    layers.push_back(makeLayer([](float u, float v, float *c) {
        const float a[3] = {0.32f, 0.27f, 0.20f}, b[3] = {0.22f, 0.19f, 0.15f};
        const float puddle[3] = {0.18f, 0.19f, 0.17f};
        float base = tfbm(u, v, 5, 4, 7.0f);
        float fine = tfbm(u, v, 64, 3, 8.0f);
        float tmp[3];
        mix3(a, b, base, tmp);
        mix3(tmp, puddle, smooth01((base - 0.62f) / 0.1f), c);
        float k = 0.9f + 0.2f * fine;
        for (int i = 0; i < 3; ++i) c[i] *= k;
    }));

    // 3: wet bank - dark damp earth with sparse grass, for canal and pond edges.
    layers.push_back(makeLayer([](float u, float v, float *c) {
        const float earth[3] = {0.27f, 0.23f, 0.16f}, grass[3] = {0.20f, 0.33f, 0.11f};
        float base = tfbm(u, v, 8, 4, 9.0f);
        float blades = tfbm(u, v * 3.0f, 48, 2, 10.0f);
        mix3(earth, grass, smooth01((base - 0.5f) / 0.2f) * smooth01((blades - 0.4f) / 0.2f), c);
        float k = 0.85f + 0.3f * tfbm(u, v, 96, 2, 11.0f);
        for (int i = 0; i < 3; ++i) c[i] *= k;
    }));
    return layers;
}

std::vector<unsigned char> generateMacroMap() {
    const int N = MACRO_TEX_SIZE;
    std::vector<unsigned char> px(static_cast<size_t>(N) * N);
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x)
            px[static_cast<size_t>(y) * N + x] =
                toByte(fbm2(x * 8.0f / N, y * 8.0f / N, 5, 8));
    return px;
}

} // namespace dk
