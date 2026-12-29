#pragma once

#include <cstdint>

namespace preamp {

constexpr uint8_t kInputCount = 3;
constexpr uint8_t kNoInput = 0xFF;

// Drives the relay shift register without blocking and in an order that avoids loud
// transients:
//  - attenuation is always added before any is removed, so the level never overshoots
//    the louder of the old and new volume;
//  - only relays that really change are pulsed;
//  - the input relays only switch while the attenuator is at maximum;
//  - going to and from silence is a short fade, one relay at a time;
//  - a word is sent only when it differs from the last one, so the bus is silent at rest.
// Call setTarget() at any time; a target that changes mid-transition is picked up when
// the current transition ends.
class RelaySequencer {
public:
    using WriteWord = void (*)(uint16_t word);

    static constexpr uint32_t kPulseMs = 5;         // coil pulse of a volume change
    static constexpr uint32_t kFadeStepMs = 10;     // coil pulse of one fade step
    static constexpr uint32_t kInputOpenMs = 10;    // break-before-make gap
    static constexpr uint32_t kInputSettleMs = 50;  // contact bounce and DC settling

    explicit constexpr RelaySequencer(WriteWord write) : write_(write) {}

    // Releases all coils and opens all inputs.
    void begin();
    // The latching relays may be in any position; the next tick forces full attenuation.
    void invalidate() { levelKnown_ = false; }
    // kNoInput means silence: maximum attenuation and no input connected.
    void setTarget(uint8_t input, uint8_t volume);
    void tick(uint32_t now);
    // True when the relays match the target and no coil is energised.
    bool settled() const;

private:
    uint8_t wantedLevel() const;
    uint16_t idleWord() const;
    void send(uint16_t word);
    void pulse(uint16_t coils, uint32_t now, uint32_t duration);
    void wait(uint32_t now, uint32_t duration);

    WriteWord write_;
    uint16_t lastWord_ = 0;
    uint32_t waitStart_ = 0;
    uint32_t waitMs_ = 0;
    uint8_t targetInput_ = kNoInput;
    uint8_t targetVolume_ = 0;
    uint8_t input_ = kNoInput;  // connected input
    uint8_t level_ = 0;         // attenuator position, 0 = maximum attenuation
    uint8_t goal_ = 0;          // end of the running transition
    bool fade_ = false;
    bool levelKnown_ = false;
    bool coilsOn_ = false;
};

}  // namespace preamp
