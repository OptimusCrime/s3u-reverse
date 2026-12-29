// A lobby dialog's message box member (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 4 (the argument is unused). No direct callers (a handler
// slot).
//
//   0x00443340 CLobbyDialog_ShowLobbyMessage (unused):
//              - a CLock (0x60da00) on the menu shared data's lock
//                (+0xc8 -> CMenuSharedData::GetLock 0x4672d0), released at
//                the end (0x60da20; EAX is its);
//              - lobby manager = shared data +0x164; if its state
//                (0x601270, the dword +0xc) is 3: a copy of its group 0
//                (GetStateGroup 0x452390 into a local CGroup), the byte
//                result of 0x4373c0 on the returned group, the local
//                destroyed (0x5dac50); a zero result ends here;
//              - shared data +0x14 byte zero: PostCommand (0x416140)(12, 0)
//                on the dialog's element (virtual base through the vbptr
//                +4), end;
//              - otherwise the text 0x900b3 (CGraphicsData::TextAddress
//                0x5faaa0 on +0xc4, -1) into a local string (through two
//                temporaries when non-null), CDrawThread::ShowMessageBox
//                (0x496d50) on +0xc0 with (&text, 1), then the text split
//                (inlined: a shared buffer is released and copied), erased
//                (inlined erase(0, npos)) and freed (inlined).
//
// The local strings' allocator bytes come from an uninitialized byte of the
// original's frame ([esp+0fh]); they are freed before the function returns
// and never read, so ours uses 0 (docs/reimplementation_notes.md, allocator
// bytes (b)); the tests record the text without it.

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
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
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace mb {
constexpr std::uint32_t kStateCheckGroup = 3;
constexpr std::uint32_t kCommandClose = 12;
constexpr std::uint32_t kMessageText = 0x900b3;  // a text id (raw-ok: not a world offset)
constexpr std::uint32_t kAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kMemmove = 0x0061e860;
}  // namespace mb

// The inlined release of a string's buffer (count byte 0 or 0xff: freed,
// else decremented), then the string emptied.
void ReleaseInline(msvc6::String* s) {
    if (s->ptr != nullptr) {
        auto* count = &s->ReferenceCount();
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

// Purpose: Shows the lobby's message box (text 0x900b3) from a lobby
// dialog, unless the lobby manager's group check fails; offline the dialog
// is closed instead (probably).
void __fastcall CLobbyDialog_ShowLobbyMessage(CLobbyDialog* self, void*, std::uintptr_t /*unused*/) {
    WithSharedLock(self->shared, [&] {
        CLobbyManager* const manager = self->shared->lobby_manager;
        // (the getter is shared with other classes: Lobby_MemoryBlock_Size)
        if (manager->GetState() == mb::kStateCheckGroup) {
            msvc6::ObjectBytes<game::lobby::Group> group;
            const bool joined = manager->GetStateGroup(group.get(), 0u)->IsJoined();
            group->Destroy();
            if (!joined) {
                return;
            }
        }
        if (self->shared->busy == 0) {
            self->Element()->PostCommand(mb::kCommandClose, 0u);
            return;
        }
        const auto* source =
            self->graphics->TextAddress(mb::kMessageText, mb::kAnyLanguage);
        msvc6::String text;
        text.allocator = 0;  // an uninitialized frame byte in the original (see the header)
        msvc6::String_Tidy(&text, nullptr, 0);
        if (source != nullptr) {
            // 0x443431..0x4434e1: text = string(string(source)).
            msvc6::String first;
            first.allocator = 0;
            msvc6::String_Tidy(&first, nullptr, 0);
            msvc6::String_AssignChars(&first, nullptr, source, static_cast<std::uint32_t>(std::strlen(source)));
            msvc6::String second;
            second.allocator = 0;
            msvc6::String_Tidy(&second, nullptr, 0);
            msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
            msvc6::String_AssignSubstr(&text, nullptr, &second, 0, g_stringNpos.get());
            msvc6::String_Tidy(&second, nullptr, 1);
            ReleaseInline(&first);
        }
        self->menu_thread->ShowMessageBox(&text, 1u);
        // 0x4434fd..0x443547: the inlined split of a shared buffer.
        const std::uint32_t npos = g_stringNpos.get();
        if (text.ptr != nullptr) {
            const std::uint8_t count = static_cast<std::uint8_t>(text.ptr[-1]);
            if (count != 0 && count != 0xff) {
                char* const shared = text.ptr;
                msvc6::String_Tidy(&text, nullptr, 1);
                msvc6::String_AssignChars(&text, nullptr, shared, static_cast<std::uint32_t>(std::strlen(shared)));
            }
        }
        // 0x443549..0x443588: the inlined erase(0, npos).
        const std::uint32_t n = text.len < npos ? text.len : npos;
        if (n != 0) {
            S3RE_CALL(mb::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
            const std::uint32_t rest = text.len - n;
            if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
                text.len = rest;
                text.ptr[rest] = 0;
            }
        }
        ReleaseInline(&text);
    });
}

using ShowLobbyMessageFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t unused);

S3RE_HOOK(0x00443340, CLobbyDialog_ShowLobbyMessage, decltype(&CLobbyDialog_ShowLobbyMessage), Original_LobbyDialog_ShowLobbyMessage,
          CLobbyDialog_ShowLobbyMessage);

}  // namespace s3re::game::ui
