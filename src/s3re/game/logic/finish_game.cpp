// The end of a game: the scores and the ranking.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "game/framework/app_thread.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageGameFinished = 0x801;  // probably "show the end-of-game screen"
constexpr std::int32_t kRanks = 20;

// The statistics as the original adds and compares them (32-bit, unsigned).
std::uint32_t Unsigned(std::int32_t value) { return static_cast<std::uint32_t>(value); }

std::uint32_t ScoreOf(const PlayerInfo& info) { return Unsigned(info.stats.score); }

void ComputeScores() {
    for (PlayerInfo& info : g_playerInfo) {
        PlayerStatistics& stats = info.stats;
        const std::uint32_t score = 5 * Unsigned(stats.kills) +
                                    2 * (Unsigned(stats.soldiers_trained) + Unsigned(stats.houses_left)) +
                                    Unsigned(stats.offerings) + Unsigned(stats.materials_used) +
                                    Unsigned(stats.ore_found) + Unsigned(stats.meals) + Unsigned(stats.points);
        stats.score = static_cast<std::int32_t>(score);
        stats.points = static_cast<std::int32_t>(Unsigned(stats.points) >> 1);
    }
}

void RankPlayers(const CGameData* world) {
    for (std::int32_t rank = 1; rank <= kRanks; ++rank) {
        std::uint32_t best = 0;
        std::int32_t winner = -1;
        for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
            const PlayerInfo& info = g_playerInfo[p];
            if (info.rank == 0 && world->players[p].active != 0 && ScoreOf(info) >= best) {
                best = ScoreOf(info);
                winner = static_cast<std::int32_t>(p);
            }
        }
        if (winner != -1) {
            g_playerInfo[winner].rank = rank;
        }
    }
}

void PostToApp(std::uint32_t message) { framework::AppMessagedThread()->Post(message, 0, 0); }

}  // namespace

// Ends the game, once: computes every player's final score and ranking (for the statistics screen) and tells the
// application to leave the game.
// Score: the five statistics +0x28..+0x38, 2 * (+0x24 + +0x3c) and 5 * +0x40 (PlayerStatistics); +0x34 is halved after
// it was added. Of equal scores the later player gets the better rank.
void CLogicThread::FinishGame() {
    if (game_finished != 0) {
        DebugLog(texts::kFinishGameCancelled);
        return;
    }
    DebugLog(texts::kFinishGameCalled);
    game_finished = 1;
    ComputeScores();
    RankPlayers(world.get());
    PostToApp(kMessageGameFinished);
}

S3RE_METHOD(0x0053e720, CLogicThread::FinishGame);

}  // namespace s3re::game
