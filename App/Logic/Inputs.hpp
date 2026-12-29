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

// Quadrature steps between two samples of an encoder, positive when CH1 leads CH2 (the
// direction in which the timers count up). `wokeOnCh1` tells which channel's edge caused
// the second sample; if both channels changed, the other one must have moved first.
constexpr int quadratureSteps(bool ch1Before, bool ch2Before, bool ch1After, bool ch2After,
                              bool wokeOnCh1) {
    const auto phase = [](bool ch1, bool ch2) { return ch1 ? (ch2 ? 2 : 1) : (ch2 ? 3 : 0); };
    const int before = phase(ch1Before, ch2Before);
    const int steps = (phase(ch1After, ch2After) - before) & 3;
    if (steps == 0) return 0;
    if (steps == 1) return 1;
    if (steps == 3) return -1;
    const int middle = wokeOnCh1 ? phase(ch1Before, ch2After) : phase(ch1After, ch2Before);
    return ((middle - before) & 3) == 1 ? 2 : -2;
}

// Shift-register debounce of an active-low input. Returns true for exactly one sample
// per press, when the last eight samples match the pattern.
class PressDetector {
public:
    explicit constexpr PressDetector(uint8_t pattern) : pattern_(pattern) {}

    bool sample(bool levelHigh) {
        history_ = static_cast<uint8_t>((history_ << 1) | (levelHigh ? 1 : 0));
        return history_ == pattern_;
    }

    // No recent change; sampling may stop without missing the next press.
    bool stable() const { return history_ == 0x00 || history_ == 0xFF; }

private:
    uint8_t pattern_;
    uint8_t history_ = 0xFF;
};

}  // namespace preamp
