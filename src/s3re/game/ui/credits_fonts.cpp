// The credits text's fonts and drawing (Blue Byte's Credits\
// cpp_exo_text__diverses.h; libs-r11). Structures in ui/credits_text.h;
// thiscall unless noted.
//
//   0x005a1aa0 TextStyle::CreateFont(TextStyle*) stdcall: a new(4) holder
//              (+0x10), then CreateFontA(height, 0, 0, 0, bold ? 700 : 400,
//              italic, underline, 0, 0, 0, 0, NONANTIALIASED_QUALITY,
//              VARIABLE_PITCH, face); a holder that already holds a font
//              ("font nicht nochmal belegbar!", never: it was just cleared)
//              or a failed CreateFontA ("kein font?!") throws a
//              cmy::exceptions::Exception.
//   0x005a1df0 FontCache::Add(const TextStyle*) ret 4 (on the head
//              0x7e8630): a new entry (TextStyle ctor 0x5a0960, then the 6
//              dwords copied), CreateFont, linked at the front; the owner
//              pointer's release is an operator delete(0). EAX = the entry.
//   0x005a1cc0 TextStueck::Measure(HDC) ret 4: the cache entry with the same
//              font (TextStyle::SameFont 0x5a1dc0) or a new one; its holder
//              becomes the piece's; SelectObject, GetTextExtentPoint32A
//              (width, height) and GetTextMetricsA (ascent); a failed call
//              throws ("windows streikt").
//   0x005a1930 TextStueck::Draw(HDC, HGDIOBJ* current) ret 8: selects the
//              piece's font unless it is *current (then *current = it),
//              transparent background, its colour, TextOutA at (x, y).
//   0x005a1bf0 _t_Scroller::Draw(HDC, const int rect[4] {x, y, w, h}) ret 8:
//              remembers the DC's font (GetCurrentObject OBJ_FONT), shifts
//              every piece by the scroll offset (_ftol: truncation) while it
//              draws the ones overlapping the rectangle, and selects the
//              remembered font back (if any).
// EAX of Draw and Scroller::Draw is not used by their callers.

#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <excpt.h>

namespace s3re::game::credits {

namespace {

constexpr std::uintptr_t kCreateFont = 0x005a1aa0;
constexpr std::uintptr_t kFontCacheAdd = 0x005a1df0;
constexpr std::uintptr_t kSameFont = 0x005a1dc0;
constexpr std::uintptr_t kPieceDraw = 0x005a1930;
constexpr std::uintptr_t kStyleConstruct = 0x005a0960;
constexpr std::uintptr_t kReportCreatingException = 0x0059e7d0;
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

constexpr std::uint32_t kLineFontTaken = 0x123;
constexpr std::uint32_t kLineNoFont = 0x133;
constexpr std::uint32_t kLineTextExtent = 0x16f;
constexpr std::uint32_t kLineTextMetrics = 0x170;

constexpr std::int32_t kWeightNormal = 400;   // FW_NORMAL
constexpr std::int32_t kWeightBold = 700;     // FW_BOLD
constexpr std::uint32_t kNonAntialiasedQuality = 3;
constexpr std::uint32_t kVariablePitch = 2;
constexpr std::int32_t kTransparent = 1;      // SetBkMode
constexpr std::int32_t kObjFont = 6;          // GetCurrentObject

using ReportFn = void(__fastcall*)(const char* message, const char* file, std::uint32_t line);
using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
using CreateFontFn = void(__stdcall*)(TextStyle* style);
using StyleFn = void*(__fastcall*)(void* self, void* edx);
using SameFontFn = std::uint32_t(__fastcall*)(const TextStyle* self, void* edx, const TextStyle* other);
using AddFn = TextStyle*(__fastcall*)(TextStyle** head, void* edx, const TextStyle* style);
using DrawFn = void(__fastcall*)(TextPiece* self, void* edx, void* dc, void** current);

[[noreturn]] void ThrowCmyException(const char* message, std::uint32_t line) {
    reinterpret_cast<ReportFn>(kReportCreatingException)(message, texts::kCreditsTextSource.c_str(), line);
    volatile std::uint8_t exception;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(const_cast<std::uint8_t*>(&exception), throw_info::kCmyException);
    __assume(0);
}

// The CRT's _ftol 0x61fe98: truncation through a 64-bit integer, the low
// 32 bits kept (CLAUDE.md "Floating point").
std::int32_t Ftol(double value) {
    return static_cast<std::int32_t>(static_cast<std::int64_t>(value));
}

#pragma pack(push, 1)
struct Size {
    std::int32_t cx, cy;
};
struct TextMetrics {  // TEXTMETRICA (only the start is read)
    std::int32_t height;
    std::int32_t ascent;  // +0x04
    std::uint8_t rest[0x38 - 8];
};
#pragma pack(pop)
static_assert(sizeof(TextMetrics) == 0x38);

}  // namespace

using MeasureFn = void(__fastcall*)(TextPiece* self, void* edx, void* dc);
using ScrollerDrawFn = void(__fastcall*)(Scroller* self, void* edx, void* dc, const std::int32_t* rect);

void __stdcall Credits_TextStyle_CreateFont(TextStyle* style);
TextStyle* __fastcall Credits_FontCache_Add(TextStyle** head, void* edx, const TextStyle* style);
void __fastcall Credits_TextStueck_Measure(TextPiece* self, void* edx, void* dc);
void __fastcall Credits_TextStueck_Draw(TextPiece* self, void* edx, void* dc, void** current);
void __fastcall Credits_Scroller_Draw(Scroller* self, void* edx, void* dc, const std::int32_t* rect);

S3RE_HOOK(0x005a1aa0, Credits_TextStyle_CreateFont, CreateFontFn, Original_Credits_TextStyle_CreateFont,
          Credits_TextStyle_CreateFont);
S3RE_HOOK(0x005a1df0, Credits_FontCache_Add, AddFn, Original_Credits_FontCache_Add, Credits_FontCache_Add);
S3RE_HOOK(0x005a1cc0, Credits_TextStueck_Measure, MeasureFn, Original_Credits_TextStueck_Measure,
          Credits_TextStueck_Measure);
S3RE_HOOK(0x005a1930, Credits_TextStueck_Draw, DrawFn, Original_Credits_TextStueck_Draw, Credits_TextStueck_Draw);
S3RE_HOOK(0x005a1bf0, Credits_Scroller_Draw, ScrollerDrawFn, Original_Credits_Scroller_Draw, Credits_Scroller_Draw);

// Purpose: Creates the GDI font of a credits text style (bold, italic,
// underline from its flags).
void __stdcall Credits_TextStyle_CreateFont(TextStyle* style) {
    void** holder = static_cast<void**>(msvc6::GameOperatorNew(sizeof(void*)));
    if (holder != nullptr) {
        *holder = nullptr;
    }
    style->font = holder;
    if (*holder != nullptr) {
        ThrowCmyException(texts::kFontTakenTwice.c_str(), kLineFontTaken);
    }
    const std::uint32_t flags = style->flags;
    *style->font = g_importCreateFontA.get()(style->height, 0, 0, 0,
                                             (flags & kBold) != 0 ? kWeightBold : kWeightNormal, flags & kItalic,
                                             flags & kUnderline, 0, 0, 0, 0, kNonAntialiasedQuality, kVariablePitch,
                                             style->face);
    if (*style->font == nullptr) {
        ThrowCmyException(texts::kNoFont.c_str(), kLineNoFont);
    }
}

// Purpose: Adds a font to the credits' font cache: a copy of the style
// with its own GDI font, at the front of the list.
TextStyle* __fastcall Credits_FontCache_Add(TextStyle** head, void* /*edx*/, const TextStyle* style) {
    TextStyle* entry = static_cast<TextStyle*>(msvc6::GameOperatorNew(sizeof(TextStyle)));
    if (entry != nullptr) {
        reinterpret_cast<StyleFn>(kStyleConstruct)(entry, nullptr);
    }
    *entry = *style;
    __try {
        reinterpret_cast<CreateFontFn>(kCreateFont)(entry);
    } __finally {
        if (_abnormal_termination()) {
            msvc6::GameOperatorDelete(entry);  // the owner (unwind funclet 0x6456c0)
        }
    }
    entry->next = *head;
    *head = entry;
    msvc6::GameOperatorDelete(nullptr);  // the owner, released
    return entry;
}

// Purpose: Measures a piece of the credits text in its font (width,
// height, ascent), creating the font on first use.
void __fastcall Credits_TextStueck_Measure(TextPiece* self, void* /*edx*/, void* dc) {
    TextStyle** const cache = &g_creditsFontCache.get();
    TextStyle* entry = *cache;
    while (entry != nullptr && (reinterpret_cast<SameFontFn>(kSameFont)(entry, nullptr, &self->style) & 0xFF) == 0) {
        entry = entry->next;
    }
    if (entry == nullptr) {
        entry = reinterpret_cast<AddFn>(kFontCacheAdd)(cache, nullptr, &self->style);
    }
    self->style.font = entry->font;
    g_importSelectObject.get()(dc, *self->style.font);
    Size size;
    if (g_importGetTextExtentPoint32A.get()(dc, self->text, static_cast<std::int32_t>(std::strlen(self->text)),
                                            &size) == 0) {
        ThrowCmyException(texts::kWindowsRefuses.c_str(), kLineTextExtent);
    }
    TextMetrics metrics;
    if (g_importGetTextMetricsA.get()(dc, &metrics) == 0) {
        ThrowCmyException(texts::kWindowsRefuses.c_str(), kLineTextMetrics);
    }
    self->width = size.cx;
    self->height = size.cy;
    self->ascent = metrics.ascent;
}

// Purpose: Draws a piece of the credits text (font, colour, transparent).
void __fastcall Credits_TextStueck_Draw(TextPiece* self, void* /*edx*/, void* dc, void** current) {
    void* const font = *self->style.font;
    if (font != *current) {
        g_importSelectObject.get()(dc, font);
        *current = font;
    }
    const std::int32_t y = self->y;
    const std::uint32_t colour = self->style.color;
    const std::int32_t x = self->x;
    const char* const text = self->text;
    g_importSetBkMode.get()(dc, kTransparent);
    g_importSetTextColor.get()(dc, colour);
    g_importTextOutA.get()(dc, x, y, text, static_cast<std::int32_t>(std::strlen(text)));
}

// Purpose: Draws the credits text at its scroll position into a rectangle
// of the screen (only the pieces that overlap it).
void __fastcall Credits_Scroller_Draw(Scroller* self, void* /*edx*/, void* dc, const std::int32_t* rect) {
    void* const previous = g_importGetCurrentObject.get()(dc, kObjFont);
    void* current = previous;
    for (TextPiece* piece = self->layout->head->next; piece != nullptr; piece = piece->next) {
        piece->y += Ftol(self->offset);
        const std::int32_t left = rect[0], top = rect[1], width = rect[2], height = rect[3];
        if (piece->x < width + left - 1 && left < piece->width + piece->x - 1 && piece->y < height + top - 1 &&
            top < piece->height + piece->y - 1) {
            reinterpret_cast<DrawFn>(kPieceDraw)(piece, nullptr, dc, &current);
        }
        piece->y -= Ftol(self->offset);
    }
    if (previous != nullptr) {
        g_importSelectObject.get()(dc, previous);
    }
}

}  // namespace s3re::game::credits
