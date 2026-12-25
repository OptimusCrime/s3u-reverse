#pragma once

// Fonts as the original describes them to Windows and gets their
// measurements back: LOGFONTA and TEXTMETRICA
// (game/framework/windows_layouts.cpp compares the layouts).

#include <cstdint>

namespace s3re {

// The font wanted (CreateFontIndirectA).
struct FontDescription {
    std::int32_t height;
    std::int32_t width;
    std::int32_t escapement;
    std::int32_t orientation;
    std::int32_t weight;  // 400 normal, 700 bold
    std::uint8_t italic;
    std::uint8_t underline;
    std::uint8_t strike_out;
    std::uint8_t char_set;
    std::uint8_t out_precision;
    std::uint8_t clip_precision;
    std::uint8_t quality;
    std::uint8_t pitch_and_family;
    char face[32];
};

// The font there is (GetTextMetricsA), in pixels.
struct FontMetrics {
    std::int32_t height;  // ascent + descent
    std::int32_t ascent;
    std::int32_t descent;
    std::int32_t internal_leading;
    std::int32_t external_leading;  // between two lines
    std::int32_t average_width;
    std::int32_t maximum_width;
    std::int32_t weight;
    std::int32_t overhang;
    std::int32_t digitized_aspect_x;
    std::int32_t digitized_aspect_y;
    std::uint8_t first_char;
    std::uint8_t last_char;
    std::uint8_t default_char;
    std::uint8_t break_char;
    std::uint8_t italic;
    std::uint8_t underlined;
    std::uint8_t struck_out;
    std::uint8_t pitch_and_family;
    std::uint8_t char_set;
};

}  // namespace s3re
