// A lobby dialog's "create group" member (Dirk\LobbyDialogs.cpp;
// r18-part2). Thiscall, ret 4 (the argument is unused). No direct callers
// (a handler slot).
//
//   0x00442fb0 CLobbyDialog_CreateGroup (unused):
//              - three empty local strings (name, password, text: the
//                arguments of CCreateGroupDialog::GetTexts) and a local
//                CGroup (0x5da750);
//              - under the menu shared data's CLock (+0xc8 -> GetLock
//                0x4672d0; 0x60da00 / 0x60da20): group = a copy of the
//                lobby manager's (+0x164) group 2 (GetStateGroup 0x452390
//                into a second local, CGroup::operator= 0x5db590, that
//                local destroyed);
//              - the group not valid (0x5da3a0): the text 0x9008a
//                (TextAddress 0x5faaa0 on +0xc4, -1) into a local string
//                (through two temporaries when non-null), ShowMessageBox
//                (0x496d50) on +0xc0 with (&text, 1), the text erased
//                (0x407b10) and freed (0x402170);
//              - valid: a CCreateGroupDialog (operator new 0x554,
//                constructor 0x43d9a0(+0xc4, +0xc0, 1); null:
//                ThrowOutOfMemory("lpDialog", LobbyDialogs.cpp, 0x51c)),
//                run modally (RunModalDialog 0x496cd0 on +0xc0); result 2:
//                its GetTexts (0x43e2c0)(&name, &password, &text), then
//                under the lock again the manager's 0x4542c0(&name,
//                &password, &text); the dialog deleted (virtual slot 0 of its
//                virtual base, 1);
//              - the group destroyed (0x5dac50); text, password (inline
//                release) and name erased (0x407b10) and freed.
//              EAX: the name's _Tidy's (no direct callers).
//
// Allocator bytes: every local string's (and the temporaries') comes from
// one uninitialized byte of the original's frame ([esp+3] at entry); the
// strings are freed before the function returns and the byte is never
// read, so ours uses 0 (docs/reimplementation_notes.md, allocator bytes
// (b)); the tests record the strings without it.

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace cg {
constexpr std::uint32_t kStateGroupIndex = 2;
constexpr std::uint32_t kTextNoGroup = 0x9008a;  // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kModalCreate = 2;        // RunModalDialog's result: create
constexpr std::int32_t kOutOfMemoryLine = 0x51c;
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
}  // namespace cg

}  // namespace

// Purpose: Creates a lobby group: asks for its name, description and
// password in the create-group dialog and hands them to the lobby manager;
// without a valid current group (probably: not in a lobby room) shows a
// message instead.
void __fastcall CLobbyDialog_CreateGroup(CLobbyDialog* self, void*, std::uintptr_t /*unused*/) {
    msvc6::String name;
    msvc6::String description;
    msvc6::String password;
    lobby::StartEmpty(&name);
    lobby::StartEmpty(&description);
    lobby::StartEmpty(&password);
    msvc6::ObjectBytes<game::lobby::Group> group;
    group->Construct();
    // 0x44301f..0x443091: group = the manager's group 2, under the lock.
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<game::lobby::Group> copy;
        group->Assign(self->shared->lobby_manager->GetStateGroup(copy.get(), cg::kStateGroupIndex));
        copy->Destroy();
    });
    if (!group->IsValid()) {
        // 0x4430a7..0x443192: the message box.
        const auto* source =
            self->graphics->TextAddress(cg::kTextNoGroup, cg::kAnyLanguage);
        msvc6::String message;
        lobby::StartEmpty(&message);
        if (source != nullptr) {
            msvc6::String first;
            lobby::StartEmpty(&first);
            msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
            msvc6::String second;
            lobby::StartEmpty(&second);
            msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
            msvc6::String_AssignSubstr(&message, nullptr, &second, 0, g_stringNpos.get());
            msvc6::String_Tidy(&second, nullptr, 1);
            msvc6::String_Tidy(&first, nullptr, 1);
        }
        self->menu_thread->ShowMessageBox(&message, 1u);
        msvc6::String_Erase(&message, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&message, nullptr, 1);
    } else {
        // 0x443197..0x443276: the create-group dialog.
        void* const block =
            S3RE_CALL(cg::kOperatorNew, msvc6::Crt_OperatorNew)(sizeof(ui::WithElement<CCreateGroupDialog>));
        CCreateGroupDialog* dialog = nullptr;
        if (block != nullptr) {
            dialog = static_cast<CCreateGroupDialog*>(block)->Construct(
                self->graphics, self->menu_thread, 1u);
        }
        if (dialog == nullptr) {
            S3RE_CALL(cg::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog, texts::kLobbyDialogsFile,
                                                                     cg::kOutOfMemoryLine);
        }
        if (self->menu_thread->RunModalDialog(dialog) == cg::kModalCreate) {
            dialog->GetTexts(&name, &description, &password);
            WithSharedLock(self->shared,
                           [&] { self->shared->lobby_manager->CreateChatGroup(&name, &description, &password); });
        }
        if (dialog != nullptr) {
            delete dialog->Element();
        }
    }
    // 0x443278..0x44331a: the locals destroyed.
    group->Destroy();
    msvc6::String_Erase(&password, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&password, nullptr, 1);
    msvc6::String_Erase(&description, nullptr, 0, g_stringNpos.get());
    if (description.ptr != nullptr) {  // the inlined release
        auto* count = &description.ReferenceCount();
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    description.ptr = nullptr;
    description.len = 0;
    description.res = 0;
    msvc6::String_Erase(&name, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&name, nullptr, 1);
}

using CreateGroupFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t unused);

S3RE_HOOK(0x00442fb0, CLobbyDialog_CreateGroup, decltype(&CLobbyDialog_CreateGroup), Original_LobbyDialog_CreateGroup,
          CLobbyDialog_CreateGroup);

}  // namespace s3re::game::ui
