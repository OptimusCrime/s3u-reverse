// Small helpers from several files that don't fit elsewhere yet.
//
// GameSettings::GameGuid (0x00437400): (out) thiscall, ret 4: copies the four
//   dwords at this+0xb0 to out; EAX = out. Unnamed file between
//   Dirk\GameParams.cpp and Dirk\LobbyDialogs.cpp; called by CNetSession and
//   the savegame code: the game's GUID (NewGame stores it; SaveGameToSlot
//   turns it into text with UuidToStringA). Was GameParams_CopyRectB0.
// Watcom_CopyByte (0x004584f0): (dst, src) cdecl: *dst = *src (one byte);
//   EAX = src. Called by the Watcom vectors' destructors (probably the
//   copy of an empty allocator or a one-byte element).
// Lobby_EqualField4 (0x00606ac0): (other) thiscall, ret 4: AL = (this+4 ==
//   other+4); the upper 24 bits of EAX are those of this+4's dword (left
//   over from the load). Dirk\protocol.cpp; probably operator== of a small
//   id class.

#include "game/framework/framework_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "game/call.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x00437400, GameSettings::GameGuid);

// Purpose: Returns a copy of four values stored at +0xb0 of a settings-like
// object (probably a rectangle), used by the network session and savegames.
void* GameSettings::GameGuid(std::uint32_t* out) {
    // Called on g_gameSettings (0x7a7a18).
    const GameSettings* const settings = this;
    for (std::size_t k = 0; k < 4; ++k) {
        out[k] = settings->game_guid[k];
    }
    return out;
}

}  // namespace s3re::game
