// The lobby dialog's zone buttons (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 4. No direct callers (a handler slot).
//
//   0x004424a0 CLobbyDialog_OnZoneButton (button):
//              - under the menu shared data's CLock (+0xc8 -> GetLock
//                0x4672d0; 0x60da00 / 0x60da20; EAX is ~CLock's);
//              - the state: 1, 2, 4 or 6 when `button` is the element (the
//                virtual base through the vbptr at +4) of the button at
//                +0xfb0, +0x1044, +0x10d8 or +0x116c; otherwise the first
//                dword of the local CLock (what its constructor stored);
//              - an empty text built from "" (0x7a7868) through two
//                temporaries (no allocations), a default CGroup
//                (0x5da750), lobby manager (+0x164)->ChangeState(state,
//                the CGroup constructor's EAX, &text) (0x4520e0), the group
//                destroyed (0x5dac50), the text split, erased and freed
//                (all inlined);
//              - state 4: manager->SetOptionMask(+0x5e9c) (0x457030).
//   0x004427e0 CLobbyDialog_OnLeaveButton (button) (r20-part2; was
//              Lobby_sub_4427e0): the same with state -1 (`button` unused):
//              under the lock, ChangeState(-1, default CGroup, empty text)
//              (the text built the same way; no allocations). EAX is
//              ~CLock's. Stored as a handler by CLobbyDialog's constructor
//              (0x440199).
//
// The text's allocator byte is an uninitialized byte of the original's
// frame ([esp+13h]); the text is freed before the function returns and the
// byte is never read, so ours uses 0 (docs/reimplementation_notes.md,
// allocator bytes (b)); the tests record the text without it.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/leftover_register.h"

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

namespace zb {
constexpr std::uint32_t kStates[] = {1, 2, 4, 6};
constexpr std::uint32_t kStateGameList = 4;
constexpr std::uint32_t kStateLeave = 0xffffffffu;  // OnLeaveButton's -1
constexpr std::uint32_t kMemmove = 0x0061e860;
}  // namespace zb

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

// 0x442584..0x44272f (0x442815..0x442a0a in OnLeaveButton): an empty text
// (from "" through two temporaries, no allocations), a default CGroup,
// manager->ChangeState(state, group, &text), the group destroyed, the text
// split, erased and released inline.
void ChangeStateWithEmptyText(CLobbyDialog* self, std::uint32_t state) {
    msvc6::String text;
    text.allocator = 0;  // an uninitialized frame byte in the original (see the header)
    msvc6::String_Tidy(&text, nullptr, 0);
    msvc6::ObjectBytes<game::lobby::Group> group;
    const game::lobby::Group* const made = group->ConstructDefault();
    self->shared->lobby_manager->ChangeState(state, made, &text);
    group->Destroy();
    // 0x4426a1..0x4426eb: the inlined split of a shared buffer.
    const std::uint32_t npos = g_stringNpos.get();
    if (text.ptr != nullptr) {
        const auto count = static_cast<std::uint8_t>(text.ptr[-1]);
        if (count != 0 && count != 0xff) {
            char* const shared = text.ptr;
            msvc6::String_Tidy(&text, nullptr, 1);
            msvc6::String_AssignChars(&text, nullptr, shared, static_cast<std::uint32_t>(std::strlen(shared)));
        }
    }
    // 0x4426ef..0x44272f: the inlined erase(0, npos), then the release.
    const std::uint32_t n = text.len < npos ? text.len : npos;
    if (n != 0) {
        S3RE_CALL(zb::kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + n, text.len - n);
        const std::uint32_t rest = text.len - n;
        if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
            text.len = rest;
            text.ptr[rest] = 0;
        }
    }
    ReleaseInline(&text);
}

}  // namespace

// Purpose: Switches the lobby to the zone of the pressed button (probably
// the lobby rooms, groups, game list and game setup tabs).
void __fastcall CLobbyDialog_OnZoneButton(CLobbyDialog* self, void*, s3re::game::ui::CScreenElement* button) {
    WithSharedLock(self->shared, [&](const framework::CLock& lock) {
        std::uint32_t state = msvc6::PointerLeftover(lock.section);  // the original's leftover register value
        for (std::size_t k = 0; k < 4; ++k) {
            if (button == self->zone_buttons[k].Element()) {
                state = zb::kStates[k];
                break;
            }
        }
        ChangeStateWithEmptyText(self, state);
        if (state == zb::kStateGameList) {
            self->shared->lobby_manager->SetOptionMask(self->option_mask);
        }
    });
}

using ZoneButtonFn = std::uint32_t(__fastcall*)(CLobbyDialog* self, void* edx, std::uint32_t button);

// Purpose: Leaves the current lobby zone (probably the dialog's back or
// leave button): the lobby manager changes to state -1.
void __fastcall CLobbyDialog_OnLeaveButton(CLobbyDialog* self, void*, std::uintptr_t /*button*/) {
    WithSharedLock(self->shared, [&] { ChangeStateWithEmptyText(self, zb::kStateLeave); });
}

S3RE_HOOK(0x004427e0, CLobbyDialog_OnLeaveButton, decltype(&CLobbyDialog_OnLeaveButton), Original_LobbyDialog_OnLeaveButton,
          CLobbyDialog_OnLeaveButton);

S3RE_HOOK(0x004424a0, CLobbyDialog_OnZoneButton, decltype(&CLobbyDialog_OnZoneButton), Original_LobbyDialog_OnZoneButton,
          CLobbyDialog_OnZoneButton);

}  // namespace s3re::game::ui
