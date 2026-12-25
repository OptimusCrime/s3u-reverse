// Compares our text drawing (portable/windows_drawing.cpp) with Windows' GDI: the same
// calls with random texts, fonts, formats and rectangles, then every pixel, every result.
// Only on Windows; a program of its own (portable_drawing_check.exe, tools/build_clang.py
// --portable builds it). Exit code 0 when at most 1 case in 200 differs. Known (2026-12-25,
// 9 of 12,000): the number of lines when a word is wider than the rectangle, and one column
// of the background of a few bold Times New Roman texts.
//
// Our functions have the names of Windows', so Windows' are fetched by name.

#include "windows.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <utility>
#include <vector>


// From drawing_check_windows.cpp, with Windows' headers.
void* WindowsFunction(const char* name);

void SetLastError(DWORD) {}  // (of portable/windows_system.cpp, which isn't here)

namespace {

template <typename Fn>
struct Pair {
    Fn* ours;
    Fn* theirs;
};
template <typename Fn>
Pair<Fn> Both(Fn* ours, const char* name) {
    return {ours, reinterpret_cast<Fn*>(WindowsFunction(name))};
}
#define BOTH(name) Both(&name, #name)

struct Side {
    HDC dc;
    HFONT font;
    std::uint8_t* bits;
};

struct Case {
    LOGFONTA font{};
    int bits = 16;
    std::string text;
    RECT rect{};
    UINT format = 0;
    COLORREF colour = 0;
    int mode = 1;
    int kind = 0;
    bool clipped = false;
    RECT clip{};
};

constexpr int kWidth = 256;
constexpr int kHeight = 96;

struct Info {
    BITMAPINFOHEADER header;
    DWORD masks[3];
};

struct Result {
    int value = 0;
    RECT rect{};
    SIZE size{};
    TEXTMETRICA metrics{};
    std::vector<int> widths;
    std::vector<std::uint8_t> pixels;
};

Result Run(const Case& c, bool ours) {
    const auto pick = [&](auto pair) { return ours ? pair.ours : pair.theirs; };
    Result result;
    const HDC dc = pick(BOTH(CreateCompatibleDC))(nullptr);
    Info info{};
    info.header.biSize = sizeof(info.header);
    info.header.biWidth = kWidth;
    info.header.biHeight = -kHeight;
    info.header.biPlanes = 1;
    info.header.biBitCount = static_cast<WORD>(c.bits);
    if (c.bits == 16) {
        info.header.biCompression = BI_BITFIELDS;
        info.masks[0] = 0xf800;
        info.masks[1] = 0x07e0;
        info.masks[2] = 0x001f;
    } else {
        info.masks[1] = 0xffffff;  // raw-ok: white
    }
    void* bits = nullptr;
    const HBITMAP bitmap = pick(BOTH(CreateDIBSection))(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const std::size_t bytes = static_cast<std::size_t>(kWidth * c.bits / 8 * kHeight);
    std::mt19937 noise(7);
    for (std::size_t k = 0; k < bytes; ++k) {
        static_cast<std::uint8_t*>(bits)[k] = c.bits == 1 ? 0 : static_cast<std::uint8_t>(noise());
    }
    const HGDIOBJ oldBitmap = pick(BOTH(SelectObject))(dc, bitmap);
    const HFONT font = pick(BOTH(CreateFontIndirectA))(&c.font);
    const HGDIOBJ oldFont = pick(BOTH(SelectObject))(dc, font);
    pick(BOTH(SetTextColor))(dc, c.colour);
    pick(BOTH(SetBkColor))(dc, 0);
    pick(BOTH(SetBkMode))(dc, c.mode);
    if (c.clipped) {
        const HRGN region = pick(BOTH(CreateRectRgn))(c.clip.left, c.clip.top, c.clip.right, c.clip.bottom);
        pick(BOTH(SelectClipRgn))(dc, region);
        pick(BOTH(DeleteObject))(region);
    }
    const int length = static_cast<int>(c.text.size());
    result.rect = c.rect;
    if (c.kind == 0) {
        result.value = pick(BOTH(DrawTextA))(dc, c.text.c_str(), length, &result.rect, c.format);
    } else if (c.kind == 1) {
        result.value = pick(BOTH(TextOutA))(dc, c.rect.left, c.rect.top, c.text.c_str(), length);
    } else {
        result.widths.resize(c.text.size() + 1);
        pick(BOTH(GetTextExtentExPointA))(dc, c.text.c_str(), length, c.rect.right, &result.value,
                                          result.widths.data(), &result.size);
        result.widths.resize(static_cast<std::size_t>(result.value));  // (the rest is left alone)
    }
    pick(BOTH(GetTextMetricsA))(dc, &result.metrics);
    pick(BOTH(GdiFlush))();
    result.pixels.assign(static_cast<std::uint8_t*>(bits), static_cast<std::uint8_t*>(bits) + bytes);
    pick(BOTH(SelectObject))(dc, oldFont);
    pick(BOTH(SelectObject))(dc, oldBitmap);
    pick(BOTH(DeleteObject))(font);
    pick(BOTH(DeleteObject))(bitmap);
    pick(BOTH(DeleteDC))(dc);
    return result;
}

}  // namespace

int main(int count, char** arguments) {
    const int cases = count > 1 ? std::atoi(arguments[1]) : 3000;
    std::mt19937 random(20261225);
    const auto below = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    static constexpr const char* kFaces[] = {"MS Sans Serif", "Arial", "Times New Roman", "", "No Such Font"};
    static constexpr const char* kWords[] = {"Settlers", "a", "of", "Load Game", "Fischerh\xfctte", "&File", "A && B",
                                             "1999", "WWW", "ill", "-", "(x)", "\r\n", "\n", "\n\n", "  ", " ", " "};
    int failures = 0;
    int failed[3] = {};
    std::vector<std::pair<std::size_t, std::string>> shown;
    for (int k = 0; k < cases; ++k) {
        Case c;
        const int face = below(10);
        std::strcpy(c.font.lfFaceName, kFaces[face < 6 ? 0 : face - 5]);
        c.font.lfHeight = below(3) == 0 ? -(8 + below(16)) : 10 + below(20);
        c.font.lfWeight = below(2) * 700;
        // (Not slanted: the game never does that, and the background's width differs.)
        c.font.lfUnderline = static_cast<BYTE>(below(8) == 0);
        c.font.lfCharSet = 1;
        c.font.lfQuality = 3;  // (without soft edges: those are the system's own affair)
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
        static constexpr UINT kAcross[] = {0, 1, 2};
        static constexpr UINT kLines[] = {0, 0x10, 0x20, 0x24, 0x28, 0x410, 0x400, 0x430};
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
        if (ours.value != theirs.value) what += " result " + std::to_string(ours.value) + "/" + std::to_string(theirs.value);
        if (!same(ours.rect, theirs.rect)) what += " rectangle " + std::to_string(ours.rect.right) + "," + std::to_string(ours.rect.bottom) + "/" + std::to_string(theirs.rect.right) + "," + std::to_string(theirs.rect.bottom);
        if (!same(ours.size, theirs.size) || ours.widths != theirs.widths) what += " widths";
        if (ours.metrics.tmHeight != theirs.metrics.tmHeight || ours.metrics.tmAveCharWidth != theirs.metrics.tmAveCharWidth) what += " metrics";
        int pixels = 0;
        for (std::size_t b = 0; b < ours.pixels.size(); ++b) {
            pixels += ours.pixels[b] != theirs.pixels[b];
        }
        if (pixels != 0) what += " pixels(" + std::to_string(pixels) + ")";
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
            std::snprintf(line, sizeof(line), "case %d kind %d %d-bit '%s' %ld%s%s%s format %x mode %d rect %ld,%ld,%ld,%ld%s: '%s':%s\n", k, c.kind,
                        c.bits, c.font.lfFaceName, static_cast<long>(c.font.lfHeight), c.font.lfWeight != 0 ? " bold" : "",
                        c.font.lfItalic != 0 ? " italic" : "", c.font.lfUnderline != 0 ? " underlined" : "", c.format,
                        c.mode, static_cast<long>(c.rect.left), static_cast<long>(c.rect.top),
                        static_cast<long>(c.rect.right), static_cast<long>(c.rect.bottom), c.clipped ? " clipped" : "",
                        text.c_str(), what.c_str());
            shown.emplace_back(c.text.size(), line);
        }
    }
    std::sort(shown.begin(), shown.end());  // the simplest first
    for (std::size_t k = 0; k < shown.size() && k < 30; ++k) {
        std::fputs(shown[k].second.c_str(), stdout);
    }
    std::printf("%d of %d cases differ (DrawText %d, TextOut %d, extents %d)\n", failures, cases, failed[0], failed[1],
                failed[2]);
    return failures * 200 <= cases ? 0 : 1;
}
