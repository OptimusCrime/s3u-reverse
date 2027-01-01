// Queries about players.

#include "game/world/player_queries.h"
#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/races.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kPlayers = layout::kPlayers;
constexpr std::uint32_t kNoPlayer = 0xffffffffu;  // FindPlayerByField0C: -1

}  // namespace

// 0x507f10: Finds the active player whose index/team field matches a value. Probably used to map between a player's
// slot and their in-game number.
std::uint32_t CGameData::FindPlayerByField0C(std::uint32_t value) {
    // Field +0xc is Player::team, +0x18 Player::town_placed.
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        const Player& record = players[player];
        if (record.active != 0 && record.town_placed == 0 && static_cast<std::uint32_t>(record.team) == value) {
            return player;
        }
    }
    return kNoPlayer;
}

// 0x4ffd60: Some goods exist only for certain races (wine for the Romans, rice for the Asians,...). The goods panels
// and charts ask this whether to show a good to the local player's race. Only the low byte of `race` counts.
std::uint32_t GoodAllowedForRace(std::uint32_t race, std::uint32_t good) {
    const auto r = static_cast<Race>(static_cast<std::uint8_t>(race));
    switch (good) {
    case Value(Good::Wine): return r == Race::Roman;
    case Value(Good::Sulfur): return r == Race::Asian || r == Race::Amazon;
    case Value(Good::Rice): return r == Race::Asian;
    case Value(Good::Gems): return r == Race::Egyptian || r == Race::Amazon;
    case Value(Good::Beer): return r == Race::Egyptian;
    case Value(Good::Gunpowder): return r == Race::Asian;
    case Value(Good::RiceLiquor): return r == Race::Asian;
    case Value(Good::Mead):
    case Value(Good::Honey): return r == Race::Amazon;
    default: return 1;
    }
}

namespace {

constexpr std::uint32_t kSurveyEntries = 19995;  // 0x4e1b entries of world->offsets

// The weight of a tile falls with its index in the offset table (which
// spirals outwards from the start position): 4 for the first 3,500, then
// 3, 2 and 1.
std::uint32_t SurveyWeight(std::uint32_t index) { return index < 3500 ? 4 : index < 8000 ? 3 : index < 13500 ? 2 : 1; }

}  // namespace

// 0x507f60: Debug output only: how much land and how many resources (trees, stone, coal,...) lie around a player's
// start position. Probably a leftover from tuning the maps or the computer players.
void CGameData::LogPlayerLandResources(std::uint32_t player) {
    const Player& record = players[player];  // player is not checked
    const auto px = static_cast<std::uint32_t>(record.start_x);
    const auto py = static_cast<std::uint32_t>(record.start_y);
    std::uint32_t land = 0, trees = 0, stone = 0, coal = 0, iron = 0, gold = 0, sulfur = 0, gems = 0, fish = 0,
                  swamp = 0, stream = 0;
    for (std::uint32_t i = 0; i < kSurveyEntries; ++i) {
        const std::uint32_t weight = SurveyWeight(i);
        const std::uint32_t x = static_cast<std::uint32_t>(offsets[i].dx) + px;
        const std::uint32_t y = static_cast<std::uint32_t>(offsets[i].dy) + py;
        const std::uint32_t size = map_size;
        if (x >= size || y >= size) {
            continue;
        }
        const layout::Tile& tile = tiles[x][y];
        const std::uint32_t terrain = tile.terrain;
        if ((terrain & kTerrainClassMask) == kTerrainClassGrass) {
            land += weight;
        }
        if (terrain == kTerrainSwampyGrass) {
            swamp += weight;
        }
        if ((terrain & kTerrainClassMask) == kTerrainClassStream) {
            stream += weight;
        }
        const std::uint32_t object = tile.object;
        if (object >= kObjectFirstTree && object <= kObjectLastTree) {
            trees += weight;
        }
        if (object >= kObjectFirstStone && object <= kObjectLastStone) {
            stone += (kObjectStoneUsedUp - object) * weight;
        }
        const std::uint32_t resource = tile.resources;
        const std::uint32_t amount = (resource & kResourceAmountMask) * weight;
        switch (resource & kResourceKindMask) {
        case kResourceFish: fish += amount; break;
        case kResourceCoal: coal += amount; break;
        case kResourceIron: iron += amount; break;
        case kResourceGold: gold += amount; break;
        case kResourceGems: gems += amount; break;
        case kResourceSulfur: sulfur += amount; break;
        default: break;
        }
    }
    // Each sum is logged halved.
    DebugLog(texts::kPlayerLand, player, land >> 1, trees >> 1, stone >> 1, coal >> 1, iron >> 1, gold >> 1,
             sulfur >> 1, gems >> 1, fish >> 1, swamp >> 1, stream >> 1);
}

S3RE_METHOD(0x00507f60, CGameData::LogPlayerLandResources);
S3RE_METHOD(0x00507f10, CGameData::FindPlayerByField0C);
S3RE_FUNCTION(0x004ffd60, GoodAllowedForRace);

}  // namespace s3re::game
