// Menus::priv::CNationSelectDialog::CNationSelectDialog (0x00476f10;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, unused, mode,
// mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657c60, +0x3c = 0x657c58, the virtual base
//     CScreenElement() 0x415610 at +0xbe0 (flag bit 0, EH state 0);
//   CDialog({0, 0, 800, 600}, 0, 0) 0x427850 (1); +0xc0 = mode;
//   all members embedded: CButtons 0x41a830 (rect by value, 0, 1) +0xc4,
//     +0x134, +0x1a4 (2..4); CTextButtons by text id 0x41b640 +0x214
//     0x9002d, +0x2a8 0x9002e, +0x33c 0x9002f (5..7); CImageButtons 0x41abe0
//     (rect, 0, image, -1, a, b, 1) +0x3d0, +0x450, +0x4d0, +0x550, +0x5d0
//     (8..12); eight CStaticTexts 0x41c3e0 (rect, &text, 0x24) with the text
//     string(string("")) (allocator bytes the low byte of graphicsData),
//     destroyed after each by an inlined erase(0, npos) and _Tidy(true):
//     +0x650, +0x694, +0x6d8, +0x71c, +0x760, +0x7a4, CButtons +0x7e8, +0x858,
//     +0x8c8, then +0x938, +0x97c, CButtons +0x9c0, +0xa30; CStaticTexts by
//     text id 0x41c680 (rect, 0x900e7, 0x24) +0xaa0, +0xae4, +0xb28; the
//     close CButton +0xb6c (77); the vtables (+0 0x657c54, +0x38 0x657c48,
//     element 0x657bc4, vtordisp displacement - 0xbdc); +0xbb0 = 1;
//   by `mode` (0 = race choice, 1 / 2 the other two pages, probably):
//     the background (+0xb4, GuiImagePointer 0x20007 / 0x3c0004 /
//     0x300001), the image numbers of some buttons, the caption's format
//     (0x25) and font (7), texts (text ids, or strings set by value through
//     CStaticText::SetText 0x41c810 with format 0x11; states 78..92) and
//     the group's children (AddChild 0x416f10); any other mode adds none;
//   CDialog::SetCancelButton 0x427930 (+0xb6c).
// Unwinding: funcinfo 0x63c0db (93 states, below), conditional on bit 0 of
// the flags for the element.

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <utility>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Dword28(const GameConfig* self, void*);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/controls.cpp
std::uintptr_t __fastcall CButton_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived);
std::uintptr_t __fastcall CImageButton_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
std::uintptr_t __fastcall CStaticText_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CStaticText_SetFormat(ui::CStaticText* self, void*, std::uint32_t format);
std::uint32_t __fastcall CStaticText_SetTextId(ui::CStaticText* self, void*, std::uint32_t textId);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;     // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;      // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);        // CDialog::~CDialog
constexpr std::uintptr_t kSetCancelButton = 0x00427930;      // CDialog::SetCancelButton
constexpr std::uintptr_t kGuiImage = 0x005fac70;             // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kTextAddress = 0x005faaa0;          // CGraphicsData::TextAddress
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;             // Lobby_ScaleBy4
constexpr std::uintptr_t kButton = 0x0041a830;               // CButton::CButton
S3RE_CODE_CONSTANT std::uintptr_t kButtonDestroy = S3RE_CODE(0x00476ef0, CompleteDestructor_476ef0);        // CButton::vbase_destructor
constexpr std::uintptr_t kTextButtonId = 0x0041b640;         // CTextButton::CTextButton (text id)
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);    // CTextButton::vbase_destructor
constexpr std::uintptr_t kImageButton = 0x0041abe0;          // CImageButton::CImageButton
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);   // CImageButton::vbase_destructor
constexpr std::uintptr_t kStaticText = 0x0041c3e0;           // CStaticText::CStaticText (string)
constexpr std::uintptr_t kStaticTextId = 0x0041c680;         // CStaticText::CStaticText (text id)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);    // CStaticText::~CStaticText
constexpr std::uintptr_t kSetText = 0x0041c810;              // CStaticText::SetText (string by value)
constexpr std::uintptr_t kSetTextId = 0x0041c9f0;            // CStaticText::SetTextId
constexpr std::uintptr_t kSetFormat = 0x0041ca50;            // CStaticText::SetFormat
constexpr std::uintptr_t kSetFontType = 0x0041ca60;          // CStaticText::SetFontType
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;        // CScreenGroup::AddChild
constexpr std::uintptr_t kConfigDword28 = 0x004120a0;        // GameConfig::Dword28
constexpr std::uintptr_t kAssignCharsN = 0x004021c0;         // std::string::assign(const char*, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kBackground = 0xb4;
constexpr std::size_t kMode = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kButtons[] = {0xc4, 0x134, 0x1a4};
constexpr std::size_t kTextButtons[] = {0x214, 0x2a8, 0x33c};
constexpr std::size_t kImageButtons[] = {0x3d0, 0x450, 0x4d0, 0x550, 0x5d0};
constexpr std::size_t kMidButtons[] = {0x7e8, 0x858, 0x8c8};
constexpr std::size_t kLowButtons[] = {0x9c0, 0xa30};
constexpr std::size_t kCaptions[] = {0xaa0, 0xae4, 0xb28};
constexpr std::size_t kCloseButton = 0xb6c;
constexpr std::size_t kFlagBB0 = 0xbb0;
constexpr std::size_t kElement = 0xbe0;
constexpr std::int32_t kVtorDispBase = 0xbdc;

constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kCaptionText = 0x900e7;  // raw-ok: text id
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kCaptionFormat = 0x25;
constexpr std::uint32_t kCaptionFontType = 7;
constexpr std::uint32_t kTextFormat = 0x11;
constexpr std::uint32_t kLabelFormat = 0x15;
constexpr std::uint32_t kButtonStyle = 0x20004;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

constexpr std::uint32_t kBuiltBase = 0x1;

// The original's frame strings esp+0x18 .. esp+0x68 and the by-value
// argument string of SetText.
enum Str : std::uint8_t { s18, s28, s38, s48, s58, s68, kArg };
struct Frame {
    String s[6];
    String argument;
    std::uint32_t imageOut;
};

enum Kind : std::uint8_t { kMember, kString };
struct FrameUnwind {
    int toState;
    Kind kind;
    std::uintptr_t destroy;
    std::size_t at;      // member offset, or Str
    std::uint32_t flag;  // destroyed only with this flag (0: always)
};
S3RE_CODE_CONSTANT std::uintptr_t D = kStringDestroy;
S3RE_CODE_CONSTANT std::uintptr_t T = kStringTidyFree;
#define S3RE_MEMBER(to, fn, offset) {to, kMember, fn, offset, 0}
#define S3RE_STR(to, fn, which) {to, kString, fn, which, 0}
// A static text block from state b (after `prev`): the text M, the
// temporaries A and B, the text during the constructor, the control, the
// text after it.
#define S3RE_BLOCK(b, prev, m, a, bb, field)                                                                \
    S3RE_STR(prev, T, m), S3RE_STR(b, T, a), S3RE_STR(b + 1, T, bb), S3RE_STR(prev, D, m),                   \
        S3RE_MEMBER(b + 3, kStaticTextDestroy, field), S3RE_MEMBER(prev, kStaticTextDestroy, field),          \
        S3RE_STR(b + 5, T, m)
// A by-value text from state g: the argument, then s58, s68.
#define S3RE_BYVALUE(g) S3RE_STR(77, T, kArg), S3RE_STR(g, T, s58), S3RE_STR(g + 1, T, s68)
S3RE_CODE_CONSTANT FrameUnwind kUnwind[] = {
    {-1, kMember, kElementDestroy, kElement, kBuiltBase},  // 0
    S3RE_MEMBER(0, kDialogDestroy, kDialogEnd),            // 1
    S3RE_MEMBER(1, kButtonDestroy, 0xc4),                  // 2..4
    S3RE_MEMBER(2, kButtonDestroy, 0x134),
    S3RE_MEMBER(3, kButtonDestroy, 0x1a4),
    S3RE_MEMBER(4, kTextButtonDestroy, 0x214),             // 5..7
    S3RE_MEMBER(5, kTextButtonDestroy, 0x2a8),
    S3RE_MEMBER(6, kTextButtonDestroy, 0x33c),
    S3RE_MEMBER(7, kImageButtonDestroy, 0x3d0),            // 8..12
    S3RE_MEMBER(8, kImageButtonDestroy, 0x450),
    S3RE_MEMBER(9, kImageButtonDestroy, 0x4d0),
    S3RE_MEMBER(10, kImageButtonDestroy, 0x550),
    S3RE_MEMBER(11, kImageButtonDestroy, 0x5d0),
    S3RE_BLOCK(13, 12, s18, s38, s28, 0x650),              // 13..19
    S3RE_BLOCK(20, 18, s28, s18, s38, 0x694),              // 20..26
    S3RE_BLOCK(27, 25, s18, s28, s38, 0x6d8),              // 27..33
    S3RE_BLOCK(34, 32, s28, s18, s38, 0x71c),              // 34..40
    S3RE_BLOCK(41, 39, s18, s38, s48, 0x760),              // 41..47
    S3RE_BLOCK(48, 46, s28, s48, s58, 0x7a4),              // 48..54
    S3RE_MEMBER(53, kButtonDestroy, 0x7e8),                // 55..57
    S3RE_MEMBER(55, kButtonDestroy, 0x858),
    S3RE_MEMBER(56, kButtonDestroy, 0x8c8),
    S3RE_BLOCK(58, 57, s28, s48, s58, 0x938),              // 58..64
    S3RE_BLOCK(65, 63, s18, s48, s58, 0x97c),              // 65..71
    S3RE_MEMBER(70, kButtonDestroy, 0x9c0),                // 72, 73
    S3RE_MEMBER(72, kButtonDestroy, 0xa30),
    S3RE_MEMBER(73, kStaticTextDestroy, 0xaa0),            // 74..76
    S3RE_MEMBER(74, kStaticTextDestroy, 0xae4),
    S3RE_MEMBER(75, kStaticTextDestroy, 0xb28),
    S3RE_MEMBER(76, kButtonDestroy, 0xb6c),                // 77
    S3RE_BYVALUE(78), S3RE_BYVALUE(81), S3RE_BYVALUE(84), S3RE_BYVALUE(87), S3RE_BYVALUE(90),  // 78..92
};
#undef S3RE_BYVALUE
#undef S3RE_BLOCK
#undef S3RE_STR
#undef S3RE_MEMBER
static_assert(sizeof(kUnwind) / sizeof(kUnwind[0]) == 93);

String* StringOf(Frame& f, std::size_t which) { return which == kArg ? &f.argument : &f.s[which]; }

void UnwindFrame(std::uintptr_t self, Frame& f, int state, std::uint32_t flags) {
    while (state >= 0) {
        const FrameUnwind& e = kUnwind[state];
        if (e.flag == 0 || (flags & e.flag) != 0) {
            if (e.kind == kMember) {
                CallThis(e.destroy, self + e.at);
            } else {
                CallThis(e.destroy, StringOf(f, e.at));
            }
        }
        state = e.toState;
    }
}

struct Context {
    std::uintptr_t self;
    Frame& f;
    volatile int& state;
    std::uint8_t allocator;  // the low byte of graphicsData (esp+0x88)
    RECT rect;

    std::uint32_t Scale(std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
        return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
    }
    RECT ScaledValue(std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
        return *reinterpret_cast<const RECT*>(static_cast<std::uintptr_t>(Scale(x, y, right, bottom)));
    }
};


void NewButton(Context& c, std::size_t field, const RECT& rect) {
    S3RE_CALL(kButton, CButton_Construct)(c.self + field, nullptr, rect, 0, 1);
}

// M = string(string(text)) (text a C string; the allocator bytes `alloc`):
// `m` _Tidy'd at the current state, then states b, b + 1, b + 2 while the
// temporaries `a` and `b2` live.
void CopyText(Context& c, String* m, String* a, String* b2, const char* text, std::uint8_t alloc, int b,
              bool releaseInline) {
    m->allocator = alloc;
    msvc6::String_Tidy(m, nullptr, 0);
    c.state = b;
    if (text == nullptr) {
        return;
    }
    a->allocator = alloc;
    msvc6::String_Tidy(a, nullptr, 0);
    CallThis(S3RE_CALL(kAssignCharsN, msvc6::String_AssignChars), a, text,
             static_cast<std::uint32_t>(std::strlen(text)));
    b2->allocator = alloc;
    c.state = b + 1;
    msvc6::String_Tidy(b2, nullptr, 0);
    msvc6::String_AssignSubstr(b2, nullptr, a, 0, kAll);
    c.state = b + 2;
    msvc6::String_AssignSubstr(m, nullptr, b2, 0, msvc6::detail::Npos());
    c.state = b + 1;
    msvc6::String_Tidy(b2, nullptr, 1);
    if (releaseInline) {
        // 0x47841f: the first temporary's buffer released without clearing
        // it (state b + 1 kept).
        if (a->ptr != nullptr) {
            msvc6::detail::Release(a->ptr);
        }
        return;
    }
    c.state = b;
    msvc6::String_Tidy(a, nullptr, 1);
}

struct TextBlock {
    int b;
    Str m, a, b2;
    std::size_t field;
    bool scaled;
    RECT rect;  // scaled by ScaleBy4, or in pixels
};

// 0x477298 and the like: a CStaticText with an empty string.
void NewTextBlock(Context& c, const TextBlock& t) {
    Frame& f = c.f;
    String* m = &f.s[t.m];
    CopyText(c, m, &f.s[t.a], &f.s[t.b2], texts::kEmpty.c_str(), c.allocator, t.b, false);
    c.state = t.b + 3;
    RECT pixels = t.rect;
    const std::uint32_t rect = t.scaled ? c.Scale(t.rect.left, t.rect.top, t.rect.right, t.rect.bottom)
                                        : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&pixels));
    CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), c.self + t.field, rect, m, kFont);
    c.state = t.b + 6;
    msvc6::detail::Erase(m, 0, msvc6::detail::Npos());
    c.state = t.b + 5;
    msvc6::String_Tidy(m, nullptr, 1);
}


// 0x478335 and the like: a text set by value (the argument built in place;
// states g .. g + 2), then its format.
void SetTextByValue(Context& c, std::size_t field, const char* text, std::uint8_t alloc, int g,
                    bool releaseInline) {
    Frame& f = c.f;
    CopyText(c, &f.argument, &f.s[s58], &f.s[s68], text, alloc, g, releaseInline);
    c.state = 77;
    S3RE_CALL(kSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(c.self + field), nullptr, f.argument);
    CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), c.self + field, kTextFormat);
}

const char* Text(std::uint32_t address) { return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(address)); }

void AddChildren(Context& c, std::initializer_list<std::int32_t> children) {
    // Negative: the element of the embedded control at -offset; positive:
    // the control itself.
    for (const std::int32_t child : children) {
        const std::uintptr_t target = child < 0 ? ElementOf(c.self, static_cast<std::size_t>(-child))
                                                : c.self + static_cast<std::size_t>(child);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), c.self + kGroupPart, target);
    }
}

std::uint32_t Background(Context& c, std::uint32_t graphics, std::uint32_t image) {
    return *reinterpret_cast<const std::uint32_t*>(
        CallThis(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphics, &c.f.imageOut, image));
}

// 0x4780e1: mode 0.
void SetUpMode0(Context& c, std::uint32_t graphics) {
    const std::uintptr_t self = c.self;
    Field(self, kBackground) = Background(c, graphics, 0x20007);
    Field(self, 0x108) = 14;
    Field(self, 0x178) = 15;
    Field(self, 0x2ec) = 15;
    Field(self, 0x1e8) = 16;
    Field(self, 0x258) = 14;
    Field(self, 0x380) = 16;
    CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kCaptions[0], kCaptionFormat);
    CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kCaptions[0], kCaptionFontType);
    const std::pair<std::size_t, std::uint32_t> labels[] = {{0x650, 0x900ea}, {0x694, 0x900eb}, {0x6d8, 0x900ec}};
    for (const auto& [field, id] : labels) {
        CallThis(S3RE_CALL(kSetTextId, CStaticText_SetTextId), self + field, id);
        CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + field, kLabelFormat);
    }
    AddChildren(c, {-0xb6c, 0x650, 0x6d8, 0x694, -0xc4, -0x134, -0x1a4, -0x214, -0x2a8, -0x33c, 0xaa0});
}

// 0x4782c7: mode 1.
void SetUpMode1(Context& c, std::uint32_t graphics) {
    const std::uintptr_t self = c.self;
    Field(self, kBackground) = Background(c, graphics, 0x3c0004);
    Field(self, 0x494) = 18;
    Field(self, 0x89c) = 18;
    Field(self, 0x414) = 17;
    Field(self, 0x514) = 19;
    Field(self, 0x82c) = 17;
    Field(self, 0x90c) = 19;
    CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kCaptions[1], kCaptionFormat);
    CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kCaptions[1], kCaptionFontType);
    auto text = [&](std::uint32_t id) {
        const std::uint32_t index = CallThis(S3RE_CALL(kConfigDword28, GameConfig_Dword28), g_config.address());
        return Text(CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), graphics, id, index));
    };
    SetTextByValue(c, 0x71c, text(0x90126), c.allocator, 78, true);
    SetTextByValue(c, 0x760, text(0x90127), c.allocator, 81, true);
    // 0x4785b0: here the allocator bytes come from the argument's own
    // address (the original stores it in the slot it reads them from).
    const char* third = text(0x90128);
    SetTextByValue(c, 0x7a4, third, static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(&c.f.argument)), 84,
                   true);
    AddChildren(c, {-0xb6c, -0x3d0, -0x450, -0x4d0, 0x71c, 0x7a4, 0x760, -0x7e8, -0x8c8, -0x858, 0xae4});
}

// 0x4787f7: mode 2.
void SetUpMode2(Context& c, std::uint32_t graphics) {
    const std::uintptr_t self = c.self;
    Field(self, kBackground) = Background(c, graphics, 0x300001);
    Field(self, 0x594) = 20;
    Field(self, 0xa04) = 20;
    Field(self, 0x614) = 21;
    Field(self, 0xa74) = 21;
    CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kCaptions[2], kCaptionFormat);
    CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kCaptions[2], kCaptionFontType);
    SetTextByValue(c, 0x938,
                   Text(CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), graphics, 0x90164u, kAll)),
                   c.allocator, 87, false);
    // 0x478978: the allocator bytes from the text pointer (stored in the
    // slot they are read from).
    const std::uint32_t second = CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), graphics, 0x90165u, kAll);
    SetTextByValue(c, 0x97c, Text(second), static_cast<std::uint8_t>(second), 90, true);
    AddChildren(c, {-0xb6c, -0x550, -0x5d0, 0x938, 0x97c, -0x9c0, -0xa30, 0xb28});
}

}  // namespace

std::uintptr_t __fastcall CNationSelectDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                        std::uint32_t unused, std::uint32_t mode,
                                                        std::uint32_t mostDerived);
using NationSelectConstructFn = decltype(&CNationSelectDialog_Construct);

S3RE_HOOK(0x00476f10, CNationSelectDialog_Construct, NationSelectConstructFn,
          Original_CNationSelectDialog_Construct, CNationSelectDialog_Construct);

// Purpose: Builds the race selection screen (and, by `mode`, two related
// pages of the same dialog): its buttons, picture buttons and texts, and
// picks the background and the children shown for the page.
std::uintptr_t __fastcall CNationSelectDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                        std::uint32_t, std::uint32_t mode,
                                                        std::uint32_t mostDerived) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    volatile int state = -1;
    volatile std::uint32_t flags = 0;
    Context c{self, f, state, static_cast<std::uint8_t>(graphicsData), {}};
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCNationSelectDialog;
            Field(self, kGroupVbPtr) = vbtables::kCNationSelectDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            flags = kBuiltBase;
            state = 0;
        }
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, 0, 0);
        state = 1;
        Field(self, kMode) = mode;

        // 0x476f94: the buttons.
        NewButton(c, kButtons[0], c.ScaledValue(81, 24, 118, 118));
        state = 2;
        NewButton(c, kButtons[1], c.ScaledValue(35, 24, 71, 91));
        state = 3;
        NewButton(c, kButtons[2], c.ScaledValue(124, 24, 161, 91));
        state = 4;
        const struct {
            std::int32_t x, y, right, bottom;
            std::uint32_t text;
        } textButtons[] = {{60, 110, 86, 121, 0x9002d}, {14, 41, 40, 52, 0x9002e}, {166, 50, 192, 61, 0x9002f}};
        for (int i = 0; i < 3; ++i) {
            const auto& t = textButtons[i];
            CallThis(S3RE_CALL(kTextButtonId, CTextButton_ConstructTextId), self + kTextButtons[i],
                     c.Scale(t.x, t.y, t.right, t.bottom), t.text, 0u, kButtonStyle, 1u);
            state = 5 + i;
        }
        const struct {
            RECT rect;
            std::uint32_t image, a;
        } imageButtons[] = {{{635, 174, 755, 365}, 0x3c0000, 0},
                            {{70, 281, 278, 448}, 0x3c0000, 1},
                            {{419, 35, 521, 235}, 0x3c0000, 2},
                            {{46, 104, 209, 387}, 0x300002, 1},
                            {{381, 416, 589, 597}, 0x300002, 0}};
        for (int i = 0; i < 5; ++i) {
            RECT rect = imageButtons[i].rect;
            const std::uint32_t a = imageButtons[i].a;
            CallThis(S3RE_CALL(kImageButton, CImageButton_Construct), self + kImageButtons[i], &rect, 0u,
                     imageButtons[i].image, kAll, a, a, 1u);
            state = 8 + i;
        }

        // 0x477298: the static texts and the buttons between them.
        constexpr RECT kTextRect4{575, 388, 677, 422};
        constexpr RECT kTextRect5{49, 424, 151, 485};
        constexpr RECT kTextRect6{521, 96, 621, 130};
        constexpr RECT kTextRect7{63, 401, 170, 441};
        constexpr RECT kTextRect8{613, 495, 721, 535};
        NewTextBlock(c, {13, s18, s38, s28, 0x650, true, {83, 126, 115, 136}});
        NewTextBlock(c, {20, s28, s18, s38, 0x694, true, {27, 89, 59, 99}});
        NewTextBlock(c, {27, s18, s28, s38, 0x6d8, true, {146, 89, 178, 99}});
        NewTextBlock(c, {34, s28, s18, s38, 0x71c, false, kTextRect4});
        NewTextBlock(c, {41, s18, s38, s48, 0x760, false, kTextRect5});
        NewTextBlock(c, {48, s28, s48, s58, 0x7a4, false, kTextRect6});
        NewButton(c, kMidButtons[0], kTextRect4);
        state = 55;
        NewButton(c, kMidButtons[1], kTextRect5);
        state = 56;
        NewButton(c, kMidButtons[2], kTextRect6);
        state = 57;
        NewTextBlock(c, {58, s28, s48, s58, 0x938, false, kTextRect7});
        NewTextBlock(c, {65, s18, s48, s58, 0x97c, false, kTextRect8});
        NewButton(c, kLowButtons[0], kTextRect7);
        state = 72;
        NewButton(c, kLowButtons[1], kTextRect8);
        state = 73;

        // 0x477f8d: the captions and the close button.
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaptions[0], c.Scale(72, 9, 130, 15),
                 kCaptionText, kFont);
        state = 74;
        RECT caption2{285, 534, 512, 564};
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaptions[1], &caption2, kCaptionText,
                 kFont);
        state = 75;
        RECT caption3{284, 24, 515, 64};
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaptions[2], &caption3, kCaptionText,
                 kFont);
        state = 76;
        NewButton(c, kCloseButton, c.ScaledValue(0, 0, 1, 1));
        StoreDialogVtables(self, vtables::kCNationSelectDialog, vtables::kCNationSelectDialog_group,
                           vtables::kCNationSelectDialog_element, kVtorDispBase);
        state = 77;
        Field(self, kFlagBB0) = 1;

        // 0x4780d3: the page.
        if (Field(self, kMode) == 0) {
            SetUpMode0(c, graphicsData);
        } else if (Field(self, kMode) == 1) {
            SetUpMode1(c, graphicsData);
        } else if (Field(self, kMode) == 2) {
            SetUpMode2(c, graphicsData);
        }
        CallThis(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, self + kCloseButton);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, f, state, flags);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene; every callee a recording stub (the controls' constructors give
// them a vbptr to a scene element; strings by contents) except the string
// functions; one case in four makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kTexts = 0x1400;  // 8 texts of 0x40
constexpr std::size_t kChildElement = 0x3c00;
constexpr std::size_t kVbTables = 0x3e00;

std::uint32_t Addr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void GiveElement(std::uint32_t object) {
    const std::uint32_t element = scene::SceneAt(kChildElement);
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(object + 4)) = object + 0x10;
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(object + 0x14)) = element - (object + 4);
}

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

std::uint32_t __fastcall ButtonStub(std::uint32_t self, void*, RECT rect, std::uint32_t a, std::uint32_t b) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     a, b};
    dt::LogCall(kButton, self, values, 6);
    GiveElement(self);
    return self;
}

// The by-value string's contents (its allocator byte not: see
// known-differences), then destroyed as the callee does.
void __fastcall SetTextStub(std::uint32_t self, void*, String text) {
    const std::uint32_t values[1] = {dt::StringContents(Addr(&text))};
    msvc6::String_Destroy(&text, nullptr);
    dt::LogCall(kSetText, self, values, 1);
}

void Compare(test::Context& ctx, NationSelectConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kSetCancelButton, 1>()
        .This<kGuiImage, 2>()
        .This<kTextAddress, 2>()
        .This<kScaleBy4, 5>()
        .This<kButtonDestroy, 0>()
        .This<kTextButtonId, 5>()
        .This<kTextButtonDestroy, 0>()
        .This<kImageButton, 7>()
        .This<kImageButtonDestroy, 0>()
        .This<kStaticText, 3>()
        .This<kStaticTextId, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kSetTextId, 1>()
        .This<kSetFormat, 1>()
        .This<kSetFontType, 1>()
        .This<kGroupAddChild, 1>()
        .This<kConfigDword28, 0>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub))
        .Custom(kButton, reinterpret_cast<const void*>(&ButtonStub))
        .Custom(kSetText, reinterpret_cast<const void*>(&SetTextStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kStaticText), 2u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            *eax = rng.Chance(1, 8) ? 0 : scene::SceneAt(kTexts + (args[0] & 7) * 0x40);
        } else if (id == kTextButtonId || id == kImageButton) {
            GiveElement(self);
            *eax = self;
        }
        return true;
    };

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        if (fill.Chance(1, 2)) {
            scene::Put32(kThis + kElementVbPtr, vbtables::kCNationSelectDialog);
        } else {
            dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
        }
        scene::Put32(kChildElement, scene::ThisVtableAddress());
        for (std::size_t t = 0; t < 8; ++t) {
            scene::PutText(fill, kTexts + t * 0x40);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t unused = fill.Next32();
        const std::uint32_t mode = fill.Chance(1, 8) ? fill.Next32() : fill.Below(3);
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(70)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(
                Original_CNationSelectDialog_Construct(self, nullptr, graphics, unused, mode, most));
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(ours(self, nullptr, graphics, unused, mode, most));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CNationSelectDialog", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: +0xbb0 not set.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t unused, std::uint32_t mode, std::uint32_t mostDerived) {
    const std::uintptr_t result = CNationSelectDialog_Construct(self, edx, graphicsData, unused, mode, mostDerived);
    Field(self, kFlagBB0) = 0;
    return result;
}

}  // namespace

S3RE_TEST(NationSelectDialogConstruct_MatchOriginal) {
    Compare(ctx, &CNationSelectDialog_Construct, 1500);
}

S3RE_TEST(NationSelectDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
