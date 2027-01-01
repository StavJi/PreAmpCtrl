// Usage: logic_tests [test name]; without a name all tests run.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "Inputs.hpp"
#include "Preamp.hpp"

using namespace preamp;

#define CHECK(x) \
    do { if (!(x)) { std::printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

namespace {

// Model of the relay board: latching attenuators and level-driven input relays.
struct Board {
    static constexpr uint16_t inputBit[3] = {0x0008, 0x0400, 0x2000};
    static constexpr uint16_t setBit[5] = {0x1000, 0x0200, 0x0040, 0x0010, 0x0002};
    static constexpr uint16_t resetBit[5] = {0x0800, 0x0080, 0x0020, 0x0004, 0x0001};

    int level = 21;  // unknown position after power up
    int input = -1;
    bool coils = false;
    int clicks[5] = {};
    int inputSwitches = 0;
    int writes = 0;
    std::vector<int> levels;

    void write(uint16_t word) {
        writes++;
        const uint16_t on = static_cast<uint16_t>(~word);
        int newInput = -1;
        for (int i = 0; i < 3; i++) {
            if (on & inputBit[i]) { CHECK(newInput == -1); newInput = i; }
        }
        if (newInput != input) {
            // An input may only be connected or disconnected in silence.
            CHECK(level == 0);
            CHECK(newInput == -1 || input == -1);
            input = newInput;
            inputSwitches++;
        }
        coils = false;
        const int before = level;
        for (int i = 0; i < 5; i++) {
            CHECK(!((on & setBit[i]) && (on & resetBit[i])));  // never both coils
            if (on & (setBit[i] | resetBit[i])) { coils = true; clicks[i]++; }
            if (on & setBit[i]) level &= ~(1 << i);
            if (on & resetBit[i]) level |= 1 << i;
        }
        if (level != before) levels.push_back(level);
    }
    void clear() { levels.clear(); inputSwitches = 0; writes = 0; std::memset(clicks, 0, sizeof clicks); }
};

Board board;

struct Rig {
    Preamp amp{[](uint16_t w) { board.write(w); }};
    uint32_t now = 1000;

    explicit Rig(Settings s = {10, 0}) { board = Board{}; amp.begin(s); }
    void send(Events e) { amp.tick(e, ++now); }
    void run(int ms) { while (ms--) send({}); }
    void power() { Events e; e.powerToggle = true; send(e); }
    void on() { power(); run(2500); CHECK(board.level == amp.settings().volume); board.clear(); }
    void muteButton() { Events e; e.muteToggle = true; send(e); }
    void volume(int d) { Events e; e.volumeDetents = d; send(e); }
    void input(int d) { Events e; e.inputDetents = d; send(e); }
    void ir(RemoteCode c) { Events e; e.remote = c; send(e); }
};

RemoteCode sendFrame(AppleRemoteDecoder& d, uint32_t frame, int skew = 0) {
    CHECK(d.onEdge(500000) == RemoteCode::None);
    CHECK(d.onEdge(9000 + skew) == RemoteCode::None);
    CHECK(d.onEdge(4500 - skew) == RemoteCode::None);
    RemoteCode result = RemoteCode::None;
    for (int i = 0; i < 32; i++) {
        CHECK(result == RemoteCode::None);
        CHECK(d.onEdge(560 + skew) == RemoteCode::None);
        result = d.onEdge((((frame >> i) & 1) ? 1690 : 560) - skew);
    }
    CHECK(d.onEdge(560 + skew) == RemoteCode::None);
    return result;
}

void volume_steps() {
    CHECK(moveVolume(10, 1, 4) == 14);
    CHECK(moveVolume(10, -1, 4) == 6);
    CHECK(moveVolume(29, 1, 4) == 31);
    CHECK(moveVolume(31, 1, 4) == 31);
    CHECK(moveVolume(2, -1, 4) == 1);
    CHECK(moveVolume(1, -1, 1) == 1);
}

void spin_speed() {
    SpinSpeed s;
    CHECK(s.onDetent(1, 1000) == 1);
    CHECK(s.onDetent(1, 1020) == 1);
    CHECK(s.onDetent(1, 1040) == 4);
    CHECK(s.onDetent(1, 1100) == 2);
    CHECK(s.onDetent(-1, 1110) == 1);
    CHECK(s.onDetent(-1, 1500) == 1);
}

void inputs() {
    DetentCounter c;
    CHECK(c.update(3) == 0);
    CHECK(c.update(4) == 1);
    CHECK(c.update(3) == 0);
    CHECK(c.update(4) == 0);
    CHECK(c.update(0) == -1);
    CHECK(c.update(65532) == -1);
    PressDetector p(0xF0);
    int presses = 0;
    for (int i = 0; i < 20; i++) presses += p.sample(false);
    CHECK(presses == 1);
}

void remote_frames() {
    AppleRemoteDecoder d;
    CHECK(sendFrame(d, 0xFA0787EE) == RemoteCode::Right);  // captured from a real remote
    for (int skew : {-200, 0, 200}) {
        const uint32_t id = 0x3C0087EE;
        for (uint32_t parity : {0u, 0x10000u}) {
            CHECK(sendFrame(d, id | 0x01u << 17 | parity, skew) == RemoteCode::Menu);
            CHECK(sendFrame(d, id | 0x02u << 17 | parity, skew) == RemoteCode::PlayPause);
            CHECK(sendFrame(d, id | 0x2Eu << 17 | parity, skew) == RemoteCode::PlayPause);
            CHECK(sendFrame(d, id | 0x2Fu << 17 | parity, skew) == RemoteCode::PlayPause);
            CHECK(sendFrame(d, id | 0x04u << 17 | parity, skew) == RemoteCode::Left);
            CHECK(sendFrame(d, id | 0x05u << 17 | parity, skew) == RemoteCode::Up);
            CHECK(sendFrame(d, id | 0x06u << 17 | parity, skew) == RemoteCode::Down);
        }
    }
    CHECK(sendFrame(d, 0x3C0A1234) == RemoteCode::Unknown);  // another vendor
}

void remote_repeat() {
    AppleRemoteDecoder d;
    CHECK(d.onEdge(90000) == RemoteCode::None);
    CHECK(d.onEdge(9000) == RemoteCode::None);
    CHECK(d.onEdge(2250) == RemoteCode::Repeat);
    CHECK(d.onEdge(560) == RemoteCode::None);
    // A broken frame must not block the next one.
    d.onEdge(9000); d.onEdge(4500); d.onEdge(560); d.onEdge(3000);
    CHECK(sendFrame(d, 0xFA0787EE) == RemoteCode::Right);
}

// Every volume change: no overshoot and only the relays that differ are pulsed.
void transitions() {
    for (int from = 1; from <= 31; from++) {
        for (int to = 1; to <= 31; to++) {
            board = Board{};
            RelaySequencer seq([](uint16_t w) { board.write(w); });
            uint32_t now = 0;
            auto settle = [&] { for (int i = 0; i < 300; i++) seq.tick(++now); CHECK(seq.settled()); };
            seq.begin();
            seq.setTarget(0, static_cast<uint8_t>(from));
            settle();
            CHECK(board.level == from);
            board.clear();
            seq.setTarget(0, static_cast<uint8_t>(to));
            settle();
            CHECK(board.level == to && !board.coils);
            for (int level : board.levels) CHECK(level <= (from > to ? from : to));
            for (int i = 0; i < 5; i++) CHECK(board.clicks[i] == (((from ^ to) >> i) & 1));
        }
    }
}

void fast_spin() {
    Rig r({1, 0});
    r.on();
    r.volume(1); r.run(19);
    r.volume(1); r.run(19);
    CHECK(r.amp.settings().volume == 3);
    board.clear();
    for (int i = 0; i < 6; i++) { r.volume(1); r.run(19); }
    CHECK(r.amp.settings().volume == 27);
    CHECK(board.level == 27);
    CHECK(board.clicks[0] == 0 && board.clicks[1] == 0);
}

void input_switch() {
    Rig r;
    r.on();
    r.input(1); r.run(2500);
    CHECK(r.amp.outputs().inputLed == 1 && board.input == 0);
    r.input(1); r.run(2900);  // the delay starts again
    CHECK(r.amp.outputs().inputLed == 2 && board.input == 0 && board.inputSwitches == 0);
    r.run(500);
    CHECK(board.input == 2 && board.level == 10);
    CHECK(board.inputSwitches == 2);  // open the old one, close the new one
}

void input_return() {
    Rig r;
    r.on();
    r.input(1); r.run(2500);
    r.input(-1); r.run(5000);
    CHECK(board.input == 0 && board.inputSwitches == 0 && board.levels.empty());
}

void mute() {
    Rig r;
    r.on();
    r.ir(RemoteCode::PlayPause); r.run(100);
    r.ir(RemoteCode::PlayPause); r.run(200);  // second frame of the aluminium remote
    CHECK(r.amp.muted() && board.level == 0 && board.input == -1);
    r.run(500);
    r.ir(RemoteCode::PlayPause); r.run(300);
    CHECK(!r.amp.muted() && board.level == 10 && board.input == 0);
    r.run(500);
    r.ir(RemoteCode::PlayPause); r.run(300);
    r.volume(1); r.run(300);
    CHECK(!r.amp.muted() && board.level == 11);
}

void mute_button() {
    Rig r;
    r.muteButton(); r.run(500);                            // ignored when off
    CHECK(!r.amp.muted());
    r.on();
    r.muteButton(); r.run(500);
    CHECK(r.amp.muted() && board.level == 0 && board.input == -1);
    r.muteButton(); r.run(500);
    CHECK(!r.amp.muted() && board.level == 10 && board.input == 0);
    r.muteButton(); r.run(500);
    r.ir(RemoteCode::PlayPause); r.run(500);               // the remote can cancel it
    CHECK(!r.amp.muted() && board.level == 10);
    r.muteButton(); r.run(500);
    r.volume(1); r.run(500);
    CHECK(!r.amp.muted() && board.level == 11);
}

void remote_volume() {
    Rig r;
    r.on();
    r.ir(RemoteCode::Up); r.run(109);
    CHECK(board.level == 11);
    for (int i = 0; i < 5; i++) { r.ir(RemoteCode::Repeat); r.run(109); }
    CHECK(board.level == 16);
    r.ir(RemoteCode::Repeat); r.run(109);
    CHECK(board.level == 18);
    r.run(500);
    r.ir(RemoteCode::Repeat); r.run(109);  // stale repeat
    CHECK(board.level == 18);
    r.ir(RemoteCode::Right); r.run(109);
    r.ir(RemoteCode::Repeat); r.run(3500);  // selection does not repeat
    CHECK(board.input == 1);
}

void power() {
    Rig r;
    r.run(100);
    CHECK(!r.amp.outputs().powerSupply && board.input == -1);
    r.volume(1); r.ir(RemoteCode::Up);
    CHECK(r.amp.settings().volume == 10);
    r.power(); r.run(900);
    CHECK(r.amp.outputs().powerSupply && r.amp.outputs().remoteOut && board.input == -1);
    r.run(1500);
    CHECK(!r.amp.outputs().remoteOut && board.input == 0 && board.level == 10);
    r.volume(1); r.run(500);
    CHECK(!r.amp.outputs().remoteOut);
    r.power(); r.run(5);
    CHECK(r.amp.outputs().powerSupply && board.level != 0);
    for (int i = 0; i < 500; i++) {
        r.run(1);
        if (!r.amp.outputs().powerSupply) CHECK(board.level == 0 && board.input == -1);
    }
    CHECK(!r.amp.outputs().powerSupply);
    r.power(); r.run(100); r.power(); r.run(500);  // off again while starting
    CHECK(!r.amp.outputs().powerSupply && board.input == -1);
}

void remote_power() {
    Rig r;
    const auto repeat = [&](int count) {
        while (count--) { r.ir(RemoteCode::Repeat); r.run(107); }
    };
    const auto on = [&] { return r.amp.outputs().powerLed; };
    repeat(20);                                            // no Menu before the repeats
    CHECK(!on());
    r.ir(RemoteCode::Menu); r.run(107); repeat(8);         // released too early
    CHECK(!on());
    r.run(2000); repeat(5);                                // stale repeats
    CHECK(!on());
    r.ir(RemoteCode::Menu); r.run(107); repeat(8);
    CHECK(!on());
    repeat(2);
    CHECK(on());
    repeat(40);                                            // held on: toggles only once
    CHECK(on() && board.input == 0 && board.level == 10);
    r.ir(RemoteCode::Menu); r.run(3000);                   // a short press does nothing
    CHECK(on() && board.level == 10);
    r.ir(RemoteCode::Menu); r.run(107); repeat(5);
    r.ir(RemoteCode::Up); r.run(107); repeat(3);           // another button ends the hold
    CHECK(on());
    r.run(500);
    r.ir(RemoteCode::Menu); r.run(107); repeat(40);
    CHECK(!on() && !r.amp.outputs().powerSupply && board.input == -1 && board.level == 0);
    r.run(2500);
    r.amp.takeSaveRequest();
    CHECK(r.amp.canSleep());
}

void save() {
    Rig r;
    r.on();
    CHECK(!r.amp.takeSaveRequest());
    r.volume(1); r.run(2000);
    r.volume(1); r.run(2900);
    CHECK(!r.amp.takeSaveRequest());
    r.run(200);
    CHECK(r.amp.takeSaveRequest() && !r.amp.takeSaveRequest());
    r.volume(1); r.power(); r.run(500);
    CHECK(r.amp.takeSaveRequest());
}

// Every rest position, direction and wake-up channel, waking on the first edge of that
// channel, as in Sleep.cpp.
void wake_steps() {
    const bool ch1[4] = {false, true, true, false};
    const bool ch2[4] = {false, false, true, true};
    for (int start = 0; start < 4; start++) {
        for (int direction : {1, -1}) {
            for (bool wakeOnCh1 : {true, false}) {
                int p = start, moved = 0;
                do {
                    p = (p + direction) & 3;
                    moved += direction;
                } while (wakeOnCh1 ? ch1[p] == ch1[start] : ch2[p] == ch2[start]);
                CHECK(quadratureSteps(ch1[start], ch2[start], ch1[p], ch2[p], wakeOnCh1) == moved);
            }
        }
        CHECK(quadratureSteps(ch1[start], ch2[start], ch1[start], ch2[start], true) == 0);
    }
}

void bus_traffic() {
    Rig r;
    r.on();
    r.run(60000);
    CHECK(board.writes == 0);
    r.volume(1); r.run(1000);   // 10 -> 11: one coil on, off
    CHECK(board.level == 11 && board.writes == 2);
    board.clear();
    r.volume(1); r.run(1000);   // 11 -> 12: attenuate, bypass, off
    CHECK(board.level == 12 && board.writes == 3);
    board.clear();
    r.input(1); r.run(1000);    // selecting alone sends nothing
    CHECK(board.writes == 0);
}

void sleep() {
    Rig r;
    r.run(100);
    CHECK(r.amp.canSleep());                               // off
    r.power(); r.run(500);
    CHECK(!r.amp.canSleep());                              // starting
    r.run(2000);
    CHECK(r.amp.canSleep());                               // on and idle
    r.volume(1); r.run(2900);
    CHECK(!r.amp.canSleep());                              // not saved yet
    r.run(200);
    CHECK(r.amp.takeSaveRequest() && r.amp.canSleep());
    r.input(1); r.run(1000);
    CHECK(!r.amp.canSleep());                              // selection pending
    r.input(-1); r.run(1);
    CHECK(r.amp.canSleep());
    r.ir(RemoteCode::PlayPause); r.run(1000);
    CHECK(!r.amp.canSleep());                              // muted, LED blinks
    r.ir(RemoteCode::PlayPause); r.run(1000);
    CHECK(r.amp.canSleep());
    r.power(); r.run(100);
    CHECK(!r.amp.canSleep());                              // REMOTE_OUT pulse
    r.run(2500);
    r.amp.takeSaveRequest();
    CHECK(r.amp.canSleep());
    PressDetector p(0xF0);
    CHECK(p.stable()); p.sample(false); CHECK(!p.stable());
}

#define T(name) {#name, name}
const struct { const char* name; void (*run)(); } tests[] = {
    T(volume_steps), T(spin_speed), T(inputs), T(remote_frames), T(remote_repeat), T(transitions),
    T(fast_spin), T(input_switch), T(input_return), T(mute), T(mute_button), T(remote_volume), T(power), T(remote_power), T(save),
    T(wake_steps), T(bus_traffic), T(sleep)};

}  // namespace

int main(int argc, char** argv) {
    int count = 0;
    for (const auto& t : tests) {
        if (argc > 1 && std::strcmp(argv[1], t.name) != 0) continue;
        t.run();
        std::printf("ok %s\n", t.name);
        count++;
    }
    return count > 0 ? 0 : 2;
}
