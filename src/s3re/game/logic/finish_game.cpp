// CLogicThread::FinishGame (0x0053e720; the original name, from its
// DebugLog; Volker\LogicInit.cpp): () thiscall, EAX not used. Called by
// ProcessEvents (a button of menu 0xb) and 0x525369.
//
//   Only once: with +0x234 set it logs "*** FinishGame cancelled (already
//   called)" and returns. Otherwise it logs "*** FinishGame() called ***",
//   sets +0x234 and computes each of the 20 player info records'
//   (g_playerInfo) final score +0x20 = +0x28 + +0x2c + +0x30 + +0x34 + +0x38
//   + 2 * (+0x24 + +0x3c) + 5 * +0x40 (32-bit), then halves +0x34
//   (unsigned shift, after adding it). Then the ranking: for rank 1..20 the
//   unranked (+0x04 == 0) playing (world player +0x00 non-zero) player with
//   the highest score (unsigned; on equal scores the later player) gets
//   +0x04 = rank; once nobody is left, the remaining ranks are skipped.
//   Last it posts message 0x801 to the application thread
//   (Win32::CMessagedThread::PostThreadMessage 0x60f480 on g_app + 0xc).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "game/framework/app_thread.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(s3re::game::framework::CMessagedThread* self, void*, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;  // thiscall (message, wParam, lParam)
constexpr std::uint32_t kMessageGameFinished = 0x801;      // probably "show the end-of-game screen"
constexpr std::int32_t kRanks = 20;

// The statistics as the original adds and compares them (32-bit, unsigned).
std::uint32_t Unsigned(std::int32_t value) {
    return static_cast<std::uint32_t>(value);
}

std::uint32_t ScoreOf(const PlayerInfo& info) {
    return Unsigned(info.stats.score);
}

void ComputeScores() {
    for (PlayerInfo& info : g_playerInfo.get()) {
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

void PostToApp(std::uint32_t message) {
    framework::AppMessagedThread()->Post(message, 0, 0);
}

}  // namespace

// Purpose: Ends the game: computes every player's final score and ranking
// (for the statistics screen) and tells the application to leave the game.
void __fastcall CLogicThread_FinishGame(CLogicThread* self, void*) {
    if (self->game_finished != 0) {
        GameDebugLog(texts::kFinishGameCancelled);
        return;
    }
    GameDebugLog(texts::kFinishGameCalled);
    self->game_finished = 1;
    ComputeScores();
    RankPlayers(self->world);
    PostToApp(kMessageGameFinished);
}

using FinishGameFn = decltype(&CLogicThread_FinishGame);
S3RE_HOOK(0x0053e720, CLogicThread_FinishGame, FinishGameFn, Original_CLogicThread_FinishGame,
          CLogicThread_FinishGame);

}  // namespace s3re::game
