// The world of a new game: every table empty, every player record with its start values. Region names: re/world_layout.md.

#include "game/environment/map_effect_queries.h"
#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <new>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kSyncBlockBytes = 0x1000;  // zeroed from g_syncChecksums up to g_syncRandomHistory

template <typename T>
void Zero(T& field) {
    std::memset(&field, 0, sizeof(field));
}

// A table: its high-water mark cleared, zeroed, its records marked free.
template <typename Mark, typename Record, std::size_t Count, typename Field>
void ResetTable(Mark& highWater, Record (&records)[Count], Field Record::* mark, std::type_identity_t<Field> marker) {
    highWater = 0;
    Zero(records);
    for (Record& record : records) {
        record.*mark = marker;
    }
}

constexpr std::uint8_t kFreeRecord = 0xff;

// 0x4fca7e: the record tables. (The original clears the region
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

// 0x4fcc49.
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

// 0x4fc990: Builds an empty world: every table cleared and its records marked free, the player records set to their
// starting values, the offset, reciprocal and statistics tables computed.
CGameData::CGameData() {
    MapEffects_Construct(&map_effects);
    DebugLog(texts::kInitialisingGlobals);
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

S3RE_METHOD(0x004fc990, CGameData::CGameData);

}  // namespace s3re::game
