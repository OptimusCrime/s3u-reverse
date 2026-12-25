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
//   +0x18 and +0xbc (allocator byte = the low byte of `from`, the
//   argument's stack slot; then std::string::assign(x, 0, -1) 0x401d60), the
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
//   = colour. EAX = colour. The installed hook is S3RE_HOOK_ALWAYS: it first
//   applies the --race override of the --random-map tooling
//   (tooling/random_map_start.cpp), then runs ours (the original in
//   original mode).
//
// Known differences:
//  - The three strings' allocator bytes (+0x18, +0x28, +0xbc) are one
//    uninitialized local byte of the original constructor's frame; ours
//    writes 0 (docs/reimplementation_notes.md, case b; the setups live on).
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
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/critical_section.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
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
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
// msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct UShortVectorBase;
// watcom/ushort_vector.cpp
UShortVectorBase* __fastcall WCBareVectorBase_UShort_Construct(UShortVectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file_io.cpp
// framework/framework_helpers.cpp
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void*, const DirkPlayer* from);
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);
DirkPlayer* __fastcall DirkPlayer_ConstructId(DirkPlayer* self, void* edx, std::uint32_t id);
DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void*, const DirkPlayer* from);

using fileformats::CMapFile;
using fileformats::SaveChunk;

namespace {

// DirkPlayer's members the vector code calls (they stay the original,
// except the destructor, framework_helpers.cpp).

// The destructor through its S3.EXE address (our hook in the game; the
// emulator tests probe the address).
void DestroySetup(DirkPlayer* setup) { setup->Destruct(); }

// The growth of an empty vector without capacity to one element
// (0x435231..0x43530d); false if operator new failed (nothing changed).
bool GrowToOneElement(PlayerSetupVector* vector) {
    const std::int32_t keep = vector->filled < 1 ? vector->filled : 1;
    auto* block = static_cast<DirkPlayer*>(msvc6::GameOperatorNew(sizeof(DirkPlayer)));
    if (block == nullptr) {
        return false;
    }
    for (std::int32_t i = 0; i < keep; ++i) {
        DirkPlayer* to = &block[i];
        if (to != nullptr) {  // (placement new's check)
            to->CopyConstruct(&(*vector)[i]);
        }
    }
    for (std::int32_t i = 0; i < vector->filled; ++i) {
        DestroySetup(&(*vector)[i]);
    }
    msvc6::GameOperatorDelete(vector->Elements());
    vector->filled = keep;
    vector->data = block;
    vector->capacity = 1;
    return true;
}

// The inlined operator[] (see the header comment).
DirkPlayer* PlayerSetupAt(PlayerSetupVector* vector, std::int32_t index) {
    const std::uint32_t length = vector->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return &(*vector)[index];
    }
    if (length != 0) {
        return &(*vector)[index < 0 ? 0 : last];
    }
    if (vector->capacity == 0) {
        if (!GrowToOneElement(vector)) {
            return &(*vector)[0];
        }
        if (vector->length > 1) {  // (0x435313; the length is 0 here, so never)
            vector->length = 1;
        }
    }
    vector->InitUpTo(0);
    vector->length = 1;
    return &(*vector)[0];
}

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

DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void* edx);
using SetupConstructHookFn = decltype(&DirkPlayer_Construct);
S3RE_HOOK(0x0049e8f0, DirkPlayer_Construct, SetupConstructHookFn, Original_DirkPlayer_Construct,
          DirkPlayer_Construct);

namespace {

constexpr std::uint32_t kSetupVectorCapacity = 10;
constexpr std::uint32_t kSetupVectorField18 = 5;  // +0x18 of the vector (probably its growth step)
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kUnset = 0xffffffff;

// An empty string: allocator byte 0 (see above), no text; the three
// padding bytes after the allocator byte are left alone, as in the original.
void EmptyString(void* string) {
    auto* s = static_cast<msvc6::String*>(string);
    s->allocator = 0;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void ConstructShorts(watcom::VectorBase* shorts) {
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<unsigned short>>(shorts, kSetupVectorCapacity,
                                                                          kSetupVectorField18);
}

}  // namespace

// Purpose: Sets up an empty player setup record (no strings, random race,
// no start position).
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void* /*edx*/) {
    self->net_player = nullptr;
    self->id04 = 0;
    self->version = 0;
    self->value10 = kUnset;
    self->party = kUnset;
    EmptyString(&self->text18);
    EmptyString(&self->wtext28);
    ConstructShorts(&self->keys);
    self->flag54 = 0;
    self->value58 = 0;
    self->type = 0;
    self->byte60 = 0;
    self->race = kRandomRace;
    self->race_byte = 0;
    self->race6c = kUnset;
    self->party70 = kUnset;
    self->request74 = 0;
    self->ping_count = 0;
    self->ping_next = 0;
    self->saved_values[0] = kUnset;
    self->saved_values[1] = kUnset;
    self->saved_values[2] = kUnset;
    self->colour = kUnset;
    self->clan = 0;
    EmptyString(&self->textBC);
    return self;
}

DirkPlayer* __fastcall DirkPlayer_ConstructId(DirkPlayer* self, void* edx, std::uint32_t id);
using SetupConstructIdFn = DirkPlayer*(__fastcall*)(DirkPlayer* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x0049e9f0, DirkPlayer_ConstructId, SetupConstructIdFn, Original_DirkPlayer_ConstructId,
          DirkPlayer_ConstructId);

// Purpose: Sets up an empty player setup record for a given player id (the
// network and game settings code).
DirkPlayer* __fastcall DirkPlayer_ConstructId(DirkPlayer* self, void* edx, std::uint32_t id) {
    DirkPlayer_Construct(self, edx);
    self->value10 = id;
    const auto allocator = static_cast<std::uint8_t>(id);  // (id's stack slot)
    self->text18.allocator = allocator;
    self->wtext28.allocator = allocator;
    self->textBC.allocator = allocator;
    return self;
}

namespace {

// The plain fields both copy functions copy.
void CopyPlainFields(DirkPlayer* self, const DirkPlayer* from) {
    self->net_player = from->net_player;
    self->id04 = from->id04;
    self->version = from->version;
    self->is_local = from->is_local;
    self->value10 = from->value10;
    self->party = from->party;
    self->flag54 = from->flag54;
    self->value58 = from->value58;
    self->type = from->type;
    self->byte60 = from->byte60;
    self->race = from->race;
    self->race_byte = from->race_byte;
    self->race6c = from->race6c;
    self->party70 = from->party70;
    self->request74 = from->request74;
    self->ping_count = from->ping_count;
    std::copy(std::begin(from->ping_times), std::end(from->ping_times), self->ping_times);
    self->ping_next = from->ping_next;
    std::copy(std::begin(from->saved_values), std::end(from->saved_values), self->saved_values);
    self->colour = from->colour;
    self->clan = from->clan;
}

// std::string::assign(x, 0, n) 0x401d60 and std::wstring::assign(x, 0, n)
// 0x428400 through their S3.EXE addresses (ours in the game).
void AssignString(msvc6::String* self, const msvc6::String* x, std::uint32_t n) {
    self->AssignSubstr(x, 0, n);
}
void AssignWide(msvc6::WString* self, const msvc6::WString* x, std::uint32_t n) {
    self->AssignSubstr(x, 0, n);
}

}  // namespace

DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void* edx,
                                                          const DirkPlayer* from);
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void* edx, const DirkPlayer* from);
S3RE_HOOK(0x0049eaf0, DirkPlayer_CopyConstruct, decltype(&DirkPlayer_CopyConstruct), Original_DirkPlayer_CopyConstruct,
          DirkPlayer_CopyConstruct);
S3RE_HOOK(0x0049edf0, DirkPlayer_Assign, decltype(&DirkPlayer_Assign), Original_DirkPlayer_Assign,
          DirkPlayer_Assign);

// Purpose: Copies a player setup into a new record (the player-setup
// vector's growth, the game settings dialogs); the strings are shared or
// copied, the vector at +0x38 starts empty.
DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void* /*edx*/,
                                                          const DirkPlayer* from) {
    // The allocator bytes of the two std::strings: the low byte of `from`
    // (the compiler let the empty allocators share the argument's stack slot).
    const auto allocator = msvc6::AllocatorByteFrom(from);
    CopyPlainFields(self, from);
    EmptyString(&self->text18);
    self->text18.allocator = allocator;
    AssignString(&self->text18, &from->text18, 0xFFFFFFFFu);  // (a literal -1, not npos)
    EmptyString(&self->wtext28);
    self->wtext28.allocator = from->wtext28.allocator;
    AssignWide(&self->wtext28, &from->wtext28, g_wstringNpos);
    ConstructShorts(&self->keys);
    EmptyString(&self->textBC);
    self->textBC.allocator = allocator;
    AssignString(&self->textBC, &from->textBC, 0xFFFFFFFFu);
    return self;
}

// Purpose: Copies one player setup over another (GameSettings::SaveSetup's
// local copy, the setup dialogs); the vector at +0x38 is not copied.
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void* /*edx*/, const DirkPlayer* from) {
    if (self == from) {
        return self;
    }
    CopyPlainFields(self, from);
    AssignWide(&self->wtext28, &from->wtext28, g_wstringNpos);
    AssignString(&self->text18, &from->text18, g_stringNpos);
    AssignString(&self->textBC, &from->textBC, g_stringNpos);
    return self;
}

using SetupSetFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx, std::uint32_t type,
                                             std::uint32_t byte60, std::uint32_t party, std::uint32_t race,
                                             std::uint32_t raceByte, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                             std::uint32_t colour);
std::uint32_t __fastcall DirkPlayer_Set(DirkPlayer* self, void* edx, std::uint32_t type, std::uint32_t byte60,
                                             std::uint32_t party, std::uint32_t race, std::uint32_t raceByte,
                                             std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t colour);
std::uint32_t __fastcall DirkPlayer_SetHook(DirkPlayer* self, void* edx, std::uint32_t type,
                                                 std::uint32_t byte60, std::uint32_t party, std::uint32_t race,
                                                 std::uint32_t raceByte, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c, std::uint32_t colour);
// Stays installed in original mode, for the --race override of --random-map.
S3RE_HOOK_ALWAYS(0x0049f120, DirkPlayer_Set, SetupSetFn, Original_DirkPlayer_Set, DirkPlayer_SetHook);

// Purpose: Fills in a player setup (type, party, race, start position
// values, colour) when the game setup dialogs or the map loader set a
// player up; the "initial" party and race (+0x70, +0x6c) are only set once.
std::uint32_t __fastcall DirkPlayer_Set(DirkPlayer* self, void*, std::uint32_t type, std::uint32_t byte60,
                                             std::uint32_t party, std::uint32_t race, std::uint32_t raceByte,
                                             std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t colour) {
    self->byte60 = static_cast<std::uint8_t>(byte60);
    self->type = type;
    self->party = party;
    if (self->party70 == kUnset) {
        self->party70 = party;
    }
    self->race = race;
    if (self->race6c == kUnset) {
        self->race6c = race;
    }
    self->race_byte = static_cast<std::uint8_t>(raceByte);
    self->saved_values[0] = a;
    self->saved_values[1] = b;
    self->saved_values[2] = c;
    self->colour = colour;
    return colour;
}

// The installed hook: the tooling's race override, then ours (or the
// original in original mode).
std::uint32_t __fastcall DirkPlayer_SetHook(DirkPlayer* self, void* edx, std::uint32_t type,
                                                 std::uint32_t byte60, std::uint32_t party, std::uint32_t race,
                                                 std::uint32_t raceByte, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c, std::uint32_t colour) {
    tooling::ApplyHumanRaceOverride(type, party, race, raceByte);
    if (hooks::OriginalMode()) {
        return Original_DirkPlayer_Set(self, edx, type, byte60, party, race, raceByte, a, b, c, colour);
    }
    return DirkPlayer_Set(self, edx, type, byte60, party, race, raceByte, a, b, c, colour);
}

#if S3RE_WITH_TESTS
// For the emulator's self-test and the wrong-implementation check: also
// writes the padding byte after the allocator byte at +0x18 (which the
// comparisons leave out).
DirkPlayer* __fastcall WrongDirkPlayerConstruct(DirkPlayer* self, void* edx) {
    DirkPlayer_Construct(self, edx);
    reinterpret_cast<std::uint8_t*>(self)[0x19] = 0x5a;  // raw-ok: deliberately wrong
    return self;
}
#endif

// The number of players' setups: the same code as Dirk::CPlayer::RequestedRace
// (both read the dword at +0x6c), folded by the linker.
std::uint32_t __fastcall GameSettings_PlayerCount(const GameSettings* self, void*) {
    return self->player_setups->length;
}
S3RE_FOLDED(0x0049f540, DirkPlayer_RequestedRace, GameSettings_PlayerCount);

DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void* edx, std::int32_t index);
void __fastcall GameSettings_SaveSetup(GameSettings* self, void* edx, CMapFile* file, std::uint32_t tick,
                                       std::uint32_t seed);

using PlayerSetupFn = decltype(&GameSettings_PlayerSetup);
S3RE_HOOK(0x004351e0, GameSettings_PlayerSetup, PlayerSetupFn, Original_GameSettings_PlayerSetup,
          GameSettings_PlayerSetup);
using SaveSetupFn = decltype(&GameSettings_SaveSetup);
S3RE_HOOK(0x00433490, GameSettings_SaveSetup, SaveSetupFn, Original_GameSettings_SaveSetup, GameSettings_SaveSetup);
DirkPlayer* __fastcall GameSettings_PlayerSetupById(GameSettings* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall GameSettings_HasPlayerId(GameSettings* self, void* edx, std::uint32_t id);
using HasPlayerIdFn = decltype(&GameSettings_HasPlayerId);
S3RE_HOOK(0x00435590, GameSettings_HasPlayerId, HasPlayerIdFn, Original_GameSettings_HasPlayerId,
          GameSettings_HasPlayerId);
using PlayerSetupByIdFn = decltype(&GameSettings_PlayerSetupById);
S3RE_HOOK(0x00435390, GameSettings_PlayerSetupById, PlayerSetupByIdFn, Original_GameSettings_PlayerSetupById,
          GameSettings_PlayerSetupById);

// Purpose: Gives one player's setup of the game being started (colour,
// race, party...); the map loading, the game start and the setup dialogs
// read the players through it.
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void* /*edx*/, std::int32_t index) {
    GameLock lock(&self->lock);
    return PlayerSetupAt(self->player_setups.get(), index);
}

namespace {

using SetupConstructIdFn = DirkPlayer*(__fastcall*)(DirkPlayer* self, void* edx, std::uint32_t id);

// The vector's virtual find (slot 3) for a temporary setup with network id
// `id` (destroyed again before returning); false on an empty vector.
bool FindSetupById(PlayerSetupVector* vector, std::uint32_t id, watcom::FindMode mode, std::int32_t* index) {
    alignas(void*) DirkPlayer keyBytes;
    auto* key =
        S3RE_CALL(0x0049e9f0, DirkPlayer_ConstructId)(&keyBytes, nullptr, id);
    bool found = false;
    if (vector->length != 0) {
        found = vector->Find(key, mode, index) != 0;
    }
    DestroySetup(key);
    return found;
}

}  // namespace

// Purpose: Finds the setup of the player with a network id (the first
// setup when there is none).
DirkPlayer* __fastcall GameSettings_PlayerSetupById(GameSettings* self, void* /*edx*/, std::uint32_t id) {
    constexpr watcom::FindMode kMode{1};  // (an ordered vector ignores it)
    constexpr std::int32_t kNotFound = -1;
    GameLock lock(&self->lock);
    std::int32_t index = 0;
    const std::int32_t found = FindSetupById(self->player_setups.get(), id, kMode, &index) ? index : kNotFound;
    return PlayerSetupAt(self->player_setups.get(), found);
}

// Purpose: Whether a player with this network id is in the game setup.
std::uint32_t __fastcall GameSettings_HasPlayerId(GameSettings* self, void* /*edx*/, std::uint32_t id) {
    GameLock lock(&self->lock);
    std::int32_t index = 0;
    return FindSetupById(self->player_setups.get(), id, watcom::FindMode::First, &index) ? 1 : 0;
}

// Purpose: Writes the game setup (the players, the local player, the game's
// id, the start goods and the other options) into a savegame.
void __fastcall GameSettings_SaveSetup(GameSettings* self, void* /*edx*/, CMapFile* file, std::uint32_t tick,
                                       std::uint32_t seed) {
    alignas(void*) DirkPlayer localBytes;
    DirkPlayer* local =
        localBytes.Construct();

    // Chunk 0x14: the count, then one record per player setup.
    fileformats::SaveSetupPlayersChunk players;
    std::memset(&players, 0, sizeof(players));
    InitChunkHeader(players, SaveChunk::SetupPlayers);
    players.count = self->player_setups->length;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {  // the length is re-read each time
        DirkPlayer* setup = PlayerSetupAt(self->player_setups.get(), static_cast<std::int32_t>(i));
        local->Assign(setup);
        if (i < fileformats::kSavedPlayerSetups) {
            FillSavedPlayer(players.players[i], *local, i);
        }
    }
    WriteChunk(file, SaveChunk::SetupPlayers, &players);
    GameDebugLog(texts::kSavingLocalPlayerId, self->local_player_id);

    fileformats::SaveSetup1AChunk setup1A;
    std::memset(&setup1A, 0, sizeof(setup1A));
    InitChunkHeader(setup1A, SaveChunk::Setup1A);
    setup1A.local_player_id = self->local_player_id;
    for (std::uint32_t k = 0; k < 4; ++k) {
        setup1A.game_guid[k] = self->game_guid[k];
    }
    setup1A.tick = tick;
    setup1A.seed = static_cast<std::uint16_t>(seed);
    WriteChunk(file, SaveChunk::Setup1A, &setup1A);

    fileformats::SaveSetup1BChunk setup1B;
    InitChunkHeader(setup1B, SaveChunk::Setup1B);
    setup1B.valueC8 = self->valueC8;
    setup1B.start_goods = self->start_goods;
    WriteChunk(file, SaveChunk::Setup1B, &setup1B);

    fileformats::SaveSetup1EChunk setup1E;
    InitChunkHeader(setup1E, SaveChunk::Setup1E);
    setup1E.random_race_amazons = self->randomRaceAmazons;
    setup1E.goods_objective = self->goods_objective;
    WriteChunk(file, SaveChunk::Setup1E, &setup1E);

    DestroySetup(local);
}

}  // namespace s3re::game
