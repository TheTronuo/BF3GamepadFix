#include "bf3/runtime/resource_memory.hpp"
#include "bf3/hash.hpp"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace bf3::runtime {
namespace fs = std::filesystem;
namespace {
struct File {
    HANDLE handle;
    explicit File(const fs::path& path)
        : handle(CreateFileW(path.c_str(), GENERIC_READ,
                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {
        if (handle == INVALID_HANDLE_VALUE)
            throw std::runtime_error("Cannot read original CAS");
    }
    ~File() { CloseHandle(handle); }
};

fs::path inside(const fs::path& game, const char* relative) {
    const fs::path part(relative);
    if (part.empty() || part.is_absolute())
        throw std::runtime_error("Invalid resource path");
    const auto root = fs::weakly_canonical(game);
    const auto path = fs::weakly_canonical(root / part);
    auto a = root.begin(), b = path.begin();
    for (; a != root.end(); ++a, ++b)
        if (b == path.end() || _wcsicmp(a->c_str(), b->c_str()))
            throw std::runtime_error("Resource path escapes game directory");
    if (b == path.end())
        throw std::runtime_error("Invalid archive path");
    return path;
}

std::wstring final_name(HANDLE file) {
    std::vector<wchar_t> path(32768);
    const auto n = GetFinalPathNameByHandleW(file, path.data(), static_cast<DWORD>(path.size()),
                                             FILE_NAME_NORMALIZED);
    if (!n || n >= path.size())
        throw std::runtime_error("Cannot resolve CAS identity");
    return {path.data(), n};
}
} // namespace

Bytes apply_scalar_edits(const patch::ResourceSpec& spec, const Bytes& original) {
    if (!spec.edits || !spec.edit_count)
        throw std::runtime_error("Empty EBX scalar edit specification");
    if (original.size() != spec.stored_size || sha256(original) != spec.original_sha256 ||
        sha1(original) != spec.catalog_sha1) {
        throw std::runtime_error(std::string("Original resource identity mismatch: ") +
                                 (spec.resource ? spec.resource : "unknown"));
    }
    for (std::size_t i = 0; i < spec.edit_count; ++i) {
        const auto& edit = spec.edits[i];
        if (read_u32(original, edit.offset) != static_cast<std::uint32_t>(edit.before))
            throw std::runtime_error(std::string("EBX field guard failed: ") + edit.field);
        for (std::size_t j = 0; j < i; ++j) {
            const auto previous = spec.edits[j].offset;
            if (edit.offset < previous + 4 && previous < edit.offset + 4)
                throw std::runtime_error("Overlapping EBX edits");
        }
    }
    Bytes patched = original;
    for (std::size_t i = 0; i < spec.edit_count; ++i) {
        const auto& edit = spec.edits[i];
        const auto value = static_cast<std::uint32_t>(edit.after);
        for (unsigned byte = 0; byte < 4; ++byte)
            patched[edit.offset + byte] = static_cast<std::uint8_t>(value >> (8 * byte));
    }
    if (sha256(patched) != spec.patched_sha256 || sha1(patched) != spec.patched_sha1)
        throw std::runtime_error("Patched EBX resource digest mismatch");
    return patched;
}

std::vector<MemoryResource> prepare_memory_resources(
    const fs::path& game, const patch::ArchiveSpec* archives, std::size_t archive_count,
    const patch::ResourceSpec* resources, std::size_t resource_count,
    const patch::MetadataSpec* metadata, std::size_t metadata_count) {
    for (std::size_t i = 0; i < metadata_count; ++i)
        if (file_sha256(inside(game, metadata[i].path)) != metadata[i].sha256)
            throw std::runtime_error(std::string("Unsupported game metadata: ") + metadata[i].path);

    std::vector<MemoryResource> result;
    result.reserve(resource_count);
    for (std::size_t a = 0; a < archive_count; ++a) {
        const File file(inside(game, archives[a].path));
        LARGE_INTEGER file_size{};
        if (!GetFileSizeEx(file.handle, &file_size) || file_size.QuadPart < 0 ||
            static_cast<std::uint64_t>(file_size.QuadPart) != archives[a].size)
            throw std::runtime_error(std::string("Unsupported CAS size: ") + archives[a].path);
        const auto name = final_name(file.handle);
        for (std::size_t i = 0; i < resource_count; ++i) {
            const auto& spec = resources[i];
            if (std::strcmp(spec.archive, archives[a].path) != 0)
                continue;
            if (!spec.stored_size || spec.stored_size > 16 * 1024 * 1024 ||
                spec.offset > archives[a].size || spec.stored_size > archives[a].size - spec.offset)
                throw std::runtime_error("Invalid resource bounds");
            for (const auto& previous : result)
                if (!_wcsicmp(previous.archive.c_str(), name.c_str()) &&
                    spec.offset < previous.offset + previous.original.size() &&
                    previous.offset < spec.offset + spec.stored_size)
                    throw std::runtime_error("Overlapping resource patches");

            MemoryResource item{name, spec.offset, Bytes(spec.stored_size), {}, spec.resource, 0};
            LARGE_INTEGER position{};
            position.QuadPart = static_cast<LONGLONG>(spec.offset);
            DWORD read = 0;
            if (!SetFilePointerEx(file.handle, position, nullptr, FILE_BEGIN) ||
                !ReadFile(file.handle, item.original.data(), static_cast<DWORD>(spec.stored_size),
                          &read, nullptr) ||
                read != spec.stored_size)
                throw std::runtime_error("Original resource read failed");

            item.patched = apply_scalar_edits(spec, item.original);
            result.push_back(std::move(item));
        }
    }
    if (result.size() != resource_count)
        throw std::runtime_error("Resource archive mapping is incomplete");
    return result;
}

int overlay_memory_read(const std::vector<MemoryResource>& resources, const wchar_t* archive,
                        std::uint64_t offset, BYTE* data, std::size_t size) noexcept {
    if (!archive || (!data && size) || size > UINT64_MAX - offset)
        return -1;
    const auto end = offset + size;
    int overlaps = 0;
    for (const auto& item : resources) {
        if (_wcsicmp(item.archive.c_str(), archive) || item.offset >= end ||
            offset >= item.offset + item.original.size())
            continue;
        const auto begin = (std::max)(offset, item.offset);
        const auto count =
            static_cast<std::size_t>((std::min)(end, item.offset + item.original.size()) - begin);
        const auto in_buffer = static_cast<std::size_t>(begin - offset);
        const auto in_resource = static_cast<std::size_t>(begin - item.offset);
        if (item.original.size() != item.patched.size() ||
            (std::memcmp(data + in_buffer, item.original.data() + in_resource, count) &&
             std::memcmp(data + in_buffer, item.patched.data() + in_resource, count)))
            return -1;
        ++overlaps;
    }
    for (const auto& item : resources) {
        if (_wcsicmp(item.archive.c_str(), archive) || item.offset >= end ||
            offset >= item.offset + item.original.size())
            continue;
        const auto begin = (std::max)(offset, item.offset);
        const auto count =
            static_cast<std::size_t>((std::min)(end, item.offset + item.original.size()) - begin);
        std::memcpy(data + static_cast<std::size_t>(begin - offset),
                    item.patched.data() + static_cast<std::size_t>(begin - item.offset), count);
    }
    return overlaps;
}
} // namespace bf3::runtime
