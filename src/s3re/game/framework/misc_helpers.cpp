// Small helpers from several files that don't fit elsewhere yet.
//
// GameSettings_GameGuid (0x00437400): (out) thiscall, ret 4: copies the four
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
// png_free (0x005aa0a0; was Picture_FreeIfBoth until session 50): libpng
//   1.0.2's png_free(png_ptr, ptr), cdecl: if png_ptr and ptr are not null,
//   the C runtime's free(ptr) (0x621b7e); EAX = 0 when either is null, else
//   whatever free left in EAX (callers pass it on, so ours returns the same
//   register). Third-party code (re/picture_code.md).

#include "game/framework/framework_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "game/call.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl HostCrt_Free(void* block);  // ../msvc6/host_crt_heap.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kCrtFree = 0x00621b7e;

}  // namespace

using CopyRectFn = void*(__fastcall*)(GameSettings* self, void* edx, std::uint32_t* out);

void* __fastcall GameSettings_GameGuid(GameSettings* self, void* edx, std::uint32_t* out);
const void* __cdecl Watcom_CopyByte(std::uint8_t* dst, const std::uint8_t* src);
std::uint32_t __fastcall Lobby_EqualField4(const s3re::game::framework::LobbyIdObject* self, void* edx, const s3re::game::framework::LobbyIdObject* other);
void __cdecl png_free(const void* a, void* b);

S3RE_HOOK(0x00437400, GameSettings_GameGuid, decltype(&GameSettings_GameGuid), Original_GameSettings_GameGuid, GameSettings_GameGuid);

// Purpose: Returns a copy of four values stored at +0xb0 of a settings-like
// object (probably a rectangle), used by the network session and savegames.
void* __fastcall GameSettings_GameGuid(GameSettings* self, void* /*edx*/, std::uint32_t* out) {
    // Called on g_gameSettings (0x7a7a18).
    const GameSettings* const settings = self;
    for (std::size_t k = 0; k < 4; ++k) {
        out[k] = settings->game_guid[k];
    }
    return out;
}

using CopyByteFn = decltype(&Watcom_CopyByte);
S3RE_HOOK(0x004584f0, Watcom_CopyByte, CopyByteFn, Original_Watcom_CopyByte, Watcom_CopyByte);

// Purpose: Copies one byte (used by the Watcom container code, probably
// for an empty allocator or a one-byte element).
const void* __cdecl Watcom_CopyByte(std::uint8_t* dst, const std::uint8_t* src) {
    *dst = *src;
    return src;
}

using EqualFn = decltype(&Lobby_EqualField4);
S3RE_HOOK(0x00606ac0, Lobby_EqualField4, EqualFn, Original_Lobby_EqualField4, Lobby_EqualField4);

// Purpose: Whether two lobby objects have the same id (the dword at +4);
// probably an operator== of the online protocol code.
std::uint32_t __fastcall Lobby_EqualField4(const s3re::game::framework::LobbyIdObject* self, void* /*edx*/, const s3re::game::framework::LobbyIdObject* other) {
    const std::uint32_t mine = self->id;
    const bool same = mine == other->id;
    return (mine & 0xffffff00u) | (same ? 1u : 0u);
}

using PngFreeFn = decltype(&png_free);
S3RE_HOOK(0x005aa0a0, png_free, PngFreeFn, Original_png_free, png_free);

// Purpose: libpng's png_free: frees a block of the PNG decoder's memory
// (used only for the online lobby's banner image; nothing happens without a
// png_ptr or a block).
void __cdecl png_free(const void* a, void* b) {
    if (a == nullptr || b == nullptr) {
        return;
    }
    S3RE_CALL(kCrtFree, msvc6::HostCrt_Free)(b);
}

}  // namespace s3re::game
