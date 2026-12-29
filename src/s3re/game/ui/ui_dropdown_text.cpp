// Setting an edit field's text from an 8-bit string, and a dropdown's
// reaction to a pick from its list (Dirk\dialog.cpp, wip/dialog-r8). All
// thiscall; layouts in re/ui_classes.md.
//
// CEditControl::SetText (0x00418b40; this = the edit control's start):
//   (const std::string&) ret 4: NarrowToWideString 0x60b840 (fastcall:
//   result = a local 16-bit string, source) and CEditControl::SetTextW
//   0x418d40 with the pointer it returns; then the local's destructor
//   inlined (MSVC 6 strings: a buffer whose count byte (just before it) is
//   0 or 0xff is freed with operator delete (buffer - 2), otherwise the
//   count is decremented). EAX = SetTextW's without a buffer, delete's
//   after a free, else SetTextW's with AL = the decremented count. (The
//   original's exception frame only destroys the local when SetTextW
//   throws; ours has none.)
// CDropdown::OnListSelect (0x00422670; the list box's listener, this = the
//   dropdown's group part): (list, index) ret 8: the drop list closed
//   (the group (+0x38) slot 1, RemoveChild, with the list box's element:
//   vbptr +0x1cc; the list box is a member, so its null test is dead), the
//   "open" byte (+0x660) cleared, the edit field (+0xb8) SetText 0x418b40
//   with the picked item (the list box's items (CListBox::GetItems
//   0x41f240), the string vector's operator[] check inlined, resizing an
//   empty vector with WCValVector<String>::resize 0x40a580; 16-byte
//   entries); then the dropdown's listener (+0xb4) slot 0 with (the
//   element (vbptr +4), index). EAX = the listener's, else SetText's.

#include "watcom/vector_base.h"
#include "game/ui/controls_layout.h"
#include "watcom/value_vectors.h"
#include "game/call.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "watcom/ptr_vector.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/wide_strings.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);
// ui/ui_dialog_setters.cpp
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(ui::CEditControl* self, void*, const s3re::msvc6::String* text);
// ui/ui_edit_setters.cpp
std::uint32_t __fastcall CEditControl_SetTextW(ui::CEditControl* self, void*, const msvc6::WString* text);

namespace {

constexpr std::uintptr_t kNarrowToWide = 0x0060b840;     // NarrowToWideString (fastcall)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;   // the game's operator delete
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;  // WCValVector<String>::resize (ours)

constexpr std::uint8_t kUnshared = 0;     // count byte: the buffer has one owner
constexpr std::uint8_t kFrozen = 0xff;    // count byte: never shared

namespace off {  // CDropdown, from its group part
}  // namespace off

// The string vector's inlined operator[] check (see the header of
// ui_list_view_cells.cpp; here resize is WCValVector<String>::resize).
std::uint32_t StringIndex(watcom::StringVector& items, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(items.length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (items.length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (items.capacity == 0) {
        if (S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(&items,
                                                                        nullptr, 1) == 0) {
            return 0;
        }
        if (items.length > 1) {
            items.length = 1;
        }
    }
    items.Virtual().LengthChanged(0);
    items.length = 1;
    return 0;
}

}  // namespace

using SetTextFn = std::uint32_t(__fastcall*)(ui::CEditControl* self, void* edx, std::uint32_t text);
using OnListSelectFn = std::uint32_t(__fastcall*)(CDropdown* self, void* edx, std::uint32_t list,
                                                  std::uint32_t index);

// Purpose: Sets an edit field's text from an 8-bit string (names, chat lines).
std::uint32_t __fastcall CEditControl_SetText(ui::CEditControl* self, void*, const s3re::msvc6::String* text) {
    msvc6::WString wide;  // filled by NarrowToWideString
    const msvc6::WString* const widened = S3RE_CALL(kNarrowToWide, NarrowToWideString)(&wide, text);
    std::uint32_t result =
        self->SetTextW(widened);
    // ~wstring, inlined.
    if (wide.ptr != nullptr) {
        const std::uint8_t count = wide.ReferenceCount();
        if (count == kUnshared || count == kFrozen) {
            result = msvc6::GameOperatorDelete(wide.Block());
        } else {
            wide.ReferenceCount() = static_cast<std::uint8_t>(count - 1);
            result = (result & 0xffffff00u) | wide.ReferenceCount();
        }
    }
    return result;
}

// Purpose: A dropdown's handler for a pick from its list: closes the list,
// shows the picked text and tells the dropdown's listener.
std::uint32_t __fastcall CDropdown_OnListSelect(CDropdown* self, void*, std::uintptr_t /*list*/,
                                                std::uint32_t index) {
    self->RemoveChild(self->list.Element());
    self->open = 0;
    auto& items = *self->list.GetItems();
    const msvc6::String* const item = items.Strings() + StringIndex(items, static_cast<std::int32_t>(index));
    const std::uint32_t result = self->edit.SetText(item);
    ui::IndexCallback* listener = self->listener;
    if (listener == nullptr) {
        return result;
    }
    return listener->Invoke(self->Element(), index);
}

S3RE_HOOK(0x00418b40, CEditControl_SetText, decltype(&CEditControl_SetText), Original_CEditControl_SetText, CEditControl_SetText);
S3RE_HOOK(0x00422670, CDropdown_OnListSelect, decltype(&CDropdown_OnListSelect), Original_CDropdown_OnListSelect, CDropdown_OnListSelect);

}  // namespace s3re::game
