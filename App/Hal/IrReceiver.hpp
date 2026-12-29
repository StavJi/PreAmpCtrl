#pragma once

#include "AppleRemote.hpp"

// IR receiver on IR_CONTROL (PB10), decoded in the EXTI interrupt. The pin (both edges)
// and its interrupt are configured in the .ioc.
namespace ir {

void init();
// Called from the EXTI interrupt on every edge of the receiver output.
void onEdge();
// Next received code, or RemoteCode::None.
preamp::RemoteCode poll();

}  // namespace ir
