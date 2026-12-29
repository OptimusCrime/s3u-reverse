// CMapSelectDialog::OnMapSelected (0x004833a0; Dirk\netdialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the functor of the map select dialog's map list.
//
// The map name string +0x262c = the list's name `index` (the dialog's
// WCValOrderedVector<String> +0x257c, IndexCheck 0x428c80, 16-byte
// entries; assign_substr 0x401d60(x, 0, npos)), or "" for index -1 (by a
// temporary: _Tidy(false), assign_cstr_n 0x4021c0, assign_substr, then
// _Tidy(true); _Tidy_free 0x401d20 on unwinding). Then OpenSelectedMap
// 0x483760:
// - 1 (probably "the map can't be read"): the text 0x9009c, 2 (probably
//   "the map is too large / not allowed"): the text 0x90156, each in a
//   message box (TextAddress 0x5faaa0 on +0xc4 (id, -1), ShowMessageBox
//   0x496d50 on +0xc0 (&message, 1); built and destroyed inline,
//   inline_message_kit.h), then the name = "" again as above: EAX = the
//   temporary's _Tidy(true);
// - otherwise EAX = OpenSelectedMap's.
// The allocator bytes are the index's low byte, but for one uninitialized
// frame byte (0x48363d, a temporary's; ours 0).

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_select_open.cpp
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);

namespace {

using namespace ui::dialog;
using msvc6::String;
using ui::message::CopyBy;
using ui::message::HeldBy;
using ui::message::MessageForm;

constexpr std::uint32_t kNoMap = 0xffffffffu;
constexpr std::uint32_t kOpenUnreadable = 1;
constexpr std::uint32_t kOpenRefused = 2;
constexpr std::uint32_t kTextUnreadable = 0x9009c;  // raw-ok: a text id
constexpr std::uint32_t kTextRefused = 0x90156;     // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;

// The name = "" through a temporary;
void ClearName(CMapSelectDialog* self, std::uint8_t allocator) {
    String empty;
    ui::message::StartEmpty(&empty, allocator);
    msvc6::String_AssignChars(&empty, nullptr, texts::kEmpty.c_str(),
                              static_cast<std::uint32_t>(std::strlen(texts::kEmpty.c_str())));
    S3RE_TRY {
        msvc6::String_AssignSubstr(&self->map_name, nullptr, &empty, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(&empty);
        }
    } S3RE_END;
    empty.Tidy(1u);
}

void Refuse(CMapSelectDialog* self, std::uint32_t textId, MessageForm form, std::uint8_t allocator) {
    ui::message::ShowTextMessage(self->graphics, self->owner, textId, kAnyRace, allocator, form);
    ClearName(self, allocator);
}

}  // namespace

void __fastcall CMapSelectDialog_OnMapSelected(CMapSelectDialog* self, void* edx, std::uintptr_t a,
                                                        std::uint32_t index);
using OnMapSelectedFn = decltype(&CMapSelectDialog_OnMapSelected);

S3RE_HOOK(0x004833a0, CMapSelectDialog_OnMapSelected, decltype(&CMapSelectDialog_OnMapSelected), Original_CMapSelectDialog_OnMapSelected,
          CMapSelectDialog_OnMapSelected);

// Purpose: A map chosen in the map select dialog's list: remembers its name
// and opens it; when it can't be used a message says why and the choice is
// cleared.
void __fastcall CMapSelectDialog_OnMapSelected(CMapSelectDialog* self, void*, std::uintptr_t, std::uint32_t index) {
    const auto allocator = static_cast<std::uint8_t>(index);
    if (index == kNoMap) {
        ClearName(self, allocator);
    } else {
        msvc6::String_AssignSubstr(&self->map_name, nullptr, watcom::StringVectorOf(&self->file_names)->At(index), 0,
                                   g_stringNpos.get());
    }
    const std::uint32_t result = self->OpenSelectedMap();
    if (result == kOpenUnreadable) {
        MessageForm form;
        form.copy = CopyBy::kConstruct;
        Refuse(self, kTextUnreadable, form, allocator);
    } else if (result == kOpenRefused) {
        MessageForm form;
        form.held = HeldBy::kConstruct;
        form.copy = CopyBy::kConstruct;
        Refuse(self, kTextRefused, form, allocator);
    }
}

}  // namespace s3re::game
