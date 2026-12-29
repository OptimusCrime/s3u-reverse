// Small getters of the game settings (g_gameSettings, game_settings_layout.h)
// that the simulation calls while a game is set up.
//
// GameSettings::NgoTimeout (0x00437470): () -> the dword +0xd0, the new
//   game objectives' time in minutes. fastcall-compatible thiscall getter.
// GameSettings::StartGoods (0x00412300): () -> the start goods setting
//   (+0x74; 0 the map's own, 1 low, 2 medium, 3 high). `mov eax,[ecx+74h];
//   ret`, hooked through its padding. Called by CGameData::PlaceTown and the
//   menus.
// Dirk::CPlayer::Colour (0x0049fec0): () -> the player's colour index
//   (+0xb4 of the 0xcc-byte player setup). `mov eax,[ecx+0B4h]; ret`.
//   Called by CGameData::LoadMap (g_playerColourIndex) and network code.
// GameSettings::MapName (0x00436a60): (std::string* result) ret 4 ->
//   result: a copy of the map name (+0x2c). The string copy constructor
//   inlined: the result's allocator byte is the low byte of the result's
//   own address (its stack slot doubles as the empty allocator argument),
//   its fields are cleared, then assign(name, 0, npos): the result shares
//   the name's buffer when that isn't frozen or nearly full (count below
//   0xfe), else gets its own copy. Called by CLogicThread::SaveGame (the
//   savegame header), the game launch dialog and the lobby status.
// GameSettings::RandomMapSize (0x00436ff0) and GameSettings::RandomMapSymmetry
//   (0x00437020): () -> the map size (+8) / the symmetry (+0x10) of the
//   random-map chunk 5 of the settings' map file (+0x84; GetChunk(5, 0),
//   then ReleaseChunk(5, 0)), 0 when the file has no such chunk (a map or a
//   savegame). Called by the game launch dialog (CGameLaunchDialog::OnIdle).
// DirkPlayer's scalar deleting destructor (0x00437fc0): (flags) ret 4:
//   the destructor 0x49ec80, then operator delete when bit 0 of flags is set;
//   EAX = this. Called by the player-setup vector code (0x433e50, 0x434ec0,
//   0x4379e0).
// All thiscall (ECX = the object).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/framework_helpers.cpp

using SettingsGetterFn = std::uint32_t(__fastcall*)(const GameSettings* self, void* edx);

// Purpose: Tells the town placement how many goods and settlers the players start with.
std::uint32_t __fastcall GameSettings_StartGoods(const GameSettings* self, void*) {
    return self->start_goods;
}

// Purpose: Tells the game start how many minutes the "new game objectives" run.
std::uint32_t __fastcall GameSettings_NgoTimeout(const GameSettings* self, void*) {
    return self->ngo_timeout;
}

// Purpose: Tells the map loading which colour a player has.
std::uint32_t __fastcall DirkPlayer_Colour(const DirkPlayer* self, void*) {
    return self->colour;
}

// Purpose: Gives the name of the map being played (written into savegames
// and shown in the game launch dialog and the lobby; probably the map name).
msvc6::String* __fastcall GameSettings_MapName(const GameSettings* self, void*, msvc6::String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::detail::Clear(result);
    // 0x436a7e: the inlined assign takes min(length, 0xffffffff) characters,
    // the whole name, as assign(x, 0, npos) does.
    msvc6::String_AssignSubstr(result, nullptr, &self->map_name, 0, msvc6::detail::Npos());
    return result;
}

// Random-map chunk 5 of the settings' map file (tooling/random_map_start.cpp
// builds it like the map dialog).
constexpr std::uint32_t kRandomMapChunk = 5;

// A field of chunk 5, or 0 without the chunk.
template <std::uint32_t fileformats::RandomMapChunk::*Field>
std::uint32_t RandomMapValue(const GameSettings* self) {
    const auto* chunk = static_cast<const fileformats::RandomMapChunk*>(
        self->map_file->GetChunk(kRandomMapChunk, 0));
    if (chunk == nullptr) {
        return 0;
    }
    const std::uint32_t value = chunk->*Field;
    self->map_file->ReleaseChunk(kRandomMapChunk, 0);
    return value;
}

// Purpose: The size of the random map being started (0 for a map file), for
// the game launch dialog.
std::uint32_t __fastcall GameSettings_RandomMapSize(const GameSettings* self, void*) {
    return RandomMapValue<&fileformats::RandomMapChunk::map_size>(self);
}

// Purpose: The symmetry of the random map being started (0 for a map file),
// for the game launch dialog.
std::uint32_t __fastcall GameSettings_RandomMapSymmetry(const GameSettings* self, void*) {
    return RandomMapValue<&fileformats::RandomMapChunk::symmetry>(self);
}

// Purpose: Destroys a player setup and frees it when asked (the deleting
// destructor the vector code calls).
DirkPlayer* __fastcall DirkPlayer_ScalarDeletingDestructor(DirkPlayer* self, void*,
                                                                     std::uint32_t flags) {
    self->Destruct();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x00436ff0, GameSettings_RandomMapSize, decltype(&GameSettings_RandomMapSize), Original_GameSettings_RandomMapSize,
          GameSettings_RandomMapSize);
S3RE_HOOK(0x00437020, GameSettings_RandomMapSymmetry, decltype(&GameSettings_RandomMapSymmetry), Original_GameSettings_RandomMapSymmetry,
          GameSettings_RandomMapSymmetry);
using SetupDeletingDestructorFn = decltype(&DirkPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x00437fc0, DirkPlayer_ScalarDeletingDestructor, SetupDeletingDestructorFn,
          Original_DirkPlayer_ScalarDeletingDestructor, DirkPlayer_ScalarDeletingDestructor);
S3RE_HOOK(0x00412300, GameSettings_StartGoods, decltype(&GameSettings_StartGoods), Original_GameSettings_StartGoods,
          GameSettings_StartGoods);
S3RE_HOOK(0x00437470, GameSettings_NgoTimeout, decltype(&GameSettings_NgoTimeout), Original_GameSettings_NgoTimeout,
          GameSettings_NgoTimeout);
using PlayerSetupGetterFn = decltype(&DirkPlayer_Colour);
S3RE_HOOK(0x0049fec0, DirkPlayer_Colour, PlayerSetupGetterFn, Original_DirkPlayer_Colour,
          DirkPlayer_Colour);
using MapNameFn = decltype(&GameSettings_MapName);
S3RE_HOOK(0x00436a60, GameSettings_MapName, MapNameFn, Original_GameSettings_MapName, GameSettings_MapName);

}  // namespace s3re::game
