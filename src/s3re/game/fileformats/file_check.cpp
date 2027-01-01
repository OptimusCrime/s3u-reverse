// Ours, without a counterpart in the original (file_check.h). Chunks are looked at without putting them into the file's
// cache, which would draw from rand() (containers/dictionary.h).

#include "game/fileformats/file_check.h"

#include "game/ai/ai_layout.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/layout.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <type_traits>
#include <vector>

namespace s3re::game::fileformats {

namespace {

constexpr std::uint32_t kMaxMapSize = 768;  // the world's tiles in one direction
constexpr std::uint32_t kMaxPlayers = 20;
constexpr std::uint32_t kPreviewWidth = 256;  // (a preview of another width is not drawn)

// The chunks of a map (re/file_formats.md, "Map chunks").
constexpr std::uint32_t kMapInfo = 1;
constexpr std::uint32_t kMapSlots = 2;
constexpr std::uint32_t kTeamSetup = 3;
constexpr std::uint32_t kPreview = 4;
constexpr std::uint32_t kRandomMap = 5;
constexpr std::uint32_t kLandscape = 6;
constexpr std::uint32_t kSettlers = 7;
constexpr std::uint32_t kBuildings = 8;
constexpr std::uint32_t kPiles = 9;
constexpr std::uint32_t kVictoryConditions = 10;

class Chunks {
public:
    explicit Chunks(CMapFile& file) : file_(file), sizes_(file.ChunkSizes()) {}

    bool Has(std::uint32_t type, std::uint32_t subIndex = 0) const { return sizes_.contains(ChunkKey(type, subIndex)); }
    // (64 bits: the sizes worked out from a damaged file's counts may be huge.)
    bool HasBytes(std::uint32_t type, std::uint32_t subIndex, std::uint64_t size) const {
        const auto found = sizes_.find(ChunkKey(type, subIndex));
        return found != sizes_.end() && found->second >= size;
    }
    bool HasBytes(SaveChunk type, std::uint64_t size) const {
        return HasBytes(static_cast<std::uint32_t>(type), 0, size);
    }
    // The number at `offset` of a chunk that is long enough for it.
    std::uint32_t Number(std::uint32_t type, std::size_t offset) const {
        const std::vector<std::uint8_t> chunk = file_.CopyOfChunk(type, 0);
        std::uint32_t value = 0;
        if (chunk.size() >= offset + sizeof(value)) {
            std::memcpy(&value, chunk.data() + offset, sizeof(value));
        }
        return value;
    }
    std::uint32_t Number(SaveChunk type, std::size_t offset) const {
        return Number(static_cast<std::uint32_t>(type), offset);
    }

private:
    CMapFile& file_;
    std::map<std::uint32_t, std::uint32_t> sizes_;
};

// A list of a map, if it is there: a count, then the records.
bool ListFits(const Chunks& chunks, std::uint32_t type, std::uint32_t recordBytes) {
    constexpr std::uint32_t kRecords = offsetof(SaveTableChunk, records);
    return !chunks.Has(type) ||
           (chunks.HasBytes(type, 0, kRecords) &&
            chunks.HasBytes(type, 0, kRecords + std::uint64_t{chunks.Number(type, sizeof(ChunkHeader))} * recordBytes));
}

bool LandscapeFits(const Chunks& chunks) {
    constexpr std::uint32_t kRecords = offsetof(SaveTableChunk, records);
    constexpr std::uint32_t kTileBytes = 6;
    const std::uint32_t size = chunks.Number(kLandscape, sizeof(ChunkHeader));
    return size > 0 && size <= kMaxMapSize &&
           chunks.HasBytes(kLandscape, 0, kRecords + std::uint64_t{size} * size * kTileBytes);
}

// A table of a savegame: the last used number, then the records 0 to that one.
template <typename Table>
bool TableFits(const Chunks& chunks, SaveChunk type) {
    constexpr std::uint32_t kRecords = offsetof(SaveTableChunk, records);
    const std::uint32_t last = chunks.Number(type, offsetof(SaveTableChunk, high_water));
    return last < std::extent_v<Table> &&
           chunks.HasBytes(type, kRecords + (std::uint64_t{last} + 1) * sizeof(std::remove_extent_t<Table>));
}

bool TilesFit(const Chunks& chunks) {
    const std::uint32_t size = chunks.Number(SaveChunk::General, offsetof(SaveGeneralChunk, map_size));
    if (size == 0 || size > kMaxMapSize) {
        return false;
    }
    for (std::uint32_t row = 0; row < size; ++row) {
        if (!chunks.HasBytes(static_cast<std::uint32_t>(SaveChunk::TileRow), row,
                             sizeof(ChunkHeader) + size * sizeof(layout::Tile))) {
            return false;
        }
    }
    return true;
}

bool SectorsFit(const Chunks& chunks) {
    using Areas = decltype(CGameData::areas);
    const std::uint32_t last = chunks.Number(SaveChunk::Sectors, offsetof(SaveSectorsChunk, area_high_water));
    return last < std::extent_v<Areas> &&
           chunks.HasBytes(SaveChunk::Sectors,
                           offsetof(SaveSectorsChunk, areas) + (last + 1) * sizeof(std::remove_extent_t<Areas>));
}

bool SetupFits(const Chunks& chunks) {
    const std::uint32_t count = chunks.Number(SaveChunk::SetupPlayers, offsetof(SaveSetupPlayersChunk, count));
    return count > 0 && count <= kMaxPlayers &&
           chunks.HasBytes(SaveChunk::SetupPlayers,
                           offsetof(SaveSetupPlayersChunk, players) + count * sizeof(SavedPlayerSetup));
}

// The chunks that came with later versions of the game, and those of the computer players.
bool LaterChunksFit(const Chunks& chunks) {
    const auto version =
        static_cast<std::int32_t>(chunks.Number(SaveChunk::Header, offsetof(SaveHeaderChunk, version)));
    struct Later {
        std::int32_t version;
        SaveChunk type;
        std::size_t bytes;
    };
    constexpr std::size_t kColours = 16 * sizeof(std::uint16_t);  // (LoadVersionedChunks)
    constexpr Later kLater[] = {
        {kVersionVictoryAndColours, SaveChunk::VictoryConditions, sizeof(CGameData::victory_conditions)},
        {kVersionVictoryAndColours, SaveChunk::PlayerColours, kColours},
        {kVersionProdStat, SaveChunk::ProdStat, sizeof(CGameData::statistics)},
        {kVersionNewGameObjective, SaveChunk::NewGameObjective, sizeof(SaveObjectiveChunk::objectives)},
        {kVersionObjectiveTimeout, SaveChunk::NewGameObjectiveTimeout, sizeof(SaveTimeoutChunk::objective_timeout)},
    };
    for (const Later& later : kLater) {
        if (version >= later.version && !chunks.HasBytes(later.type, sizeof(ChunkHeader) + later.bytes)) {
            return false;
        }
    }
    // Without the first of these the computer players start anew.
    return !chunks.Has(static_cast<std::uint32_t>(SaveChunk::AiState15)) ||
           (chunks.HasBytes(SaveChunk::AiState15, sizeof(ChunkHeader) + sizeof(ai::AiGroupOrders)) &&
            chunks.HasBytes(SaveChunk::AiState16, sizeof(ChunkHeader) + sizeof(ai::AiAgentData)) &&
            chunks.HasBytes(SaveChunk::AiState17, sizeof(ChunkHeader) + sizeof(ai::AiArmyState)));
}

bool IsWholeMap(const Chunks& chunks) {
    if (!chunks.HasBytes(kMapInfo, 0, sizeof(MapInfoChunk))) {
        return false;
    }
    const std::uint32_t places = chunks.Number(kMapInfo, offsetof(MapInfoChunk, slot_count));
    if (places == 0 || places > kMaxPlayers ||
        !chunks.HasBytes(kMapSlots, 0, offsetof(MapSlotsChunk, slots) + places * sizeof(MapSlotRecord))) {
        return false;
    }
    for (std::uint32_t setup = 0; chunks.Has(kTeamSetup, setup); ++setup) {
        if (!chunks.HasBytes(kTeamSetup, setup, offsetof(MapTeamSetupChunk, slots) + places * sizeof(TeamSetupSlot))) {
            return false;
        }
    }
    if (chunks.Has(kPreview) && chunks.Number(kPreview, offsetof(MapPreviewChunk, width)) == kPreviewWidth &&
        !chunks.HasBytes(kPreview, 0,
                         offsetof(MapPreviewChunk, pixels) + kPreviewWidth * kPreviewWidth * sizeof(std::uint16_t))) {
        return false;
    }
    if (chunks.Has(kLandscape) ? !LandscapeFits(chunks) : !chunks.HasBytes(kRandomMap, 0, sizeof(RandomMapChunk))) {
        return false;
    }
    constexpr std::uint32_t kSettlerBytes = 6;
    constexpr std::uint32_t kBuildingBytes = 12;
    constexpr std::uint32_t kPileBytes = 8;
    return ListFits(chunks, kSettlers, kSettlerBytes) && ListFits(chunks, kBuildings, kBuildingBytes) &&
           ListFits(chunks, kPiles, kPileBytes) &&
           (!chunks.Has(kVictoryConditions) ||
            chunks.HasBytes(kVictoryConditions, 0, sizeof(ChunkHeader) + sizeof(CGameData::victory_conditions)));
}

}  // namespace

bool IsWholeMap(CMapFile& file) { return IsWholeMap(Chunks(file)); }

bool IsWholeMission(CMapFile& file) {
    const Chunks chunks(file);
    return IsWholeMap(chunks) && chunks.Has(kTeamSetup);
}

bool IsWholeSavegame(CMapFile& file) {
    const Chunks chunks(file);
    constexpr std::uint32_t kEvents = offsetof(SaveEventsChunk, records) + kSavedEventBytes;
    return chunks.HasBytes(SaveChunk::Header, sizeof(SaveHeaderChunk)) && SetupFits(chunks) &&
           chunks.HasBytes(SaveChunk::General, sizeof(SaveGeneralChunk)) &&
           chunks.HasBytes(SaveChunk::Events, kEvents) &&
           chunks.HasBytes(static_cast<std::uint32_t>(SaveChunk::Events), 1, kEvents) && TilesFit(chunks) &&
           SectorsFit(chunks) && chunks.HasBytes(SaveChunk::Player, sizeof(SavePlayerChunk)) &&
           TableFits<decltype(CGameData::settlers)>(chunks, SaveChunk::Settlers) &&
           TableFits<decltype(CGameData::buildings)>(chunks, SaveChunk::Buildings) &&
           TableFits<decltype(CGameData::piles)>(chunks, SaveChunk::Piles) &&
           TableFits<decltype(CGameData::trades)>(chunks, SaveChunk::Trade) &&
           TableFits<decltype(CGameData::timers)>(chunks, SaveChunk::Timer) &&
           chunks.HasBytes(SaveChunk::DiggerTab,
                           offsetof(SaveDiggerTabChunk, site_cache) + sizeof(SaveDiggerTabChunk::site_cache)) &&
           chunks.HasBytes(SaveChunk::Minimap, sizeof(ChunkHeader) + sizeof(CGameData::minimap)) &&
           chunks.HasBytes(SaveChunk::ActiveSettlers, sizeof(SaveActiveSettlersChunk)) &&
           chunks.HasBytes(SaveChunk::Messages, sizeof(SaveMessagesChunk)) &&
           chunks.HasBytes(SaveChunk::WarMap, sizeof(SaveWarMapChunk)) && LaterChunksFit(chunks);
}

}  // namespace s3re::game::fileformats
