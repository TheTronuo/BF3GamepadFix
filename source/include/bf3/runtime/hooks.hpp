#pragma once

#include "bf3/runtime/config.hpp"
#include <windows.h>

namespace bf3::runtime {
bool install_hooks(BYTE* image, PromptStyle style) noexcept;
bool initialize_runtime() noexcept;
} // namespace bf3::runtime
