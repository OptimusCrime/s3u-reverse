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
#include "msvc6/virtual_class.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <new>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// logic/commands/command_helpers.cpp
// environment/map_effect_queries.cpp
layout::MapEffectTable* __fastcall MapEffects_Construct(layout::MapEffectTable* self, void*);

namespace {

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

// A table: its high-water mark cleared, zeroed, its records marked free.
template <typename Mark, typename Record, std::size_t Count, typename Field>
void ResetTable(Mark& highWater, Record (&records)[Count], Field Record::*mark, std::type_identity_t<Field> marker) {
    highWater = 0;
    Zero(records);
    for (Record& record : records) {
        record.*mark = marker;
    }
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
    ResetTable(world->settler_high_water, world->settlers, &layout::Settler::owner, kFreeRecord);
    ResetTable(world->building_high_water, world->buildings, &layout::Building::owner, kFreeRecord);
    Zero(world->walk_region_used);
    ResetTable(world->walk_region_high_water, world->areas, &layout::Area::player, kFreeRecord);
    world->area_high_water = 0;
    Zero(world->ids4096_used);
    world->ids4096_high_water = 0;
    Zero(world->wide_region_used);
    ResetTable(world->wide_region_high_water, world->trades, &layout::Trade::kind, kFreeRecord);
    world->trade_high_water = 0;
    ResetTable(world->pile_high_water, world->piles, &layout::Pile::good, Good::Nothing);
    Zero(world->site_cache);
    ResetTable(world->reveal_point_high_water, world->reveal_points, &layout::RevealPoint::active, 0);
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

CGameData::CGameData() {
    S3RE_ORIGINAL_VTABLE(this, kCGameData);
    S3RE_CALL(kMapEffectsConstruct, MapEffects_Construct)(&map_effects, nullptr);
    GameDebugLog(texts::kInitialisingGlobals);
    pending_event_index = {0, 0};
    event_index = {0, 0};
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
    BuildOffsetTable();
    InitReciprocals();
    ResetRecordTables(this);
    ClearMapAndRings(this);
    Zero(victory_conditions);
    Zero(pile_claims);
    g_pileClaimsCursor = 0;
    redraw = 0;
    minimap_ready = 1;
    counters_disabled = 0;
    random_map_symmetry = 0;
    std::memset(&players[0], 0, sizeof(players));
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        ResetPlayer(this, p);
    }
    tutorial_step = 0;
    tutorial_wait = 0;
    ui_feedback_count = 0;
    flag15394b0 = 0;
    Zero(statistics);
    chart_selection = 0;
    InitStatisticsKernel();
    g_unk7deb4c = 0;
    std::memset(&g_syncChecksums.get(), 0, kSyncBlockBytes);
}

// Purpose: Builds an empty world: every table cleared and its records
// marked free, the player records set to their starting values, the
// offset, reciprocal and statistics tables computed.
CGameData* __fastcall CGameData_Construct(CGameData* self, void*) {
    return ::new (self) CGameData();
}

using GameDataConstructFn = decltype(&CGameData_Construct);
S3RE_HOOK(0x004fc990, CGameData_Construct, GameDataConstructFn, Original_CGameData_Construct, CGameData_Construct);

}  // namespace s3re::game
