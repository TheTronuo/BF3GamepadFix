#include "bf3/runtime/prompt_movie.hpp"
#include "bf3/hash.hpp"
#include <stdexcept>

namespace bf3::runtime {
patch::PromptLibrary make_prompt_movie(const std::uint8_t* bytes, std::size_t size,
                                       PromptStyle style) {
    if (!bytes || size != stock_movie_size || sha256(bytes, size) != stock_movie_sha256)
        return {};
    auto xbox = patch::patch_prompt_widgets(Bytes(bytes, bytes + size));
    if (sha256(xbox.bytes) != xbox_movie_sha256)
        throw std::runtime_error("Xbox widget output digest mismatch");
    if (style == PromptStyle::Xbox360)
        return xbox;
    auto ps3 = patch::switch_prompt_widgets_to_ps3(xbox.bytes);
    if (sha256(ps3.bytes) != ps3_movie_sha256)
        throw std::runtime_error("PS3 widget output digest mismatch");
    return ps3;
}
} // namespace bf3::runtime
