// CTextButton's construction and destruction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and controls_layout.h).
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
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

namespace s3re::game {

namespace {

constexpr std::uint32_t kTextButtonStyle = 4;
constexpr std::uint32_t kTextButtonPressedFrame = 1;
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// Runs a constructor of a text button. The empty text's allocator byte (an
// empty class, never read) is the low byte of the "most derived" argument,
// whose stack slot the original's compiler let it share: stored here, also
// when an exception leaves the constructor after the text was built (and
// destroyed again: no buffer).
template <typename Construct>
ui::CTextButton* WithAllocatorByte(ui::CTextButton* button, std::uint32_t mostDerived, Construct construct) {
    const auto storeAllocator = [&] { button->text.allocator = static_cast<std::uint8_t>(mostDerived); };
    framework::UndoOnUnwind(construct, [&] {
        if (button->text.ptr == nullptr) {
            storeAllocator();
        }
    });
    storeAllocator();
    return button;
}

}  // namespace

ui::CTextButton::CTextButton(const RECT* place, const msvc6::String* label, std::uint32_t isToggle,
                             std::uint32_t gfxFile)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCTextButton)),
      CImageButton(place, isToggle, gfxFile, 0, kTextButtonPressedFrame, kNoFrame) {
    S3RE_PART_FUNCTION("@CTextButton_ConstructPart@28");
    S3RE_ORIGINAL_VTABLE(this, kCTextButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCTextButton_element);
    EmptyString(text, 0);  // (its allocator byte: WithAllocatorByte)
    msvc6::String_AssignSubstr(&text, nullptr, label, 0, msvc6::detail::Npos());
    style = kTextButtonStyle;
}

ui::CTextButton::CTextButton(const RECT* place, std::uint32_t textId, std::uint32_t isToggle, std::uint32_t gfxFile)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCTextButton)),
      CImageButton(place, isToggle, gfxFile, 0, kTextButtonPressedFrame, kNoFrame) {
    S3RE_PART_FUNCTION("@CTextButton_ConstructTextIdPart@28");
    S3RE_ORIGINAL_VTABLE(this, kCTextButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCTextButton_element);
    EmptyString(text, 0);  // (its allocator byte: WithAllocatorByte)
    style = kTextButtonStyle;
    framework::UndoOnUnwind([&] { msvc6::String_AssignTextOrEmpty(&text, nullptr, TextById(Element(), textId)); },
                            [&] { msvc6::String_Destroy(&text, nullptr); });  // state 2
}

ui::CTextButton::~CTextButton() noexcept(false) {
    S3RE_PART_FUNCTION("@CTextButton_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(this, kCTextButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCTextButton_element);
    msvc6::String_Destroy(&text, nullptr);
}

extern "C" ui::CTextButton* __fastcall CTextButton_ConstructPart(ui::CTextButton* self, void* edx, const RECT* place,
                                                                 const msvc6::String* label, std::uint32_t isToggle,
                                                                 std::uint32_t gfxFile,
                                                                 std::uint32_t mostDerived) noexcept(false);
extern "C" ui::CTextButton* __fastcall CTextButton_ConstructTextIdPart(ui::CTextButton* self, void* edx,
                                                                       const RECT* place, std::uint32_t textId,
                                                                       std::uint32_t isToggle, std::uint32_t gfxFile,
                                                                       std::uint32_t mostDerived) noexcept(false);
extern "C" void __fastcall CTextButton_DestroyPart(ui::ElementThis<ui::CTextButton>* self) noexcept(false);

// Purpose: Builds a button with a text label (most menu buttons).
s3re::game::ui::CTextButton* __fastcall CTextButton_Construct(ui::CTextButton* button, void*, const RECT* rect,
                                                const msvc6::String* text, std::uint32_t toggle, std::uint32_t file,
                                                std::uint32_t mostDerived) {
    return WithAllocatorByte(button, mostDerived, [&] {
        CTextButton_ConstructPart(button, nullptr, rect, text, toggle, file, mostDerived);
    });
}

// Purpose: Builds a button labelled with a text from the game's text table.
s3re::game::ui::CTextButton* __fastcall CTextButton_ConstructTextId(ui::CTextButton* button, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived) {
    return WithAllocatorByte(button, mostDerived, [&] {
        CTextButton_ConstructTextIdPart(button, nullptr, rect, textId, toggle, file, mostDerived);
    });
}

// Purpose: Destroys a text button (its label, then the button).
void __fastcall CTextButton_Destroy(ui::ElementThis<ui::CTextButton>* self, void*) {
    CTextButton_DestroyPart(self);
}

using TextButtonConstructFn = decltype(&CTextButton_Construct);
S3RE_HOOK(0x0041b470, CTextButton_Construct, TextButtonConstructFn, Original_CTextButton_Construct,
          CTextButton_Construct);
using TextButtonConstructIdFn = decltype(&CTextButton_ConstructTextId);
S3RE_HOOK(0x0041b640, CTextButton_ConstructTextId, TextButtonConstructIdFn, Original_CTextButton_ConstructTextId,
          CTextButton_ConstructTextId);
S3RE_HOOK(0x0042ab70, CTextButton_Destroy, decltype(&CTextButton_Destroy), Original_CTextButton_Destroy, CTextButton_Destroy);

}  // namespace s3re::game
