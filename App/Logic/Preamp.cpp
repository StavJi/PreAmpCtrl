#include "Preamp.hpp"

namespace preamp {

void Preamp::begin(const Settings& settings) {
    settings_ = settings;
    if (settings_.volume < kVolumeMin) settings_.volume = kVolumeMin;
    if (settings_.volume > kVolumeMax) settings_.volume = kVolumeMax;
    if (settings_.input >= kInputCount) settings_.input = 0;
    selectedInput_ = settings_.input;
    relays_.begin();
}

bool Preamp::takeSaveRequest() {
    const bool request = saveRequest_;
    saveRequest_ = false;
    return request;
}

bool Preamp::canSleep() const {
    if (dirty_ || saveRequest_ || remotePulse_ || !relays_.settled()) return false;
    if (state_ == State::Off) return true;
    // Muted stays awake to blink the LED; there is no audio to disturb.
    return state_ == State::On && !muted_ && selectedInput_ == settings_.input;
}

void Preamp::enter(State state, uint32_t now) {
    state_ = state;
    stateTime_ = now;
}

void Preamp::markDirty(uint32_t now) {
    dirty_ = true;
    dirtyTime_ = now;
}

void Preamp::tick(const Events& events, uint32_t now) {
    const bool powerToggle = menuHeld(events.remote, now) || events.powerToggle;
    if (powerToggle && state_ != State::Stopping) {
        if (state_ == State::Off) {
            muted_ = false;
            selectedInput_ = settings_.input;
            enter(State::Starting, now);
        } else {
            enter(State::Stopping, now);
        }
        remotePulse_ = true;
        remotePulseTime_ = now;
    }

    switch (state_) {
    case State::Off:
        break;

    case State::Starting:
        if (now - stateTime_ >= kPsuSettleMs) {
            relays_.invalidate();  // they may have had no power until now
            enter(State::On, now);
        }
        break;

    case State::On: {
        const int volumeDirection = events.volumeDetents > 0 ? 1 : -1;
        for (int i = events.volumeDetents; i != 0; i -= volumeDirection) {
            changeVolume(volumeDirection, spin_.onDetent(volumeDirection, now), now);
        }
        const int inputDirection = events.inputDetents > 0 ? 1 : -1;
        for (int i = events.inputDetents; i != 0; i -= inputDirection) {
            selectInput(inputDirection, now);
        }
        handleRemote(events.remote, now);
        if (events.muteToggle) toggleMute(now);

        if (selectedInput_ != settings_.input && now - selectTime_ >= kInputCommitMs) {
            settings_.input = selectedInput_;
            markDirty(now);
        }
        break;
    }

    case State::Stopping:
        relays_.setTarget(kNoInput, 0);  // before settled(), or the old target counts
        if (relays_.settled()) enter(State::Off, now);
        break;
    }

    const bool audible = state_ == State::On && !muted_;
    relays_.setTarget(audible ? settings_.input : kNoInput, settings_.volume);
    relays_.tick(now);

    if (dirty_ && (state_ == State::Off || now - dirtyTime_ >= kSaveDelayMs)) {
        dirty_ = false;
        saveRequest_ = true;
    }

    updateOutputs(now);
}

void Preamp::toggleMute(uint32_t now) {
    if (now - muteTime_ < kMuteLockoutMs) return;
    muted_ = !muted_;
    muteTime_ = now;
}

void Preamp::changeVolume(int direction, uint8_t step, uint32_t now) {
    muted_ = false;
    const uint8_t volume = moveVolume(settings_.volume, direction, step);
    if (volume != settings_.volume) {
        settings_.volume = volume;
        markDirty(now);
    }
}

void Preamp::selectInput(int direction, uint32_t now) {
    selectedInput_ = static_cast<uint8_t>((selectedInput_ + kInputCount + direction) % kInputCount);
    selectTime_ = now;
}

// True once per press, when Menu has been held for kPowerHoldMs. Works in every state. The
// repeat codes keep the processor awake, so the time is measured correctly when off too.
bool Preamp::menuHeld(RemoteCode code, uint32_t now) {
    if (code == RemoteCode::None) return false;
    if (code == RemoteCode::Menu) {
        menuDown_ = true;
        menuPressTime_ = menuLastTime_ = now;
        return false;
    }
    if (code != RemoteCode::Repeat || now - menuLastTime_ > kRemoteHoldMs) menuDown_ = false;
    if (!menuDown_) return false;
    menuLastTime_ = now;
    if (now - menuPressTime_ < kPowerHoldMs) return false;
    menuDown_ = false;  // once per press
    return true;
}

void Preamp::handleRemote(RemoteCode code, uint32_t now) {
    if (code == RemoteCode::None) return;

    if (code != RemoteCode::Repeat) {
        heldButton_ = code;
        repeats_ = 0;
        remoteTime_ = now;
        pressButton(code, now);
        return;
    }

    if (now - remoteTime_ > kRemoteHoldMs) heldButton_ = RemoteCode::None;
    remoteTime_ = now;
    if (repeats_ < kFastAfterRepeats) repeats_++;

    // Only the volume buttons repeat.
    if (heldButton_ == RemoteCode::Up || heldButton_ == RemoteCode::Down) {
        pressButton(heldButton_, now);
    }
}

void Preamp::pressButton(RemoteCode button, uint32_t now) {
    const uint8_t step = repeats_ >= kFastAfterRepeats ? 2 : 1;
    switch (button) {
    case RemoteCode::Up: changeVolume(1, step, now); break;
    case RemoteCode::Down: changeVolume(-1, step, now); break;
    case RemoteCode::Right: selectInput(1, now); break;
    case RemoteCode::Left: selectInput(-1, now); break;
    case RemoteCode::PlayPause: toggleMute(now); break;
    default: break;
    }
}

void Preamp::updateOutputs(uint32_t now) {
    if (remotePulse_ && now - remotePulseTime_ >= kRemoteOutMs) remotePulse_ = false;

    const bool on = state_ == State::Starting || state_ == State::On;
    const bool blinkOff = muted_ && selectedInput_ == settings_.input &&
                          ((now - muteTime_) / kMuteBlinkMs) % 2 != 0;

    outputs_.powerLed = on;
    outputs_.powerSupply = state_ != State::Off;
    outputs_.remoteOut = remotePulse_;
    outputs_.inputLed = on && !blinkOff ? selectedInput_ : kNoInput;
}

}  // namespace preamp
