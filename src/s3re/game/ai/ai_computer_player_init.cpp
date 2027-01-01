// A computer player's construction (re/computer_players.md "Construction").

#include "game/ai/ai_agent_factory.h"
#include "game/ai/ai_area_records.h"
#include "game/ai/ai_commands.h"
#include "game/ai/ai_evaland_cells.h"
#include "game/ai/ai_helpers.h"
#include "game/framework/thread_layout.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <new>
#include <vector>
#include <memory>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint16_t kEndOfKinds = 0xffff;
constexpr std::uint32_t kNoArea = 0xffffffff;

void SendToolSetting(std::uint8_t player, const std::uint32_t* area, std::uint8_t value) {
    AI_SendToolSetting10(&player, area, &value);
}

void SendTransportOrder(std::uint8_t player, const std::uint32_t* area, std::uint8_t first, std::uint8_t second) {
    AI_SendChangeTransportOrder(&player, area, &first, &second);
}

void SendAreaCondition(std::uint8_t player, const std::uint32_t* area, std::uint8_t kind, std::uint8_t value) {
    AI_SendSetAreaCondition(&player, area, &kind, &value);
}

// 0x550b77..0x550ecb: the records and starting settings of an area the
// player owns.
void StartArea(ComputerPlayer& self, std::uint32_t area) {
    self.land_evaluation->AddArea(area, self.player & 0xffff);
    const auto player = static_cast<std::uint8_t>(self.player);
    SendToolSetting(player, &area, 1);
    const std::int32_t race = Value(g_aiWorld.get()->players[self.player].race);
    switch (race) {
    case Value(Race::Roman):
    case Value(Race::Amazon):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendTransportOrder(player, &area, 1, 3);
        break;
    case Value(Race::Egyptian):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 1, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendAreaCondition(player, &area, 25, 8);
        break;
    case Value(Race::Asian):
        SendTransportOrder(player, &area, 3, 3);
        SendTransportOrder(player, &area, 2, 3);
        SendTransportOrder(player, &area, 1, 3);
        SendAreaCondition(player, &area, 5, 8);
        SendAreaCondition(player, &area, 6, 8);
        break;
    default: break;
    }
    SendAreaCondition(player, &area, 2, 8);
}

}  // namespace

S3RE_METHOD(0x00550900, ai::ComputerPlayer::ComputerPlayer);
S3RE_METHOD(0x00550a30, ai::ComputerPlayer::Init);

// 0x550900: Makes a computer player at the start of a game (or when a human player drops out of a network game).
ai::ComputerPlayer::ComputerPlayer(s3re::game::CGameData* gameData, MessageQueue* queue, std::uint32_t number,
                                   std::uint32_t first) {
    world = gameData;
    message_queue = queue;
    steps = 0;
    promotions = 0;
    player = number;
    setup_index = 0;
    data = nullptr;
    const auto firstByte = static_cast<std::uint8_t>(first);
    if (firstByte != 0) {
        InitAiGlobals();
    }
    if (g_aiMilitaryResetRequest == 0) {
        g_aiMilitaryResetRequest = firstByte;
    }
    Init();
}

// 0x550a30: Sets a computer player up: empty blackboard, its agents, the shared land evaluation with a record per
// economy area it owns, and the starting transport and production settings of those areas.
void ai::ComputerPlayer::Init() {
    const auto playerWord = static_cast<std::uint16_t>(player);
    timer274 = 0;
    // A word store: the player number and the byte after it.
    player_number = static_cast<std::uint8_t>(playerWord);
    unk273 = static_cast<std::uint8_t>(playerWord >> 8);
    unk276 = 0;
    timer278 = 0;
    unk27a = 0;
    timer27c = 0;
    AI_SetCurrentPlayer(this);
    std::fill(std::begin(handlers), std::end(handlers), kNoAgent);
    std::fill(std::begin(root_notes), std::end(root_notes), kNoNote);
    root_note_count = 0;
    std::fill(std::begin(pending_notes), std::end(pending_notes), kNoNote);
    pending_note_count = 0;
    std::fill(std::begin(active_notes), std::end(active_notes), kNoNote);
    active_note_count = 0;
    active_cursor = 0;
    std::fill(std::begin(doomed_notes), std::end(doomed_notes), kNoNote);
    doomed_note_count = 0;

    // 0x550b01: the agents.
    for (std::uint32_t k = 0; g_aiAgentKinds[k] != kEndOfKinds; k = (k + 1) & 0xffff) {
        AddAgent(AI_CreateAgent(g_aiAgentKinds[k]));
    }
    land_evaluation = AI_CEvaLand_Acquire();

    // 0x550b3e: the player's areas (the high-water mark re-read each time;
    // none at all for 0xffffffff).
    for (std::uint32_t area = 0;
         g_aiWorld.get()->area_high_water != kNoArea && area < g_aiWorld.get()->area_high_water + 1; ++area) {
        if (g_aiWorld.get()->areas[area].player == player) {
            StartArea(*this, area);
        }
    }
    if (g_aiMarkBuildingTypesPending == 1) {
        AI_MarkBuildingTypesInLandGrid();
        g_aiMarkBuildingTypesPending = 0;
    }
    this->area = kNoArea;
}

}  // namespace s3re::game
