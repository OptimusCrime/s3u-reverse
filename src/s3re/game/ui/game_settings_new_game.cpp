// Setting up a new game in the game settings before the game threads start: from the game setup dialog, the campaign
// and tutorial buttons and the -map option. The arguments are described in re/game_setup.md.

#include "containers/vector.h"
#include "game/call.h"
#include "msvc6/random.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_new_game.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <memory>
#include <utility>

namespace s3re::game {

namespace {

using fileformats::CMapFile;

constexpr std::uint32_t kGuidErrorLine = 171;  // 0xab
constexpr std::uint32_t kDefaultStartPositions = 20;
constexpr std::int32_t kNoSetup = -1;
constexpr std::uint32_t kUnset = 0xffffffff;
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kHuman = 0;
constexpr std::uint32_t kComputer = 2;

// The map file's chunks NewGame reads.
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkStartPositions = 2;
constexpr std::uint32_t kChunkSetups = 3;

std::int32_t CrtRand() { return msvc6::Rand(); }

template <typename Chunk>
const Chunk* GetChunk(CMapFile* file, std::uint32_t type, std::uint32_t subIndex) {
    return static_cast<const Chunk*>(file->GetChunk(type, subIndex));
}

// The start-position values a player setup gets.
struct StartValues {
    std::uint32_t race;
    std::uint32_t slot;  // Set's sixth argument: the chunk-3 slot, the start position or -1
    std::uint32_t valueC;
    std::uint32_t value10;
    std::uint32_t colour;
};

StartValues FromStartPosition(const fileformats::MapSlotsChunk* positions, std::uint32_t index, std::uint32_t colour) {
    const fileformats::MapSlotRecord& entry = positions->slots[index];
    return {entry.race, index, entry.start_x, entry.start_y, colour};
}

// The state of NewGame's loops.
struct NewGameState {
    GameSettings* self;
    std::uint32_t multiplayer;
    const containers::Vector<int>& players;
    const containers::Vector<int>& computers;
    std::int32_t total;                            // the sum of the players per party
    std::uint32_t startPositions;                  // chunk 1 +0xc, or 20
    const fileformats::MapSlotsChunk* positions;   // chunk 2
    const fileformats::MapTeamSetupChunk* setups;  // chunk 3 entry setupIndex (or null)
    containers::SortedVector<int> taken;           // the start positions taken so far (sorted)
};

// The type of party p's player i from the two vectors (0x431e27..0x431f1a).
// Both indexes first, then both entries, as the original reads them.
std::uint32_t TypeFromCounts(NewGameState& s, std::int32_t party, std::int32_t player) {
    const std::int32_t players = s.players.ValueAt(party);
    const std::int32_t computers = s.computers.ValueAt(party);
    return player >= players - computers ? kComputer : kHuman;
}

// A random start position nobody has taken yet, then taken
// (0x431f8c..0x43201e).
std::uint32_t TakeRandomStartPosition(NewGameState& s) {
    int position = 0;
    do {
        position = CrtRand() % static_cast<std::int32_t>(s.startPositions);
    } while (s.taken.Contains(position));
    s.taken.Insert(position);
    return static_cast<std::uint32_t>(position);
}

// The next chunk-3 slot of `party` from `search` on (0x431f2e..0x431f4a).
std::int32_t FindSetupSlot(const NewGameState& s, std::int32_t search, std::int32_t party) {
    while (search < s.total && s.setups->slots[search].party != party) {
        ++search;
    }
    return search;
}

// One player of a party (0x431df4..0x4320a1).
void AddPlayer(NewGameState& s, CTeam& team, std::int32_t party, std::int32_t player, std::int32_t& search) {
    GameSettings* self = s.self;
    DirkPlayer setup;
    std::uint32_t type = kUnset;
    if ((s.multiplayer & 0xff) == 0 || s.setups == nullptr) {
        type = TypeFromCounts(s, party, player);
    }
    StartValues values;
    if (s.positions == nullptr) {
        values = {kRandomRace, kUnset, kUnset, kUnset, self->player_setups.size()};
    } else if (s.setups != nullptr) {
        search = FindSetupSlot(s, search, party);
        if (type == kUnset) {
            const std::uint8_t setupType = s.setups->slots[search].type;
            type = setupType == kComputer ? kComputer : kHuman;
        }
        const auto slot = static_cast<std::uint32_t>(search);
        values = FromStartPosition(s.positions, slot, slot);
        ++search;
    } else {
        const std::uint32_t position = TakeRandomStartPosition(s);
        values = FromStartPosition(s.positions, position, position);
    }
    setup.Set(type, 0, static_cast<std::uint32_t>(party), values.race, values.race != kRandomRace ? 1 : 0, values.slot,
              values.valueC, values.value10, values.colour);
    self->player_setups.Append(setup);
    team.AddPlayerId(static_cast<std::int32_t>(self->player_setups.size() - 1));
}

// The game's settings (0x431b30..0x431cf4).
void StoreOptions(GameSettings* self, std::uint32_t multiplayer, std::uint32_t option2a, std::uint32_t byClan,
                  std::unique_ptr<CMapFile> mapFile, const std::string* mapName, std::uint32_t startGoods,
                  std::uint32_t valueC8, std::uint32_t randomRaceAmazons, std::uint32_t goodsObjective,
                  std::uint32_t ngoTimeout) {
    self->is_host = 1;
    self->map_file = std::move(mapFile);
    self->multiplayer = static_cast<std::uint8_t>(multiplayer);
    self->map_name = *mapName;
    self->option2a = static_cast<std::uint8_t>(option2a);
    self->by_clan = static_cast<std::uint8_t>(byClan);
    self->start_goods = startGoods;
    self->valueC8 = valueC8;
    const std::int32_t seed = CrtRand();
    std::memcpy(&self->seed, &seed, sizeof(seed));  // the seed and the two bytes after it, as the original
    CreateGameGuid(self, kGuidErrorLine);
    self->randomRaceAmazons = static_cast<std::uint8_t>(randomRaceAmazons);
    self->goods_objective = static_cast<std::uint8_t>(goodsObjective);
    self->ngo_timeout = ngoTimeout;
}

}  // namespace

// Sets up the game about to start from the menus' choices: the map, the options, and one player setup per player of
// each party (human or computer, start position from the map or a random free one), grouped into teams.
void GameSettings::NewGame(std::uint32_t multiplayer, std::uint32_t option2a, std::uint32_t byClan,
                           const containers::Vector<int>& playersPerParty,
                           const containers::Vector<int>& computersPerParty, std::unique_ptr<CMapFile> mapFile,
                           const std::string* mapName, std::int32_t setupIndex, std::uint32_t startGoods,
                           std::uint32_t valueC8, std::uint32_t randomRaceAmazons, std::uint32_t goodsObjective,
                           std::uint32_t ngoTimeout) {
    GameLock lock(&this->lock);
    NewGameState s{this, multiplayer, playersPerParty, computersPerParty, 0, kDefaultStartPositions, nullptr, nullptr};
    DebugLog(texts::kGameParamGameSetup);
    StoreOptions(this, multiplayer, option2a, byClan, std::move(mapFile), mapName, startGoods, valueC8,
                 randomRaceAmazons, goodsObjective, ngoTimeout);

    for (const int players : playersPerParty) {
        s.total += players;
    }
    if (const auto* const info = GetChunk<fileformats::MapInfoChunk>(map_file.get(), kChunkMapInfo, 0);
        info != nullptr) {
        s.startPositions = info->slot_count;
        if (start_goods == 0) {
            start_goods = info->start_goods;
        }
        map_file->ReleaseChunk(kChunkMapInfo, 0);
    }
    s.positions = GetChunk<fileformats::MapSlotsChunk>(map_file.get(), kChunkStartPositions, 0);
    if (setupIndex != kNoSetup) {
        s.setups = GetChunk<fileformats::MapTeamSetupChunk>(map_file.get(), kChunkSetups,
                                                            static_cast<std::uint32_t>(setupIndex));
    }

    for (std::uint32_t p = 0; p < playersPerParty.size(); ++p) {
        const auto party = static_cast<std::int32_t>(p);
        CTeam team(party);
        std::int32_t search = 0;
        for (std::int32_t i = 0; i < playersPerParty[p]; ++i) {
            AddPlayer(s, team, party, i, search);
        }
        teams.Insert(team);
    }

    map_file->ReleaseChunk(kChunkStartPositions, 0);
    map_file->ReleaseChunk(kChunkSetups, 0);
    if ((multiplayer & 0xff) == 0) {
        SetupLocalPlayer(nullptr, 0);
    }
}

S3RE_METHOD(0x00431ab0, GameSettings::NewGame);

}  // namespace s3re::game
