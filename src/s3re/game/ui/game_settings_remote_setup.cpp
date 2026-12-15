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
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
bool __fastcall String_Grow(String* self, void*, std::uint32_t n, std::uint32_t trim);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Eos(String* self, void*, std::uint32_t n);
void __fastcall String_Split(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
// watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_AddChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex, const std::uint8_t* data);
std::uint32_t __fastcall CMapFile_GetChecksum(game::fileformats::CMapFile* self, void*);
std::uint32_t __fastcall CMapFile_GetError(game::fileformats::CMapFile* self, void*);
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
void __fastcall CMapFile_SetMemoryOnly(game::fileformats::CMapFile* self, void*);
// fileformats/map_file_io.cpp
game::fileformats::CMapFile* __fastcall CMapFile_Construct(game::fileformats::CMapFile* self, void*,
                                                           std::uint32_t rethrow);
void __fastcall CMapFile_Close(game::fileformats::CMapFile* self, void*);
void __fastcall CMapFile_Open(game::fileformats::CMapFile* self, void*, const msvc6::String* path, std::uint32_t mode);
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall PlayerVector_InsertAt(watcom::VectorBase* self, void*, std::int32_t index, const void* value);

namespace {

using fileformats::CMapFile;
using msvc6::String;

constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
constexpr std::uintptr_t kIntVector = 0x004376b0;           // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;   // std::string::assign(s, n)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;    // std::string(x, pos, n, allocator)
constexpr std::uintptr_t kConcatString = 0x004077f0;        // result = left + right (strings)
constexpr std::uintptr_t kConcatChars2 = 0x00437480;        // result = left + chars
constexpr std::uintptr_t kConcatChars = 0x00401c70;         // result = left + chars
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;     // result = chars + right
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase(pos, n)
constexpr std::uintptr_t kStringCompare = 0x0040a140;       // std::string::compare(pos, n, s, count)
constexpr std::uintptr_t kStringSplit = 0x004020a0;         // std::string::_Split
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // std::string::_Grow(n, trim)
constexpr std::uintptr_t kStringEos = 0x00401f60;           // std::string::_Eos(n)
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
constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // ~string (unwinding)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;      // _Tidy_free (unwinding)
constexpr std::uintptr_t kIntSortedDestroy = 0x004143b0;    // ~WCValSortedVector<int> (unwinding)
constexpr std::uintptr_t kVectorBaseDestroy = 0x00423a10;   // the vectors' empty base destructor (unwinding)

constexpr std::uint32_t kMapFileSize = 0x134;
constexpr std::uint32_t kOutOfMemoryLine = 344;  // 0x158
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kWholeString = 0xffffffff;  // string_substr's n (not npos read from S3.EXE)

constexpr std::uint32_t kChunkGame = 0x1a;     // the savegame's game values (fileformats/savegame_chunks.h)
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkRandomMap = 5;
constexpr std::uint32_t kRandomMapKind = 2;    // chunk 1's kind of a random map (re/game_setup.md)
constexpr std::uint32_t kMaxStartPositions = 20;
constexpr std::uint32_t kRandomMapSizeBase = 32;

#pragma pack(push, 1)
// The savegame's chunk 0x1a as RemoteSetup reads it (SaveSetup1AChunk).
struct GameChunk {
    fileformats::ChunkHeader header;
    std::uint32_t local_player_id;  // +0x08
    std::uint32_t game_guid[4];     // +0x0c
    std::uint32_t tick;             // +0x1c
    std::uint16_t seed;             // +0x20
};
static_assert(offsetof(GameChunk, tick) == 0x1c);
static_assert(offsetof(GameChunk, seed) == 0x20);

// Chunk 1 of a random map (0x20 bytes, as the map dialog builds it).
struct MapInfoChunk {
    fileformats::ChunkHeader header;
    std::uint32_t kind;             // +0x08 2: random
    std::uint32_t start_positions;  // +0x0c
    std::uint32_t unk10[4];         // +0x10 0 (the start goods: the game's setting)
};
static_assert(sizeof(MapInfoChunk) == 0x20);

// Chunk 5 of a random map (0x18 bytes).
struct RandomMapChunk {
    fileformats::ChunkHeader header;
    std::uint32_t map_size;  // +0x08
    std::uint32_t field0c;   // +0x0c
    std::uint32_t symmetry;  // +0x10
    std::uint32_t seed;      // +0x14
};
static_assert(sizeof(RandomMapChunk) == 0x18);
#pragma pack(pop)

template <typename R = std::uint32_t, typename F, typename... Args>
R CallThis(F address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

// The concatenations: ECX = the result, EDX = the left operand, the right
// one on the stack.
template <typename Left, typename Right, typename F>
void Concat(F address, String* result, const Left* left, const Right* right) {
    using Fn = String*(__fastcall*)(String*, const Left*, const Right*);
    reinterpret_cast<Fn>(address)(result, left, right);
}

template <typename T>
std::uint32_t AddressOf(const T* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t Npos() {
    return static_cast<std::uint32_t>(g_stringNpos);
}

// The unwind actions of the EH map 0x66efb0.
void TidyFreeOnUnwind(String* s) { CallThis<void>(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }
void DestroyOnUnwind(String* s) { CallThis<void>(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }

// `body`, with the complete string `s` destroyed while an exception from it
// unwinds.
template <typename Body>
void WithStringLive(String* s, Body body) {
    framework::UndoOnUnwind(body, [&] { DestroyOnUnwind(s); });
}

// The out-of-line destruction of a local string: erase(0, npos), _Tidy(1);
// _Tidy_free if the erase throws (states 10, 11, 12, 13, 15).
void FreeByErase(String* s) {
    framework::UndoOnUnwind([&] { CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos()); },
                            [&] { TidyFreeOnUnwind(s); });
    CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

// The inlined erase(0, npos) of the map path (0x432925..0x43298b).
void InlineErase(String* s) {
    std::uint32_t n = Npos();
    CallThis<void>(S3RE_CALL(kStringSplit, msvc6::String_Split), s);
    const std::uint32_t length = s->len;
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + n, length - n);
        const std::uint32_t remaining = s->len - n;
        if (CallThis<bool>(S3RE_CALL(kStringGrow, msvc6::String_Grow), s, remaining, 0)) {
            CallThis<void>(S3RE_CALL(kStringEos, msvc6::String_Eos), s, remaining);
        }
    }
}

// The inlined erase, then _Tidy(1); _Tidy_free if the erase throws (states
// 18, 19).
void FreeByInlineErase(String* s) {
    framework::UndoOnUnwind([&] { InlineErase(s); }, [&] { TidyFreeOnUnwind(s); });
    CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

// Step 3, a savegame: its file and its chunk 0x1a (0x43249e..0x432787).
// Returns whether the setup failed.
bool OpenSavegame(GameSettings* self) {
    char* guidText = nullptr;
    g_importUuidToStringA.get()(&self->game_guid, &guidText);
    String folder{};  // "Save\Multi\" (S1; its allocator byte is the cleared failure flag)
    CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &folder, 0);
    framework::UndoOnUnwind(  // state 3
        [&] {
            String constant{};
            CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &constant, 0);
            CallThis(S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars), &constant,
                     AddressOf(texts::kSaveMultiPath.c_str()),
                     static_cast<std::uint32_t>(std::strlen(texts::kSaveMultiPath)));
            framework::UndoOnUnwind(  // state 4
                [&] {
                    const std::uint8_t allocator = 0;  // (an uninitialized byte in the original's frame)
                    String copy{};
                    CallThis(S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr), &copy, AddressOf(&constant), 0,
                             kWholeString, AddressOf(&allocator));
                    framework::UndoOnUnwind(  // state 5
                        [&] {
                            CallThis(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), &folder,
                                     AddressOf(&copy), 0, Npos());
                        },
                        [&] { TidyFreeOnUnwind(&copy); });
                    CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &copy, 1);
                },
                [&] { TidyFreeOnUnwind(&constant); });
            CallThis<void>(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &constant, 1);
        },
        [&] { TidyFreeOnUnwind(&folder); });
    WithStringLive(&folder, [&] {  // state 6
        String base{};
        Concat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &base, &g_gameFolder.get(), &folder);
        WithStringLive(&base, [&] {  // state 7
            String withGuid{};
            Concat(S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2), &withGuid, &base, guidText);
            WithStringLive(&withGuid, [&] {  // state 8
                String path{};
                Concat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &path, &withGuid,
                       texts::kMultiplayerSaveExtension.c_str());
                WithStringLive(&path, [&] {  // state 9
                    CallThis<void>(S3RE_CALL(kMapFileOpen, CMapFile_Open), self->map_file, AddressOf(&path),
                                   fileformats::kOpenRead);
                });
                FreeByErase(&path);  // state 10
            });
            FreeByErase(&withGuid);  // state 11
        });
        FreeByErase(&base);  // state 12
    });
    FreeByErase(&folder);  // state 13
    g_importRpcStringFreeA.get()(&guidText);

    const auto* chunk =
        CallThis<const GameChunk*>(S3RE_CALL(kGetChunk, CMapFile_GetChunk), self->map_file, kChunkGame, 0);
    if (chunk == nullptr) {
        CallThis<void>(S3RE_CALL(kMapFileClose, CMapFile_Close), self->map_file);
        return true;
    }
    bool failed = false;
    GameDebugLog(texts::kCfgCounter2, self->saved_tick, chunk->tick);
    const bool guidDiffers = std::memcmp(chunk->game_guid, self->game_guid, sizeof(self->game_guid)) != 0;
    GameDebugLog(texts::kCfgThreeValues, guidDiffers ? 1 : 0, self->saved_tick != chunk->tick ? 1 : 0,
                 self->saved_seed != chunk->seed ? 1 : 0);
    if (guidDiffers || self->saved_tick != chunk->tick || self->saved_seed != chunk->seed) {
        CallThis<void>(S3RE_CALL(kMapFileClose, CMapFile_Close), self->map_file);
        failed = true;
    }
    self->local_net_id = chunk->local_player_id;
    CallThis<void>(S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk), self->map_file, kChunkGame, 0);
    if (!failed) {
        self->is_savegame = 1;
    }
    return failed;
}

// Step 3, a random map (0x432819..0x4328dd): a memory-only file with
// chunks 1 and 5.
void MakeRandomMap(GameSettings* self, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
                   std::uint32_t seed) {
    CallThis<void>(S3RE_CALL(kSetMemoryOnly, CMapFile_SetMemoryOnly), self->map_file);
    MapInfoChunk info{};
    info.header.key = kChunkMapInfo;
    info.header.size = sizeof(MapInfoChunk);
    info.kind = kRandomMapKind;
    const std::uint32_t offset = mapSize - kRandomMapSizeBase;
    info.start_positions = ((offset * offset) >> 14) + 1;  // 32-bit product, as the original
    if (info.start_positions >= kMaxStartPositions) {
        info.start_positions = kMaxStartPositions;
    }
    CallThis<void>(S3RE_CALL(kAddChunk, CMapFile_AddChunk), self->map_file, kChunkMapInfo, 0, AddressOf(&info));
    RandomMapChunk chunk{};
    chunk.header.key = kChunkRandomMap;
    chunk.header.size = sizeof(RandomMapChunk);
    chunk.map_size = mapSize;
    chunk.field0c = field0c;
    chunk.symmetry = symmetry;
    chunk.seed = seed;
    CallThis<void>(S3RE_CALL(kAddChunk, CMapFile_AddChunk), self->map_file, kChunkRandomMap, 0, AddressOf(&chunk));
}

// Step 3, a map file (0x4328e7..0x432a1b). Returns whether it failed.
bool OpenMap(GameSettings* self, std::uint32_t checksum) {
    String folder{};
    Concat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &folder, &g_gameFolder.get(), texts::kMapFolder.c_str());
    WithStringLive(&folder, [&] {  // state 16
        String path{};
        Concat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &path, &folder, &self->map_name);
        WithStringLive(&path, [&] {  // state 17
            CallThis<void>(S3RE_CALL(kMapFileOpen, CMapFile_Open), self->map_file, AddressOf(&path),
                           fileformats::kOpenRead);
        });
        FreeByInlineErase(&path);  // state 18
    });
    FreeByInlineErase(&folder);  // state 19
    if (CallThis(S3RE_CALL(kGetChecksum, CMapFile_GetChecksum), self->map_file) != checksum) {
        CallThis<void>(S3RE_CALL(kMapFileClose, CMapFile_Close), self->map_file);
        return true;
    }
    return false;
}

// Whether the map name is "\Random" (0x43278c..0x432811).
bool IsRandomMapName(GameSettings* self) {
    String random{};
    Concat(S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft), &random, texts::kBackslash.c_str(),
           &g_randomMapName.get());
    const char* text = random.ptr != nullptr ? random.ptr : static_cast<const char*>(g_stringNullBuffer.get());
    bool equal = false;
    WithStringLive(&random, [&] {  // state 14
        equal = CallThis<std::int32_t>(S3RE_CALL(kStringCompare, msvc6::String_CompareChars), &self->map_name, 0,
                                       self->map_name.len, AddressOf(text), random.len) == 0;
    });
    framework::UndoOnUnwind(
        [&] { CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &random, 0, Npos()); },  // state 15
        [&] { TidyFreeOnUnwind(&random); });
    // The inlined _Tidy(1): the buffer's reference count byte (before the
    // text) counted down, the buffer freed at 0 or 255.
    if (random.ptr != nullptr) {
        auto* count = reinterpret_cast<std::uint8_t*>(random.ptr - 1);
        if (*count == 0 || *count == 0xff) {
            msvc6::GameOperatorDelete(count);
        } else {
            *count -= 1;
        }
    }
    return equal;
}

}  // namespace

using RemoteSetupFn = std::uint32_t(__fastcall*)(
    GameSettings* self, void* edx, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout);
std::uint32_t __fastcall GameSettings_RemoteSetup(
    GameSettings* self, void* edx, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout);
S3RE_HOOK(0x004322e0, GameSettings_RemoteSetup, RemoteSetupFn, Original_GameSettings_RemoteSetup,
          GameSettings_RemoteSetup);

// Purpose: On a client of a network game, takes the game setup the host
// sent (map or savegame, options, the number of players) into the game
// settings and opens the same map file (or the saved game, or builds the
// same random map); false when the file is missing or differs.
std::uint32_t __fastcall GameSettings_RemoteSetup(
    GameSettings* self, void*, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock, AddressOf(self));
    bool ok = false;
    framework::UndoOnUnwind(  // state 0
        [&] {
            watcom::VectorBase unused{};  // made and freed, never used
            CallThis(S3RE_CALL(kIntVector, WCIntVector_Construct), &unused, kVectorCapacity, kVectorGrow);
            unused.vtable = vtables::kWCValSortedVector_int;
            framework::UndoOnUnwind(  // state 1
                [&] {
                    // Step 1 (0x43232a..0x43243a).
                    GameDebugLog(texts::kNetRemoteSetupMap, mapName->ptr != nullptr
                                                                ? mapName->ptr
                                                                : static_cast<const char*>(g_stringNullBuffer.get()));
                    const std::uint32_t amazonsByte = amazons & 0xff;
                    GameDebugLog(texts::kNetRemoteSetupAmazons, amazonsByte);
                    self->multiplayer = 1;
                    self->is_host = 0;
                    CallThis(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), &self->map_name,
                             AddressOf(mapName), 0, Npos());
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
                                file = CallThis<CMapFile*>(S3RE_CALL(kMapFileConstruct, CMapFile_Construct), block, 0);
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
                        alignas(4) std::uint8_t setup[sizeof(DirkPlayer)];
                        const std::uint32_t constructed =
                            CallThis(S3RE_CALL(kSetupConstruct, DirkPlayer_Construct), setup);  // (EAX = the setup)
                        framework::UndoOnUnwind(                                                // state 20
                            [&] {
                                CallThis(S3RE_CALL(kPlayerInsertAt, PlayerVector_InsertAt), &self->player_setups,
                                         self->player_setups.length, constructed);
                            },
                            [&] { CallThis(S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct), setup); });
                        CallThis(S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct), setup);
                    }

                    // Step 5.
                    ok = !failed && CallThis(S3RE_CALL(kGetError, CMapFile_GetError), self->map_file) == 0;
                },
                [&] { CallThis(S3RE_CALL(kIntSortedDestroy, watcom::VectorDestructor_4143b0), &unused); });
            framework::UndoOnUnwind(  // state 21
                [&] {
                    if (unused.data != 0) {
                        msvc6::GameOperatorDelete(
                            reinterpret_cast<void*>(static_cast<std::uintptr_t>(unused.data)));
                    }
                },
                [&] { CallThis(S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy), &unused); });
        },
        [&] { CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock); });
    const std::uint32_t eax = CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
    return (eax & 0xffffff00u) | (ok ? 1u : 0u);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (scene kit, test/scene.h): the settings at kSettings in the scene
// (random bytes, a random map name string, the player vector's length);
// the arguments random: the map name string in the scene (null, random
// text, or "\Random"), the GUID in the scene; savegame or not. The string
// code is the real (verified) one on the fake heap, UuidToStringA and
// RpcStringFreeA the real ones; the lock, the map file's members (a chunk
// 0x1a in the scene that matches the settings or not, chosen checksums and
// errors), ThrowOutOfMemory and the player setup's constructor, insertAt
// (the length + 1) and destructor are recording stubs; Open and AddChunk
// also log the path's text / the chunk's bytes. Compared: AL (and the
// rest of EAX), the heap and its calls, the stubs' calls, the DebugLog
// calls, the scene.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kSettings = 0x100;
constexpr std::size_t kMapNameArg = 0x300;     // the argument string
constexpr std::size_t kMapNameText = 0x340;    // its buffer (count byte first)
constexpr std::size_t kOldNameText = 0x380;    // the settings' old map name buffer
constexpr std::size_t kGuidArg = 0x3c0;
constexpr std::size_t kChunk = 0x400;          // a chunk 0x1a

struct Choices {
    bool chunk;
    std::uint32_t checksum;
    std::uint32_t error;
    bool openThrows;  // CMapFile::Open throws (c5)
};
Choices g_choices;

std::uint32_t TextHash(const char* text, std::uint32_t length) {
    std::uint32_t h = 2166136261u;
    for (std::uint32_t i = 0; i < length; ++i) {
        h = (h ^ static_cast<std::uint8_t>(text[i])) * 16777619u;
    }
    return h;
}

void PutText(std::size_t offset, const char* text, test::Rng& r) {
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    std::uint8_t* s = scene::Current().scene;
    s[kMapNameText] = static_cast<std::uint8_t>(r.Chance(1, 4) ? r.Below(3) : 0);
    std::memcpy(s + kMapNameText + 1, text, length + 1);
    scene::Put32(offset + 4, scene::SceneAt(kMapNameText + 1));
    scene::Put32(offset + 8, length);
    scene::Put32(offset + 0xc, length);
}

void Prepare(test::Rng& r) {
    std::uint8_t* s = scene::Current().scene;
    r.Fill(s, scene::kSceneBytes);
    // The settings' old map name: none or a buffer of its own.
    const std::size_t name = kSettings + offsetof(GameSettings, map_name);
    if (r.Chance(1, 3)) {
        scene::Put32(name + 4, 0);
        scene::Put32(name + 8, 0);
        scene::Put32(name + 0xc, 0);
    } else {
        s[kOldNameText] = 0;
        std::memcpy(s + kOldNameText + 1, "oldname", 8);
        scene::Put32(name + 4, scene::SceneAt(kOldNameText + 1));
        scene::Put32(name + 8, 7);
        scene::Put32(name + 0xc, 7);
    }
    scene::Put32(kSettings + offsetof(GameSettings, player_setups) + offsetof(PlayerSetupVector, length), r.Below(4));
    // The argument: null, "\Random" (or a near miss) or a map name.
    s[kMapNameArg] = static_cast<std::uint8_t>(r.Next32());
    const std::uint32_t kind = r.Below(6);
    if (kind == 0) {
        scene::Put32(kMapNameArg + 4, 0);
        scene::Put32(kMapNameArg + 8, 0);
        scene::Put32(kMapNameArg + 0xc, 0);
    } else if (kind <= 2) {
        PutText(kMapNameArg, "\\Random", r);
    } else if (kind == 3) {
        PutText(kMapNameArg, r.Chance(1, 2) ? "\\Randomx" : "\\Rando", r);
    } else {
        PutText(kMapNameArg, r.Chance(1, 2) ? "Multi\\Twin Rivers" : "User\\abc.map", r);
    }
    // The chunk 0x1a: the GUID, tick and seed word of the argument, each
    // sometimes different.
    for (std::size_t i = 0; i < 16; ++i) {
        s[kGuidArg + i] = static_cast<std::uint8_t>(r.Below(4));
    }
    std::memcpy(s + kChunk + 0xc, s + kGuidArg, 16);
    if (r.Chance(1, 4)) {
        s[kChunk + 0xc + r.Below(16)] ^= static_cast<std::uint8_t>(1 + r.Below(255));
    }
    g_choices.chunk = !r.Chance(1, 5);
    g_choices.checksum = r.Below(3);
    g_choices.error = r.Chance(1, 4) ? r.Next32() : 0;
    g_choices.openThrows = r.Chance(1, 6);
}

std::uint32_t LogPath(CGameData*, std::uint32_t, const std::uint32_t* args) {
    {
        const auto* path = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
        const std::string text = path->ptr != nullptr ? std::string(path->ptr, path->len) : std::string("(null)");
        scene::Log({0x0be40000u, static_cast<std::uint32_t>(text.size()),
                    TextHash(text.c_str(), static_cast<std::uint32_t>(text.size()))});
    }
    if (g_choices.openThrows) {
        // A game exception while the path strings are live (states 9 / 17;
        // scene::Run catches it, the heap shows their unwinding; c5).
        static std::uint32_t value = 0x7e57;
        S3RE_CALL(0x0061f027, msvc6::Crt_CxxThrowException)(&value, reinterpret_cast<const void*>(throw_info::kInt));
    }
    return 0;
}

std::uint32_t LogChunk(CGameData*, std::uint32_t, const std::uint32_t* args) {
    const auto* words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[2]));
    const std::uint32_t size = words[1] == 0x18 || words[1] == 0x20 ? words[1] : 8;  // noqa-style: sizes as in the disassembly
    std::vector<std::uint32_t> logged{0xadd00000u};
    for (std::uint32_t i = 0; i < size / 4; ++i) {
        logged.push_back(words[i]);
    }
    scene::Current().log.insert(scene::Current().log.end(), logged.begin(), logged.end());
    return 1;
}

int Compare(test::Context& ctx, RemoteSetupFn ours, int cases) {
    const int before = ctx.failures();
    test::CalleeStubs stubs;
    stubs.Install<1, kLockConstruct>();
    stubs.Install<0, kLockDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x10c4ab00u; });
    stubs.Install<1, kMapFileConstruct>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
        return self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
    });
    stubs.Install<2, kMapFileOpen>(&LogPath);
    stubs.Install<2, kGetChunk>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        return g_choices.chunk ? scene::SceneAt(kChunk) : 0u;
    });
    stubs.Install<2, kReleaseChunk>();
    stubs.Install<0, kMapFileClose>();
    stubs.Install<0, kSetMemoryOnly>();
    stubs.Install<3, kAddChunk>(&LogChunk);
    stubs.Install<0, kGetChecksum>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_choices.checksum; });
    stubs.Install<0, kGetError>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_choices.error; });
    stubs.Install<1, kThrowOutOfMemory>();
    stubs.Install<0, kSetupConstruct>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
        return self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));  // EAX = this
    });
    stubs.Install<0, kSetupDestruct>();
    stubs.Install<2, kPlayerInsertAt>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        const std::size_t length = kSettings + offsetof(GameSettings, player_setups) + offsetof(PlayerSetupVector, length);
        scene::Put32(length, scene::Get32(length) + 1);
        return 0u;
    });
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        Prepare(fill);
        std::uint8_t* s = scene::Current().scene;
        // The settings' saved tick / seed word against the chunk's.
        const std::uint32_t counter = fill.Below(3);
        const std::uint32_t savedSeed = fill.Below(3) | (fill.Next32() << 16);
        scene::Put32(kChunk + 0x1c, fill.Chance(3, 4) ? counter : fill.Below(3));
        const auto chunkSeed = static_cast<std::uint16_t>(fill.Chance(3, 4) ? savedSeed : fill.Below(3));
        std::memcpy(s + kChunk + 0x20, &chunkSeed, 2);
        std::uint32_t args[19];
        for (std::uint32_t& a : args) {
            a = fill.Next32();
        }
        args[0] = fill.Chance(1, 4) ? 0 : (fill.Chance(1, 8) ? 0x80000000u | fill.Below(4) : fill.Below(4));
        args[3] = scene::SceneAt(kMapNameArg);
        args[4] = fill.Below(3);
        args[7] = fill.Chance(1, 2) ? fill.Range(32, 512) : fill.Next32();
        args[11] = fill.Chance(1, 2) ? (fill.Next32() & 0xffffff00u) : (fill.Next32() | 1);
        args[12] = scene::SceneAt(kGuidArg);
        args[13] = counter;
        args[14] = savedSeed;
        std::memcpy(initial, s, sizeof(initial));
        scene::RunOptions options;
        if (fill.Chance(1, 8)) {
            options.failSize = kMapFileSize;
        } else if (fill.Chance(1, 8)) {
            options.failAllocation = 0;  // the unused vector
        }
        auto* const settings = reinterpret_cast<GameSettings*>(scene::ScenePtr(kSettings));
        auto run = [&](RemoteSetupFn fn) {
            const auto* mapName = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[3]));
            const auto* guid = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[12]));
            return fn(settings, nullptr, args[0], args[1], args[2], mapName, args[4], args[5], args[6], args[7],
                      args[8], args[9], args[10], args[11], guid, args[13], args[14], args[15], args[16], args[17],
                      args[18]);
        };
        const scene::Result a =
            scene::Run(initial, options, [&] { return run(Original_GameSettings_RemoteSetup); }, &stubs);
        const scene::Result b = scene::Run(initial, options, [&] { return run(ours); }, &stubs);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "GameSettings::RemoteSetup", i)) {
            break;
        }
    }
    return ctx.failures() - before;
}

// Wrong: the seed word not compared with the savegame's.
std::uint32_t __fastcall WrongRemoteSetup(
    GameSettings* self, void* edx, std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
    const String* mapName, std::uint32_t checksum, std::uint32_t startGoods, std::uint32_t seed,
    std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry, std::uint32_t mapSeed,
    std::uint32_t savegame, const std::uint32_t* guid, std::uint32_t counter, std::uint32_t savedSeed,
    std::uint32_t valueC8, std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    std::uint16_t chunkSeed = 0;
    std::memcpy(&chunkSeed, scene::ScenePtr(kChunk + 0x20), 2);
    return GameSettings_RemoteSetup(self, edx, playerCount, option2a, byClan, mapName, checksum, startGoods, seed,
                                    mapSize, field0c, symmetry, mapSeed, savegame, guid, counter,
                                    (savedSeed & 0xffff0000u) | chunkSeed, valueC8, amazons, goodsObjective,
                                    ngoTimeout);
}

}  // namespace

S3RE_TEST(GameSettingsRemoteSetup_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &GameSettings_RemoteSetup, 3000), 0);
}

S3RE_TEST(GameSettingsRemoteSetup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongRemoteSetup, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
