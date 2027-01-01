#pragma once

// A font whose letters are all 10 pixels wide, for the menus' controls.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "portable/system/drawing_parts.h"
#include "tests/own_surface.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace s3re::game {

inline constexpr int kLetterWidth = 10;
inline constexpr int kLetterHeight = 12;
inline constexpr int kLineSpace = 2;
inline constexpr int kLineHeight = kLetterHeight + kLineSpace;

// Draws nothing; every letter is as wide as the others.
class FixedWidths : public platform::Font {
public:
    FixedWidths() { glyph_.advance = kLetterWidth; }
    std::string Name() const override { return "Fixed"; }
    const platform::FontMetrics& Metrics() const override { return metrics_; }
    const platform::Glyph& Shape(unsigned char /*character*/, bool /*smooth*/) override { return glyph_; }
    int PairSpace(unsigned char /*first*/, unsigned char /*second*/) const override { return 0; }

private:
    platform::Glyph glyph_;
    platform::FontMetrics metrics_{kLetterHeight, kLetterHeight - 3, 3, kLineSpace, kLetterWidth,
                                   kLetterWidth,  kLetterHeight - 1, 1, 0};
};

// The controls of the dialogs measure their texts with this font.
class FixedFontTest : public testing::Test {
protected:
    FixedFontTest() {
        GivePixels(&surface_, 64, 64);
        g_dialogSurface = &surface_;
        font_.shapes = std::make_unique<FixedWidths>();
        for (void*& font : g_dialogFonts.get()) {
            font = reinterpret_cast<void*>(font_.handle);
        }
    }
    ~FixedFontTest() noexcept override {
        g_dialogSurface = nullptr;
        for (void*& font : g_dialogFonts.get()) {
            font = nullptr;
        }
    }

private:
    framework::CSurface surface_;
    portable::drawing::Font font_;
};

}  // namespace s3re::game
