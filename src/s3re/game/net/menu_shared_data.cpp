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
#include "registration.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>

// Our replacements called here.
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::game::ui {
}  // namespace s3re::game::ui
namespace s3re::watcom {
std::uint32_t ConnectionShortcutVector_BareResize(::s3re::watcom::VectorBase* self,
                                                  std::uint32_t n);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::int32_t kNoRequest = -1;
constexpr std::uint32_t kStatusTextNetError = 0x90010;  // a text id, not an offset (raw-ok)

// The settings lock, as the original asks for it (ReturnThis on g_gameSettings).
framework::CCriticalSection* SettingsLock() {
    return static_cast<framework::CCriticalSection*>(ReturnThis(&g_gameSettings));
}

}  // namespace

// Purpose: The critical section that guards the menus' shared data.
framework::CCriticalSection* MenuSharedData::GetLock() {
    return SettingsLock();
}

// Purpose: Locks the menus' shared data.
std::uint32_t CMenuSharedData_Lock(MenuSharedData*) {
    return SettingsLock()->Enter();
}

// Purpose: Unlocks the menus' shared data.
std::uint32_t MenuSharedData::Unlock() {
    return SettingsLock()->Leave();
}

// Purpose: Tells whether the net thread is still busy with an older request
// than the one the menus asked for last.
std::uint32_t MenuSharedData::IsRequestSuperseded() const {
    const std::int32_t processing = processing_request;
    return processing != kNoRequest && processing != requested_state ? 1 : 0;
}

// Purpose: The net thread marks itself busy before a blocking network call
// (and takes over the current request).
void MenuSharedData::BeginNetOperation(std::uint32_t keep) {
    Lock();
    busy = 1;
    if (static_cast<std::uint8_t>(keep) == 0) {
        processing_request = requested_state;
    }
    Unlock();
}

// Purpose: The net thread marks itself idle after a blocking network call.
void MenuSharedData::EndNetOperation(std::uint32_t keep) {
    Lock();
    busy = 0;
    if (static_cast<std::uint8_t>(keep) == 0) {
        processing_request = kNoRequest;
    }
    Unlock();
}

// Purpose: The net thread reports a failed network operation to the menus
// (unless the menus have already asked for something newer).
void MenuSharedData::SetNetError(std::int32_t code) {
    Lock();
    const bool superseded =
        static_cast<std::uint8_t>(this
                                      ->IsRequestSuperseded()) != 0;
    GameDebugLog(texts::kNetErrorBufferedSelected, processing_request, requested_state);
    status_text = kStatusTextNetError;
    net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    if (!superseded) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        error_flag = 1;
        last_error = code;
    }
    processing_request = requested_state;
    Unlock();
}

// Purpose: The menus ask the net thread to leave the current session: go
// offline in the lobby, else back to the open connection or the session list.
void MenuSharedData::RequestLeaveSession() {
    GameLock lock(SettingsLock());
    if (online != 0) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kNone);
    } else {
        const void* const guid = session.GetInstance();
        const bool noSession = std::memcmp(guid, &g_guidNull, sizeof(std::uint32_t[4])) == 0;
        requested_state = static_cast<std::int32_t>(noSession ? MenuNetState::kConnectionOpen
                                                                    : MenuNetState::kSessionSelected);
    }
    GameDebugLog(texts::kNetBufferedNew, processing_request, requested_state);
}

// Purpose: Logs off from the online lobby.
void MenuSharedData::DisconnectFromLobby() {
    GameLock lock(GetLock());
    lobby_client->Logout();
    online = 0;
    lobby_group->Clear();
}

// Purpose: Tells the lobby that this game has left its lobby entry (so the
// shared data's destructor doesn't log off).
void MenuSharedData::UnlinkFromLobbyGame() {
    unlinked = 1;
    const std::uint32_t kind =
        g_gameSettings->TeamLayoutKind();
    lobby_manager
        ->UnlinkGameGroups(kind);
}

// Purpose: The checked index of the connection-shortcut vector's operator[].
std::uint32_t WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self,
                                                                          std::int32_t index) {
    return watcom::CheckedIndex(self, index, [self] {
        return watcom::ConnectionShortcutVector_BareResize(
            self, 1);
    });
}

// Purpose: Reallocates the connection-shortcut vector to n entries.
std::uint32_t WCValOrderedVector_CConnectionShortcut_resize(watcom::VectorBase* self,
                                                                      std::uint32_t n) {
    const std::uint32_t result = watcom::ConnectionShortcutVector_BareResize(
        self, n);
    if (result != 0 && self->length > n) {
        self->length = n;
    }
    return result;
}

S3RE_METHOD(0x004672d0, MenuSharedData::GetLock);
S3RE_FUNCTION(0x00467290, CMenuSharedData_Lock);
S3RE_METHOD(0x004672b0, MenuSharedData::Unlock);
S3RE_METHOD(0x004682d0, MenuSharedData::IsRequestSuperseded);
S3RE_METHOD(0x00468270, MenuSharedData::BeginNetOperation);
S3RE_METHOD(0x004682a0, MenuSharedData::EndNetOperation);
S3RE_METHOD(0x00468200, MenuSharedData::SetNetError);
S3RE_METHOD(0x004672e0, MenuSharedData::RequestLeaveSession);
S3RE_METHOD(0x00467890, MenuSharedData::DisconnectFromLobby);
S3RE_METHOD(0x004681d0, MenuSharedData::UnlinkFromLobbyGame);
S3RE_FUNCTION(0x004684c0, WCValOrderedVector_CConnectionShortcut_IndexCheck);
S3RE_FUNCTION(0x004685b0, WCValOrderedVector_CConnectionShortcut_resize);

}  // namespace s3re::game
