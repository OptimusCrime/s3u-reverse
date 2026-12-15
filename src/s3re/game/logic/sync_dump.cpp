// CGameData::DumpTableToFile (0x004ff6d0): (const uint8_t* start, const
// uint8_t* end, kind) thiscall, ret 0xc. A debug dump that ExecuteCommands'
// network synchronisation code writes when the players' worlds disagree
// (execute_commands_net.cpp, six call sites). The kind's low word picks the
// file and its header line (the CRT's sprintf into a 100-byte path and a
// 200-byte text buffer, both zeroed first):
//   0 "d:\Worldump.dmp"  "WorldSize = %u\n" (map_size), records of 0x18 bytes
//   1 "d:\EconDump.dmp"  "maxusedeconomysector = %u\n" (the areas' high-water mark), 0x2e0
//   2 "d:\TradDump.dmp"  "maxusedtrade = %u\n", 0x5a
//   3 "d:\PlayDump.dmp"  "maxplayers = %u\n" (20), 0x148
//   4 "d:\PileDump.dmp"  "maxusedpile = %u\n", 0x0e
//   5 "d:\SettDump.dmp"  "maxusedsettler = %u\n", 0x40
//   6 "d:\BuilDump.dmp"  "maxusedbuilding = %u\n", 0x3a
// (another kind leaves both buffers empty and the record size 0). fopen(path,
// "w"); if it opened: the header (fprintf with the text as its format),
// then for kind 0 every tile of the map as "World[%3u][%3u]: ..." with
// twelve of its fields, otherwise the bytes start..end as "%6u: %5u " for
// the first and "%5u " for each next one, with "\n%6u: " before each
// record (at offsets divisible by the record size: a record size of 0 would
// divide by zero, unreachable since such a kind has no file name); fclose.

#include "game/call.h"
#include "game/layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
// msvc6/host_crt_stdio.cpp
struct Msvc6File;
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...);
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);
using FopenFn = void*(__cdecl*)(const char* path, const char* mode);
using FprintfFn = int(__cdecl*)(void* file, const char* format, ...);
using FcloseFn = int(__cdecl*)(void* file);
constexpr std::uintptr_t kSprintf = 0x0061f27e;  // the CRT's sprintf
constexpr std::uintptr_t kFopen = 0x00621543;    // fopen
constexpr std::uintptr_t kFprintf = 0x006214d6;  // fprintf
constexpr std::uintptr_t kFclose = 0x00621459;   // fclose

constexpr std::size_t kPathBytes = 100;
constexpr std::size_t kTextBytes = 200;
constexpr std::uint32_t kWorldDump = 0;
constexpr std::uint32_t kPlayersDumped = 20;

template <typename... Args>
void Format(char* buffer, const char* format, Args... args) {
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, format, args...);
}

// The file name, the header line and the record size of a kind; false for
// an unknown kind (0x4ff711, the jump table 0x4ffa28).
bool PrepareHeader(const CGameData* world, std::uint32_t kind, char* path, char* text, std::uint32_t* recordSize) {
    struct Table {
        const GameText* file;
        const GameText* header;
        std::uint32_t recordSize;
    };
    static const Table kTables[] = {
        {&texts::kDumpWorldFile, &texts::kDumpWorldHeader, 0x18},
        {&texts::kDumpEconomyFile, &texts::kDumpEconomyHeader, 0x2e0},
        {&texts::kDumpTradeFile, &texts::kDumpTradeHeader, 0x5a},
        {&texts::kDumpPlayerFile, &texts::kDumpPlayerHeader, 0x148},
        {&texts::kDumpPileFile, &texts::kDumpPileHeader, 0x0e},
        {&texts::kDumpSettlerFile, &texts::kDumpSettlerHeader, 0x40},
        {&texts::kDumpBuildingFile, &texts::kDumpBuildingHeader, 0x3a},
    };
    if (kind >= sizeof(kTables) / sizeof(kTables[0])) {
        return false;
    }
    const std::uint32_t counts[] = {world->map_size, world->area_high_water, world->trade_high_water, kPlayersDumped,
                                    world->pile_high_water, world->settler_high_water, world->building_high_water};
    Format(path, texts::kPercentS.c_str(), kTables[kind].file->c_str());
    *recordSize = kTables[kind].recordSize;
    Format(text, kTables[kind].header->c_str(), counts[kind]);
    return true;
}

// 0x4ff944..0x4ffa0b: every tile of the map_size square, outer index first.
void DumpTiles(const CGameData* world, void* file, char* text) {
    const auto fprintf = S3RE_CALL_AS(kFprintf, msvc6::HostCrt_Fprintf, FprintfFn);
    for (std::uint32_t a = 0; a < world->map_size; ++a) {
        for (std::uint32_t b = 0; b < world->map_size; ++b) {
            const layout::Tile& t = world->tiles[a][b];
            Format(text, texts::kDumpTileLine.c_str(), a, b, static_cast<std::uint32_t>(t.settler),
                   static_cast<std::uint32_t>(t.object_number), static_cast<std::uint32_t>(t.height),
                   static_cast<std::uint32_t>(t.terrain), static_cast<std::uint32_t>(t.object),
                   static_cast<std::uint32_t>(t.owner), static_cast<std::uint32_t>(t.flags),
                   static_cast<std::uint32_t>(t.walk_region), static_cast<std::uint32_t>(t.resources),
                   static_cast<std::uint32_t>(t.traffic), static_cast<std::uint32_t>(t.area),
                   static_cast<std::uint32_t>(t.wide_region));
            fprintf(file, text);
        }
    }
}

// 0x4ff89f..0x4ff93d: the bytes of a table, a line per record.
void DumpBytes(void* file, char* text, const std::uint8_t* start, const std::uint8_t* end, std::uint32_t recordSize) {
    const auto fprintf = S3RE_CALL_AS(kFprintf, msvc6::HostCrt_Fprintf, FprintfFn);
    const auto count = static_cast<std::uint32_t>(end - start);
    Format(text, texts::kDumpFirstByte.c_str(), 0u, static_cast<std::uint32_t>(start[0]));
    fprintf(file, text);
    for (std::uint32_t i = 1; i < count; ++i) {
        if (i % recordSize == 0) {
            Format(text, texts::kDumpRecordStart.c_str(), i);
            fprintf(file, text);
        }
        Format(text, texts::kDumpByte.c_str(), static_cast<std::uint32_t>(start[i]));
        fprintf(file, text);
    }
}

}  // namespace

using DumpTableFn = void(__fastcall*)(CGameData* world, void* edx, const std::uint8_t* start, const std::uint8_t* end,
                                      std::uint32_t kind);
void __fastcall CGameData_DumpTableToFile(CGameData* world, void* edx, const std::uint8_t* start,
                                          const std::uint8_t* end, std::uint32_t kind);

S3RE_HOOK(0x004ff6d0, CGameData_DumpTableToFile, DumpTableFn, Original_CGameData_DumpTableToFile,
          CGameData_DumpTableToFile);

// Purpose: Writes one of the world's tables (tiles, areas, trade, players,
// piles, settlers, buildings) as text to a debug file on drive D:, to find
// out why the players' games went out of sync.
void __fastcall CGameData_DumpTableToFile(CGameData* world, void* /*edx*/, const std::uint8_t* start,
                                          const std::uint8_t* end, std::uint32_t kind) {
    char text[kTextBytes];
    char path[kPathBytes];
    std::memset(text, 0, sizeof(text));
    std::memset(path, 0, sizeof(path));
    std::uint32_t recordSize = 0;
    const std::uint32_t table = kind & 0xffff;
    PrepareHeader(world, table, path, text, &recordSize);
    void* file = S3RE_CALL_AS(kFopen, msvc6::HostCrt_Fopen, FopenFn)(path, texts::kWriteMode.c_str());
    if (file == nullptr) {
        return;
    }
    S3RE_CALL_AS(kFprintf, msvc6::HostCrt_Fprintf, FprintfFn)(file, text);
    if (table != kWorldDump) {
        DumpBytes(file, text, start, end, recordSize);
    } else {
        DumpTiles(world, file, text);
    }
    S3RE_CALL_AS(kFclose, msvc6::HostCrt_Fclose, FcloseFn)(file);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random worlds (small maps, random tiles and high-water marks), a
// table of 0..400 random bytes in the world, kinds 0..8 with random upper
// bits; the CRT's fopen, fprintf and fclose are fakes (nothing is written to
// drive D:) recording the name, the mode, the texts and the handle.
// Compared: the records and the world (DumpTableToFile writes nothing).
// ---------------------------------------------------------------------------

namespace {

std::vector<std::string>* g_dumpLog = nullptr;
bool g_dumpOpens = true;
char g_dumpFile[4];

void* __cdecl FakeFopen(const char* path, const char* mode) {
    g_dumpLog->push_back(std::string("open ") + path + " " + mode);
    return g_dumpOpens && path[0] != 0 ? g_dumpFile : nullptr;
}
int __cdecl FakeFprintf(void* file, const char* text, ...) {
    g_dumpLog->push_back(std::string(file == g_dumpFile ? "file " : "other ") + text);
    return 0;
}
int __cdecl FakeFclose(void* file) {
    g_dumpLog->push_back(file == g_dumpFile ? "close" : "close other");
    return 0;
}

constexpr std::uint32_t kTableOffset = 0x1fa0000;  // (an unused part of the world buffer)

std::vector<std::string> RunDump(DumpTableFn fn, CGameData* world, std::uint32_t length, std::uint32_t kind) {
    std::vector<std::string> log;
    g_dumpLog = &log;
    test::ScopedJump open{kFopen, reinterpret_cast<const void*>(&FakeFopen)};
    test::ScopedJump print{kFprintf, reinterpret_cast<const void*>(&FakeFprintf)};
    test::ScopedJump close{kFclose, reinterpret_cast<const void*>(&FakeFclose)};
    const auto* table = reinterpret_cast<const std::uint8_t*>(world) + kTableOffset;  // raw-ok: a byte table
    fn(world, nullptr, table, table + length, kind);
    g_dumpLog = nullptr;
    return log;
}

void CompareDump(test::Context& ctx, DumpTableFn candidate, int cases) {
    test::WorldPair worlds(ctx, kTableOffset + 0x1000);
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t mapSize = ctx.rng().Below(7);
        const std::uint32_t length = ctx.rng().Chance(1, 4) ? ctx.rng().Below(3) : ctx.rng().Below(400);
        const std::uint32_t kind = ctx.rng().Below(9) | (ctx.rng().Chance(1, 3) ? ctx.rng().Next32() << 16 : 0);
        const std::uint32_t marks[5] = {ctx.rng().Next32(), ctx.rng().Next32(), ctx.rng().Next32(), ctx.rng().Next32(),
                                        ctx.rng().Next32()};
        g_dumpOpens = !ctx.rng().Chance(1, 6);
        worlds.Both([&](CGameData* w) {
            w->map_size = mapSize;
            w->area_high_water = marks[0];
            w->trade_high_water = marks[1];
            w->pile_high_water = marks[2];
            w->settler_high_water = marks[3];
            w->building_high_water = marks[4];
        });
        const std::vector<std::string> expected = RunDump(Original_CGameData_DumpTableToFile, worlds.original(), length, kind);
        const std::vector<std::string> actual = RunDump(candidate, worlds.ours(), length, kind);
        if (!S3RE_EXPECT(expected == actual) || !worlds.Checkpoint(ctx)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: kind 0x%x, length %u, map %u, lines %zu / %zu", i, kind, length,
                     mapSize, expected.size(), actual.size());
            return;
        }
    }
}

// Wrong: the record lines one byte late.
void __fastcall WrongDump(CGameData* world, void* edx, const std::uint8_t* start, const std::uint8_t* end,
                          std::uint32_t kind) {
    CGameData_DumpTableToFile(world, edx, start == end ? start : start + 1, end, kind);
}

}  // namespace

S3RE_TEST(CGameData_DumpTableToFile_MatchesOriginal) {
    CompareDump(ctx, &CGameData_DumpTableToFile, 300);
}

S3RE_TEST(CGameData_DumpTableToFile_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDump(probe, &WrongDump, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
