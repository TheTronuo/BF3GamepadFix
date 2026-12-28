#include "bf3/runtime/hooks.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hash_rules.hpp"
#include "bf3/runtime/input_frames.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/runtime/resource_memory.hpp"
#include <MinHook.h>
#include <Xinput.h>
#include <cstdio>
#include <cstring>

namespace bf3::runtime {
namespace {
BYTE* game_base = nullptr;
using ShaFinal = int(__cdecl*)(unsigned char*, void*);
using BindingText = void*(__cdecl*)(void*, const InputBindingVector*);
using StringCtor = void(__thiscall*)(void*, const char*, const char*);
ShaFinal real_sha_final = nullptr;
BindingText real_binding_text = nullptr;
LONG logged_first_sha_remap = 0;
LONG logged_first_pad_frame = 0;
LONG logged_first_pad_fallback = 0;
LONG logged_xinput_at_label = 0;

void log_xinput_snapshot(const char* phase) noexcept {
    using GetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
    using GetCapsFn = DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*);
    bool any_dll = false;
    for (const wchar_t* dll_name : {L"xinput1_4.dll", L"xinput9_1_0.dll", L"xinput1_3.dll"}) {
        const auto mod = GetModuleHandleW(dll_name);
        if (!mod)
            continue;
        any_dll = true;
        const auto get_state =
            reinterpret_cast<GetStateFn>(GetProcAddress(mod, "XInputGetState"));
        const auto get_caps =
            reinterpret_cast<GetCapsFn>(GetProcAddress(mod, "XInputGetCapabilities"));
        for (DWORD slot = 0; slot < XUSER_MAX_COUNT; ++slot) {
            XINPUT_STATE st{};
            const DWORD sr = get_state ? get_state(slot, &st) : ERROR_PROC_NOT_FOUND;
            if (sr == ERROR_SUCCESS) {
                XINPUT_CAPABILITIES caps{};
                const DWORD cr = get_caps ? get_caps(slot, 0, &caps) : ERROR_PROC_NOT_FOUND;
                char line[224]{};
                sprintf_s(line,
                          "DIAG XInput (%s): %ls slot=%lu CONNECTED (packet=%lu, buttons=0x%04X, "
                          "caps_rc=%lu, subType=%u, flags=0x%04X)",
                          phase, dll_name, slot, st.dwPacketNumber, st.Gamepad.wButtons, cr,
                          static_cast<unsigned>(caps.SubType), static_cast<unsigned>(caps.Flags));
                log_line(line);
            }
        }
        char summary[160]{};
        XINPUT_STATE s0{};
        const DWORD r0 = get_state ? get_state(0, &s0) : ERROR_PROC_NOT_FOUND;
        sprintf_s(summary, "DIAG XInput (%s): loaded %ls (slot0 rc=%lu)", phase, dll_name, r0);
        log_line(summary);
    }
    if (!any_dll) {
        char msg[128]{};
        sprintf_s(msg, "DIAG XInput (%s): no xinput*.dll loaded in process yet", phase);
        log_line(msg);
    }
}

int __cdecl sha_final_hook(unsigned char* output, void* context) {
    const auto result = real_sha_final(output, context);
    if (result == 1 && output) {
        const auto rule = apply_hash_rule(output);
        if (rule && !InterlockedExchange(&logged_first_sha_remap, 1)) {
            char msg[160]{};
            sprintf_s(msg, "DIAG: First SHA1 catalog remap applied (rule #%u: %s)", rule,
                      hash_rules()[rule - 1].name);
            log_line(msg);
        }
    }
    return result;
}

const char* guarded_frame(const InputBindingVector* bindings) noexcept {
    __try {
        const auto first = *reinterpret_cast<const WORD*>(game_base + address::pad_type_first);
        const auto last = *reinterpret_cast<const WORD*>(game_base + address::pad_type_last);
        if (!first || last < first || last - first > 32 ||
            *reinterpret_cast<const DWORD*>(game_base + address::pad_type_first - 0x14) !=
                address::image_base + address::pad_descriptor ||
            *reinterpret_cast<const DWORD*>(game_base + address::pad_descriptor) !=
                address::image_base + address::pad_type_name) {
            return nullptr;
        }
        return choose_native_pad_frame(bindings, first, last);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

void* __cdecl binding_text_hook(void* output, const InputBindingVector* bindings) {
    if (!InterlockedExchange(&logged_xinput_at_label, 1))
        log_xinput_snapshot("first-label-query");
    const auto* frame = guarded_frame(bindings);
    if (frame && !InterlockedExchange(&logged_first_pad_frame, 1)) {
        const auto first = *reinterpret_cast<const WORD*>(game_base + address::pad_type_first);
        const auto last = *reinterpret_cast<const WORD*>(game_base + address::pad_type_last);
        char msg[192]{};
        sprintf_s(msg, "DIAG: First native pad binding selected: \"%s\" (pad_type=%u..%u)", frame,
                  static_cast<unsigned>(first), static_cast<unsigned>(last));
        log_line(msg);
    } else if (!frame && !InterlockedExchange(&logged_first_pad_fallback, 1)) {
        const auto first = *reinterpret_cast<const WORD*>(game_base + address::pad_type_first);
        const auto last = *reinterpret_cast<const WORD*>(game_base + address::pad_type_last);
        char msg[192]{};
        sprintf_s(msg,
                  "DIAG: First non-pad/fallback binding retained native label (pad_type=%u..%u)",
                  static_cast<unsigned>(first), static_cast<unsigned>(last));
        log_line(msg);
    }
    if (!frame || !output)
        return real_binding_text(output, bindings);
    std::memset(output, 0, 16);
    reinterpret_cast<StringCtor>(game_base + address::string_ctor)(output, frame,
                                                                   frame + std::strlen(frame));
    return output;
}
} // namespace

bool install_hooks(BYTE* image, PromptStyle style) noexcept {
    if (!has_expected_hook_targets(image, address::image_size) ||
        !has_expected_prompt_target(image, address::image_size)) {
        log_line("Code/data signature guard failed; controller hooks skipped");
        return false;
    }
    const auto sha_rva = find_sha_final(image, address::image_size);
    if (!sha_rva) {
        log_line("SHA1 finalization signature not found; hooks skipped");
        return false;
    }
    game_base = image;
    const auto initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
        log_line("MinHook initialization failed");
        return false;
    }
    auto* sha = image + sha_rva;
    auto* text = image + address::binding_text;
    auto* movie = image + address::memory_file_ctor;
    if (MH_CreateHook(sha, reinterpret_cast<LPVOID>(&sha_final_hook),
                      reinterpret_cast<LPVOID*>(&real_sha_final)) != MH_OK ||
        MH_CreateHook(text, reinterpret_cast<LPVOID>(&binding_text_hook),
                      reinterpret_cast<LPVOID*>(&real_binding_text)) != MH_OK ||
        !create_prompt_hook(image, style)) {
        MH_RemoveHook(sha);
        MH_RemoveHook(text);
        remove_prompt_hook(image);
        log_line("Hook creation failed; hooks skipped");
        return false;
    }
    if (MH_QueueEnableHook(sha) != MH_OK || MH_QueueEnableHook(text) != MH_OK ||
        MH_QueueEnableHook(movie) != MH_OK || MH_ApplyQueued() != MH_OK) {
        MH_DisableHook(sha);
        MH_DisableHook(text);
        remove_prompt_hook(image);
        MH_RemoveHook(sha);
        MH_RemoveHook(text);
        log_line("Hook enable failed; hooks skipped");
        return false;
    }
    if (!install_resource_read_hook(image)) {
        MH_DisableHook(sha);
        MH_DisableHook(text);
        remove_prompt_hook(image);
        MH_RemoveHook(sha);
        MH_RemoveHook(text);
        log_line("Resource hook failed; controller hooks rolled back");
        return false;
    }
    char info[160]{};
    sprintf_s(info, "Runtime hooks active (SHA1 RVA 0x%06lX, formatter RVA 0x%06lX, GFx RVA 0x%06lX)",
              sha_rva, address::binding_text, address::memory_file_ctor);
    log_line(info);
    log_xinput_snapshot("startup");
    return true;
}
} // namespace bf3::runtime
