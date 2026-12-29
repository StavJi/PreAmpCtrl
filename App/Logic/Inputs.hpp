#pragma once

#include <cstdint>

namespace preamp {

// Turns a free-running quadrature counter (4 counts per detent) into detents.
class DetentCounter {
public:
    int update(uint16_t counter) {
        pending_ += static_cast<int16_t>(counter - last_);
        last_ = counter;
        const int detents = pending_ / 4;
        pending_ -= detents * 4;
        return detents;
    }

private:
    uint16_t last_ = 0;
    int pending_ = 0;
};

// Shift-register debounce of an active-low input. Returns true for exactly one sample
// per press, when the last eight samples match the pattern.
class PressDetector {
public:
    explicit constexpr PressDetector(uint8_t pattern) : pattern_(pattern) {}

    bool sample(bool levelHigh) {
        history_ = static_cast<uint8_t>((history_ << 1) | (levelHigh ? 1 : 0));
        return history_ == pattern_;
    }

private:
    uint8_t pattern_;
    uint8_t history_ = 0xFF;
};

}  // namespace preamp
