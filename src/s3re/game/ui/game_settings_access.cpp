// Small accessors of the game settings (g_gameSettings 0x7a7a18,
// game_settings_layout.h; Dirk\GameParams.cpp). All thiscall (ECX = the
// settings object).
//
// GameSettings::GetRandomSeed (0x00437050): () -> AX = the seed word +0x88
//   (`mov ax,[ecx+88h]; ret`: the upper half of EAX is the caller's; both
//   callers, CLogicThread::OnStart, use AX only).
// GameSettings::IsSavegame (0x004373c0): () -> AL = +0x28. Was
//   GameSetup_sub_4373c0.
// GameSettings::Option2A (0x00435aa0), GameSettings::ByClan (0x00435ab0):
//   () -> AL = +0x2a / +0x2b (NewGame's arguments 2 and 3). Were
//   GameSetup_sub_435aa0 / 435ab0.
// GameSettings::RandomRaceAmazons (0x00437450), GameSettings::GoodsObjective
//   (0x00437460): () -> AL = +0xcc / +0xcd. Were GameSetup_sub_437450 /
//   437460.
// GameSettings::String18 (0x00431880): () -> the address of the std::string +0x18, read
//   under the settings' lock (Win32::CLock). Its callers are network code
//   (CNetThread::OnStart, CNetBounceThread's constructor). Was
//   GameSetup_sub_431880.
// GameSettings::LocalPlayerId (0x00434cb0): () -> +0x78 under the lock.
//   Was GameSetup_sub_434cb0.
// GameSettings::TeamCount (0x00435660): () -> the length of the team
//   vector (+0x50) under the lock. Was GameSetup_sub_435660.
// GameSettings::SetValue80 (0x00435a70): (value) ret 4: +0x80 = value under
//   the lock. EAX is the lock's leftover (the only caller,
//   CConsoleThread::vf04, ignores it). Was GameSetup_sub_435a70.
// GameSettings::RequestSlotInfos (0x00437060): () sets +0x8c to 1 and logs
//   "NET: SendSlotInfos requested" (DebugLog, cdecl). Callers:
//   GameSetup_sub_4342a0 and ResolveTeamRequests (EAX unused). Was
//   GameSetup_sub_437060.
// GameSettings::RandomMapParams (0x00436f80): (size*, field0c*, symmetry*,
//   seed*, settingsSeed*) ret 0x14: with chunk 5 in the settings' map file
//   (+0x84; CMapFile::GetChunk(5, 0)) the first four receive its dwords +8,
//   +0xc, +0x10, +0x14 and the chunk is released (ReleaseChunk(5, 0)); in
//   either case *settingsSeed = the dword +0x88 (the seed word and the two
//   bytes after it). EAX: GetChunk's result's leftovers (the only caller,
//   CNetSession::OnCreatePlayer 0x470490, ignores it). Was GameSetup_sub_436f80.
// GameSettings::DeleteMapFile (0x004373d0): () deletes the map file +0x84
//   through its virtual slot 0 (the scalar deleting destructor, flags 1)
//   when there is one, then clears the pointer. Called by
//   CLogicThread::OnStart once the world is built. Was Logic_sub_4373d0.
// GameSettings::ValueC8 (0x00436f70): () -> the dword +0xc8 (read by
//   CNetThread::OnStart and CNetSession::OnCreatePlayer 0x470490). Was GameSetup_sub_436f70.
// GameSettings::FirstSetupHasParty (0x00431900): () -> AL, under the lock:
//   0 without player setups, else whether the first setup's party (getter
//   0x49f590) is not -1. The vector's operator[](0) is inlined; with a
//   length it takes element 0 (or element length-1 for a length above
//   0x7fffffff, where length-1 is negative); its growth for an empty
//   vector is dead after the length check. 14 callers (the campaign and
//   game setup dialogs, NewGame's callers, CNetSession). Was
//   GameSetup_sub_431900.

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/folded_getters.cpp

// Purpose: The random seed of the game being started (CLogicThread::OnStart
// seeds the simulation's random generator with it).
std::uint16_t __fastcall GameSettings_GetRandomSeed(const GameSettings* self, void*) {
    return self->seed;
}

// Purpose: Whether the game being set up is a savegame being loaded.
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void*) {
    return self->is_savegame;
}

// Purpose: The second option of the new game (NewGame's argument 2).
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*) {
    return self->option2a;
}

// Purpose: Whether the local player's team is chosen by clan.
std::uint8_t __fastcall GameSettings_ByClan(const GameSettings* self, void*) {
    return self->by_clan;
}

// Purpose: Whether random races of this game include the Amazons.
std::uint8_t __fastcall GameSettings_RandomRaceAmazons(const GameSettings* self, void*) {
    return self->randomRaceAmazons;
}

// Purpose: Whether the goods objective of the "new game objectives" is on.
std::uint8_t __fastcall GameSettings_GoodsObjective(const GameSettings* self, void*) {
    return self->goods_objective;
}

// Purpose: Hands the network threads a text of the settings (probably the
// session or player name).
msvc6::String* __fastcall GameSettings_String18(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    return &self->string18;
}

// Purpose: The id of the local player (saved with the setup).
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    return self->local_player_id;
}

// Purpose: How many teams the game being set up has.
std::uint32_t __fastcall GameSettings_TeamCount(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    return self->teams->length;
}

// Purpose: Stores a value the console thread hands over at startup
// (meaning unknown).
void __fastcall GameSettings_SetValue80(GameSettings* self, void*, net::NetSession* value) {
    GameLock lock(&self->lock);
    self->value80 = value;
}

// Purpose: Asks the network code to send the slot infos (player slots) again.
void __fastcall GameSettings_RequestSlotInfos(GameSettings* self, void*) {
    self->slot_infos_requested = 1;
    GameDebugLog(texts::kNetSendSlotInfosRequested);
}

std::uint8_t __fastcall Menu_FtpByte8C(menus::CFTPThread* self, void*);  // game/net/net_small.cpp

// CFTPThread's done getter (0x4653c0) under the settings' type (S3RE_FOLDED,
// game/call.h; the method GameSettings::AreSlotInfosRequested):
// Purpose: Whether the slot infos were asked for again (+0x8c).
std::uint8_t __fastcall GameSettings_AreSlotInfosRequested(const GameSettings* self, void*) {
    return self->slot_infos_requested;
}
S3RE_FOLDED(0x004653c0, Menu_FtpByte8C, GameSettings_AreSlotInfosRequested);

// Random-map chunk 5 (the same layout as in game_settings.cpp).
constexpr std::uint32_t kRandomMapChunkType = 5;

// Purpose: Gives the network session the random map's parameters (size,
// symmetry, seed) and the game's seed.
void __fastcall GameSettings_RandomMapParams(const GameSettings* self, void*, std::uint32_t* mapSize,
                                             std::uint32_t* field0c, std::uint32_t* symmetry,
                                             std::uint32_t* mapSeed, std::uint32_t* settingsSeed) {
    const auto* chunk = static_cast<const fileformats::RandomMapChunk*>(
        self->map_file->GetChunk(kRandomMapChunkType, 0));
    if (chunk != nullptr) {
        *mapSize = chunk->map_size;
        *field0c = chunk->field0c;
        *symmetry = chunk->symmetry;
        *mapSeed = chunk->seed;
        self->map_file->ReleaseChunk(kRandomMapChunkType, 0);
    }
    // 0x436fcd: the seed is read as a dword (the word +0x88 and the two
    // bytes after it).
    std::uint32_t seed;
    std::memcpy(&seed, &self->seed, sizeof(seed));
    *settingsSeed = seed;
}

// Purpose: Frees the map or savegame file once the world has been built from it.
void __fastcall GameSettings_DeleteMapFile(GameSettings* self, void*) {
    delete self->map_file;  // slot 0, the deleting destructor, with flags 1
    self->map_file = nullptr;
}

// Purpose: A value of the settings the network code reads (unknown).
std::uint32_t __fastcall GameSettings_ValueC8(GameSettings* self, void*) {
    return self->valueC8;
}

// Purpose: Whether the first player of the setup has been given a party
// (probably: whether the setup has been filled in).
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*) {
    using PartyFn = std::uint32_t(__fastcall*)(const DirkPlayer* self, void* edx);
    constexpr std::uint32_t kNoParty = 0xffffffffu;
    GameLock lock(&self->lock);
    const std::uint32_t length = self->player_setups->length;
    if (length == 0) {
        return 0;
    }
    const auto last = static_cast<std::int32_t>(length - 1);
    const std::int32_t index = last >= 0 ? 0 : last;
    const DirkPlayer* setup = &(*self->player_setups)[index];
    // DirkPlayer's party getter (0x0049f590).
    return setup->Party() != kNoParty ? 1 : 0;
}

using SeedGetterFn = decltype(&GameSettings_GetRandomSeed);
S3RE_HOOK(0x00437050, GameSettings_GetRandomSeed, SeedGetterFn, Original_GameSettings_GetRandomSeed,
          GameSettings_GetRandomSeed);
S3RE_HOOK(0x004373c0, GameSettings_IsSavegame, decltype(&GameSettings_IsSavegame), Original_GameSettings_IsSavegame,
          GameSettings_IsSavegame);
S3RE_HOOK(0x00435aa0, GameSettings_Option2A, decltype(&GameSettings_Option2A), Original_GameSettings_Option2A, GameSettings_Option2A);
S3RE_HOOK(0x00435ab0, GameSettings_ByClan, decltype(&GameSettings_ByClan), Original_GameSettings_ByClan, GameSettings_ByClan);
S3RE_HOOK(0x00437450, GameSettings_RandomRaceAmazons, decltype(&GameSettings_RandomRaceAmazons), Original_GameSettings_RandomRaceAmazons,
          GameSettings_RandomRaceAmazons);
S3RE_HOOK(0x00437460, GameSettings_GoodsObjective, decltype(&GameSettings_GoodsObjective), Original_GameSettings_GoodsObjective,
          GameSettings_GoodsObjective);
using AddressGetterFn = decltype(&GameSettings_String18);
S3RE_HOOK(0x00431880, GameSettings_String18, AddressGetterFn, Original_GameSettings_String18, GameSettings_String18);
S3RE_HOOK(0x00434cb0, GameSettings_LocalPlayerId, decltype(&GameSettings_LocalPlayerId), Original_GameSettings_LocalPlayerId,
          GameSettings_LocalPlayerId);
S3RE_HOOK(0x00435660, GameSettings_TeamCount, decltype(&GameSettings_TeamCount), Original_GameSettings_TeamCount,
          GameSettings_TeamCount);
using SetterFn = decltype(&GameSettings_SetValue80);
S3RE_HOOK(0x00435a70, GameSettings_SetValue80, SetterFn, Original_GameSettings_SetValue80, GameSettings_SetValue80);
S3RE_HOOK(0x00437060, GameSettings_RequestSlotInfos, decltype(&GameSettings_RequestSlotInfos), Original_GameSettings_RequestSlotInfos,
          GameSettings_RequestSlotInfos);
using RandomMapParamsFn = decltype(&GameSettings_RandomMapParams);
S3RE_HOOK(0x00436f80, GameSettings_RandomMapParams, RandomMapParamsFn, Original_GameSettings_RandomMapParams,
          GameSettings_RandomMapParams);
S3RE_HOOK(0x00436f70, GameSettings_ValueC8, decltype(&GameSettings_ValueC8), Original_GameSettings_ValueC8, GameSettings_ValueC8);
S3RE_HOOK(0x00431900, GameSettings_FirstSetupHasParty, decltype(&GameSettings_FirstSetupHasParty), Original_GameSettings_FirstSetupHasParty,
          GameSettings_FirstSetupHasParty);
S3RE_HOOK(0x004373d0, GameSettings_DeleteMapFile, decltype(&GameSettings_DeleteMapFile), Original_GameSettings_DeleteMapFile,
          GameSettings_DeleteMapFile);

}  // namespace s3re::game
