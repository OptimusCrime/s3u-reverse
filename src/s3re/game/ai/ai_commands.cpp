// The computer players' command senders (computer players A4, session 52;
// Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "How decisions
// reach the simulation"). The AI changes the game like a human player: it
// pushes 0x21 command messages (NetMessage::CommandRequest, byte 1 the
// CommandId, byte 2 the size, the payload from byte 4) on the logic->net
// queue with MessageQueue::Push (0x4309c0; thiscall (dwords, count,
// signal 1), count = size / 4), but only if GameSettings::IsHost (0x4318a0,
// g_gameSettings +0x7c) says this machine set up the game. EAX of the
// senders without a fixed result is IsHost's (not the host) or Push's.
//
// Economy senders, fastcall with pointer arguments, push on the current
// computer player's queue (g_aiPlayer->message_queue, read after IsHost).
// They build the message in an uninitialized stack buffer: the bytes they
// don't write (always header byte 3; payload bytes listed per function)
// are stack leftovers in the original and 0 in ours, a known difference:
// ExecuteCommands doesn't read them for these commands (its handlers read
// only the payload bytes listed below), so it changes nothing.
//
//   0x0058e220 AI::SendSetWorkArea(const u16* building, const u8* player,
//              stack const u16* x, const u16* y), ret 8, SetWorkArea (5),
//              12 bytes: x, y, building (words), player; left out: 11. If
//              the tile's area (AI_AreaAt) isn't the building's
//              (AI_BuildingArea), the tile first moves to the nearest one in
//              the building's area: map offsets 0..9899 of g_aiWorld added to
//              (x, y), on the map (unsigned, against CGameData::map_size),
//              area word equal; none found (or only at offset 9900): nothing
//              is sent and EAX = 9901 (the loop counter).
//   0x0058e5c0 AI::SendDestroyBuilding(const u16* building, const u8*
//              player), DestroyBuilding (6), 8 bytes: building, player; left
//              out: 7.
//   0x0058e630 AI::SendChangeGarrison(op, building, stack class) values,
//              ret 4, ChangeGarrison (12), 8 bytes: building (word, bits
//              8..15 and 0..7 of the dword), op, the stack byte. (Used by
//              0x573890 with the player as op? see the inventory.)
//   0x0058e6a0 AI::SendPlaceBuilding(const u16* x, const u16* y, stack
//              const u16* type, const u8* player), ret 8, PlaceBuilding (1),
//              12 bytes: x, y, type, player; left out: 11. The type's high
//              byte is always 0 (the original shifts the low byte right by 8).
//              EAX = 1.
//   0x0058e740 AI::SendChangeToolSettings(const u8* player, const u16* area,
//              stack const u8* kind, const u8* value), ret 8,
//              ChangeToolSettings (11), 12 bytes: kind, value, player, area;
//              left out: 9..11.
//   0x0058e7d0 AI::SendRaiseGoodsPriority(const u8* good, const u8* player,
//              stack const u16* area), ret 4, ChangeGoodsPriority (7): good,
//              1 (up), player, area; left out 9..11. EAX = 1.
//   0x0058e850 AI::SendPromoteSoldiers(const u8* player, const u8* kind),
//              PromoteSoldiers (24), 8 bytes: player, kind; left out 6, 7.
//   0x0058e8b0 AI::SendClearGoodsSetting(const u8* good, const u8* player,
//              stack const u16* area), ret 4, SetGoodsSetting (8): good, 0,
//              player, area; left out 9..11.
//   0x0058ea30 AI::SendSetAreaCondition(const u8* player, const u16* area,
//              stack const u8* kind, const u8* value), ret 8,
//              SetAreaCondition (17): kind, value, player, area; left out
//              9..11. EAX = 1.
//   0x0058eac0 AI::SendSetBuildingWorking(const u8* player, const u16*
//              building, stack const u8* working), ret 4, SetBuildingWorking
//              (4), 8 bytes: building, working, player. EAX = 1.
//   0x0058eb40 AI::SendToolSetting10(const u8* player, const u16* area,
//              stack const u8* value), ret 4, ChangeToolSettings (11) with
//              kind 10: 10, value, player, area; left out 9..11. EAX = 1.
//   0x0058ebc0 AI::SendChangeTransportOrder(const u8* player, const u16*
//              area, stack const u8* good, const u8* op), ret 8,
//              ChangeTransportOrder (10): good, op, player, area; left out
//              9..11. EAX = 1.
//   Not replaced: 0x0058e510 AI::SendPrioritizeSite. Its 8-byte message
//              leaves payload byte 2 (message byte 6) unwritten, and the
//              PrioritizeSite handler reads exactly that byte as the player
//              and does nothing unless it is the site's owner: whether the
//              command works depends on the original's stack leftovers,
//              which our code can't reproduce (open question, see
//              re/computer_players.md).
//
// Military senders, thiscall on g_aiCommandSender (0x7e5de8): the message
// is built in its buffer +0xc and pushed from there on g_aiMilitaryQueue
// (0x7e37c8). Bytes they don't write keep the previous command's values
// (reproduced: ours leaves them alone too). Words are written high byte
// first, from the low word of the dword arguments.
//
//   0x00590990 AI::SendCastSpell(player, priest, slot, x, y), ret 0x14,
//              CastSpell (21), 12 bytes: player, the spell (battle_spells
//              byte race * 3 + slot, race = the priest's Settler::race in
//              g_aiMapWorld; neither range-checked), x, y, priest.
//   0x00590a30 AI::SendMoveSettler(player, settler, x, y), ret 0x10: first
//              SetSettlerGroup (3): player, group 0, count word 1, the
//              settler; then MoveUnits (9): player, 0, x, y; bytes 10 and 11
//              stay. Each is sent if IsHost.
//   0x00590af0 AI::SendPatrolSettler: the same with MoveUnitsMode2 (14).
//   0x00590bb0 AI::QueueChangeGarrison(player, building, op), ret 0xc,
//              ChangeGarrison (12), 8 bytes: building, player, op.
//   0x00590c10 AI::SendConvertCarriers(player, kind, count, x, y), ret
//              0x14, ConvertCarriers (16), 12 bytes: kind, player, x, y,
//              count.
//   0x00590c80 AI::SendMoveGroup(player, group, x, y), ret 0x10: sends
//              nothing for an empty unit group (active_settler_counts; EAX =
//              the index player * 10 + group). Attack-move (MoveUnitsMode3,
//              15) instead of MoveUnits (9) when the group has no target
//              settler (AiGroupTarget::prey == 0) and either has the steal
//              flag, no target building (census) or defends. A defending
//              group asks AI::CountEnemyBowmenOnOwnLandNear 0x58a610 (on
//              0x7e5de4: x, y of its first member, distance 30, player)
//              and stays put while that is above 0 (EAX = the count). 12
//              bytes: player, group, x, y.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/logic/logic_thread_layout.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const void* dwords, std::int32_t count,
                                         std::int32_t signal);  // tooling/replay/command_log.cpp (the hook on
                                                                // MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::int32_t __fastcall AI_CountEnemyBowmenOnTerritoryNear(void*, void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_enemy_search.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kIsHost = 0x004318a0;          // GameSettings::IsHost
constexpr std::uintptr_t kPush = 0x004309c0;            // MessageQueue::Push
constexpr std::uintptr_t kBuildingArea = 0x00599610;    // AI_BuildingArea
constexpr std::uintptr_t kAreaAt = 0x005995c0;          // AI_AreaAt
constexpr std::uintptr_t kCountEnemyBowmen = 0x0058a610;  // AI::CountEnemyBowmenOnOwnLandNear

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

std::uint32_t IsHost() {
    return g_gameSettings->IsHost();
}

void Push(MessageQueue* queue, const std::uint8_t* message) {
    S3RE_CALL(kPush, replay::Hooked_MessageQueue_Push)(queue, nullptr, message, message[kSizeByte] >> 2, 1);
}

// Sends a finished message on the current computer player's queue (if this
// machine is the host).
void SendFromPlayer(const std::uint8_t* message) {
    if (Low(IsHost()) != 0) {
        Push(g_aiPlayer.get()->message_queue, message);
    }
}

// The same for the military senders' buffer and queue.
void SendFromSender(AiCommandSender* sender) {
    if (Low(IsHost()) != 0) {
        Push(g_aiMilitaryQueue, sender->message);
    }
}

// The economy senders' area commands: two payload bytes, player, area.
void SendAreaCommand(CommandId id, std::uint8_t first, std::uint8_t second, std::uint8_t player,
                              std::uint16_t area) {
    Message message{};
    Header(message, id, kLongCommand);
    message[4] = first;
    message[5] = second;
    message[6] = player;
    PutWord(&message[7], area);
    SendFromPlayer(message);
}

}  // namespace

// The hooks' types.
using PtrPtrFn = std::uint32_t(__fastcall*)(const void* a, const void* b);
using PtrPtrStackFn = std::uint32_t(__fastcall*)(const void* a, const void* b, const void* c);
using PtrPtrStack2Fn = std::uint32_t(__fastcall*)(const void* a, const void* b, const void* c, const void* d);
using GarrisonFn = std::uint32_t(__fastcall*)(std::uint32_t op, std::uint32_t building, std::uint32_t third);
using Sender4Fn = std::uint32_t(__fastcall*)(AiCommandSender* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d);
using Sender3Fn = std::uint32_t(__fastcall*)(AiCommandSender* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);
using Sender5Fn = std::uint32_t(__fastcall*)(AiCommandSender* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d, std::uint32_t e);

void __fastcall AI_SendSetWorkArea(const void* building, const void* player, const void* x, const void* y);
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player);
void __fastcall AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third);
void __fastcall AI_SendPlaceBuilding(const void* x, const void* y, const void* type, const void* player);
void __fastcall AI_SendChangeToolSettings(const void* player, const void* area, const void* kind,
                                                   const void* value);
void __fastcall AI_SendRaiseGoodsPriority(const void* good, const void* player, const void* area);
void __fastcall AI_SendPromoteSoldiers(const void* player, const void* kind);
void __fastcall AI_SendClearGoodsSetting(const void* good, const void* player, const void* area);
void __fastcall AI_SendSetAreaCondition(const void* player, const void* area, const void* kind,
                                                 const void* value);
void __fastcall AI_SendSetBuildingWorking(const void* player, const void* building, const void* working);
void __fastcall AI_SendToolSetting10(const void* player, const void* area, const void* value);
void __fastcall AI_SendChangeTransportOrder(const void* player, const void* area, const void* good,
                                                     const void* op);
void __fastcall AI_SendCastSpell(AiCommandSender* self, void* edx, std::uint32_t player,
                                          std::uint32_t priest, std::uint32_t slot, std::uint32_t x, std::uint32_t y);
void __fastcall AI_SendMoveSettler(AiCommandSender* self, void* edx, std::uint32_t player,
                                            std::uint32_t settler, std::uint32_t x, std::uint32_t y);
void __fastcall AI_SendPatrolSettler(AiCommandSender* self, void* edx, std::uint32_t player,
                                              std::uint32_t settler, std::uint32_t x, std::uint32_t y);
void __fastcall AI_QueueChangeGarrison(AiCommandSender* self, void* edx, std::uint32_t player,
                                                std::uint32_t building, std::uint32_t op);
void __fastcall AI_SendConvertCarriers(AiCommandSender* self, void* edx, std::uint32_t player,
                                                std::uint32_t kind, std::uint32_t count, std::uint32_t x,
                                                std::uint32_t y);
void __fastcall AI_SendMoveGroup(AiCommandSender* self, void* edx, std::uint32_t player, std::uint32_t group,
                                          std::uint32_t x, std::uint32_t y);

S3RE_HOOK(0x0058e220, AI_SendSetWorkArea, decltype(&AI_SendSetWorkArea), Original_AI_SendSetWorkArea, AI_SendSetWorkArea);
S3RE_HOOK(0x0058e5c0, AI_SendDestroyBuilding, decltype(&AI_SendDestroyBuilding), Original_AI_SendDestroyBuilding, AI_SendDestroyBuilding);
S3RE_HOOK(0x0058e630, AI_SendChangeGarrison, decltype(&AI_SendChangeGarrison), Original_AI_SendChangeGarrison, AI_SendChangeGarrison);
S3RE_HOOK(0x0058e6a0, AI_SendPlaceBuilding, decltype(&AI_SendPlaceBuilding), Original_AI_SendPlaceBuilding, AI_SendPlaceBuilding);
S3RE_HOOK(0x0058e740, AI_SendChangeToolSettings, decltype(&AI_SendChangeToolSettings), Original_AI_SendChangeToolSettings,
          AI_SendChangeToolSettings);
S3RE_HOOK(0x0058e7d0, AI_SendRaiseGoodsPriority, decltype(&AI_SendRaiseGoodsPriority), Original_AI_SendRaiseGoodsPriority,
          AI_SendRaiseGoodsPriority);
S3RE_HOOK(0x0058e850, AI_SendPromoteSoldiers, decltype(&AI_SendPromoteSoldiers), Original_AI_SendPromoteSoldiers, AI_SendPromoteSoldiers);
S3RE_HOOK(0x0058e8b0, AI_SendClearGoodsSetting, decltype(&AI_SendClearGoodsSetting), Original_AI_SendClearGoodsSetting,
          AI_SendClearGoodsSetting);
S3RE_HOOK(0x0058ea30, AI_SendSetAreaCondition, decltype(&AI_SendSetAreaCondition), Original_AI_SendSetAreaCondition,
          AI_SendSetAreaCondition);
S3RE_HOOK(0x0058eac0, AI_SendSetBuildingWorking, decltype(&AI_SendSetBuildingWorking), Original_AI_SendSetBuildingWorking,
          AI_SendSetBuildingWorking);
S3RE_HOOK(0x0058eb40, AI_SendToolSetting10, decltype(&AI_SendToolSetting10), Original_AI_SendToolSetting10, AI_SendToolSetting10);
S3RE_HOOK(0x0058ebc0, AI_SendChangeTransportOrder, decltype(&AI_SendChangeTransportOrder), Original_AI_SendChangeTransportOrder,
          AI_SendChangeTransportOrder);
S3RE_HOOK(0x00590990, AI_SendCastSpell, decltype(&AI_SendCastSpell), Original_AI_SendCastSpell, AI_SendCastSpell);
S3RE_HOOK(0x00590a30, AI_SendMoveSettler, decltype(&AI_SendMoveSettler), Original_AI_SendMoveSettler, AI_SendMoveSettler);
S3RE_HOOK(0x00590af0, AI_SendPatrolSettler, decltype(&AI_SendPatrolSettler), Original_AI_SendPatrolSettler, AI_SendPatrolSettler);
S3RE_HOOK(0x00590bb0, AI_QueueChangeGarrison, decltype(&AI_QueueChangeGarrison), Original_AI_QueueChangeGarrison, AI_QueueChangeGarrison);
S3RE_HOOK(0x00590c10, AI_SendConvertCarriers, decltype(&AI_SendConvertCarriers), Original_AI_SendConvertCarriers, AI_SendConvertCarriers);
S3RE_HOOK(0x00590c80, AI_SendMoveGroup, decltype(&AI_SendMoveGroup), Original_AI_SendMoveGroup, AI_SendMoveGroup);

namespace {

const std::uint8_t& Byte(const void* p) { return *static_cast<const std::uint8_t*>(p); }
const std::uint16_t& Word(const void* p) { return *static_cast<const std::uint16_t*>(p); }

}  // namespace

// Purpose: Tells a production building where to work (a forester's or
// woodcutter's work area), moved into the building's economy area first;
// sent by the computer players.
void __fastcall AI_SendSetWorkArea(const void* building, const void* player, const void* xPtr,
                                            const void* yPtr) {
    std::uint32_t x = Word(xPtr);
    std::uint32_t y = Word(yPtr);
    const std::uint32_t number = Word(building);
    using AreaFn = std::uint32_t(__fastcall*)(const void* a, const void* b);
    const auto buildingArea = static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number)));
    const auto tileArea = static_cast<std::uint16_t>(S3RE_CALL(kAreaAt, AI_AreaAt)(&Word(xPtr), &Word(yPtr)));
    if (tileArea != buildingArea) {
        // 0x58e26f..0x58e2f7: the nearest tile of the building's area.
        const CGameData* world = g_aiWorld;
        const std::uint32_t size = world->map_size;
        bool found = false;
        for (std::uint32_t i = 0;; ++i) {
            const std::uint32_t tx = world->offsets[i].dx + (x & 0xffff);
            const std::uint32_t ty = world->offsets[i].dy + (y & 0xffff);
            if (tx < size && ty < size && (&world->tiles[0][0])[tx * kMapRowTiles + ty].area == buildingArea) {
                x = tx;
                y = ty;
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
    PutWord(&message[8], Word(building));
    message[10] = Byte(player);
    SendFromPlayer(message);
}

// Purpose: Tears down a building of a computer player.
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player) {
    Message message{};
    Header(message, CommandId::DestroyBuilding, kShortCommand);
    PutWord(&message[4], Word(building));
    message[6] = Byte(player);
    SendFromPlayer(message);
}

// Purpose: Changes the soldiers a computer player wants in a tower or
// castle (probably). Its caller AI::OnBuildingFinished 0x573890 passes
// (owner, building, 1) for a finished large tower or castle.
void __fastcall AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third) {
    Message message{};
    Header(message, CommandId::ChangeGarrison, kShortCommand);
    PutWord(&message[4], building);
    message[6] = Low(op);
    message[7] = Low(third);
    SendFromPlayer(message);
}

// Purpose: Places a new building site for a computer player.
void __fastcall AI_SendPlaceBuilding(const void* x, const void* y, const void* type, const void* player) {
    Message message{};
    Header(message, CommandId::PlaceBuilding, kLongCommand);
    PutWord(&message[4], Word(x));
    PutWord(&message[6], Word(y));
    message[8] = 0;  // the original shifts the type's low byte right by 8
    message[9] = Byte(type);
    message[10] = Byte(player);
    SendFromPlayer(message);
}

// Purpose: Changes one of the tool-making settings of a computer player's
// economy area.
void __fastcall AI_SendChangeToolSettings(const void* player, const void* area, const void* kind,
                                                   const void* value) {
    SendAreaCommand(CommandId::ChangeToolSettings, Byte(kind), Byte(value), Byte(player), Word(area));
}

// Purpose: Raises the delivery priority of a good in a computer player's
// economy area by one step.
void __fastcall AI_SendRaiseGoodsPriority(const void* good, const void* player, const void* area) {
    SendAreaCommand(CommandId::ChangeGoodsPriority, Byte(good), 1, Byte(player), Word(area));
}

// Purpose: Promotes a computer player's soldiers of a kind (paid with
// mana).
void __fastcall AI_SendPromoteSoldiers(const void* player, const void* kind) {
    Message message{};
    Header(message, CommandId::PromoteSoldiers, kShortCommand);
    message[4] = Byte(player);
    message[5] = Byte(kind);
    SendFromPlayer(message);
}

// Purpose: Sets a goods setting of a computer player's economy area to 0
// (probably: stops a good from being stored or produced there).
void __fastcall AI_SendClearGoodsSetting(const void* good, const void* player, const void* area) {
    SendAreaCommand(CommandId::SetGoodsSetting, Byte(good), 0, Byte(player), Word(area));
}

// Purpose: Switches an area condition of a computer player's economy area
// (e.g. its "force production" switch, 0x572fc0).
void __fastcall AI_SendSetAreaCondition(const void* player, const void* area, const void* kind,
                                                 const void* value) {
    SendAreaCommand(CommandId::SetAreaCondition, Byte(kind), Byte(value), Byte(player), Word(area));
}

// Purpose: Lets a computer player's building work or stop working.
void __fastcall AI_SendSetBuildingWorking(const void* player, const void* building, const void* working) {
    Message message{};
    Header(message, CommandId::SetBuildingWorking, kShortCommand);
    PutWord(&message[4], Word(building));
    message[6] = Byte(working);
    message[7] = Byte(player);
    SendFromPlayer(message);
}

// Purpose: Sets the tool setting of kind 10 of a computer player's economy
// area.
void __fastcall AI_SendToolSetting10(const void* player, const void* area, const void* value) {
    SendAreaCommand(CommandId::ChangeToolSettings, kToolSetting10, Byte(value), Byte(player), Word(area));
}

// Purpose: Moves a good in the transport order of a computer player's
// economy area.
void __fastcall AI_SendChangeTransportOrder(const void* player, const void* area, const void* good,
                                                     const void* op) {
    SendAreaCommand(CommandId::ChangeTransportOrder, Byte(good), Byte(op), Byte(player), Word(area));
}

// Purpose: Has a computer player's priest cast one of its race's battle
// spells at a place.
void __fastcall AI_SendCastSpell(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                          std::uint32_t priest, std::uint32_t slot, std::uint32_t x,
                                          std::uint32_t y) {
    const std::uint32_t race = Value(g_aiMapWorld.get()->settlers[priest].race);  // (not range-checked)
    std::uint8_t* message = self->message;
    Header(message, CommandId::CastSpell, kLongCommand);
    message[4] = Low(player);
    message[5] = (&self->battle_spells[0][0])[race * 3 + slot];  // (not range-checked)
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    PutWord(&message[10], priest);
    SendFromSender(self);
}

namespace {

// 0x590a30 / 0x590af0: puts one settler into the player's scratch unit
// group 0 (SetSettlerGroup), then moves the group (`move`: MoveUnits or a
// variant). Bytes 10 and 11 keep their earlier values.
void MoveOneSettler(AiCommandSender* self, CommandId move, std::uint32_t player, std::uint32_t settler,
                             std::uint32_t x, std::uint32_t y) {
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

// Purpose: Sends a single settler of a computer player (e.g. a hunter
// after an enemy thief) to a place.
void __fastcall AI_SendMoveSettler(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                            std::uint32_t settler, std::uint32_t x, std::uint32_t y) {
    MoveOneSettler(self, CommandId::MoveUnits, player, settler, x, y);
}

// Purpose: The same with the second movement mode (probably patrolling or
// a forced march).
void __fastcall AI_SendPatrolSettler(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                              std::uint32_t settler, std::uint32_t x, std::uint32_t y) {
    MoveOneSettler(self, CommandId::MoveUnitsMode2, player, settler, x, y);
}

// Purpose: Changes the soldiers a computer player wants in a tower or
// castle (from the military AI).
void __fastcall AI_QueueChangeGarrison(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                                std::uint32_t building, std::uint32_t op) {
    std::uint8_t* message = self->message;
    Header(message, CommandId::ChangeGarrison, kShortCommand);
    PutWord(&message[4], building);
    message[6] = Low(player);
    message[7] = Low(op);
    SendFromSender(self);
}

// Purpose: Turns some of a computer player's carriers into specialists
// (geologists, thieves, pioneers) near a place.
void __fastcall AI_SendConvertCarriers(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                                std::uint32_t kind, std::uint32_t count, std::uint32_t x,
                                                std::uint32_t y) {
    std::uint8_t* message = self->message;
    Header(message, CommandId::ConvertCarriers, kLongCommand);
    message[4] = Low(kind);
    message[5] = Low(player);
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    message[10] = Low(count);
    SendFromSender(self);
}

// Purpose: Sends a computer player's unit group to a place, attacking on
// the way when it goes for a building (or defends); a defending group stays
// while enemy bowmen are near.
void __fastcall AI_SendMoveGroup(AiCommandSender* self, void* /*edx*/, std::uint32_t player,
                                          std::uint32_t group, std::uint32_t x, std::uint32_t y) {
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
        const std::int32_t bowmen = S3RE_CALL(kCountEnemyBowmen, AI_CountEnemyBowmenOnTerritoryNear)(
            &g_aiEnemySearch.get(), nullptr, first.x, first.y, kGuardDistance, player);
        if (bowmen > 0) {
            return;
        }
    }
    std::uint8_t* message = self->message;
    Header(message, attack ? CommandId::MoveUnitsMode3 : CommandId::MoveUnits, kLongCommand);
    message[4] = Low(player);
    message[5] = Low(group);
    PutWord(&message[6], x);
    PutWord(&message[8], y);
    SendFromSender(self);
}

}  // namespace s3re::game
