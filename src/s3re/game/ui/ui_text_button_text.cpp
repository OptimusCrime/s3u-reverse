// CTextButton::SetText (0x0041b810; Dirk\dialog.cpp, wip/dialog-r11):
// thiscall (const std::string& text) ret 4: the button's text (+0x5c) =
// text, as std::string::assign(x, 0, npos) inlined (the npos read from
// 0x655390; String_AssignSubstr, ours for 0x401d60, is the same code), then
// Invalidate (the element's slot 7, the element behind the vbptr at +4).
// EAX: Invalidate's.

#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, ElementOf, Slot, Thiscall0
using msvc6::String;

constexpr std::int32_t kText = 0x5c;

}  // namespace

// Purpose: Changes a text button's caption and redraws it.
std::uint32_t __fastcall CTextButton_SetText(ui::CTextButton* self, void*, const String* text) {
    msvc6::String_AssignSubstr(&self->text, nullptr, text, 0, msvc6::detail::Npos());
    ui::CScreenElement* const element = self->Element();
    return element->Invalidate();
}

using SetTextFn = std::uint32_t(__fastcall*)(ui::CTextButton* self, void* edx, const String* text);

S3RE_HOOK(0x0041b810, CTextButton_SetText, decltype(&CTextButton_SetText), Original_CTextButton_SetText, CTextButton_SetText);

}  // namespace s3re::game
