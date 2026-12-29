#include "RelaySequencer.hpp"

namespace preamp {

namespace {

// Shift register bits, all active low.
constexpr uint16_t kInputRelay[kInputCount] = {0x0008, 0x0400, 0x2000};

// Latching attenuator relays 2, 4, 8, 16, 32 dB = volume bits 0..4.
constexpr int kAttenuators = 5;
constexpr uint8_t kAllBits = 0x1F;
constexpr uint16_t kAttenuate[kAttenuators] = {0x1000, 0x0200, 0x0040, 0x0010, 0x0002};
constexpr uint16_t kBypass[kAttenuators] = {0x0800, 0x0080, 0x0020, 0x0004, 0x0001};

uint16_t coilsFor(const uint16_t (&table)[kAttenuators], uint8_t bits) {
    uint16_t coils = 0;
    for (int i = 0; i < kAttenuators; i++) {
        if (bits & (1u << i)) coils |= table[i];
    }
    return coils;
}

uint8_t lowestBit(uint8_t bits) {
    return static_cast<uint8_t>(bits & (~bits + 1u));
}

uint8_t highestBit(uint8_t bits) {
    uint8_t bit = 1u << (kAttenuators - 1);
    while (!(bits & bit)) bit >>= 1;
    return bit;
}

}  // namespace

void RelaySequencer::begin() {
    input_ = kNoInput;
    levelKnown_ = false;
    coilsOn_ = false;
    lastWord_ = idleWord();
    write_(lastWord_);  // the register content is unknown after power up
}

void RelaySequencer::send(uint16_t word) {
    if (word == lastWord_) return;
    lastWord_ = word;
    write_(word);
}

void RelaySequencer::setTarget(uint8_t input, uint8_t volume) {
    targetInput_ = input < kInputCount ? input : kNoInput;
    targetVolume_ = volume & kAllBits;
}

uint8_t RelaySequencer::wantedLevel() const {
    return (targetInput_ != kNoInput && targetInput_ == input_) ? targetVolume_ : 0;
}

uint16_t RelaySequencer::idleWord() const {
    return input_ == kNoInput ? 0xFFFF : static_cast<uint16_t>(~kInputRelay[input_]);
}

bool RelaySequencer::settled() const {
    return levelKnown_ && !coilsOn_ && waitMs_ == 0 && level_ == goal_ &&
           input_ == targetInput_ && level_ == wantedLevel();
}

void RelaySequencer::wait(uint32_t now, uint32_t duration) {
    waitStart_ = now;
    waitMs_ = duration;
}

void RelaySequencer::pulse(uint16_t coils, uint32_t now, uint32_t duration) {
    send(static_cast<uint16_t>(idleWord() & ~coils));
    coilsOn_ = true;
    wait(now, duration);
}

void RelaySequencer::tick(uint32_t now) {
    // "<=" because the first millisecond may be only partial.
    if (waitMs_ != 0 && now - waitStart_ <= waitMs_) return;
    waitMs_ = 0;

    if (!levelKnown_) {
        pulse(coilsFor(kAttenuate, kAllBits), now, kFadeStepMs);
        level_ = goal_ = 0;
        levelKnown_ = true;
        return;
    }

    if (level_ == goal_) {
        const uint8_t wanted = wantedLevel();
        if (wanted != level_) {
            fade_ = wanted == 0 || level_ == 0;
            goal_ = wanted;
        }
    }

    if (level_ != goal_) {
        const uint32_t duration = fade_ ? kFadeStepMs : kPulseMs;
        uint8_t attenuate = level_ & ~goal_;
        if (attenuate) {
            if (fade_) attenuate = lowestBit(attenuate);  // small steps while loud
            level_ &= ~attenuate;
            pulse(coilsFor(kAttenuate, attenuate), now, duration);
        } else {
            uint8_t bypass = goal_ & ~level_;
            if (fade_) bypass = highestBit(bypass);  // big steps while quiet
            level_ |= bypass;
            pulse(coilsFor(kBypass, bypass), now, duration);
        }
        return;
    }

    coilsOn_ = false;
    if (input_ != targetInput_) {  // level_ is 0 here, see wantedLevel()
        const bool open = input_ != kNoInput;
        input_ = open ? kNoInput : targetInput_;
        wait(now, open ? kInputOpenMs : kInputSettleMs);
    }
    send(idleWord());  // releases the coils and switches the input in one word
}

}  // namespace preamp
