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
} // namespace

struct Audio::Impl {
    ma_device device{};
    bool      ok = false;
    std::vector<std::vector<float>> sounds;   // written only before playback starts
    std::mutex lock;                          // guards pending
    std::vector<Voice> pending;               // new voices from the main thread
    std::vector<Voice> active;                // owned by the audio thread
    std::atomic<float> master{0.8f};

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

void Audio::setMasterVolume(float v) { m->master.store(std::max(0.0f, std::min(1.0f, v))); }
float Audio::masterVolume() const { return m->master.load(); }

} // namespace dk
