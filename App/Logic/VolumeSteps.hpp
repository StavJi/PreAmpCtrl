#pragma once

#include <cstdint>

namespace preamp {

constexpr uint8_t kVolumeMin = 1;
constexpr uint8_t kVolumeMax = 31;

// Moves the volume by up to `step` (a power of two). A step of 2 or 4 leaves the
// lower attenuator bits untouched, so their relays do not click. Near the end of the
// range the step is halved until it fits.
constexpr uint8_t moveVolume(uint8_t volume, int direction, uint8_t step) {
    for (; step > 0; step >>= 1) {
        if (direction > 0 && volume + step <= kVolumeMax) return volume + step;
        if (direction < 0 && volume >= kVolumeMin + step) return volume - step;
    }
    return volume;
}

// Picks the volume step from the encoder speed.
class SpinSpeed {
public:
    static constexpr uint32_t kFastMs = 35;    // detent interval for step 4 (8 dB)
    static constexpr uint32_t kMediumMs = 80;  // detent interval for step 2 (4 dB)

    uint8_t onDetent(int direction, uint32_t now) {
        uint32_t interval = now - lastTime_;
        if (direction != lastDirection_ || interval > kMediumMs) interval = kSlow;

        // Both of the last two intervals must be short, so one bounce cannot cause a jump.
        const uint32_t slower = interval > lastInterval_ ? interval : lastInterval_;
        lastTime_ = now;
        lastDirection_ = direction;
        lastInterval_ = interval;

        if (slower <= kFastMs) return 4;
        if (slower <= kMediumMs) return 2;
        return 1;
    }

private:
    static constexpr uint32_t kSlow = 0xFFFFFFFF;
    uint32_t lastTime_ = 0;
    uint32_t lastInterval_ = kSlow;
    int lastDirection_ = 0;
};

}  // namespace preamp
