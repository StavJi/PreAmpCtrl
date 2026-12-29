#include "AppleRemote.hpp"

namespace preamp {

namespace {
constexpr bool within(uint32_t value, uint32_t low, uint32_t high) {
    return value >= low && value <= high;
}
constexpr uint32_t kVendor = 0x87EE;
}  // namespace

RemoteCode AppleRemoteDecoder::onEdge(uint32_t us) {
    switch (state_) {
    case State::Idle:
        break;

    case State::Leader:
        if (within(us, 3800, 5200)) {
            state_ = State::BitMark;
            bitCount_ = 0;
            frame_ = 0;
            return RemoteCode::None;
        }
        if (within(us, 1800, 2700)) {
            state_ = State::Idle;
            return RemoteCode::Repeat;
        }
        break;

    case State::BitMark:
        if (within(us, 250, 1000)) {
            state_ = State::BitSpace;
            return RemoteCode::None;
        }
        break;

    case State::BitSpace: {
        const bool one = within(us, 1200, 2100);
        if (!one && !within(us, 250, 1000)) break;

        frame_ = (frame_ >> 1) | (one ? 0x80000000u : 0u);  // LSB first
        state_ = State::BitMark;
        if (++bitCount_ < 32) return RemoteCode::None;
        state_ = State::Idle;
        return decode(frame_);
    }
    }

    // Unexpected width: resynchronise; it may be the start of a new frame.
    state_ = within(us, 7500, 10500) ? State::Leader : State::Idle;
    return RemoteCode::None;
}

RemoteCode AppleRemoteDecoder::decode(uint32_t frame) {
    // Byte 0-1 vendor, byte 2 command (bit 0 is parity), byte 3 remote ID.
    if ((frame & 0xFFFF) != kVendor) return RemoteCode::Unknown;

    switch ((frame >> 17) & 0x7F) {
    case 0x01: return RemoteCode::Menu;
    case 0x02:                               // white remote; second frame on aluminium
    case 0x2E:                               // aluminium: centre button, first frame
    case 0x2F: return RemoteCode::PlayPause; // aluminium: play/pause, first frame
    case 0x03: return RemoteCode::Right;
    case 0x04: return RemoteCode::Left;
    case 0x05: return RemoteCode::Up;
    case 0x06: return RemoteCode::Down;
    default: return RemoteCode::Unknown;
    }
}

}  // namespace preamp
