// Checks the synthesised ambient sounds: finite, audible, not clipping, and
// loops that end where they begin. No sound device is needed.
#include "gameplay/AmbienceSounds.h"

#include <cmath>
#include <cstdio>

using namespace dk;

static int g_failed = 0;
static void check(bool ok, const char *what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_failed;
}

static void stats(const std::vector<float> &b, float &peak, float &rms, bool &finite) {
    peak = 0; double s = 0; finite = true;
    for (float v : b) {
        if (!std::isfinite(v)) finite = false;
        peak = std::fmax(peak, std::fabs(v));
        s += double(v) * v;
    }
    rms = b.empty() ? 0.0f : float(std::sqrt(s / b.size()));
}

int main() {
    const char *loopNames[] = {"wind", "rain", "canal", "pond", "crickets", "frogs"};
    for (int i = 0; i < static_cast<int>(AmbientLoop::Count); ++i) {
        auto b = makeAmbientLoop(static_cast<AmbientLoop>(i));
        float peak, rms; bool fin;
        stats(b, peak, rms, fin);
        char msg[96];
        std::snprintf(msg, sizeof msg, "%s loop: %.1f s, peak %.2f, rms %.3f", loopNames[i],
                      b.size() / 44100.0, peak, rms);
        check(b.size() > 44100 && fin && peak <= 1.0f && rms > 0.005f, msg);
        // Seam: the step from the last sample to the first must be no bigger
        // than the largest step found inside the loop.
        float maxStep = 0;
        for (size_t k = 1; k < b.size(); ++k) maxStep = std::fmax(maxStep, std::fabs(b[k] - b[k - 1]));
        float seam = std::fabs(b.front() - b.back());
        std::snprintf(msg, sizeof msg, "%s loop seam %.3f (max step %.3f)", loopNames[i], seam, maxStep);
        check(seam <= maxStep * 1.2f + 0.02f, msg);
    }
    const char *birdNames[] = {"bulbul", "magpie-robin", "crow", "dove", "koel"};
    for (int k = 0; k < static_cast<int>(BirdCall::Count); ++k)
        for (int v = 0; v < 3; ++v) {
            auto b = makeBirdCall(static_cast<BirdCall>(k), v);
            float peak, rms; bool fin;
            stats(b, peak, rms, fin);
            char msg[96];
            std::snprintf(msg, sizeof msg, "%s call %d: %.2f s, peak %.2f", birdNames[k], v,
                          b.size() / 44100.0, peak);
            check(b.size() > 2000 && b.size() < 44100 * 6 && fin && peak <= 1.0f && rms > 0.005f, msg);
            check(std::fabs(b.back()) < 0.01f, "  ends silent (no click)");
        }
    std::printf("\n%s (%d failed)\n", g_failed ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", g_failed);
    return g_failed ? 1 : 0;
}
