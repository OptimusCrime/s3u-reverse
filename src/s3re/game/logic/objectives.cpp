// "New game objectives" (NGO; DebugLog "*** NGO enabled *** TimeOut: %u
// min", "NGO Good: %u random: %u" in Volker\LogicInit.cpp).
//
// World byte +0x1195dcc is non-zero when they are enabled; the seven bytes
// +0x1195dcd..+0x1195dd3 are the chosen objectives: 0x4ffbc0 draws them
// with CGameData::Random as 1..34 (Random % 34 + 1), skipping ids already
// chosen and 21, 25, 27..31, 33, 34, 35.
//
// CGameData::ChooseNewGameObjectives (0x004ffbc0): () thiscall, called by CLogicThread::OnStart; EAX unused.
//   Nothing if the objectives are off. Else objective_timeout (+0x2d248) =
//   GameSettings::NgoTimeout 0x437470 of g_gameSettings, DebugLog "*** NGO
//   TimeOut: %u min (new) ***" with it, end_warning_minutes (+0x2d24c) =
//   10; then seven objectives: id = Random() % 34 + 1 (a byte), drawn again
//   while IsNgoObjectiveChosen(id) (called through its address; the upper
//   bytes of its argument are the caller's stack leftovers, it reads the
//   low byte only) or the id is 21, 25, 27..31, 33, 34 (35: never drawn);
//   finally g_victoryProtectActive (0x7deb54) = 1.
// CGameData::IsNgoObjectiveChosen (0x004ffb90): (id) -> AL = 1 if one of
//   the seven bytes equals the low byte of `id`, else 0; the upper bits of
//   EAX are the caller's (only AL is used). thiscall, ret 4.
// CGameData::DecideNgoOutcome (0x004ffc80): when the objectives' time is up
//   (CLogicThread::CheckGameEnd): for each of the seven objectives (goods
//   ids), sums the goods counter (player +0xdc, uint16 per good, indexed by
//   the objective byte without a bound) of the active players in the local
//   player's team and of all other active players (uint32 sums). The team
//   wins the objective if its sum is larger, loses it if smaller. EAX = 1
//   (won more objectives than lost), 0 (lost more), 2 (as many). thiscall,
//   no arguments.
// CGameData::PlayerOfColour (0x004ffe00): (colour) -> the first player
//   0..19 whose record is active and whose colour index (g_playerColourIndex,
//   uint16 per player) equals colour (32-bit compare), or 0 if there is
//   none. Quirk: a match only at player 19 also gives 0. Used by
//   CheckVictoryConditions outside campaigns, where the victory conditions
//   name players by colour. thiscall, ret 4.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

// CGameData::objectives_enabled, then CGameData::objectives: the chosen objectives.
constexpr std::uint32_t kNgoObjectiveCount = 7;
static_assert(sizeof(CGameData::objectives) == kNgoObjectiveCount);

std::uint8_t& NgoEnabled(CGameData* world) {
    return world->objectives_enabled;
}

std::uint8_t* NgoObjectives(CGameData* world) {
    return world->objectives;
}

}  // namespace

// Purpose: Whether an objective has already been chosen for this game's "new game objectives" (used while
// drawing the seven objectives at random, so none is picked twice).
bool __fastcall CGameData_IsNgoObjectiveChosen(CGameData* world, void*, std::uint32_t id) {
    const std::uint8_t* chosen = NgoObjectives(world);
    for (std::uint32_t i = 0; i < kNgoObjectiveCount; ++i) {
        if (chosen[i] == static_cast<std::uint8_t>(id)) {
            return true;
        }
    }
    return false;
}

// The outcomes of DecideNgoOutcome (also stored in g_gameOutcome).
constexpr std::uint32_t kNgoLost = 0;
constexpr std::uint32_t kNgoWon = 1;
constexpr std::uint32_t kNgoDraw = 2;

// Purpose: Decides a "new game objectives" game when its time is up: the local player's team wins an
// objective if its players together hold more of that good than everyone else, and the game is won if the
// team wins more objectives than it loses (drawn if as many).
std::uint32_t __fastcall CGameData_DecideNgoOutcome(CGameData* world, void*) {
    std::uint32_t won = 0;
    std::uint32_t lost = 0;
    for (std::uint32_t k = 0; k < kNgoObjectiveCount; ++k) {
        const std::uint8_t good = NgoObjectives(world)[k];
        std::uint32_t team = 0;
        std::uint32_t others = 0;
        for (std::uint32_t player = 0; player < layout::kPlayers; ++player) {
            const layout::Player& record = world->players[player];
            if (record.active == 0) {
                continue;
            }
            // Indexed by the objective byte without a bound check, as the original.
            const std::uint16_t amount = record.goods[good];
            if (world->players[world->local_player].team == record.team) {
                team += amount;
            } else {
                others += amount;
            }
        }
        if (others < team) {
            ++won;
        } else if (others > team) {
            ++lost;
        }
    }
    if (won > lost) {
        return kNgoWon;
    }
    return won < lost ? kNgoLost : kNgoDraw;
}

// Purpose: Finds the player who plays a given colour (maps use colours to name players in their victory
// conditions); 0 if no active player has it.
std::int32_t __fastcall CGameData_PlayerOfColour(CGameData* world, void*, std::uint32_t colour) {
    std::int32_t found = -1;
    std::uint32_t player = 0;
    while (player != layout::kPlayers) {
        if (world->players[player].active != 0 && g_playerColourIndex[player] == colour) {
            found = static_cast<std::int32_t>(player);
        }
        ++player;
        if (found != -1) {
            // A match at the last player is lost (the original tests the counter after the increment).
            return player == layout::kPlayers ? 0 : found;
        }
    }
    return 0;
}

namespace {

constexpr std::uint32_t kNgoObjectiveIds = 34;     // ids 1..34 are drawn
constexpr std::int32_t kEndWarningMinutes = 10;
// Drawn ids that are never used as objectives.
constexpr std::uint8_t kExcludedObjectives[] = {21, 25, 27, 28, 29, 30, 31, 33, 34, 35};

// CGameData::Random through its address.
std::uint32_t Random(CGameData* world) {
    return world->Random();
}

bool IsExcludedObjective(std::uint8_t id) {
    for (const std::uint8_t excluded : kExcludedObjectives) {
        if (id == excluded) {
            return true;
        }
    }
    return false;
}

}  // namespace

void __fastcall CGameData_ChooseNewGameObjectives(CGameData* world, void* edx);

// Purpose: At the start of a game with "new game objectives", sets their
// time limit and draws the seven goods the teams compete for.
void __fastcall CGameData_ChooseNewGameObjectives(CGameData* world, void*) {
    if (NgoEnabled(world) == 0) {
        return;
    }
    const std::uint32_t timeout = g_gameSettings->NgoTimeout();
    world->objective_timeout = static_cast<std::int32_t>(timeout);
    GameDebugLog(texts::kNgoTimeoutNew, timeout);
    world->end_warning_minutes = kEndWarningMinutes;
    for (std::uint32_t k = 0; k < kNgoObjectiveCount;) {
        const auto id = static_cast<std::uint8_t>(Random(world) % kNgoObjectiveIds + 1);
        if (world->IsNgoObjectiveChosen(id) || IsExcludedObjective(id)) {
            continue;
        }
        NgoObjectives(world)[k] = id;
        ++k;
    }
    g_victoryProtectActive = 1;
}

using ChooseObjectivesFn = decltype(&CGameData_ChooseNewGameObjectives);
S3RE_HOOK(0x004ffbc0, CGameData_ChooseNewGameObjectives, ChooseObjectivesFn,
          Original_CGameData_ChooseNewGameObjectives, CGameData_ChooseNewGameObjectives);
using IsChosenFn = decltype(&CGameData_IsNgoObjectiveChosen);
S3RE_HOOK(0x004ffb90, CGameData_IsNgoObjectiveChosen, IsChosenFn, Original_CGameData_IsNgoObjectiveChosen,
          CGameData_IsNgoObjectiveChosen);
using DecideNgoOutcomeFn = decltype(&CGameData_DecideNgoOutcome);
S3RE_HOOK(0x004ffc80, CGameData_DecideNgoOutcome, DecideNgoOutcomeFn, Original_CGameData_DecideNgoOutcome,
          CGameData_DecideNgoOutcome);
using PlayerOfColourFn = decltype(&CGameData_PlayerOfColour);
S3RE_HOOK(0x004ffe00, CGameData_PlayerOfColour, PlayerOfColourFn, Original_CGameData_PlayerOfColour,
          CGameData_PlayerOfColour);

}  // namespace s3re::game
