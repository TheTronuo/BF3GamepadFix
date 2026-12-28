#include "bf3/hash.hpp"
#include "bf3/patch/release.hpp"
#include "bf3/runtime/hash_rules.hpp"
#include "bf3/runtime/prompt_movie.hpp"
#include "bf3/runtime/resource_memory.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
void expect(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

template <class Fn> void rejects(Fn function, const char* message) {
    try {
        function();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error(message);
}
} // namespace

int main() {
    try {
        namespace patch = bf3::patch;
        namespace rt = bf3::runtime;

        const bf3::Bytes abc{'a', 'b', 'c'};
        expect(bf3::sha1(abc) == "a9993e364706816aba3e25717850c26c9cd0d89d", "SHA1 known vector");
        expect(bf3::sha256(abc) ==
                   "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
               "SHA256 known vector");

        expect(patch::release_resource_count() == 36, "Expected all 36 EBX release resources");
        expect(patch::release_archive_count() == 10, "Expected 10 Data/cas_XX.cas archive specs");
        expect(rt::hash_rule_count() == 36, "Expected exact 36-entry SHA1 whitelist");

        std::size_t total_scalar_edits = 0;
        for (std::size_t i = 0; i < patch::release_resource_count(); ++i) {
            const auto& spec = patch::release_resources()[i];
            const auto& rule = rt::hash_rules()[i];
            const auto mod = bf3::unhex(spec.patched_sha1);
            const auto cat = bf3::unhex(spec.catalog_sha1);
            expect(mod.size() == 20 && cat.size() == 20, "Invalid SHA1 hex in release spec");
            expect(!std::memcmp(mod.data(), rule.modified, 20) &&
                       !std::memcmp(cat.data(), rule.original, 20) &&
                       !std::strcmp(spec.kind, rule.name),
                   "Runtime SHA1 whitelist drift against release_1776553.cpp");
            expect(spec.edits != nullptr && spec.edit_count > 0, "Missing EBX scalar edits");
            total_scalar_edits += spec.edit_count;
        }
        expect(total_scalar_edits == 109, "Expected all 109 campaign/input EBX scalar edits");

        rejects([&] { patch::patch_prompt_widgets(abc); }, "Malformed GFx accepted");
        rejects([&] { rt::apply_scalar_edits(patch::release_resources()[0], abc); },
                "Wrong original EBX resource accepted");
        expect(rt::make_prompt_movie(abc.data(), abc.size(), rt::PromptStyle::Xbox360).bytes.empty(),
               "Non-matching GFx buffer should pass through");

        std::cout << "Patch specification tests passed: 36 EBX resources, 109 scalar edits, "
                     "1-to-1 SHA1 whitelist and GFx guards verified.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
