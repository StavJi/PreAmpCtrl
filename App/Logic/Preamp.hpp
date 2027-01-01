#pragma once

#include <cstdint>

#include "AppleRemote.hpp"
#include "RelaySequencer.hpp"
#include "VolumeSteps.hpp"

namespace preamp {

struct Settings {
    uint8_t volume = kVolumeMin;
    uint8_t input = 1;
};

struct Events {
    bool powerToggle = false;
    bool muteToggle = false;
    int inputDetents = 0;
    int volumeDetents = 0;
    RemoteCode remote = RemoteCode::None;
};

struct Outputs {
    bool powerLed = false;
    bool powerSupply = false;
    bool remoteOut = false;
    uint8_t inputLed = kNoInput;
};

// Behaviour of the preamplifier. Has no hardware dependency; time is in milliseconds.
class Preamp {
public:
    static constexpr uint32_t kPsuSettleMs = 1000;     // supply on -> audio on
    static constexpr uint32_t kInputCommitMs = 3000;   // selector idle -> input switched
    static constexpr uint32_t kSaveDelayMs = 3000;     // last change -> EEPROM write
    static constexpr uint32_t kRemoteOutMs = 2000;     // REMOTE_OUT pulse on power on/off
    static constexpr uint32_t kMuteLockoutMs = 300;    // aluminium remote sends two frames
    static constexpr uint32_t kRemoteHoldMs = 250;     // max. gap between repeat codes
    static constexpr uint32_t kPowerHoldMs = 1000;     // Menu held -> power on/off
    static constexpr uint32_t kMuteBlinkMs = 500;
    static constexpr uint8_t kFastAfterRepeats = 6;    // held volume button speeds up

    explicit Preamp(RelaySequencer::WriteWord write) : relays_(write) {}

    void begin(const Settings& settings);
    void tick(const Events& events, uint32_t now);

    const Outputs& outputs() const { return outputs_; }
    const Settings& settings() const { return settings_; }
    bool muted() const { return muted_; }
    // Nothing is timed or in progress, so tick() may pause until the next event.
    bool canSleep() const;
    // True once each time the settings should be stored.
    bool takeSaveRequest();

private:
    enum class State : uint8_t { Off, Starting, On, Stopping };

    bool menuHeld(RemoteCode code, uint32_t now);
    void handleRemote(RemoteCode code, uint32_t now);
    void pressButton(RemoteCode button, uint32_t now);
    void toggleMute(uint32_t now);
    void changeVolume(int direction, uint8_t step, uint32_t now);
    void selectInput(int direction, uint32_t now);
    void markDirty(uint32_t now);
    void enter(State state, uint32_t now);
    void updateOutputs(uint32_t now);

    RelaySequencer relays_;
    SpinSpeed spin_;
    Settings settings_;
    Outputs outputs_;
    State state_ = State::Off;
    uint32_t stateTime_ = 0;

    uint8_t selectedInput_ = 0;  // shown on the LEDs, not necessarily connected yet
    uint32_t selectTime_ = 0;

    bool muted_ = false;
    uint32_t muteTime_ = 0;

    RemoteCode heldButton_ = RemoteCode::None;
    uint32_t remoteTime_ = 0;
    uint8_t repeats_ = 0;

    bool menuDown_ = false;
    uint32_t menuPressTime_ = 0;
    uint32_t menuLastTime_ = 0;

    bool dirty_ = false;
    bool saveRequest_ = false;
    uint32_t dirtyTime_ = 0;

    bool remotePulse_ = false;
    uint32_t remotePulseTime_ = 0;
};

}  // namespace preamp
