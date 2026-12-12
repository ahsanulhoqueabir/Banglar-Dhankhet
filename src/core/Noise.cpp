#include "core/Noise.h"

#include <cmath>
#include <cstdint>

namespace dk {
namespace {

float latticeValue(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
}

int wrap(int v, int period) {
    if (period <= 0) return v;
    int m = v % period;
    return m < 0 ? m + period : m;
}

} // namespace

float valueNoise2(float x, float y, int period) {
    float fx = std::floor(x), fy = std::floor(y);
    int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
    float tx = x - fx, ty = y - fy;
    tx = tx * tx * (3.0f - 2.0f * tx);
    ty = ty * ty * (3.0f - 2.0f * ty);
    int x0 = wrap(ix, period), x1 = wrap(ix + 1, period);
    int y0 = wrap(iy, period), y1 = wrap(iy + 1, period);
    float a = latticeValue(x0, y0), b = latticeValue(x1, y0);
    float c = latticeValue(x0, y1), d = latticeValue(x1, y1);
    float top = a + (b - a) * tx, bottom = c + (d - c) * tx;
    return top + (bottom - top) * ty;
}

float fbm2(float x, float y, int octaves, int period) {
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += valueNoise2(x, y, period) * amp;
        norm += amp;
        x *= 2.0f; y *= 2.0f;
        if (period > 0) period *= 2;
        amp *= 0.5f;
    }
    return sum / norm;
}

} // namespace dk
