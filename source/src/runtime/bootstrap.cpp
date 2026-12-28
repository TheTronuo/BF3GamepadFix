#include "bf3/runtime/config.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hooks.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/ui_scaling.hpp"

namespace bf3::runtime {
bool initialize_runtime() noexcept {
    static LONG initialized = 0;
    if (InterlockedCompareExchange(&initialized, 1, 0) != 0)
        return false;
    auto* image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    log_line("BF3GamepadFix 0.25.0 ASI (build 1776553): native console bindings; configurable artwork");
    if (!is_supported_executable(image)) {
        log_line("Unsupported executable; runtime changes skipped");
        return false;
    }
    const auto config = read_prompt_config(config_path());
    if (!config.valid)
        log_line("Invalid PromptStyle; safe default Xbox360 selected");

    const auto ui = read_ui_scaling_config(config_path());
    if (!ui.valid)
        log_line("Invalid UIScalingFix; default 1 selected");
    const auto scaling = configure_ui_scaling(image, address::image_size, ui.enabled);
    switch (scaling) {
    case UiScalingState::Disabled:
        log_line("UIScalingFix=0: integrated UI scaling disabled");
        break;
    case UiScalingState::Applied:
        log_line("UIScalingFix=1: 10 guarded viewport/HUD scaling patches applied");
        break;
    case UiScalingState::AlreadyApplied:
        log_line("UIScalingFix=1: compatible UI scaling already active; no duplicate writes");
        break;
    case UiScalingState::Rejected:
        log_line("UI scaling guard mismatch; UI left unchanged; controller initialization continues");
        break;
    case UiScalingState::WriteFailed:
        log_line("UI scaling write failed; rollback attempted; controller hooks skipped");
        return false;
    }

    if (!install_hooks(image, config.style))
        return false;

    if (scaling == UiScalingState::Applied) {
        log_line(install_hud_layout(image)
                     ? "UIScalingFix=1: nametag and commorose scaling hooks active"
                     : "UIScalingFix=1: nametag/commorose layout mismatch; inline scaling retained");
    }

    log_line(config.style == PromptStyle::PS3
                 ? "PromptStyle=PS3: GFx memory overlay active; native Xbox/XInput bindings active"
                 : "PromptStyle=Xbox360: GFx memory overlay active; native Xbox/XInput bindings active");
    return true;
}
} // namespace bf3::runtime
