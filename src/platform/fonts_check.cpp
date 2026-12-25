// Compares the letters of fonts_freetype.cpp with Windows' own (fonts_windows.cpp): size,
// place and every pixel, for the fonts the game uses and some others. A program of its own
// for Windows (platform_fonts_check.exe). Prints a line for each font that differs.

#include "platform/platform.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

namespace s3re::platform {
Font* OpenWindowsFont(const FontWish& wish);  // fonts_windows.cpp, under this name here
}

using namespace s3re::platform;

namespace {

void Print(const char* whose, const Glyph& glyph) {
    std::printf("  %s: advance %d, at %d,%d, %dx%d\n", whose, glyph.advance, glyph.left, glyph.top, glyph.width,
                glyph.height);
    for (int y = 0; y < glyph.height; ++y) {
        std::printf("    ");
        for (int x = 0; x < glyph.width; ++x) {
            std::printf("%c", " .:-=+*%@#"[glyph.coverage[static_cast<std::size_t>(y * glyph.width + x)] * 9 / 255]);
        }
        std::printf("\n");
    }
}

}  // namespace

// Arguments: a face, a height, "bold", "italic", "smooth" and a letter show that letter twice.
// "part" and a number from 0 to 2: a third of the fonts, for three programs side by side.
int main(int count, char** arguments) {
    FontWish one;
    bool smoothOne = false;
    unsigned char letter = 0;
    for (int k = 3; k < count; ++k) {
        one.bold = one.bold || std::strcmp(arguments[k], "bold") == 0;
        one.italic = one.italic || std::strcmp(arguments[k], "italic") == 0;
        smoothOne = smoothOne || std::strcmp(arguments[k], "smooth") == 0;
        letter = static_cast<unsigned char>(arguments[k][0]);
    }
    const int part = count == 3 && std::strcmp(arguments[1], "part") == 0 ? std::atoi(arguments[2]) : -1;
    if (count > 3) {
        one.face = arguments[1];
        one.height = std::atoi(arguments[2]);
        Print("Windows", std::unique_ptr<Font>(OpenWindowsFont(one))->Shape(letter, smoothOne));
        Print("FreeType", std::unique_ptr<Font>(OpenFont(one))->Shape(letter, smoothOne));
        return 0;
    }
    const auto start = std::chrono::steady_clock::now();
    delete OpenFont({});
    std::printf("the computer's fonts read in %lld ms\n",
                static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                           std::chrono::steady_clock::now() - start).count()));
    int fonts = 0;
    int sameFonts = 0;
    long letters = 0;
    long same = 0;
    long sharpLetters = 0;
    long sharpSame = 0;
    static constexpr const char* kFaces[] = {"MS Sans Serif", "Arial", "Times New Roman", "Microsoft Sans Serif", "Tahoma",
                                             "Courier New", "Verdana", "", "No Such Font", "Small Fonts", nullptr};
    int number = 0;
    for (const char* const face : kFaces) {
        if (part >= 0 && number++ % 3 != part) {
            continue;
        }
        for (int height = -24; height <= 40; ++height) {
            // (25: the texts at 1024 x 768)
            if ((height > -8 && height < 8) || (std::abs(height) > 20 && height % 4 != 0 && height != 25)) {
                continue;
            }
            for (int style = 0; style < 4; ++style) {
                FontWish wish;
                wish.face = face != nullptr ? face : "";
                wish.systemDefault = face == nullptr;
                wish.height = height;
                wish.bold = (style & 1) != 0;
                wish.italic = (style & 2) != 0;
                const std::unique_ptr<Font> ours(OpenFont(wish));
                const std::unique_ptr<Font> theirs(OpenWindowsFont(wish));
                const FontMetrics& a = ours->Metrics();
                const FontMetrics& b = theirs->Metrics();
                const bool metrics = std::memcmp(&a, &b, sizeof(a)) == 0;
                int wrong[2] = {};
                int advances = 0;
                std::string which;
                int pairs = 0;
                for (int smooth = 0; smooth < 2; ++smooth) {
                    for (int k = 32; k < 256; ++k) {
                        const Glyph& x = ours->Shape(static_cast<unsigned char>(k), smooth != 0);
                        const Glyph& y = theirs->Shape(static_cast<unsigned char>(k), smooth != 0);
                        advances += smooth == 0 && x.advance != y.advance ? 1 : 0;
                        const bool equal = x.advance == y.advance && x.left == y.left && x.top == y.top &&
                                           x.width == y.width && x.height == y.height && x.coverage == y.coverage;
                        wrong[smooth] += equal ? 0 : 1;
                        if (!equal && smooth == 0 && which.size() < 60) {
                            which += ' ' + (k < 127 ? std::string(1, static_cast<char>(k)) : std::to_string(k));
                        }
                        ++letters;
                        same += equal ? 1 : 0;
                        if (smooth == 0) {
                            ++sharpLetters;
                            sharpSame += equal ? 1 : 0;
                        }
                    }
                }
                constexpr int kDelete = 127;  // (a control character, no letter)
                for (int k = 32; k < 256 && style == 0; ++k) {
                    for (int n = 32; n < 256; ++n) {
                        if (k == kDelete || n == kDelete) {
                            continue;
                        }
                        pairs += ours->PairSpace(static_cast<unsigned char>(k), static_cast<unsigned char>(n)) !=
                                         theirs->PairSpace(static_cast<unsigned char>(k), static_cast<unsigned char>(n))
                                     ? 1
                                     : 0;
                    }
                }
                ++fonts;
                if (metrics && wrong[0] == 0 && pairs == 0) {
                    ++sameFonts;
                } else {
                    std::printf("%-20s %3d%s%s: letters %d (width %d), soft %d, pairs %d", wish.systemDefault ? "(default)" : face,
                                height, wish.bold ? " bold" : "", wish.italic ? " italic" : "", wrong[0], advances,
                                wrong[1], pairs);
                    if (!metrics) {
                        std::printf("; height %d/%d up %d/%d lead %d/%d average %d/%d widest %d/%d line %d+%d/%d+%d over %d/%d",
                                    a.height, b.height, a.ascent, b.ascent, a.externalLeading, b.externalLeading,
                                    a.averageWidth, b.averageWidth, a.widestWidth, b.widestWidth, a.underlineTop,
                                    a.underlineHeight, b.underlineTop, b.underlineHeight, a.overhang, b.overhang);
                    }
                    std::printf(" [%s ]\n", which.c_str());
                }
            }
        }
    }
    std::printf("%d of %d fonts the same without soft edges; letters %ld of %ld, without soft edges %ld of %ld\n", sameFonts,
                fonts, same, letters, sharpSame, sharpLetters);
    return 0;
}
