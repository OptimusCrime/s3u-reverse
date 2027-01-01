// Loading a savegame (its chunks: savegame_chunks.h and re/file_formats.md, "Savegame chunks"; saving: save_game.cpp).
// The menus have opened the file.
// Quirks kept: the copies trust the chunks' counts and sizes; the events chunk 2/1 fills only 12,000 of the event
// ring's 16,000 bytes.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstring>

namespace s3re::game {

using fileformats::CMapFile;
using fileformats::SaveChunk;

namespace {

// The drawn camera position after loading: far off, so the next frame
// redraws everything (0x508fd9).
constexpr std::int32_t kCameraNotDrawn = 10000000;
constexpr std::uint32_t kMinimapCycleAfterLoad = 63;
constexpr std::int32_t kDefaultObjectiveTimeout = 60;
constexpr std::uint32_t kAreaCount = 4096;
constexpr std::uint8_t kFreeArea = 0xff;

template <typename Chunk>
const Chunk* GetChunk(CMapFile* file, SaveChunk type, std::uint32_t subIndex = 0) {
    return static_cast<const Chunk*>(file->GetChunk(static_cast<std::uint32_t>(type), subIndex));
}

void ReleaseChunk(CMapFile* file, SaveChunk type, std::uint32_t subIndex = 0) {
    file->ReleaseChunk(static_cast<std::uint32_t>(type), subIndex);
}

// Copies `bytes` from a chunk into a world field.
void CopyFrom(void* target, const void* source, std::uint32_t bytes) { std::memcpy(target, source, bytes); }

// A table chunk's records 0..high water (high water + 1 records).
std::uint32_t TableBytes(std::uint32_t highWater, std::uint32_t recordSize) { return (highWater + 1) * recordSize; }

// Chunk 1, "general" (0x508fd1).
void LoadGeneral(CGameData* world, CMapFile* file) {
    const auto* general = GetChunk<fileformats::SaveGeneralChunk>(file, SaveChunk::General);
    world->camera_drawn_x = kCameraNotDrawn;
    world->camera_drawn_y = kCameraNotDrawn;
    world->camera_x = general->camera_x;
    world->camera_y = general->camera_y;
    world->map_size = general->map_size;
    world->random_state[0] = general->random_state[0];
    world->random_state[1] = general->random_state[1];
    world->random_state[2] = general->random_state[2];
    world->economy_phase = general->economy_phase;
    world->fog_cycle = general->fog_cycle;
    world->minimap_cycle = kMinimapCycleAfterLoad;
    g_lastDrawnTick = general->last_drawn_tick;
    g_gameTick = general->game_tick;
    // The player info table (0x50909d).
    PlayerInfo* info = &g_playerInfo[0];
    for (const fileformats::SavedPlayerInfo& saved : general->players) {
        info->unk00 = saved.unk00;
        info->rank = saved.rank;
        info->name = saved.name;
        std::memcpy(info->stats.words(), saved.fields, sizeof(info->stats));
        ++info;
    }
    g_activePlayerCount = general->active_players;
    g_gameOutcome = general->game_outcome;
    g_campaignMission = general->mission_minus_one + 1;
    world->tutorial_wait = general->tutorial_wait;
    world->tutorial_step = general->tutorial_step;
    world->warmap_max_player = general->warmap_max_player;
    ReleaseChunk(file, SaveChunk::General);
}

// Chunks 2/0 (pending events) and 2/1 (events) (0x50917a).
void LoadEvents(CGameData* world, CMapFile* file) {
    const auto* pending = GetChunk<fileformats::SaveEventsChunk>(file, SaveChunk::Events, 0);
    world->pending_event_index.read = pending->read;
    world->pending_event_index.write = pending->write;
    CopyFrom(world->pending_events, pending->records, fileformats::kSavedEventBytes);
    ReleaseChunk(file, SaveChunk::Events, 0);
    const auto* events = GetChunk<fileformats::SaveEventsChunk>(file, SaveChunk::Events, 1);
    world->event_index.read = events->read;
    world->event_index.write = events->write;
    // Only 750 of the 1000 events (the original copies 3000 dwords).
    CopyFrom(world->events, events->records, fileformats::kSavedEventBytes);
    ReleaseChunk(file, SaveChunk::Events, 1);
}

// One chunk per tile row (the map size is re-read each row, as the original does) (0x50920e).
void LoadTiles(CGameData* world, CMapFile* file) {
    for (std::int32_t row = 0; row < static_cast<std::int32_t>(world->map_size); ++row) {
        const auto* chunk =
            GetChunk<fileformats::SaveDataChunk>(file, SaveChunk::TileRow, static_cast<std::uint32_t>(row));
        CopyFrom(world->tiles[row], chunk->data, world->map_size * sizeof(layout::Tile));
        ReleaseChunk(file, SaveChunk::TileRow, static_cast<std::uint32_t>(row));
    }
}

// Chunk 4, "sectors" (0x509293).
void LoadSectors(CGameData* world, CMapFile* file) {
    const auto* sectors = GetChunk<fileformats::SaveSectorsChunk>(file, SaveChunk::Sectors);
    world->walk_region_high_water = sectors->walk_region_high_water;
    world->area_high_water = sectors->area_high_water;
    world->water_body_high_water = sectors->water_body_high_water;
    world->wide_region_high_water = sectors->wide_region_high_water;
    CopyFrom(world->walk_region_used, sectors->walk_region_used, sizeof(sectors->walk_region_used));
    CopyFrom(world->water_body_used, sectors->water_body_used, sizeof(sectors->water_body_used));
    CopyFrom(world->wide_region_used, sectors->wide_region_used, sizeof(sectors->wide_region_used));
    CopyFrom(world->areas, sectors->areas, TableBytes(world->area_high_water, sizeof(layout::Area)));
    ReleaseChunk(file, SaveChunk::Sectors);
}

// Chunk 6, "player" (0x50935f).
void LoadPlayers(CGameData* world, CMapFile* file) {
    const auto* players = GetChunk<fileformats::SavePlayerChunk>(file, SaveChunk::Player);
    world->local_player = players->local_player;
    CopyFrom(world->player_races, players->player_races, sizeof(players->player_races));
    static_assert(sizeof(players->players) == sizeof(world->players));
    CopyFrom(world->players, players->players, sizeof(players->players));
    ReleaseChunk(file, SaveChunk::Player);
}

// Chunks 7, 8, 9, 13, 14: a table's high-water mark and its records.
template <typename Record>
void LoadTable(CMapFile* file, SaveChunk type, std::uint32_t& highWater, Record* records) {
    const auto* table = GetChunk<fileformats::SaveTableChunk>(file, type);
    highWater = table->high_water;
    CopyFrom(records, table->records, TableBytes(highWater, sizeof(Record)));
    ReleaseChunk(file, type);
}

// Chunk 10, "diggertab" (0x5094a7).
void LoadDiggerTab(CGameData* world, CMapFile* file) {
    const auto* digger = GetChunk<fileformats::SaveDiggerTabChunk>(file, SaveChunk::DiggerTab);
    static_assert(sizeof(digger->digger_footprints) == sizeof(world->digger_footprints));
    static_assert(sizeof(digger->site_cache) == sizeof(world->site_cache));
    CopyFrom(world->digger_footprints[0], digger->digger_footprints[0], sizeof(digger->digger_footprints[0]));
    CopyFrom(world->digger_footprints[1], digger->digger_footprints[1], sizeof(digger->digger_footprints[1]));
    CopyFrom(world->site_cache, digger->site_cache, sizeof(digger->site_cache));
    ReleaseChunk(file, SaveChunk::DiggerTab);
}

// Chunks 11 (minimap) and 12, "activesettlers" (0x509507).
void LoadMinimapAndLists(CGameData* world, CMapFile* file) {
    const auto* minimap = GetChunk<fileformats::SaveDataChunk>(file, SaveChunk::Minimap);
    CopyFrom(world->minimap, minimap->data, sizeof(world->minimap));
    ReleaseChunk(file, SaveChunk::Minimap);
    const auto* lists = GetChunk<fileformats::SaveActiveSettlersChunk>(file, SaveChunk::ActiveSettlers);
    static_assert(sizeof(lists->active_settlers) == sizeof(world->active_settlers));
    static_assert(sizeof(lists->active_settler_counts) == sizeof(world->active_settler_counts));
    CopyFrom(world->active_settlers, lists->active_settlers, sizeof(lists->active_settlers));
    CopyFrom(world->active_settler_counts, lists->active_settler_counts, sizeof(lists->active_settler_counts));
    ReleaseChunk(file, SaveChunk::ActiveSettlers);
}

// Chunks 15, "messages", and 16, "warmap" (0x509618).
void LoadMessagesAndWarMap(CGameData* world, CMapFile* file) {
    const auto* messages = GetChunk<fileformats::SaveMessagesChunk>(file, SaveChunk::Messages);
    static_assert(sizeof(messages->notifications) == sizeof(world->notifications));
    static_assert(sizeof(messages->notification_timers) == sizeof(world->notification_timers));
    CopyFrom(world->notifications, messages->notifications, sizeof(messages->notifications));
    CopyFrom(world->notification_timers, messages->notification_timers, sizeof(messages->notification_timers));
    ReleaseChunk(file, SaveChunk::Messages);
    const auto* warMap = GetChunk<fileformats::SaveWarMapChunk>(file, SaveChunk::WarMap);
    static_assert(sizeof(warMap->warmap_a) == sizeof(world->warmap_a));
    CopyFrom(world->warmap_a, warMap->warmap_a, sizeof(warMap->warmap_a));
    CopyFrom(world->warmap_b, warMap->warmap_b, sizeof(warMap->warmap_b));
    ReleaseChunk(file, SaveChunk::WarMap);
}

// The chunks newer savegames have, or their defaults (0x5096b4).
void LoadVersionedChunks(CGameData* world, CMapFile* file, std::int32_t version) {
    constexpr std::uint32_t kColourEntries = 20;
    if (version >= fileformats::kVersionVictoryAndColours) {
        DebugLog(texts::kLoadingVictoryConditions);
        const auto* victory = GetChunk<fileformats::SaveDataChunk>(file, SaveChunk::VictoryConditions);
        CopyFrom(&world->victory_conditions, victory->data, sizeof(world->victory_conditions));
        ReleaseChunk(file, SaveChunk::VictoryConditions);
        DebugLog(texts::kLoadingPlayerColors);
        const auto* colours = GetChunk<fileformats::SaveDataChunk>(file, SaveChunk::PlayerColours);
        // The file holds only 16 of the 20 entries (its size counts the chunk's header too), so the original
        // reads four entries past the chunk's buffer; there are at most 16 real ones. Only what is there is read.
        constexpr std::uint32_t kReadEntries = 16;
        CopyFrom(&g_playerColourIndex[0], colours->data, kReadEntries * sizeof(std::uint16_t));
        if (world->victory_conditions.protect_players != 0) {
            g_victoryProtectActive = 1;
        }
        ReleaseChunk(file, SaveChunk::PlayerColours);
    } else {
        DebugLog(texts::kClearingPlayerColors);
        for (std::uint32_t i = 0; i < kColourEntries; ++i) {
            g_playerColourIndex[i] = static_cast<std::uint16_t>(i);
        }
    }

    if (version >= fileformats::kVersionProdStat) {
        DebugLog(texts::kLoadingProdStat);
        static_assert(sizeof(world->statistics) == 0x2d000);
        const auto* prodStat = GetChunk<fileformats::SaveDataChunk>(file, SaveChunk::ProdStat);
        CopyFrom(world->statistics, prodStat->data, sizeof(world->statistics));
        ReleaseChunk(file, SaveChunk::ProdStat);
    } else {
        DebugLog(texts::kClearingProdStat);
        std::memset(world->statistics, 0, sizeof(world->statistics));
    }

    // objectives_enabled and the 7 objective ids.
    static_assert(offsetof(CGameData, objectives) == offsetof(CGameData, objectives_enabled) + 1);
    constexpr std::uint32_t kObjectiveBytes = 1 + sizeof(world->objectives);
    if (version >= fileformats::kVersionNewGameObjective) {
        DebugLog(texts::kLoadingObjective);
        const auto* objective = GetChunk<fileformats::SaveObjectiveChunk>(file, SaveChunk::NewGameObjective);
        CopyFrom(&world->objectives_enabled, objective->objectives, kObjectiveBytes);
        ReleaseChunk(file, SaveChunk::NewGameObjective);
    } else {
        DebugLog(texts::kClearingObjective);
        std::memset(&world->objectives_enabled, 0, kObjectiveBytes);
    }

    if (version >= fileformats::kVersionObjectiveTimeout) {
        DebugLog(texts::kLoadingObjectiveTimeout);
        const auto* timeout = GetChunk<fileformats::SaveTimeoutChunk>(file, SaveChunk::NewGameObjectiveTimeout);
        world->objective_timeout = timeout->objective_timeout;
        ReleaseChunk(file, SaveChunk::NewGameObjectiveTimeout);
    } else {
        DebugLog(texts::kClearingObjectiveTimeout);
        world->objective_timeout = kDefaultObjectiveTimeout;
    }

    if (version < fileformats::kVersionPlayerUnk008) {
        for (layout::Player& player : world->players) {
            player.flags = 0;
        }
    }
}

// Every economy sector that no tile of the map refers to is freed ("LOAD: Dropped eco %i" when it still had a player)
// (0x5098c7).
void DropUnusedSectors(CGameData* world) {
    std::uint8_t used[kAreaCount] = {};
    const std::int32_t size = static_cast<std::int32_t>(world->map_size);
    for (std::int32_t x = 0; x < size; ++x) {
        for (std::int32_t y = 0; y < size; ++y) {
            const std::uint16_t area = world->tiles[x][y].area;
            if (area != 0 && area < kAreaCount) {
                used[area] = 1;
            }
        }
    }
    for (std::uint32_t area = 0; area < kAreaCount; ++area) {
        if (used[area] != 0) {
            continue;
        }
        if (world->areas[area].player != kFreeArea) {
            DebugLog(texts::kDroppedEco, area);
        }
        world->areas[area].player = kFreeArea;
    }
}

}  // namespace

// Loads a savegame: copies its chunks back into the world and the game's globals, so the game continues where it was
// saved. Older savegames get defaults for what they don't have; before version 0x89 Player +8 is cleared. The castle
// tiles are unblocked and economy sectors no tile refers to freed.
void CLogicThread::LoadSaveGame(CMapFile* file) {
    const auto* header = GetChunk<fileformats::SaveHeaderChunk>(file, SaveChunk::Header);
    LoadGeneral(this->world.get(), file);
    LoadEvents(this->world.get(), file);
    LoadTiles(this->world.get(), file);
    LoadSectors(this->world.get(), file);
    LoadPlayers(this->world.get(), file);
    CGameData* world = this->world.get();
    LoadTable(file, SaveChunk::Settlers, world->settler_high_water, world->settlers);
    LoadTable(file, SaveChunk::Buildings, world->building_high_water, world->buildings);
    LoadTable(file, SaveChunk::Piles, world->pile_high_water, world->piles);
    LoadDiggerTab(world, file);
    LoadMinimapAndLists(world, file);
    LoadTable(file, SaveChunk::Trade, world->trade_high_water, world->trades);
    LoadTable(file, SaveChunk::Timer, world->timer_high_water, world->timers);
    LoadMessagesAndWarMap(world, file);

    DebugLog(texts::kSavefileVersion, header->version);
    LoadVersionedChunks(world, file, header->version);
    world->UnblockCastleTiles();
    DropUnusedSectors(world);
    world->minimap_ready = 1;
}

S3RE_METHOD(0x00508fa0, CLogicThread::LoadSaveGame);

}  // namespace s3re::game
