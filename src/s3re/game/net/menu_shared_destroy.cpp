// CMenuSharedData::~CMenuSharedData (0x00467070; Dirk\MenuShared.cpp;
// b3-part4). thiscall, no arguments (layout: game/net/menu_shared_layout.h).
// Called by CConsoleThread's menu clean-up before operator delete.
//
// - Holding the settings lock (Win32::CLock 0x60da00 on ReturnThis 0x5b6c20
//   of g_gameSettings): when online (+0x15c) and not yet unlinked (+0x15d),
//   DisconnectFromLobby 0x467890; the two events (+0x0 lpNetToEvent, +0x4
//   lpNetFromEvent), when set, deleted through the vtable at their +4 (slot
//   0, the scalar deleting destructor, with 1); ~CLock 0x60da20.
// - The members in reverse order of the constructor 0x466dd0: the vectors
//   +0x2bc (vtable 0x657170, ~WCBareVectorBase<unsigned> 0x458590), +0x2a0
//   (0x657130) and +0x284 (0x656d2c) (~WCBareVectorBase<String> 0x44cf50),
//   the lobby group +0x168 (~CGroup 0x5dac50), the strings +0x14c, +0x13c,
//   +0x12c, +0x11c, +0xbc (each erase(0, npos) 0x407b10, then _Tidy(true)
//   0x402170), the connection shortcut +0x7c (~CConnectionShortcut
//   0x5ba7b0), the vectors +0x50 (vtable 0x6573a8, 0x462eb0), +0x34
//   (0x657370, 0x4633d0) and +0x18 (0x6574e4, 0x468420).
// EAX: the last destructor's. The EH states only matter if one of these
// throws (they don't); ours mirrors only ~CLock on the unwind (state 13),
// not the members' destructors.

#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/vtables.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
void* __fastcall ReturnThis(void* self, void*);  // 0x5b6c20
}  // namespace s3re::game

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kReturnThis = S3RE_CODE(0x005b6c20, ReturnThis);          // ReturnThis: the settings lock
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);       // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);         // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kDisconnectFromLobby = S3RE_CODE(0x00467890, CMenuSharedData_DisconnectFromLobby);  // CMenuSharedData::DisconnectFromLobby
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);        // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uintptr_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);         // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);          // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uintptr_t kShortcutDestroy = S3RE_CODE(0x005ba7b0, DirectX_CConnectionShortcut_Destroy);     // DirectX::CConnectionShortcut::~CConnectionShortcut

using PatchServers = watcom::WCValSortedVector<msvc6::String>;
using PatchFiles = watcom::WCValOrderedVector<msvc6::String>;
using PatchVersions = watcom::WCValOrderedVector<unsigned int>;

// An event object: deleted through the vtable of its base at +4.
void DeleteEvent(framework::CEvent* event) {
    if (event != 0) {
        delete event;
    }
}

void DestroyString(msvc6::String* s) {
    s->Erase(0u, msvc6::detail::Npos());
    s->Tidy(1u);
}

}  // namespace

void __fastcall CMenuSharedData_Destroy(MenuSharedData* self, void* edx);
using MenuSharedDestroyFn = decltype(&CMenuSharedData_Destroy);

S3RE_HOOK(0x00467070, CMenuSharedData_Destroy, decltype(&CMenuSharedData_Destroy), Original_CMenuSharedData_Destroy,
          CMenuSharedData_Destroy);

// Purpose: tears down the data the menus share with the menu net thread
// when the menus close: leaves the lobby if still logged in, deletes the
// two thread events and destroys every member.
void __fastcall CMenuSharedData_Destroy(MenuSharedData* self, void*) {
    framework::CLock lock{};
    lock.Lock(static_cast<framework::CCriticalSection*>(S3RE_CALL(0x005b6c20, ReturnThis)(&g_gameSettings, nullptr)));
    S3RE_TRY {
        if (self->online != 0 && self->unlinked == 0) {
            self->DisconnectFromLobby();
        }
        DeleteEvent(self->net_to_event);
        DeleteEvent(self->net_from_event);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 13
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();

    watcom::DestroyInPlace(watcom::VectorOf<PatchVersions>(&self->patch_versions));
    watcom::DestroyInPlace(watcom::VectorOf<PatchFiles>(&self->patch_files));
    watcom::DestroyInPlace(watcom::VectorOf<PatchServers>(&self->patch_servers));
    self->lobby_group->Destroy();
    DestroyString(&self->password);
    DestroyString(&self->player_name);
    DestroyString(&self->game_name);
    DestroyString(&self->session.name);
    DestroyString(&self->text_bc);
    self->shortcut->Destroy();
    watcom::DestroyInPlace(self->players.get());
    watcom::DestroyInPlace(self->sessions.get());
    watcom::DestroyInPlace(self->shortcuts.get());
}

}  // namespace s3re::game
