// The priority of construction sites: a site can be served before the player's others with boards, stones, builders and
// diggers, each on its own (bits of Building::request_flags). UpdateEconomy holds back the sites without a bit while the
// player's counter for it says that some site has it.

#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Player;

// Building::request_flags.
constexpr std::uint8_t kWantsWork = 0x01;  // without it no priority is given
constexpr std::uint8_t kBoardsFirst = 0x02;
constexpr std::uint8_t kStonesFirst = 0x04;
constexpr std::uint8_t kBuildersFirst = 0x08;
constexpr std::uint8_t kDiggersFirst = 0x10;
constexpr std::uint8_t kAnyFirst = kBoardsFirst | kStonesFirst | kBuildersFirst | kDiggersFirst;

// The player's counters stand in the first words of Player::settler_lists.
constexpr std::size_t kBoardsCounter = 0;
constexpr std::size_t kStonesCounter = 1;
constexpr std::size_t kSitesCounter = 2;  // sites with any priority
constexpr std::size_t kBuildersCounter = 3;
constexpr std::size_t kDiggersCounter = 4;

constexpr std::uint16_t kMostPrioritySites = 10;
constexpr std::uint8_t kSiteLevelling = 1;  // Building::buildup

// The counter of one kind has this bit while it is not 0, next to the number of sites.
constexpr std::uint16_t kCounterInUse = 0x80;

void EndPriority(CGameData* world, std::uint32_t number, std::uint8_t bit, std::size_t counter) {
    Building& building = world->buildings[number];
    if ((building.request_flags & bit) == 0) {
        return;
    }
    Player& player = world->players[building.owner];
    building.request_flags = static_cast<std::uint8_t>(building.request_flags & ~bit);
    if ((building.request_flags & kAnyFirst) == 0) {
        --player.settler_lists[kSitesCounter];
    }
    const auto value = static_cast<std::uint16_t>(player.settler_lists[counter] - 1);
    player.settler_lists[counter] = value == kCounterInUse ? 0 : value;
}

void Prioritize(CGameData* world, std::uint32_t number, std::uint8_t bit, std::size_t counter) {
    Building& building = world->buildings[number];
    Player& player = world->players[building.owner];
    const std::uint16_t sites = player.settler_lists[kSitesCounter];
    if (sites >= kMostPrioritySites || (building.request_flags & kWantsWork) == 0) {
        return;
    }
    if ((building.request_flags & kAnyFirst) == 0) {
        player.settler_lists[kSitesCounter] = static_cast<std::uint16_t>(sites + 1);
    }
    if ((building.request_flags & bit) != 0) {
        return;
    }
    building.request_flags = static_cast<std::uint8_t>(building.request_flags | bit);
    player.settler_lists[counter] = static_cast<std::uint16_t>((player.settler_lists[counter] | kCounterInUse) + 1);
}

}  // namespace

// 0x4df490
void CGameData::EndBoardsPriority(std::uint32_t number) { EndPriority(this, number, kBoardsFirst, kBoardsCounter); }

// 0x4df510
void CGameData::EndStonesPriority(std::uint32_t number) { EndPriority(this, number, kStonesFirst, kStonesCounter); }

// 0x4df590
void CGameData::EndBuildersPriority(std::uint32_t number) {
    EndPriority(this, number, kBuildersFirst, kBuildersCounter);
}

// 0x4df610
void CGameData::EndDiggersPriority(std::uint32_t number) { EndPriority(this, number, kDiggersFirst, kDiggersCounter); }

// 0x4df690: Nothing if the boards still missing all lie at the site already.
void CGameData::PrioritizeBoards(std::uint32_t number) {
    const Building& building = buildings[number];
    if (building.site.boards_missing != piles[building.piles[0]].amount) {
        Prioritize(this, number, kBoardsFirst, kBoardsCounter);
    }
}

// 0x4df730: Nothing if the stones still missing all lie at the site already.
void CGameData::PrioritizeStones(std::uint32_t number) {
    const Building& building = buildings[number];
    if (building.site.stones_missing != piles[building.piles[1]].amount) {
        Prioritize(this, number, kStonesFirst, kStonesCounter);
    }
}

// 0x4df7d0
void CGameData::PrioritizeBuilders(std::uint32_t number) { Prioritize(this, number, kBuildersFirst, kBuildersCounter); }

// 0x4df850: Only while the ground is being levelled.
void CGameData::PrioritizeDiggers(std::uint32_t number) {
    if (buildings[number].buildup == kSiteLevelling) {
        Prioritize(this, number, kDiggersFirst, kDiggersCounter);
    }
}

S3RE_METHOD(0x004df490, CGameData::EndBoardsPriority);
S3RE_METHOD(0x004df510, CGameData::EndStonesPriority);
S3RE_METHOD(0x004df590, CGameData::EndBuildersPriority);
S3RE_METHOD(0x004df610, CGameData::EndDiggersPriority);
S3RE_METHOD(0x004df690, CGameData::PrioritizeBoards);
S3RE_METHOD(0x004df730, CGameData::PrioritizeStones);
S3RE_METHOD(0x004df7d0, CGameData::PrioritizeBuilders);
S3RE_METHOD(0x004df850, CGameData::PrioritizeDiggers);

}  // namespace s3re::game
