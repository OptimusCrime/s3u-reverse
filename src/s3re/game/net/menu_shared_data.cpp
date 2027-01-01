// The small members of the menus' shared data (Dirk\MenuShared.cpp). Its lock is the one of the game settings.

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

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoRequest = -1;
constexpr std::uint32_t kStatusTextNetError = 0x90010;  // a text id, not an offset (raw-ok)

// The settings' lock.
framework::CCriticalSection* SettingsLock() {
    return static_cast<framework::CCriticalSection*>(ReturnThis(&g_gameSettings));
}

}  // namespace

// The critical section that guards the menus' shared data.
framework::CCriticalSection* MenuSharedData::GetLock() { return SettingsLock(); }

// Locks the menus' shared data.
std::uint32_t MenuSharedData::Lock() { return SettingsLock()->Enter(); }

// Unlocks the menus' shared data.
std::uint32_t MenuSharedData::Unlock() { return SettingsLock()->Leave(); }

// Tells whether the net thread is still busy with an older request than the one the menus asked for last.
std::uint32_t MenuSharedData::IsRequestSuperseded() const {
    const std::int32_t processing = processing_request;
    return processing != kNoRequest && processing != requested_state ? 1 : 0;
}

// The net thread marks itself busy before a blocking network call (and takes over the current request).
void MenuSharedData::BeginNetOperation(std::uint32_t keep) {
    Lock();
    busy = 1;
    if (static_cast<std::uint8_t>(keep) == 0) {
        processing_request = requested_state;
    }
    Unlock();
}

// The net thread marks itself idle after a blocking network call.
void MenuSharedData::EndNetOperation(std::uint32_t keep) {
    Lock();
    busy = 0;
    if (static_cast<std::uint8_t>(keep) == 0) {
        processing_request = kNoRequest;
    }
    Unlock();
}

// The net thread reports a failed network operation to the menus (unless the menus have already asked for something
// newer).
void MenuSharedData::SetNetError(framework::NetworkError error) {
    Lock();
    const bool superseded = static_cast<std::uint8_t>(this->IsRequestSuperseded()) != 0;
    DebugLog(texts::kNetErrorBufferedSelected, processing_request, requested_state);
    status_text = kStatusTextNetError;
    net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    if (!superseded) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
        error_flag = 1;
        last_error = error;
    }
    processing_request = requested_state;
    Unlock();
}

// The menus ask the net thread to leave the current session: go offline in the lobby, else back to the open connection
// or the session list.
void MenuSharedData::RequestLeaveSession() {
    GameLock lock(SettingsLock());
    if (online != 0) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kNone);
    } else {
        requested_state = static_cast<std::int32_t>(session.IsNone() ? MenuNetState::kConnectionOpen
                                                                     : MenuNetState::kSessionSelected);
    }
    DebugLog(texts::kNetBufferedNew, processing_request, requested_state);
}

// Logs off from the online lobby.
void MenuSharedData::DisconnectFromLobby() {
    GameLock lock(GetLock());
    lobby_client->Logout();
    online = 0;
    lobby_group.Clear();
}

// Tells the lobby that this game has left its lobby entry (so the shared data's destructor doesn't log off).
void MenuSharedData::UnlinkFromLobbyGame() {
    unlinked = 1;
    lobby_manager->UnlinkGameGroups();
}

S3RE_METHOD(0x004672d0, MenuSharedData::GetLock);
S3RE_METHOD(0x00467290, MenuSharedData::Lock);
S3RE_METHOD(0x004672b0, MenuSharedData::Unlock);
S3RE_METHOD(0x004682d0, MenuSharedData::IsRequestSuperseded);
S3RE_METHOD(0x00468270, MenuSharedData::BeginNetOperation);
S3RE_METHOD(0x004682a0, MenuSharedData::EndNetOperation);
S3RE_METHOD(0x00468200, MenuSharedData::SetNetError);
S3RE_METHOD(0x004672e0, MenuSharedData::RequestLeaveSession);
S3RE_METHOD(0x00467890, MenuSharedData::DisconnectFromLobby);
S3RE_METHOD(0x004681d0, MenuSharedData::UnlinkFromLobbyGame);

}  // namespace s3re::game
