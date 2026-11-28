// CLogicThread::ProcessEvents (0x00524fa0), part: menu 6, the players
// (0x52ea09..0x52ec5a).
//
// Purpose: who gets the chat lines (each player's chat_recipient).
//   The "team" button (columns 5..34, rows 29..32): when the recipients are
//   exactly the local player's team (among the active players), everybody
//   active becomes a recipient; otherwise the recipients become the team.
//   The frame's slot158 keeps "were they exactly the team" (key F5 of a
//   later event reads it: events_keys.cpp). Tooltip 0x80091.
//   One row per active player (in player order, from row 36 in steps of
//   5, 4 or 3 rows by g_strengthDivisor, rows top - 2 .. top, columns
//   12..38): toggles that player as a recipient (not the local player).
//   Tooltip 0x80092.

#include "game/logic/events/process_events.h"

#include "game/globals.h"

namespace s3re::game::events {

namespace {

constexpr std::int32_t kMenuPlayers = 6;
constexpr std::int32_t kPlayers = 20;
constexpr std::int32_t kFirstRowBottom = 36;
constexpr std::int32_t kRowHeight = 2;  // a player's rows: bottom - 2 .. bottom
constexpr std::uint32_t kTooltipTeam = Tooltip(0x91);
constexpr std::uint32_t kTooltipPlayer = Tooltip(0x92);

bool In(std::int32_t value, std::int32_t low, std::int32_t high) {
    return value >= low && value <= high;
}

// 0x52ea16: the rows per player line by g_strengthDivisor (probably the
// number of players of the game: the lines get closer when there are more).
std::int32_t RowStep(std::uint32_t divisor) {
    if (divisor <= 12) {
        return 5;
    }
    return divisor > 15 ? 3 : 4;
}

// 0x52eb71: whether line `line` can be clicked. As in the original, with
// g_strengthDivisor <= 12 the lines 12..14 can be clicked too (the second
// test is reached when the first one fails).
bool LineClickable(std::uint32_t divisor, std::int32_t line) {
    if (divisor <= 12 && line < 12) {
        return true;
    }
    if (divisor <= 15 && line < 15) {
        return true;
    }
    return divisor >= 16;
}

// 0x52ea73..0x52eb58: the team button.
void TeamButton(Run& run) {
    CGameData* world = run.world();
    // Whether the recipients are exactly the team.
    std::uint32_t onlyTeam = 1;
    run.frame->slot158 = onlyTeam;
    const std::int32_t team = world->players[world->local_player].team;
    for (const auto& player : world->players) {
        if (player.active == 0) {
            continue;
        }
        const bool recipient = player.chat_recipient != 0;
        if (player.team == team ? !recipient : recipient) {
            onlyTeam = 0;
        }
    }
    run.frame->slot158 = onlyTeam;
    if (onlyTeam != 0) {
        for (std::int32_t i = 0; i < kPlayers; ++i) {
            auto& player = run.world()->players[i];
            if (player.active != 0) {
                player.chat_recipient = 1;
            }
        }
    } else {
        for (std::int32_t i = 0; i < kPlayers; ++i) {
            CGameData* current = run.world();
            auto& player = current->players[i];
            player.chat_recipient =
                player.active != 0 && player.team == current->players[current->local_player].team ? 1 : 0;
        }
    }
    RefreshUi(run);
}

// 0x52ebc4..0x52ec2e: the player of line `line`: the (line + 1)-th active
// player, -1 if there are fewer.
std::int32_t PlayerOfLine(const CGameData* world, std::int32_t line) {
    std::int32_t found = -1;
    std::int32_t left = line + 1;
    for (std::int32_t i = 0; i < kPlayers; ++i) {
        if (world->players[i].active != 0 && left != 0) {
            if (--left == 0) {
                found = i;
            }
        }
    }
    return found;
}

}  // namespace

void PlayersClick(Run& run) {
    if (run.world()->ui_selection_mode != kMenuPlayers) {
        return;
    }
    const std::int32_t step = RowStep(g_strengthDivisor);
    const std::int32_t column = run.column;
    const auto row = static_cast<std::uint32_t>(run.row);
    if (In(column, 5, 34) && In(run.row, 29, 32)) {
        if (run.Acting()) {
            TeamButton(run);
        } else {
            run.thread->tooltip = kTooltipTeam;
        }
    }
    // 0x52eb67: the player lines.
    std::int32_t bottom = kFirstRowBottom;
    for (std::int32_t line = 0; line < kPlayers; ++line, bottom += step) {
        if (!LineClickable(g_strengthDivisor, line) || !In(column, 12, 38)) {
            continue;
        }
        if (row < static_cast<std::uint32_t>(bottom - kRowHeight) || row > static_cast<std::uint32_t>(bottom)) {
            continue;
        }
        CGameData* world = run.world();
        const std::int32_t player = PlayerOfLine(world, line);
        if (player == -1) {
            continue;
        }
        if (!run.Acting()) {
            run.thread->tooltip = kTooltipPlayer;
            continue;
        }
        if (player == world->local_player) {
            continue;
        }
        auto& recipient = world->players[player].chat_recipient;
        recipient = 1 - recipient;
        RefreshUi(run);
    }
}

}  // namespace s3re::game::events
