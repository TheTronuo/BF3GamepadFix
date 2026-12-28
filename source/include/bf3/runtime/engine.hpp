#pragma once

#include <windows.h>

namespace bf3::runtime {
namespace address {
inline constexpr DWORD image_base = 0x00400000;
inline constexpr DWORD image_size = 34119680;
inline constexpr DWORD timestamp = 0x6b073cb0;
inline constexpr DWORD code_begin = 0x00001000;
inline constexpr DWORD code_end = 0x01c5e000;
inline constexpr DWORD rdata_va_begin = 0x0205e000;
inline constexpr DWORD rdata_va_end = 0x022b1800;

inline constexpr DWORD binding_text = 0x005ea690;
inline constexpr DWORD string_ctor = 0x000021f3;
inline constexpr DWORD string_impl = 0x000096f0;
inline constexpr DWORD pad_type_first = 0x01fd8408;
inline constexpr DWORD pad_type_last = 0x01fd840a;
inline constexpr DWORD pad_descriptor = 0x01fd7034;
inline constexpr DWORD pad_type_name = 0x01ca3e50;
inline constexpr DWORD xenon_string = 0x01c70f84;
inline constexpr DWORD win32_string = 0x01c70f8c;
inline constexpr DWORD zero_double_va = 0x02070f58;

inline constexpr DWORD memory_file_ctor = 0x01410120;
inline constexpr DWORD viewport_on_resize = 0x0140eca0;
inline constexpr DWORD dx_renderer_slot = 0x01f57854;
inline constexpr DWORD nametag_scale_site = 0x00630610;
inline constexpr DWORD commorose_scale_site = 0x00f9849f;
inline constexpr DWORD cas_read_import = 0x01fbd654;
} // namespace address

struct CasReadSite {
    DWORD entry = 0;
    DWORD call = 0;
};

bool is_supported_header(const BYTE* base) noexcept;
bool is_supported_executable(const BYTE* base) noexcept;
bool is_win32_ui(const BYTE* base, DWORD size) noexcept;
DWORD find_sha_final(const BYTE* base, DWORD size) noexcept;
CasReadSite find_cas_read_site(const BYTE* base, DWORD size) noexcept;
bool has_expected_hook_targets(const BYTE* base, DWORD size) noexcept;
} // namespace bf3::runtime
