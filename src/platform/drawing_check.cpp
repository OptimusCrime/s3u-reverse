// Compares our text drawing (portable/system/drawing.cpp, drawing_texts.cpp) with Windows' GDI: the same
// calls with random texts, fonts, formats and rectangles, then every pixel, every result.
// Only on Windows; a program of its own (portable_drawing_check.exe, tools/build_clang.py
// --portable builds it). Exit code 0 when at most 1 case in 200 differs. Known (2026-12-25,
// 9 of 12,000): the number of lines when a word is wider than the rectangle, and one column
// of the background of a few bold Times New Roman texts.
//
// This file has no Windows header (our functions' declarations take plain types), so Windows'
// functions are fetched by name.

#include "system/drawing.h"
#include "system/fonts.h"
#include "system/geometry.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <utility>
#include <vector>

// From drawing_check_windows.cpp, with Windows' headers.
void* WindowsFunction(const char* name);

namespace {

using namespace s3re;

template <typename Fn>
struct Pair {
    Fn* ours;
    Fn* theirs;
};
template <typename Fn>
Pair<Fn> Both(Fn* ours, const char* name) {
    return {ours, reinterpret_cast<Fn*>(WindowsFunction(name))};
}

// Ours, and Windows' of the same work.
const Pair kNewDeviceContext = Both(&NewDeviceContext, "CreateCompatibleDC");
const Pair kNewDrawingPicture = Both(&NewDrawingPicture, "CreateDIBSection");
const Pair kUseForDrawing = Both(&UseForDrawing, "SelectObject");
const Pair kNewFontLike = Both(&NewFontLike, "CreateFontIndirectA");
const Pair kSetTextColour = Both(&SetTextColour, "SetTextColor");
const Pair kSetPaperColour = Both(&SetPaperColour, "SetBkColor");
const Pair kSetPaperMode = Both(&SetPaperMode, "SetBkMode");
const Pair kNewDrawingArea = Both(&NewDrawingArea, "CreateRectRgn");
const Pair kDrawOnlyInside = Both(&DrawOnlyInside, "SelectClipRgn");
const Pair kDropDrawingObject = Both(&DropDrawingObject, "DeleteObject");
const Pair kDrawTextInside = Both(&DrawTextInside, "DrawTextA");
const Pair kDrawTextAt = Both(&DrawTextAt, "TextOutA");
const Pair kMeasureTextThatFits = Both(&MeasureTextThatFits, "GetTextExtentExPointA");
const Pair kMeasureFont = Both(&MeasureFont, "GetTextMetricsA");
const Pair kFinishDrawing = Both(&FinishDrawing, "GdiFlush");
const Pair kDropDeviceContext = Both(&DropDeviceContext, "DeleteDC");

struct Case {
    FontDescription font{};
    int bits = 16;
    std::string text;
    PixelRect rect{};
    std::uint32_t format = 0;
    std::uint32_t colour = 0;
    int mode = 1;
    int kind = 0;
    bool clipped = false;
    PixelRect clip{};
};

constexpr int kWidth = 256;
constexpr int kHeight = 96;

// NewDrawingPicture's description: Windows' BITMAPINFOHEADER and three masks.
struct Info {
    std::uint32_t bytes;
    std::int32_t width;
    std::int32_t height;
    std::uint16_t planes;
    std::uint16_t bits;
    std::uint32_t compression;
    std::uint32_t unused[5];
    std::uint32_t masks[3];
};
constexpr std::uint32_t kHeaderBytes = 40;
static_assert(sizeof(Info) == kHeaderBytes + 12);
constexpr std::uint32_t kColourMasks = 3;
constexpr std::uint32_t kRealColours = 0;

struct Result {
    int value = 0;
    PixelRect rect{};
    PixelSize size{};
    FontMetrics metrics{};
    std::vector<int> widths;
    std::vector<std::uint8_t> pixels;
};

Result Run(const Case& c, bool ours) {
    const auto pick = [&](auto pair) { return ours ? pair.ours : pair.theirs; };
    Result result;
    void* const dc = pick(kNewDeviceContext)(nullptr);
    Info info{};
    info.bytes = kHeaderBytes;
    info.width = kWidth;
    info.height = -kHeight;
    info.planes = 1;
    info.bits = static_cast<std::uint16_t>(c.bits);
    if (c.bits == 16) {
        info.compression = kColourMasks;
        info.masks[0] = 0xf800;
        info.masks[1] = 0x07e0;
        info.masks[2] = 0x001f;
    } else {
        info.masks[1] = 0xffffff;  // raw-ok: white
    }
    void* bits = nullptr;
    void* const bitmap = pick(kNewDrawingPicture)(dc, &info, kRealColours, &bits, nullptr, 0);
    const std::size_t bytes = static_cast<std::size_t>(kWidth * c.bits / 8 * kHeight);
    std::mt19937 noise(7);
    for (std::size_t k = 0; k < bytes; ++k) {
        static_cast<std::uint8_t*>(bits)[k] = c.bits == 1 ? 0 : static_cast<std::uint8_t>(noise());
    }
    void* const oldBitmap = pick(kUseForDrawing)(dc, bitmap);
    void* const font = pick(kNewFontLike)(&c.font);
    void* const oldFont = pick(kUseForDrawing)(dc, font);
    pick(kSetTextColour)(dc, c.colour);
    pick(kSetPaperColour)(dc, 0);
    pick(kSetPaperMode)(dc, c.mode);
    if (c.clipped) {
        void* const region = pick(kNewDrawingArea)(c.clip.left, c.clip.top, c.clip.right, c.clip.bottom);
        pick(kDrawOnlyInside)(dc, region);
        pick(kDropDrawingObject)(region);
    }
    const int length = static_cast<int>(c.text.size());
    result.rect = c.rect;
    if (c.kind == 0) {
        result.value = pick(kDrawTextInside)(dc, c.text.c_str(), length, &result.rect, c.format);
    } else if (c.kind == 1) {
        result.value = pick(kDrawTextAt)(dc, c.rect.left, c.rect.top, c.text.c_str(), length);
    } else {
        result.widths.resize(c.text.size() + 1);
        pick(kMeasureTextThatFits)(dc, c.text.c_str(), length, c.rect.right, &result.value, result.widths.data(),
                                   &result.size);
        result.widths.resize(static_cast<std::size_t>(result.value));  // (the rest is left alone)
    }
    pick(kMeasureFont)(dc, &result.metrics);
    pick(kFinishDrawing)();
    result.pixels.assign(static_cast<std::uint8_t*>(bits), static_cast<std::uint8_t*>(bits) + bytes);
    pick(kUseForDrawing)(dc, oldFont);
    pick(kUseForDrawing)(dc, oldBitmap);
    pick(kDropDrawingObject)(font);
    pick(kDropDrawingObject)(bitmap);
    pick(kDropDeviceContext)(dc);
    return result;
}

}  // namespace

// Arguments: how many cases (3000), how many of the different ones to print (30).
int main(int count, char** arguments) {
    const int cases = count > 1 ? std::atoi(arguments[1]) : 3000;
    std::mt19937 random(20261225);
    const auto below = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    static constexpr const char* kFaces[] = {"MS Sans Serif", "Arial", "Times New Roman", "", "No Such Font"};
    static constexpr const char* kWords[] = {"Settlers", "a",      "of",   "Load Game", "Fischerh\xfctte",
                                             "&File",    "A && B", "1999", "WWW",       "ill",
                                             "-",        "(x)",    "\r\n", "\n",        "\n\n",
                                             "  ",       " ",      " "};
    int failures = 0;
    int failed[3] = {};
    std::vector<std::pair<std::size_t, std::string>> shown;
    for (int k = 0; k < cases; ++k) {
        Case c;
        const int face = below(10);
        std::strcpy(c.font.face, kFaces[face < 6 ? 0 : face - 5]);
        c.font.height = below(3) == 0 ? -(8 + below(16)) : 10 + below(20);
        c.font.weight = below(2) * 700;
        // (Not slanted: the game never does that, and the background's width differs.)
        c.font.underline = static_cast<std::uint8_t>(below(8) == 0);
        c.font.char_set = 1;
        c.font.quality = 3;  // (without soft edges: those are the system's own affair)
        c.bits = below(2) != 0 ? 16 : 1;
        for (int n = below(12); n >= 0; --n) {
            c.text += kWords[below(18)];
            if (below(3) != 0) {
                c.text += ' ';
            }
        }
        c.rect = {below(40), below(30), 0, 0};
        c.rect.right = c.rect.left + 110 + below(110);  // (narrower than one word: not the same in all cases)
        c.rect.bottom = c.rect.top + below(70);
        static constexpr std::uint32_t kAcross[] = {0, 1, 2};
        static constexpr std::uint32_t kLines[] = {0, 0x10, 0x20, 0x24, 0x28, 0x410, 0x400, 0x430};
        c.format = kAcross[below(3)] | kLines[below(8)] | (below(4) == 0 ? 0x100u : 0) | (below(3) == 0 ? 0x800u : 0);
        c.colour = c.bits == 1 ? 0xffffff : random() & 0xffffff;
        c.mode = 1 + below(2);
        c.kind = below(3) < 2 ? 0 : 1 + below(2);
        c.clipped = below(4) == 0;
        c.clip = {below(100), below(30), 100 + below(100), 30 + below(60)};
        // A line break in a text of one line is drawn as whatever the font has for it: the
        // game never does that.
        if (c.kind != 0 || (c.format & 0x20) != 0) {
            for (std::size_t at; (at = c.text.find_first_of("\r\n")) != std::string::npos;) {
                c.text.erase(at, 1);
            }
        }
        if (c.kind == 2 && c.text.empty()) {
            continue;
        }
        const Result ours = Run(c, true);
        const Result theirs = Run(c, false);
        const auto same = [](const auto& a, const auto& b) { return std::memcmp(&a, &b, sizeof(a)) == 0; };
        std::string what;
        if (ours.value != theirs.value) {
            what += " result " + std::to_string(ours.value) + "/" + std::to_string(theirs.value);
        }
        if (!same(ours.rect, theirs.rect)) {
            what += " rectangle " + std::to_string(ours.rect.right) + "," + std::to_string(ours.rect.bottom) + "/" +
                    std::to_string(theirs.rect.right) + "," + std::to_string(theirs.rect.bottom);
        }
        if (!same(ours.size, theirs.size) || ours.widths != theirs.widths) {
            what += " widths";
        }
        if (ours.metrics.height != theirs.metrics.height ||
            ours.metrics.average_width != theirs.metrics.average_width) {
            what += " metrics";
        }
        int pixels = 0;
        for (std::size_t b = 0; b < ours.pixels.size(); ++b) {
            pixels += ours.pixels[b] != theirs.pixels[b];
        }
        if (pixels != 0) {
            what += " pixels(" + std::to_string(pixels) + ")";
        }
        if (what.empty()) {
            continue;
        }
        ++failed[c.kind];
        ++failures;
        {
            std::string text;
            for (const char ch : c.text) {
                text += ch == '\n' ? std::string("\\n") : ch == '\r' ? std::string("\\r") : std::string(1, ch);
            }
            char line[1000];
            std::snprintf(line, sizeof(line),
                          "case %d kind %d %d-bit '%s' %ld%s%s%s format %x mode %d rect %ld,%ld,%ld,%ld%s: '%s':%s\n",
                          k, c.kind, c.bits, c.font.face, static_cast<long>(c.font.height),
                          c.font.weight != 0 ? " bold" : "", c.font.italic != 0 ? " italic" : "",
                          c.font.underline != 0 ? " underlined" : "", c.format, c.mode, static_cast<long>(c.rect.left),
                          static_cast<long>(c.rect.top), static_cast<long>(c.rect.right),
                          static_cast<long>(c.rect.bottom), c.clipped ? " clipped" : "", text.c_str(), what.c_str());
            shown.emplace_back(c.text.size(), line);
        }
    }
    std::sort(shown.begin(), shown.end());  // the simplest first
    const std::size_t most = count > 2 ? static_cast<std::size_t>(std::atoi(arguments[2])) : 30;
    for (std::size_t k = 0; k < shown.size() && k < most; ++k) {
        std::fputs(shown[k].second.c_str(), stdout);
    }
    std::printf("%d of %d cases differ (DrawText %d, TextOut %d, extents %d)\n", failures, cases, failed[0], failed[1],
                failed[2]);
    return failures * 200 <= cases ? 0 : 1;
}
