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

#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/dialog_builder.h"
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
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config_fields.cpp
// graphics/graphics_helpers.cpp
// ui/controls.cpp
std::uintptr_t __fastcall CStaticText_ConstructTextId(s3re::game::ui::CStaticText* self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
s3re::game::ui::CTextButton* __fastcall CTextButton_ConstructTextId(s3re::game::ui::CTextButton* self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
// ui/ui_control_constructors.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
void* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

using msvc6::String;
using namespace ui::dialog;
namespace build = ui::build;
using ui::CImageButton;
using ui::CScreenElement;
using ui::CStaticText;
using ui::CTextButton;
using ui::StoreOwnVtables;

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
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kDialogEnd = offsetof(CNationSelectDialog, race_picture0);
constexpr std::size_t kElement = sizeof(CNationSelectDialog) + 4;  // behind the vtordisp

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
    S3RE_MEMBER(1, kButtonDestroy, offsetof(CNationSelectDialog, race_picture0)),                  // 2..4
    S3RE_MEMBER(2, kButtonDestroy, offsetof(CNationSelectDialog, race_picture1)),
    S3RE_MEMBER(3, kButtonDestroy, offsetof(CNationSelectDialog, race_picture2)),
    S3RE_MEMBER(4, kTextButtonDestroy, offsetof(CNationSelectDialog, race_button0)),             // 5..7
    S3RE_MEMBER(5, kTextButtonDestroy, offsetof(CNationSelectDialog, race_button1)),
    S3RE_MEMBER(6, kTextButtonDestroy, offsetof(CNationSelectDialog, race_button2)),
    S3RE_MEMBER(7, kImageButtonDestroy, offsetof(CNationSelectDialog, campaign_button0)),            // 8..12
    S3RE_MEMBER(8, kImageButtonDestroy, offsetof(CNationSelectDialog, campaign_button1)),
    S3RE_MEMBER(9, kImageButtonDestroy, offsetof(CNationSelectDialog, campaign_button2)),
    S3RE_MEMBER(10, kImageButtonDestroy, offsetof(CNationSelectDialog, campaign_button3)),
    S3RE_MEMBER(11, kImageButtonDestroy, offsetof(CNationSelectDialog, campaign_button4)),
    S3RE_BLOCK(13, 12, s18, s38, s28, offsetof(CNationSelectDialog, race_label0)),              // 13..19
    S3RE_BLOCK(20, 18, s28, s18, s38, offsetof(CNationSelectDialog, race_label1)),              // 20..26
    S3RE_BLOCK(27, 25, s18, s28, s38, offsetof(CNationSelectDialog, race_label2)),              // 27..33
    S3RE_BLOCK(34, 32, s28, s18, s38, offsetof(CNationSelectDialog, mission_cd_text0)),              // 34..40
    S3RE_BLOCK(41, 39, s18, s38, s48, offsetof(CNationSelectDialog, mission_cd_text1)),              // 41..47
    S3RE_BLOCK(48, 46, s28, s48, s58, offsetof(CNationSelectDialog, mission_cd_text2)),              // 48..54
    S3RE_MEMBER(53, kButtonDestroy, offsetof(CNationSelectDialog, mission_cd_picture0)),                // 55..57
    S3RE_MEMBER(55, kButtonDestroy, offsetof(CNationSelectDialog, mission_cd_picture1)),
    S3RE_MEMBER(56, kButtonDestroy, offsetof(CNationSelectDialog, mission_cd_picture2)),
    S3RE_BLOCK(58, 57, s28, s48, s58, offsetof(CNationSelectDialog, amazon_text0)),              // 58..64
    S3RE_BLOCK(65, 63, s18, s48, s58, offsetof(CNationSelectDialog, amazon_text1)),              // 65..71
    S3RE_MEMBER(70, kButtonDestroy, offsetof(CNationSelectDialog, amazon_picture0)),                // 72, 73
    S3RE_MEMBER(72, kButtonDestroy, offsetof(CNationSelectDialog, amazon_picture1)),
    S3RE_MEMBER(73, kStaticTextDestroy, offsetof(CNationSelectDialog, caption0)),            // 74..76
    S3RE_MEMBER(74, kStaticTextDestroy, offsetof(CNationSelectDialog, caption1)),
    S3RE_MEMBER(75, kStaticTextDestroy, offsetof(CNationSelectDialog, caption2)),
    S3RE_MEMBER(76, kButtonDestroy, offsetof(CNationSelectDialog, close_button)),                // 77
    S3RE_BYVALUE(78), S3RE_BYVALUE(81), S3RE_BYVALUE(84), S3RE_BYVALUE(87), S3RE_BYVALUE(90),  // 78..92
};
#undef S3RE_BYVALUE
#undef S3RE_BLOCK
#undef S3RE_STR
#undef S3RE_MEMBER
static_assert(sizeof(kUnwind) / sizeof(kUnwind[0]) == 93);

String* StringOf(Frame& f, std::size_t which) { return which == kArg ? &f.argument : &f.s[which]; }

void UnwindFrame(CNationSelectDialog* dialog, Frame& f, int state, std::uint32_t flags) {
    while (state >= 0) {
        const FrameUnwind& e = kUnwind[state];
        if (e.flag == 0 || (flags & e.flag) != 0) {
            if (e.kind == kMember) {
                CallThis(e.destroy, build::Address(dialog) + e.at);
            } else {
                CallThis(e.destroy, StringOf(f, e.at));
            }
        }
        state = e.toState;
    }
}

struct Context {
    CNationSelectDialog* dialog;
    Frame& f;
    volatile int& state;
    std::uint8_t allocator;  // the low byte of graphicsData (esp+0x88)
    build::Layout layout;
};

void NewButton(CButton& button, const RECT& rect) { button.Construct(rect, 0, 1); }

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
    a->AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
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
    CStaticText& control;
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
    const RECT* rect =
        t.scaled ? c.layout.At(t.rect.left, t.rect.top, t.rect.right, t.rect.bottom) : &pixels;
    t.control.Construct(rect, m, kFont);
    c.state = t.b + 6;
    msvc6::detail::Erase(m, 0, msvc6::detail::Npos());
    c.state = t.b + 5;
    msvc6::String_Tidy(m, nullptr, 1);
}

// 0x478335 and the like: a text set by value (the argument built in place;
// states g .. g + 2), then its format.
void SetTextByValue(Context& c, CStaticText& control, const char* text, std::uint8_t alloc, int g,
                    bool releaseInline) {
    Frame& f = c.f;
    CopyText(c, &f.argument, &f.s[s58], &f.s[s68], text, alloc, g, releaseInline);
    c.state = 77;
    S3RE_CALL(kSetText, CStaticText_SetText)(&control, nullptr, f.argument);
    control.SetFormat(kTextFormat);
}

void AddChildren(CNationSelectDialog* dialog, std::initializer_list<CScreenElement*> children) {
    for (CScreenElement* const child : children) {
        dialog->AddChild(child);
    }
}

std::uint32_t Background(Context& c, gfx::CGraphicsData* graphics, std::uint32_t image) {
    return *build::As<const std::uint32_t>(graphics->GuiImagePointer(build::Address(&c.f.imageOut), image));
}

void SetCaption(CStaticText& caption) {
    caption.SetFormat(kCaptionFormat);
    caption.SetFontType(kCaptionFontType);
}

// 0x4780e1: mode 0.
void SetUpMode0(Context& c, gfx::CGraphicsData* graphics) {
    CNationSelectDialog* const dialog = c.dialog;
    dialog->background = Background(c, graphics, 0x20007);
    dialog->race_picture0.command_id = 14;
    dialog->race_picture1.command_id = 15;
    dialog->race_button1.command_id = 15;
    dialog->race_picture2.command_id = 16;
    dialog->race_button0.command_id = 14;
    dialog->race_button2.command_id = 16;
    SetCaption(dialog->caption0);
    const std::pair<CStaticText*, std::uint32_t> labels[] = {
        {&dialog->race_label0, 0x900ea}, {&dialog->race_label1, 0x900eb}, {&dialog->race_label2, 0x900ec}};
    for (const auto& [label, id] : labels) {
        label->SetTextId(id);
        label->SetFormat(kLabelFormat);
    }
    AddChildren(dialog, {dialog->close_button.Element(), &dialog->race_label0, &dialog->race_label2,
                         &dialog->race_label1, dialog->race_picture0.Element(), dialog->race_picture1.Element(),
                         dialog->race_picture2.Element(), dialog->race_button0.Element(),
                         dialog->race_button1.Element(), dialog->race_button2.Element(), &dialog->caption0});
}

// 0x4782c7: mode 1.
void SetUpMode1(Context& c, gfx::CGraphicsData* graphics) {
    CNationSelectDialog* const dialog = c.dialog;
    dialog->background = Background(c, graphics, 0x3c0004);
    dialog->campaign_button1.command_id = 18;
    dialog->mission_cd_picture1.command_id = 18;
    dialog->campaign_button0.command_id = 17;
    dialog->campaign_button2.command_id = 19;
    dialog->mission_cd_picture0.command_id = 17;
    dialog->mission_cd_picture2.command_id = 19;
    SetCaption(dialog->caption1);
    auto text = [&](std::uint32_t id) {
        const std::uint32_t index = g_config.get().Dword28();
        return build::As<const char>(graphics->TextAddress(id, index));
    };
    SetTextByValue(c, dialog->mission_cd_text0, text(0x90126), c.allocator, 78, true);
    SetTextByValue(c, dialog->mission_cd_text1, text(0x90127), c.allocator, 81, true);
    // 0x4785b0: here the allocator bytes come from the argument's own
    // address (the original stores it in the slot it reads them from).
    const char* third = text(0x90128);
    SetTextByValue(c, dialog->mission_cd_text2, third,
                   static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(&c.f.argument)), 84, true);
    AddChildren(dialog,
                {dialog->close_button.Element(), dialog->campaign_button0.Element(), dialog->campaign_button1.Element(),
                 dialog->campaign_button2.Element(), &dialog->mission_cd_text0, &dialog->mission_cd_text2,
                 &dialog->mission_cd_text1, dialog->mission_cd_picture0.Element(),
                 dialog->mission_cd_picture2.Element(), dialog->mission_cd_picture1.Element(), &dialog->caption1});
}

// 0x4787f7: mode 2.
void SetUpMode2(Context& c, gfx::CGraphicsData* graphics) {
    CNationSelectDialog* const dialog = c.dialog;
    dialog->background = Background(c, graphics, 0x300001);
    dialog->campaign_button3.command_id = 20;
    dialog->amazon_picture0.command_id = 20;
    dialog->campaign_button4.command_id = 21;
    dialog->amazon_picture1.command_id = 21;
    SetCaption(dialog->caption2);
    SetTextByValue(c, dialog->amazon_text0, build::As<const char>(graphics->TextAddress(0x90164u, kAll)), c.allocator,
                   87, false);
    // 0x478978: the allocator bytes from the text pointer (stored in the
    // slot they are read from).
    const std::uint32_t second = graphics->TextAddress(0x90165u, kAll);
    SetTextByValue(c, dialog->amazon_text1, build::As<const char>(second), static_cast<std::uint8_t>(second), 90, true);
    AddChildren(dialog, {dialog->close_button.Element(), dialog->campaign_button3.Element(),
                         dialog->campaign_button4.Element(), &dialog->amazon_text0, &dialog->amazon_text1,
                         dialog->amazon_picture0.Element(), dialog->amazon_picture1.Element(), &dialog->caption2});
}

}  // namespace

s3re::game::CNationSelectDialog* __fastcall CNationSelectDialog_Construct(s3re::game::CNationSelectDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                                        menus::CDrawThread* unused, std::uint32_t mode,
                                                        std::uint32_t mostDerived);
using NationSelectConstructFn = decltype(&CNationSelectDialog_Construct);

S3RE_HOOK(0x00476f10, CNationSelectDialog_Construct, decltype(&CNationSelectDialog_Construct),
          Original_CNationSelectDialog_Construct, CNationSelectDialog_Construct);

// Purpose: Builds the race selection screen (and, by `mode`, two related
// pages of the same dialog): its buttons, picture buttons and texts, and
// picks the background and the children shown for the page.
s3re::game::CNationSelectDialog* __fastcall CNationSelectDialog_Construct(CNationSelectDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                        menus::CDrawThread*, std::uint32_t mode,
                                                        std::uint32_t mostDerived) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    volatile int state = -1;
    volatile std::uint32_t flags = 0;
    Context c{dialog, f, state, static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(graphicsData)), {}};
    __try {
        if (mostDerived != 0) {
            build::StartMostDerived(dialog, vbtables::kCNationSelectDialog, vbtables::kCNationSelectDialog_group);
            flags = kBuiltBase;
            state = 0;
        }
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        dialog->CDialog::Construct(screen, 0, 0);
        state = 1;
        dialog->mode = mode;

        // 0x476f94: the buttons.
        NewButton(dialog->race_picture0, *c.layout.At(81, 24, 118, 118));
        state = 2;
        NewButton(dialog->race_picture1, *c.layout.At(35, 24, 71, 91));
        state = 3;
        NewButton(dialog->race_picture2, *c.layout.At(124, 24, 161, 91));
        state = 4;
        const struct {
            CTextButton& button;
            std::uint32_t x, y, right, bottom;
            std::uint32_t text;
        } textButtons[] = {{dialog->race_button0, 60, 110, 86, 121, 0x9002d},
                           {dialog->race_button1, 14, 41, 40, 52, 0x9002e},
                           {dialog->race_button2, 166, 50, 192, 61, 0x9002f}};
        for (int i = 0; i < 3; ++i) {
            const auto& t = textButtons[i];
            t.button.ConstructTextId(c.layout.At(t.x, t.y, t.right, t.bottom), t.text, 0, kButtonStyle, 1);
            state = 5 + i;
        }
        const struct {
            CImageButton& button;
            RECT rect;
            std::uint32_t image, a;
        } imageButtons[] = {{dialog->campaign_button0, {635, 174, 755, 365}, 0x3c0000, 0},
                            {dialog->campaign_button1, {70, 281, 278, 448}, 0x3c0000, 1},
                            {dialog->campaign_button2, {419, 35, 521, 235}, 0x3c0000, 2},
                            {dialog->campaign_button3, {46, 104, 209, 387}, 0x300002, 1},
                            {dialog->campaign_button4, {381, 416, 589, 597}, 0x300002, 0}};
        for (int i = 0; i < 5; ++i) {
            RECT rect = imageButtons[i].rect;
            const std::uint32_t a = imageButtons[i].a;
            imageButtons[i].button.Construct(&rect, 0u, imageButtons[i].image, kAll, a, a, 1u);
            state = 8 + i;
        }

        // 0x477298: the static texts and the buttons between them.
        constexpr RECT kTextRect4{575, 388, 677, 422};
        constexpr RECT kTextRect5{49, 424, 151, 485};
        constexpr RECT kTextRect6{521, 96, 621, 130};
        constexpr RECT kTextRect7{63, 401, 170, 441};
        constexpr RECT kTextRect8{613, 495, 721, 535};
        NewTextBlock(c, {13, s18, s38, s28, dialog->race_label0, true, {83, 126, 115, 136}});
        NewTextBlock(c, {20, s28, s18, s38, dialog->race_label1, true, {27, 89, 59, 99}});
        NewTextBlock(c, {27, s18, s28, s38, dialog->race_label2, true, {146, 89, 178, 99}});
        NewTextBlock(c, {34, s28, s18, s38, dialog->mission_cd_text0, false, kTextRect4});
        NewTextBlock(c, {41, s18, s38, s48, dialog->mission_cd_text1, false, kTextRect5});
        NewTextBlock(c, {48, s28, s48, s58, dialog->mission_cd_text2, false, kTextRect6});
        NewButton(dialog->mission_cd_picture0, kTextRect4);
        state = 55;
        NewButton(dialog->mission_cd_picture1, kTextRect5);
        state = 56;
        NewButton(dialog->mission_cd_picture2, kTextRect6);
        state = 57;
        NewTextBlock(c, {58, s28, s48, s58, dialog->amazon_text0, false, kTextRect7});
        NewTextBlock(c, {65, s18, s48, s58, dialog->amazon_text1, false, kTextRect8});
        NewButton(dialog->amazon_picture0, kTextRect7);
        state = 72;
        NewButton(dialog->amazon_picture1, kTextRect8);
        state = 73;

        // 0x477f8d: the captions and the close button.
        dialog->caption0.ConstructTextId(c.layout.At(72, 9, 130, 15), kCaptionText, kFont);
        state = 74;
        RECT caption2{285, 534, 512, 564};
        dialog->caption1.ConstructTextId(&caption2, kCaptionText, kFont);
        state = 75;
        RECT caption3{284, 24, 515, 64};
        dialog->caption2.ConstructTextId(&caption3, kCaptionText, kFont);
        state = 76;
        NewButton(dialog->close_button, *c.layout.At(0, 0, 1, 1));
        StoreOwnVtables(dialog, vtables::kCNationSelectDialog, vtables::kCNationSelectDialog_group,
                        vtables::kCNationSelectDialog_element);
        state = 77;
        dialog->close_button.command_id = 1;

        // 0x4780d3: the page.
        auto* const graphics = graphicsData;
        if (dialog->mode == 0) {
            SetUpMode0(c, graphics);
        } else if (dialog->mode == 1) {
            SetUpMode1(c, graphics);
        } else if (dialog->mode == 2) {
            SetUpMode2(c, graphics);
        }
        dialog->SetCancelButton(reinterpret_cast<std::uintptr_t>(&dialog->close_button));
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(dialog, f, state, flags);
        }
    }
    return dialog;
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
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                Original_CNationSelectDialog_Construct(reinterpret_cast<s3re::game::CNationSelectDialog*>(self), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(graphics), reinterpret_cast<s3re::game::menus::CDrawThread*>(unused), mode, most)));
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ours(reinterpret_cast<s3re::game::CNationSelectDialog*>(self), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(graphics), reinterpret_cast<s3re::game::menus::CDrawThread*>(unused), mode, most)));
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
std::uintptr_t __fastcall WrongConstruct(CNationSelectDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                         menus::CDrawThread* unused, std::uint32_t mode, std::uint32_t mostDerived) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CNationSelectDialog_Construct(self, edx, graphicsData, unused, mode, mostDerived));
    reinterpret_cast<CNationSelectDialog*>(self)->close_button.command_id = 0;
    return result;
}

}  // namespace

S3RE_TEST(NationSelectDialogConstruct_MatchOriginal) {
    Compare(ctx, &CNationSelectDialog_Construct, 1500);
}

S3RE_TEST(NationSelectDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(&WrongConstruct), 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
