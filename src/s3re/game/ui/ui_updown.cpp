// CUpDown (RTTI name, Dirk\dialog.cpp; re/ui_classes.md "CUpDown"), the
// number spinner of the menus (game setup: player count, resources...): a
// CGroupControl with a CStaticText showing the value and two image buttons.
// "this" of the members below is the object's start (the CControl part:
// vbptr at +4, the CScreenElement virtual base behind it).
//
// CUpDown::GetValue (0x00422b80): () -> the value +0x204.
// CUpDown::SetValue (0x00422b90): (value) ret 4: a value outside [min
//   +0x1fc, max +0x200] becomes the bound it passed (below min -> min,
//   above max -> max; with min > max every value below min becomes min,
//   every other max). Unchanged: EAX = the clamped value. Otherwise stored,
//   UpdateText, then the listener +0xb4 (when set) gets slot 0 (the
//   up-down's element: this + vbtable[1] + 4). EAX = the listener's, or
//   UpdateText's without one.
// CUpDown::SetRange (0x00422bf0): (min, max) ret 8: min, then (the value
//   read in between) max stored, then SetValue(value). EAX = its.
// CUpDown::UpdateText (0x00422c20): sprintf(buffer[1024], "%i", value),
//   then string temporaries (string(buffer); a copy; the argument as a
//   copy of the copy, sharing the buffer) passed by value to the text
//   label's CStaticText::SetText 0x41c810 (+0xb8). EAX = SetText's.
// CUpDown::OnButtonClicked (0x00422e50): (button element) ret 4: the
//   buttons' listener. The up button (+0xfc, its element through the vbptr
//   at +0x100): SetValue(value + 1) below max; the down button (+0x17c,
//   vbptr +0x180): SetValue(value - 1) above min; at the bound SetValue
//   (value). Another sender: assert "Invalid sender" (dialog.cpp line 3075).
//   EAX = SetValue's.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

constexpr std::uintptr_t kSetValue = 0x00422b90;          // CUpDown::SetValue (ours)
constexpr std::uintptr_t kUpdateText = 0x00422c20;        // CUpDown::UpdateText (ours)
constexpr std::uintptr_t kSetText = 0x0041c810;           // CStaticText::SetText (ours)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)
constexpr std::int32_t kInvalidSenderLine = 3075;         // dialog.cpp line of the assert

constexpr std::size_t kTextBufferSize = 1024;

}  // namespace

using SetValueFn = std::uint32_t(__fastcall*)(CUpDown* self, void* edx, std::int32_t value);
using SetRangeFn = std::uint32_t(__fastcall*)(CUpDown* self, void* edx, std::int32_t min, std::int32_t max);
using UpdateTextFn = std::uint32_t(__fastcall*)(CUpDown* self, void* edx);
using OnButtonClickedFn = std::uint32_t(__fastcall*)(CUpDown* self, void* edx, std::uintptr_t button);

std::int32_t __fastcall CUpDown_GetValue(CUpDown* self, void* edx);
void __fastcall CUpDown_SetValue(CUpDown* self, void* edx, std::int32_t value);
void __fastcall CUpDown_SetRange(CUpDown* self, void* edx, std::int32_t min, std::int32_t max);
void __fastcall CUpDown_UpdateText(CUpDown* self, void* edx);
void __fastcall CUpDown_OnButtonClicked(CUpDown* self, void* edx, ui::CScreenElement* button);

using GetValueFn = decltype(&CUpDown_GetValue);
S3RE_HOOK(0x00422b80, CUpDown_GetValue, GetValueFn, Original_CUpDown_GetValue, CUpDown_GetValue);
S3RE_HOOK(0x00422b90, CUpDown_SetValue, decltype(&CUpDown_SetValue), Original_CUpDown_SetValue, CUpDown_SetValue);
S3RE_HOOK(0x00422bf0, CUpDown_SetRange, decltype(&CUpDown_SetRange), Original_CUpDown_SetRange, CUpDown_SetRange);
S3RE_HOOK(0x00422c20, CUpDown_UpdateText, decltype(&CUpDown_UpdateText), Original_CUpDown_UpdateText, CUpDown_UpdateText);
S3RE_HOOK(0x00422e50, CUpDown_OnButtonClicked, decltype(&CUpDown_OnButtonClicked), Original_CUpDown_OnButtonClicked,
          CUpDown_OnButtonClicked);

// Purpose: Returns the number a spinner shows.
std::int32_t __fastcall CUpDown_GetValue(CUpDown* self, void* /*edx*/) {
    return self->value;
}

// Purpose: Sets the number a spinner shows (kept within its range); on a
// change the text is updated and the owner notified.
void __fastcall CUpDown_SetValue(CUpDown* self, void* /*edx*/, std::int32_t value) {
    if (value < self->min) {
        value = self->min;
    } else if (value > self->max) {
        value = self->max;
    }
    if (value == self->value) {
        return;
    }
    self->value = value;
    self->UpdateText();
    ui::SenderCallback* listener = self->listener;
    if (listener != nullptr) {
        // The original passes 0 for a null up-down (dead: this is never null).
        listener->Invoke(self->Element());
    }
}

// Purpose: Sets a spinner's range and re-clamps its value.
void __fastcall CUpDown_SetRange(CUpDown* self, void* /*edx*/, std::int32_t min, std::int32_t max) {
    self->min = min;
    const std::int32_t value = self->value;
    self->max = max;
    self->SetValue(value);
}

// Purpose: Shows a spinner's value as its text.
void __fastcall CUpDown_UpdateText(CUpDown* self, void* /*edx*/) {
    char buffer[kTextBufferSize];
    msvc6::Sprintf(buffer, texts::kIntFormat, self->value);
    // The argument string first (its _Tidy(false)), then string(buffer),
    // a copy of it, and the argument assigned from the copy (0x422c57..0x422cf8).
    msvc6::String argument{};
    msvc6::String_Tidy(&argument, nullptr, 0);
    msvc6::String text{};
    msvc6::String_AssignChars(&text, nullptr, buffer, msvc6::detail::Length(buffer));
    msvc6::String copy{};
    msvc6::String_Tidy(&copy, nullptr, 0);
    msvc6::String_AssignSubstr(&copy, nullptr, &text, 0, 0xFFFFFFFFu);
    msvc6::String_AssignSubstr(&argument, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_TidyFree(&copy, nullptr);  // the temporaries' destructors (inlined _Tidy(true))
    msvc6::String_TidyFree(&text, nullptr);
    S3RE_CALL(kSetText, CStaticText_SetText)(&self->text, nullptr, argument);
}

// Purpose: Reacts to a click on a spinner's up or down button: one step
// up or down within the range.
void __fastcall CUpDown_OnButtonClicked(CUpDown* self, void* /*edx*/, ui::CScreenElement* button) {
    std::int32_t value = self->value;
    if (button == self->up.Element()) {
        if (value < self->max) {
            ++value;
        }
    } else if (button == self->down.Element()) {
        if (value > self->min) {
            --value;
        }
    } else {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kInvalidSender, texts::kDialogFile,
                                                                       kInvalidSenderLine);
    }
    self->SetValue(value);
}

}  // namespace s3re::game
