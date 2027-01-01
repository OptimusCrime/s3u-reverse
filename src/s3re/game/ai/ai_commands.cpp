// The computer players' command senders (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "How decisions reach the
// simulation"). The AI changes the game like a human player: it puts command messages (NetMessage::CommandRequest) on
// the queue to the network, but only on the machine that set up the game.
//
// The economy senders use the current computer player's queue, the military senders (AiCommandSender) a message buffer
// and a queue of their own: bytes they don't write keep the previous command's values, and words are written high byte
// first.

#include "game/ai/ai_commands.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/logic/logic_thread_layout.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

namespace {

constexpr std::size_t kSizeByte = 2;
constexpr std::uint8_t kShortCommand = 8;
constexpr std::uint8_t kLongCommand = 12;

constexpr std::uint32_t kWorkAreaSearchOffsets = 9900;  // offsets 0..9900 are tried, a find at 9900 is dropped
constexpr std::uint32_t kGuardDistance = 30;            // 0x590c80: enemy bowmen this close keep a defender put
constexpr std::uint8_t kToolSetting10 = 10;

using Message = std::uint8_t[kLongCommand];

std::uint8_t High(std::uint32_t value) { return static_cast<std::uint8_t>(value >> 8); }
std::uint8_t Low(std::uint32_t value) { return static_cast<std::uint8_t>(value); }

void Header(std::uint8_t* message, CommandId id, std::uint8_t size) {
    message[0] = Value(NetMessage::CommandRequest);
    message[1] = Value(id);
    message[kSizeByte] = size;
}

// A word, high byte first (as the handlers read it, ExecuteCommands' Word).
void PutWord(std::uint8_t* at, std::uint32_t value) {
    at[0] = High(value);
    at[1] = Low(value);
}

bool IsHost() { return Low(g_gameSettings->IsHost()) != 0; }

void Push(MessageQueue* queue, const std::uint8_t* message) {
    replay::Hooked_MessageQueue_Push(queue, message, message[kSizeByte] >> 2, 1);
}

// Sends a finished message on the current computer player's queue (if this
// machine is the host).
void SendFromPlayer(const std::uint8_t* message) {
    if (IsHost()) {
        Push(g_aiPlayer.get()->message_queue, message);
    }
}

// The same for the military senders' buffer and queue.
void SendFromSender(AiCommandSender* sender) {
    if (IsHost()) {
        Push(g_aiMilitaryQueue, sender->message);
    }
}

// The economy senders' area commands: two payload bytes, player, area.
void SendAreaCommand(CommandId id, std::uint8_t first, std::uint8_t second, std::uint8_t player, std::uint16_t area) {
    Message message{};
    Header(message, id, kLongCommand);
    message[4] = first;
    message[5] = second;
    message[6] = player;
    PutWord(&message[7], area);
    SendFromPlayer(message);
}

}  // namespace

S3RE_FUNCTION(0x0058e220, AI_SendSetWorkArea);
S3RE_FUNCTION(0x0058e5c0, AI_SendDestroyBuilding);
S3RE_FUNCTION(0x0058e630, AI_SendChangeGarrison);
S3RE_FUNCTION(0x0058e6a0, AI_SendPlaceBuilding);
S3RE_FUNCTION(0x0058e740, AI_SendChangeToolSettings);
S3RE_FUNCTION(0x0058e7d0, AI_SendRaiseGoodsPriority);
S3RE_FUNCTION(0x0058e850, AI_SendPromoteSoldiers);
S3RE_FUNCTION(0x0058e8b0, AI_SendClearGoodsSetting);
S3RE_FUNCTION(0x0058ea30, AI_SendSetAreaCondition);
S3RE_FUNCTION(0x0058eac0, AI_SendSetBuildingWorking);
S3RE_FUNCTION(0x0058eb40, AI_SendToolSetting10);
S3RE_FUNCTION(0x0058ebc0, AI_SendChangeTransportOrder);
S3RE_METHOD(0x00590990, ai::AiCommandSender::SendCastSpell);
S3RE_METHOD(0x00590a30, ai::AiCommandSender::SendMoveSettler);
S3RE_METHOD(0x00590af0, ai::AiCommandSender::SendPatrolSettler);
S3RE_METHOD(0x00590bb0, ai::AiCommandSender::QueueChangeGarrison);
S3RE_METHOD(0x00590c10, ai::AiCommandSender::SendConvertCarriers);
S3RE_METHOD(0x00590c80, ai::AiCommandSender::SendMoveGroup);

// 0x58e220: Tells a production building where to work (a forester's or woodcutter's work area); sent by the computer
// players. A tile in another economy area than the building's moves to the nearest one in the building's area; without
// one, nothing is sent.
void AI_SendSetWorkArea(std::uint16_t building, std::uint8_t player, std::uint16_t x, std::uint16_t y) {
    const std::uint16_t buildingArea = AI_BuildingArea(building);
    if (AI_AreaAt(x, y) != buildingArea) {
        // The nearest tile of the building's area.
        const CGameData* world = g_aiWorld;
        const std::uint32_t size = world->map_size;
        bool found = false;
        for (std::uint32_t i = 0;; ++i) {
            const std::uint32_t tx = world->offsets[i].dx + x;
            const std::uint32_t ty = world->offsets[i].dy + y;
            if (tx < size && ty < size && (&world->tiles[0][0])[tx * kMapRowTiles + ty].area == buildingArea) {
                x = static_cast<std::uint16_t>(tx);
                y = static_cast<std::uint16_t>(ty);
                found = true;
            }
            if (i + 1 > kWorkAreaSearchOffsets) {
                return;
            }
            if (found) {
                break;
            }
        }
    }
    Message message{};
    Header(message, CommandId::SetWorkArea, kLongCommand);
    PutWord(&message[4], x);
    PutWord(&message[6], y);
    PutWord(&message[8], building);
    message[10] = player;
    SendFromPlayer(message);
}

// 0x58e5c0: Tears down a building of a computer player.
void AI_SendDestroyBuilding(std::uint16_t building, std::uint8_t player) {
    Message message{};
    Header(message, CommandId::DestroyBuilding, kShortCommand);
    PutWord(&message[4], building);
    message[6] = player;
    SendFromPlayer(message);
}

// 0x58e630: Changes the soldiers a computer player wants in a tower or castle (probably). AI_OnBuildingFinished passes
// (owner, building, 1) for a finished large tower or castle.
void AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third) {
    Message message{};
    Header(message, CommandId::ChangeGarrison, kShortCommand);
    PutWord(&message[4], building);
    message[6] = Low(op);
    message[7] = Low(third);
    SendFromPlayer(message);
}

// 0x58e6a0: Places a new building site for a computer player.
void AI_SendPlaceBuilding(std::uint16_t x, std::uint16_t y, std::uint8_t type, std::uint8_t player) {
    Message message{};
    Header(message, CommandId::PlaceBuilding, kLongCommand);
    PutWord(&message[4], x);
    PutWord(&message[6], y);
    message[8] = 0;  // the type's high byte is never sent
    message[9] = type;
    message[10] = player;
    SendFromPlayer(message);
}

// 0x58e740: Changes one of the tool-making settings of a computer player's economy area.
void AI_SendChangeToolSettings(std::uint8_t player, std::uint16_t area, std::uint8_t kind, std::uint8_t value) {
    SendAreaCommand(CommandId::ChangeToolSettings, kind, value, player, area);
}

// 0x58e7d0: Raises the delivery priority of a good in a computer player's economy area by one step.
void AI_SendRaiseGoodsPriority(std::uint8_t good, std::uint8_t player, std::uint16_t area) {
    SendAreaCommand(CommandId::ChangeGoodsPriority, good, 1, player, area);
}

// 0x58e850: Promotes a computer player's soldiers of a kind (paid with mana).
void AI_SendPromoteSoldiers(std::uint8_t player, std::uint8_t kind) {
    Message message{};
    Header(message, CommandId::PromoteSoldiers, kShortCommand);
    message[4] = player;
    message[5] = kind;
    SendFromPlayer(message);
}

// 0x58e8b0: Sets a goods setting of a computer player's economy area to 0 (probably: stops a good from being stored or
// produced there).
void AI_SendClearGoodsSetting(std::uint8_t good, std::uint8_t player, std::uint16_t area) {
    SendAreaCommand(CommandId::SetGoodsSetting, good, 0, player, area);
}

// 0x58ea30: Switches an area condition of a computer player's economy area (e.g. its "force production" switch,
// COMP_ForceProduction).
void AI_SendSetAreaCondition(std::uint8_t player, std::uint16_t area, std::uint8_t kind, std::uint8_t value) {
    SendAreaCommand(CommandId::SetAreaCondition, kind, value, player, area);
}

// 0x58eac0: Lets a computer player's building work or stop working.
void AI_SendSetBuildingWorking(std::uint8_t player, std::uint16_t building, bool working) {
    Message message{};
    Header(message, CommandId::SetBuildingWorking, kShortCommand);
    PutWord(&message[4], building);
    message[6] = working ? 1 : 0;
    message[7] = player;
    SendFromPlayer(message);
}

// 0x58eb40: Sets the tool setting of kind 10 of a computer player's economy area.
void AI_SendToolSetting10(std::uint8_t player, std::uint16_t area, std::uint8_t value) {
    SendAreaCommand(CommandId::ChangeToolSettings, kToolSetting10, value, player, area);
}

// 0x58ebc0: Moves a good in the transport order of a computer player's economy area.
void AI_SendChangeTransportOrder(std::uint8_t player, std::uint16_t area, std::uint8_t good, std::uint8_t op) {
    SendAreaCommand(CommandId::ChangeTransportOrder, good, op, player, area);
}

// 0x590990: Has a computer player's priest cast one of its race's battle spells at a place.
void ai::AiCommandSender::SendCastSpell(std::uint32_t player, std::uint32_t priest, std::uint32_t slot, std::uint32_t x,
                                        std::uint32_t y) {
    const std::uint32_t race = Value(g_aiMapWorld.get()->settlers[priest].race);  // (not range-checked)
    std::uint8_t* message = this->message;
    Header(message, CommandId::CastSpell, kLongCommand);
    message[4] = Low(player);
    message[5] = (&battle_spells[0][0])[race * 3 + slot];  // (not range-checked)
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    PutWord(&message[10], priest);
    SendFromSender(this);
}

namespace {

// Puts one settler into the player's scratch unit group 0 (SetSettlerGroup), then moves the group (`move`: MoveUnits or a
// variant).
void MoveOneSettler(AiCommandSender* self, CommandId move, std::uint32_t player, std::uint32_t settler, std::uint32_t x,
                    std::uint32_t y) {
    constexpr std::uint8_t kScratchGroup = 0;
    std::uint8_t* message = self->message;
    Header(message, CommandId::SetSettlerGroup, kLongCommand);
    message[4] = Low(player);
    message[5] = kScratchGroup;
    PutWord(&message[6], 1);  // one settler
    PutWord(&message[8], settler);
    SendFromSender(self);
    Header(message, move, kLongCommand);
    message[4] = Low(player);
    message[5] = kScratchGroup;
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    SendFromSender(self);
}

}  // namespace

// 0x590a30: Sends a single settler of a computer player (e.g. a hunter after an enemy thief) to a place.
void ai::AiCommandSender::SendMoveSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x,
                                          std::uint32_t y) {
    MoveOneSettler(this, CommandId::MoveUnits, player, settler, x, y);
}

// 0x590af0: The same with the second movement mode (probably patrolling or a forced march).
void ai::AiCommandSender::SendPatrolSettler(std::uint32_t player, std::uint32_t settler, std::uint32_t x,
                                            std::uint32_t y) {
    MoveOneSettler(this, CommandId::MoveUnitsMode2, player, settler, x, y);
}

// 0x590bb0: Changes the soldiers a computer player wants in a tower or castle (from the military AI).
void ai::AiCommandSender::QueueChangeGarrison(std::uint32_t player, std::uint32_t building, std::uint32_t op) {
    std::uint8_t* message = this->message;
    Header(message, CommandId::ChangeGarrison, kShortCommand);
    PutWord(&message[4], building);
    message[6] = Low(player);
    message[7] = Low(op);
    SendFromSender(this);
}

// 0x590c10: Turns some of a computer player's carriers into specialists (geologists, thieves, pioneers) near a place.
void ai::AiCommandSender::SendConvertCarriers(std::uint32_t player, std::uint32_t kind, std::uint32_t count,
                                              std::uint32_t x, std::uint32_t y) {
    std::uint8_t* message = this->message;
    Header(message, CommandId::ConvertCarriers, kLongCommand);
    message[4] = Low(kind);
    message[5] = Low(player);
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    message[10] = Low(count);
    SendFromSender(this);
}

// 0x590c80: Sends a computer player's unit group to a place, attacking on the way when it goes for a building (or
// defends); a defending group stays while enemy bowmen are near.
void ai::AiCommandSender::SendMoveGroup(std::uint32_t player, std::uint32_t group, std::uint32_t x, std::uint32_t y) {
    const CGameData* world = g_aiMapWorld;
    const std::uint32_t index = player * kUnitGroups + group;  // (not range-checked)
    if ((&world->active_settler_counts[0][0])[index] == 0) {
        return;
    }
    const AiGroupOrders& orders = g_aiGroupOrders.get();
    const AiAgentData& census = g_aiCensus.get();
    const std::uint8_t defending = (&census.group_defending[0][0])[index];
    bool attack = false;
    if ((&orders.group_targets[0][0])[index].prey == 0) {
        attack = (&orders.group_flags[0][0])[index] != 0 || (&census.group_target_buildings[0][0])[index] == 0 ||
                 defending != 0;
    }
    if ((&census.group_defending[0][0])[index] != 0) {
        const layout::Settler& first = world->settlers[(&world->active_settlers[0][0][0])[index * 100]];
        const std::int32_t bowmen = AI_CountEnemyBowmenOnTerritoryNear(first.x, first.y, kGuardDistance, player);
        if (bowmen > 0) {
            return;
        }
    }
    std::uint8_t* message = this->message;
    Header(message, attack ? CommandId::MoveUnitsMode3 : CommandId::MoveUnits, kLongCommand);
    message[4] = Low(player);
    message[5] = Low(group);
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    SendFromSender(this);
}

// 0x58e510: Lets a computer player give one of its construction sites priority (its stonecutter sites during a stone
// emergency), while fewer than 10 of its building requests are open. The command's player byte was never written by the
// original; it is 0 here, as in the games observed (docs/known_differences.md), so the command does nothing for another
// player's site.
void AI_SendPrioritizeSite(std::uint32_t building, std::uint8_t player) {
    constexpr std::uint8_t kSiteRequested = 0x01;   // Building::request_flags bit 0
    constexpr std::uint16_t kMaxOpenRequests = 10;  // Player::settler_lists[2]
    constexpr std::size_t kOpenRequests = 2;
    const CGameData* world = g_aiWorld;
    const layout::Building& site = (&world->buildings[0])[building];  // (not range-checked)
    if (site.buildup == 0 || (&world->players[0])[player].settler_lists[kOpenRequests] >= kMaxOpenRequests ||
        (site.request_flags & kSiteRequested) == 0) {
        return;
    }
    Message message{};
    Header(message, CommandId::PrioritizeSite, kShortCommand);
    PutWord(&message[4], building);
    SendFromPlayer(message);
}

S3RE_FUNCTION(0x0058e510, AI_SendPrioritizeSite);

}  // namespace s3re::game
