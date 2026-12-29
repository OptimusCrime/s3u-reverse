// CMenuSharedData::ConnectToLobby (0x004676e0, Dirk\MenuShared.cpp;
// r18-part3). thiscall (), no stack arguments. Only caller
// CLogonStatusDialog::CLogonStatusDialog (online only).
//
//   A local WCValOrderedVector<String> (capacity 10: operator new(0xa0)
//   0x61efb9, null -> capacity 0; filled, length 0, grow 5) assigned from
//   the game configuration's server list (GameConfig::Object3C 0x412110;
//   the inlined operator=: unless the same object, resize(0) 0x40a580 and
//   on success a positive length set to 0, base_copy 0x40a380, grow copied,
//   length copied when there is a block, else 0). The copy is never used.
//   Under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//   0x60da20): CLobbyClient::NewSession 0x5dcbd0 on +0x160; the lobby
//   manager (+0x164) Lobby_sub_450e60(&player_name +0x13c,
//   GameConfig::Dword28 0x4120a0, 1) ret 0xc (the 1 is pushed before the
//   Dword28 call, which takes no argument); online +0x15c = 1;
//   CGroup::Clear 0x5dadf0 of +0x168.
//   Then the local's inlined destructor: the WCBareVectorBase<String>
//   vtable; with a block: the empty hook 0x59f200, each of the filled
//   strings erase(0, npos) 0x407b10 and _Tidy(true) 0x402170, the block
//   freed (operator delete 0x61e4ef). EAX: operator delete's, or 0 without
//   a block.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();                                                                     // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
s3re::game::CLobbyManager* __fastcall CLobbyManager_Start(CLobbyManager* self, void*, const msvc6::String* playerName,
                                             std::uint32_t value,
                                             std::uint32_t offline);  // game/ui/lobby_manager_start.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kConfigServers = 0x00412110;    // GameConfig::Object3C (the server list)
constexpr std::uintptr_t kConfigDword28 = 0x004120a0;    // GameConfig::Dword28
constexpr std::uintptr_t kVectorResize = 0x0040a580;     // WCValVector<String>::resize
constexpr std::uintptr_t kVectorBaseCopy = 0x0040a380;   // WCBareVectorBase<String>::base_copy
constexpr std::uintptr_t kNewSession = 0x005dcbd0;       // LobbyClient::CLobbyClient::NewSession
constexpr std::uintptr_t kManagerLogon = 0x00450e60;     // Lobby_sub_450e60 (the lobby manager)
constexpr std::uintptr_t kGroupClear = 0x005dadf0;       // LobbyClient::CGroup::Clear

constexpr std::uint32_t kStringBytes = 16;

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using ServerVector = watcom::WCValOrderedVector<msvc6::String>;

// 0x467761..0x4677b4: the inlined operator=.
void AssignLocal(ServerVector& v, const watcom::VectorBase* from) {
    if (v.Plain() == from) {
        return;
    }
    if (S3RE_CALL(kVectorResize, watcom::StringVector_Resize)(v.Plain(), nullptr, 0) != 0 &&
        v.length > 0) {
        v.length = 0;
    }
    S3RE_CALL(kVectorBaseCopy, watcom::StringVector_BaseCopy)(v.Plain(), nullptr, from);
    v.grow = from->grow;
    v.length = v.data != nullptr ? from->length : 0;
}

// The configuration's list of lobby servers.
const watcom::VectorBase* ConfigServers() {
    return g_config.get().Object3C();
}

// The part under the shared data's lock.
void LogOnToLobby(MenuSharedData* self, ServerVector& servers) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(self->GetLock());
    S3RE_TRY {
        AssignLocal(servers, ConfigServers());
        self->lobby_client->NewSession();
        const std::uint32_t value = g_config.get().Dword28();
        self->lobby_manager->Start(&self->player_name, value, 1);
        self->online = 1;
        self->lobby_group->Clear();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 2
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace

using ConnectToLobbyFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx);

void __fastcall CMenuSharedData_ConnectToLobby(MenuSharedData* self, void* edx);

S3RE_HOOK(0x004676e0, CMenuSharedData_ConnectToLobby,decltype(&CMenuSharedData_ConnectToLobby), Original_CMenuSharedData_ConnectToLobby,
          CMenuSharedData_ConnectToLobby);

// Purpose: Logs on to the online lobby: opens a new lobby session, hands
// the player's lobby name to the lobby manager and marks the menus online.
void __fastcall CMenuSharedData_ConnectToLobby(MenuSharedData* self, void*) {
    ServerVector servers;
    LogOnToLobby(self, servers);
}

}  // namespace s3re::game
