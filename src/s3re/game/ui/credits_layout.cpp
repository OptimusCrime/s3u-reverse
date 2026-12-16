// The credits screen's text layout (Blue Byte's Credits\cmy_scanning.cpp,
// cpp_exo_text.cpp and cpp_exo_text__diverses.h; libs-r11). Structures in
// ui/credits_text.h. All thiscall unless noted (ours __fastcall with the
// dummy EDX).
//
// Scanner (cmy_scanning.cpp):
//   0x0059fee0 Scanner(FileData** source) ret 4: takes the data (*source =
//              0), cursor = its bytes, end = bytes + size; EAX = this.
//   0x0059fe00 NextToken() -> AL: the blank run (bytes <= ' ' except '\n')
//              from the cursor, then one token: "\n", "&...;", "<...>" or a
//              word up to a blank, '<' or '&' (a missing ';' / '>' ends it at
//              the end of the data); AL = not at the end (the upper bytes of
//              EAX are the end pointer's, as in the original; callers test AL).
// Layout (cpp_exo_text.cpp):
//   0x005a0b40 DecodeEntity(token, length) stdcall -> AL: &lt; '<', &uuml;
//              0xfc, &auml; 0xe4, &ouml; 0xf6, &Uuml; 0xdc, &Auml; 0xc4,
//              &Ouml; 0xd6, anything else (&nbsp; too) ' '.
//   0x005a0990 TextLayout::AppendPiece(TextPiece** owned) ret 4: unless
//              noMerge, a piece on the tail's line (same y) with the tail's
//              face, flags and height is merged into the tail (texts
//              joined in a 160-byte buffer: more throws "Formatter
//              bufferueberlauf"; widths and heights added) and stays the
//              caller's; otherwise it is linked after the tail (*owned = 0).
//              noMerge = 0 either way.
//   0x005a0ce0 TextLayout::NewLine(): unless centering: AlignBaseline, y +=
//              lineHeight, x = indent, lineHeight = lineAscent = 0, the
//              line starts after the tail.
//   0x005a0d20 TextLayout::AddToken(token, length, HDC, width, height) ret
//              0x14: a new piece (0x34 bytes) is made first; <BODY> starts
//              the text, nothing before it counts; then "\n" becomes a
//              space, the tags change the style or position, "\r..." is
//              dropped, "&..." becomes the entity's character, <LEFT=n>
//              (sscanf "%d") sets the indent, anything else is a word. A
//              text piece gets the current style and the pen position, is
//              measured (TextStueck::Measure 0x5a1cc0) and appended; the pen
//              moves by its width, the line height and ascent grow. Pieces
//              that are not used are deleted (~TextStueck + delete).
//   (cpp_exo_text__diverses.h)
//   0x005a1dc0 TextStyle::SameFont(other) ret 4: face, flags and height equal.
//   0x005a19a0 TextStueck::~TextStueck(): deletes the rest of the chain
//              (iteratively, inside a catch (...) that reports "~TextStueck"
//              and rethrows), then the text (operator delete, also of null).
//   0x005a1910 TextStueck scalar deleting destructor (flags) ret 4.
//   0x005a1a50 CharOwner::~CharOwner(): operator delete(*this).
//   0x005a1a60 FontCache::~FontCache() (on the list head 0x7e8630; a start
//              missing from the function lists, reached by the atexit stub
//              0x5a0950): every entry's HFONT (DeleteObject), its holder and
//              the entry are freed; the head is left as it is.
//   0x005a1e80 TextLayout::TextLayout(): an empty head piece, pen at (0,
//              480), the current style with height 24 copied to the
//              defaults, frame limit 25; EAX = this.
//   0x005a1f40 TextLayout::AlignBaseline(): every piece of the current line
//              gets y = line y + line ascent - its ascent.
//   0x005a2140 FileData::~FileData(): free(bytes) (the CRT's free 0x621b7e).
//   0x005a2120 FileDataOwner::~FileDataOwner(): if set, ~FileData + delete.
//   0x005a2150 Scanner::~Scanner(): if it owns data, free(bytes) + delete.
//   0x005a1b70 _t_Scroller(TextLayout*, interval) ret 8: speed -1.0, offset
//              0, the timer (cmy::impuls::Timer 0x59f210) with this as owner;
//              EAX = this.
//   0x005a1bb0 _t_Scroller::Tick(now) ret 4 (its only virtual, called by the
//              timer): offset += speed while -offset is not past the last
//              piece's bottom (y + height), then back to 0 (x87 compare; a
//              NaN offset keeps moving, as in the original).
//   0x005a3fa0 CreditsView::CreditsView(): text not loaded, the layout, no
//              scroller; EAX = this.
//   0x005a4220 CreditsView::ClearSurface(): surface = 0.
//   0x00492600 TextLayout::~TextLayout(): if the head (+0) is set,
//              ~TextStueck + delete (also the piece owner of AddToken's
//              unwinding).
// EAX is not used by the callers of the void ones (asm_tools eax-use).

#include "game/call.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <excpt.h>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp
std::uint32_t __fastcall Credits_TextStyle_Construct(s3re::game::credits::TextStyle* self, void*);
// ui/credits_debug.cpp
cmy::Timer* __fastcall cmy_impuls_Timer_Construct(cmy::Timer* self, void*, void* owner);
void __fastcall Credits_ReportCaughtUnknown(const char* message, const char* file, std::uint32_t line);
void __fastcall Credits_ReportCreatingException(const char* message, const char* file, std::uint32_t line);
}  // namespace s3re::game

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_fonts.cpp
void __fastcall Credits_TextStueck_Measure(TextPiece* self, void*, void* dc);
// ui/credits_layout.cpp
char __stdcall Credits_DecodeEntity(const char* token, std::uint32_t length);
void __fastcall Credits_TextLayout_AlignBaseline(TextLayout* self, void*);
void __fastcall Credits_TextLayout_AppendPiece(TextLayout* self, void*, TextPiece** owned);
void __fastcall Credits_TextLayout_NewLine(TextLayout* self, void*);
void* __fastcall Credits_FileData_Destroy(s3re::game::credits::FileData* self, void*);
void* __fastcall Credits_TextLayout_Construct(s3re::game::credits::TextLayout* self, void*);
void* __fastcall Credits_TextStueck_DeletingDestroy(TextPiece* self, void*, std::uint32_t flags);
void* __fastcall Credits_TextStueck_Destroy(s3re::game::credits::TextPiece* self, void*);
}  // namespace s3re::game::credits

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sscanf();
// msvc6/crt_support.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);
// msvc6/host_crt_heap.cpp
void HostCrt_Free();
}  // namespace s3re::msvc6

namespace s3re::game::credits {

namespace {

constexpr std::uintptr_t kNewLine = 0x005a0ce0;
constexpr std::uintptr_t kAppendPiece = 0x005a0990;
constexpr std::uintptr_t kDecodeEntity = 0x005a0b40;
constexpr std::uintptr_t kAlignBaseline = 0x005a1f40;
constexpr std::uintptr_t kPieceDestroy = 0x005a19a0;        // TextStueck::~TextStueck
constexpr std::uintptr_t kPieceDeletingDestroy = 0x005a1910;
constexpr std::uintptr_t kPieceMeasure = 0x005a1cc0;        // TextStueck::Measure(HDC)
constexpr std::uintptr_t kStyleConstruct = 0x005a0960;      // TextStyle::TextStyle
constexpr std::uintptr_t kTimerConstruct = 0x0059f210;      // cmy::impuls::Timer(owner)
constexpr std::uintptr_t kReportCreatingException = 0x0059e7d0;
constexpr std::uintptr_t kReportCaughtUnknown = 0x0059e760;
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
constexpr std::uintptr_t kFree = 0x00621b7e;                // the CRT's free
constexpr std::uintptr_t kSscanf = 0x00621a4c;              // the CRT's sscanf
constexpr std::uintptr_t kFileDataDestroy = 0x005a2140;

constexpr std::size_t kMergeBuffer = 160;   // AppendPiece's buffer
constexpr std::size_t kLeftBuffer = 80;     // <LEFT=n>'s formatter buffer
constexpr std::size_t kLeftMaxDigits = 77;  // more throws "Sring zu lang"
constexpr std::int32_t kStartY = 480;
constexpr std::int32_t kStartFrameLimit = 25;
constexpr std::uint32_t kHighSpeedSign = 0xBFF00000u;  // -1.0 as the high dword of a double

// The source lines of the original's reports.
constexpr std::uint32_t kLineMergeOverflow = 0x2c;
constexpr std::uint32_t kLineLeftOverflow = 0x51;
constexpr std::uint32_t kLineTextStueckCatch = 0x111;

using ThisFn = void(__fastcall*)(void* self, void* edx);
using PieceOwnedFn = void(__fastcall*)(TextLayout* self, void* edx, TextPiece** owned);
using EntityFn = char(__stdcall*)(const char* token, std::uint32_t length);
using FreeFn = void(__cdecl*)(void* block);
using SscanfFn = std::int32_t(__cdecl*)(const char* text, const char* format, ...);

template <typename F>
void CallThis(F address, void* self) {
    reinterpret_cast<ThisFn>(address)(self, nullptr);
}
void Free(void* block) { S3RE_CALL_AS(kFree, msvc6::HostCrt_Free, FreeFn)(block); }

// The credits code's VERIFY: the report, then a cmy::exceptions::Exception
// thrown by value (an empty class: its one byte is never initialized).
[[noreturn]] void ThrowCmyException(const char* message, const char* file, std::uint32_t line) {
    S3RE_CALL(kReportCreatingException, Credits_ReportCreatingException)(message, file, line);
    volatile std::uint8_t exception;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(
        const_cast<std::uint8_t*>(&exception), reinterpret_cast<const void*>(throw_info::kCmyException));
    __assume(0);
}

// A piece that is not kept: its chain (none) and text go, then the piece.
void DeletePiece(TextPiece* piece) {
    CallThis(S3RE_CALL(kPieceDestroy, Credits_TextStueck_Destroy), piece);
    msvc6::GameOperatorDelete(piece);
}

// The length comparison then strncmp of the original: an exact match.
bool Is(const char* token, std::uint32_t length, const GameText& tag) {
    const char* text = tag.c_str();
    return length == std::strlen(text) && std::strncmp(token, text, length) == 0;
}

}  // namespace

using ScannerConstructFn = Scanner*(__fastcall*)(Scanner* self, void* edx, FileData** source);
using NextTokenFn = std::uint32_t(__fastcall*)(Scanner* self, void* edx);
using SameFontFn = std::uint32_t(__fastcall*)(const TextStyle* self, void* edx, const TextStyle* other);
using AddTokenFn = void(__fastcall*)(TextLayout* self, void* edx, const char* token, std::uint32_t length, void* dc,
                                     std::int32_t width, std::int32_t height);
using ObjectFn = void*(__fastcall*)(void* self, void* edx);
using LayoutFn = void(__fastcall*)(TextLayout* self, void* edx);
using ScrollerConstructFn = Scroller*(__fastcall*)(Scroller* self, void* edx, TextLayout* layout,
                                                   std::int32_t interval);
using TickFn = void(__fastcall*)(Scroller* self, void* edx, std::int32_t now);

Scanner* __fastcall Credits_Scanner_Construct(Scanner* self, void* edx, FileData** source);
std::uint32_t __fastcall Credits_Scanner_NextToken(Scanner* self, void* edx);
char __stdcall Credits_DecodeEntity(const char* token, std::uint32_t length);
std::uint32_t __fastcall Credits_TextStyle_SameFont(const TextStyle* self, void* edx, const TextStyle* other);
void __fastcall Credits_TextLayout_AppendPiece(TextLayout* self, void* edx, TextPiece** owned);
void __fastcall Credits_TextLayout_NewLine(TextLayout* self, void* edx);
void __fastcall Credits_TextLayout_AlignBaseline(TextLayout* self, void* edx);
void __fastcall Credits_TextLayout_AddToken(TextLayout* self, void* edx, const char* token, std::uint32_t length,
                                            void* dc, std::int32_t width, std::int32_t height);
void* __fastcall Credits_TextLayout_Construct(s3re::game::credits::TextLayout* self, void* edx);
void* __fastcall Credits_TextStueck_Destroy(s3re::game::credits::TextPiece* self, void* edx);
void* __fastcall Credits_TextStueck_DeletingDestroy(TextPiece* self, void* edx, std::uint32_t flags);
void* __fastcall Credits_CharOwner_Destroy(void* self, void* edx);
void* __fastcall Credits_FontCache_Destroy(void* self, void* edx);
void* __fastcall Credits_FileData_Destroy(s3re::game::credits::FileData* self, void* edx);
void* __fastcall Credits_FileDataOwner_Destroy(void* self, void* edx);
void* __fastcall Credits_Scanner_Destroy(s3re::game::credits::Scanner* self, void* edx);
Scroller* __fastcall Credits_Scroller_Construct(Scroller* self, void* edx, TextLayout* layout, std::int32_t interval);
void __fastcall Credits_Scroller_Tick(Scroller* self, void* edx, std::int32_t now);
s3re::game::credits::CreditsView* __fastcall Credits_CreditsView_Construct(s3re::game::credits::CreditsView* self, void* edx);
void* __fastcall Credits_CreditsView_ClearSurface(s3re::game::credits::CreditsView* self, void* edx);
void* __fastcall Credits_TextLayout_Destroy(s3re::game::credits::TextLayout* self, void* edx);

using DeletingDestroyFn = void*(__fastcall*)(TextPiece* self, void* edx, std::uint32_t flags);

S3RE_HOOK(0x0059fee0, Credits_Scanner_Construct, ScannerConstructFn, Original_Credits_Scanner_Construct,
          Credits_Scanner_Construct);
S3RE_HOOK(0x0059fe00, Credits_Scanner_NextToken, NextTokenFn, Original_Credits_Scanner_NextToken,
          Credits_Scanner_NextToken);
S3RE_HOOK(0x005a0b40, Credits_DecodeEntity, EntityFn, Original_Credits_DecodeEntity, Credits_DecodeEntity);
S3RE_HOOK(0x005a1dc0, Credits_TextStyle_SameFont, SameFontFn, Original_Credits_TextStyle_SameFont,
          Credits_TextStyle_SameFont);
S3RE_HOOK(0x005a0990, Credits_TextLayout_AppendPiece, PieceOwnedFn, Original_Credits_TextLayout_AppendPiece,
          Credits_TextLayout_AppendPiece);
S3RE_HOOK(0x005a0ce0, Credits_TextLayout_NewLine, LayoutFn, Original_Credits_TextLayout_NewLine,
          Credits_TextLayout_NewLine);
S3RE_HOOK(0x005a1f40, Credits_TextLayout_AlignBaseline, LayoutFn, Original_Credits_TextLayout_AlignBaseline,
          Credits_TextLayout_AlignBaseline);
S3RE_HOOK(0x005a0d20, Credits_TextLayout_AddToken, AddTokenFn, Original_Credits_TextLayout_AddToken,
          Credits_TextLayout_AddToken);
S3RE_HOOK(0x005a1e80, Credits_TextLayout_Construct, decltype(&Credits_TextLayout_Construct), Original_Credits_TextLayout_Construct,
          Credits_TextLayout_Construct);
S3RE_HOOK(0x005a19a0, Credits_TextStueck_Destroy, decltype(&Credits_TextStueck_Destroy), Original_Credits_TextStueck_Destroy,
          Credits_TextStueck_Destroy);
S3RE_HOOK(0x005a1910, Credits_TextStueck_DeletingDestroy, DeletingDestroyFn,
          Original_Credits_TextStueck_DeletingDestroy, Credits_TextStueck_DeletingDestroy);
S3RE_HOOK(0x005a1a50, Credits_CharOwner_Destroy, ObjectFn, Original_Credits_CharOwner_Destroy,
          Credits_CharOwner_Destroy);
S3RE_HOOK(0x005a1a60, Credits_FontCache_Destroy, ObjectFn, Original_Credits_FontCache_Destroy,
          Credits_FontCache_Destroy);
S3RE_HOOK(0x005a2140, Credits_FileData_Destroy, decltype(&Credits_FileData_Destroy), Original_Credits_FileData_Destroy,
          Credits_FileData_Destroy);
S3RE_HOOK(0x005a2120, Credits_FileDataOwner_Destroy, ObjectFn, Original_Credits_FileDataOwner_Destroy,
          Credits_FileDataOwner_Destroy);
S3RE_HOOK(0x005a2150, Credits_Scanner_Destroy, decltype(&Credits_Scanner_Destroy), Original_Credits_Scanner_Destroy, Credits_Scanner_Destroy);
S3RE_HOOK(0x005a1b70, Credits_Scroller_Construct, ScrollerConstructFn, Original_Credits_Scroller_Construct,
          Credits_Scroller_Construct);
S3RE_HOOK(0x005a1bb0, Credits_Scroller_Tick, TickFn, Original_Credits_Scroller_Tick, Credits_Scroller_Tick);
S3RE_HOOK(0x005a3fa0, Credits_CreditsView_Construct, decltype(&Credits_CreditsView_Construct), Original_Credits_CreditsView_Construct,
          Credits_CreditsView_Construct);
S3RE_HOOK(0x00492600, Credits_TextLayout_Destroy, decltype(&Credits_TextLayout_Destroy), Original_Credits_TextLayout_Destroy,
          Credits_TextLayout_Destroy);
S3RE_HOOK(0x005a4220, Credits_CreditsView_ClearSurface, decltype(&Credits_CreditsView_ClearSurface), Original_Credits_CreditsView_ClearSurface,
          Credits_CreditsView_ClearSurface);

// ---------------------------------------------------------------- scanner

// Purpose: Starts reading the credits text: the scanner takes over the
// loaded file.
Scanner* __fastcall Credits_Scanner_Construct(Scanner* self, void* /*edx*/, FileData** source) {
    self->data = *source;
    *source = nullptr;
    self->cursor = self->data->bytes;
    self->end = self->data->bytes + self->data->size;
    return self;
}

// Purpose: Cuts the next blank run and token (word, tag, entity or line
// break) out of the credits text.
std::uint32_t __fastcall Credits_Scanner_NextToken(Scanner* self, void* /*edx*/) {
    const char* const end = self->end;
    self->blank = self->cursor;
    while (self->cursor != end && static_cast<std::uint8_t>(*self->cursor) <= ' ' && *self->cursor != '\n') {
        ++self->cursor;
    }
    self->token = self->cursor;
    self->blankLength = static_cast<std::int32_t>(self->cursor - self->blank);
    if (self->cursor != end) {
        const char first = *self->cursor;
        if (first == '\n') {
            ++self->cursor;
            self->tokenLength = 1;
            return 1;
        }
        if (first == '&' || first == '<') {
            const char last = first == '&' ? ';' : '>';
            do {
                if (*self->cursor == last) {
                    break;
                }
                ++self->cursor;
            } while (self->cursor != end);
            if (self->cursor != end) {
                ++self->cursor;
            }
        } else {
            do {
                const char c = *self->cursor;
                if (static_cast<std::uint8_t>(c) <= ' ' || c == '<' || c == '&') {
                    break;
                }
                ++self->cursor;
            } while (self->cursor != end);
        }
    }
    self->tokenLength = static_cast<std::int32_t>(self->cursor - self->token);
    // AL: not at the end; the upper bytes are the end pointer's (the original
    // builds the flag in ECX and moves only CL into AL).
    const std::uint32_t atEnd = self->cursor != end ? 1 : 0;
    return (reinterpret_cast<std::uintptr_t>(end) & ~0xFFu) | atEnd;
}

// ---------------------------------------------------------------- layout

// Purpose: The character of an HTML entity of the credits text (German
// umlauts, '<'; anything unknown is a space).
char __stdcall Credits_DecodeEntity(const char* token, std::uint32_t length) {
    struct Entity {
        const GameText& text;
        char character;
    };
    const Entity entities[] = {
        {texts::kEntityLt, '<'},           {texts::kEntityUumlSmall, '\xfc'}, {texts::kEntityAumlSmall, '\xe4'},
        {texts::kEntityOumlSmall, '\xf6'}, {texts::kEntityUuml, '\xdc'},      {texts::kEntityAuml, '\xc4'},
        {texts::kEntityOuml, '\xd6'},
    };
    for (const Entity& entity : entities) {
        if (Is(token, length, entity.text)) {
            return entity.character;
        }
    }
    return ' ';  // &nbsp; and everything else
}

// Purpose: Whether two text styles need the same font (face, flags, height).
std::uint32_t __fastcall Credits_TextStyle_SameFont(const TextStyle* self, void* /*edx*/, const TextStyle* other) {
    return self->face == other->face && self->flags == other->flags && self->height == other->height ? 1 : 0;
}

// Purpose: Adds a measured piece to the text: joined to the last piece if
// it continues it in the same font, otherwise linked after it.
void __fastcall Credits_TextLayout_AppendPiece(TextLayout* self, void* /*edx*/, TextPiece** owned) {
    TextPiece* const tail = self->tail;
    TextPiece* const piece = *owned;
    if (self->noMerge == 0 && tail->y == piece->y && tail->style.face == piece->style.face &&
        tail->style.flags == piece->style.flags && tail->style.height == piece->style.height) {
        const char* const added = piece->text;
        if (std::strlen(added) + 1 + std::strlen(tail->text) > kMergeBuffer) {
            ThrowCmyException(texts::kFormatterOverflow.c_str(), texts::kCreditsTextSource.c_str(), kLineMergeOverflow);
        }
        char joined[kMergeBuffer];
        std::strcpy(joined, tail->text);
        std::strcat(joined, added);
        msvc6::GameOperatorDelete(tail->text);
        tail->text = nullptr;
        self->tail->text = static_cast<char*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(std::strlen(joined) + 1)));
        std::strcpy(self->tail->text, joined);
        self->tail->width += (*owned)->width;
        self->tail->height += (*owned)->height;
        self->noMerge = 0;
        return;
    }
    tail->next = piece;
    *owned = nullptr;
    self->tail = piece;
    self->noMerge = 0;
}

// Purpose: Ends the current line of the credits text (unless centering):
// aligns it on its baseline and moves the pen to the next line.
void __fastcall Credits_TextLayout_NewLine(TextLayout* self, void* /*edx*/) {
    if (self->centering != 0) {
        return;
    }
    CallThis(S3RE_CALL(kAlignBaseline, Credits_TextLayout_AlignBaseline), self);
    self->y += self->lineHeight;
    self->x = self->indent;
    self->lineHeight = 0;
    self->lineAscent = 0;
    self->lineStart = self->tail;
}

// Purpose: Puts the pieces of the current line on a common baseline.
void __fastcall Credits_TextLayout_AlignBaseline(TextLayout* self, void* /*edx*/) {
    for (TextPiece* piece = self->lineStart->next; piece != nullptr; piece = piece->next) {
        piece->y = self->lineAscent - piece->ascent + self->y;
    }
}

namespace {

void NewLine(TextLayout* layout) { CallThis(S3RE_CALL(kNewLine, Credits_TextLayout_NewLine), layout); }

// The style and position tags of AddToken (0x5a0e21..0x5a17a0); false if
// the token is none of them.
bool ApplyTag(TextLayout* layout, const char* token, std::uint32_t length, std::int32_t width) {
    TextStyle& current = layout->current;
    const TextStyle& defaults = layout->defaults;
    auto is = [&](const GameText& tag) { return Is(token, length, tag); };
    struct Colour {
        const GameText& tag;
        std::uint32_t colour;
    };
    const Colour colours[] = {
        {texts::kTagRed, 0xff},          {texts::kTagGreen, 0xff00},     {texts::kTagBlue, 0xff0000},
        {texts::kTagYellow, 0x13a6e3},   {texts::kTagOrange, 0x1b53d4},  {texts::kTagWhite, 0xffffff},
        {texts::kTagBlack, 0},
    };
    struct Frames {
        const GameText& tag;
        std::int32_t limit;
    };
    const Frames frames[] = {
        {texts::kTagMax10Frames, 100}, {texts::kTagMax15Frames, 66}, {texts::kTagMax20Frames, 50},
        {texts::kTagMax30Frames, 33},  {texts::kTagMax40Frames, 25}, {texts::kTagMax60Frames, 16},
        {texts::kTagMax80Frames, 12},  {texts::kTagMaxFrames, 0},
    };
    if (is(texts::kTagBr)) {
        NewLine(layout);
    } else if (is(texts::kTagP)) {
        NewLine(layout);
        layout->y += current.height;
    } else if (is(texts::kTagB)) {
        current.flags |= kBold;
    } else if (is(texts::kTagBEnd)) {
        current.flags &= ~kBold;
    } else if (is(texts::kTagI)) {
        current.flags |= kItalic;
    } else if (is(texts::kTagIEnd)) {
        current.flags &= ~kItalic;
    } else if (is(texts::kTagU)) {
        current.flags |= kUnderline;
    } else if (is(texts::kTagUEnd)) {
        current.flags &= ~kUnderline;
    } else if (is(texts::kTagSub)) {
        current.height = defaults.height / 2;
    } else if (is(texts::kTagSubEnd)) {
        current.height = defaults.height;
    } else if (is(texts::kTagH1) || is(texts::kTagH2) || is(texts::kTagH3)) {
        NewLine(layout);
        current.height = is(texts::kTagH1) ? defaults.height * 3
                       : is(texts::kTagH2) ? defaults.height * 2 : defaults.height * 3 / 2;
        current.flags |= kBold;
    } else if (is(texts::kTagH1End) || is(texts::kTagH2End) || is(texts::kTagH3End)) {
        current.height = defaults.height;
        current.flags = defaults.flags;
        NewLine(layout);
    } else if (is(texts::kTagHandwriting)) {
        current.face = texts::kArial.c_str();
    } else if (is(texts::kTagPrint)) {
        current.face = texts::kTimesNewRoman.c_str();
    } else if (is(texts::kTagBodyEnd)) {
        NewLine(layout);
        layout->inBody = 0;
    } else if (is(texts::kTagMiddle)) {
        if (layout->x < width / 2) {
            layout->x = width / 2;
        }
    } else if (is(texts::kTagLeftMiddle)) {
        if (layout->x < width / 4) {
            layout->x = width / 4;
        }
        layout->noMerge = 1;
    } else if (is(texts::kTagCenter)) {
        NewLine(layout);
        layout->centering = 1;
    } else if (is(texts::kTagCenterEnd)) {
        const std::int32_t lineWidth = layout->x;
        for (TextPiece* piece = layout->lineStart->next; piece != nullptr; piece = piece->next) {
            piece->x += (width - lineWidth) / 2;
        }
        layout->centering = 0;
        NewLine(layout);
    } else {
        for (const Colour& colour : colours) {
            if (is(colour.tag)) {
                current.color = colour.colour;
                return true;
            }
        }
        for (const Frames& limit : frames) {
            if (is(limit.tag)) {
                layout->frameLimit = limit.limit;
                return true;
            }
        }
        return false;
    }
    return true;
}

// <LEFT=n> (0x5a17a6..0x5a1858): n through sscanf "%d" from a copy of the
// rest of the token ('>' included), indent and pen at least n.
void ApplyLeftIndent(TextLayout* layout, const char* token, std::uint32_t length, std::uint32_t prefix) {
    const std::uint32_t rest = length - prefix;
    if (rest > kLeftMaxDigits) {
        ThrowCmyException(texts::kStringTooLong.c_str(), texts::kCreditsDiversesSource.c_str(), kLineLeftOverflow);
    }
    char buffer[kLeftBuffer];
    std::strncpy(buffer, token + prefix, rest);
    buffer[rest] = 0;
    S3RE_CALL_AS(kSscanf, msvc6::Crt_sscanf, SscanfFn)(buffer, texts::kDecimalFormat.c_str(), &layout->indent);
    if (layout->x < layout->indent) {
        layout->x = layout->indent;
        layout->noMerge = 1;
    }
}

// The rest of AddToken once the piece has its text (0x5a1863..0x5a18e9).
void PlacePiece(TextLayout* layout, TextPiece** owned, void* dc) {
    TextPiece* const piece = *owned;
    piece->style = layout->current;
    piece->x = layout->x;
    piece->y = layout->y;
    S3RE_CALL(kPieceMeasure, Credits_TextStueck_Measure)(reinterpret_cast<game::credits::TextPiece*>(piece), nullptr,
                                                         dc);
    S3RE_CALL(kAppendPiece, Credits_TextLayout_AppendPiece)(reinterpret_cast<game::credits::TextLayout*>(layout),
                                                            nullptr,
                                                            reinterpret_cast<game::credits::TextPiece**>(owned));
    layout->x += piece->width;
    if (layout->lineHeight <= piece->height) {
        layout->lineHeight = piece->height;
    }
    if (layout->lineAscent <= piece->ascent) {
        layout->lineAscent = piece->ascent;
    }
}

char* NewText(std::uint32_t size) { return static_cast<char*>(msvc6::GameOperatorNew(size)); }

// AddToken's work while the new piece is owned (EH state 0).
void AddTokenOwned(TextLayout* layout, TextPiece** owned, const char* token, std::uint32_t length, void* dc,
                   std::int32_t width) {
    TextPiece* const piece = *owned;
    if (Is(token, length, texts::kTagBody)) {
        layout->inBody = 1;
    } else if (layout->inBody == 0) {
        // nothing before <BODY> counts
    } else if (*token == '\n') {
        piece->text = NewText(2);
        piece->text[0] = ' ';
        piece->text[1] = 0;
        PlacePiece(layout, owned, dc);
        return;
    } else if (ApplyTag(layout, token, length, width)) {
        // style or position changed
    } else if (*token == '\r') {
        // dropped
    } else if (*token == '&') {
        piece->text = NewText(2);
        piece->text[0] = S3RE_CALL(kDecodeEntity, Credits_DecodeEntity)(token, length);
        piece->text[1] = 0;
        PlacePiece(layout, owned, dc);
        return;
    } else {
        const std::uint32_t prefix = static_cast<std::uint32_t>(std::strlen(texts::kTagLeft.c_str()));
        if (static_cast<std::int32_t>(prefix) <= static_cast<std::int32_t>(length) &&
            std::strncmp(token, texts::kTagLeft.c_str(), prefix) == 0) {
            ApplyLeftIndent(layout, token, length, prefix);
            // The piece is freed by its owner (~TextStueck + delete), if any.
            TextPiece* const unused = *owned;
            *owned = nullptr;
            if (unused != nullptr) {
                DeletePiece(unused);
            }
            return;
        }
        piece->text = NewText(length + 1);
        std::strncpy(piece->text, token, length);
        piece->text[length] = 0;
        PlacePiece(layout, owned, dc);
        return;
    }
    // A tag or a dropped token: the scalar deleting destructor.
    TextPiece* const unused = *owned;
    *owned = nullptr;
    if (unused != nullptr) {
        S3RE_CALL(kPieceDeletingDestroy, Credits_TextStueck_DeletingDestroy)(
            reinterpret_cast<game::credits::TextPiece*>(unused), nullptr, 1);
    }
}

}  // namespace

// Purpose: Interprets one token of the credits text: a word becomes a
// measured piece at the pen, a tag changes the style or the position.
void __fastcall Credits_TextLayout_AddToken(TextLayout* self, void* /*edx*/, const char* token, std::uint32_t length,
                                            void* dc, std::int32_t width, std::int32_t /*height*/) {
    TextPiece* piece = static_cast<TextPiece*>(msvc6::GameOperatorNew(sizeof(TextPiece)));
    if (piece != nullptr) {
        piece->next = nullptr;
        piece->text = nullptr;
        CallThis(S3RE_CALL(kStyleConstruct, Credits_TextStyle_Construct), &piece->style);
    }
    TextPiece* owned = piece;
    __try {
        AddTokenOwned(self, &owned, token, length, dc, width);
        // A merged piece stays the caller's (AppendPiece): freed here.
        if (owned != nullptr) {
            TextPiece* const merged = owned;
            owned = nullptr;
            DeletePiece(merged);
        }
    } __finally {
        // On a throw the owner frees the piece (unwind funclet 0x645680).
        if (_abnormal_termination() && owned != nullptr) {
            DeletePiece(owned);
        }
    }
}

// Purpose: Sets up the credits text layout: an empty chain, the pen at
// the bottom of a 480-line screen, the default style.
void* __fastcall Credits_TextLayout_Construct(s3re::game::credits::TextLayout* self, void* /*edx*/) {
    TextLayout* const layout = self;
    layout->head = nullptr;
    CallThis(S3RE_CALL(kStyleConstruct, Credits_TextStyle_Construct), &layout->current);
    CallThis(S3RE_CALL(kStyleConstruct, Credits_TextStyle_Construct), &layout->defaults);
    layout->inBody = 0;
    TextPiece* head = static_cast<TextPiece*>(msvc6::GameOperatorNew(sizeof(TextPiece)));
    if (head != nullptr) {
        head->next = nullptr;
        head->text = nullptr;
        CallThis(S3RE_CALL(kStyleConstruct, Credits_TextStyle_Construct), &head->style);
    }
    layout->head = head;
    layout->tail = head;
    layout->lineStart = head;
    layout->x = 0;
    layout->y = kStartY;
    layout->lineHeight = 0;
    layout->lineAscent = 0;
    layout->current.height *= 2;
    layout->defaults = layout->current;
    layout->indent = 0;
    layout->centering = 0;
    layout->frameLimit = kStartFrameLimit;
    layout->noMerge = 0;
    return self;
}

namespace {

void DeleteFollowing(TextPiece* piece) {
    while (TextPiece* following = piece->next) {
        piece->next = following->next;
        following->next = nullptr;
        CallThis(S3RE_CALL(kPieceDestroy, Credits_TextStueck_Destroy), following);
        msvc6::GameOperatorDelete(following);
    }
}

}  // namespace

// Purpose: Destroys a text piece and every piece after it in the chain.
// The deletion loop sits in a catch (...) that reports "~TextStueck" and
// rethrows (0x5a19f8): ours through msvc6::CatchAllCleanUpRethrow (the
// inner frames unwind, then the report, then the same exception goes on;
// b2-part4, was a __finally after a noting filter).
void* __fastcall Credits_TextStueck_Destroy(TextPiece* piece, void* /*edx*/) {
    if (piece->next != nullptr) {
        msvc6::CatchAllCleanUpRethrow([&] { DeleteFollowing(piece); },
                                      [] {
                                          S3RE_CALL(kReportCaughtUnknown, Credits_ReportCaughtUnknown)(
                                              texts::kTextStueckName.c_str(), texts::kCreditsTextSource.c_str(),
                                              kLineTextStueckCatch);
                                      });
    }
    msvc6::GameOperatorDelete(piece->text);
    return nullptr;  // EAX is not used
}

// Purpose: Frees the credits text's piece chain (the layout's head and
// everything after it; also the owner of AddToken's new piece).
void* __fastcall Credits_TextLayout_Destroy(s3re::game::credits::TextLayout* self, void* /*edx*/) {
    if (TextPiece* const head = *reinterpret_cast<TextPiece**>(self)) {
        CallThis(S3RE_CALL(kPieceDestroy, Credits_TextStueck_Destroy), head);
        msvc6::GameOperatorDelete(head);
    }
    return nullptr;
}

// Purpose: Destroys a text piece and frees it if asked (delete).
void* __fastcall Credits_TextStueck_DeletingDestroy(TextPiece* self, void* /*edx*/, std::uint32_t flags) {
    CallThis(S3RE_CALL(kPieceDestroy, Credits_TextStueck_Destroy), self);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Frees the block an owner pointer holds (the credits code's
// exception-safe owner).
void* __fastcall Credits_CharOwner_Destroy(void* self, void* /*edx*/) {
    msvc6::GameOperatorDelete(*static_cast<void**>(self));
    return nullptr;
}

// Purpose: Frees the credits' font cache at the program's end: every font,
// its holder and its entry.
void* __fastcall Credits_FontCache_Destroy(void* self, void* /*edx*/) {
    TextStyle* entry = *static_cast<TextStyle**>(self);
    while (entry != nullptr) {
        TextStyle* const next = entry->next;
        if (void** const holder = entry->font) {
            if (*holder != nullptr) {
                g_importDeleteObject.get()(*holder);
            }
            msvc6::GameOperatorDelete(holder);
        }
        msvc6::GameOperatorDelete(entry);
        entry = next;
    }
    return nullptr;
}

// Purpose: Frees a loaded file's bytes.
void* __fastcall Credits_FileData_Destroy(FileData* self, void* /*edx*/) {
    Free(self->bytes);
    return nullptr;
}

// Purpose: Frees the loaded file an owner pointer holds.
void* __fastcall Credits_FileDataOwner_Destroy(void* self, void* /*edx*/) {
    if (FileData* const data = *static_cast<FileData**>(self)) {
        CallThis(S3RE_CALL(kFileDataDestroy, Credits_FileData_Destroy), data);
        msvc6::GameOperatorDelete(data);
    }
    return nullptr;
}

// Purpose: Frees the file the scanner owns.
void* __fastcall Credits_Scanner_Destroy(Scanner* self, void* /*edx*/) {
    if (FileData* const data = self->data) {
        Free(data->bytes);
        msvc6::GameOperatorDelete(data);
    }
    return nullptr;
}

// ---------------------------------------------------------------- scroller and view

// Purpose: Sets up the credits scroller: it moves the text up by one pixel
// per tick of its timer.
Scroller* __fastcall Credits_Scroller_Construct(Scroller* self, void* /*edx*/, TextLayout* layout,
                                                std::int32_t interval) {
    std::uint32_t* const offset = reinterpret_cast<std::uint32_t*>(&self->offset);
    std::uint32_t* const speed = reinterpret_cast<std::uint32_t*>(&self->speed);
    offset[0] = 0;
    speed[0] = 0;
    self->vtable = reinterpret_cast<const void*>(vtables::kCmyTaktbar);
    offset[1] = 0;
    speed[1] = kHighSpeedSign;  // speed = -1.0
    S3RE_CALL(kTimerConstruct, cmy_impuls_Timer_Construct)(&self->timer, nullptr, self);
    self->vtable = reinterpret_cast<const void*>(vtables::kCreditsScroller);
    self->layout = layout;
    self->timer.interval = interval;
    return self;
}

// Purpose: One step of the credits' scrolling: up by the speed until the
// whole text has passed, then back to the start.
void __fastcall Credits_Scroller_Tick(Scroller* self, void* /*edx*/, std::int32_t /*now*/) {
    const TextPiece* const last = self->layout->tail;
    const std::int32_t bottom = last->height + last->y;
    if (-self->offset > static_cast<double>(bottom)) {
        self->offset = 0.0;
    } else {
        self->offset = self->speed + self->offset;
    }
}

// Purpose: Sets up the credits view: text not loaded yet, no scroller.
s3re::game::credits::CreditsView* __fastcall Credits_CreditsView_Construct(CreditsView* view, void* /*edx*/) {
    view->text.notLoaded = 1;
    CallThis(S3RE_CALL(0x005a1e80, Credits_TextLayout_Construct), &view->text.layout);  // TextLayout::TextLayout
    view->text.scroller = nullptr;
    return view;
}

// Purpose: Forgets the credits view's surface (the dialog's destructor).
void* __fastcall Credits_CreditsView_ClearSurface(CreditsView* self, void* /*edx*/) {
    self->surface = nullptr;
    return nullptr;
}

}  // namespace s3re::game::credits
