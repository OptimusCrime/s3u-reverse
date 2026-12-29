// The text getters of CTextView and CEditControl (Dirk\dialog.cpp): copies
// of a string member into the caller's result object (the copy constructor
// inlined: an empty result, then assign(member, 0, npos), which shares the
// member's buffer unless it is empty or its count is 0xfe or more).
//
// CTextView::GetText (0x00420760): (std::string* result) ret 4: the text at
//   +0x410; n = min(length, 0xFFFFFFFF). The result's allocator byte is the
//   low byte of the result's address (the empty allocator argument shares
//   that stack slot). The self-assignment branch is dead (the result is a
//   new object). EAX = result.
// CEditControl::GetTextW (0x00418bc0): (std::wstring* result) ret 4: the
//   16-bit text at +0x4c (this = the edit control's start); the result's
//   allocator byte is the member's; n = min(length, wstring npos 0x655dcc).
//   EAX = result.
// CEditControl::GetText (0x00418a10): (std::string* result) ret 4: the 16-bit
//   text converted (WideToNarrowString 0x60b6a0 into a local), the result
//   = a copy of it (allocator byte: the result address's low byte; assign
//   (local, 0, 0xFFFFFFFF)), then the local's ~string inlined. EAX = result.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/wide_strings.cpp
msvc6::String* __fastcall WideToNarrowString(msvc6::String* result, const msvc6::WString* source);

namespace {

constexpr std::uint32_t kAll = 0xFFFFFFFFu;  // GetText's literal length limit

}  // namespace

using GetTextFn = msvc6::String*(__fastcall*)(std::uintptr_t self, void* edx, msvc6::String* result);
using GetTextWFn = msvc6::WString*(__fastcall*)(ui::CEditControl* self, void* edx, msvc6::WString* result);

msvc6::String* __fastcall CTextView_GetText(ui::CTextView* self, void* edx, msvc6::String* result);
msvc6::WString* __fastcall CEditControl_GetTextW(ui::CEditControl* self, void* edx, msvc6::WString* result);
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void* edx, msvc6::String* result);

S3RE_HOOK(0x00420760, CTextView_GetText, decltype(&CTextView_GetText), Original_CTextView_GetText, CTextView_GetText);
S3RE_HOOK(0x00418bc0, CEditControl_GetTextW, decltype(&CEditControl_GetTextW), Original_CEditControl_GetTextW, CEditControl_GetTextW);
S3RE_HOOK(0x00418a10, CEditControl_GetText, decltype(&CEditControl_GetText), Original_CEditControl_GetText, CEditControl_GetText);

// Purpose: Returns a copy of a multi-line text view's text.
msvc6::String* __fastcall CTextView_GetText(ui::CTextView* self, void* /*edx*/, msvc6::String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::detail::Clear(result);
    return msvc6::String_AssignSubstr(result, nullptr, &self->text, 0, kAll);
}

// Purpose: Returns a copy of an edit field's (16-bit) text.
msvc6::WString* __fastcall CEditControl_GetTextW(ui::CEditControl* self, void* /*edx*/, msvc6::WString* result) {
    const msvc6::WString* text = &self->text;
    result->allocator = text->allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    return msvc6::WString_AssignSubstr(result, nullptr, text, 0, g_wstringNpos);
}

// Purpose: Returns an edit field's text as an 8-bit string (player names,
// chat lines, savegame names).
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void* /*edx*/, msvc6::String* result) {
    msvc6::String text;
    S3RE_CALL(0x0060b6a0, WideToNarrowString)(&text, &self->text);  // WideToNarrowString (ours)
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

}  // namespace s3re::game
