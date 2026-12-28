#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/prompt_movie.hpp"
#include <MinHook.h>
#include <utility>

namespace bf3::runtime {
namespace {
using MemoryFileCtor = void*(__thiscall*)(void*, const char*, const BYTE*, int);
MemoryFileCtor real_memory_file_ctor = nullptr;
SRWLOCK movie_lock = SRWLOCK_INIT;
// The GFx renderer borrows the movie pointer. Keep immutable copies alive until exit.
Bytes cached_xbox_movie;
Bytes cached_ps3_movie;
PromptStyle selected_style = PromptStyle::Xbox360;

const BYTE* select_movie(const BYTE* data, int size) noexcept {
    try {
        // Re-verify the source digest on each call because an allocator can reuse addresses.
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
    } catch (...) {
        log_line("Prompt movie transformation failed; stock PC movie retained");
    }
    return data;
}

const BYTE* guarded_movie(const BYTE* data, int size) noexcept {
    if (!data || size != static_cast<int>(stock_movie_size))
        return data;
    const BYTE* result = data;
    AcquireSRWLockExclusive(&movie_lock);
    __try {
        __try {
            result = select_movie(data, size);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            log_line("GFx source buffer unreadable; stock movie retained");
        }
    } __finally {
        ReleaseSRWLockExclusive(&movie_lock);
    }
    return result;
}

void* __fastcall memory_file_ctor_hook(void* self_ptr, void*, const char* name, const BYTE* data,
                                       int size) {
    return real_memory_file_ctor(self_ptr, name, guarded_movie(data, size), size);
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
