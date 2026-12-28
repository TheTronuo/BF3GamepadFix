#include "bf3/runtime/config.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hooks.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/runtime/resource_memory.hpp"
#include "bf3/runtime/ui_scaling.hpp"
#include <MinHook.h>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace {
HINSTANCE self = nullptr;
using LoadLibA = HMODULE(WINAPI*)(LPCSTR);
using LoadLibW = HMODULE(WINAPI*)(LPCWSTR);
using CreateFileAFn = HANDLE(WINAPI*)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD,
                                      HANDLE);
using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD,
                                      HANDLE);
using GetAttrAFn = DWORD(WINAPI*)(LPCSTR);
using GetAttrWFn = DWORD(WINAPI*)(LPCWSTR);

struct HookSlot {
    LPVOID target = nullptr;
    LPVOID original = nullptr;
};

HookSlot slot_lla_kb{}, slot_lla_k32{};
HookSlot slot_llw_kb{}, slot_llw_k32{};
HookSlot slot_cfa_kb{}, slot_cfa_k32{};
HookSlot slot_cfw_kb{}, slot_cfw_k32{};
HookSlot slot_gaa_kb{}, slot_gaa_k32{};
HookSlot slot_gaw_kb{}, slot_gaw_k32{};

LONG activated = 0;
LONG active_probe_tid = 0;
LONG is_supported_bf3_process = 0;
LONG cmd_has_webmode = 0;
LONG guard_audit_logged = 0;
BYTE initial_text_bytes[8]{};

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

bool is_early_catalog_probe_a(LPCSTR name) noexcept {
    return contains_ascii_ci(name, "cas.cat") || contains_ascii_ci(name, "layout.toc") ||
           contains_ascii_ci(name, "initfs_win32") || contains_ascii_ci(name, "cas_01.cas");
}

bool is_early_catalog_probe_w(LPCWSTR name) noexcept {
    return contains_wide_ci(name, "cas.cat") || contains_wide_ci(name, "layout.toc") ||
           contains_wide_ci(name, "initfs_win32") || contains_wide_ci(name, "cas_01.cas");
}

#ifndef BF3_BOOTSTRAP_TEST
void format_hex(const BYTE* src, std::size_t count, char* out, std::size_t out_size) noexcept {
    if (!out || !out_size)
        return;
    out[0] = '\0';
    std::size_t pos = 0;
    for (std::size_t i = 0; i < count && pos + 4 < out_size; ++i) {
        const int n = sprintf_s(out + pos, out_size - pos, i ? " %02X" : "%02X", src[i]);
        if (n <= 0)
            break;
        pos += static_cast<std::size_t>(n);
    }
}

void safe_read_hex(const BYTE* addr, std::size_t count, char* out, std::size_t out_size) noexcept {
    BYTE temp[16]{};
    const std::size_t n = count > sizeof(temp) ? sizeof(temp) : count;
    __try {
        std::memcpy(temp, addr, n);
        format_hex(temp, n, out, out_size);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sprintf_s(out, out_size, "<unreadable>");
    }
}

void log_startup_environment(const BYTE* image) noexcept {
    // Privacy-safe process identity: log drive + parent folder + exe basename only (never full user path).
    wchar_t full_path[MAX_PATH]{};
    const DWORD len = GetModuleFileNameW(nullptr, full_path, MAX_PATH);
    const wchar_t* exe_name = L"<unknown>";
    wchar_t parent_name[96]{L"<root>"};
    wchar_t drive[8]{};
    if (len > 0 && len < MAX_PATH) {
        if (len >= 2 && full_path[1] == L':') {
            drive[0] = full_path[0];
            drive[1] = L':';
            drive[2] = 0;
        }
        const wchar_t* last_slash = std::wcsrchr(full_path, L'\\');
        if (last_slash) {
            exe_name = last_slash + 1;
            const wchar_t* p = last_slash;
            while (p > full_path && *(p - 1) != L'\\')
                --p;
            const std::size_t plen = static_cast<std::size_t>(last_slash - p);
            if (plen > 0) {
                wcsncpy_s(parent_name, p, plen < 95 ? plen : 95);
            }
        } else {
            exe_name = full_path;
        }
    }

    // Safe boolean flags from command line (never log raw tokens/auth codes!).
    const wchar_t* cmd = GetCommandLineW();
    const bool has_web = contains_wide_ci(cmd, "-webmode");
    const bool has_sp = contains_wide_ci(cmd, " sp") || contains_wide_ci(cmd, "\"sp\"");
    const bool has_origin = contains_wide_ci(cmd, "-origin");
    const bool has_steama = contains_wide_ci(cmd, "steam");
    if (has_web)
        InterlockedExchange(&cmd_has_webmode, 1);

    char proc_line[256]{};
    sprintf_s(proc_line,
              "DIAG Env: exe=\"%ls\" dir=\"%ls\\%ls\" base=%p flags=[webMode=%d, sp=%d, "
              "originArg=%d, steamArg=%d]",
              exe_name, drive, parent_name, image, has_web ? 1 : 0, has_sp ? 1 : 0,
              has_origin ? 1 : 0, has_steama ? 1 : 0);
    bf3::runtime::log_line(proc_line);

    // OS & Wine/Proton check
    if (const auto ntdll = GetModuleHandleW(L"ntdll.dll")) {
        using RtlGetVersionFn = LONG(NTAPI*)(OSVERSIONINFOW*);
        using WineVerFn = const char*(__cdecl*)();
        OSVERSIONINFOW osvi{};
        osvi.dwOSVersionInfoSize = sizeof(osvi);
        if (const auto rtl_ver =
                reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion"))) {
            rtl_ver(&osvi);
        }
        const auto wine_fn =
            reinterpret_cast<WineVerFn>(GetProcAddress(ntdll, "wine_get_version"));
        const char* wine_ver = wine_fn ? wine_fn() : nullptr;
        char os_line[160]{};
        sprintf_s(os_line, "DIAG OS: Windows %lu.%lu build %lu (Wine/Proton=%s)",
                  osvi.dwMajorVersion, osvi.dwMinorVersion, osvi.dwBuildNumber,
                  wine_ver ? wine_ver : "no");
        bf3::runtime::log_line(os_line);
    }

    // Host PE header inspection
    __try {
        if (image) {
            const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
            if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew <= 4096) {
                const auto* nt =
                    reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos->e_lfanew);
                char pe_line[224]{};
                sprintf_s(pe_line,
                          "DIAG PE: sig=0x%lX magic=0x%X machine=0x%X sections=%u "
                          "timestamp=0x%08lX imageBase=0x%08lX sizeOfImage=%lu (0x%lX) "
                          "entryRVA=0x%08lX dllChars=0x%04X",
                          nt->Signature, nt->OptionalHeader.Magic, nt->FileHeader.Machine,
                          nt->FileHeader.NumberOfSections, nt->FileHeader.TimeDateStamp,
                          nt->OptionalHeader.ImageBase, nt->OptionalHeader.SizeOfImage,
                          nt->OptionalHeader.SizeOfImage, nt->OptionalHeader.AddressOfEntryPoint,
                          nt->OptionalHeader.DllCharacteristics);
                bf3::runtime::log_line(pe_line);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        bf3::runtime::log_line("DIAG PE: exception reading host PE header");
    }

    if (image) {
        MEMORY_BASIC_INFORMATION mbi{};
        VirtualQuery(image + 0x1000, &mbi, sizeof(mbi));
        char hex_1000[48]{}, hex_vp[48]{};
        safe_read_hex(image + 0x1000, 8, hex_1000, sizeof(hex_1000));
        safe_read_hex(image + bf3::runtime::address::viewport_on_resize, 8, hex_vp,
                      sizeof(hex_vp));
        __try {
            std::memcpy(initial_text_bytes, image + 0x1000, sizeof(initial_text_bytes));
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        char sec_line[224]{};
        sprintf_s(sec_line,
                  "DIAG .text@init: state=0x%lX protect=0x%lX rva1000=[%s] viewport=[%s]",
                  mbi.State, mbi.Protect, hex_1000, hex_vp);
        bf3::runtime::log_line(sec_line);
    }

    // Check loaded overlay / input / proxy DLLs
    char mods[384]{};
    std::size_t mpos = 0;
    const wchar_t* interesting[] = {L"IGO32.dll",
                                    L"GameOverlayRenderer.dll",
                                    L"RTSSHooks.dll",
                                    L"dinput8.dll",
                                    L"dxgi.dll",
                                    L"xinput1_4.dll",
                                    L"xinput9_1_0.dll",
                                    L"xinput1_3.dll",
                                    L"Engine.BuildInfo_Win32_Retail_dll.dll"};
    for (const wchar_t* m : interesting) {
        if (const auto h = GetModuleHandleW(m)) {
            const int n = sprintf_s(mods + mpos, sizeof(mods) - mpos, "%s%ls@%p",
                                    mpos ? ", " : "", m, h);
            if (n > 0)
                mpos += static_cast<std::size_t>(n);
        }
    }
    char mod_line[448]{};
    sprintf_s(mod_line, "DIAG Modules@init: %s", mpos ? mods : "<none of overlay/xinput loaded yet>");
    bf3::runtime::log_line(mod_line);

    // Log BF3Controller.ini state
    const DWORD ini_attr = GetFileAttributesW(bf3::runtime::config_path());
    const auto p_cfg = bf3::runtime::read_prompt_config(bf3::runtime::config_path());
    const auto u_cfg = bf3::runtime::read_ui_scaling_config(bf3::runtime::config_path());
    char ini_line[192]{};
    sprintf_s(ini_line,
              "DIAG Config: iniExists=%d PromptStyle=%s (valid=%d) UIScalingFix=%d (valid=%d)",
              (ini_attr != INVALID_FILE_ATTRIBUTES) ? 1 : 0,
              p_cfg.style == bf3::runtime::PromptStyle::PS3 ? "PS3" : "Xbox360",
              p_cfg.valid ? 1 : 0, u_cfg.enabled ? 1 : 0, u_cfg.valid ? 1 : 0);
    bf3::runtime::log_line(ini_line);
}

void log_detailed_guard_audit(const BYTE* image) noexcept {
    if (InterlockedExchange(&guard_audit_logged, 1) != 0)
        return;
    using namespace bf3::runtime;
    const bool win32 = is_win32_ui(image, address::image_size);
    const DWORD sha_rva = find_sha_final(image, address::image_size);
    const auto cas = find_cas_read_site(image, address::image_size);
    const bool prompt_ok = has_expected_prompt_target(image, address::image_size);
    const bool hud_ok = hud_layout_matches(image, address::image_size);
    const bool all_hooks_ok = has_expected_hook_targets(image, address::image_size);

    char summary[256]{};
    sprintf_s(summary,
              "DIAG GuardAudit: win32_ui=%d sha_rva=0x%06lX cas=[0x%06lX,0x%06lX] "
              "prompt_ctor=%d hud_layout=%d hook_targets=%d",
              win32 ? 1 : 0, sha_rva, cas.entry, cas.call, prompt_ok ? 1 : 0, hud_ok ? 1 : 0,
              all_hooks_ok ? 1 : 0);
    log_line(summary);

    if (!all_hooks_ok || !prompt_ok) {
        char h_bt[64]{}, h_bt4d[64]{}, h_bt130[64]{}, h_sc[64]{}, h_si[64]{}, h_gfx[64]{};
        safe_read_hex(image + address::binding_text, 12, h_bt, sizeof(h_bt));
        safe_read_hex(image + address::binding_text + 0x4d, 16, h_bt4d, sizeof(h_bt4d));
        safe_read_hex(image + address::binding_text + 0x130, 10, h_bt130, sizeof(h_bt130));
        safe_read_hex(image + address::string_ctor, 8, h_sc, sizeof(h_sc));
        safe_read_hex(image + address::string_impl, 10, h_si, sizeof(h_si));
        safe_read_hex(image + address::memory_file_ctor, 14, h_gfx, sizeof(h_gfx));
        char d1[256]{}, d2[256]{};
        sprintf_s(d1, "DIAG Bytes1: binding_text=[%s] +4D=[%s] +130=[%s]", h_bt, h_bt4d, h_bt130);
        sprintf_s(d2, "DIAG Bytes2: str_ctor=[%s] str_impl=[%s] gfx_ctor=[%s]", h_sc, h_si, h_gfx);
        log_line(d1);
        log_line(d2);
    }
}

bool hook_targets_ready(BYTE* image) noexcept {
    __try {
        return bf3::runtime::has_expected_hook_targets(image, bf3::runtime::address::image_size);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool looks_unpacked(const BYTE* image) noexcept {
    __try {
        constexpr BYTE vp_prologue[] = {0x83, 0xec, 0x48, 0x53};
        if (!std::memcmp(image + bf3::runtime::address::viewport_on_resize, vp_prologue, 4))
            return true;
        return std::memcmp(image + 0x1000, initial_text_bytes, sizeof(initial_text_bytes)) != 0;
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
    if (!hook_targets_ready(image)) {
        if (looks_unpacked(image))
            log_detailed_guard_audit(image);
        return;
    }
    if (InterlockedCompareExchange(&activated, 1, 0) != 0)
        return;
    bf3::runtime::log_line(trigger);
    log_detailed_guard_audit(image);
    if (!bf3::runtime::prepare_resource_overlays(self))
        return;
    if (!bf3::runtime::initialize_runtime()) {
        bf3::runtime::remove_resource_overlays();
        bf3::runtime::log_line("Controller startup failed; memory resource overlay rolled back");
    }
#endif
}

template <typename Fn>
HMODULE forward_load_lib_a(Fn orig, LPCSTR name, const char* label) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    const auto result = orig(name);
    if (outer) {
        if (!InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_a(name)) {
            const auto error = GetLastError();
            activate_if_ready(label);
            SetLastError(error);
        }
        InterlockedExchange(&active_probe_tid, 0);
    }
    return result;
}

template <typename Fn>
HMODULE forward_load_lib_w(Fn orig, LPCWSTR name, const char* label) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    const auto result = orig(name);
    if (outer) {
        if (!InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_w(name)) {
            const auto error = GetLastError();
            activate_if_ready(label);
            SetLastError(error);
        }
        InterlockedExchange(&active_probe_tid, 0);
    }
    return result;
}

HMODULE WINAPI lla_kb_hook(LPCSTR name) {
    return forward_load_lib_a(reinterpret_cast<LoadLibA>(slot_lla_kb.original), name,
                              "Unpacked engine reached at BuildInfo probe (KernelBase!LoadLibraryA)");
}
HMODULE WINAPI lla_k32_hook(LPCSTR name) {
    return forward_load_lib_a(reinterpret_cast<LoadLibA>(slot_lla_k32.original), name,
                              "Unpacked engine reached at BuildInfo probe (kernel32!LoadLibraryA)");
}
HMODULE WINAPI llw_kb_hook(LPCWSTR name) {
    return forward_load_lib_w(reinterpret_cast<LoadLibW>(slot_llw_kb.original), name,
                              "Unpacked engine reached at BuildInfo probe (KernelBase!LoadLibraryW)");
}
HMODULE WINAPI llw_k32_hook(LPCWSTR name) {
    return forward_load_lib_w(reinterpret_cast<LoadLibW>(slot_llw_k32.original), name,
                              "Unpacked engine reached at BuildInfo probe (kernel32!LoadLibraryW)");
}

DWORD WINAPI gaa_kb_hook(LPCSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_a(name)) {
        const auto error = GetLastError();
        activate_if_ready(
            "Unpacked engine reached at BuildInfo attr probe (KernelBase!GetFileAttributesA)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<GetAttrAFn>(slot_gaa_kb.original)(name);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}
DWORD WINAPI gaa_k32_hook(LPCSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_a(name)) {
        const auto error = GetLastError();
        activate_if_ready(
            "Unpacked engine reached at BuildInfo attr probe (kernel32!GetFileAttributesA)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<GetAttrAFn>(slot_gaa_k32.original)(name);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}

DWORD WINAPI gaw_kb_hook(LPCWSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_w(name)) {
        const auto error = GetLastError();
        activate_if_ready(
            "Unpacked engine reached at BuildInfo attr probe (KernelBase!GetFileAttributesW)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<GetAttrWFn>(slot_gaw_kb.original)(name);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}
DWORD WINAPI gaw_k32_hook(LPCWSTR name) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_build_info_probe_w(name)) {
        const auto error = GetLastError();
        activate_if_ready(
            "Unpacked engine reached at BuildInfo attr probe (kernel32!GetFileAttributesW)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<GetAttrWFn>(slot_gaw_k32.original)(name);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}

HANDLE WINAPI cfa_kb_hook(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sec,
                          DWORD disp, DWORD flags, HANDLE tmp) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_early_catalog_probe_a(name)) {
        const auto error = GetLastError();
        activate_if_ready("Unpacked engine reached before Data open (KernelBase!CreateFileA)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<CreateFileAFn>(slot_cfa_kb.original)(
        name, access, share, sec, disp, flags, tmp);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}
HANDLE WINAPI cfa_k32_hook(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sec,
                           DWORD disp, DWORD flags, HANDLE tmp) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_early_catalog_probe_a(name)) {
        const auto error = GetLastError();
        activate_if_ready("Unpacked engine reached before Data open (kernel32!CreateFileA)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<CreateFileAFn>(slot_cfa_k32.original)(
        name, access, share, sec, disp, flags, tmp);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}

HANDLE WINAPI cfw_kb_hook(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sec,
                          DWORD disp, DWORD flags, HANDLE tmp) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_early_catalog_probe_w(name)) {
        const auto error = GetLastError();
        activate_if_ready("Unpacked engine reached before Data open (KernelBase!CreateFileW)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<CreateFileWFn>(slot_cfw_kb.original)(
        name, access, share, sec, disp, flags, tmp);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}
HANDLE WINAPI cfw_k32_hook(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sec,
                           DWORD disp, DWORD flags, HANDLE tmp) {
    const auto tid = static_cast<LONG>(GetCurrentThreadId());
    const bool outer = InterlockedCompareExchange(&active_probe_tid, tid, 0) == 0;
    if (outer && !InterlockedCompareExchange(&activated, 0, 0) && is_early_catalog_probe_w(name)) {
        const auto error = GetLastError();
        activate_if_ready("Unpacked engine reached before Data open (kernel32!CreateFileW)");
        SetLastError(error);
    }
    const auto result = reinterpret_cast<CreateFileWFn>(slot_cfw_k32.original)(
        name, access, share, sec, disp, flags, tmp);
    if (outer)
        InterlockedExchange(&active_probe_tid, 0);
    return result;
}

bool try_arm_one(HMODULE mod, const char* func, LPVOID detour, HookSlot& slot,
                 LPVOID avoid_dup = nullptr) noexcept {
    if (!mod)
        return false;
    auto* target = reinterpret_cast<LPVOID>(GetProcAddress(mod, func));
    if (!target || target == avoid_dup)
        return false;
    if (MH_CreateHook(target, detour, &slot.original) != MH_OK)
        return false;
    if (MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        slot.original = nullptr;
        return false;
    }
    slot.target = target;
    return true;
}

bool defer_until_unpacked() noexcept {
    const auto initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return false;
    const auto kb = GetModuleHandleW(L"kernelbase.dll");
    const auto k32 = GetModuleHandleW(L"kernel32.dll");

#ifndef BF3_BOOTSTRAP_TEST
    if (k32 || kb) {
        char h_k32[48]{}, h_kb[48]{};
        if (k32) {
            if (const auto* p = reinterpret_cast<const BYTE*>(GetProcAddress(k32, "CreateFileW")))
                safe_read_hex(p, 8, h_k32, sizeof(h_k32));
        }
        if (kb) {
            if (const auto* p = reinterpret_cast<const BYTE*>(GetProcAddress(kb, "CreateFileW")))
                safe_read_hex(p, 8, h_kb, sizeof(h_kb));
        }
        char msg[192]{};
        sprintf_s(msg, "DIAG Prologues: kernel32!CreateFileW=[%s] KernelBase!CreateFileW=[%s]",
                  h_k32, h_kb);
        bf3::runtime::log_line(msg);
    }
#endif

    unsigned armed = 0;
    if (try_arm_one(kb, "CreateFileW", reinterpret_cast<LPVOID>(&cfw_kb_hook), slot_cfw_kb))
        ++armed;
    if (try_arm_one(k32, "CreateFileW", reinterpret_cast<LPVOID>(&cfw_k32_hook), slot_cfw_k32,
                    slot_cfw_kb.target))
        ++armed;
    if (try_arm_one(kb, "CreateFileA", reinterpret_cast<LPVOID>(&cfa_kb_hook), slot_cfa_kb))
        ++armed;
    if (try_arm_one(k32, "CreateFileA", reinterpret_cast<LPVOID>(&cfa_k32_hook), slot_cfa_k32,
                    slot_cfa_kb.target))
        ++armed;
    if (try_arm_one(kb, "GetFileAttributesA", reinterpret_cast<LPVOID>(&gaa_kb_hook), slot_gaa_kb))
        ++armed;
    if (try_arm_one(k32, "GetFileAttributesA", reinterpret_cast<LPVOID>(&gaa_k32_hook),
                    slot_gaa_k32, slot_gaa_kb.target))
        ++armed;
    if (try_arm_one(kb, "GetFileAttributesW", reinterpret_cast<LPVOID>(&gaw_kb_hook), slot_gaw_kb))
        ++armed;
    if (try_arm_one(k32, "GetFileAttributesW", reinterpret_cast<LPVOID>(&gaw_k32_hook),
                    slot_gaw_k32, slot_gaw_kb.target))
        ++armed;
    if (try_arm_one(kb, "LoadLibraryA", reinterpret_cast<LPVOID>(&lla_kb_hook), slot_lla_kb))
        ++armed;
    if (try_arm_one(k32, "LoadLibraryA", reinterpret_cast<LPVOID>(&lla_k32_hook), slot_lla_k32,
                    slot_lla_kb.target))
        ++armed;
    if (try_arm_one(kb, "LoadLibraryW", reinterpret_cast<LPVOID>(&llw_kb_hook), slot_llw_kb))
        ++armed;
    if (try_arm_one(k32, "LoadLibraryW", reinterpret_cast<LPVOID>(&llw_k32_hook), slot_llw_k32,
                    slot_llw_kb.target))
        ++armed;

#ifndef BF3_BOOTSTRAP_TEST
    char info[160]{};
    sprintf_s(info,
              "DIAG Bootstrap: armed %u API hooks (KB.CFW=%d, K32.CFW=%d, KB.CFA=%d, KB.GAA=%d)",
              armed, slot_cfw_kb.target ? 1 : 0, slot_cfw_k32.target ? 1 : 0,
              slot_cfa_kb.target ? 1 : 0, slot_gaa_kb.target ? 1 : 0);
    bf3::runtime::log_line(info);
#endif
    return armed > 0;
}

#ifndef BF3_BOOTSTRAP_TEST
DWORD WINAPI unpack_watcher_thread(void* arg) noexcept {
    auto* image = static_cast<BYTE*>(arg);
    const auto t0 = GetTickCount64();
    ULONGLONG last_heartbeat = t0;
    bool logged_unpack_change = false;

    while (GetTickCount64() - t0 < 120000ULL) {
        if (InterlockedCompareExchange(&activated, 0, 0) != 0) {
            bf3::runtime::log_line("DIAG Watcher: synchronous hook already activated runtime; watcher exiting");
            return 0;
        }
        if (hook_targets_ready(image)) {
            activate_if_ready("Unpacked engine reached via background memory-watcher fallback");
            return 0;
        }
        if (!logged_unpack_change && looks_unpacked(image)) {
            logged_unpack_change = true;
            bf3::runtime::log_line("DIAG Watcher: .text changed from initial stub bytes, running guard audit");
            log_detailed_guard_audit(image);
        }
        const auto now = GetTickCount64();
        if (now - last_heartbeat >= 5000ULL) {
            last_heartbeat = now;
            MEMORY_BASIC_INFORMATION mbi{};
            VirtualQuery(image + 0x1000, &mbi, sizeof(mbi));
            char hex_1000[48]{}, hex_vp[48]{};
            safe_read_hex(image + 0x1000, 8, hex_1000, sizeof(hex_1000));
            safe_read_hex(image + bf3::runtime::address::viewport_on_resize, 8, hex_vp,
                          sizeof(hex_vp));
            char hb[224]{};
            sprintf_s(hb,
                      "DIAG Watcher heartbeat: still waiting for unpack (prot=0x%lX, rva1000=[%s], "
                      "viewport=[%s])",
                      mbi.Protect, hex_1000, hex_vp);
            bf3::runtime::log_line(hb);
        }
        Sleep(5);
    }
    bf3::runtime::log_line("DIAG Watcher: 120s timeout expired without matching unpacked .text");
    log_detailed_guard_audit(image);
    return 1;
}
#endif
} // namespace

#ifdef BF3_BOOTSTRAP_TEST
bool arm_bootstrap_for_test() {
    return defer_until_unpacked();
}
LONG bootstrap_calls_for_test() {
    return InterlockedCompareExchange(&bootstrap_test_calls, 0, 0);
}
#endif

extern "C" void __cdecl InitializeASI() noexcept {
    static LONG started = 0;
    if (InterlockedCompareExchange(&started, 1, 0) != 0)
        return;
    if (!bf3::runtime::initialize_paths(self))
        return;
    bf3::runtime::log_line(
        "InitializeASI entered: BF3GamepadFix 0.25.1-diag x86 (target build 1776553)");
    auto* image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
#ifndef BF3_BOOTSTRAP_TEST
    log_startup_environment(image);
#endif
    if (!bf3::runtime::is_supported_executable(image)) {
        bf3::runtime::log_line("Unsupported process/build; no changes");
        return;
    }
    InterlockedExchange(&is_supported_bf3_process, 1);
    HMODULE pinned = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(self), &pinned)) {
        bf3::runtime::log_line("Cannot pin ASI module in process; no changes");
        return;
    }
#ifndef BF3_BOOTSTRAP_TEST
    if (!hook_targets_ready(image)) {
        const bool hooks_ok = defer_until_unpacked();
        const HANDLE watcher =
            CreateThread(nullptr, 0, &unpack_watcher_thread, image, 0, nullptr);
        if (watcher)
            CloseHandle(watcher);
        if (hooks_ok || watcher) {
            bf3::runtime::log_line(
                "ASI loaded before unpacking; armed KernelBase/kernel32 hooks + background watcher");
        } else {
            bf3::runtime::log_line("Early loader startup: both API hooks and watcher failed");
        }
        return;
    }
    activate_if_ready("ASI loaded into already-unpacked executable");
#endif
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        self = module;
    } else if (reason == DLL_PROCESS_DETACH) {
        if (InterlockedCompareExchange(&is_supported_bf3_process, 0, 0) != 0) {
            const LONG was_active = InterlockedCompareExchange(&activated, 0, 0);
            const LONG was_web = InterlockedCompareExchange(&cmd_has_webmode, 0, 0);
            // Lock-free append on process exit to avoid loader-lock/termination deadlocks.
            wchar_t path[MAX_PATH]{};
            const DWORD len = GetModuleFileNameW(module, path, MAX_PATH);
            if (len > 0 && len < MAX_PATH) {
                if (wchar_t* sep = std::wcsrchr(path, L'\\')) {
                    sep[1] = 0;
                    wcscat_s(path, L"BF3GamepadFix.log");
                    const HANDLE f =
                        CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                    if (f != INVALID_HANDLE_VALUE) {
                        char msg[256]{};
                        const int n = sprintf_s(
                            msg,
                            "[pid=%lu EXIT] bf3.exe detaching (activated=%ld, webMode=%ld)%s\r\n",
                            GetCurrentProcessId(), was_active, was_web,
                            was_active
                                ? ""
                                : " -- NOTE: exited BEFORE .text unpacked (launcher stub or "
                                  "check if Battlelog runs campaign from another folder)");
                        if (n > 0) {
                            DWORD written = 0;
                            WriteFile(f, msg, static_cast<DWORD>(n), &written, nullptr);
                        }
                        CloseHandle(f);
                    }
                }
            }
        }
    }
    return TRUE;
}
