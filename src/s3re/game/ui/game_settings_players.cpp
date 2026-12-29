// The player setups of the game settings (g_gameSettings, Dirk\GameParams.cpp):
// element access of the player-setup vector and saving the setup into a
// savegame. Layouts in game_settings_layout.h, chunks in
// fileformats/savegame_chunks.h; tests in game_settings_players_tests.cpp.
//
// GameSettings::PlayerSetup (0x004351e0): (index) ret 4 -> DirkPlayer*,
//   thiscall. Holds the settings' lock (Win32::CLock on +0, the game's
//   CLock functions are called) around the vector access below. Callers:
//   CGameData::LoadMap (the colours), CLogicThread::OnStart, the game
//   launch dialog and the lobby.
// GameSettings::PlayerSetupById (0x00435390): (id) ret 4 -> DirkPlayer*,
//   thiscall, under the lock: a temporary setup with that network id
//   (DirkPlayer(id) 0x49e9f0) is looked for in the vector (its virtual
//   find, slot 3, occurrence 1; not called on an empty vector); the index
//   found, or -1, goes through the same inlined operator[] as PlayerSetup's
//   (so an unknown id gives the first setup). The temporary is destroyed
//   (0x49ec80) before the access. 20 callers (the drawer's peer messages,
//   the lobby and network code, the menus). Was GameSetup_sub_435390.
// GameSettings::HasPlayerId (0x00435590): (id) ret 4 -> AL, thiscall, under
//   the lock: whether the vector's find (slot 3, occurrence 0) finds a
//   temporary setup with that network id (not called on an empty vector).
//   Callers: CNetSession::vf04 and the network code. Was
//   GameSetup_sub_435590.
// GameSettings::SaveSetup (0x00433490): (CMapFile* file, tick, seed) ret 0xc,
//   thiscall; called by CLogicThread::SaveGame only. No lock. A local
//   DirkPlayer (constructor 0x49e8f0) gets each element of the vector in
//   turn (operator= 0x49edf0) and the saved values are read from it (the
//   getters 0x49f4d0, 0x49f590, 0x49f350, 0x49f510, 0x49f580, 0x49fed0,
//   inlined here); the local is destroyed at the end (0x49ec80). It writes
//   the chunks 0x14 (the players), 0x1a, 0x1b and 0x1e (WriteChunk
//   0x4a6540, sub index 0) and logs "CFG: Saving local player id %i"
//   between 0x14 and 0x1a.
//
// The vector access (inlined in both, the Watcom library's operator[]):
// an index in 0..length-1 (signed) is used as it is; on a non-empty
// vector an index below 0 becomes 0 and one above becomes length-1. On an
// empty vector element 0 is made: if the capacity is 0, a block of one
// element is allocated (operator new 0xcc), the first min(filled, 1)
// elements (signed) are copy-constructed into it (0x49eaf0), all `filled`
// old elements destroyed (0x49ec80), the old block freed, filled =
// min(filled, 1), capacity 1; if operator new fails, element 0 of the old
// block is returned. Then (also with a capacity) vtable slot 1 is called
// with 0 and the length set to 1. The library's error hooks the original
// calls on the way are the empty function 0x59f200 (not called here).
//
// Dirk::CPlayer::CPlayer (0x0049e8f0): () thiscall, EAX = this:
//   +0x00, +0x04, +0x08 = 0; +0x10, +0x14 = -1; empty strings at +0x18 and
//   +0xbc and an empty 16-bit string at +0x28; the vector at +0x38
//   (WCBareVectorBase<unsigned short>(10) 0x462df0, then length +0x4c = 0,
//   +0x50 = 5, vtable WCValOrderedVector<unsigned short>); bytes +0x54,
//   +0x60, +0x68 = 0; +0x58, +0x5c, +0x74, +0x78, +0xa4, +0xb8 = 0; +0x64 =
//   0xff (random race); +0x6c, +0x70, +0xa8..+0xb4 = -1. Not written:
//   +0x0c..+0x0f and +0x7c..+0xa3.
// Dirk::CPlayer::CPlayer_id (0x0049e9f0; was named as a
//   WCValOrderedVector<unsigned short> constructor): (id) ret 4, EAX =
//   this: the same with +0x10 = id, and the three allocator bytes the low
//   byte of id (the compiler let the empty allocator objects share the
//   argument's stack slot; docs/reimplementation_notes.md, case a).
//
// Dirk::CPlayer::CPlayer(const DirkPlayer& from)
//   (0x0049eaf0) ret 4, EAX = this: the plain fields (below), the strings
//   +0x18 and +0xbc, the
//   16-bit string +0x28 (allocator byte = from's; std::wstring::assign(x, 0,
//   npos) 0x428400), and a new empty vector at +0x38 as in the
//   constructor (not copied).
// Dirk::CPlayer::operator=(const DirkPlayer& from) (0x0049edf0)
//   ret 4, EAX = this: nothing if from == this; else the same plain fields
//   and the three strings (inlined assign(x): a full copy shares the buffer
//   below count 0xfe; the 16-bit one first, then +0x18, then +0xbc); the
//   vector and the allocator bytes stay.
//   Plain fields of both: +0x00..+0x0c, byte +0x0c, +0x10..+0x17, byte
//   +0x54, +0x58..+0x60, byte +0x60, +0x64..+0x67, byte +0x68,
//   +0x6c..+0xbb. Not copied: +0x0d..+0x0f, +0x55..+0x57, +0x61..+0x63,
//   +0x69..+0x6b (padding of byte fields).
// Dirk::CPlayer::Set (0x0049f120): (type, byte60, party, race, raceByte,
//   a, b, c, colour) ret 0x24: +0x60 = byte60 (low byte), +0x5c = type,
//   +0x14 = party, +0x70 = party if it was -1, +0x64 = race, +0x6c = race if
//   it was -1, +0x68 = raceByte (low byte), +0xa8/+0xac/+0xb0 = a/b/c, +0xb4
//   = colour. EAX = colour. The installed hook is S3RE_FUNCTION: it first
//   applies the --race override of the --random-map tooling
//   (tooling/random_map_start.cpp), then runs ours (the original in
//   original mode).
//
// Known differences:

//  - SaveSetup writes 0 into the bytes of its chunks the original leaves
//    as stack leftovers (chunk 0x14 byte +0xb of each record and the
//    records past the count, chunk 0x1a +0x22..+0x23).
//  - With more than 20 player setups the original writes records past its
//    20-record stack buffer (over its own frame); ours copies every element
//    into the local as well but saves only the first 20. The game has at
//    most 20 players.
//  - An exception thrown by a copy constructor during the growth (only out
//    of memory) is not unwound like the original's frame does (it frees the
//    new block).

#include "game/call.h"
#include "msvc6/string.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/critical_section.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"
#include "tooling/random_map_start.h"
#include "watcom/vector_lifetime.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
// msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
struct UShortVectorBase;
// watcom/ushort_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// fileformats/map_file_io.cpp
// framework/framework_helpers.cpp
// ui/game_settings_players.cpp

using fileformats::CMapFile;
using fileformats::SaveChunk;

namespace {

// One record of chunk 0x14 from the local copy of a player setup
// (0x433673..0x4336c8).
void FillSavedPlayer(fileformats::SavedPlayerSetup& record, const DirkPlayer& setup, std::uint32_t index) {
    record.zero = 0;
    record.value10 = static_cast<std::uint8_t>(setup.value10);
    record.index = static_cast<std::uint8_t>(index);
    record.party = static_cast<std::uint8_t>(setup.party);
    record.type = static_cast<std::uint8_t>(setup.type);
    record.race = static_cast<std::uint8_t>(setup.race);
    record.race_byte = setup.race_byte;
    record.zero_a = 0;
    for (std::uint32_t k = 0; k < 3; ++k) {
        record.saved_values[k] = setup.saved_values[k];
    }
}

template <typename Chunk>
void InitChunkHeader(Chunk& chunk, SaveChunk type) {
    chunk.key = static_cast<std::uint32_t>(type);  // sub index 0
    chunk.size = sizeof(Chunk);
}

void WriteChunk(CMapFile* file, SaveChunk type, const fileformats::ChunkHeader* chunk) {
    file->WriteChunk(static_cast<std::uint32_t>(type), 0, chunk);
}

}  // namespace

S3RE_METHOD(0x0049e8f0, DirkPlayer::DirkPlayer);
S3RE_METHOD(0x0049e9f0, DirkPlayer::DirkPlayer);
S3RE_METHOD(0x0049eaf0, DirkPlayer::DirkPlayer);  // the copy
S3RE_METHOD(0x0049ec80, DirkPlayer::~DirkPlayer);
S3RE_METHOD(0x0049edf0, DirkPlayer::operator=);
S3RE_METHOD(0x0049f120, DirkPlayer::Set);
S3RE_METHOD(0x004a01c0, DirkPlayer::LogSlot);

// All but the typed keys: a copy starts without any, an assignment keeps
// its own.
void DirkPlayer::CopyFields(const DirkPlayer& from) {
    net_player = from.net_player;
    id04 = from.id04;
    version = from.version;
    is_local = from.is_local;
    value10 = from.value10;
    party = from.party;
    text18 = from.text18;
    wtext28 = from.wtext28;
    flag54 = from.flag54;
    value58 = from.value58;
    type = from.type;
    byte60 = from.byte60;
    race = from.race;
    race_byte = from.race_byte;
    race6c = from.race6c;
    party70 = from.party70;
    request74 = from.request74;
    ping_count = from.ping_count;
    std::copy(std::begin(from.ping_times), std::end(from.ping_times), ping_times);
    ping_next = from.ping_next;
    std::copy(std::begin(from.saved_values), std::end(from.saved_values), saved_values);
    colour = from.colour;
    clan = from.clan;
    textBC = from.textBC;
}

DirkPlayer& DirkPlayer::operator=(const DirkPlayer& from) {
    if (this != &from) {
        CopyFields(from);
    }
    return *this;
}

// Purpose: Fills in a player setup when the game settings are built, loaded
// or received (type, team, race, start position and colour).
void DirkPlayer::Set(std::uint32_t newType, std::uint32_t newByte60, std::uint32_t newParty, std::uint32_t newRace,
                     std::uint32_t newRaceByte, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                     std::uint32_t newColour) {
    tooling::ApplyHumanRaceOverride(newType, newParty, newRace, newRaceByte);
    byte60 = static_cast<std::uint8_t>(newByte60);
    type = newType;
    party = newParty;
    if (party70 == kUnset) {
        party70 = newParty;
    }
    race = newRace;
    if (race6c == kUnset) {
        race6c = newRace;
    }
    race_byte = static_cast<std::uint8_t>(newRaceByte);
    saved_values[0] = a;
    saved_values[1] = b;
    saved_values[2] = c;
    colour = newColour;
}

// Purpose: Writes one player's setup to the debug log ("SLOT: Ids: ...")
// when the game settings are built or loaded.
std::uint32_t DirkPlayer::LogSlot() const {
    DebugLog(texts::kSlotLog, value10, id04, version, party, type, race, clan, msvc6::detail::CStr(&textBC));
    return value10;
}

S3RE_METHOD(0x004351e0, GameSettings::PlayerSetup);
S3RE_METHOD(0x00433490, GameSettings::SaveSetup);
S3RE_METHOD(0x00435590, GameSettings::HasPlayerId);
S3RE_METHOD(0x00435390, GameSettings::PlayerSetupById);

// Purpose: One player's setup by its number (outside the list the nearest).
DirkPlayer* GameSettings::PlayerSetup(std::int32_t index) {
    const GameLock locked(&this->lock);
    return &player_setups.Checked(index);
}

std::int32_t GameSettings::SetupIndexOf(std::uint32_t id) {
    for (std::uint32_t i = 0; i < player_setups.length; ++i) {
        if (player_setups[i].value10 == id) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

// Purpose: Finds the setup of the player with a network id (the first
// setup when there is none).
DirkPlayer* GameSettings::PlayerSetupById(std::uint32_t id) {
    const GameLock locked(&this->lock);
    return &player_setups.Checked(SetupIndexOf(id));
}

// Purpose: Whether a player with this network id is in the game setup.
std::uint32_t GameSettings::HasPlayerId(std::uint32_t id) {
    const GameLock locked(&this->lock);
    return SetupIndexOf(id) >= 0 ? 1 : 0;
}

// Purpose: Writes the game setup (the players, the local player, the game's
// id, the start goods and the other options) into a savegame.
void GameSettings::SaveSetup(CMapFile* file, std::uint32_t tick,
                             std::uint32_t seed) {
    // Chunk 0x14: the count, then one record per player setup.
    fileformats::SaveSetupPlayersChunk players;
    std::memset(&players, 0, sizeof(players));
    InitChunkHeader(players, SaveChunk::SetupPlayers);
    players.count = player_setups.length;
    for (std::uint32_t i = 0; i < std::min<std::uint32_t>(player_setups.length, fileformats::kSavedPlayerSetups); ++i) {
        FillSavedPlayer(players.players[i], player_setups[i], i);
    }
    WriteChunk(file, SaveChunk::SetupPlayers, &players);
    DebugLog(texts::kSavingLocalPlayerId, local_player_id);

    fileformats::SaveSetup1AChunk setup1A;
    std::memset(&setup1A, 0, sizeof(setup1A));
    InitChunkHeader(setup1A, SaveChunk::Setup1A);
    setup1A.local_player_id = local_player_id;
    for (std::uint32_t k = 0; k < 4; ++k) {
        setup1A.game_guid[k] = game_guid[k];
    }
    setup1A.tick = tick;
    setup1A.seed = static_cast<std::uint16_t>(seed);
    WriteChunk(file, SaveChunk::Setup1A, &setup1A);

    fileformats::SaveSetup1BChunk setup1B;
    InitChunkHeader(setup1B, SaveChunk::Setup1B);
    setup1B.valueC8 = valueC8;
    setup1B.start_goods = start_goods;
    WriteChunk(file, SaveChunk::Setup1B, &setup1B);

    fileformats::SaveSetup1EChunk setup1E;
    InitChunkHeader(setup1E, SaveChunk::Setup1E);
    setup1E.random_race_amazons = randomRaceAmazons;
    setup1E.goods_objective = goods_objective;
    WriteChunk(file, SaveChunk::Setup1E, &setup1E);
}

}  // namespace s3re::game
