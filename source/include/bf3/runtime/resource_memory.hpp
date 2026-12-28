#pragma once

#include "bf3/bytes.hpp"
#include "bf3/patch/release.hpp"
#include <windows.h>
#include <filesystem>
#include <string>
#include <vector>

namespace bf3::runtime {
struct MemoryResource {
    std::wstring archive;
    std::uint64_t offset = 0;
    Bytes original;
    Bytes patched;
    const char* name = nullptr;
    LONG reported = 0;
};

Bytes apply_scalar_edits(const patch::ResourceSpec& spec, const Bytes& original);

std::vector<MemoryResource> prepare_memory_resources(
    const std::filesystem::path& game, const patch::ArchiveSpec* archives,
    std::size_t archive_count, const patch::ResourceSpec* resources,
    std::size_t resource_count, const patch::MetadataSpec* metadata,
    std::size_t metadata_count);

// Preflight all intersecting fragments before changing the caller's buffer.
// Returns -1 on mismatch, otherwise the number of resource overlaps.
int overlay_memory_read(const std::vector<MemoryResource>& resources,
                        const wchar_t* archive, std::uint64_t offset,
                        BYTE* data, std::size_t size) noexcept;

bool prepare_resource_overlays(HINSTANCE module) noexcept;
bool install_resource_read_hook(BYTE* image) noexcept;
void remove_resource_overlays() noexcept;
bool install_resource_read_hook_for_test(BYTE* image,
                                         std::vector<MemoryResource> resources) noexcept;
} // namespace bf3::runtime
