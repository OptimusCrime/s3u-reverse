#pragma once
// The credits screen's text objects (Blue Byte's Credits\cpp_exo_text*.cpp,
// cmy_scanning.cpp; libs-r11). The credits text is an HTML-like file in
// DATA.DAT's folder ("data.dat"): tags (<BODY>, <BR>, <H1>, <RED>,
// <CENTER>, <LEFT=n>, ...), entities (&uuml; ...) and words. The scanner
// cuts it into blank runs and tokens, the layout turns them into a chain of
// text pieces ("TextStueck") with positions and fonts, and the scroller
// moves the chain up the screen. Field names are ours; offsets from the
// code (re/structs.md "Credits").

#include <cstddef>
#include <cstdint>

#include "game/ui/credits_debug.h"

namespace s3re::game::framework { struct CSurface; }

namespace s3re::game::credits {

// What the credits code throws, by value: cmy::exceptions::Exception, one
// byte that is never written.
struct CreditsError {
    std::uint8_t unused;
};

// A font description; also the element of the font cache (a list at
// 0x7e8630, g_creditsFontCache) once it owns an HFONT.
struct TextStyle {
    const char* face;      // +0x00 font face ("Times New Roman", "Arial")
    std::uint32_t flags;   // +0x04 kBold | kItalic | kUnderline
    std::int32_t height;   // +0x08 CreateFontA's height
    std::uint32_t color;   // +0x0c COLORREF
    void** font;           // +0x10 a new(4) holder of the HFONT (cache entries only)
    TextStyle* next;       // +0x14 the next cache entry
};
static_assert(sizeof(void*) != 4 || sizeof(TextStyle) == 0x18);

// One piece of text with its position, size and style ("TextStueck").
struct TextPiece {
    TextPiece* next;        // +0x00 the chain of the whole text
    char* text;             // +0x04 new[]-allocated
    std::int32_t x;         // +0x08
    std::int32_t y;         // +0x0c
    std::int32_t width;     // +0x10 GetTextExtentPoint32A
    std::int32_t height;    // +0x14
    std::int32_t ascent;    // +0x18 GetTextMetricsA tmAscent
    TextStyle style;        // +0x1c
};
static_assert(sizeof(void*) != 4 || sizeof(TextPiece) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(TextPiece, style) == 0x1c);

// The layout state while the text is read, and the chain of pieces.
struct TextLayout {
    TextPiece* head;          // +0x00 an empty piece; the text starts at head->next
    TextPiece* tail;          // +0x04 the last piece
    TextPiece* lineStart;     // +0x08 the piece before the current line
    std::int32_t x;           // +0x0c the pen position
    std::int32_t y;           // +0x10
    std::int32_t unknown14;   // +0x14 never written
    std::int32_t lineHeight;  // +0x18 the highest piece of the line
    TextStyle current;        // +0x1c the style of the next piece
    TextStyle defaults;       // +0x34 the style at the start (height 24)
    std::int32_t lineAscent;  // +0x4c the largest ascent of the line
    std::uint8_t inBody;      // +0x50 between <BODY> and </BODY>
    std::uint8_t pad51[3];
    std::int32_t frameLimit;  // +0x54 <MAX-n-FRAMES> (25 at the start)
    std::int32_t indent;      // +0x58 <LEFT=n>: x of a new line
    std::uint8_t centering;   // +0x5c inside <CENTER>
    std::uint8_t noMerge;     // +0x5d the next piece starts a new piece (no merging)
    std::uint8_t pad5e[2];
};
static_assert(sizeof(void*) != 4 || sizeof(TextLayout) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(TextLayout, current) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(TextLayout, lineAscent) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(TextLayout, noMerge) == 0x5d);

// The loaded file: a malloc'd copy of its bytes.
struct FileData {
    char* bytes;          // +0x00
    std::int32_t size;    // +0x04
};
static_assert(sizeof(void*) != 4 || sizeof(FileData) == 8);

// cmy_scanning.cpp's tokenizer over a FileData it owns.
struct Scanner {
    FileData* data;              // +0x00
    const char* cursor;          // +0x04
    const char* end;             // +0x08
    const char* token;           // +0x0c the token NextToken found
    std::int32_t tokenLength;    // +0x10
    const char* blank;           // +0x14 the blank run before it
    std::int32_t blankLength;    // +0x18
};
static_assert(sizeof(void*) != 4 || sizeof(Scanner) == 0x1c);

// cmy::impuls::Taktbar (RTTI; "clockable", vtable 0x65a900): what a Timer
// ticks. A real C++ virtual class (docs/history/virtual_classes_plan.md).
struct Taktbar {
    Taktbar();
    Taktbar(const Taktbar&) = delete;
    Taktbar& operator=(const Taktbar&) = delete;
    virtual void Tick(std::int32_t now) = 0;  // slot 0
};

// cpp::exo::text::_t_Scroller (RTTI; vtable 0x65a8f8): a Taktbar that
// scrolls the layout; its timer calls Tick.
#pragma pack(push, 1)
struct Scroller : Taktbar {
    Scroller(TextLayout* textLayout, std::int32_t interval);  // 0x5a1b70
    void Tick(std::int32_t now) override;                     // slot 0: 0x5a1bb0

    // (the vptr)         // +0x00
    TextLayout* layout;   // +0x04
    double offset;        // +0x08 how far the text is scrolled (negative: up)
    double speed;         // +0x10 added per tick (-1.0)
    cmy::Timer timer;     // +0x18 (interval at +0x1c)
    std::uint8_t pad26[2];
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(Scroller) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(Scroller, timer) == 0x18);

// The text part of the credits view (CreditsView + 4).
struct CreditsText {
    std::uint8_t notLoaded;  // +0x00 1 until Load ran
    std::uint8_t pad01[3];
    TextLayout layout;       // +0x04
    Scroller* scroller;      // +0x64
};
static_assert(sizeof(void*) != 4 || sizeof(CreditsText) == 0x68);

// The credits dialog's view: a surface, the text and the surface's size.
struct CreditsView {
    CreditsView();                    // 0x5a3fa0: no text yet
    ~CreditsView() noexcept(false);   // 0x492590
    CreditsView(const CreditsView&) = delete;
    CreditsView& operator=(const CreditsView&) = delete;

    framework::CSurface* surface;           // +0x00 DirectX::CSurface*
    CreditsText text;        // +0x04
    std::int32_t width;      // +0x6c the surface's (GetSurfaceDesc dwWidth)
    std::int32_t height;     // +0x70 (dwHeight)
};
static_assert(sizeof(void*) != 4 || offsetof(CreditsView, width) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(CreditsView, height) == 0x70);

// TextStyle::flags
inline constexpr std::uint32_t kBold = 1;
inline constexpr std::uint32_t kItalic = 2;
inline constexpr std::uint32_t kUnderline = 4;

}  // namespace s3re::game::credits
