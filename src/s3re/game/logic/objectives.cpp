// "New game objectives" (NGO): the teams compete for seven goods until the time is up. Also PlayerOfColour.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNgoObjectiveCount = 7;
static_assert(sizeof(CGameData::objectives) == kNgoObjectiveCount);

std::uint8_t& NgoEnabled(CGameData* world) { return world->objectives_enabled; }

std::uint8_t* NgoObjectives(CGameData* world) { return world->objectives; }

}  // namespace

// Whether an objective has already been chosen for this game's "new game objectives" (used while drawing the seven
// objectives at random, so none is picked twice).
bool CGameData::IsNgoObjectiveChosen(std::uint32_t id) {
    const std::uint8_t* chosen = NgoObjectives(this);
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

// Decides a "new game objectives" game when its time is up: the local player's team wins an objective if its active
// players together hold more of that good than everyone else, and the game is won if the team wins more objectives than
// it loses (drawn if as many).
std::uint32_t CGameData::DecideNgoOutcome() {
    std::uint32_t won = 0;
    std::uint32_t lost = 0;
    for (std::uint32_t k = 0; k < kNgoObjectiveCount; ++k) {
        const std::uint8_t good = NgoObjectives(this)[k];
        std::uint32_t team = 0;
        std::uint32_t others = 0;
        for (std::uint32_t player = 0; player < layout::kPlayers; ++player) {
            const layout::Player& record = players[player];
            if (record.active == 0) {
                continue;
            }
            // Indexed by the objective byte without a bound check.
            const std::uint16_t amount = record.goods[good];
            if (players[local_player].team == record.team) {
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

// Finds the player who plays a given colour (maps use colours to name players in their victory conditions); 0 if no
// active player has it. Quirk kept: a match at the last player gives 0 too.
std::int32_t CGameData::PlayerOfColour(std::uint32_t colour) {
    std::int32_t found = -1;
    std::uint32_t player = 0;
    while (player != layout::kPlayers) {
        if (players[player].active != 0 && g_playerColourIndex[player] == colour) {
            found = static_cast<std::int32_t>(player);
        }
        ++player;
        if (found != -1) {
            return player == layout::kPlayers ? 0 : found;
        }
    }
    return 0;
}

namespace {

constexpr std::uint32_t kNgoObjectiveIds = 34;  // ids 1..34 are drawn
constexpr std::int32_t kEndWarningMinutes = 10;
// Drawn ids that are never used as objectives (drawn are 1..34).
constexpr std::uint8_t kExcludedObjectives[] = {21, 25, 27, 28, 29, 30, 31, 33, 34, 35};

bool IsExcludedObjective(std::uint8_t id) {
    for (const std::uint8_t excluded : kExcludedObjectives) {
        if (id == excluded) {
            return true;
        }
    }
    return false;
}

}  // namespace

// At the start of a game with "new game objectives", sets their time limit and draws the seven goods the teams compete
// for.
void CGameData::ChooseNewGameObjectives() {
    if (NgoEnabled(this) == 0) {
        return;
    }
    const std::uint32_t timeout = g_gameSettings->NgoTimeout();
    objective_timeout = static_cast<std::int32_t>(timeout);
    DebugLog(texts::kNgoTimeoutNew, timeout);
    end_warning_minutes = kEndWarningMinutes;
    for (std::uint32_t k = 0; k < kNgoObjectiveCount;) {
        const auto id = static_cast<std::uint8_t>(Random() % kNgoObjectiveIds + 1);
        if (IsNgoObjectiveChosen(id) || IsExcludedObjective(id)) {
            continue;
        }
        NgoObjectives(this)[k] = id;
        ++k;
    }
    g_victoryProtectActive = 1;
}

S3RE_METHOD(0x004ffbc0, CGameData::ChooseNewGameObjectives);
S3RE_METHOD(0x004ffb90, CGameData::IsNgoObjectiveChosen);
S3RE_METHOD(0x004ffc80, CGameData::DecideNgoOutcome);
S3RE_METHOD(0x004ffe00, CGameData::PlayerOfColour);

}  // namespace s3re::game
