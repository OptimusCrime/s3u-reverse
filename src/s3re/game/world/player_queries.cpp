// Queries about players.
//
// CGameData::FindPlayerByField0C (0x00507f10): (value) -> the first player
//   0..19 whose record (0x148 bytes at world+0x11943dc) has int32 +0x0 != 0
//   (taking part), int32 +0x18 == 0 and int32 +0xc == value; -1 if none.
//   thiscall, ret 4. Meaning of +0xc/+0x18 unknown; callers in 0x5074b0.
// GoodAllowedForRace (0x004ffd60; was BuildingTypeAllowedForRace): (race,
//   good) -> AL. Callers pass byte +0x4 of the local player's record
//   (world+0x2d2d4 is the local player; the race) and a good from the
//   static UI goods lists (g_panelGoods 0x658d1c, g_chartGoods 0x65a117).
//   Rules: wine (21) only for Romans; sulfur (25) for Asians and Amazons;
//   rice, gunpowder and rice liquor (27, 30, 33) for Asians; gems (28) for
//   Egyptians and Amazons; beer (29) for Egyptians; mead and honey (34,
//   35) for Amazons; all other goods for everybody. Race is the low byte
//   of the first argument, the good a full int32. ECX is not used (callers load the world into it).
//   The original only sets AL (the rest of EAX is the caller's); every
//   caller only tests AL. ret 8.
// CGameData::LogPlayerLandResources (0x00507f60): (player): only a
//   DebugLog("Player %u   Land %u  Trees %u  Stone %u ..."). It looks at the
//   19,995 tiles given by the offset table (int32 dx, dy in 16-byte entries
//   at world+0x110a588) around the player's position (int32 +0x10/+0x14 of
//   the player record), skipping tiles off the map (unsigned compare with
//   the map size), and sums with a weight of 4 for entries below 3,500, 3
//   below 8,000, 2 below 13,500, else 1: land (high nibble of terrain byte
//   +0x6 is 1), swamp (terrain 21, 0x15), stream (high nibble 6), trees (object
//   byte +0x7 in 0x44..0x53), stone (object 0x73..0x7e, weight * (0x7f -
//   object)), and the resource byte +0x11 (high nibble: 0 fish, 1 coal, 2
//   iron, 3 gold, 4 gems, 5 sulfur; low nibble = amount, times the weight).
//   Logs each sum halved. EAX (the only caller ignores it) = land / 2.
//   thiscall, ret 4.

#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/races.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kPlayers = layout::kPlayers;
constexpr std::uint32_t kNoPlayer = 0xffffffffu;  // FindPlayerByField0C: -1

}  // namespace

// Purpose: Finds the active player whose index/team field matches a value. Probably used to map between a
// player's slot and their in-game number.
std::uint32_t __fastcall CGameData_FindPlayerByField0C(CGameData* world, void*,
                                                       std::uint32_t value) {
    // Field +0xc is Player::team, +0x18 Player::town_placed.
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        const Player& record = world->players[player];
        if (record.active != 0 && record.town_placed == 0 &&
            static_cast<std::uint32_t>(record.team) == value) {
            return player;
        }
    }
    return kNoPlayer;
}

// Purpose: Some goods exist only for certain races (wine for the Romans,
// rice for the Asians, ...). The goods panels and charts ask this whether to
// show a good to the local player's race. Only the low byte of `race` counts.
std::uint32_t __stdcall GoodAllowedForRace(std::uint32_t race, std::uint32_t good) {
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
std::uint32_t SurveyWeight(std::uint32_t index) {
    return index < 3500 ? 4 : index < 8000 ? 3 : index < 13500 ? 2 : 1;
}

}  // namespace

using LogLandFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t player);

// Purpose: Debug output only: how much land and how many resources (trees, stone, coal, ...) lie around a
// player's start position. Probably a leftover from tuning the maps or the computer players.
void __fastcall CGameData_LogPlayerLandResources(CGameData* world, void*, std::uint32_t player) {
    const Player& record = world->players[player];  // player is not checked
    const auto px = static_cast<std::uint32_t>(record.start_x);
    const auto py = static_cast<std::uint32_t>(record.start_y);
    std::uint32_t land = 0, trees = 0, stone = 0, coal = 0, iron = 0, gold = 0, sulfur = 0, gems = 0, fish = 0,
                  swamp = 0, stream = 0;
    for (std::uint32_t i = 0; i < kSurveyEntries; ++i) {
        const std::uint32_t weight = SurveyWeight(i);
        const std::uint32_t x = static_cast<std::uint32_t>(world->offsets[i].dx) + px;
        const std::uint32_t y = static_cast<std::uint32_t>(world->offsets[i].dy) + py;
        const std::uint32_t size = world->map_size;  // re-read every entry, like the original
        if (x >= size || y >= size) {
            continue;
        }
        const layout::Tile& tile = world->tiles[x][y];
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
    GameDebugLog(texts::kPlayerLand, player, land >> 1, trees >> 1, stone >> 1, coal >> 1, iron >> 1, gold >> 1,
                 sulfur >> 1, gems >> 1, fish >> 1, swamp >> 1, stream >> 1);
}

S3RE_HOOK(0x00507f60, CGameData_LogPlayerLandResources, decltype(&CGameData_LogPlayerLandResources), Original_CGameData_LogPlayerLandResources,
          CGameData_LogPlayerLandResources);
using FindPlayerFn = decltype(&CGameData_FindPlayerByField0C);
S3RE_HOOK(0x00507f10, CGameData_FindPlayerByField0C, FindPlayerFn,
          Original_CGameData_FindPlayerByField0C, CGameData_FindPlayerByField0C);
using RaceTypeFn = decltype(&GoodAllowedForRace);
S3RE_HOOK(0x004ffd60, GoodAllowedForRace, RaceTypeFn, Original_GoodAllowedForRace,
          GoodAllowedForRace);

}  // namespace s3re::game
