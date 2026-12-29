#include "IrReceiver.hpp"

#include "main.h"

namespace ir {

namespace {

constexpr uint8_t kQueueSize = 8;  // power of two

preamp::AppleRemoteDecoder decoder;
uint32_t lastEdge = 0;

// Single producer (interrupt), single consumer (main loop).
volatile preamp::RemoteCode queue[kQueueSize];
volatile uint8_t head = 0;
volatile uint8_t tail = 0;

}  // namespace

void init() {
    // Free-running CPU cycle counter for edge timing.
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

preamp::RemoteCode poll() {
    const uint8_t index = tail;
    if (index == head) return preamp::RemoteCode::None;
    const preamp::RemoteCode code = queue[index];
    tail = (index + 1) % kQueueSize;
    return code;
}

}  // namespace ir

// Called by the CubeMX-generated EXTI handlers for every EXTI pin.
extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    using namespace ir;

    if (pin != IR_CONTROL_Pin) return;
    const uint32_t now = DWT->CYCCNT;

    const uint32_t width = (now - lastEdge) / (SystemCoreClock / 1000000U);
    lastEdge = now;

    const preamp::RemoteCode code = decoder.onEdge(width);
    if (code == preamp::RemoteCode::None) return;

    const uint8_t index = head;
    const uint8_t next = (index + 1) % kQueueSize;
    if (next == tail) return;  // full
    queue[index] = code;
    head = next;
}
