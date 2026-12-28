#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/hash.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/prompt_movie.hpp"
#include <MinHook.h>
#include <cstdio>
#include <utility>

namespace bf3::runtime {
namespace {
using MemoryFileCtor = void*(__thiscall*)(void*, const char*, const BYTE*, int);
MemoryFileCtor real_memory_file_ctor = nullptr;
SRWLOCK movie_lock = SRWLOCK_INIT;
Bytes cached_xbox_movie;
Bytes cached_ps3_movie;
PromptStyle selected_style = PromptStyle::Xbox360;
LONG logged_first_gfx = 0;
LONG logged_mismatch_gfx = 0;

const BYTE* select_movie(const BYTE* data, int size) noexcept {
    try {
        auto changed = make_prompt_movie(data, static_cast<std::size_t>(size), selected_style);
        if (!changed.bytes.empty()) {
            auto& cached = selected_style == PromptStyle::PS3 ? cached_ps3_movie : cached_xbox_movie;
            if (cached.empty()) {
                cached = std::move(changed.bytes);
                log_line(selected_style == PromptStyle::PS3
                             ? "PS3 prompt movie supplied to GFx; Xbox QTE button IDs retained"
                             : "Xbox360 prompt movie supplied to GFx; shared UI platform stays win32");
            }
            return cached.data();
        }
        if (!InterlockedExchange(&logged_mismatch_gfx, 1)) {
            const auto digest = sha256(data, static_cast<std::size_t>(size));
            char msg[192]{};
            sprintf_s(msg, "DIAG: GFx movie of size %d did not match stock SHA256 (got %.16s...)",
                      size, digest.c_str());
            log_line(msg);
        }
    } catch (...) {
        log_line("DIAG: Prompt movie transformation threw exception; stock PC movie retained");
    }
    return data;
}

const BYTE* guarded_movie(const char* name, const BYTE* data, int size) noexcept {
    if (!InterlockedExchange(&logged_first_gfx, 1)) {
        char msg[192]{};
        sprintf_s(msg, "DIAG: First GFx memory_file_ctor reached (name=\"%.64s\", size=%d)",
                  name ? name : "<null>", size);
        log_line(msg);
    }
    if (!data || size != static_cast<int>(stock_movie_size)) {
        if (data && size >= 500000 && !InterlockedExchange(&logged_mismatch_gfx, 1)) {
            char msg[192]{};
            sprintf_s(msg, "DIAG: Large GFx movie seen with unexpected size=%d (name=\"%.64s\")",
                      size, name ? name : "<null>");
            log_line(msg);
        }
        return data;
    }
    const BYTE* result = data;
    AcquireSRWLockExclusive(&movie_lock);
    __try {
        __try {
            result = select_movie(data, size);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            log_line("DIAG: GFx source buffer unreadable; stock movie retained");
        }
    } __finally {
        ReleaseSRWLockExclusive(&movie_lock);
    }
    return result;
}

void* __fastcall memory_file_ctor_hook(void* self_ptr, void*, const char* name, const BYTE* data,
                                       int size) {
    return real_memory_file_ctor(self_ptr, name, guarded_movie(name, data, size), size);
}
} // namespace

bool create_prompt_hook(BYTE* image, PromptStyle style) noexcept {
    if (!has_expected_prompt_target(image, address::image_size))
        return false;
    selected_style = style;
    return MH_CreateHook(image + address::memory_file_ctor,
                         reinterpret_cast<LPVOID>(&memory_file_ctor_hook),
                         reinterpret_cast<LPVOID*>(&real_memory_file_ctor)) == MH_OK;
}

void remove_prompt_hook(BYTE* image) noexcept {
    if (image) {
        MH_DisableHook(image + address::memory_file_ctor);
        MH_RemoveHook(image + address::memory_file_ctor);
    }
}

bool install_prompt_hook_for_test(BYTE* image, PromptStyle style) noexcept {
    if (!create_prompt_hook(image, style))
        return false;
    if (MH_EnableHook(image + address::memory_file_ctor) != MH_OK) {
        MH_RemoveHook(image + address::memory_file_ctor);
        return false;
    }
    return true;
}
} // namespace bf3::runtime
