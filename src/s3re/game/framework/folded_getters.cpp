// Getters of several classes, which the original's linker shares: identical code is one function there, so an address
// can stand for getters of other classes, too (0x618250: the field at +4, 132 calls; 0x49dec0: +0x70).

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

// Purpose: Reads a dword setting of an object (the same code serves several classes), e.g. the
// notification level in the game's configuration.
std::uint32_t GetMemberDword64(const DirkPlayer* self) { return self->race; }

// Purpose: Reads a byte setting of an object (the same code serves several classes), e.g. a flag in
// the game's configuration that the mines and soldiers check together with the campaign mission.
// The original only loads AL; every caller uses only AL (test al, al, or a byte argument), so the
// upper bytes are zero here.
std::uint8_t GameConfig::GetByte189() const { return unk189; }

// Purpose: Reads a dword field of an object (the same code serves several classes): a player
// setup's +0x10 value for the savegame, the error code of a map file's stream.
std::uint32_t GetMemberDword10(const DirkPlayer* self) { return self->value10; }

// Purpose: Reads a dword field of an object (several classes), e.g. a player setup's party.
std::uint32_t GetMemberDword14(const DirkPlayer* self) { return self->party; }

// Purpose: Reads a dword field of an object (several classes), e.g. a player setup's type (human,
// computer).
std::uint32_t GetMemberDword5C(const DirkPlayer* self) { return self->type; }

// Purpose: Reads a dword field of an object (several classes), e.g. the screen layout setting of
// the game's configuration.
std::uint32_t GetMemberDword70(const DirkPlayer* self) { return self->party70; }

// Purpose: Reads a byte field of an object (several classes), e.g. a player setup's race byte.
// The original only loads AL; every caller uses only AL, so the upper bytes are zero here.
std::uint8_t GetMemberByte68(const DirkPlayer* self) { return self->race_byte; }

// Purpose: Gives three values of a player setup that the savegame and the setup dialogs store
// (probably start-position data from the map).
std::uint32_t DirkPlayer::SavedValues(std::uint32_t* a, std::uint32_t* b, std::uint32_t* c) {
    *a = saved_values[0];
    *b = saved_values[1];
    *c = saved_values[2];
    return saved_values[2];
}

// All 0x618250:
// Purpose: A window's handle (CWindowBase +4).
s3re::WindowHandle framework::CWindowBase::GetHandle() const { return window; }

// Purpose: The Windows handle of a handle object (a file, an event, a thread).
s3re::game::framework::Win32Handle framework::CWin32Handle::GetHandle() const { return handle; }

// Purpose: The open registry key (null: none).
s3re::RegistryKeyHandle framework::CRegistryKey::GetHandle() const { return key; }

// Purpose: The WinINet handle of an internet handle object.
void* framework::CInternetHandle::GetHandle() const { return handle; }

// Purpose: The bytes of a memory block (the lobby's buffers).
std::uint8_t* framework::CMemoryBlock::GetData() const { return data; }

// Purpose: The second id of a player setup ("SLOT: Ids").
std::uint32_t DirkPlayer::NetPlayerId() const { return id04; }

// The other getters under the types of their other callers:
// Purpose: How much the game's configuration wants to be told (0x4fec10).
std::uint32_t GameConfig_NotificationLevel(const GameConfig* self) { return self->notification_level; }

// Purpose: The bytes an FTP session has received.
std::uint32_t CFTPSession_BytesReceived(const framework::CFTPSession* self) { return self->bytesReceived; }

// Purpose: The number kept with a network request (when it was sent).
std::uint32_t CRequestType_GetValue(const net::CRequestType* self) { return self->value; }

// Purpose: The screen layout of the game's configuration.
std::uint32_t GameConfig::GetScreenLayout() const { return screen_layout; }

// Purpose: The last step in the header of a recorded game's event file.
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
