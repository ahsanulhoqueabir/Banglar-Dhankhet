// Options the visitor can change in the pause menu.
#pragma once

namespace dk {

struct Settings {
    float mouseSensitivity = 1.0f;   // 1 = 0.0022 radians per pixel
    bool  invertY          = false;
    float fovDeg           = 75.0f;
    bool  headBob          = true;
    bool  waterReflections = true;
    bool  shadows          = true;
    bool  postProcessing   = true;      // bloom, tone curve and vignette
    float masterVolume     = 0.8f;
    float footstepVolume   = 0.8f;
    float ambienceVolume   = 0.8f;
};

} // namespace dk
