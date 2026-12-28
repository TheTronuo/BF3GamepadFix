#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hooks.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/resource_memory.hpp"
#include <MinHook.h>

namespace {
HINSTANCE self = nullptr;
using LoadLibA = HMODULE(WINAPI*)(LPCSTR);
using LoadLibExA = HMODULE(WINAPI*)(LPCSTR, HANDLE, DWORD);
using LoadLibW = HMODULE(WINAPI*)(LPCWSTR);
using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD,
                                      HANDLE);

LoadLibA original_load_library_a = nullptr;
LoadLibExA original_load_library_ex_a = nullptr;
LoadLibW original_load_library_w = nullptr;
CreateFileWFn original_create_file_w = nullptr;
LONG activated = 0;
LONG active_probe_tid = 0;

#ifdef BF3_BOOTSTRAP_TEST
LONG bootstrap_test_calls = 0;
#endif

char lower_ascii(char c) noexcept {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c + ('a' - 'A')) : c;
}

char lower_wide(wchar_t c) noexcept {
    if (c > 0x7f)
        return 0;
    return lower_ascii(static_cast<char>(c));
}

// Stack-free substring matchers: safe on threads with 64 KiB reserved stacks.
bool contains_ascii_ci(const char* haystack, const char* needle) noexcept {
    if (!haystack || !needle || !*needle)
        return false;
    for (const char* p = haystack; *p; ++p) {
        const char* a = p;
        const char* b = needle;
        while (*a && *b && lower_ascii(*a) == lower_ascii(*b)) {
            ++a;
            ++b;
        }
        if (!*b)
            return true;
    }
    return false;
}

bool contains_wide_ci(const wchar_t* haystack, const char* needle) noexcept {
    if (!haystack || !needle || !*needle)
        return false;
    for (const wchar_t* p = haystack; *p; ++p) {
        const wchar_t* a = p;
        const char* b = needle;
        while (*a && *b && lower_wide(*a) == lower_ascii(*b)) {
            ++a;
            ++b;
        }
        if (!*b)
            return true;
    }
    return false;
}

bool is_build_info_probe_a(LPCSTR name) noexcept {
    return contains_ascii_ci(name, "engine.buildinfo");
}

bool is_build_info_probe_w(LPCWSTR name) noexcept {
    return contains_wide_ci(name, "engine.buildinfo");
}

bool is_early_catalog_probe_w(LPCWSTR name) noexcept {
    return contains_wide_ci(name, "data\\cas.cat") || contains_wide_ci(name, "data/cas.cat") ||
           contains_wide_ci(name, "data\\layout.toc") ||
           contains_wide_ci(name, "data/layout.toc") ||
           contains_wide_ci(name, "data\\initfs_win32") ||
           contains_wide_ci(name, "data/initfs_win32");
}

#ifndef BF3_BOOTSTRAP_TEST
bool hook_targets_ready(BYTE* image) noexcept {
    // The EA protection stub leaves .text encrypted/inaccessible until unpacking finishes.
    __try {
        return bf3::runtime::has_expected_hook_targets(image, bf3::runtime::address::image_size);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#endif

void activate_if_ready(const char* trigger) noexcept {
#ifdef BF3_BOOTSTRAP_TEST
    (void)trigger;
    InterlockedIncrement(&bootstrap_test_calls);
#else
    if (InterlockedCompareExchange(&activated, 0, 0) != 0)
        return;
    auto* image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!hook_targets_ready(image))
        return;
    if (InterlockedCompareExchange(&activated, 1, 0) != 0)
        return;
    bf3::runtime::log_line(trigger);
    if (!bf3::runtime::prepare_resource_overlays(self))
        return;
    if (!bf3::runtime::initialize_runtime()) {
        bf3::runtime::remove_resource_overlays();
        bf3::runtime::log_line("Controller startup failed; memory resource overlay rolled back");
    }
#endif
}

HMODULE WINAPI load_library_a_hook(LPCSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    const auto result = original_load_library_a(name);
    if (outer) {
        if (!InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_a(name)) {
            const auto error = GetLastError();
            activate_if_ready("Unpacked engine reached at BuildInfo probe (LoadLibraryA)");
            SetLastError(error);
        }
        InterlockedExchange(&active_probe_tid, 0);
    }
    return result;
}

HMODULE WINAPI load_library_ex_a_hook(LPCSTR name, HANDLE file, DWORD flags) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    const auto result = original_load_library_ex_a(name, file, flags);
    if (outer) {
        if (!InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_a(name)) {
            const auto error = GetLastError();
            activate_if_ready("Unpacked engine reached at BuildInfo probe (LoadLibraryExA)");
            SetLastError(error);
        }
        InterlockedExchange(&active_probe_tid, 0);
    }
    return result;
}

HMODULE WINAPI load_library_w_hook(LPCWSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    const auto result = original_load_library_w(name);
    if (outer) {
        if (!InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_w(name)) {
            const auto error = GetLastError();
            activate_if_ready("Unpacked engine reached at BuildInfo probe (LoadLibraryW)");
            SetLastError(error);
        }
        InterlockedExchange(&active_probe_tid, 0);
    }
    return result;
}

HANDLE WINAPI create_file_w_hook(LPCWSTR name, DWORD access, DWORD share,
                                 LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags,
                                 HANDLE temp_file) {
    if (!InterlockedCompareExchange(&activated, 0, 0) && is_early_catalog_probe_w(name)) {
        const auto error = GetLastError();
        activate_if_ready("Unpacked engine reached before Data catalog open (CreateFileW)");
        SetLastError(error);
    }
    return original_create_file_w(name, access, share, security, disposition, flags, temp_file);
}

bool defer_until_unpacked() noexcept {
    const auto initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return false;
    const auto kernel = GetModuleHandleW(L"kernel32.dll");
    if (!kernel)
        return false;
    auto* target_lla = reinterpret_cast<LPVOID>(GetProcAddress(kernel, "LoadLibraryA"));
    auto* target_llexa = reinterpret_cast<LPVOID>(GetProcAddress(kernel, "LoadLibraryExA"));
    auto* target_llw = reinterpret_cast<LPVOID>(GetProcAddress(kernel, "LoadLibraryW"));
    auto* target_cfw = reinterpret_cast<LPVOID>(GetProcAddress(kernel, "CreateFileW"));
    if (!target_lla || !target_llexa || !target_llw || !target_cfw)
        return false;

    if (MH_CreateHook(target_lla, reinterpret_cast<LPVOID>(&load_library_a_hook),
                      reinterpret_cast<LPVOID*>(&original_load_library_a)) != MH_OK ||
        MH_CreateHook(target_llexa, reinterpret_cast<LPVOID>(&load_library_ex_a_hook),
                      reinterpret_cast<LPVOID*>(&original_load_library_ex_a)) != MH_OK ||
        MH_CreateHook(target_llw, reinterpret_cast<LPVOID>(&load_library_w_hook),
                      reinterpret_cast<LPVOID*>(&original_load_library_w)) != MH_OK ||
        MH_CreateHook(target_cfw, reinterpret_cast<LPVOID>(&create_file_w_hook),
                      reinterpret_cast<LPVOID*>(&original_create_file_w)) != MH_OK) {
        MH_RemoveHook(target_lla);
        MH_RemoveHook(target_llexa);
        MH_RemoveHook(target_llw);
        MH_RemoveHook(target_cfw);
        return false;
    }
    if (MH_QueueEnableHook(target_lla) != MH_OK || MH_QueueEnableHook(target_llexa) != MH_OK ||
        MH_QueueEnableHook(target_llw) != MH_OK || MH_QueueEnableHook(target_cfw) != MH_OK ||
        MH_ApplyQueued() != MH_OK) {
        MH_DisableHook(target_lla);
        MH_DisableHook(target_llexa);
        MH_DisableHook(target_llw);
        MH_DisableHook(target_cfw);
        MH_RemoveHook(target_lla);
        MH_RemoveHook(target_llexa);
        MH_RemoveHook(target_llw);
        MH_RemoveHook(target_cfw);
        return false;
    }
    return true;
}
} // namespace

#ifdef BF3_BOOTSTRAP_TEST
bool arm_bootstrap_for_test() {
    return defer_until_unpacked();
}
LONG bootstrap_calls_for_test() {
    return InterlockedCompareExchange(&bootstrap_test_calls, 0, 0);
}
#endif

// Ultimate ASI Loader calls this after LoadLibrary returns (outside DllMain loader lock).
extern "C" void __cdecl InitializeASI() noexcept {
    static LONG started = 0;
    if (InterlockedCompareExchange(&started, 1, 0) != 0)
        return;
    if (!bf3::runtime::initialize_paths(self))
        return;
    bf3::runtime::log_line("InitializeASI entered: BF3GamepadFix 0.25.0 x86 (target build 1776553)");
    auto* image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!bf3::runtime::is_supported_executable(image)) {
        bf3::runtime::log_line("Unsupported process/build; no changes");
        return;
    }
    HMODULE pinned = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(self), &pinned)) {
        bf3::runtime::log_line("Cannot pin ASI module in process; no changes");
        return;
    }
#ifndef BF3_BOOTSTRAP_TEST
    if (!hook_targets_ready(image)) {
        if (defer_until_unpacked()) {
            bf3::runtime::log_line(
                "ASI loaded before unpacking; armed deterministic BuildInfo/catalog startup");
        } else {
            bf3::runtime::log_line("Early loader startup: bootstrap hook setup failed; no changes");
        }
        return;
    }
    activate_if_ready("ASI loaded into already-unpacked executable");
#endif
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        self = module;
    return TRUE;
}
