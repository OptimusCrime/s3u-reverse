// The small members of CMenuSharedData (Dirk\MenuShared.cpp, wip/console-r13;
// layout in game/net/menu_shared_layout.h). All thiscall on the shared data
// unless said otherwise. "The settings lock" is the critical section at the
// start of g_gameSettings (0x7a7a18), which ReturnThis 0x5b6c20 hands back.
//
// CMenuSharedData::GetLock (0x004672d0): -> the settings lock (ECX unused).
// CMenuSharedData::Lock (0x00467290) / Unlock (0x004672b0): enter / leave the
//   settings lock (Win32::CCriticalSection::Enter 0x60d670 / Leave 0x60d680;
//   EAX: theirs). ECX unused.
// CMenuSharedData::IsRequestSuperseded (0x004682d0): -> 1 when the net
//   thread works on a request (+0x10 != -1) other than the current one
//   (+0x10 != +0xc), else 0.
// CMenuSharedData::BeginNetOperation (0x00468270) / EndNetOperation
//   (0x004682a0): (bool keep) ret 4: under Lock / Unlock, busy (+0x14) = 1
//   / 0 and, unless keep (its low byte), the request being processed
//   (+0x10) = the requested one (+0xc) / -1.
// CMenuSharedData::SetNetError (0x00468200): (code) ret 4: under Lock /
//   Unlock: superseded = IsRequestSuperseded (through its address);
//   DebugLog "NET: Error buffered %i selected %i" (+0x10, +0xc); status
//   text (+0x78) = 0x90010, net state (+8) = 1; unless superseded the
//   requested state = 1, error flag (+0x70) = 1 and last error (+0x6c) =
//   code (the original tests the online flag +0x15c, but both of its
//   branches do the same); then +0x10 = +0xc. EAX: Unlock's.
// CMenuSharedData::RequestLeaveSession (0x004672e0): holding the settings
//   lock (Win32::CLock): the requested state = 0 when online (+0x15c), else
//   2 when the session description's GUID (Net_sub_5bb200 on +0xcc: its +8
//   part, or GUID_NULL when its +0 is 0) is GUID_NULL, else 3; DebugLog
//   "NET: Buffered %i New %i" (+0x10, +0xc).
// CMenuSharedData::DisconnectFromLobby (0x00467890): holding the lock (from
//   GetLock): the lobby client (+0x160) disconnected (Lobby_sub_5dd380),
//   online = 0, the lobby group (+0x168) reset (Lobby_sub_5dadf0).
// CMenuSharedData::UnlinkFromLobbyGame (0x004681d0): +0x15d = 1, then the
//   lobby manager (+0x164) gets Lobby_sub_454c20(GameSettings::
//   TeamLayoutKind 0x436b90 on g_gameSettings). EAX: that call's.
// WCValOrderedVector<DirectX::CConnectionShortcut>::IndexCheck (0x004684c0):
//   the shared IndexCheck (watcom::CheckedIndex) with the bare vector's
//   resize Menu_sub_463c10 (0x40-byte elements).
// WCValOrderedVector<DirectX::CConnectionShortcut>::resize (0x004685b0): (n)
//   ret 4: the bare resize 0x463c10(n); when it succeeds, a length above n
//   (unsigned) is clamped to n. EAX: the bare resize's.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/critical_section.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
const void* __fastcall DirectX_CRunningSession_GetInstance(s3re::game::framework::CRunningSession* self,
                                                           void*);  // game/framework/directx_netsession.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
}  // namespace s3re::game::ui
namespace s3re::watcom {
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                             std::uint32_t n);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kReturnThis = 0x005b6c20;             // ReturnThis (ours): the settings lock
constexpr std::uintptr_t kSectionEnter = 0x0060d670;           // Win32::CCriticalSection::Enter (ours)
constexpr std::uintptr_t kSectionLeave = 0x0060d680;           // Win32::CCriticalSection::Leave (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;                // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLock = 0x00467290;                   // CMenuSharedData::Lock (ours)
constexpr std::uintptr_t kUnlock = 0x004672b0;                 // CMenuSharedData::Unlock (ours)
constexpr std::uintptr_t kIsRequestSuperseded = 0x004682d0;    // CMenuSharedData::IsRequestSuperseded (ours)
constexpr std::uintptr_t kSessionGuid = 0x005bb200;            // Net_sub_5bb200 (network code)
constexpr std::uintptr_t kLobbyClientDisconnect = 0x005dd380;  // Lobby_sub_5dd380 (network code)
constexpr std::uintptr_t kLobbyGroupReset = 0x005dadf0;        // Lobby_sub_5dadf0 (network code)
constexpr std::uintptr_t kTeamLayoutKind = 0x00436b90;         // GameSettings::TeamLayoutKind (ours)
constexpr std::uintptr_t kLobbyUnlink = 0x00454c20;            // Lobby_sub_454c20 (network code)
constexpr std::uintptr_t kShortcutBareResize = 0x00463c10;     // WCBareVectorBase<CConnectionShortcut>::resize

constexpr std::int32_t kNoRequest = -1;
constexpr std::uint32_t kStatusTextNetError = 0x90010;  // a text id, not an offset (raw-ok)

// The settings lock, as the original asks for it (ReturnThis on g_gameSettings).
framework::CCriticalSection* SettingsLock() {
    return static_cast<framework::CCriticalSection*>(S3RE_CALL(kReturnThis, ReturnThis)(&g_gameSettings, nullptr));
}

}  // namespace

// Purpose: The critical section that guards the menus' shared data.
framework::CCriticalSection* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*) {
    return SettingsLock();
}

// Purpose: Locks the menus' shared data.
std::uint32_t __fastcall CMenuSharedData_Lock(MenuSharedData*, void*) {
    return SettingsLock()->Enter();
}

// Purpose: Unlocks the menus' shared data.
std::uint32_t __fastcall CMenuSharedData_Unlock(MenuSharedData*, void*) {
    return SettingsLock()->Leave();
}

// Purpose: Tells whether the net thread is still busy with an older request
// than the one the menus asked for last.
std::uint32_t __fastcall CMenuSharedData_IsRequestSuperseded(const MenuSharedData* self, void*) {
    const std::int32_t processing = self->processing_request;
    return processing != kNoRequest && processing != self->requested_state ? 1 : 0;
}

// Purpose: The net thread marks itself busy before a blocking network call
// (and takes over the current request).
void __fastcall CMenuSharedData_BeginNetOperation(MenuSharedData* self, void*, std::uint32_t keep) {
    self->Lock();
    self->busy = 1;
    if (static_cast<std::uint8_t>(keep) == 0) {
        self->processing_request = self->requested_state;
    }
    self->Unlock();
}

// Purpose: The net thread marks itself idle after a blocking network call.
void __fastcall CMenuSharedData_EndNetOperation(MenuSharedData* self, void*, std::uint32_t keep) {
    self->Lock();
    self->busy = 0;
    if (static_cast<std::uint8_t>(keep) == 0) {
        self->processing_request = kNoRequest;
    }
    self->Unlock();
}

// Purpose: The net thread reports a failed network operation to the menus
// (unless the menus have already asked for something newer).
void __fastcall CMenuSharedData_SetNetError(MenuSharedData* self, void*, std::int32_t code) {
    self->Lock();
    const bool superseded =
        static_cast<std::uint8_t>(self
                                      ->IsRequestSuperseded()) != 0;
    GameDebugLog(texts::kNetErrorBufferedSelected, self->processing_request, self->requested_state);
    self->status_text = kStatusTextNetError;
    self->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    if (!superseded) {
        self->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        self->error_flag = 1;
        self->last_error = code;
    }
    self->processing_request = self->requested_state;
    self->Unlock();
}

// Purpose: The menus ask the net thread to leave the current session: go
// offline in the lobby, else back to the open connection or the session list.
void __fastcall CMenuSharedData_RequestLeaveSession(MenuSharedData* self, void*) {
    GameLock lock(SettingsLock());
    if (self->online != 0) {
        self->requested_state = static_cast<std::int32_t>(MenuNetState::kNone);
    } else {
        const void* const guid = self->session.GetInstance();
        const bool noSession = std::memcmp(guid, &g_guidNull, sizeof(std::uint32_t[4])) == 0;
        self->requested_state = static_cast<std::int32_t>(noSession ? MenuNetState::kConnectionOpen
                                                                    : MenuNetState::kSessionSelected);
    }
    GameDebugLog(texts::kNetBufferedNew, self->processing_request, self->requested_state);
}

// Purpose: Logs off from the online lobby.
void __fastcall CMenuSharedData_DisconnectFromLobby(MenuSharedData* self, void*) {
    GameLock lock(self->GetLock());
    self->lobby_client->Logout();
    self->online = 0;
    self->lobby_group->Clear();
}

// Purpose: Tells the lobby that this game has left its lobby entry (so the
// shared data's destructor doesn't log off).
void __fastcall CMenuSharedData_UnlinkFromLobbyGame(MenuSharedData* self, void*) {
    self->unlinked = 1;
    const std::uint32_t kind =
        g_gameSettings->TeamLayoutKind();
    self->lobby_manager
        ->UnlinkGameGroups(kind);
}

// Purpose: The checked index of the connection-shortcut vector's operator[].
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self, void*,
                                                                          std::int32_t index) {
    return watcom::CheckedIndex(self, index, [self] {
        return S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(
            self, nullptr, 1);
    });
}

// Purpose: Reallocates the connection-shortcut vector to n entries.
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self, void*,
                                                                      std::uint32_t n) {
    const std::uint32_t result = S3RE_CALL(kShortcutBareResize, watcom::ConnectionShortcutVector_BareResize)(
        self, nullptr, n);
    if (result != 0 && self->length > n) {
        self->length = n;
    }
    return result;
}

using LockFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx);
using KeepFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::uint32_t keep);
using SetErrorFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx, std::int32_t code);
using VoidFn = void(__fastcall*)(MenuSharedData* self, void* edx);
using UnlinkFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx);
using GetLockFn = decltype(&CMenuSharedData_GetLock);
S3RE_HOOK(0x004672d0, CMenuSharedData_GetLock, GetLockFn, Original_CMenuSharedData_GetLock, CMenuSharedData_GetLock);
S3RE_HOOK(0x00467290, CMenuSharedData_Lock, decltype(&CMenuSharedData_Lock), Original_CMenuSharedData_Lock, CMenuSharedData_Lock);
S3RE_HOOK(0x004672b0, CMenuSharedData_Unlock, decltype(&CMenuSharedData_Unlock), Original_CMenuSharedData_Unlock, CMenuSharedData_Unlock);
using SupersededFn = decltype(&CMenuSharedData_IsRequestSuperseded);
S3RE_HOOK(0x004682d0, CMenuSharedData_IsRequestSuperseded, SupersededFn, Original_CMenuSharedData_IsRequestSuperseded,
          CMenuSharedData_IsRequestSuperseded);
S3RE_HOOK(0x00468270, CMenuSharedData_BeginNetOperation, decltype(&CMenuSharedData_BeginNetOperation), Original_CMenuSharedData_BeginNetOperation,
          CMenuSharedData_BeginNetOperation);
S3RE_HOOK(0x004682a0, CMenuSharedData_EndNetOperation, decltype(&CMenuSharedData_EndNetOperation), Original_CMenuSharedData_EndNetOperation,
          CMenuSharedData_EndNetOperation);
S3RE_HOOK(0x00468200, CMenuSharedData_SetNetError, decltype(&CMenuSharedData_SetNetError), Original_CMenuSharedData_SetNetError,
          CMenuSharedData_SetNetError);
S3RE_HOOK(0x004672e0, CMenuSharedData_RequestLeaveSession, decltype(&CMenuSharedData_RequestLeaveSession), Original_CMenuSharedData_RequestLeaveSession,
          CMenuSharedData_RequestLeaveSession);
S3RE_HOOK(0x00467890, CMenuSharedData_DisconnectFromLobby, decltype(&CMenuSharedData_DisconnectFromLobby), Original_CMenuSharedData_DisconnectFromLobby,
          CMenuSharedData_DisconnectFromLobby);
S3RE_HOOK(0x004681d0, CMenuSharedData_UnlinkFromLobbyGame, decltype(&CMenuSharedData_UnlinkFromLobbyGame), Original_CMenuSharedData_UnlinkFromLobbyGame,
          CMenuSharedData_UnlinkFromLobbyGame);
using IndexCheckFn = decltype(&WCValOrderedVector_CConnectionShortcut_IndexCheck);
S3RE_HOOK(0x004684c0, WCValOrderedVector_CConnectionShortcut_IndexCheck, IndexCheckFn,
          Original_WCValOrderedVector_CConnectionShortcut_IndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck);
using ResizeFn = decltype(&WCValOrderedVector_CConnectionShortcut_resize);
S3RE_HOOK(0x004685b0, WCValOrderedVector_CConnectionShortcut_resize, ResizeFn,
          Original_WCValOrderedVector_CConnectionShortcut_resize, WCValOrderedVector_CConnectionShortcut_resize);

}  // namespace s3re::game
