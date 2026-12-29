// CLobbyManager::EnterState (0x00451160, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_451160). thiscall (state, CGroup* group, string* name)
// ret 0xc; EAX is whatever the last call left (not compared).
//   state -1 goes one level back from the current state (+0xc): 0, 1 -> 0;
//   2, 4, 6 -> 1; 3 -> 2; 5 -> the saved state +0xb78; else
//   Win32::ThrowAssertmentFailed("Invalid zone", LobbyManager.cpp, 181)
//   (which throws); any other state is taken as it is. Then by the new
//   state:
//   1: group slot +0x20 = CGroup(1, 0, "", "", 0, CGroupEntry(), 0, 0)
//      with name "" (SetGroup 0x451120); +0xe00 = +0xf28 = -1, byte
//      +0xf2c = 1;
//   2: slot +0x13c = CGroup(2, ...) with "", slot +0x258 = the group
//      +0xb7c with ""; CGroup::Clear(+0xc98);
//   3: slot +0x490 = (group, name) and +0xdb4 = *name when the group is
//      valid (an id), else (+0xc98, +0xdb4);
//   4: slot +0x5ac = CGroup(3, ...) with ""; SetOptionMask(+0x6e4)
//      0x457030;
//   5: slot +0x6e8 = (group, ""); byte +0x820 = 0 when the group is not
//      valid;
//   6: +0xe00 = +0xf28 = -1, byte +0xf2c = 1; slot +0x824 = CGroup(4, ...)
//      with "".
// The empty strings are built inline (_Tidy or string(allocator), then
// from "" through two temporaries) or by string("", -1) 0x401a10, and
// destroyed by erase + _Tidy(true) or ~string, as the original does per
// case; the CGroupEntry's host string likewise.
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x637c9b); the assert's throw leaves nothing allocated.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace es {
constexpr Dword kBack = 0xffffffffu;
constexpr std::int32_t kInvalidZoneLine = 181;

S3RE_CODE_CONSTANT std::uintptr_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);  // CLobbyManager::SetGroup(slot, group, name)
S3RE_CODE_CONSTANT std::uintptr_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);
constexpr std::uint32_t kThrowAssert = 0x006119b0;
}  // namespace es

struct NewGroupCase {
    Dword type;
    msvc6::ObjectBytes<lobby::Group> CLobbyManager::*slot;
    Make name, second, first;  // made in this order: name, second, first
    End entryHost, first_, second_, name_;  // destroyed in this order (after ~CGroup)
};

// slot = CGroup(type, 0, &first, &second, 0, CGroupEntry(), 0, 0), joined with `name` as the password.
void SetNewGroup(CLobbyManager* self, const NewGroupCase& c) {
    String name, second, first;
    MakeEmpty(&name, c.name);
    MakeEmpty(&second, c.second);
    MakeEmpty(&first, c.first);
    GroupRecord entry;
    msvc6::ObjectBytes<Group> group;
    BuildGroup(group.get(), &entry, c.type, &first, &second);
    self->SetGroup((self->*c.slot).get(), group.get(), &name);
    group->Destroy();
    EndString(&entry.address->host, c.entryHost);
    EndString(&first, c.first_);
    EndString(&second, c.second_);
    EndString(&name, c.name_);
}

void ResetSelection(CLobbyManager* self) {
    self->selected_index = -1;
    self->selected_key = -1;
    self->selection_changed = 1;
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_EnterState(CLobbyManager* self, void* edx, Dword state, const Group* group,
                                                  const String* password);
using EnterStateFn = decltype(&CLobbyManager_EnterState);

S3RE_HOOK(0x00451160, CLobbyManager_EnterState, EnterStateFn, Original_CLobbyManager_EnterState,
          CLobbyManager_EnterState);

// Purpose: Switches the lobby manager to another screen state (or one back)
// and resets that state's group slot to a fresh group.
std::uint32_t __fastcall CLobbyManager_EnterState(CLobbyManager* self, void*, Dword state, const Group* group,
                                                  const String* password) {
    Dword& current = self->state;
    if (state != es::kBack) {
        current = state;
    } else {
        switch (current) {
        case 0:
        case 1:
            current = 0;
            break;
        case 2:
        case 4:
        case 6:
            current = 1;
            break;
        case 3:
            current = 2;
            break;
        case 5:
            current = self->start_mode;
            break;
        default: {
            S3RE_CALL(es::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidZone, texts::kLobbyManagerFile,
                                                                     es::kInvalidZoneLine);
            break;
        }
        }
    }
    switch (current) {
    case 1:
        SetNewGroup(self, {1, &CLobbyManager::lobby_group, Make::kTidy, Make::kTidy, Make::kTidy, End::kErase, End::kErase,
                           End::kErase, End::kErase});
        ResetSelection(self);
        break;
    case 2: {
        SetNewGroup(self, {2, &CLobbyManager::group13c, Make::kTidy, Make::kTidy, Make::kDefault, End::kDestructor,
                           End::kErase, End::kErase, End::kErase});
        String empty;
        MakeEmpty(&empty, Make::kDefault);
        self->SetGroup(self->group258.get(), self->saved_group_b7c.get(), &empty);
        EraseAndTidy(&empty);
        self->last_chat_group->Clear();
        break;
    }
    case 3:
        if (group->IsValid()) {
            self->SetGroup(self->chat_group.get(), group, password);
            self->last_chat_password.AssignSubstr(password, 0, msvc6::detail::Npos());
        } else {
            self->SetGroup(self->chat_group.get(), self->last_chat_group.get(), &self->last_chat_password);
        }
        break;
    case 4:
        SetNewGroup(self, {3, &CLobbyManager::group5ac, Make::kDefault, Make::kDefault, Make::kDefault, End::kDestructor,
                           End::kErase, End::kErase, End::kErase});
        self->SetOptionMask(self->option_mask);
        break;
    case 5: {
        String empty;
        FromEmptyText(&empty);
        self->SetGroup(self->game_group.get(), group, &empty);
        EraseAndTidy(&empty);
        if (!group->IsValid()) {
            self->game_flag820 = 0;
        }
        break;
    }
    case 6:
        ResetSelection(self);
        SetNewGroup(self, {4, &CLobbyManager::group824, Make::kFromChars, Make::kFromChars, Make::kFromChars,
                           End::kDestructor, End::kErase, End::kDestructor, End::kDestructor});
        break;
    default:
        break;
    }
    return 0;
}

}  // namespace s3re::game::ui
