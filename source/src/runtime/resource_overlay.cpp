#include "bf3/runtime/resource_memory.hpp"
#include "bf3/hash.hpp"
#include "bf3/runtime/engine.hpp"
#include "bf3/runtime/log.hpp"
#include <winternl.h>
#include <intrin.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <exception>

namespace bf3::runtime {
namespace {
using Read = BOOL(WINAPI*)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
using Query = LONG(NTAPI*)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, FILE_INFORMATION_CLASS);
Read original_read = nullptr;
Query query_file = nullptr;
PVOID* import_slot = nullptr;
BYTE* expected_return = nullptr;
std::vector<MemoryResource> patches;
LONG unsupported_reported = 0;
LONG mismatch_reported = 0;

struct HandlePath {
    static constexpr DWORD capacity = 32768;
    wchar_t* data =
        static_cast<wchar_t*>(HeapAlloc(GetProcessHeap(), 0, capacity * sizeof(wchar_t)));
    ~HandlePath() {
        if (data)
            HeapFree(GetProcessHeap(), 0, data);
    }
};

bool candidate(std::uint64_t offset, DWORD size) noexcept {
    for (const auto& item : patches)
        if (item.offset < offset + size && offset < item.offset + item.original.size())
            return true;
    return false;
}

bool synchronous(HANDLE file) noexcept {
    IO_STATUS_BLOCK status{};
    ULONG mode = 0;
    return query_file &&
           query_file(file, &status, &mode, sizeof(mode),
                      static_cast<FILE_INFORMATION_CLASS>(16)) >= 0 &&
           (mode & 0x30) != 0;
}

void patch_completed_read(HANDLE file, LPOVERLAPPED operation, BYTE* data, DWORD size) noexcept {
    const HandlePath path;
    if (!path.data)
        return;
    const auto length =
        GetFinalPathNameByHandleW(file, path.data, HandlePath::capacity, FILE_NAME_NORMALIZED);
    if (!length || length >= HandlePath::capacity)
        return;
    bool known = false;
    for (const auto& item : patches)
        if (!_wcsicmp(item.archive.c_str(), path.data)) {
            known = true;
            break;
        }
    if (!known)
        return;
    const auto offset = static_cast<std::uint64_t>(operation->Offset) |
                        (static_cast<std::uint64_t>(operation->OffsetHigh) << 32);
    const auto changed = overlay_memory_read(patches, path.data, offset, data, size);
    if (changed < 0) {
        if (!InterlockedExchange(&mismatch_reported, 1))
            log_line("DIAG: CAS read buffer identity mismatch; that read was left untouched");
        return;
    }
    if (changed) {
        for (auto& item : patches)
            if (!_wcsicmp(item.archive.c_str(), path.data) && item.offset < offset + size &&
                offset < item.offset + item.original.size() &&
                !InterlockedExchange(&item.reported, 1)) {
                char line[192]{};
                sprintf_s(line, "Memory resource used: %s", item.name ? item.name : "test");
                log_line(line);
            }
    }
}

BOOL WINAPI read_hook(HANDLE file, LPVOID data, DWORD requested, LPDWORD received,
                      LPOVERLAPPED operation) {
    const bool targeted = _ReturnAddress() == expected_return && operation &&
                          operation->OffsetHigh == 0 && candidate(operation->Offset, requested);
    const auto entry_error = GetLastError();
    const bool safe = targeted && synchronous(file);
    SetLastError(entry_error);
    const auto result = original_read(file, data, requested, received, operation);
    const auto read_error = GetLastError();
    if (safe && result) {
        DWORD completed = 0;
        if (GetOverlappedResult(file, operation, &completed, FALSE) && completed <= requested)
            patch_completed_read(file, operation, static_cast<BYTE*>(data), completed);
    } else if (targeted && !safe && !InterlockedExchange(&unsupported_reported, 1)) {
        log_line("DIAG: Unexpected asynchronous CAS handle; buffer not modified");
    }
    SetLastError(read_error);
    return result;
}

bool exchange_import(PVOID expected, PVOID desired) noexcept {
    DWORD protection = 0;
    if (!import_slot || !VirtualProtect(import_slot, sizeof(PVOID), PAGE_READWRITE, &protection))
        return false;
    const bool exchanged =
        InterlockedCompareExchangePointer(import_slot, desired, expected) == expected;
    DWORD ignored = 0;
    VirtualProtect(import_slot, sizeof(PVOID), protection, &ignored);
    return exchanged;
}

void log_archive_diagnostics(const std::filesystem::path& root) noexcept {
    try {
        for (std::size_t i = 0; i < patch::release_metadata_count(); ++i) {
            const auto& m = patch::release_metadata()[i];
            const auto p = root / m.path;
            if (!std::filesystem::exists(p)) {
                char msg[256]{};
                sprintf_s(msg, "DIAG: Missing metadata file: %s", m.path);
                log_line(msg);
                continue;
            }
            const auto actual = file_sha256(p);
            if (actual != m.sha256) {
                char msg[320]{};
                sprintf_s(msg, "DIAG: Metadata SHA256 mismatch on %s (actual=%.16s..., exp=%.16s...)",
                          m.path, actual.c_str(), m.sha256);
                log_line(msg);
            }
        }
        for (std::size_t a = 0; a < patch::release_archive_count(); ++a) {
            const auto& ar = patch::release_archives()[a];
            const auto p = root / ar.path;
            if (!std::filesystem::exists(p)) {
                char msg[256]{};
                sprintf_s(msg, "DIAG: Missing CAS archive: %s", ar.path);
                log_line(msg);
                continue;
            }
            const auto sz = std::filesystem::file_size(p);
            if (sz != ar.size) {
                char msg[256]{};
                sprintf_s(msg, "DIAG: CAS size mismatch on %s (actual=%llu, expected=%llu)",
                          ar.path, static_cast<unsigned long long>(sz),
                          static_cast<unsigned long long>(ar.size));
                log_line(msg);
            }
        }
    } catch (...) {
        log_line("DIAG: Exception during archive diagnostic audit");
    }
}
} // namespace

bool install_resource_read_hook(BYTE* image) noexcept {
    if (!image || patches.empty() || import_slot) {
        log_line("Native CAS read guard failed (precondition); resource hook skipped");
        return false;
    }
    const auto site = find_cas_read_site(image, address::image_size);
    if (!site.entry || !site.call) {
        log_line("Native CAS read signature mismatch; resource hook skipped");
        return false;
    }
    auto* slot = reinterpret_cast<PVOID*>(image + address::cas_read_import);
    MEMORY_BASIC_INFORMATION memory{};
    const auto proc = *slot;
    if (!proc || !VirtualQuery(proc, &memory, sizeof(memory)) || memory.State != MEM_COMMIT ||
        !(memory.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
                            PAGE_EXECUTE_WRITECOPY))) {
        char msg[160]{};
        sprintf_s(msg, "DIAG: CAS IAT slot 0x%06lX invalid target=%p state=0x%lX prot=0x%lX",
                  address::cas_read_import, proc, memory.State, memory.Protect);
        log_line(msg);
        return false;
    }
    const auto ntdll = GetModuleHandleW(L"ntdll.dll");
    query_file =
        ntdll ? reinterpret_cast<Query>(GetProcAddress(ntdll, "NtQueryInformationFile")) : nullptr;
    if (!query_file)
        return false;
    original_read = reinterpret_cast<Read>(proc);
    expected_return = image + site.call + 6;
    import_slot = slot;
    if (!exchange_import(proc, reinterpret_cast<PVOID>(&read_hook))) {
        import_slot = nullptr;
        log_line("CAS import changed concurrently; hook skipped");
        return false;
    }
    char info[160]{};
    sprintf_s(info,
              "CAS memory overlay active (entry RVA 0x%06lX, call RVA 0x%06lX, orig ReadFile=%p)",
              site.entry, site.call, proc);
    log_line(info);
    return true;
}

bool prepare_resource_overlays(HINSTANCE module) noexcept {
    std::filesystem::path game_root;
    try {
        std::array<wchar_t, MAX_PATH> filename{};
        const auto length =
            GetModuleFileNameW(module, filename.data(), static_cast<DWORD>(filename.size()));
        if (!length || length >= filename.size())
            throw std::runtime_error("Cannot locate ASI");
        game_root = std::filesystem::path(filename.data()).parent_path();
        const auto t0 = GetTickCount64();
        patches = prepare_memory_resources(
            game_root, patch::release_archives(), patch::release_archive_count(),
            patch::release_resources(), patch::release_resource_count(), patch::release_metadata(),
            patch::release_metadata_count());
        char ok[160]{};
        sprintf_s(ok,
                  "36 EBX resource patches verified and prepared in memory in %llums; "
                  "Data/cas_*.cas read-only",
                  GetTickCount64() - t0);
        log_line(ok);
        return true;
    } catch (const std::exception& error) {
        log_line(error.what());
        if (!game_root.empty())
            log_archive_diagnostics(game_root);
    } catch (...) {
        log_line("Memory resource preparation failed (unknown exception)");
        if (!game_root.empty())
            log_archive_diagnostics(game_root);
    }
    patches.clear();
    return false;
}

void remove_resource_overlays() noexcept {
    if (import_slot &&
        exchange_import(reinterpret_cast<PVOID>(&read_hook),
                        reinterpret_cast<PVOID>(original_read))) {
        import_slot = nullptr;
    }
}

bool install_resource_read_hook_for_test(BYTE* image,
                                         std::vector<MemoryResource> resources) noexcept {
    patches = std::move(resources);
    return install_resource_read_hook(image);
}
} // namespace bf3::runtime
