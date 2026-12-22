// CTextButton's construction and destruction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and controls_layout.h).
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
//
// CTextButton::CTextButton (0x0041b470): (const RECT*, const string& text,
//   toggle, GFX file, most derived) ret 0x14, and the text-id variant
//   (0x0041b640, a text id instead of the string): most derived: vbptr =
//   0x6560cc and CScreenElement() on +0x74. CImageButton(rect, toggle,
//   file, frames 0, 1, -1, 0); the text (+0x5c, its allocator byte = the
//   low byte of "most derived") = text (an inlined assign(text, 0, npos);
//   the text-id variant: after the vtables, TextAddress(id, -1) of the
//   element's graphics data or "", through a temporary as
//   assign_cstr_or_empty 0x413d70 does); style (+0x6c) = 4; vtables
//   0x6560c8 / 0x656044, vtordisp vbtable[1] - 0x70. EAX = this.
// CTextButton::~CTextButton (0x0042ab70, this = +0x74): the text's
//   ~string inlined, then ~CButton (this - 0x24). EAX unused.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: the
// CImageButton part (thunk 0x41b630), the text-id variant also the text
// (~string) around GraphicsData / TextAddress (its last state, a temporary
// inside the text assignment, is not mirrored: that assignment throws only
// when an allocation fails).

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/ui/text_by_id.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl AdjustorThunk_41b630();  // msvc6/thunks_adjustor.cpp, naked
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/button.cpp
void __fastcall CButton_Destroy(ui::ElementThis<CButton>* self, void*);

namespace {

constexpr std::uint32_t kTextButtonStyle = 4;
constexpr std::uint32_t kTextButtonPressedFrame = 1;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::uintptr_t kImageButtonDestroyThunk = 0x0041b630;  // ~CImageButton through its adjustor thunk

// ~CImageButton, which is ~CButton: the adjustor thunk 0x41b630.
void __fastcall CImageButton_DestroyThunk(ui::ElementThis<ui::CImageButton>* self, void*) {
    CButton_Destroy(ui::ElementPlace<CButton>(ui::ObjectFromElement<ui::CImageButton>(self)), nullptr);
}
S3RE_FOLDED(0x0041b630, msvc6::AdjustorThunk_41b630, CImageButton_DestroyThunk);

// The part both CTextButton constructors share: the image button (frames
// 0 / 1 / none) and the empty text.
void ConstructTextButtonBase(ui::CTextButton* button, const RECT* rect, std::uint32_t toggle, std::uint32_t file,
                             std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        PlaceElement(button, vbtables::kCTextButton)->Construct();
    }
    framework::UndoOnUnwind(
        [&] { button->CImageButton::Construct(rect, toggle, file, 0, kTextButtonPressedFrame, kNoFrame, 0); },
        [&] { DestroyBuiltElement(button, mostDerived); });  // state 0
    EmptyString(button->text, static_cast<std::uint8_t>(mostDerived));
}

void StoreTextButtonVtables(ui::CTextButton* button) {
    button->style = kTextButtonStyle;
    StoreVtables(button, vtables::kCTextButton, vtables::kCTextButton_element);
}

// The rest of a text button's constructor (`body`), with the image button
// part (state 1) and the virtual base (state 0) destroyed again when it
// throws.
template <typename Body>
void TextButtonRest(ui::CTextButton* button, std::uint32_t mostDerived, Body body) {
    framework::UndoOnUnwind(
        [&] {
            framework::UndoOnUnwind(body, [&] {
                S3RE_CALL(kImageButtonDestroyThunk, CImageButton_DestroyThunk)(
                    ui::ElementPlace<ui::CImageButton>(button), nullptr);
            });
        },
        [&] { DestroyBuiltElement(button, mostDerived); });
}

}  // namespace

// Purpose: Builds a button with a text label (most menu buttons).
s3re::game::ui::CTextButton* __fastcall CTextButton_Construct(ui::CTextButton* button, void*, const RECT* rect,
                                                const msvc6::String* text, std::uint32_t toggle, std::uint32_t file,
                                                std::uint32_t mostDerived) {
    ConstructTextButtonBase(button, rect, toggle, file, mostDerived);
    TextButtonRest(button, mostDerived, [&] {
        msvc6::String_AssignSubstr(&button->text, nullptr, text, 0, msvc6::detail::Npos());
        StoreTextButtonVtables(button);
    });
    return button;
}

// Purpose: Builds a button labelled with a text from the game's text table.
s3re::game::ui::CTextButton* __fastcall CTextButton_ConstructTextId(ui::CTextButton* button, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived) {
    ConstructTextButtonBase(button, rect, toggle, file, mostDerived);
    TextButtonRest(button, mostDerived, [&] {
        StoreTextButtonVtables(button);
        framework::UndoOnUnwind(
            [&] {
                const char* text = TextById(button->Element(), textId);
                msvc6::String_AssignTextOrEmpty(&button->text, nullptr, text);
            },
            [&] { msvc6::String_Destroy(&button->text, nullptr); });  // state 2
    });
    return button;
}

// Purpose: Destroys a text button (its label, then the button).
void __fastcall CTextButton_Destroy(ui::ElementThis<ui::CTextButton>* self, void*) {
    auto* const button = ui::ObjectFromElement<ui::CTextButton>(self);
    msvc6::String_Destroy(&button->text, nullptr);
    button->CButton::Destroy();
}

using TextButtonConstructFn = decltype(&CTextButton_Construct);
S3RE_HOOK(0x0041b470, CTextButton_Construct, TextButtonConstructFn, Original_CTextButton_Construct,
          CTextButton_Construct);
using TextButtonConstructIdFn = decltype(&CTextButton_ConstructTextId);
S3RE_HOOK(0x0041b640, CTextButton_ConstructTextId, TextButtonConstructIdFn, Original_CTextButton_ConstructTextId,
          CTextButton_ConstructTextId);
S3RE_HOOK(0x0042ab70, CTextButton_Destroy, decltype(&CTextButton_Destroy), Original_CTextButton_Destroy, CTextButton_Destroy);

}  // namespace s3re::game
