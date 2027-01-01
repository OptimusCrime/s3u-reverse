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

std::uint32_t GetMemberDword64(const DirkPlayer* self) { return self->race; }

// The setting "Newbie".
std::uint8_t GameConfig::GetByte189() const { return unk189; }

std::uint32_t GetMemberDword10(const DirkPlayer* self) { return self->value10; }

std::uint32_t GetMemberDword14(const DirkPlayer* self) { return self->party; }

std::uint32_t GetMemberDword5C(const DirkPlayer* self) { return self->type; }

std::uint32_t GetMemberDword70(const DirkPlayer* self) { return self->party70; }

std::uint8_t GetMemberByte68(const DirkPlayer* self) { return self->race_byte; }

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

std::uint8_t* framework::CMemoryBlock::GetData() const { return data; }

// The second id of a player setup ("SLOT: Ids").
std::uint32_t DirkPlayer::NetPlayerId() const { return id04; }

// How much the player wants to be told (the setting "MessageLevel").
std::uint32_t GameConfig_NotificationLevel(const GameConfig* self) { return self->notification_level; }

// The bytes an FTP session has received.
std::uint32_t CFTPSession_BytesReceived(const framework::CFTPSession* self) { return self->bytesReceived; }

// The number kept with a network request (when it was sent).
std::uint32_t CRequestType_GetValue(const net::CRequestType* self) { return self->value; }

// The screen layout of the game's configuration.
std::uint32_t GameConfig::GetScreenLayout() const { return screen_layout; }

// The last step in the header of a recorded game's event file.
std::uint32_t net::CEventFile::GetLastStep() const { return header[1]; }

S3RE_FUNCTION(0x0049f4d0, GetMemberDword10);
S3RE_FUNCTION(0x0049f590, GetMemberDword14);
S3RE_FUNCTION(0x0049f350, GetMemberDword5C);
S3RE_FUNCTION(0x0049dec0, GetMemberDword70);
S3RE_FUNCTION(0x0049f580, GetMemberByte68);
S3RE_METHOD(0x0049fed0, DirkPlayer::SavedValues);
S3RE_FUNCTION(0x0049f510, GetMemberDword64);
S3RE_METHOD(0x00414030, GameConfig::GetByte189);

}  // namespace s3re::game
