#pragma once

#include "bf3/runtime/config.hpp"
#include <windows.h>

namespace bf3::runtime {
bool create_prompt_hook(BYTE* image, PromptStyle style) noexcept;
void remove_prompt_hook(BYTE* image) noexcept;
bool install_prompt_hook_for_test(BYTE* image, PromptStyle style) noexcept;
bool has_expected_prompt_target(const BYTE* image, DWORD size) noexcept;
} // namespace bf3::runtime
