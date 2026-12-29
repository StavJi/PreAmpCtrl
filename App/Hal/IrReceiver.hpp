#pragma once

#include "AppleRemote.hpp"

// IR receiver on IR_CONTROL (PB10), decoded in the EXTI interrupt. The pin (both edges)
// and its interrupt are configured in the .ioc.
namespace ir {

void init();
// Next received code, or RemoteCode::None.
preamp::RemoteCode poll();

}  // namespace ir
