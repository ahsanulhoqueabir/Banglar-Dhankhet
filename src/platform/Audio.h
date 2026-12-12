// Sound output. A small software mixer on top of miniaudio's playback device:
// sounds are mono sample buffers made at start-up (no audio files), and any
// number of short one-shot voices can play at once with their own volume,
// pitch and stereo pan.
//
// If no audio device is available (or audio is switched off) every call is a
// harmless no-op, so the program still runs.
#pragma once

#include <memory>
#include <vector>

namespace dk {

class Audio {
public:
    static constexpr int SAMPLE_RATE = 44100;

    Audio();
    ~Audio();
    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    bool init();
    void shutdown();
    bool available() const;

    // Register a mono buffer (samples at SAMPLE_RATE, -1..1). Returns its id.
    int addSound(std::vector<float> samples);
    // Play a registered sound once. pan: -1 left .. +1 right.
    void play(int sound, float volume, float pitch = 1.0f, float pan = 0.0f);

    // Looping sounds (ambience). A loop starts silent; set its volume, pitch
    // and pan whenever they change. Gains glide, so they never click. The
    // sound buffer should loop seamlessly (see synth::makeLoop).
    int  addLoop(int sound);
    void setLoop(int loop, float volume, float pitch = 1.0f, float pan = 0.0f);

    void setMasterVolume(float v);
    float masterVolume() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m;
};

} // namespace dk
