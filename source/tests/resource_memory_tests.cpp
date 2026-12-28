#include "read_stub.hpp"
#include "small_stack.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace bf3;
using namespace bf3::runtime;

namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct ReadTask {
    ReadStub::Read invoke;
    HANDLE file;
    const BYTE* expected;
    DWORD size;
};

DWORD WINAPI small_stack_read(void* context) {
    const auto& task = *static_cast<ReadTask*>(context);
    BYTE bytes[64]{};
    OVERLAPPED operation{};
    if (task.size > sizeof(bytes))
        return 1;
    return task.invoke(task.file, bytes, task.size, nullptr, &operation) &&
                   !std::memcmp(bytes, task.expected, task.size)
               ? 0
               : 2;
}
} // namespace

int main() {
    try {
        std::vector<MemoryResource> resources{
            {L"test.cas", 2, {2, 3, 4, 5}, {12, 13, 14, 15}, "first", 0},
            {L"test.cas", 8, {8, 9}, {18, 19}, "second", 0}};
        Bytes source{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
        auto bytes = source;
        check(overlay_memory_read(resources, L"TEST.CAS", 0, bytes.data(), bytes.size()) == 2,
              "whole read failed");
        check(bytes == Bytes({0, 1, 12, 13, 14, 15, 6, 7, 18, 19, 10}), "unrelated bytes changed");
        check(overlay_memory_read(resources, L"test.cas", 0, bytes.data(), bytes.size()) == 2,
              "idempotent read failed");
        for (std::size_t begin = 0; begin < source.size(); ++begin) {
            for (std::size_t size = 1; size <= source.size() - begin; ++size) {
                Bytes partial(source.begin() + begin, source.begin() + begin + size);
                check(overlay_memory_read(resources, L"test.cas", begin, partial.data(), size) >= 0,
                      "fragment rejected");
                check(std::equal(partial.begin(), partial.end(), bytes.begin() + begin),
                      "fragment differs");
            }
        }
        auto wrong = source;
        wrong[9] ^= 1;
        auto before = wrong;
        check(overlay_memory_read(resources, L"test.cas", 0, wrong.data(), wrong.size()) == -1 &&
                  wrong == before,
              "failed read partially modified");
        wrong = source;
        check(overlay_memory_read(resources, L"other.cas", 0, wrong.data(), wrong.size()) == 0 &&
                  wrong == source,
              "another archive modified");
        check(overlay_memory_read(resources, L"test.cas", UINT64_MAX - 1, wrong.data(), 4) == -1,
              "overflow accepted");

        const auto dir = std::filesystem::temp_directory_path() /
                         ("bf3-memory-test-" + std::to_string(GetCurrentProcessId()));
        std::filesystem::create_directory(dir);
        const auto path = dir / L"archive.cas";
        {
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char*>(source.data()),
                       static_cast<std::streamsize>(source.size()));
        }
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, 0, nullptr);
        check(file != INVALID_HANDLE_VALUE, "file open failed");
        std::array<wchar_t, 32768> name{};
        check(GetFinalPathNameByHandleW(file, name.data(), static_cast<DWORD>(name.size()), 0) > 0,
              "identity failed");
        for (auto& resource : resources)
            resource.archive = name.data();

        ReadStub stub;
        stub.image[ReadStub::synthetic_entry] ^= 1;
        check(!install_resource_read_hook_for_test(stub.image, resources),
              "wrong build guard accepted");
        stub.image[ReadStub::synthetic_entry] ^= 1;
        check(install_resource_read_hook_for_test(stub.image, resources), "hook install failed");

        OVERLAPPED operation{};
        wrong = source;
        SetLastError(123);
        check(stub.invoke(file, wrong.data(), static_cast<DWORD>(wrong.size()), nullptr,
                          &operation),
              "native read failed");
        check(wrong == bytes, "native completed read was not patched");
        ReadTask task{stub.invoke, file, bytes.data(), static_cast<DWORD>(bytes.size())};
        run_on_small_stack(small_stack_read, &task);

        operation = {};
        wrong = source;
        const auto import = *reinterpret_cast<ReadStub::Read*>(stub.image + address::cas_read_import);
        check(import(file, wrong.data(), static_cast<DWORD>(wrong.size()), nullptr, &operation) &&
                  wrong == source,
              "unrelated native caller patched");

        HANDLE async = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                   OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        check(async != INVALID_HANDLE_VALUE, "async file open failed");
        operation = {};
        wrong = source;
        const auto result = stub.invoke(async, wrong.data(), static_cast<DWORD>(wrong.size()),
                                        nullptr, &operation);
        check(result || GetLastError() == ERROR_IO_PENDING, "async forwarding failed");
        DWORD completed = 0;
        check(GetOverlappedResult(async, &operation, &completed, TRUE) && wrong == source,
              "async buffer modified");
        CloseHandle(async);

        remove_resource_overlays();
        operation = {};
        wrong = source;
        check(stub.invoke(file, wrong.data(), static_cast<DWORD>(wrong.size()), nullptr,
                          &operation) &&
                  wrong == source,
              "rollback failed");
        CloseHandle(file);
        std::filesystem::remove(path);
        std::filesystem::remove(dir);
        std::cout << "Fragments/identity, signature CAS discovery, IAT hook, async exclusion, "
                     "rollback and 64 KiB stack reads passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
