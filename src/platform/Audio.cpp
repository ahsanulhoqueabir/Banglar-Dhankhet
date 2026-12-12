#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_GENERATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include <miniaudio.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#include "platform/Audio.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <mutex>

namespace dk {

namespace {
struct Voice {
    int    sound = -1;
    double pos   = 0.0;
    float  rate  = 1.0f;
    float  gainL = 0.0f, gainR = 0.0f;
};
constexpr size_t MAX_VOICES = 32;
constexpr int MAX_LOOPS = 16;

// A looping sound with settings written by the main thread (atomics) and
// gains that glide towards them on the audio thread.
struct Loop {
    int    sound = -1;
    double pos = 0.0;
    std::atomic<float> volume{0.0f}, pitch{1.0f}, pan{0.0f};
    float  curL = 0.0f, curR = 0.0f;
};
} // namespace

struct Audio::Impl {
    ma_device device{};
    bool      ok = false;
    std::vector<std::vector<float>> sounds;   // written only before playback starts
    std::mutex lock;                          // guards pending
    std::vector<Voice> pending;               // new voices from the main thread
    std::vector<Voice> active;                // owned by the audio thread
    std::atomic<float> master{0.8f};
    Loop loops[MAX_LOOPS];
    std::atomic<int> loopCount{0};

    static void callback(ma_device *dev, void *out, const void *, ma_uint32 frames) {
        static_cast<Impl *>(dev->pUserData)->mix(static_cast<float *>(out), frames);
    }

    void mix(float *out, ma_uint32 frames) {
        std::fill(out, out + frames * 2, 0.0f);
        {
            std::lock_guard<std::mutex> g(lock);
            for (const Voice &v : pending)
                if (active.size() < MAX_VOICES) active.push_back(v);
            pending.clear();
        }
        const float m = master.load(std::memory_order_relaxed);
        const int nl = loopCount.load(std::memory_order_acquire);
        const float glide = 1.0f - std::exp(-1.0f / (0.35f * static_cast<float>(SAMPLE_RATE)));
        for (int li = 0; li < nl; ++li) {
            Loop &lp = loops[li];
            const std::vector<float> &buf = sounds[lp.sound];
            const double size = static_cast<double>(buf.size());
            const float vol = lp.volume.load(std::memory_order_relaxed);
            const float pan = std::max(-1.0f, std::min(1.0f, lp.pan.load(std::memory_order_relaxed)));
            const double rate = lp.pitch.load(std::memory_order_relaxed);
            const float a = (pan + 1.0f) * 0.25f * 3.14159265f;
            const float tL = vol * std::cos(a), tR = vol * std::sin(a);
            if (tL < 1e-4f && tR < 1e-4f && lp.curL < 1e-4f && lp.curR < 1e-4f) {
                lp.pos = std::fmod(lp.pos + rate * frames, size);          // keep time moving, silently
                continue;
            }
            for (ma_uint32 i = 0; i < frames; ++i) {
                lp.curL += (tL - lp.curL) * glide;
                lp.curR += (tR - lp.curR) * glide;
                size_t k = static_cast<size_t>(lp.pos);
                size_t k1 = (k + 1 < buf.size()) ? k + 1 : 0;
                float f = static_cast<float>(lp.pos - static_cast<double>(k));
                float smp = buf[k] + (buf[k1] - buf[k]) * f;
                out[i * 2]     += smp * lp.curL * m;
                out[i * 2 + 1] += smp * lp.curR * m;
                lp.pos += rate;
                if (lp.pos >= size) lp.pos -= size;
            }
        }
        for (Voice &v : active) {
            const std::vector<float> &buf = sounds[v.sound];
            const double len = static_cast<double>(buf.size()) - 1.0;
            for (ma_uint32 i = 0; i < frames && v.pos < len; ++i) {
                size_t k = static_cast<size_t>(v.pos);
                float f = static_cast<float>(v.pos - k);
                float s = buf[k] + (buf[k + 1] - buf[k]) * f;   // linear resampling
                out[i * 2]     += s * v.gainL * m;
                out[i * 2 + 1] += s * v.gainR * m;
                v.pos += v.rate;
            }
        }
        active.erase(std::remove_if(active.begin(), active.end(),
                                    [this](const Voice &v) {
                                        return v.pos >= static_cast<double>(sounds[v.sound].size()) - 1.0;
                                    }),
                     active.end());
        for (ma_uint32 i = 0; i < frames * 2; ++i)          // soft clip
            out[i] = std::tanh(out[i]);
    }
};

Audio::Audio() : m(new Impl) {}
Audio::~Audio() { shutdown(); }

bool Audio::init() {
    m->active.reserve(MAX_VOICES);
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format   = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate        = SAMPLE_RATE;
    cfg.dataCallback      = &Impl::callback;
    cfg.pUserData         = m.get();
    if (ma_device_init(nullptr, &cfg, &m->device) != MA_SUCCESS) {
        std::fprintf(stderr, "No audio device found; sound is off.\n");
        return false;
    }
    m->ok = true;
    return true;
}

void Audio::shutdown() {
    if (m && m->ok) {
        ma_device_uninit(&m->device);
        m->ok = false;
    }
}

bool Audio::available() const { return m->ok; }

int Audio::addSound(std::vector<float> samples) {
    // Sounds are added before playback starts; the device starts on first use.
    if (samples.size() < 2) samples.resize(2, 0.0f);
    m->sounds.push_back(std::move(samples));
    return static_cast<int>(m->sounds.size()) - 1;
}

void Audio::play(int sound, float volume, float pitch, float pan) {
    if (!m->ok || sound < 0 || sound >= static_cast<int>(m->sounds.size())) return;
    if (ma_device_get_state(&m->device) != ma_device_state_started &&
        ma_device_start(&m->device) != MA_SUCCESS)
        return;
    pan = std::max(-1.0f, std::min(1.0f, pan));
    const float a = (pan + 1.0f) * 0.25f * 3.14159265f;      // equal-power pan
    Voice v;
    v.sound = sound;
    v.rate  = pitch;
    v.gainL = volume * std::cos(a);
    v.gainR = volume * std::sin(a);
    std::lock_guard<std::mutex> g(m->lock);
    if (m->pending.size() < MAX_VOICES) m->pending.push_back(v);
}

int Audio::addLoop(int sound) {
    int n = m->loopCount.load();
    if (n >= MAX_LOOPS || sound < 0 || sound >= static_cast<int>(m->sounds.size())) return -1;
    m->loops[n].sound = sound;
    // Spread the loops over their buffers so that two loops never start in step.
    m->loops[n].pos = std::fmod(n * 7919.0, static_cast<double>(m->sounds[sound].size()));
    m->loopCount.store(n + 1, std::memory_order_release);
    return n;
}

void Audio::setLoop(int loop, float volume, float pitch, float pan) {
    if (!m->ok || loop < 0 || loop >= m->loopCount.load()) return;
    if (volume > 0.0f && ma_device_get_state(&m->device) != ma_device_state_started)
        ma_device_start(&m->device);
    Loop &l = m->loops[loop];
    l.volume.store(std::max(0.0f, volume), std::memory_order_relaxed);
    l.pitch.store(std::max(0.1f, pitch), std::memory_order_relaxed);
    l.pan.store(pan, std::memory_order_relaxed);
}

void Audio::setMasterVolume(float v) { m->master.store(std::max(0.0f, std::min(1.0f, v))); }
float Audio::masterVolume() const { return m->master.load(); }

} // namespace dk
