#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/prompt_hook.hpp"
#include <algorithm>
#include <cstring>

namespace bf3::runtime {
bool has_expected_prompt_target(const BYTE* image, DWORD size) noexcept {
    // Native GFx memory-file constructor: this, name, borrowed data, byte count;
    // returns this and pops three arguments (ret 0Ch).
    constexpr BYTE prefix[] = {0x56, 0x8b, 0xf1, 0x57, 0x8b, 0x7c, 0x24, 0x0c, 0xc7, 0x06};
    constexpr BYTE body[] = {0x8b, 0x44, 0x24, 0x10, 0x8b, 0x4c, 0x24,
                             0x14, 0x89, 0x46, 0x0c, 0x89, 0x4e, 0x10};
    constexpr BYTE tail[] = {0x5f, 0x8b, 0xc6, 0x5e, 0xc2, 0x0c, 0x00};
    if (!image || size != address::image_size ||
        address::memory_file_ctor > size - 0x51) {
        return false;
    }
    const auto* ctor = image + address::memory_file_ctor;
    DWORD vtable = 0;
    std::memcpy(&vtable, ctor + 10, sizeof(vtable));
    return vtable >= address::rdata_va_begin && vtable < address::rdata_va_end &&
           (vtable % 4) == 0 &&
           !std::memcmp(ctor, prefix, sizeof(prefix)) &&
           !std::memcmp(ctor + 0x24, body, sizeof(body)) &&
           !std::memcmp(ctor + 0x4a, tail, sizeof(tail));
}

bool is_supported_header(const BYTE* base) noexcept {
    if (!base)
        return false;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 4096)
        return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE &&
           nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC &&
           nt->OptionalHeader.ImageBase == address::image_base &&
           nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
           nt->FileHeader.TimeDateStamp == address::timestamp &&
           nt->OptionalHeader.SizeOfImage == address::image_size;
}

bool is_supported_executable(const BYTE* base) noexcept {
    return base == reinterpret_cast<const BYTE*>(static_cast<std::uintptr_t>(address::image_base)) &&
           is_supported_header(base);
}

bool is_win32_ui(const BYTE* base, DWORD size) noexcept {
    constexpr BYTE win32_va[] = {0x8c, 0x0f, 0x07, 0x02}; // 0x00400000 + address::win32_string
    if (!base || size < address::win32_string + 6 ||
        std::memcmp(base + address::win32_string, "win32", 6) != 0 ||
        std::memcmp(base + address::xenon_string, "xenon", 6) != 0) {
        return false;
    }
    const DWORD limit = (std::min)(size, address::code_end);
    for (DWORD rva = address::code_begin; rva + sizeof(win32_va) <= limit; ++rva) {
        if (base[rva] == win32_va[0] &&
            std::memcmp(base + rva, win32_va, sizeof(win32_va)) == 0) {
            return true;
        }
    }
    return false;
}

DWORD find_sha_final(const BYTE* base, DWORD size) noexcept {
    constexpr BYTE sha_prefix[] = {0x53, 0x56, 0x57, 0x8b, 0x7c, 0x24, 0x14, 0x8b, 0x5f,
                                   0x5c, 0x8d, 0x77, 0x1c, 0xc6, 0x04, 0x33, 0x80};
    if (!base || size != address::image_size)
        return 0;
    const DWORD limit = (std::min)(size, address::code_end);
    DWORD found = 0;
    for (DWORD rva = address::code_begin; rva + sizeof(sha_prefix) <= limit; ++rva) {
        if (base[rva] == sha_prefix[0] &&
            std::memcmp(base + rva, sha_prefix, sizeof(sha_prefix)) == 0) {
            if (found != 0)
                return 0;
            found = rva;
        }
    }
    return found;
}

CasReadSite find_cas_read_site(const BYTE* base, DWORD size) noexcept {
    constexpr BYTE entry[] = {0x8b, 0x54, 0x24, 0x08, 0x83, 0xec, 0x18,
                              0x8b, 0xc2, 0x0b, 0x44, 0x24, 0x24};
    if (!base || size != address::image_size)
        return {};
    BYTE call[6] = {0xff, 0x15, 0, 0, 0, 0};
    const auto slot_va =
        static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(base) + address::cas_read_import);
    std::memcpy(call + 2, &slot_va, sizeof(slot_va));

    const DWORD limit = (std::min)(size, address::code_end);
    CasReadSite found{};
    for (DWORD rva = address::code_begin; rva + 0x160 <= limit; ++rva) {
        if (base[rva] != entry[0] || std::memcmp(base + rva, entry, sizeof(entry)) != 0)
            continue;
        DWORD matched_call = 0;
        for (DWORD off = 0x20; off <= 0x15a; ++off) {
            if (base[rva + off] == 0xff &&
                std::memcmp(base + rva + off, call, sizeof(call)) == 0) {
                if (matched_call != 0)
                    return {};
                matched_call = rva + off;
            }
        }
        if (!matched_call)
            continue;
        if (found.entry != 0)
            return {};
        found = {rva, matched_call};
    }
    return found;
}

bool has_expected_hook_targets(const BYTE* base, DWORD size) noexcept {
    constexpr BYTE text_prefix[] = {0x8b, 0x4c, 0x24, 0x08, 0x83, 0xec,
                                    0x14, 0x33, 0xc0, 0x56, 0x3b, 0xc8};
    constexpr BYTE pad_range[] = {0x0f, 0xb7, 0x0d, 0x08, 0x84, 0x3d, 0x02, 0x0f, 0xb7,
                                  0x40, 0x14, 0x0f, 0xb7, 0x15, 0x0a, 0x84, 0x3d, 0x02};
    constexpr BYTE string_call[] = {0xe8, 0x2e, 0x7a, 0xa1, 0xff, 0x5f, 0x5d, 0x5b, 0x8b, 0xc6};
    constexpr BYTE ctor_prefix[] = {0xe9, 0xf8, 0x74, 0x00, 0x00};
    constexpr BYTE string_body[] = {0x53, 0x8b, 0x5c, 0x24, 0x0c, 0x55, 0x8b, 0x6c, 0x24, 0x0c};
    if (size != address::image_size || !is_win32_ui(base, size) || !find_sha_final(base, size))
        return false;
    DWORD descriptor_name_va = 0;
    std::memcpy(&descriptor_name_va, base + address::pad_descriptor, sizeof(descriptor_name_va));
    const auto* label = base + address::binding_text;
    return descriptor_name_va == address::image_base + address::pad_type_name &&
           !std::memcmp(label, text_prefix, sizeof(text_prefix)) &&
           !std::memcmp(label + 0x4d, pad_range, sizeof(pad_range)) &&
           !std::memcmp(label + 0x130, string_call, sizeof(string_call)) &&
           !std::memcmp(base + address::string_ctor, ctor_prefix, sizeof(ctor_prefix)) &&
           !std::memcmp(base + address::string_impl, string_body, sizeof(string_body)) &&
           !std::memcmp(base + address::pad_type_name, "PadInputActionData", 19);
}
} // namespace bf3::runtime
