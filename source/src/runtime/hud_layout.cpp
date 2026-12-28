#include "bf3/runtime/ui_scaling.hpp"
#include "bf3/runtime/engine.hpp"
#include <MinHook.h>
#include <cstring>

namespace bf3::runtime {
namespace {
// Replaces the two former executable code-cave patches (nametag and commorose)
// with in-module MinHook trampolines.
void* draw_tag_trampoline = nullptr;
void* read_display_trampoline = nullptr;
const float reference_height = 720.0f;
const BYTE* const* renderer_slot = nullptr;

__declspec(naked) void scale_tag() {
    // EDI holds the 3D icon component, XMM0 the computed icon size.
    // Preserve EFLAGS for the following conditional branch.
    __asm {
        lea esp, [esp-16]
        movups [esp], xmm1
        movss xmm1, [edi+384h]
        divss xmm1, reference_height
        mulss xmm0, xmm1
        movups xmm1, [esp]
        lea esp, [esp+16]
        jmp dword ptr [draw_tag_trampoline]
    }
}

void __cdecl adjust_wheel(const void* screen, double* transform) noexcept {
    constexpr DWORD wheel_guid[] = {0xc9639154, 0x4e99d107, 0x9569deb4, 0x66673e52};
    __try {
        if (!screen || std::memcmp(screen, wheel_guid, sizeof(wheel_guid)) != 0 || !renderer_slot)
            return;
        const BYTE* renderer = *renderer_slot;
        if (!renderer)
            return;
        const auto width = *reinterpret_cast<const WORD*>(renderer + 0x1a4);
        const auto height = *reinterpret_cast<const WORD*>(renderer + 0x1a6);
        if (width < 1280 || height < 720)
            return;
        transform[0] = 128000.0 / static_cast<double>(width);
        transform[1] = 72000.0 / static_cast<double>(height);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

__declspec(naked) void scale_rose() {
    // At the call site, X and Y scale percentages sit at ESP+18h and ESP+20h.
    // Preserve all registers and flags before resuming the pending call edx.
    __asm {
        pushfd
        pushad
        lea eax, [esp+36+18h]
        push eax
        push ebx
        call adjust_wheel
        add esp, 8
        popad
        popfd
        jmp dword ptr [read_display_trampoline]
    }
}
} // namespace

bool hud_layout_matches(const BYTE* base, DWORD size) noexcept {
    constexpr BYTE icon_store[] = {0x66, 0x0f, 0x5a, 0xc0, 0xf3, 0x0f,
                                   0x11, 0x44, 0x24, 0x24, 0x0f, 0x85};
    constexpr BYTE icon_height[] = {0xf3, 0x0f, 0x10, 0x8f, 0x84, 0x03, 0x00, 0x00};
    constexpr BYTE display_call[] = {0x11, 0x44, 0x24, 0x30, 0xff, 0xd2,
                                     0x8b, 0x5d, 0x0c, 0xf2, 0x0f, 0x10};
    return base && size == address::image_size &&
           !std::memcmp(base + address::nametag_scale_site - 4, icon_store, sizeof(icon_store)) &&
           !std::memcmp(base + 0x00630457, icon_height, sizeof(icon_height)) &&
           !std::memcmp(base + address::commorose_scale_site - 4, display_call,
                        sizeof(display_call));
}

bool install_hud_layout(BYTE* base) noexcept {
    if (!hud_layout_matches(base, address::image_size))
        return false;
    const auto init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED)
        return false;
    renderer_slot = reinterpret_cast<const BYTE* const*>(base + address::dx_renderer_slot);
    auto* tag = base + address::nametag_scale_site;
    auto* rose = base + address::commorose_scale_site;
    if (MH_CreateHook(tag, reinterpret_cast<LPVOID>(&scale_tag), &draw_tag_trampoline) != MH_OK)
        return false;
    if (MH_CreateHook(rose, reinterpret_cast<LPVOID>(&scale_rose), &read_display_trampoline) !=
        MH_OK) {
        MH_RemoveHook(tag);
        return false;
    }
    if (MH_QueueEnableHook(tag) == MH_OK && MH_QueueEnableHook(rose) == MH_OK &&
        MH_ApplyQueued() == MH_OK) {
        return true;
    }
    MH_DisableHook(tag);
    MH_DisableHook(rose);
    MH_RemoveHook(tag);
    MH_RemoveHook(rose);
    return false;
}
} // namespace bf3::runtime
