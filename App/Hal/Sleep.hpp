#pragma once

// STOP mode: every clock is off, so the processor is electrically quiet. Pins, the relay
// board and RAM keep their state.
namespace power {

void init();
// Stops until the power button, REMOTE_IN, the IR receiver or an encoder moves, then
// restores the clocks. HAL_GetTick() stands still meanwhile. Returns at once if a wake-up
// event is pending or `cancel` is set; it is checked with interrupts masked, so an event
// handled just before the call is not slept through.
void stop(const volatile bool& cancel);

}  // namespace power
