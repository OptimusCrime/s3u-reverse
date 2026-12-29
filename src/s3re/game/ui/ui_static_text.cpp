// CStaticText (RTTI name; vtable 0x65615c), the text label of the menus and
// the tooltip: a CStaticControl (screen_element.cpp) with a text.
//
// Layout (beyond the CStaticControl part): +0x1f byte "visible?" (set to 1),
// +0x20 byte 0, +0x28 the text (std::string), +0x38 byte 0, +0x3c `format`,
// the DrawTextA format (0x24 when 0 is passed), +0x40 `font_type`, the
// Dialog font/colour index (5 by default; the tooltip sets 0xc).
//
// CStaticText::CStaticText (0x0041c3e0): (const RECT* rect, const string&
//   text, font) ret 0Ch: CStaticControl(rect); the text member is an inlined
//   copy of `text` (string(text, 0, npos)) whose allocator byte is the low
//   byte of `rect` (the compiler let the empty allocator share rect's stack
//   slot); the fields above. EAX = this.
// CStaticText::CStaticText (0x0041c680, text-id variant): (const RECT*,
//   text id, font) ret 0xc: CStaticControl(rect) 0x41c3c0; +0x20 = 0; the
//   text empty (allocator byte = the low byte of rect); +0x38 = 0, font
//   (0x24 for 0), style 5, vtable 0x65615c, flag1f = 1; then the text as
//   in CTextButton's text-id variant (GraphicsData on the label itself).
//   EAX = this. When a callee throws, the text (~string, around
//   GraphicsData / TextAddress), then the CStaticControl part
//   (~CStaticControl 0x41d9b0) are destroyed (framework::UndoOnUnwind).
// CStaticText_SetFontType (0x0041ca60, our name; was SetStyle): (font type)
//   ret 4: +0x40 (font_type) = it; EAX = it.
// CStaticText::~CStaticText (0x0041c580): the text's ~string inlined (as
//   0x401b60: split a shared buffer, erase, release), then
//   CScreenElement::~CScreenElement 0x4156b0. EAX = the latter's.
// CStaticText::SetText (0x0041c810): (std::string text by value) ret 0x10:
//   text member = text (assign(text, 0, npos) inlined: a non-empty text with
//   a count below 0xfe is shared, otherwise copied; its self-assignment
//   branch is dead, the argument is a copy), then the element's Invalidate
//   (slot 0x1c), then the argument's ~string inlined (split, erase, _Tidy
//   (true)). EAX = what that last _Tidy left: 0 without a buffer, otherwise
//   operator delete's (after the split the buffer is never shared, so the
//   decrement path is dead). Callers (CUpDown::UpdateText, CProgressBar::
//   SetProgress, CListView::SetCellText) return it.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/text_by_id.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h).
void __cdecl HostCrt_Free(void* block);  // msvc6/host_crt_heap.cpp, naked
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void*);

// screen_element.cpp

namespace {

// A label without its own font uses font id 36 (0x24);
// style 5 (meaning not known) is every new label's.
constexpr std::uint32_t kDefaultFormat = 36;  // DT_VCENTER | DT_SINGLELINE
constexpr std::uint32_t kDefaultFontType = 5;

using msvc6::String;
using ui::CStaticText;

}  // namespace

using SetFontTypeFn = std::uint32_t(__fastcall*)(ui::CStaticText* self, void* edx, std::uint32_t fontType);

ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void* edx, const PixelRect* rect, const String* text,
                                       std::uint32_t font);
void __fastcall CStaticText_SetFontType(ui::CStaticText* self, void* edx, std::uint32_t fontType);

using StaticTextDestroyFn = std::uint32_t(__fastcall*)(s3re::game::ui::CStaticText* self, void* edx);
void __fastcall CStaticText_Destroy(s3re::game::ui::CStaticText* self, void* edx);
S3RE_HOOK(0x0041c580, CStaticText_Destroy, decltype(&CStaticText_Destroy), Original_CStaticText_Destroy, CStaticText_Destroy);

constexpr std::uintptr_t kScreenElementDestroy = 0x004156b0;  // CScreenElement::~CScreenElement (ours)

ui::CStaticText::~CStaticText() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    msvc6::String_Destroy(&text, nullptr);
}

// Purpose: Destructor of a text label: releases its text, then destroys
// the element part.
void __fastcall CStaticText_Destroy(s3re::game::ui::CStaticText* self, void* /*edx*/) {
    self->CStaticText::~CStaticText();
}

using StaticTextCtorFn = decltype(&CStaticText_Construct);
S3RE_HOOK(0x0041c3e0, CStaticText_Construct, StaticTextCtorFn, Original_CStaticText_Construct,
          CStaticText_Construct);

ui::CStaticText::CStaticText(const PixelRect* place, const String* label, std::uint32_t font) : CStaticControl(place) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    unk20 = 0;
    const auto allocator = msvc6::AllocatorByteFrom(place);
    msvc6::String_FromSubstr(&text, nullptr, label, 0, msvc6::detail::Npos(), &allocator);
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    flag1f = 1;
}

// Purpose: Constructor of a text label of the menus (also the tooltip's).
ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void* /*edx*/, const PixelRect* rect, const String* text,
                                       std::uint32_t font) {
    return ::new (self) CStaticText(rect, text, font);
}

ui::CStaticText::CStaticText(const PixelRect* place, std::uint32_t textId, std::uint32_t font) : CStaticControl(place) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    unk20 = 0;
    EmptyString(text, msvc6::AllocatorByteFrom(place));
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    flag1f = 1;
    framework::UndoOnUnwind([&] { msvc6::String_AssignTextOrEmpty(&text, nullptr, TextById(this, textId)); },
                            [&] { msvc6::String_Destroy(&text, nullptr); });  // state 1
}

// Purpose: Builds a text label showing a text from the game's text table.
ui::CStaticText* __fastcall CStaticText_ConstructTextId(s3re::game::ui::CStaticText* self, void*, const PixelRect* rect,
                                                      std::uint32_t textId, std::uint32_t font) {
    return ::new (self) CStaticText(rect, textId, font);
}

using StaticTextConstructIdFn = decltype(&CStaticText_ConstructTextId);
S3RE_HOOK(0x0041c680, CStaticText_ConstructTextId, StaticTextConstructIdFn, Original_CStaticText_ConstructTextId,
          CStaticText_ConstructTextId);

S3RE_HOOK(0x0041ca60, CStaticText_SetFontType,decltype(&CStaticText_SetFontType), Original_CStaticText_SetFontType, CStaticText_SetFontType);

// Purpose: Sets a text label's font type (the Dialog font and colour index;
// the tooltip uses 0xc).
void __fastcall CStaticText_SetFontType(ui::CStaticText* self, void* /*edx*/, std::uint32_t fontType) {
    self->font_type = fontType;
}

using SetTextFn = std::uint32_t(__fastcall*)(ui::CStaticText* self, void* edx, String text);
void __fastcall CStaticText_SetText(ui::CStaticText* self, void* edx, String text);
S3RE_HOOK(0x0041c810, CStaticText_SetText,decltype(&CStaticText_SetText), Original_CStaticText_SetText, CStaticText_SetText);

namespace {
void Invalidate(ui::CStaticText* self) {
    self->Invalidate();
}
}  // namespace

// Purpose: Changes a text label's text (and redraws it). Used by the menus
// for every label whose text changes: numbers of spinners and progress bars,
// list cells, dialog titles.
void __fastcall CStaticText_SetText(ui::CStaticText* self, void* /*edx*/, String text) {
    msvc6::String_AssignSubstr(&self->text, nullptr, &text, 0, msvc6::detail::Npos());
    self->Invalidate();
    // The by-value argument's destructor (0x41c93f..0x41c9d7).
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&text);
}

}  // namespace s3re::game
