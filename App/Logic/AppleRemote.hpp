#pragma once

#include <cstdint>

namespace preamp {

enum class RemoteCode : uint8_t {
    None,
    Repeat,  // the last button is still held
    Menu,
    PlayPause,
    Right,
    Left,
    Up,
    Down,
    Unknown,  // Apple frame with a command we do not use
};

// Decoder for the Apple Remote (modified NEC protocol, vendor bytes EE 87). It is fed
// with the time between consecutive edges and ignores their polarity, so it works with
// both direct and inverted IR receiver outputs. Any remote ID is accepted.
class AppleRemoteDecoder {
public:
    RemoteCode onEdge(uint32_t widthUs);

private:
    enum class State : uint8_t { Idle, Leader, BitMark, BitSpace };

    static RemoteCode decode(uint32_t frame);

    State state_ = State::Idle;
    uint8_t bitCount_ = 0;
    uint32_t frame_ = 0;
};

}  // namespace preamp
