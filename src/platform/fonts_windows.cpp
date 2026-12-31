// platform.h's fonts drawn by Windows (GDI): what fonts_freetype.cpp is compared with.

#include "platform/platform.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <utility>

namespace s3re::platform {

namespace {

// Each letter is drawn by itself in white on black and copied.
class WindowsFont final : public Font {
public:
    explicit WindowsFont(const FontWish& wish) {
        if (!wish.systemDefault) {
            LOGFONTA font{};
            font.lfHeight = wish.height;
            font.lfWeight = wish.bold ? FW_BOLD : FW_DONTCARE;
            font.lfItalic = wish.italic ? 1 : 0;
            font.lfCharSet = DEFAULT_CHARSET;
            strcpy_s(font.lfFaceName, wish.face.substr(0, LF_FACESIZE - 1).c_str());
            font_ = CreateFontIndirectA(&font);
        }
        if (font_ == nullptr) {
            font_ = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        }
        dc_ = CreateCompatibleDC(nullptr);
        SelectObject(dc_, font_);
        TEXTMETRICA metrics{};
        GetTextMetricsA(dc_, &metrics);
        metrics_ = {metrics.tmHeight,       metrics.tmAscent,       metrics.tmDescent,    metrics.tmExternalLeading,
                    metrics.tmAveCharWidth, metrics.tmMaxCharWidth, metrics.tmAscent + 1, 1,
                    metrics.tmOverhang};
        FindUnderline();
    }
    ~WindowsFont() override {
        DeleteDC(dc_);
        DeleteObject(font_);
    }

    std::string Name() const override {
        char name[LF_FACESIZE] = {};
        GetTextFaceA(dc_, LF_FACESIZE, name);
        return name;
    }
    const FontMetrics& Metrics() const override { return metrics_; }

    // What DrawTextA makes of the two (GetKerningPairsA scales to the size asked for, up to a
    // pixel off in small fonts, and lists pairs of other alphabets under similar letters).
    int PairSpace(unsigned char first, unsigned char second) const override {
        const std::lock_guard guard(lock_);
        const auto [it, added] = pairs_.try_emplace({first, second});
        if (added) {
            const char text[] = {static_cast<char>(first), static_cast<char>(second)};
            SIZE apart{};
            GetTextExtentPoint32A(dc_, text, 2, &apart);
            RECT together{};
            DrawTextA(dc_, text, 2, &together, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
            it->second = static_cast<int>(together.right - apart.cx) - metrics_.overhang;
        }
        return it->second;
    }
    const Glyph& Shape(unsigned char character, bool smooth) override {
        const std::lock_guard guard(lock_);
        const auto [it, added] = shapes_[smooth ? 1 : 0].try_emplace(character);
        if (added) {
            Draw(character, smooth, &it->second);
        }
        return it->second;
    }

private:
    // Where the font's underline is: by drawing an underlined space.
    void FindUnderline() {
        LOGFONTA font{};
        GetObjectA(font_, sizeof(font), &font);
        font.lfUnderline = 1;
        const HFONT underlined = CreateFontIndirectA(&font);
        const HBITMAP bitmap = CreateBitmap(32, metrics_.height, 1, 1, nullptr);
        const HGDIOBJ bitmapBefore = SelectObject(dc_, bitmap);
        const HGDIOBJ fontBefore = SelectObject(dc_, underlined);
        PatBlt(dc_, 0, 0, 32, metrics_.height, BLACKNESS);
        SetTextColor(dc_, RGB(255, 255, 255));
        SetBkColor(dc_, RGB(0, 0, 0));
        TextOutA(dc_, 0, 0, " ", 1);
        int first = metrics_.height;
        int end = 0;
        for (int y = 0; y < metrics_.height; ++y) {
            if (GetPixel(dc_, 1, y) != 0) {
                first = (std::min)(first, y);
                end = y + 1;
            }
        }
        if (first < end) {
            metrics_.underlineTop = first;
            metrics_.underlineHeight = end - first;
        }
        SelectObject(dc_, fontBefore);
        SelectObject(dc_, bitmapBefore);
        DeleteObject(underlined);
        DeleteObject(bitmap);
    }

    void Draw(unsigned char character, bool smooth, Glyph* glyph) {
        const char text = static_cast<char>(character);
        SIZE size{};
        GetTextExtentPoint32A(dc_, &text, 1, &size);
        glyph->advance = size.cx;
        const int margin = metrics_.height;
        const int width = size.cx + 2 * margin;
        const int height = metrics_.height + 2 * margin;  // (accents may be higher than a line)
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colours[2];
        } info{};
        info.header.biSize = sizeof(info.header);
        info.header.biWidth = width;
        info.header.biHeight = -height;
        info.header.biPlanes = 1;
        info.header.biBitCount = smooth ? 32 : 1;
        info.colours[1] = {255, 255, 255, 0};
        void* memory = nullptr;
        const HBITMAP bitmap =
            CreateDIBSection(dc_, reinterpret_cast<BITMAPINFO*>(&info), DIB_RGB_COLORS, &memory, nullptr, 0);
        const HGDIOBJ before = SelectObject(dc_, bitmap);
        SetTextColor(dc_, RGB(255, 255, 255));
        SetBkColor(dc_, RGB(0, 0, 0));
        SetBkMode(dc_, TRANSPARENT);
        TextOutA(dc_, margin, margin, &text, 1);
        GdiFlush();
        const auto* const bytes = static_cast<const std::uint8_t*>(memory);
        const auto covered = [&](int x, int y) -> int {
            if (smooth) {
                const std::uint8_t* const pixel = bytes + (y * width + x) * 4;
                return (pixel[0] + pixel[1] + pixel[2]) / 3;
            }
            return (bytes[y * ((width + 31) / 32 * 4) + x / 8] & (0x80 >> (x % 8))) != 0 ? 255 : 0;
        };
        int left = width;
        int right = 0;
        int top = height;
        int bottom = 0;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (covered(x, y) != 0) {
                    left = (std::min)(left, x);
                    right = (std::max)(right, x + 1);
                    top = (std::min)(top, y);
                    bottom = (std::max)(bottom, y + 1);
                }
            }
        }
        if (left < right) {
            glyph->left = left - margin;
            glyph->top = top - margin;
            glyph->width = right - left;
            glyph->height = bottom - top;
            for (int y = top; y < bottom; ++y) {
                for (int x = left; x < right; ++x) {
                    glyph->coverage.push_back(static_cast<std::uint8_t>(covered(x, y)));
                }
            }
        }
        SelectObject(dc_, before);
        DeleteObject(bitmap);
    }

    HFONT font_ = nullptr;
    HDC dc_ = nullptr;
    FontMetrics metrics_{};
    mutable std::mutex lock_;
    mutable std::map<std::pair<unsigned char, unsigned char>, int> pairs_;
    std::map<unsigned char, Glyph> shapes_[2];
};

}  // namespace

Font* OpenFont(const FontWish& wish) { return new WindowsFont(wish); }

}  // namespace s3re::platform
