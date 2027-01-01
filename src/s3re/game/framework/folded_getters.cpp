// Getters of several classes whose code the original's linker had made one function.

#include "game/framework/folded_getters.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "game/globals.h"
#include "game/net/event_file_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/net_help_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "system/handles.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

std::uint32_t DirkPlayer::Race() const { return race; }

// The setting "Newbie".
std::uint8_t GameConfig::IsNewbie() const { return newbie; }

std::uint32_t DirkPlayer::PlayerId() const { return value10; }

std::uint32_t DirkPlayer::Party() const { return party; }

std::uint32_t DirkPlayer::Type() const { return type; }

std::uint32_t DirkPlayer::RequestedParty() const { return party70; }

std::uint8_t DirkPlayer::RaceLocked() const { return race_byte; }

// Gives three values of a player setup that the savegame and the setup dialogs store (probably start-position data from
// the map).
std::uint32_t DirkPlayer::SavedValues(std::uint32_t* a, std::uint32_t* b, std::uint32_t* c) {
    *a = saved_values[0];
    *b = saved_values[1];
    *c = saved_values[2];
    return saved_values[2];
}

s3re::WindowHandle framework::CWindowBase::GetHandle() const { return window; }

s3re::game::framework::Win32Handle framework::CWin32Handle::GetHandle() const { return handle; }

// The open registry key (null: none).
s3re::RegistryKeyHandle framework::CRegistryKey::GetHandle() const { return key; }

void* framework::CInternetHandle::GetHandle() const { return handle; }

// The second id of a player setup ("SLOT: Ids").
std::uint32_t DirkPlayer::NetPlayerId() const { return id04; }

// How much the player wants to be told (the setting "MessageLevel").
std::uint32_t GameConfig::NotificationLevel() const { return notification_level; }

// The bytes an FTP session has received.
std::uint32_t framework::CFTPSession::BytesReceived() const { return bytesReceived; }

// The screen layout of the game's configuration.
std::uint32_t GameConfig::GetScreenLayout() const { return screen_layout; }

// The last step in the header of a recorded game's event file.
std::uint32_t net::CEventFile::GetLastStep() const { return header[1]; }

S3RE_METHOD(0x0049f4d0, DirkPlayer::PlayerId);
S3RE_METHOD(0x0049f590, DirkPlayer::Party);
S3RE_METHOD(0x0049f350, DirkPlayer::Type);
S3RE_METHOD(0x0049dec0, DirkPlayer::RequestedParty);
S3RE_METHOD(0x0049f580, DirkPlayer::RaceLocked);
S3RE_METHOD(0x0049fed0, DirkPlayer::SavedValues);
S3RE_METHOD(0x0049f510, DirkPlayer::Race);
S3RE_METHOD(0x00414030, GameConfig::IsNewbie);

}  // namespace s3re::game
