#pragma once

// The notices the local player gets about events of the game (CGameData::NotifyLocalPlayer): the original's numbers, the
// index of g_notificationKinds. Part of game/enums.h. Evidence: re/enums.md ("Notices").

#include <cstdint>

namespace s3re::game {

enum class Notice : std::uint32_t {
    kNone = 0,
    kUnderAttack = 3,
    kTowerSoldierDied = 4,
    kLandTaken = 5,        // by a pioneer of an enemy
    kLandTakenByAlly = 6,  // by a pioneer of the same team
    kTowerWon = 7,
    kTowerLost = 8,
    kBuildingDestroyed = 9,
    kShipHit = 10,
    kShipSunk = 11,
    kNoCarriers = 12,  // no carrier can be spared for a worker
    kCatapultDone = 13,
    kBallistaDone = 14,
    kCannonDone = 15,
    kBuildingUnmanned = 16,
    kMineExhausted = 17,
    kNoTreesLeft = 18,
    kNoStonesLeft = 19,
    kTradeShipDone = 21,
    kFerryDone = 22,
    kAmmunitionDone = 23,
    // No pile of a tool is found.
    kNoShovel = 24,
    kNoHammer = 25,
    kNoAxe = 26,
    kNoPickaxe = 27,
    kNoSaw = 28,
    kNoFishingRod = 29,
    kNoScythe = 30,
    // A geologist's first sign of a kind.
    kCoalFound = 31,
    kIronFound = 32,
    kGoldFound = 33,
    kGemsFound = 34,
    kSulfurFound = 35,
    // A geologist's fifth sign of a kind in a place.
    kCoalDeposit = 36,
    kIronDeposit = 37,
    kGoldDeposit = 38,
    kGemsDeposit = 39,
    kSulfurDeposit = 40,
    kGongDone = 41,
};

}  // namespace s3re::game
