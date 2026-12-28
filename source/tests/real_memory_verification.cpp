#include "read_stub.hpp"
#include "bf3/hash.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/hash_rules.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using namespace bf3;
using namespace bf3::runtime;

namespace {
void verify_installed_executable(const fs::path& exe_path) {
    std::ifstream file(exe_path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open installed bf3.exe");
    Bytes disk((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (disk.size() < 0x1fb0000 || !is_supported_header(disk.data()))
        throw std::runtime_error("Installed bf3.exe PE header does not match 1776553");

    // .rdata in 1776553 has 1:1 file offset == RVA (VA 0x01C5E000, RawPtr 0x01C5E000).
    if (std::memcmp(disk.data() + address::xenon_string, "xenon", 6) != 0 ||
        std::memcmp(disk.data() + address::win32_string, "win32", 6) != 0 ||
        std::memcmp(disk.data() + address::pad_type_name, "PadInputActionData", 19) != 0) {
        throw std::runtime_error("Installed bf3.exe .rdata strings mismatch");
    }
    double zero_const = 1.0;
    std::memcpy(&zero_const, disk.data() + (address::zero_double_va - address::image_base),
                sizeof(zero_const));
    if (zero_const != 0.0)
        throw std::runtime_error("Installed bf3.exe .rdata zero double mismatch");

    // typeinfo section: VA 0x01FC2000, RawPtr 0x01EE4000 + 0x5800 = 0x01EEA000
    const std::size_t pad_desc_file_off = 0x01eea000 + (address::pad_descriptor - 0x01fc2000);
    DWORD pad_name_va = 0;
    std::memcpy(&pad_name_va, disk.data() + pad_desc_file_off, sizeof(pad_name_va));
    if (pad_name_va != address::image_base + address::pad_type_name)
        throw std::runtime_error("Installed bf3.exe PadInputActionData descriptor mismatch");
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 2)
        return 2;
    try {
        const fs::path game_dir(argv[1]);
        verify_installed_executable(game_dir / L"bf3.exe");

        auto resources = prepare_memory_resources(
            game_dir, patch::release_archives(), patch::release_archive_count(),
            patch::release_resources(), patch::release_resource_count(), patch::release_metadata(),
            patch::release_metadata_count());

        ReadStub stub;
        if (!install_resource_read_hook_for_test(stub.image, resources))
            throw std::runtime_error("IAT CAS read hook failed");

        std::size_t count = 0;
        std::uint64_t total_bytes = 0;
        for (std::size_t idx = 0; idx < resources.size(); ++idx) {
            const auto& resource = resources[idx];
            HANDLE file = CreateFileW(resource.archive.c_str(), GENERIC_READ,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0,
                                      nullptr);
            if (file == INVALID_HANDLE_VALUE)
                throw std::runtime_error("CAS open failed");

            Bytes actual(resource.original.size());
            OVERLAPPED operation{};
            operation.Offset = static_cast<DWORD>(resource.offset);
            if (!stub.invoke(file, actual.data(), static_cast<DWORD>(actual.size()), nullptr,
                             &operation) ||
                actual != resource.patched) {
                CloseHandle(file);
                throw std::runtime_error("Full native CAS resource read differs");
            }

            // Verify SHA1 remapping restores the exact catalog SHA1 for every patched EBX slice.
            auto digest = unhex(sha1(actual));
            const auto rule_id = apply_hash_rule(digest.data());
            if (rule_id == 0 || rule_id > patch::release_resource_count() ||
                std::strcmp(patch::release_resources()[rule_id - 1].resource, resource.name) != 0 ||
                digest != unhex(patch::release_resources()[rule_id - 1].catalog_sha1)) {
                CloseHandle(file);
                throw std::runtime_error("SHA1 catalog remapping failed on real EBX resource");
            }

            for (const auto chunk : {1u, 7u, 4096u}) {
                std::vector<std::size_t> positions{0, 1, actual.size() / 2, actual.size() - 1};
                if (chunk == 4096u) {
                    positions.clear();
                    for (std::size_t pos = 0; pos < actual.size(); pos += chunk)
                        positions.push_back(pos);
                }
                for (const auto pos : positions) {
                    const auto n =
                        (std::min)(static_cast<std::size_t>(chunk), actual.size() - pos);
                    Bytes partial(n);
                    operation = {};
                    operation.Offset = static_cast<DWORD>(resource.offset + pos);
                    if (!stub.invoke(file, partial.data(), static_cast<DWORD>(n), nullptr,
                                     &operation) ||
                        !std::equal(partial.begin(), partial.end(),
                                    resource.patched.begin() + pos)) {
                        CloseHandle(file);
                        throw std::runtime_error("Partial native CAS read differs");
                    }
                }
            }
            CloseHandle(file);
            total_bytes += resource.original.size();
            ++count;
        }
        remove_resource_overlays();
        std::cout << count << "/36 real installed 1776553 EBX resources (" << total_bytes
                  << " bytes), 17 metadata SHA256s, 10 CAS archives, SHA1 remapping and bf3.exe "
                     "on-disk sections verified.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
