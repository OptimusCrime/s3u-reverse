// CTextSurface: a bitmap with 1 bit per pixel that the system's text drawing renders into; the drawer then copies the
// set bits onto the screen (text_panels.cpp).

#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/call.h"
#include "game/graphics/text_surface.h"
#include "msvc6/format.h"
#include "msvc6/virtual_class.h"

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/drawing.h"
#include "system/program.h"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>

namespace s3re::game {

namespace {

// Source lines of the VERIFY checks (Dirk\Text.cpp).
constexpr std::uint32_t kLineCreateDc = 0xa7;
constexpr std::uint32_t kLineSelectBitmap = 0xa9;
constexpr std::uint32_t kLineBkMode = 0xaa;
constexpr std::uint32_t kLineBkColor = 0xab;
constexpr std::uint32_t kLineTextColor = 0xac;
constexpr std::uint32_t kLineSelectFont = 0xae;
constexpr std::uint32_t kLineDeleteDc = 0xb1;
constexpr std::uint32_t kLineGdiFlush = 0xd4;

// Text flags of the callers and the DrawTextA format bits they become.
constexpr std::uint32_t kFlagCenter = 0x01;
constexpr std::uint32_t kFlagRight = 0x04;
constexpr std::uint32_t kFlagVCenter = 0x08;
constexpr std::uint32_t kFlagBottom = 0x20;
constexpr std::uint32_t kFlagSingleLine = 0x40;
constexpr std::uint32_t kDtCenter = 0x01;
constexpr std::uint32_t kDtRight = 0x02;
constexpr std::uint32_t kDtVCenter = 0x04;
constexpr std::uint32_t kDtBottom = 0x08;
constexpr std::uint32_t kDtWordBreak = 0x10;
constexpr std::uint32_t kDtSingleLine = 0x20;

constexpr std::int32_t kOpaque = 2;                // SetBkMode's OPAQUE
constexpr std::uint32_t kBlack = 0x000000;         // RGB(0, 0, 0)
constexpr std::uint32_t kWhite = 0xffffff;         // RGB(255, 255, 255) (a colour, raw-ok)
constexpr std::uint32_t kClrInvalid = 0xffffffff;  // CLR_INVALID

constexpr std::size_t kFormatBuffer = 4096;

constexpr std::uint32_t kLineDefaultFont = 0x73;
constexpr std::uint32_t kLineGetDc = 0x4c;
constexpr std::uint32_t kLineCreateBitmap = 0x4f;
constexpr std::uint32_t kDibRgbColours = 0;  // DIB_RGB_COLORS
constexpr std::int32_t kBitsPerDword = 32;

struct OneBitInfo {      // BITMAPINFO with a two-colour table
    std::uint32_t size;  // +0x00 sizeof(BITMAPINFOHEADER) = 40
    std::int32_t width;
    std::int32_t height;  // negative: top-down
    std::uint16_t planes;
    std::uint16_t bit_count;
    std::uint32_t compression;
    std::uint32_t size_image;
    std::int32_t x_pels_per_meter;
    std::int32_t y_pels_per_meter;
    std::uint32_t colours_used;
    std::uint32_t colours_important;
    std::uint8_t colours[2][4];  // +0x28 RGBQUAD black, white
};
static_assert(sizeof(OneBitInfo) == 48);
constexpr std::int32_t kDefaultGuiFont = 17;     // GetStockObject's DEFAULT_GUI_FONT
constexpr std::int32_t kBoldWeight = 700;        // FW_BOLD
constexpr std::uint8_t kShiftJisCharset = 0x80;  // SHIFTJIS_CHARSET
constexpr std::uint8_t kDefaultCharset = 1;      // DEFAULT_CHARSET
constexpr std::uint32_t kJapanese = 7;           // GameConfig::Dword28 for the Japanese version (probably)

struct LogFont {          // LOGFONTA
    std::int32_t height;  // +0x00
    std::int32_t width;
    std::int32_t escapement;
    std::int32_t orientation;
    std::int32_t weight;  // +0x10
    std::uint8_t italic;  // +0x14
    std::uint8_t underline;
    std::uint8_t strike_out;
    std::uint8_t charset;  // +0x17
    std::uint8_t out_precision;
    std::uint8_t clip_precision;
    std::uint8_t quality;
    std::uint8_t pitch_and_family;
    char face[32];  // +0x1c
};
static_assert(sizeof(LogFont) == 60);

// VERIFY failed: Win32::ThrowWin32Error with an empty message (see the
// header) and the current GetLastError(). Never returns.
void ThrowVerify(const char* expression, std::uint32_t line) {
    std::string message;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, texts::kTextFile, line, error, &message);
}

std::uint32_t DrawTextFormat(std::uint32_t flags) {
    std::uint32_t format = 0;
    if ((flags & kFlagCenter) != 0) {
        format = kDtCenter;
    }
    if ((flags & kFlagRight) != 0) {
        format |= kDtRight;
    }
    if ((flags & kFlagVCenter) != 0) {
        format |= kDtVCenter;
    }
    if ((flags & kFlagBottom) != 0) {
        format |= kDtBottom;
    }
    format |= (flags & kFlagSingleLine) != 0 ? kDtSingleLine : kDtWordBreak;
    return format;
}

// vFonts[font] (0x4a8601..0x4a8628).
void* FontHandle(CTextSurface* surface, std::int32_t font) { return surface->fonts.ValueOf(font); }

}  // namespace

S3RE_METHOD(0x004a77c0, CTextSurface::CTextSurface);

// Constructor of the text surface (no bitmap yet, an empty font dictionary).
CTextSurface::CTextSurface() {
    bitmap = nullptr;
    bits = nullptr;
    pitch = 0;
    busy = 0;
}

S3RE_METHOD(0x004a7860, CTextSurface::~CTextSurface);

// Destructor of the text surface (frees the bitmap and the fonts).
CTextSurface::~CTextSurface() noexcept(false) {
    if (bitmap != nullptr) {
        DestroyBitmapAndFonts();
    }
}

S3RE_METHOD(0x004a7d30, CTextSurface::DestroyBitmapAndFonts);

// Deletes the surface's bitmap and every font it created, and empties the font dictionary.
void CTextSurface::DestroyBitmapAndFonts() {
    CTextSurface* const surface = this;
    DropDrawingObject(surface->bitmap);
    surface->bitmap = nullptr;
    for (const auto& [id, font] : surface->fonts) {
        DropDrawingObject(font);
    }
    surface->fonts.Clear();
}

S3RE_FUNCTION(0x004a8a20, CTextSurface_DrawWideText);

// DrawText for a wide (16-bit) string, e.g. a chat message.
TextRect* CTextSurface_DrawWideText(CTextSurface* self, TextRect* result, std::int32_t font, const TextRect* rect,
                                    std::uint32_t flags, const std::u16string* text) {
    const std::string narrow = WideToNarrowString(*text);
    TextRect drawn;
    const TextRect* const area = CTextSurface_DrawText(self, &drawn, font, rect, flags, &narrow);
    *result = *area;
    return result;
}

S3RE_METHOD(0x004a78f0, CTextSurface::Create);

// Creates the surface's bitmap for the screen size (called when the drawer creates its surfaces).
void CTextSurface::Create(std::int32_t width, std::int32_t height) {
    CTextSurface* const surface = this;
    OneBitInfo info{};
    info.size = 40;
    info.width = width;
    info.height = -height;
    info.planes = 1;
    info.bit_count = 1;
    info.colours[1][0] = 0xff;
    info.colours[1][1] = 0xff;
    info.colours[1][2] = 0xff;
    void* const dc = ScreenDeviceContext(nullptr);
    if (dc == nullptr) {
        ThrowVerify(texts::kDcNotNull, kLineGetDc);
    }
    surface->bitmap =
        NewDrawingPicture(dc, &info, kDibRgbColours, framework::UntypedOutArgument(&surface->bits), nullptr, 0);
    if (surface->bitmap == nullptr) {
        ThrowVerify(texts::kBitmapNotNull, kLineCreateBitmap);
    }
    ReleaseScreenDeviceContext(nullptr, dc);
    std::int32_t dwords = width / kBitsPerDword;
    if (width % kBitsPerDword != 0) {
        ++dwords;
    }
    surface->pitch = static_cast<std::uint32_t>(dwords) * 4;
}

S3RE_METHOD(0x004a7df0, CTextSurface::AddFont);

// Creates one of the surface's fonts (face, height, bold, italic) and files it under its id; the drawer sets up its
// panel fonts with it.
void CTextSurface::AddFont(std::int32_t font, const std::string* face, std::int32_t height, std::uint32_t bold,
                           std::uint32_t italic) {
    void* const defaultFont = SystemDrawingObject(kDefaultGuiFont);
    if (defaultFont == nullptr) {
        ThrowVerify(texts::kDefaultFontNotNull, kLineDefaultFont);
    }
    LogFont logFont;
    std::memset(&logFont, 0, sizeof(logFont));
    // unbounded, as the original
    std::strcpy(logFont.face, face->c_str());
    const std::uint32_t language = g_config->Dword28();
    logFont.height = height;
    logFont.charset = language == kJapanese ? kShiftJisCharset : kDefaultCharset;
    if (static_cast<std::uint8_t>(bold) != 0) {
        logFont.weight = kBoldWeight;
    }
    logFont.italic = static_cast<std::uint8_t>(italic);
    void* created = NewFontLike(&logFont);
    if (created == nullptr) {
        created = defaultFont;
    }
    // A failed insert (null) makes the original write to address 0.
    fonts.ValueOf(font) = static_cast<SystemFont*>(created);
}

S3RE_METHOD(0x004a8bd0, CTextSurface::Lock);

// Gives the panel text code the surface's pixels after GDI has finished drawing into them (GdiFlush), and marks the
// surface busy.
std::uint8_t* CTextSurface::Lock() {
    if (FinishDrawing() == 0) {
        ThrowVerify(texts::kGdiFlush, kLineGdiFlush);
    }
    CTextSurface* const surface = this;
    std::uint8_t* const bits = surface->bits;
    surface->busy = 1;
    return bits;
}

S3RE_METHOD(0x004a8e00, CTextSurface::Unlock);

// Ends a Lock (the panel text code is done with the pixels).
void CTextSurface::Unlock() { busy = 0; }

S3RE_FUNCTION(0x004a8090, CTextSurface_DrawText);

// Renders a text with one of the surface's fonts into a rectangle of the 1-bit surface (white on black) and tells the
// caller how high the text came out.
TextRect* CTextSurface_DrawText(CTextSurface* self, TextRect* result, std::int32_t font, const TextRect* rect,
                                std::uint32_t flags, const std::string* text) {
    CTextSurface* const surface = self;
    TextRect area = *rect;
    surface->busy = 1;
    const std::uint32_t format = DrawTextFormat(flags);

    void* const dc = NewDeviceContext(nullptr);
    if (dc == nullptr) {
        ThrowVerify(texts::kDcNotNull, kLineCreateDc);
    }
    if (UseForDrawing(dc, surface->bitmap) == nullptr) {
        ThrowVerify(texts::kSelectBitmap, kLineSelectBitmap);
    }
    if (SetPaperMode(dc, kOpaque) == 0) {
        ThrowVerify(texts::kSetBkModeOpaque, kLineBkMode);
    }
    if (SetPaperColour(dc, kBlack) == kClrInvalid) {
        ThrowVerify(texts::kSetBkColorBlack, kLineBkColor);
    }
    if (SetTextColour(dc, kWhite) == kClrInvalid) {
        ThrowVerify(texts::kSetTextColorWhite, kLineTextColor);
    }
    void* const fontHandle = FontHandle(surface, font);
    if (UseForDrawing(dc, fontHandle) == nullptr) {
        ThrowVerify(texts::kSelectFont, kLineSelectFont);
    }
    const char* const characters = text->c_str();
    const std::int32_t height = DrawTextInside(dc, characters, static_cast<std::int32_t>(text->size()), &area, format);
    if (DropDeviceContext(dc) == 0) {
        ThrowVerify(texts::kDeleteDc, kLineDeleteDc);
    }
    surface->busy = 0;
    result->left = area.left;
    result->top = area.top;
    result->right = area.right;
    result->bottom = area.top + height;
    return result;
}

S3RE_FUNCTION(0x004a87d0, CTextSurface_DrawTextF);

// DrawText with a printf-style text (the panels pass their texts as the format, with or without arguments).
TextRect* CTextSurface_DrawTextF(CTextSurface* self, TextRect* result, std::int32_t font, const TextRect* rect,
                                 std::uint32_t flags, const char* format, ...) {
    char buffer[kFormatBuffer];
    va_list args;
    va_start(args, format);
    msvc6::FormatText(buffer, format, args);
    va_end(args);

    const std::string text = buffer;
    TextRect drawn;
    const TextRect* const area = CTextSurface_DrawText(self, &drawn, font, rect, flags, &text);
    *result = *area;
    return result;
}

}  // namespace s3re::game
