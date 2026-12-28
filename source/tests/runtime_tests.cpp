#include "bf3/runtime/config.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hash_rules.hpp"
#include "bf3/runtime/input_frames.hpp"
#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/runtime/ui_scaling.hpp"
#include <MinHook.h>
#include <array>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace runtime = bf3::runtime;
namespace {
void expect(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::array<BYTE, 24> pad_type{}, keyboard_type{};
BYTE* __fastcall pad_get_type(BYTE*, void*) {
    return pad_type.data();
}
BYTE* __fastcall keyboard_get_type(BYTE*, void*) {
    return keyboard_type.data();
}

struct VirtualFreeDeleter {
    void operator()(BYTE* pointer) const { VirtualFree(pointer, 0, MEM_RELEASE); }
};
using Image = std::unique_ptr<BYTE, VirtualFreeDeleter>;
} // namespace

int main() {
    try {
        for (const auto* value : {L"1", L" 1\t"}) {
            const auto ui = runtime::parse_ui_scaling_fix(value);
            expect(ui.valid && ui.enabled, "UI scaling enabled parsing");
        }
        for (const auto* value : {L"0", L"\t0 "}) {
            const auto ui = runtime::parse_ui_scaling_fix(value);
            expect(ui.valid && !ui.enabled, "UI scaling disabled parsing");
        }
        for (const auto* value : {L"", L"2", L"-1", L"true", L"1garbage"}) {
            const auto ui = runtime::parse_ui_scaling_fix(value);
            expect(!ui.valid && ui.enabled, "Invalid UI setting must default to 1");
        }
        for (const auto* value : {L"Xbox360", L"xbox360", L"  XBOX360\t"}) {
            const auto config = runtime::parse_prompt_style(value);
            expect(config.valid && config.style == runtime::PromptStyle::Xbox360,
                   "Xbox config parsing");
        }
        for (const auto* value : {L"PS3", L"ps3", L"\tPs3 "}) {
            const auto config = runtime::parse_prompt_style(value);
            expect(config.valid && config.style == runtime::PromptStyle::PS3, "PS3 config parsing");
        }
        for (const auto* value : {L"", L"PS4", L"PS3garbage", L"Xbox"}) {
            const auto config = runtime::parse_prompt_style(value);
            expect(!config.valid && config.style == runtime::PromptStyle::Xbox360,
                   "Invalid config must default to Xbox");
        }

        *reinterpret_cast<WORD*>(pad_type.data() + 20) = 100;
        *reinterpret_cast<WORD*>(keyboard_type.data() + 20) = 99;
        void* pad_vtable[] = {reinterpret_cast<void*>(&pad_get_type)};
        void* keyboard_vtable[] = {reinterpret_cast<void*>(&keyboard_get_type)};
        alignas(4) BYTE tank[36]{}, soldier[36]{}, keyboard[36]{}, axis[36]{};
        *reinterpret_cast<void**>(tank) = pad_vtable;
        *reinterpret_cast<void**>(soldier) = pad_vtable;
        *reinterpret_cast<void**>(keyboard) = keyboard_vtable;
        *reinterpret_cast<void**>(axis) = pad_vtable;
        *reinterpret_cast<DWORD*>(tank + 20) = 15;
        *reinterpret_cast<DWORD*>(soldier + 20) = 6;
        *reinterpret_cast<DWORD*>(keyboard + 20) = 7;
        *reinterpret_cast<DWORD*>(axis + 20) = 60;
        *reinterpret_cast<DWORD*>(axis + 12) = 6;
        runtime::InputBindingPair pairs[] = {{keyboard, 0}, {tank, 0}};
        runtime::InputBindingVector bindings{pairs, pairs + 2, 0, 0};
        expect(!std::strcmp(runtime::choose_native_pad_frame(&bindings, 100, 100), "IDB_Rtrigger"),
               "Tank native frame");
        pairs[1].action = soldier;
        expect(!std::strcmp(runtime::choose_native_pad_frame(&bindings, 100, 100), "IDB_Rleft"),
               "Soldier native frame");
        pairs[1].action = axis;
        expect(!std::strcmp(runtime::choose_native_pad_frame(&bindings, 100, 100), "IDA_Axis1X"),
               "Stick native frame");

        Image image(static_cast<BYTE*>(VirtualAlloc(
            nullptr, runtime::address::image_size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)));
        expect(bool(image), "VirtualAlloc failed");

        // PE header guard for 1776553
        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(image.get());
        dos->e_magic = IMAGE_DOS_SIGNATURE;
        dos->e_lfanew = 0x80;
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(image.get() + 0x80);
        nt->Signature = IMAGE_NT_SIGNATURE;
        nt->FileHeader.Machine = IMAGE_FILE_MACHINE_I386;
        nt->FileHeader.TimeDateStamp = runtime::address::timestamp;
        nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR32_MAGIC;
        nt->OptionalHeader.ImageBase = runtime::address::image_base;
        nt->OptionalHeader.SizeOfImage = runtime::address::image_size;
        expect(runtime::is_supported_header(image.get()), "1776553 PE header guard failed");
        nt->FileHeader.TimeDateStamp ^= 1;
        expect(!runtime::is_supported_header(image.get()), "Wrong timestamp accepted");
        nt->FileHeader.TimeDateStamp ^= 1;

        // GFx memory-file constructor guard
        constexpr BYTE ctor_prefix[] = {0x56, 0x8b, 0xf1, 0x57, 0x8b, 0x7c, 0x24,
                                        0x0c, 0xc7, 0x06, 0x00, 0xe0, 0x05, 0x02};
        constexpr BYTE ctor_body[] = {0x8b, 0x44, 0x24, 0x10, 0x8b, 0x4c, 0x24,
                                      0x14, 0x89, 0x46, 0x0c, 0x89, 0x4e, 0x10};
        constexpr BYTE ctor_tail[] = {0x5f, 0x8b, 0xc6, 0x5e, 0xc2, 0x0c, 0x00};
        std::memcpy(image.get() + runtime::address::memory_file_ctor, ctor_prefix,
                    sizeof(ctor_prefix));
        std::memcpy(image.get() + runtime::address::memory_file_ctor + 0x24, ctor_body,
                    sizeof(ctor_body));
        std::memcpy(image.get() + runtime::address::memory_file_ctor + 0x4a, ctor_tail,
                    sizeof(ctor_tail));
        expect(runtime::has_expected_prompt_target(image.get(), runtime::address::image_size),
               "Native GFx constructor guard");

        // Win32 UI platform guard
        constexpr BYTE push_win32[] = {0x68, 0x8c, 0x0f, 0x07, 0x02};
        std::memcpy(image.get() + 0x0046540b, push_win32, sizeof(push_win32));
        std::memcpy(image.get() + runtime::address::win32_string, "win32", 6);
        std::memcpy(image.get() + runtime::address::xenon_string, "xenon", 6);
        expect(runtime::is_win32_ui(image.get(), runtime::address::image_size),
               "Win32 UI guard failed");

        // UI scaling 10 inline patches + HUD layout guard
        for (unsigned i = 0; i < runtime::ui_scaling_patch_count; ++i) {
            const auto& patch = runtime::ui_scaling_patches[i];
            std::memcpy(image.get() + patch.rva, patch.expected, patch.size);
        }
        expect(runtime::configure_ui_scaling(image.get(), runtime::address::image_size, true) ==
                   runtime::UiScalingState::Applied,
               "10 UI scaling patches failed");
        expect(runtime::configure_ui_scaling(image.get(), runtime::address::image_size, true) ==
                   runtime::UiScalingState::AlreadyApplied,
               "UI scaling idempotency failed");

        constexpr BYTE icon_store[] = {0x66, 0x0f, 0x5a, 0xc0, 0xf3, 0x0f,
                                       0x11, 0x44, 0x24, 0x24, 0x0f, 0x85};
        constexpr BYTE icon_height[] = {0xf3, 0x0f, 0x10, 0x8f, 0x84, 0x03, 0x00, 0x00};
        constexpr BYTE display_call[] = {0x11, 0x44, 0x24, 0x30, 0xff, 0xd2,
                                         0x8b, 0x5d, 0x0c, 0xf2, 0x0f, 0x10};
        std::memcpy(image.get() + runtime::address::nametag_scale_site - 4, icon_store,
                    sizeof(icon_store));
        std::memcpy(image.get() + 0x00630457, icon_height, sizeof(icon_height));
        std::memcpy(image.get() + runtime::address::commorose_scale_site - 4, display_call,
                    sizeof(display_call));
        expect(runtime::hud_layout_matches(image.get(), runtime::address::image_size),
               "HUD layout guard failed");
        expect(runtime::install_hud_layout(image.get()), "HUD MinHook installation failed");
        MH_Uninitialize();

        // Hook targets + SHA1 signature discovery
        constexpr BYTE sha_prefix[] = {0x53, 0x56, 0x57, 0x8b, 0x7c, 0x24, 0x14, 0x8b, 0x5f,
                                       0x5c, 0x8d, 0x77, 0x1c, 0xc6, 0x04, 0x33, 0x80};
        constexpr BYTE text_prefix[] = {0x8b, 0x4c, 0x24, 0x08, 0x83, 0xec,
                                        0x14, 0x33, 0xc0, 0x56, 0x3b, 0xc8};
        constexpr BYTE pad_range[] = {0x0f, 0xb7, 0x0d, 0x08, 0x84, 0x3d, 0x02, 0x0f, 0xb7,
                                      0x40, 0x14, 0x0f, 0xb7, 0x15, 0x0a, 0x84, 0x3d, 0x02};
        constexpr BYTE string_call[] = {0xe8, 0x2e, 0x7a, 0xa1, 0xff, 0x5f, 0x5d, 0x5b, 0x8b, 0xc6};
        constexpr BYTE string_thunk[] = {0xe9, 0xf8, 0x74, 0x00, 0x00};
        constexpr BYTE string_body[] = {0x53, 0x8b, 0x5c, 0x24, 0x0c, 0x55, 0x8b, 0x6c, 0x24, 0x0c};
        constexpr DWORD fake_sha_rva = 0x00f65000;
        std::memcpy(image.get() + fake_sha_rva, sha_prefix, sizeof(sha_prefix));
        std::memcpy(image.get() + runtime::address::binding_text, text_prefix, sizeof(text_prefix));
        std::memcpy(image.get() + runtime::address::binding_text + 0x4d, pad_range,
                    sizeof(pad_range));
        std::memcpy(image.get() + runtime::address::binding_text + 0x130, string_call,
                    sizeof(string_call));
        std::memcpy(image.get() + runtime::address::string_ctor, string_thunk,
                    sizeof(string_thunk));
        std::memcpy(image.get() + runtime::address::string_impl, string_body, sizeof(string_body));
        std::memcpy(image.get() + runtime::address::pad_type_name, "PadInputActionData", 19);
        const DWORD pad_name_va = runtime::address::image_base + runtime::address::pad_type_name;
        std::memcpy(image.get() + runtime::address::pad_descriptor, &pad_name_va, 4);

        expect(runtime::find_sha_final(image.get(), runtime::address::image_size) == fake_sha_rva,
               "SHA1 signature discovery failed");
        expect(runtime::has_expected_hook_targets(image.get(), runtime::address::image_size),
               "1776553 hook targets guard failed");

        // Duplicate SHA1 signature must fail safe
        std::memcpy(image.get() + fake_sha_rva + 0x100, sha_prefix, sizeof(sha_prefix));
        expect(runtime::find_sha_final(image.get(), runtime::address::image_size) == 0,
               "Ambiguous SHA1 signature accepted");

        expect(runtime::hash_rule_count() == 36, "Expected exact 36-entry SHA1 whitelist");
        for (std::size_t i = 0; i < runtime::hash_rule_count(); ++i) {
            const auto& rule = runtime::hash_rules()[i];
            BYTE digest[20];
            std::memcpy(digest, rule.modified, 20);
            expect(runtime::apply_hash_rule(digest) == i + 1 &&
                       !std::memcmp(digest, rule.original, 20),
                   "Whitelist exact match");
            std::memcpy(digest, rule.modified, 20);
            digest[19] ^= 1;
            BYTE before[20];
            std::memcpy(before, digest, 20);
            expect(!runtime::apply_hash_rule(digest) && !std::memcmp(digest, before, 20),
                   "Whitelist accepted a near miss");
        }

        std::cout << "1776553 runtime guards, pad frame selector, 10+2 UI scaling patches, "
                     "SHA1 signature scan and 36-entry whitelist passed.\n";
        return 0;
    } catch (const std::exception& error) {
        MH_Uninitialize();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
