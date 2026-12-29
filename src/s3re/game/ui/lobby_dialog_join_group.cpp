// A lobby dialog's group selection member (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 8. No direct callers (a handler slot).
//
//   0x00442c90 CLobbyDialog_JoinGroupAt (unused, index):
//              - a local string `password` (allocator byte: the low byte
//                of `index`), empty;
//              - index -1: nothing else;
//              - the group = the group vector +0x5da8's element `index`
//                (index check 0x44d600 each time, elements 0x11c bytes);
//              - CGroup::GetFlag80 (0x5db520) nonzero: the text 0x90089
//                (TextAddress 0x5faaa0 on +0xc4, -1) into a local string
//                `text` (through two temporaries when non-null),
//                CDrawThread::ShowMessageBox (0x496d50) on +0xc0 with
//                (&text, 1), text erased (0x407b10) and freed (inlined);
//              - otherwise, when the group's dword +0x2c (0x49d8f0) has
//                bit 0x1000: the text 0x90088 likewise, then
//                ShowMessageBox3 (0x496f20)(&text, &password, 7) on +0xc0,
//                text erased and freed (0x402170); a result other than 1
//                ends here;
//              - then under the menu shared data's CLock (+0xc8 ->
//                GetLock 0x4672d0; the original keeps it in index's
//                argument slot): lobby manager (+0x164)->ChangeState(3,
//                group, &password) (0x4520e0);
//              - password erased (0x407b10) and freed. EAX: its _Tidy's.
//
// Allocator bytes: `password` and `text` take the low byte of `index`, the
// temporaries too, except the second temporary of the 0x90088 path, whose
// allocator byte is an uninitialized byte of the original's frame
// ([esp+13h]); it is freed before the function returns and never read, so
// ours uses 0 (docs/reimplementation_notes.md, allocator bytes (b)).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace jg {
constexpr std::uint32_t kNoIndex = 0xffffffffu;
constexpr std::uint32_t kPasswordFlag = 0x1000;  // the group's dword +0x2c (a mask, raw-ok)
constexpr std::uint32_t kTextGroupFull = 0x90089;       // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kTextPassword = 0x90088;        // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kPasswordBoxKind = 7;
constexpr std::uint32_t kStateGroup = 3;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
}  // namespace jg

// The list's group at `index` (index checked).
game::lobby::Group* GroupAt(CLobbyDialog* self, std::uint32_t index) {
    const std::uint32_t at = ListOf(self->channels).FixIndex(index);
    return self->channels.Elements() + at;
}

// text = string(string(source)) when source is non-null (the second
// temporary's allocator byte `secondAllocator`).
void TextFrom(msvc6::String* text, const char* source, std::uint8_t allocator, std::uint8_t secondAllocator) {
    text->allocator = allocator;
    msvc6::String_Tidy(text, nullptr, 0);
    if (source == nullptr) {
        return;
    }
    msvc6::String first;
    first.allocator = allocator;
    msvc6::String_Tidy(&first, nullptr, 0);
    msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
    msvc6::String second;
    second.allocator = secondAllocator;
    msvc6::String_Tidy(&second, nullptr, 0);
    msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
    msvc6::String_AssignSubstr(text, nullptr, &second, 0, g_stringNpos.get());
    msvc6::String_Tidy(&second, nullptr, 1);
    msvc6::String_Tidy(&first, nullptr, 1);
}

const char* Text(CLobbyDialog* self, std::uint32_t id) {
    return self->graphics->TextAddress(id, jg::kAnyLanguage);
}

}  // namespace

// Purpose: Joins the lobby group at `index` of the dialog's group list:
// a full group (probably) only shows a message; a password-protected group
// asks for the password first.
std::uint32_t __fastcall CLobbyDialog_JoinGroupAt(CLobbyDialog* self, void*, std::uintptr_t /*unused*/,
                                                 std::uint32_t index) {
    const auto allocator = static_cast<std::uint8_t>(index);
    msvc6::String password;
    password.allocator = allocator;
    msvc6::String_Tidy(&password, nullptr, 0);
    if (index != jg::kNoIndex) {
        [&] {
            if (static_cast<std::uint8_t>(GroupAt(self, index)->GetFlag80()) != 0) {
                // 0x442e75..0x442f68: the message box.
                msvc6::String text;
                TextFrom(&text, Text(self, jg::kTextGroupFull), allocator, allocator);
                self->menu_thread->ShowMessageBox(&text, 1u);
                msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
                if (text.ptr != nullptr) {  // the inlined release
                    auto* count = &text.ReferenceCount();
                    if (*count == 0 || *count == 0xff) {
                        msvc6::GameOperatorDelete(count);
                    } else {
                        --*count;
                    }
                }
                return;
            }
            if ((GroupAt(self, index)->GetFlags() & jg::kPasswordFlag) != 0) {
                // 0x442d23..0x442e13: ask for the password.
                msvc6::String text;
                TextFrom(&text, Text(self, jg::kTextPassword), allocator, 0);
                const std::uint32_t result =
                    self->menu_thread->ShowMessageBox3(&text, &password, jg::kPasswordBoxKind);
                msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
                msvc6::String_Tidy(&text, nullptr, 1);
                if (result != 1) {
                    return;
                }
            }
            // 0x442e19..0x442e6b: enter the group's state under the lock.
            WithSharedLock(self->shared, [&] {
                const game::lobby::Group* const group = GroupAt(self, index);
                self->shared->lobby_manager->ChangeState(jg::kStateGroup, group, &password);
            });
        }();
    }
    msvc6::String_Erase(&password, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&password, nullptr, 1);
    return 0;
}

using JoinGroupAtFn = decltype(&CLobbyDialog_JoinGroupAt);
S3RE_HOOK(0x00442c90, CLobbyDialog_JoinGroupAt, JoinGroupAtFn, Original_LobbyDialog_JoinGroupAt,
          CLobbyDialog_JoinGroupAt);

}  // namespace s3re::game::ui
