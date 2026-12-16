// CGameData::CGameData (0x004fc990): () thiscall, EAX = this; called by
// the logic thread when it creates the world (0x153a128 bytes, operator
// new). Region names: re/world_layout.md.
//
// In order: Win32::CObject::CObject 0x610320; the map effects table
// (MapEffects::MapEffects 0x5442c0 on +0x14d2bc8); the vtable 0x658c18 and
// DebugLog "Initialising globals"; the ring indexes +0x32870/+0x32874
// and +0x366f8/+0x366fc = 0; the globals 0x7dfd2c..0x7dfd64 (eleven of
// them) and 0x7dfd70..0x7dfd7c = 0, 0x730f4c = 1, 0x730f50 = 3;
// BuildOffsetTable 0x516530 and InitReciprocals 0x4a1eb0; then the record
// tables are zeroed (high-water mark first, then the table with rep stos,
// then the loop that marks every record free: byte 0 = 0xff for settlers,
// buildings, areas and trade records, = 0 for the rest, word 0 = 0 for the
// effects; the zeroing loops are redundant but kept as plain stores here);
// the presence maps (two blocks of 0xb400, then a redundant byte loop);
// the statistics, rings, territory claims, player lists, pile claims and
// VictoryConditions (one rep stos each; VictoryConditions 0x77 bytes); the
// pile claims cursor g_pileClaimsCursor = 0; scalars +0x2d264 = 0,
// +0x2d278 = 1, byte +0x2d250 = 0, +0x2d274 = 0; the 20 player records
// zeroed, then per player: +0x1195d7c[p] = 0, +0x00 = 0, +0x18 = 0, +0x1c
// = -1, +0x80 = 0x80, +0x8c, +0x90, +0xb8..+0xd8 = 0, +0x84 = 0xffff,
// SetPromotionCost(p) 0x508450, +0x20..+0x7f = 0, +0x94..+0xb3 = 1, byte
// +0x124 = 0, +0x128 = 0; the notification tables (redundant loops);
// +0x2d308, +0x2d304, the UI feedback count +0x15394ac = 0, byte +0x15394b0
// = 0; the statistics history +0x38 (0x2d000 bytes) and +0x2d244 = 0;
// InitStatisticsKernel 0x4ff4c0; g_unk7deb4c = 0 and the 0x1000 bytes from
// g_syncChecksums 0x7deb58 (the checksum table and what follows it, up to
// g_syncRandomHistory) = 0.
//
// Evidence: in-process test on two full-size worlds (callees stubbed). No
// emulator spec: the function writes the whole 22 MB world, which the
// emulator's per-byte write tracking can't hold; every game start runs it,
// so the whole-game checks cover it.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/world.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// logic/commands/command_helpers.cpp
// environment/map_effect_queries.cpp
layout::MapEffectTable* __fastcall MapEffects_Construct(layout::MapEffectTable* self, void*);
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);  // framework/win32_classes.cpp

namespace {

constexpr std::uintptr_t kObjectConstruct = 0x00610320;    // Win32::CObject::CObject
constexpr std::uintptr_t kMapEffectsConstruct = 0x005442c0;
constexpr std::uintptr_t kBuildOffsetTable = 0x00516530;
constexpr std::uintptr_t kInitReciprocals = 0x004a1eb0;
constexpr std::uintptr_t kSetPromotionCost = 0x00508450;   // (player)
constexpr std::uintptr_t kInitStatisticsKernel = 0x004ff4c0;

constexpr std::size_t kSyncBlockBytes = 0x1000;    // zeroed from g_syncChecksums up to g_syncRandomHistory

template <typename T>
void Zero(T& field) {
    std::memset(&field, 0, sizeof(field));
}

// Byte 0 of every record: the "free" marker.
template <typename Record>
void MarkRecords(Record* records, std::size_t count, std::uint8_t marker) {
    for (std::size_t r = 0; r < count; ++r) {
        *reinterpret_cast<std::uint8_t*>(&records[r]) = marker;
    }
}

// A table: its high-water mark cleared, zeroed, its records marked free.
template <typename Mark, typename Record, std::size_t Count>
void ResetTable(Mark& highWater, Record (&records)[Count], std::uint8_t marker) {
    highWater = 0;
    Zero(records);
    MarkRecords(records, Count, marker);
}

constexpr std::uint8_t kFreeRecord = 0xff;

// 0x4fca7e..0x4fcbdb: the record tables. (The original clears the region
// ids and the 4096- and 8192-id tables twice, and the presence maps once
// more byte by byte.)
void ResetRecordTables(CGameData* world) {
    world->timer_high_water = 0;
    Zero(world->timers);
    for (layout::Timer& timer : world->timers) {
        timer.type = 0;
    }
    ResetTable(world->settler_high_water, world->settlers, kFreeRecord);
    ResetTable(world->building_high_water, world->buildings, kFreeRecord);
    Zero(world->walk_region_used);
    ResetTable(world->walk_region_high_water, world->areas, kFreeRecord);
    world->area_high_water = 0;
    Zero(world->ids4096_used);
    world->ids4096_high_water = 0;
    Zero(world->wide_region_used);
    ResetTable(world->wide_region_high_water, world->trades, kFreeRecord);
    world->trade_high_water = 0;
    ResetTable(world->pile_high_water, world->piles, 0);
    Zero(world->site_cache);
    ResetTable(world->reveal_point_high_water, world->reveal_points, 0);
    Zero(world->warmap_a);
    Zero(world->warmap_b);
}

// 0x4fcc49..0x4fcce3.
void ClearMapAndRings(CGameData* world) {
    Zero(world->tiles);
    Zero(world->pending_events);
    Zero(world->events);
    Zero(world->notifications);
    Zero(world->notification_timers);
    Zero(world->territory_scratch);
    Zero(world->player_races);
    Zero(world->minimap);
    Zero(world->active_settlers);
}

void ResetPlayer(CGameData* world, std::uint32_t p) {
    layout::Player& player = world->players[p];
    world->per_player_1195d7c[p] = 0;
    player.active = 0;
    player.town_placed = 0;
    player.net_slot = -1;
    player.soldier_strength = 0x80;
    player.mana = 0;
    player.mana_total = 0;
    Zero(player.soldier_levels);
    player.population = 0;
    player.population_limit = 0;
    player.population_limit_base = 0;
    player.carriers = 0;
    player.surplus_carriers = 0;
    player.surplus_carriers_marked = 0;
    player.site_stamp = 0xffff;
    world->SetPromotionCost(p);
    Zero(player.settler_lists);
    for (std::int32_t& mana : player.spell_mana) {
        mana = 1;
    }
    player.map_revealed = 0;
    player.map_revealed_tick = 0;
}

}  // namespace

using GameDataConstructFn = CGameData*(__fastcall*)(CGameData* self, void* edx);

// Purpose: Builds an empty world: every table cleared and its records
// marked free, the player records set to their starting values, the
// offset, reciprocal and statistics tables computed.
CGameData* __fastcall CGameData_Construct(CGameData* self, void*) {
    reinterpret_cast<framework::CObject*>(self)->Construct();
    S3RE_CALL(kMapEffectsConstruct, MapEffects_Construct)(
        &self->map_effects, nullptr);
    self->vtable = vtables::kCGameData;
    GameDebugLog(texts::kInitialisingGlobals);
    self->pending_event_index = {0, 0};
    self->event_index = {0, 0};
    g_stepCountdown = 0;
    g_fastForwarding = 0;
    g_dragSelecting = 0;
    g_lastMouseX = 0;
    g_lastMouseY = 0;
    g_logicStartState = 0;
    g_gameTick = 0;
    g_lastDrawnTick = 0;
    g_hitAreaReadCount = 0;
    g_hitAreaDrawCount = 0;
    g_hitAreaReadHalf = 0;
    g_unk730f4c = 1;
    g_rightDownTime = 0;
    g_unk7dfd74 = 0;
    g_unk7dfd78 = 0;
    g_unk7dfd7c = 0;
    g_unk730f50 = 3;
    self->BuildOffsetTable();
    self->InitReciprocals();
    ResetRecordTables(self);
    ClearMapAndRings(self);
    Zero(self->victory_conditions);
    Zero(self->pile_claims);
    g_pileClaimsCursor = 0;
    self->redraw = 0;
    self->minimap_ready = 1;
    self->counters_disabled = 0;
    self->random_map_symmetry = 0;
    std::memset(&self->players[0], 0, sizeof(self->players));
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        ResetPlayer(self, p);
    }
    self->tutorial_step = 0;
    self->tutorial_wait = 0;
    self->ui_feedback_count = 0;
    self->flag15394b0 = 0;
    Zero(self->statistics);
    self->chart_selection = 0;
    self->InitStatisticsKernel();
    g_unk7deb4c = 0;
    std::memset(&g_syncChecksums.get(), 0, kSyncBlockBytes);
    return self;
}

S3RE_HOOK(0x004fc990, CGameData_Construct, GameDataConstructFn, Original_CGameData_Construct, CGameData_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: two full-size worlds with the same random bytes; the callees are
// recording stubs (SetPromotionCost writes a random field of the player,
// which the zeroing after it must overwrite in both); the globals the
// constructor writes are saved and restored. Compared: the whole worlds,
// the globals, the calls, the DebugLog calls, EAX (as world-relative).
// ---------------------------------------------------------------------------

namespace {

struct GlobalsSnapshot {
    std::uint32_t values[20];
    std::vector<std::uint8_t> sync;
    std::uint16_t cursor;
    bool operator==(const GlobalsSnapshot& o) const {
        return std::memcmp(values, o.values, sizeof(values)) == 0 && sync == o.sync && cursor == o.cursor;
    }
};

GlobalsSnapshot TakeGlobals() {
    GlobalsSnapshot s{};
    const std::uint32_t v[] = {g_stepCountdown, static_cast<std::uint32_t>(g_fastForwarding.get()),
                               static_cast<std::uint32_t>(g_dragSelecting.get()), static_cast<std::uint32_t>(g_lastMouseX.get()),
                               static_cast<std::uint32_t>(g_lastMouseY.get()), g_logicStartState, g_gameTick, g_lastDrawnTick,
                               static_cast<std::uint32_t>(g_hitAreaReadCount.get()), static_cast<std::uint32_t>(g_hitAreaDrawCount.get()),
                               static_cast<std::uint32_t>(g_hitAreaReadHalf.get()), static_cast<std::uint32_t>(g_unk730f4c.get()),
                               static_cast<std::uint32_t>(g_rightDownTime.get()), static_cast<std::uint32_t>(g_unk7dfd74.get()),
                               static_cast<std::uint32_t>(g_unk7dfd78.get()), static_cast<std::uint32_t>(g_unk7dfd7c.get()),
                               static_cast<std::uint32_t>(g_unk730f50.get()), static_cast<std::uint32_t>(g_unk7deb4c.get()), 0, 0};
    std::memcpy(s.values, v, sizeof(v));
    s.sync.resize(kSyncBlockBytes);
    std::memcpy(s.sync.data(), &g_syncChecksums.get(), kSyncBlockBytes);
    s.cursor = g_pileClaimsCursor;
    return s;
}

void RestoreGlobals(const GlobalsSnapshot& s) {
    g_stepCountdown = s.values[0];
    g_fastForwarding = static_cast<std::int32_t>(s.values[1]);
    g_dragSelecting = static_cast<std::int32_t>(s.values[2]);
    g_lastMouseX = static_cast<std::int32_t>(s.values[3]);
    g_lastMouseY = static_cast<std::int32_t>(s.values[4]);
    g_logicStartState = s.values[5];
    g_gameTick = s.values[6];
    g_lastDrawnTick = s.values[7];
    g_hitAreaReadCount = static_cast<std::int32_t>(s.values[8]);
    g_hitAreaDrawCount = static_cast<std::int32_t>(s.values[9]);
    g_hitAreaReadHalf = static_cast<std::int32_t>(s.values[10]);
    g_unk730f4c = static_cast<std::int32_t>(s.values[11]);
    g_rightDownTime = static_cast<std::int32_t>(s.values[12]);
    g_unk7dfd74 = static_cast<std::int32_t>(s.values[13]);
    g_unk7dfd78 = static_cast<std::int32_t>(s.values[14]);
    g_unk7dfd7c = static_cast<std::int32_t>(s.values[15]);
    g_unk730f50 = static_cast<std::int32_t>(s.values[16]);
    g_unk7deb4c = static_cast<std::int32_t>(s.values[17]);
    std::memcpy(&g_syncChecksums.get(), s.sync.data(), kSyncBlockBytes);
    g_pileClaimsCursor = s.cursor;
}

struct Outcome {
    std::uint32_t eax;
    GlobalsSnapshot globals;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
};

Outcome Run(GameDataConstructFn f, CGameData* world, const GlobalsSnapshot& start, std::uint64_t seed) {
    RestoreGlobals(start);
    Outcome out;
    test::Rng rng(seed);
    test::CalleeStubs stubs;
    stubs.SetWorld(world);
    stubs.Install<0, kObjectConstruct>();
    stubs.Install<0, kMapEffectsConstruct>();
    stubs.Install<0, kBuildOffsetTable>();
    stubs.Install<0, kInitReciprocals>();
    stubs.Install<0, kInitStatisticsKernel>();
    stubs.Install<1, kSetPromotionCost>([&rng](CGameData* w, std::uint32_t, const std::uint32_t* args) {
        // A write into the part of the player record the constructor zeroes next.
        auto* bytes = reinterpret_cast<std::uint8_t*>(&w->players[args[0] % layout::kPlayers]);
        bytes[0x20 + rng.Below(0x60)] = static_cast<std::uint8_t>(rng.Next32());
        return 0u;
    });
    DebugLogRecorder logs;
    out.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(f(world, nullptr)) -
                                         reinterpret_cast<std::uintptr_t>(world));
    out.logs = logs.Take();
    out.calls = stubs.Take();
    out.globals = TakeGlobals();
    return out;
}

void CompareConstruct(test::Context& ctx, GameDataConstructFn candidate, int cases) {
    const GlobalsSnapshot saved = TakeGlobals();
    for (int i = 0; i < cases; ++i) {
        test::WorldPair worlds(ctx, sizeof(CGameData));
        GlobalsSnapshot start = saved;
        for (std::uint32_t& v : start.values) {
            v = ctx.rng().Next32();
        }
        ctx.rng().Fill(start.sync.data(), start.sync.size());
        start.cursor = static_cast<std::uint16_t>(ctx.rng().Next32());
        const std::uint64_t seed = ctx.rng().Next64();
        const Outcome expected = Run(Original_CGameData_Construct, worlds.original(), start, seed);
        const Outcome actual = Run(candidate, worlds.ours(), start, seed);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same &= S3RE_EXPECT(expected.globals == actual.globals);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.logs == actual.logs);
        same &= worlds.Same(ctx, 0, sizeof(CGameData));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
    RestoreGlobals(saved);
}

// Wrong: the buildings' free marker is left out.
CGameData* __fastcall WrongConstruct(CGameData* self, void* edx) {
    CGameData* result = CGameData_Construct(self, edx);
    self->buildings[0].owner = 0;
    return result;
}

}  // namespace

S3RE_TEST(CGameData_Construct_MatchesOriginal) {
    CompareConstruct(ctx, &CGameData_Construct, 3);
}

S3RE_TEST(CGameData_Construct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareConstruct(probe, &WrongConstruct, 1);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
