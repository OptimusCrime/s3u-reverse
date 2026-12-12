// Setting up a new game in the game settings (Dirk\GameParams.cpp):
// GameSettings::NewGame, which the free-game dialog's result 0x488300, the
// -map start (Menus::CDrawThread::Update 0x493880) and two lobby places call
// on g_gameSettings (0x7a7a18) before the game threads start. Layout in
// game_settings_layout.h, the arguments in re/game_setup.md.
//
// GameSettings::NewGame (0x00431ab0): (multiplayer, option2a, byClan,
//   playersPerParty, computersPerParty, mapFile, mapName, setupIndex,
//   startGoods, valueC8, randomRaceAmazons, goodsObjective, ngoTimeout) ret
//   0x34, thiscall, void. Under the settings' lock (Win32::CLock):
//   1. A local WCValSortedVector<int> of the start positions taken
//      (WCValVector_int(10, 5) 0x4376b0, then the vtable 0x655a0c), the
//      number of start positions 20; DebugLog "GAMEPARAM: GameSetup".
//   2. +0x7c = 1, +0x84 = mapFile, +0x29 = multiplayer (low byte), the map
//      name +0x2c = *mapName (assign 0x401d60 with npos), +0x2a/+0x2b =
//      option2a/byClan (low bytes), +0x74 = startGoods, +0xc8 = valueC8,
//      the dword +0x88 = rand(), the GUID +0xb0 (CreateGameGuid, line 171),
//      +0xcc/+0xcd = the low bytes of randomRaceAmazons/goodsObjective,
//      +0xd0 = ngoTimeout.
//   3. total = the sum of playersPerParty's entries (index check 0x428ee0
//      per entry). Chunk 1 of the map file (GetChunk(1, 0)): the number of
//      start positions = +0xc, and +0x10 the start goods if +0x74 is 0;
//      released. Chunk 2 (the start positions, 0x2d bytes each: +8 race,
//      +0xc, +0x10) and, unless setupIndex is -1, chunk 3 entry setupIndex
//      (2 bytes per player slot at +0x29: party, type) are kept.
//   4. For each party p (0..playersPerParty.length-1, re-read per round): a
//      local Dirk::CTeam(p) (0x4a02d0); the slot search starts at 0. While
//      the player index i is below playersPerParty[p] (0x428ee0, re-read
//      per round), a local DirkPlayer (0x49e8f0):
//      - the type: -1 if multiplayer and chunk 3 is there; otherwise 2
//        (computer) when i >= players[p] - computers[p] (both through the
//        inlined operator[] of the int vectors, the growth through
//        0x437fe0), else 0 (human);
//      - without chunk 2: race 0xff, the three values -1, colour = the
//        number of player setups (+0x6c);
//      - with chunk 3: the next slot from the search position (below
//        total) whose party byte is p (or total when none), the type from
//        its type byte when it is still -1 (2 for 2, else 0); race and the
//        values from chunk 2's entry of that slot, colour = the slot; the
//        search goes on after it;
//      - otherwise a random start position: rand() % the number of start
//        positions until the local vector doesn't hold it (its virtual
//        find, slot 3, mode 0), inserted sorted (find mode 3, insertAt
//        0x428d10); race and the values from its chunk 2 entry, colour = the
//        position;
//      - Dirk::CPlayer::Set(type, 0, p, race, race != 0xff, the slot or
//        position or -1, value +0xc, value +0x10, colour), appended to the
//        player setups (insertAt 0x4379e0 at +0x6c), the team gets the new
//        setup's index (AddPlayerId 0x4a06d0), ~DirkPlayer.
//      Then the team is inserted into the sorted team vector +0x3c (the
//      inlined insert: the position from its virtual find, slot 3 mode 3,
//      for a non-empty vector, clamped to 0..length; a full vector grows
//      through resize 0x437d00 by its step +0x18, none with step 0 or a
//      failed resize, the length clamped to the new capacity; copy
//      constructor 0x4a03a0 at the end, or the last element copied one up,
//      the rest moved up with operator= 0x4a05c0 and the team assigned;
//      length and filled grow by one) and ~CTeam.
//   5. Chunks 2 and 3 released (ReleaseChunk(2, 0) and (3, 0): sub-index
//      0, not setupIndex); in single player SetupLocalPlayer(0, 0)
//      0x433e50; the local vector's block freed.
//
// Status: in-process test GameSettings_NewGame_* (game_settings_new_game_tests
// in this file) and the emulator spec GameSettings_NewGame.
//
// Known differences:
//  - The local strings' allocator bytes (the GUID failure path) are
//    uninitialized stack bytes in the original, 0 here (as LoadSaveGame).
//  - Set's fifth argument (race != 0xff) is pushed with whatever EDX held
//    in its upper bytes; ours passes 0 or 1 (Set reads the low byte only).
//  - No exception frames: a throw from a callee (out of memory, the GUID
//    failure) doesn't run the locals' destructors (on the way to a fatal
//    error only).

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_new_game.h"
#include "game/ui/game_settings_vectors.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_random.cpp
std::uint32_t __cdecl Crt_rand();
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
std::uint32_t __fastcall PtrVector_ResizeClampLength(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
// ui/game_settings_local_player.cpp
std::uint32_t __fastcall GameSettings_SetupLocalPlayer(GameSettings* self, void*, std::uint32_t netPlayer,
                                                       std::uint32_t clan);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);
std::uint32_t __fastcall DirkPlayer_SetHook(DirkPlayer* self, void* edx, std::uint32_t type, std::uint32_t byte60,
                                            std::uint32_t party, std::uint32_t race, std::uint32_t raceByte,
                                            std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t colour);
// ui/game_settings_vectors.cpp
CTeam* __fastcall CTeam_Assign(CTeam* self, void*, const CTeam* from);
CTeam* __fastcall CTeam_CopyConstruct(CTeam* self, void*, const CTeam* from);
std::uint32_t __fastcall CTeam_AddPlayerId(CTeam* self, void*, std::int32_t id);
std::uint32_t __fastcall PlayerVector_InsertAt(watcom::VectorBase* self, void*, std::int32_t index, const void* value);
std::uint32_t __fastcall TeamVector_Resize(watcom::VectorBase* self, void*, std::uint32_t n);
// ui/game_teams.cpp
CTeam* __fastcall CTeam_ConstructId(CTeam* self, void*, std::int32_t id);
std::uint32_t __fastcall CTeam_Destroy(CTeam* self, void*);

namespace {

using fileformats::CMapFile;
using watcom::VectorBase;

constexpr std::uint32_t kGuidErrorLine = 171;  // 0xab
constexpr std::uint32_t kDefaultStartPositions = 20;
constexpr std::uint32_t kTakenInitialCapacity = 10;
constexpr std::uint32_t kTakenGrow = 5;
constexpr std::int32_t kNoSetup = -1;
constexpr std::uint32_t kUnset = 0xffffffff;
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kHuman = 0;
constexpr std::uint32_t kComputer = 2;
constexpr std::uint32_t kFindExact = 0;           // the sorted vector's find (slot 3): is the value there
constexpr std::uint32_t kFindInsertPosition = 3;  // where to insert it

// The map file's chunks NewGame reads.
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkStartPositions = 2;
constexpr std::uint32_t kChunkSetups = 3;
// chunk 1
constexpr std::uint32_t kMapInfoStartPositions = 0x0c;
constexpr std::uint32_t kMapInfoStartGoods = 0x10;
// chunk 2: one entry per start position
constexpr std::uint32_t kStartPositionBytes = 0x2d;
constexpr std::uint32_t kStartPositionRace = 0x08;
constexpr std::uint32_t kStartPositionValueC = 0x0c;
constexpr std::uint32_t kStartPositionValue10 = 0x10;
// chunk 3: two bytes per player slot
constexpr std::uint32_t kSetupSlots = 0x29;
constexpr std::uint32_t kSetupSlotBytes = 2;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow) (verified)
constexpr std::uintptr_t kIntIndexCheck = 0x00428ee0;       // watcom::PtrVector::IndexCheck (verified)
constexpr std::uintptr_t kIntResizeClamp = 0x00437fe0;      // watcom::PtrVector::resize_437fe0 (verified)
constexpr std::uintptr_t kIntInsertAt = 0x00428d10;         // watcom::PtrVector::insertAt (verified)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(x, pos, n) (verified)
constexpr std::uintptr_t kCrtRand = 0x0061f802;             // the C runtime's rand()
constexpr std::uintptr_t kGetChunk = 0x004a60f0;            // Dirk::CMapFile::GetChunk (verified)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;        // Dirk::CMapFile::ReleaseChunk (verified)
constexpr std::uintptr_t kTeamConstructId = 0x004a02d0;     // Dirk::CTeam(id) (verified)
constexpr std::uintptr_t kTeamCopyConstruct = 0x004a03a0;   // Dirk::CTeam(const&) (verified)
constexpr std::uintptr_t kTeamAssign = 0x004a05c0;          // Dirk::CTeam::operator= (verified)
constexpr std::uintptr_t kTeamDestroy = 0x004a04d0;         // ~Dirk::CTeam (verified)
constexpr std::uintptr_t kTeamResize = 0x00437d00;          // WCValSortedVector<CTeam>::resize (verified)
constexpr std::uintptr_t kAddPlayerId = 0x004a06d0;         // Dirk::CTeam::AddPlayerId (verified)
constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;      // DirkPlayer() (verified)
constexpr std::uintptr_t kSetupDestroy = 0x0049ec80;        // ~DirkPlayer (verified)
constexpr std::uintptr_t kSetupSet = 0x0049f120;            // Dirk::CPlayer::Set (ours, through its hook)
constexpr std::uintptr_t kPlayerInsertAt = 0x004379e0;      // WCValOrderedVector<CPlayer>::insertAt (verified)
constexpr std::uintptr_t kSetupLocalPlayer = 0x00433e50;    // GameSettings::SetupLocalPlayer (verified)

template <typename R = std::uint32_t, typename F, typename... Args>
R CallThis(F address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename T>
std::uint32_t AddressOf(const T* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t ReadDword(const std::uint8_t* at) {
    std::uint32_t value;
    std::memcpy(&value, at, sizeof(value));
    return value;
}

std::int32_t CrtRand() { return S3RE_CALL(kCrtRand, msvc6::Crt_rand)(); }

const std::uint8_t* GetChunk(CMapFile* file, std::uint32_t type, std::uint32_t subIndex) {
    return CallThis<const std::uint8_t*>(S3RE_CALL(kGetChunk, CMapFile_GetChunk), file, type, subIndex);
}

std::int32_t VectorEntry(VectorBase* vector, std::int32_t index) {
    return static_cast<std::int32_t>(ReadDword(reinterpret_cast<const std::uint8_t*>(
        static_cast<std::uintptr_t>(vector->data + static_cast<std::uint32_t>(index) * 4))));
}

// players[index] through the out-of-line index check.
std::int32_t CheckedEntry(VectorBase* vector, std::int32_t index) {
    return VectorEntry(vector,
                       CallThis<std::int32_t>(S3RE_CALL(kIntIndexCheck, watcom::PtrVector_Index), vector, index));
}

std::uint32_t GrowIntVectorToOne(VectorBase* vector) {
    return CallThis(S3RE_CALL(kIntResizeClamp, watcom::PtrVector_ResizeClampLength), vector, 1);
}

// The sorted vectors' virtual find (slot 3): (const T* value, mode, int*
// index) -> whether the value is there; `index` gets the position.
std::uint32_t VirtualFind(VectorBase* vector, const void* value, std::uint32_t mode, std::int32_t* index) {
    using FindFn = std::uint32_t(__fastcall*)(VectorBase*, void*, const void*, std::uint32_t, std::int32_t*);
    return reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(vector->vtable))[3](vector, nullptr, value,
                                                                                           mode, index);
}

// The start-position values a player setup gets.
struct StartValues {
    std::uint32_t race;
    std::uint32_t slot;  // Set's sixth argument: the chunk-3 slot, the start position or -1
    std::uint32_t valueC;
    std::uint32_t value10;
    std::uint32_t colour;
};

StartValues FromStartPosition(const std::uint8_t* positions, std::uint32_t index, std::uint32_t colour) {
    const std::uint8_t* entry = positions + index * kStartPositionBytes;
    return {ReadDword(entry + kStartPositionRace), index, ReadDword(entry + kStartPositionValueC),
            ReadDword(entry + kStartPositionValue10), colour};
}

// The state of NewGame's loops.
struct NewGameState {
    GameSettings* self;
    std::uint32_t multiplayer;
    VectorBase* players;
    VectorBase* computers;
    std::int32_t total;                // the sum of the players per party
    std::uint32_t startPositions;      // chunk 1 +0xc, or 20
    const std::uint8_t* positions;     // chunk 2
    const std::uint8_t* setups;        // chunk 3 entry setupIndex (or null)
    VectorBase taken;                  // the start positions taken so far (sorted)
};

// The type of party p's player i from the two vectors (0x431e27..0x431f1a).
// Both indexes first, then both entries, as the original reads them.
std::uint32_t TypeFromCounts(NewGameState& s, std::int32_t party, std::int32_t player) {
    const std::int32_t playersIndex = CheckedVectorIndex(s.players, party, &GrowIntVectorToOne);
    const std::int32_t computersIndex = CheckedVectorIndex(s.computers, party, &GrowIntVectorToOne);
    const std::int32_t players = VectorEntry(s.players, playersIndex);
    const std::int32_t computers = VectorEntry(s.computers, computersIndex);
    return player >= players - computers ? kComputer : kHuman;
}

// A random start position nobody has taken yet, then taken
// (0x431f8c..0x43201e).
std::uint32_t TakeRandomStartPosition(NewGameState& s) {
    std::int32_t position;
    std::int32_t index;
    do {
        position = CrtRand() % static_cast<std::int32_t>(s.startPositions);
        index = 0;
    } while (s.taken.length != 0 && VirtualFind(&s.taken, &position, kFindExact, &index) != 0);
    index = 0;
    if (s.taken.length != 0) {
        VirtualFind(&s.taken, &position, kFindInsertPosition, &index);
    }
    CallThis(S3RE_CALL(kIntInsertAt, watcom::WordVectorInsertAt), &s.taken, static_cast<std::uint32_t>(index),
             AddressOf(&position));
    return static_cast<std::uint32_t>(position);
}

// The next chunk-3 slot of `party` from `search` on (0x431f2e..0x431f4a).
std::int32_t FindSetupSlot(const NewGameState& s, std::int32_t search, std::int32_t party) {
    while (search < s.total && s.setups[kSetupSlots + static_cast<std::uint32_t>(search) * kSetupSlotBytes] != party) {
        ++search;
    }
    return search;
}

// One player of a party (0x431df4..0x4320a1).
void AddPlayer(NewGameState& s, CTeam* team, std::int32_t party, std::int32_t player, std::int32_t& search) {
    GameSettings* self = s.self;
    DirkPlayer setup;
    CallThis(S3RE_CALL(kSetupConstruct, DirkPlayer_Construct), &setup);
    std::uint32_t type = kUnset;
    if ((s.multiplayer & 0xff) == 0 || s.setups == nullptr) {
        type = TypeFromCounts(s, party, player);
    }
    StartValues values;
    if (s.positions == nullptr) {
        values = {kRandomRace, kUnset, kUnset, kUnset, self->player_setups.length};
    } else if (s.setups != nullptr) {
        search = FindSetupSlot(s, search, party);
        if (type == kUnset) {
            const std::uint8_t setupType =
                s.setups[kSetupSlots + static_cast<std::uint32_t>(search) * kSetupSlotBytes + 1];
            type = setupType == kComputer ? kComputer : kHuman;
        }
        const auto slot = static_cast<std::uint32_t>(search);
        values = FromStartPosition(s.positions, slot, slot);
        ++search;
    } else {
        const std::uint32_t position = TakeRandomStartPosition(s);
        values = FromStartPosition(s.positions, position, position);
    }
    CallThis(S3RE_CALL(kSetupSet, DirkPlayer_SetHook), &setup, type, 0, static_cast<std::uint32_t>(party), values.race,
             values.race != kRandomRace ? 1 : 0, values.slot, values.valueC, values.value10, values.colour);
    CallThis(S3RE_CALL(kPlayerInsertAt, PlayerVector_InsertAt), &self->player_setups, self->player_setups.length,
             AddressOf(&setup));
    CallThis(S3RE_CALL(kAddPlayerId, CTeam_AddPlayerId), team, self->player_setups.length - 1);
    CallThis(S3RE_CALL(kSetupDestroy, DirkPlayer_Destruct), &setup);
}

std::uint32_t TeamAt(const VectorBase* teams, std::int32_t index) {
    return teams->data + static_cast<std::uint32_t>(index) * sizeof(CTeam);
}

// The team vector's inlined sorted insert (0x4320cb..0x43220f).
void InsertTeam(GameSettings* self, const CTeam* team) {
    VectorBase* teams = &self->teams;
    std::int32_t index = 0;
    if (teams->length != 0) {
        VirtualFind(teams, team, kFindInsertPosition, &index);
    }
    if (index > static_cast<std::int32_t>(teams->length)) {
        index = static_cast<std::int32_t>(teams->length);
    } else if (index < 0) {
        index = 0;
    }
    if (teams->length == teams->capacity) {
        if (teams->grow == 0) {
            return;
        }
        const std::uint32_t capacity = teams->capacity + teams->grow;
        if (CallThis(S3RE_CALL(kTeamResize, TeamVector_Resize), teams, capacity) == 0) {
            return;
        }
        if (teams->length > capacity) {
            teams->length = capacity;
        }
    }
    const auto length = static_cast<std::int32_t>(teams->length);
    if (index == length) {
        if (const std::uint32_t slot = TeamAt(teams, index); slot != 0) {
            CallThis(S3RE_CALL(kTeamCopyConstruct, CTeam_CopyConstruct),
                     reinterpret_cast<void*>(static_cast<std::uintptr_t>(slot)), AddressOf(team));
        }
    } else {
        if (const std::uint32_t slot = TeamAt(teams, length); slot != 0) {
            CallThis(S3RE_CALL(kTeamCopyConstruct, CTeam_CopyConstruct),
                     reinterpret_cast<void*>(static_cast<std::uintptr_t>(slot)), TeamAt(teams, length - 1));
        }
        for (std::int32_t i = length - 2; i >= index; --i) {
            CallThis(S3RE_CALL(kTeamAssign, CTeam_Assign),
                     reinterpret_cast<void*>(static_cast<std::uintptr_t>(TeamAt(teams, i + 1))), TeamAt(teams, i));
        }
        CallThis(S3RE_CALL(kTeamAssign, CTeam_Assign),
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(TeamAt(teams, index))), AddressOf(team));
    }
    ++teams->length;
    ++teams->filled;
}

// Step 2's stores (0x431b30..0x431cf4).
void StoreOptions(GameSettings* self, std::uint32_t multiplayer, std::uint32_t option2a, std::uint32_t byClan,
                  CMapFile* mapFile, const msvc6::String* mapName, std::uint32_t startGoods, std::uint32_t valueC8,
                  std::uint32_t randomRaceAmazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    self->is_host = 1;
    self->map_file = mapFile;
    self->multiplayer = static_cast<std::uint8_t>(multiplayer);
    CallThis(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), &self->map_name, AddressOf(mapName), 0,
             static_cast<std::uint32_t>(g_stringNpos));
    self->option2a = static_cast<std::uint8_t>(option2a);
    self->by_clan = static_cast<std::uint8_t>(byClan);
    self->start_goods = startGoods;
    self->valueC8 = valueC8;
    const std::int32_t seed = CrtRand();
    std::memcpy(&self->seed, &seed, sizeof(seed));  // a dword store over the seed word and the two bytes after it
    CreateGameGuid(self, kGuidErrorLine);
    self->randomRaceAmazons = static_cast<std::uint8_t>(randomRaceAmazons);
    self->goods_objective = static_cast<std::uint8_t>(goodsObjective);
    self->ngo_timeout = ngoTimeout;
}

}  // namespace

// Purpose: Sets up the game about to start from the menus' choices: the map,
// the options, and one player setup per player of each party (human or
// computer, start position from the map or a random free one), grouped into
// teams.
void __fastcall GameSettings_NewGame(GameSettings* self, void*, std::uint32_t multiplayer, std::uint32_t option2a,
                                     std::uint32_t byClan, VectorBase* playersPerParty, VectorBase* computersPerParty,
                                     CMapFile* mapFile, const msvc6::String* mapName, std::int32_t setupIndex,
                                     std::uint32_t startGoods, std::uint32_t valueC8, std::uint32_t randomRaceAmazons,
                                     std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    GameLock lock(self->lock);
    NewGameState s{self, multiplayer, playersPerParty, computersPerParty, 0, kDefaultStartPositions, nullptr, nullptr,
                   {}};
    CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &s.taken, kTakenInitialCapacity, kTakenGrow);
    s.taken.vtable = vtables::kWCValSortedVector_int;
    GameDebugLog(texts::kGameParamGameSetup);
    StoreOptions(self, multiplayer, option2a, byClan, mapFile, mapName, startGoods, valueC8, randomRaceAmazons,
                 goodsObjective, ngoTimeout);

    for (std::uint32_t p = 0; p < playersPerParty->length; ++p) {
        s.total += CheckedEntry(playersPerParty, static_cast<std::int32_t>(p));
    }
    if (const std::uint8_t* info = GetChunk(self->map_file, kChunkMapInfo, 0); info != nullptr) {
        s.startPositions = ReadDword(info + kMapInfoStartPositions);
        if (self->start_goods == 0) {
            self->start_goods = ReadDword(info + kMapInfoStartGoods);
        }
        CallThis<void>(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), self->map_file, kChunkMapInfo, 0);
    }
    s.positions = GetChunk(self->map_file, kChunkStartPositions, 0);
    if (setupIndex != kNoSetup) {
        s.setups = GetChunk(self->map_file, kChunkSetups, static_cast<std::uint32_t>(setupIndex));
    }

    for (std::uint32_t p = 0; p < playersPerParty->length; ++p) {
        const auto party = static_cast<std::int32_t>(p);
        CTeam team;
        CallThis(S3RE_CALL(kTeamConstructId, CTeam_ConstructId), &team, p);
        std::int32_t search = 0;
        for (std::int32_t i = 0; i < CheckedEntry(playersPerParty, party); ++i) {
            AddPlayer(s, &team, party, i, search);
        }
        InsertTeam(self, &team);
        CallThis(S3RE_CALL(kTeamDestroy, CTeam_Destroy), &team);
    }

    CallThis<void>(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), self->map_file, kChunkStartPositions, 0);
    CallThis<void>(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), self->map_file, kChunkSetups, 0);
    if ((multiplayer & 0xff) == 0) {
        CallThis(S3RE_CALL(kSetupLocalPlayer, GameSettings_SetupLocalPlayer), self, 0, 0);
    }
    if (s.taken.data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(s.taken.data)));
    }
}

}  // namespace s3re::game
