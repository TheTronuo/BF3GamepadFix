#include <windows.h>
#include "bf3/hash.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/log.hpp"
#include "bf3/runtime/prompt_hook.hpp"
#include "bf3/runtime/prompt_movie.hpp"
#include <MinHook.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
void expect(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

bf3::Bytes read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot read stock GFx movie fixture");
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

struct MemoryFile {
    DWORD vtable, references;
    const char* name;
    const BYTE* data;
    int size, position;
    bool valid;
};
static_assert(offsetof(MemoryFile, data) == 0x0c);
using Constructor = void*(__thiscall*)(void*, const char*, const BYTE*, int);
} // namespace

int wmain(int argc, wchar_t** argv) {
    BYTE* image = nullptr;
    bool minhook_started = false;
    try {
        namespace rt = bf3::runtime;
        expect(rt::initialize_paths(GetModuleHandleW(nullptr)), "Test path initialization");
        image = static_cast<BYTE*>(VirtualAlloc(nullptr, rt::address::image_size,
                                                MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        expect(image != nullptr, "ABI fixture allocation");
        auto* code = image + rt::address::memory_file_ctor;
        std::memset(code, 0x90, 0x60);
        constexpr BYTE prefix[] = {0x56, 0x8b, 0xf1, 0x57, 0x8b, 0x7c, 0x24, 0x0c,
                                   0xc7, 0x06, 0x00, 0xe0, 0x05, 0x02, 0xeb, 0x14};
        constexpr BYTE body[] = {0x8b, 0x44, 0x24, 0x10, 0x8b, 0x4c, 0x24, 0x14, 0x89,
                                 0x46, 0x0c, 0x89, 0x4e, 0x10, 0x89, 0x7e, 0x08};
        constexpr BYTE tail[] = {0x5f, 0x8b, 0xc6, 0x5e, 0xc2, 0x0c, 0x00};
        std::memcpy(code, prefix, sizeof(prefix));
        std::memcpy(code + 0x24, body, sizeof(body));
        std::memcpy(code + 0x4a, tail, sizeof(tail));
        FlushInstructionCache(GetCurrentProcess(), code, 0x60);

        expect(rt::has_expected_prompt_target(image, rt::address::image_size), "ABI code guard");
        const auto ctor = reinterpret_cast<Constructor>(code);
        const bf3::Bytes small{1, 2, 3};
        const char name[] = "ui/assets/actionscriptlibrary.gfx";
        MemoryFile file{};
        expect(ctor(&file, name, small.data(), 3) == &file && file.name == name &&
                   file.data == small.data() && file.size == 3,
               "Original constructor ABI");
        const bf3::Bytes untouched_code(code, code + 0x60);

        expect(MH_Initialize() == MH_OK, "MinHook test initialization");
        minhook_started = true;

        for (const auto style : {rt::PromptStyle::Xbox360, rt::PromptStyle::PS3}) {
            expect(rt::install_prompt_hook_for_test(image, style), "Prompt hook installation");
            expect(ctor(&file, name, small.data(), 3) == &file && file.name == name &&
                       file.data == small.data() && file.size == 3,
                   "Unrelated movie was changed");
            if (argc == 2) {
                auto stock = read_file(argv[1]);
                const auto before = bf3::sha256(stock);
                const auto expected = rt::make_prompt_movie(stock.data(), stock.size(), style);
                expect(!expected.bytes.empty(), "Stock PC movie fixture identity");
                expect(ctor(&file, name, stock.data(), static_cast<int>(stock.size())) == &file &&
                           file.name == name && file.size == static_cast<int>(stock.size()) &&
                           file.data != stock.data() &&
                           !std::memcmp(file.data, expected.bytes.data(), expected.bytes.size()),
                       "Hook did not supply transformed movie with original ABI");
                const auto* stable = file.data;
                expect(before == bf3::sha256(stock), "Hook mutated stock GFx source");
                ctor(&file, name, stock.data(), static_cast<int>(stock.size()));
                expect(file.data == stable, "Overlay cache changed across calls");
                stock.back() ^= 1;
                ctor(&file, name, stock.data(), static_cast<int>(stock.size()));
                expect(file.data == stock.data(), "Pointer reuse bypassed exact SHA256 guard");
                const auto* unreadable = reinterpret_cast<const BYTE*>(1);
                ctor(&file, name, unreadable, static_cast<int>(stock.size()));
                expect(file.data == unreadable, "Unreadable source did not pass through");
                stock.back() ^= 1;
                ctor(&file, name, stock.data(), static_cast<int>(stock.size()));
                expect(file.data == stable, "Access fault left SRWLOCK locked");
            }
            rt::remove_prompt_hook(image);
        }

        expect(MH_Uninitialize() == MH_OK, "MinHook uninitialize");
        minhook_started = false;
        expect(!std::memcmp(code, untouched_code.data(), untouched_code.size()),
               "Hook teardown did not restore code");
        VirtualFree(image, 0, MEM_RELEASE);
        std::cout << "Unified Xbox360/PS3 GFx constructor hook ABI, exact SHA256 guards, "
                     "immutable caches, fault recovery and teardown passed.\n";
        return 0;
    } catch (const std::exception& error) {
        if (minhook_started)
            MH_Uninitialize();
        if (image)
            VirtualFree(image, 0, MEM_RELEASE);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
