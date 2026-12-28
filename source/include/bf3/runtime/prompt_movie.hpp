#pragma once

#include "bf3/patch/prompt_widgets.hpp"
#include "bf3/runtime/config.hpp"
#include <cstddef>
#include <cstdint>

namespace bf3::runtime {
inline constexpr std::size_t stock_movie_size = 662290;
inline constexpr char stock_movie_sha256[] =
    "bd87ad4d3d86caa80a1f54e5a351b067a40bbc1d1b07509b17dfe0d4cb63cb58";
inline constexpr char xbox_movie_sha256[] =
    "d98bea1f3e534fdee12cb746195236f612151998fd390bd74109eed06aa118b5";
inline constexpr char ps3_movie_sha256[] =
    "190b9b1a6a69b36d6c358350ad7ab1064759f2371718ccfd0a22af77c46796d3";

// Empty bytes means this is not the exact stock PC ActionScriptLibrary.
// Throws on malformed supported data; callers retain the original movie.
patch::PromptLibrary make_prompt_movie(const std::uint8_t* bytes, std::size_t size,
                                       PromptStyle style);
} // namespace bf3::runtime
