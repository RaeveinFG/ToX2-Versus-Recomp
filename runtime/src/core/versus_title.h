#pragma once

#include <cstdint>

#include "tox2/ppu_context.h"

namespace tox2 {

// Called by the dispatcher for each title-script native call (index into the native table). Returns true when it
// handled the call itself (the native must not run; r3 holds its result), false to run the native as usual.
bool handleScriptNative(Tox2PpuContext* ctx, std::uint8_t* base, std::uint32_t index);

}  // namespace tox2
