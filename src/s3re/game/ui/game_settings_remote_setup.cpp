// GameSettings::RemoteSetup (0x004322e0; Dirk\GameParams.cpp; r20-part1):
// a client of a network game takes the host's game setup. Its only caller
// is Net_sub_470e10 (the host's setup message); thiscall on
// g_gameSettings, 19 dword arguments (ret 0x4c), AL = the setup could be
// taken (the map or savegame was found and matches), the rest of EAX the
// lock destructor's. The arguments:
//    0 playerCount     player setups to make (default ones)
//    1 option2a        +0x2a (low byte)
//    2 byClan          +0x2b (low byte)
//    3 mapName         const std::string*: +0x2c (assign(x, 0, npos))
//    4 checksum        the map file's expected checksum (CMapFile::GetChecksum)
//    5 startGoods      +0x74
//    6 seed            the dword +0x88 (the seed word and the two bytes after it)
//    7..10             a random map's size, the dialog's second combo,
//                      symmetry and seed (chunk 5)
//   11 savegame        (low byte) a multiplayer savegame is continued
//   12 guid            const GUID*: +0xb0
//   13 counter         +0xc0 (the savegame's tick)
//   14 savedSeed       the word +0xc4
//   15 valueC8         +0xc8
//   16 amazons         +0xcc (low byte; logged)
//   17 goodsObjective  +0xcd (low byte)
//   18 ngoTimeout      +0xd0
//
// Under the settings' lock (Win32::CLock 0x60da00 / 0x60da20):
//   1. A local WCValVector<int>(10, 5) (0x4376b0, vtable 0x655a0c) that is
//      never used (freed inline at the end). DebugLog "NET: RemoteSetup
//      with Map %s" (the name's text, "" 0x6553a0 for a null one) and "...
//      AmazonsSupport %i". +0x29 = 1 (multiplayer), +0x7c = 0 (not the
//      host), the fields above, DebugLog "... AmazonsSupport %i %i".
//   2. +0x84 = a new Dirk::CMapFile (operator new 0x134, constructor
//      0x4a5a70 with 0; null: Win32::ThrowOutOfMemory "lpMapFile",
//      GameParams.cpp line 344).
//   3. A savegame: the GUID +0xb0 as text (UuidToStringA through S3.EXE's
//      import), the file g_gameFolder + "Save\Multi\" + text + ".mps"
//      opened for reading (CMapFile::Open 0x4a5c80 with 1; the path built
//      through local strings: S1 = a copy of "Save\Multi\" through a
//      second local and string_substr 0x4078a0, then the concatenations
//      0x4077f0, 0x437480, 0x401c70; each freed by erase(0, npos) 0x407b10
//      and _Tidy(1)), the text freed (RpcStringFreeA). Chunk 0x1a
//      (GetChunk 0x4a60f0): missing -> failed; else DebugLog "CFG: Counter
//      %i %i" (+0xc0, its tick) and "CFG: %i %i %i" (the GUID, the tick and
//      the seed word differ from the host's), any difference -> failed;
//      +0xac = its +8 (the local player's network id), released
//      (0x4a6310); not failed: +0x28 = 1 (a savegame).
//      A map named "\" + "Random" (the static string 0x7a8680; compare
//      0x40a140): a memory-only file (0x4a60c0) with chunk 1 (kind 2, the
//      start positions min(((size - 32)^2 >> 14) + 1, 20)) and chunk 5
//      (size, the three values) (AddChunk 0x4a63f0).
//      Any other map: g_gameFolder + "Map\" + the name opened for reading
//      (concatenations 0x401c70, 0x4077f0; the two strings freed by an
//      inlined erase(0, npos): _Split 0x4020a0, memmove 0x61e860, _Grow
//      0x401f80, _Eos 0x401f60, then _Tidy(1)); a checksum other than
//      argument 4 -> failed. Failed means: CMapFile::Close 0x4a5f40.
//   4. playerCount times (signed) a default DirkPlayer (0x49e8f0)
//      appended to the player setups (insertAt 0x4379e0 at the length)
//      and destroyed (0x49ec80).
//   5. AL = not failed and CMapFile::GetError (0x4a60d0) is 0.
//
// Known differences:
//  - The local strings made by string_substr (step 3) get the allocator
//    byte from an uninitialized byte of the original's frame; ours 0. The
//    strings are freed before the function returns
//    (docs/reimplementation_notes.md, case b).
// Unwinding (EH map 0x66efb0, handler 0x633805, 22 states; only out of
// memory or a file error on the way to a fatal error): the lock (0), the
// unused vector (1; its base part while freed: 21), the map file block (2),
// the strings of step 3 (~string 0x401b60 while complete, _Tidy_free
// 0x401d20 while built or erased: 3..19) and step 4's setup (20); ours:
// framework::UndoOnUnwind per state, nested as the map chains them (c5).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/fileformats/map_file.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "game/fileformats/savegame_chunks.h"
#include "msvc6/throw.h"
#include "watcom/except.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
// watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
void __fastcall CMapFile_AddChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex, const game::fileformats::ChunkHeader* data);
// fileformats/map_file_io.cpp
// framework/framework_helpers.cpp
// framework/framework_small.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_locks.cpp
// ui/game_settings_players.cpp
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall PlayerVector_InsertAt(PlayerSetupVector* self, void*, std::int32_t index, const DirkPlayer* value);

namespace {

using fileformats::CMapFile;
using msvc6::String;

constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
constexpr std::uintptr_t kConcatChars2 = 0x00437480;        // result = left + chars
constexpr std::uintptr_t kMemmove = 0x0061e860;             // the CRT's memmove
constexpr std::uintptr_t kMapFileConstruct = 0x004a5a70;    // Dirk::CMapFile::CMapFile
constexpr std::uintptr_t kMapFileOpen = 0x004a5c80;         // Dirk::CMapFile::Open
constexpr std::uintptr_t kGetChunk = 0x004a60f0;            // Dirk::CMapFile::GetChunk
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;        // Dirk::CMapFile::ReleaseChunk
constexpr std::uintptr_t kMapFileClose = 0x004a5f40;        // Dirk::CMapFile::Close
constexpr std::uintptr_t kSetMemoryOnly = 0x004a60c0;       // Dirk::CMapFile::SetMemoryOnly
constexpr std::uintptr_t kAddChunk = 0x004a63f0;            // Dirk::CMapFile::AddChunk
constexpr std::uintptr_t kGetChecksum = 0x004a6a30;         // Dirk::CMapFile::GetChecksum
constexpr std::uintptr_t kGetError = 0x004a60d0;            // Dirk::CMapFile::GetError
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;      // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;       // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kPlayerInsertAt = 0x004379e0;      // WCValOrderedVector<CPlayer>::insertAt

constexpr std::uint32_t kMapFileSize = sizeof(CMapFile);  // 0x134
constexpr std::uint32_t kOutOfMemoryLine = 344;  // 0x158
constexpr std::uint32_t kWholeString = 0xffffffff;  // string_substr's n (not npos read from S3.EXE)

constexpr std::uint32_t kChunkGame = 0x1a;     // the savegame's game values (fileformats/savegame_chunks.h)
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkRandomMap = 5;
constexpr std::uint32_t kRandomMapKind = 2;    // chunk 1's kind of a random map (re/game_setup.md)
constexpr std::uint32_t kMaxStartPositions = 20;
constexpr std::uint32_t kRandomMapSizeBase = 32;

// The savegame's chunk 0x1a as RemoteSetup reads it (SaveSetup1AChunk).
using GameChunk = fileformats::SaveSetup1AChunk;

// Chunk 1 of a random map (0x20 bytes, as the map dialog builds it).
using fileformats::MapInfoChunk;

std::uint32_t Npos() {
    return static_cast<std::uint32_t>(g_stringNpos);
}

// The unwind actions of the EH map 0x66efb0.
void TidyFreeOnUnwind(String* s) { s->TidyFree(); }
void DestroyOnUnwind(String* s) { s->Destroy(); }

// `body`, with the complete string `s` destroyed while an exception from it
// unwinds.
template <typename Body>
void WithStringLive(String* s, Body body) {
    framework::UndoOnUnwind(body, [&] { DestroyOnUnwind(s); });
}

// The out-of-line destruction of a local string: erase(0, npos), _Tidy(1);
// _Tidy_free if the erase throws (states 10, 11, 12, 13, 15).
void FreeByErase(String* s) {
    framework::UndoOnUnwind([&] { s->Erase(0, Npos()); }, [&] { TidyFreeOnUnwind(s); });
    s->Tidy(1);
}

// The inlined erase(0, npos) of the map path (0x432925..0x43298b).
void InlineErase(String* s) {
    std::uint32_t n = Npos();
    s->Split();
    const std::uint32_t length = s->len;
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + n, length - n);
        const std::uint32_t remaining = s->len - n;
        if (s->Grow(remaining, 0)) {
            s->Eos(remaining);
        }
    }
}

// The inlined erase, then _Tidy(1); _Tidy_free if the erase throws (states
// 18, 19).
void FreeByInlineErase(String* s) {
    framework::UndoOnUnwind([&] { InlineErase(s); }, [&] { TidyFreeOnUnwind(s); });
    s->Tidy(1);
}

// Step 3, a savegame: its file and its chunk 0x1a (0x43249e..0x432787).
// Returns whether the setup failed.
bool OpenSavegame(GameSettings* self) {
    char* guidText = nullptr;
    TextOfUniqueNumber(&self->game_guid, &guidText);
    String folder{};  // "Save\Multi\" (S1; its allocator byte is the cleared failure flag)
    folder.Tidy(0);
    framework::UndoOnUnwind(  // state 3
        [&] {
            String constant{};
            constant.Tidy(0);
            constant.AssignChars(texts::kSaveMultiPath.c_str(), static_cast<std::uint32_t>(std::strlen(texts::kSaveMultiPath)));
            framework::UndoOnUnwind(  // state 4
                [&] {
                    const std::uint8_t allocator = 0;  // (an uninitialized byte in the original's frame)
                    String copy{};
                    copy.FromSubstr(&constant, 0, kWholeString, &allocator);
                    framework::UndoOnUnwind(  // state 5
                        [&] {
                            folder.AssignSubstr(&copy, 0, Npos());
                        },
                        [&] { TidyFreeOnUnwind(&copy); });
                    copy.Tidy(1);
                },
                [&] { TidyFreeOnUnwind(&constant); });
            constant.Tidy(1);
        },
        [&] { TidyFreeOnUnwind(&folder); });
    WithStringLive(&folder, [&] {  // state 6
        String base{};
        msvc6::Join(&base, &g_gameFolder.get(), &folder);
        WithStringLive(&base, [&] {  // state 7
            String withGuid{};
            S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(&withGuid, &base, guidText);
            WithStringLive(&withGuid, [&] {  // state 8
                String path{};
                msvc6::Join(&path, &withGuid, texts::kMultiplayerSaveExtension.c_str());
                WithStringLive(&path, [&] {  // state 9
                    self->map_file->Open(&path, fileformats::kOpenRead);
                });
                FreeByErase(&path);  // state 10
            });
            FreeByErase(&withGuid);  // state 11
        });
        FreeByErase(&base);  // state 12
    });
    FreeByErase(&folder);  // state 13
    FreeUniqueNumberText(&guidText);

    const auto* chunk =
        static_cast<const GameChunk*>(self->map_file->GetChunk(kChunkGame, 0));
    if (chunk == nullptr) {
        static_cast<fileformats::CMapFile*>(self->map_file)->Close();
        return true;
    }
    bool failed = false;
    GameDebugLog(texts::kCfgCounter2, self->saved_tick, chunk->tick);
    const bool guidDiffers = std::memcmp(chunk->game_guid, self->game_guid, sizeof(self->game_guid)) != 0;
    GameDebugLog(texts::kCfgThreeValues, guidDiffers ? 1 : 0, self->saved_tick != chunk->tick ? 1 : 0,
                 self->saved_seed != chunk->seed ? 1 : 0);
    if (guidDiffers || self->saved_tick != chunk->tick || self->saved_seed != chunk->seed) {
        self->map_file->Close();
        failed = true;
    }
    self->local_net_id = chunk->local_player_id;
    self->map_file->ReleaseChunk(kChunkGame, 0);
    if (!failed) {
        self->is_savegame = 1;
    }
    return failed;
}

// Step 3, a random map (0x432819..0x4328dd): a memory-only file with
// chunks 1 and 5.
void MakeRandomMap(GameSettings* self, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
                   std::uint32_t seed) {
    self->map_file->SetMemoryOnly();
    MapInfoChunk info{};
    info.key = kChunkMapInfo;
    info.size = sizeof(MapInfoChunk);
    info.kind = kRandomMapKind;
    const std::uint32_t offset = mapSize - kRandomMapSizeBase;
    info.slot_count = ((offset * offset) >> 14) + 1;  // 32-bit product, as the original
    if (info.slot_count >= kMaxStartPositions) {
        info.slot_count = kMaxStartPositions;
    }
    S3RE_CALL(kAddChunk, CMapFile_AddChunk)(self->map_file, nullptr, kChunkMapInfo, 0, &info);
    fileformats::RandomMapChunk chunk{};
    chunk.key = kChunkRandomMap;
    chunk.size = sizeof(fileformats::RandomMapChunk);
    chunk.map_size = mapSize;
    chunk.field0c = field0c;
    chunk.symmetry = symmetry;
    chunk.seed = seed;
    S3RE_CALL(kAddChunk, CMapFile_AddChunk)(self->map_file, nullptr, kChunkRandomMap, 0, &chunk);
}

// Step 3, a map file (0x4328e7..0x432a1b). Returns whether it failed.
bool OpenMap(GameSettings* self, std::uint32_t checksum) {
    String folder{};
    msvc6::Join(&folder, &g_gameFolder.get(), texts::kMapFolder.c_str());
    WithStringLive(&folder, [&] {  // state 16
        String path{};
        msvc6::Join(&path, &folder, &self->map_name);
        WithStringLive(&path, [&] {  // state 17
            self->map_file->Open(&path, fileformats::kOpenRead);
        });
        FreeByInlineErase(&path);  // state 18
    });
    FreeByInlineErase(&folder);  // state 19
    if (self->map_file->GetChecksum() != checksum) {
        self->map_file->Close();
        return true;
    }
    return false;
}

// Whether the map name is "\Random" (0x43278c..0x432811).
bool IsRandomMapName(GameSettings* self) {
    String random{};
    msvc6::Join(&random, texts::kBackslash.c_str(), &g_randomMapName.get());
    const char* text = random.ptr != nullptr ? random.ptr : static_cast<const char*>(g_stringNullBuffer.get());
    bool equal = false;
    WithStringLive(&random, [&] {  // state 14
        equal = self->map_name.CompareChars(0, self->map_name.len, text, random.len) == 0;
    });
    framework::UndoOnUnwind(
        [&] { random.Erase(0, Npos()); },  // state 15
        [&] { TidyFreeOnUnwind(&random); });
    // The inlined _Tidy(1): the buffer's reference count byte (before the
    // text) counted down, the buffer freed at 0 or 255.
    if (random.ptr != nullptr) {
        msvc6::detail::Release(random.ptr);
    }
    return equal;
}

}  // namespace

std::uint8_t __fastcall GameSettings_RemoteSetup(
    GameSettings* self, void* edx, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout);
using RemoteSetupFn = decltype(&GameSettings_RemoteSetup);
S3RE_HOOK(0x004322e0, GameSettings_RemoteSetup, RemoteSetupFn, Original_GameSettings_RemoteSetup,
          GameSettings_RemoteSetup);

// Purpose: On a client of a network game, takes the game setup the host
// sent (map or savegame, options, the number of players) into the game
// settings and opens the same map file (or the saved game, or builds the
// same random map); false when the file is missing or differs.
std::uint8_t __fastcall GameSettings_RemoteSetup(
    GameSettings* self, void*, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(&self->lock);
    bool ok = false;
    framework::UndoOnUnwind(  // state 0
        [&] {
            watcom::WCValSortedVector<int> unused;  // made and freed, never used
            // Step 1 (0x43232a..0x43243a).
            GameDebugLog(texts::kNetRemoteSetupMap,
                         mapName->ptr != nullptr ? mapName->ptr : static_cast<const char*>(g_stringNullBuffer.get()));
            const std::uint32_t amazonsByte = amazons & 0xff;
            GameDebugLog(texts::kNetRemoteSetupAmazons, amazonsByte);
            self->multiplayer = 1;
            self->is_host = 0;
            self->map_name.AssignSubstr(mapName, 0, Npos());
            self->option2a = static_cast<std::uint8_t>(option2a);
            self->by_clan = static_cast<std::uint8_t>(byClan);
            self->start_goods = startGoods;
            self->valueC8 = valueC8;
            // A dword store over the seed word and the two bytes after it.
            std::memcpy(&self->seed, &seed, sizeof(seed));
            std::memcpy(self->game_guid, guid, sizeof(self->game_guid));
            self->saved_seed = static_cast<std::uint16_t>(savedSeed);
            self->saved_tick = counter;
            self->randomRaceAmazons = static_cast<std::uint8_t>(amazons);
            self->goods_objective = static_cast<std::uint8_t>(goodsObjective);
            self->ngo_timeout = ngoTimeout;
            GameDebugLog(texts::kNetRemoteSetupAmazons2, amazonsByte, amazonsByte);

            // Step 2.
            void* block = msvc6::GameOperatorNew(kMapFileSize);
            CMapFile* file = nullptr;
            if (block != nullptr) {
                framework::UndoOnUnwind(  // state 2
                    [&] {
                        file = static_cast<fileformats::CMapFile*>(block)->Construct(0);
                    },
                    [&] { msvc6::GameOperatorDelete(block); });
            }
            self->map_file = file;
            if (file == nullptr) {
                S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                    texts::kLpMapFile.c_str(), texts::kGameParamsFile.c_str(), kOutOfMemoryLine);
            }

            // Step 3.
            bool failed = false;
            if ((savegame & 0xff) != 0) {
                failed = OpenSavegame(self);
            } else if (IsRandomMapName(self)) {
                MakeRandomMap(self, mapSize, field0c, symmetry, mapSeed);
            } else {
                failed = OpenMap(self, checksum);
            }

            // Step 4 (0x432a20..0x432a63).
            for (auto n = static_cast<std::int32_t>(playerCount); n > 0; --n) {
                alignas(void*) DirkPlayer setup;
                DirkPlayer* const constructed =
                    setup.Construct();  // (EAX = the setup)
                framework::UndoOnUnwind(                                // state 20
                    [&] {
                        S3RE_CALL(kPlayerInsertAt, PlayerVector_InsertAt)(
                            self->player_setups.get(), nullptr,
                            static_cast<std::int32_t>(self->player_setups->length), constructed);
                    },
                    [&] { setup.Destruct(); });
                setup.Destruct();
            }

            // Step 5.
            ok = !failed && self->map_file->GetError() == 0;
        },
        [&] { lock.Unlock(); });
    lock.Unlock();
    return ok ? 1 : 0;
}

}  // namespace s3re::game
