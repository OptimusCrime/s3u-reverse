#include "tooling/trace/determinism.h"

#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "log.h"
#include "system/c_library.h"
#include "system/memory.h"
#include "msvc6/system_c.h"
#include "msvc6/vtable_tables.h"
#include "system/environment_variables.h"
#include "tooling/shutdown.h"

#ifndef S3RE_PORTABLE
#include <windows.h>
#endif

#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <typeinfo>

namespace s3re::trace {
namespace {

constexpr std::uint32_t kHashInterval = 32;               // ticks between region hashes

using s3re::game::CGameData;
using s3re::game::layout::Tile;
namespace layout = s3re::game::layout;

// The three hashed regions (trace v5, game/layout.h): the header is
// everything before the tile array, the map is the first mapSize tiles of
// the first mapSize rows, and the rest runs from the end of the tile array
// to the end of the world object (reads are clamped to committed memory).
constexpr std::size_t kTilesBegin = offsetof(CGameData, tiles);
constexpr std::size_t kTilesEnd = kTilesBegin + sizeof(CGameData::tiles);
constexpr std::size_t kWorldBytes = sizeof(CGameData);
constexpr std::size_t kMapRowTiles = s3re::game::layout::kMapRowTiles;
constexpr std::size_t kTileBytes = sizeof(Tile);
constexpr std::size_t kMapRowBytes = kMapRowTiles * kTileBytes;

FILE* g_file = nullptr;
bool g_failed = false;
int g_segment = 0;
const void* g_lastWorld = nullptr;
std::uint32_t g_lastTick = 0;
std::uint16_t g_lastRandom[3] = {};
bool g_haveLast = false;
unsigned long g_stepsSeen = 0;
char g_path[260] = {};  // the trace file, for naming dumps next to it
unsigned long g_stepsWithWorld = 0;

bool LocalViewSkipped();  // --trace-skip-local-view (below)

int EnabledState() {
    static const int state = [] {
        char value[64] = {};
        const std::uint32_t length = LauncherOption("S3RE_TRACE", value, sizeof(value));
        return (length > 0 && length < sizeof(value) && std::strstr(value, "determinism"))
                   ? 1
                   : 0;
    }();
    return state;
}

bool OpenFile() {
    if (g_file != nullptr) {
        return true;
    }
    if (g_failed) {
        return false;
    }
    char path[260] = {};
#ifdef S3RE_PORTABLE
    const bool found = ProgramPath(path, sizeof(path));
#else
    HMODULE self = nullptr;  // our DLL, or the program
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&OpenFile), &self);
    const bool found = GetModuleFileNameA(self, path, sizeof(path)) != 0;
#endif
    char* slash = found ? std::strrchr(path, '\\') : nullptr;
    if (slash == nullptr) {
        g_failed = true;
        return false;
    }
    const std::time_t seconds = std::time(nullptr);
    const std::tm now = *std::localtime(&seconds);
    std::snprintf(slash + 1, 260 - (slash + 1 - path),
                  "determinism-%04d%02d%02d-%02d%02d%02d.tsv", now.tm_year + 1900, now.tm_mon + 1, now.tm_mday,
                  now.tm_hour, now.tm_min, now.tm_sec);
    g_file = system_c::OpenFile(path, "w");
    if (g_file == nullptr) {
        g_failed = true;
        S3RE_LOG("determinism trace: could not create %s", path);
        return false;
    }
    std::setvbuf(g_file, nullptr, _IOFBF, 1 << 16);
    std::fprintf(g_file, "# s3re determinism trace v6 (layout.h regions: tiles from 0x67444; header hash skips volatile fields; rest hash skips MapEffect padding)\n");
    if (LocalViewSkipped()) {
        std::fprintf(g_file, "# local view skipped (--trace-skip-local-view): local player, command_attempts, "
                             "tile draw_flags, sight and seen_object, minimap image, players' net_slot\n");
    }
    std::fprintf(g_file, "# T <tick> <rng a> <rng b> <rng c>   after each step that changed them\n");
    std::fprintf(g_file, "# H <tick> <header hash> <map hash> <rest hash> <rest bytes>   every "
                         "%u ticks\n", kHashInterval);
    std::fflush(g_file);
    std::memcpy(g_path, path, sizeof(g_path));
    S3RE_LOG("determinism trace: writing %s", path);
    return true;
}

// Number of bytes from `start` (up to `wanted`) that are committed and readable.
std::size_t ReadableLength(const std::uint8_t* start, std::size_t wanted) {
    std::size_t covered = 0;
    while (covered < wanted) {
        MemoryRegion info;
        if (DescribeMemory(start + covered, &info, sizeof(info)) == 0) {
            break;
        }
        const std::uint32_t protect = info.protection & 0xff;
        const bool readable = info.state == kPagesInUse && (info.protection & kPageGuard) == 0 &&
                              protect != kPageNoAccess && protect != kPageCodeOnly;
        if (!readable) {
            break;
        }
        const auto* regionEnd = static_cast<const std::uint8_t*>(info.start) + info.bytes;
        covered = static_cast<std::size_t>(regionEnd - start);
    }
    return covered < wanted ? covered : wanted;
}

// 64-bit FNV-1a over 32-bit words (plus trailing bytes). Only needs to detect
// differences, not resist attacks. Optimized even in debug builds because it
// runs over megabytes.
#ifndef S3RE_PORTABLE
#pragma optimize("gt", on)
#endif
std::uint64_t Hash(std::uint64_t hash, const std::uint8_t* data, std::size_t size) {
    std::size_t i = 0;
    for (; i + 4 <= size; i += 4) {
        std::uint32_t word;
        std::memcpy(&word, data + i, 4);
        hash = (hash ^ word) * 0x100000001b3ull;
    }
    for (; i < size; ++i) {
        hash = (hash ^ data[i]) * 0x100000001b3ull;
    }
    return hash;
}
#ifndef S3RE_PORTABLE
#pragma optimize("", on)
#endif

// S3RE_DUMP_TICK: comma-separated ticks (up to 16) at which the hashed world
// memory (header, map tiles and the rest region, as far as readable) is also
// written to <trace>-world-<tick>.bin, to find out which bytes differ
// between runs.
bool IsDumpTick(std::uint32_t tick) {
    struct Ticks {
        std::uint32_t values[16] = {};
        int count = 0;
    };
    static const Ticks ticks = [] {
        Ticks result;
        char text[256] = {};
        const std::uint32_t length = LauncherOption("S3RE_DUMP_TICK", text, sizeof(text));
        if (length == 0 || length >= sizeof(text)) {
            return result;
        }
        const char* cursor = text;
        while (*cursor != '\0' && result.count < 16) {
            char* end = nullptr;
            const unsigned long value = std::strtoul(cursor, &end, 10);
            if (end == cursor) {
                break;
            }
            result.values[result.count++] = static_cast<std::uint32_t>(value);
            cursor = *end == ',' ? end + 1 : end;
        }
        return result;
    }();
    for (int i = 0; i < ticks.count; ++i) {
        if (ticks.values[i] == tick && tick != 0) {
            return true;
        }
    }
    return false;
}

// S3RE_DUMP_HEADERS (`--dump-headers`): at every hashed tick, append the
// world header to <trace>-headers.bin as records of (uint32 tick, uint32
// size, header bytes). Finds short-lived header differences that fall
// between --dump-tick ticks (tools/diff_world_dumps.py --headers).
FILE* g_headerFile = nullptr;

bool DumpHeadersEnabled() {
    static const bool value = HasLauncherOption("S3RE_DUMP_HEADERS");
    return value;
}

// The world's first word, its vtable pointer, as the original's address: in
// the direct build (S3RE_DIRECT_CALLS) the world is a real C++ object with
// the compiler's vtable, which a trace of the original can't contain. Only a
// vtable of CGameData itself is translated (by its type, so a world with a
// wrong one still shows; the table is searched by the low 32 bits). Unchanged otherwise (original mode included).
std::uint32_t WorldVtable(const std::uint8_t* world) {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    if (typeid(*reinterpret_cast<const CGameData*>(world)) == typeid(CGameData)) {
        return game::vtables::OriginalVtableOf(static_cast<std::uint32_t>(game::vtables::kCGameData));
    }
#endif
    std::uintptr_t vtable;
    std::memcpy(&vtable, world, sizeof(vtable));
    return game::vtables::OriginalVtableOf(static_cast<std::uint32_t>(vtable));
}

// The world's bytes in the trace are S3.EXE's: there its first word is a 32-bit
// vtable pointer. Nothing else in it is a pointer, so in a 64-bit build the rest
// is the same, 4 bytes further on.
constexpr std::size_t kVtableBytes = sizeof(void*);
constexpr std::size_t kMoved = kVtableBytes - sizeof(std::uint32_t);

// world[0, size) to `file`, the vtable pointer as WorldVtable gives it.
void WriteWorldBytes(const std::uint8_t* world, std::size_t size, FILE* file) {
    if (size < kVtableBytes) {
        std::fwrite(world, 1, size, file);
        return;
    }
    const std::uint32_t vtable = WorldVtable(world);
    std::fwrite(&vtable, sizeof(vtable), 1, file);
    std::fwrite(world + kVtableBytes, 1, size - kVtableBytes, file);
}

void AppendHeader(const std::uint8_t* world, std::uint32_t tick) {
        if (g_headerFile == nullptr) {
        char path[260 + 32];
        std::snprintf(path, sizeof(path), "%.*s-headers.bin",
                      static_cast<int>(std::strlen(g_path) - 4), g_path);
        g_headerFile = system_c::OpenFile(path, "wb");
        if (g_headerFile == nullptr) {
            g_headerFile = nullptr;
            return;
        }
        S3RE_LOG("determinism trace: writing headers to %s", path);
    }
    const std::uint32_t size = static_cast<std::uint32_t>(ReadableLength(world, kTilesBegin));
    const std::uint32_t written = size - static_cast<std::uint32_t>(kMoved);
    std::fwrite(&tick, sizeof(tick), 1, g_headerFile);
    std::fwrite(&written, sizeof(written), 1, g_headerFile);
    WriteWorldBytes(world, size, g_headerFile);
}

void DumpWorld(const std::uint8_t* world, std::uint32_t tick) {
    char path[260 + 32];
    std::snprintf(path, sizeof(path), "%.*s-world-%u.bin",
                  static_cast<int>(std::strlen(g_path) - 4), g_path, tick);
    std::FILE* const file = system_c::OpenFile(path, "wb");
    if (file == nullptr) {
        S3RE_LOG("determinism trace: could not create %s", path);
        return;
    }
    const std::size_t size = ReadableLength(world, kWorldBytes);
    WriteWorldBytes(world, size, file);
    std::fclose(file);
    S3RE_LOG("determinism trace: dumped %zu world bytes at tick %u to %s", size, tick, path);
}

constexpr std::uint64_t kHashSeed = 0xcbf29ce484222325ull;

struct RegionHashes {
    std::uint64_t header;
    std::uint64_t map;
    std::uint64_t rest;
    std::size_t restBytes;
};

// World bytes left out of the hashes. Two kinds:
//  - volatile: written by code that runs a timing-dependent number of times
//    (per step, not per tick); differ between otherwise identical runs.
//  - UI/presentation state that the game keeps inside the world object; it
//    changes with the player's mouse input, which a replay doesn't repeat.
// Found 2026-11-07 by diffing world dumps (--dump-tick) of identical runs
// and of a played game against its replay (RNG identical throughout); the
// owners were then checked in the code. See LOGBOOK.md.
struct ByteRange {
    std::size_t begin;
    std::size_t end;
};
// Offsets from the start of the world object, sorted, non-overlapping.
constexpr ByteRange kHeaderSkips[] = {
    // Statistics chart for drawing: graph buffer, maximum and axis labels,
    // computed by 0x4ff550 only while the statistics window is open (called
    // only from PrepareDrawData; otherwise only initialized by 0x4fce90).
    // Then the window's selection (+0x2d244): set by ProcessEvents, read
    // only by PrepareDrawData to choose what to chart. (Up to trace v4 this
    // range started at 0x2d02c and also hid the last 12 statistics bytes.)
    {offsetof(CGameData, chart), offsetof(CGameData, objective_timeout)},
    // Camera position (x, y) and a second (target?) pair, in pixels. Moved
    // by the UI (and by command 2, which the game's movie recorder uses);
    // 0x5158f0/0x515980 turn it into the tile at the screen centre.
    // Then a "redraw" flag (+0x2d264): set by the UI, the simulation and
    // Step, read only by PrepareDrawData, which hands it to the draw thread
    // and resets it (0x51f566/0x51f5d8), a timing-dependent number of times.
    {offsetof(CGameData, camera_drawn_x), offsetof(CGameData, ui_2d268)},
    // Draw hand-off flags, also reset by PrepareDrawData: minimap ready
    // (+0x2d278, set by CGameData::BuildMinimap) and +0x2d280. Between them
    // the "refresh the UI" flag (+0x2d27c): set by ExecuteCommands when a
    // command touches what the local player's open menu shows (0x53709f).
    {offsetof(CGameData, minimap_ready), offsetof(CGameData, ui_selection_mode)},
    // UI selection mode and two parameters; set by the UI, the command
    // executor only reads them to refresh overlays. Then the sub-page of UI
    // menu 2 (+0x2d290), read by ExecuteCommands only to decide whether to
    // set the refresh flag.
    {offsetof(CGameData, ui_selection_mode), offsetof(CGameData, ui_2d290) + 4},
    // UI menu sub-page; set by ProcessEvents, read by ExecuteCommands only
    // to decide whether to set the refresh flag above.
    {offsetof(CGameData, ui_2d2a0), offsetof(CGameData, ui_2d2a4)},
    // Notification blink bits for the draw thread: PrepareDrawData (0x51f110)
    // copies the old value into the draw data, resets it and sets bits 1/2/
    // 4/8 for the pending notifications (+0x2d320, +0x2d7d0, +0x2dc80,
    // +0x2e130) when bit 5 of the step counter +0x2d2d8 is set; it is read
    // only there (0x51f748, 0x51f7e0) and otherwise only initialized by
    // 0x4fce90. PrepareDrawData runs a timing-dependent number of times, so
    // the value differs between normal speed and --fast (found 2026-11-10,
    // savegame "slot 1.sav", header dumps).
    {offsetof(CGameData, notification_blink), offsetof(CGameData, notification_icon)},
    // Last search result position (x, y), written by 0x4ff0a0/0x4ff170,
    // called from 0x524fa0 on every step (volatile).
    {offsetof(CGameData, last_search_x), offsetof(CGameData, unused2d2ec)},
    // UI cursor mode: set by CLogicThread::ProcessEvents, read by
    // CLogicThread::PrepareDrawData.
    {offsetof(CGameData, ui_cursor_mode), offsetof(CGameData, landscape_x)},
    // Search generation counter (CGameData::NextSearchGeneration; UI
    // overlays bump it too) and the byte counter incremented on every call
    // of PrepareDrawData (volatile).
    {offsetof(CGameData, search_generation), offsetof(CGameData, pad2d302)},
};
static_assert(kHeaderSkips[0].begin - kMoved == 0x2d038 && kHeaderSkips[1].begin - kMoved == 0x2d254 &&
              kHeaderSkips[3].end - kMoved == 0x2d294 && kHeaderSkips[4].begin - kMoved == 0x2d2a0 &&  // noqa-style: offsets
              kHeaderSkips[5].begin - kMoved == 0x2d2c8 &&  // noqa-style: offsets
              kHeaderSkips[8].end - kMoved == 0x2d302 && kWorldBytes - kMoved == 0x153a128, "same ranges as trace v4 except the first");  // noqa-style: offsets
// After the map tile array: the 10-entry UI -> draw feedback list and its
// count (filled via 0x53f560 by the UI handler, drained by PrepareDrawData).
constexpr ByteRange kRestSkips[] = {
    // Scratch grids (2 x 31x31 bytes) of the building footprint check
    // 0x4da440 (via 0x4d99e0), which the UI's placement preview, the command
    // executor and the computer player all call; fully rewritten per call.
    {offsetof(CGameData, digger_footprints), offsetof(CGameData, minimap)},
    {offsetof(CGameData, ui_feedback), offsetof(CGameData, flag15394b0)},
};
// The 5000 MapEffect records (0x4C bytes) of the member at +0x14D2BC8
// (re/structs.md): their alignment padding (+0x2A..+0x2B, +0x3B,
// +0x3E..+0x3F; no constructor writes it and no code reads it) is copied
// from uninitialized stack memory when a record is added (0x5445E0). It
// differed between two runs loaded from the same savegame (2026-11-09,
// tools/check_save.py), so it is left out of the rest hash.
constexpr std::size_t kMapEffectsBegin = offsetof(CGameData, map_effects);
constexpr std::size_t kMapEffectBytes = sizeof(s3re::game::layout::MapEffect);
constexpr std::size_t kMapEffectCount =
    sizeof(s3re::game::layout::MapEffectTable::records) / kMapEffectBytes;
constexpr ByteRange kMapEffectPadding[] = {{0x2a, 0x2c}, {0x3b, 0x3c}, {0x3e, 0x40}};

// Bytes of every map tile: search_mark (+0xb, "visited" mark of searches,
// stamped with the search generation; UI overlays use it too) and
// overlay_value (+0xc, written by the overlay functions 0x523560/0x523840
// and PrepareDrawData). Also bit 7 of draw_flags (+0x9), a "redraw this
// tile" flag: set by simulation code when a tile changes, cleared by
// PrepareDrawData for the tiles in view.
constexpr std::size_t kTileSkipBegin = offsetof(Tile, search_mark);
constexpr std::size_t kTileSkipEnd = offsetof(Tile, overlay_value) + 1;
constexpr std::size_t kTileRedrawByte = offsetof(Tile, draw_flags);
constexpr std::uint8_t kTileRedrawBit = 0x80;

// --trace-skip-local-view (S3RE_TRACE_LOCAL_VIEW=skip): for comparing the
// traces of two instances of one multiplayer game (tools/check_multiplayer.py).
// Each instance keeps the view of its own player in the world; lockstep
// cannot depend on it (the instances would desync), so it is left out too:
//   - the local player (+0x2d2d4) and command_attempts (+0x2d2d8: Step adds
//     4 per ExecuteCommands attempt, also when the network allowance stops
//     it, so it counts waiting for the other player);
//   - tile bytes +0x09 (draw flags: the fog level the local team sees, the
//     border mark) and +0x0d (the local team's sight, fog_of_war.cpp);
//   - the minimap image (+0x1223656, BuildMinimap 0x4fb520: drawn with the
//     local team's fog);
//   - tile bytes +0x0e..+0x0f (seen_object: what the local team last saw
//     there, 0x51d5f0);
//   - every player's net_slot (Player +0x1c): from the player setup's +0x10
//     (CLogicThread::OnStart); for a computer player it is -1 on the host
//     and 0xff on a guest (whose setups came over the network). It is only
//     compared with DirectPlay ids (a dropped player, the lag report and
//     chat skip computer players), so it doesn't steer the simulation.
// Found by diffing world dumps of the host and the guest of original
// two-instance LAN games (2026-12-10; RNG identical; ticks 31/32 with two
// humans, 32/600 with two computer players added). Single-player traces
// hash all of it.
bool LocalViewSkipped() {
    static const bool skipped = [] {
        char value[16] = {};
        const std::uint32_t length = LauncherOption("S3RE_TRACE_LOCAL_VIEW", value, sizeof(value));
        return length > 0 && length < sizeof(value) && std::strcmp(value, "skip") == 0;
    }();
    return skipped;
}

constexpr ByteRange kLocalViewHeader[] = {
    {offsetof(CGameData, local_player), offsetof(CGameData, command_attempts) + 4}};

// The players' net_slot fields, the minimap and the map effects (sorted).
// The map effects (fire, smoke, projectiles, spell sparkles: drawn only)
// depend on what each instance draws: MapEffect::MakeDrawRecord 0x544100,
// called by PrepareDrawData for the effects in view, sets an endless
// effect's duration (-1) to 0 in the world's record, which ExpireSome then
// frees, so the free slots and the cell lists differ too. The simulation
// only adds, expires and removes effects (every caller drops the spawn's
// result), so they don't steer it. Found 2026-12-10: a guest demolishing
// its castle (--give-up-at) sees the destruction effect, the host doesn't.
struct LocalViewRestRanges {
    ByteRange ranges[layout::kPlayers + 2];
    constexpr LocalViewRestRanges() : ranges{} {
        for (std::size_t i = 0; i < layout::kPlayers; ++i) {
            const std::size_t field =
                offsetof(CGameData, players) + i * sizeof(layout::Player) + offsetof(layout::Player, net_slot);
            ranges[i] = {field, field + sizeof(std::int32_t)};
        }
        ranges[layout::kPlayers] = {offsetof(CGameData, minimap),
                                    offsetof(CGameData, minimap) + sizeof(CGameData::minimap)};
        ranges[layout::kPlayers + 1] = {offsetof(CGameData, map_effects),
                                        offsetof(CGameData, map_effects) + sizeof(CGameData::map_effects)};
    }
};
constexpr LocalViewRestRanges kLocalViewRest{};

// Hashes world[begin, begin + size) without the bytes in `skips` (sorted,
// non-overlapping).
std::uint64_t HashSkipping(std::uint64_t hash, const std::uint8_t* world, std::size_t begin, std::size_t size,
                           const ByteRange* skips, std::size_t count) {
    std::size_t position = begin;
    const std::size_t end = begin + size;
    for (std::size_t i = 0; i < count; ++i) {
        const ByteRange& skip = skips[i];
        if (skip.end <= position || skip.begin >= end) {
            continue;
        }
        hash = Hash(hash, world + position, skip.begin - position);
        position = skip.end < end ? skip.end : end;
    }
    return Hash(hash, world + position, end - position);
}

// The skip list in use: `skips`, plus `extras` with --trace-skip-local-view
// (both sorted, merged in order; built once, before any __try).
template <std::size_t N>
struct SkipList {
    ByteRange ranges[N];
    std::size_t count;
};

template <std::size_t N, std::size_t M>
SkipList<N + M> WithLocalView(const ByteRange (&skips)[N], const ByteRange (&extras)[M]) {
    SkipList<N + M> list{};
    const std::size_t extraCount = LocalViewSkipped() ? M : 0;
    std::size_t a = 0;
    std::size_t b = 0;
    std::size_t out = 0;
    while (a < N || b < extraCount) {
        if (b >= extraCount || (a < N && skips[a].begin < extras[b].begin)) {
            list.ranges[out++] = skips[a++];
        } else {
            list.ranges[out++] = extras[b++];
        }
    }
    list.count = out;
    return list;
}

template <std::size_t N>
std::uint64_t HashSkipping(std::uint64_t hash, const std::uint8_t* world, std::size_t begin, std::size_t size,
                           const SkipList<N>& skips) {
    return HashSkipping(hash, world, begin, size, skips.ranges, skips.count);
}

// Hashes `tiles` map tiles, leaving out the per-tile UI bytes.
std::uint64_t HashTiles(std::uint64_t hash, const std::uint8_t* row, std::size_t tiles, bool localView) {
    std::uint8_t buffer[kMapRowBytes];
    std::memcpy(buffer, row, tiles * kTileBytes);
    for (std::size_t tile = 0; tile < tiles; ++tile) {
        std::uint8_t* record = buffer + tile * kTileBytes;
        std::memset(record + kTileSkipBegin, 0, kTileSkipEnd - kTileSkipBegin);
        record[kTileRedrawByte] &= static_cast<std::uint8_t>(~kTileRedrawBit);
        if (localView) {
            record[offsetof(Tile, draw_flags)] = 0;
            record[offsetof(Tile, sight)] = 0;
            std::memset(record + offsetof(Tile, seen_object), 0, sizeof(Tile::seen_object));
        }
    }
    return Hash(hash, buffer, tiles * kTileBytes);
}

// Hashes world[begin, end) like HashSkipping with kRestSkips, but with the
// MapEffect padding bytes zeroed (with --trace-skip-local-view the whole
// table is in the skip list).
template <std::size_t N>
std::uint64_t HashRest(std::uint64_t hash, const std::uint8_t* world, std::size_t begin, std::size_t end,
                       const SkipList<N>& restSkips, bool localView) {
    const std::size_t effectsEnd = kMapEffectsBegin + kMapEffectCount * kMapEffectBytes;
    if (localView || end <= kMapEffectsBegin || begin >= effectsEnd) {
        return HashSkipping(hash, world, begin, end - begin, restSkips);
    }
    // No skip range overlaps the MapEffect array.
    hash = HashSkipping(hash, world, begin, kMapEffectsBegin - begin, restSkips);
    const std::size_t recordsEnd = end < effectsEnd ? end : effectsEnd;
    std::uint8_t record[kMapEffectBytes];
    std::size_t position = kMapEffectsBegin;
    for (; position + kMapEffectBytes <= recordsEnd; position += kMapEffectBytes) {
        std::memcpy(record, world + position, kMapEffectBytes);
        for (const ByteRange& padding : kMapEffectPadding) {
            std::memset(record + padding.begin, 0, padding.end - padding.begin);
        }
        hash = Hash(hash, record, kMapEffectBytes);
    }
    return HashSkipping(hash, world, position, end - position, restSkips);
}

// Must not contain objects with destructors because of __try.
template <std::size_t H, std::size_t R>
bool HashRegionsWith(const std::uint8_t* world, std::uint32_t mapSize, RegionHashes* out,
                     const SkipList<H>& headerSkips, const SkipList<R>& restSkips, bool localView) {
#ifndef S3RE_PORTABLE  // (no such faults to catch there: the world's memory is one block)
    __try
#endif
    {
        // The first word through WorldVtable: the same hash as of the bytes
        // themselves (Hash takes 4-byte words), and no header skip starts at 0.
        const std::size_t headerBytes = ReadableLength(world, kTilesBegin);
        if (headerBytes >= kVtableBytes) {
            const std::uint32_t vtable = WorldVtable(world);
            const std::uint64_t first = Hash(kHashSeed, reinterpret_cast<const std::uint8_t*>(&vtable), 4);
            out->header = HashSkipping(first, world, kVtableBytes, headerBytes - kVtableBytes, headerSkips);
        } else {
            out->header = HashSkipping(kHashSeed, world, 0, headerBytes, headerSkips);
        }

        out->map = kHashSeed;
        if (mapSize > 0 && mapSize <= kMapRowTiles) {
            for (std::uint32_t row = 0; row < mapSize; ++row) {
                const std::uint8_t* rowStart = world + kTilesBegin + row * kMapRowBytes;
                const std::size_t rowBytes = mapSize * kTileBytes;
                out->map = HashTiles(out->map, rowStart, ReadableLength(rowStart, rowBytes) / kTileBytes,
                                     localView);
            }
        }

        const std::size_t restBegin = kTilesEnd;
        out->restBytes = ReadableLength(world + restBegin, kWorldBytes - restBegin);
        out->rest = HashRest(kHashSeed, world, restBegin, restBegin + out->restBytes, restSkips, localView);
        return true;
    }
#ifndef S3RE_PORTABLE
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
#endif
}

bool HashRegions(const std::uint8_t* world, std::uint32_t mapSize, RegionHashes* out) {
    static const auto headerSkips = WithLocalView(kHeaderSkips, kLocalViewHeader);
    static const auto restSkips = WithLocalView(kRestSkips, kLocalViewRest.ranges);
    return HashRegionsWith(world, mapSize, out, headerSkips, restSkips, LocalViewSkipped());
}

}  // namespace

bool DeterminismEnabled() {
    return EnabledState() == 1;
}

void OnLogicStep(const void* logicThread) {
    // (After the end of a run: steps until the window closes would start a new file.)
    if (!DeterminismEnabled() || logicThread == nullptr || tooling::ShutdownRequested()) {
        return;
    }
    ++g_stepsSeen;
    const auto* thread = static_cast<const s3re::game::CLogicThread*>(logicThread);
    const auto* world = reinterpret_cast<const std::uint8_t*>(thread->world);
    if (world == nullptr) {
        return;
    }
    ++g_stepsWithWorld;
    if (!OpenFile()) {
        return;
    }

    const std::uint32_t tick = game::g_gameTick;
    const auto* fields = reinterpret_cast<const CGameData*>(world);
    std::uint16_t random[3];
    std::memcpy(random, fields->random_state, sizeof(random));
    const std::uint32_t mapSize = fields->map_size;

    // A new game (different world, or the tick going backwards) starts a new
    // segment so traces of several games in one session stay comparable.
    if (!g_haveLast || world != g_lastWorld || tick < g_lastTick) {
        ++g_segment;
        std::fprintf(g_file, "# segment %d: mapSize=%u first tick=%u\n", g_segment, mapSize,
                     tick);
        g_lastWorld = world;
        g_haveLast = false;
    }

    const bool changed = !g_haveLast || tick != g_lastTick ||
                         std::memcmp(random, g_lastRandom, sizeof(random)) != 0;
    if (!changed) {
        return;
    }
    const bool newTick = !g_haveLast || tick != g_lastTick;
    g_lastTick = tick;
    std::memcpy(g_lastRandom, random, sizeof(random));
    g_haveLast = true;

    std::fprintf(g_file, "T\t%u\t%u\t%u\t%u\n", tick, random[0], random[1], random[2]);

    if (newTick && IsDumpTick(tick)) {
        DumpWorld(world, tick);
    }

    if (newTick && tick % kHashInterval == 0) {
        if (DumpHeadersEnabled()) {
            AppendHeader(world, tick);
        }
        RegionHashes hashes{};
        if (HashRegions(world, mapSize, &hashes)) {
            std::fprintf(g_file, "H\t%u\t%016llx\t%016llx\t%016llx\t%zu\n", tick, hashes.header,
                         hashes.map, hashes.rest, hashes.restBytes);
        } else {
            std::fprintf(g_file, "# hashing failed at tick %u\n", tick);
        }
        std::fflush(g_file);
    }
}

void CloseDeterminismTrace() {
    if (DeterminismEnabled()) {
        S3RE_LOG("determinism trace: %lu step(s) seen, %lu with a world, %d segment(s)",
                 g_stepsSeen, g_stepsWithWorld, g_segment);
    }
    if (g_file != nullptr) {
        std::fclose(g_file);
        g_file = nullptr;
    }
    if (g_headerFile != nullptr) {
        std::fclose(g_headerFile);
        g_headerFile = nullptr;
    }
}

}  // namespace s3re::trace
