#pragma once

// The handlers of CLogicThread::ExecuteCommands (0x535990), which the original has in one function. Analysis and the
// list of commands: re/execute_commands.md.
//   execute_commands.cpp        the loop (wait, dispatch, step grant), simple world commands, spells, ships
//   execute_commands_units.cpp  MoveUnits (0x09, 0x0d..0x0f)
//   execute_commands_trade.cpp  SetTradeRoute (0x12), SetWorkshopProduction (0x13)
//   execute_commands_areas.cpp  0x0a, 0x0b, 0x0c, 0x10 (area settings, garrison, carriers)
//   execute_commands_net.cpp    DestroyBuilding (0x06, with its message), the multiplayer/UI commands
//                               0xf2, 0xf4, 0xf7..0xff and the network messages 3, 4, 5, 6, 8, 0x22

#include "game/logic/logic_thread_layout.h"
#include "game/class_types.h"
#include "game/replacements.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::commands {

// Largest message: byte 2 (the size in bytes) is at most 255, so 63 dwords.
constexpr std::size_t kMessageDwords = 64;

// What keeps its value from one message to the next of a call. A handler that reads a field it didn't write for the
// same message reads what an earlier one left; each such field says which handler sets it.
struct FrameLocals {
    // The message being executed: a message shorter than the previous one leaves that message's later bytes in place.
    union {
        std::uint32_t dwords[kMessageDwords];
        std::uint8_t bytes[kMessageDwords * 4];
        struct {
            std::uint8_t header[12];
            char16_t text[(kMessageDwords * 4 - 12) / 2];  // the wide text
        } chat;                                            // the chat line message (network message 6)
    } message;
    // The step message pushed at the end: {0x20, 0, 8, 0, step}.
    std::uint8_t step_message[8];
    // The type 5 message the PlayerLost network message (3) pushes: {5, player, 8, 0, 0}, byte 1 set per use.
    std::uint8_t kill_message[8];
    // The 0x21 replies to the network: {0x21, id, 8, ?, player, ?, ?, ?} (commands 0xf7, 0xfa; network messages 3 and
    // 5). The bytes marked ? are 0; nobody reads them as far as known.
    std::uint8_t reply_message[8];
    // ChangeGarrison (0x0c, execute_commands_areas.cpp): the garrison sizes of the last tower or castle it saw
    // (soldiers, bowmen), which it uses again for another building of the player (quirk kept).
    std::uint32_t garrison_soldiers;
    std::uint32_t garrison_bowmen;
};

// What a handler works with.
struct Run {
    CLogicThread* thread;
    FrameLocals* frame;

    CGameData* world() const { return thread->world.get(); }
    // Byte `i` of the command's payload (message byte 4 + i).
    std::uint8_t Byte(std::size_t i) const { return frame->message.bytes[4 + i]; }
    // The payload bytes i, i + 1 as a big-endian 16-bit number (x, y,
    // building and settler numbers are sent this way).
    std::uint32_t Word(std::size_t i) const { return Byte(i) * 256u + Byte(i + 1); }
    // Message byte 1: the command id (Command messages) or a player.
    std::uint8_t Id() const { return frame->message.bytes[1]; }
};

namespace callee {
inline constexpr std::uintptr_t kWaitTime = 0x0040d0e0;
}  // namespace callee

// A player's settler groups: 100 places each, and how many are used (any bytes may come as player and group).
inline std::uint16_t* GroupSettlers(CGameData* world, std::uint32_t player, std::uint32_t group) {
    return &world->active_settlers[0][0][0] + (player * 10 + group) * 100;
}
inline std::int32_t& GroupLength(CGameData* world, std::uint32_t player, std::uint32_t group) {
    return *(&world->active_settler_counts[0][0] + (player * 10 + group));
}

// Pushes `dwordCount` dwords of `message` on the logic -> network queue, signalled.
void PushToNet(CLogicThread* thread, const void* message, std::uint32_t dwordCount);

// ---------------------------------------------------------------- UI refresh
// Most handlers end by asking the UI to redraw the open menu when it shows
// what the command changed (world refresh_ui = 1):
// 0x537084: the building is the selected one (0x7dfd6c) and the building menu (4) is open.
void RefreshIfBuildingShown(Run& run, std::uint32_t building);
// 0x53709f with its callers' checks: the command's player is the local
// player, the open menu is `menu` and its page (`page`, one of the menu's
// fields) equals `value`.
void RefreshIfMenuShows(Run& run, std::uint32_t player, std::int32_t menu, std::int32_t page, std::int32_t value);

// ---------------------------------------------------------------- handlers
// execute_commands.cpp
void PlaceBuilding(Run& run);        // 0x01
void ScrollCamera(Run& run);         // 0x02
void SetSettlerGroup(Run& run);      // 0x03
void SetBuildingWorking(Run& run);   // 0x04
void SetWorkArea(Run& run);          // 0x05
void ChangeGoodsPriority(Run& run);  // 0x07
void SetGoodsSetting(Run& run);      // 0x08
void SetAreaCondition(Run& run);     // 0x11
void SetShipyardDock(Run& run);      // 0x14
void CastSpell(Run& run);            // 0x15
void UnloadShip(Run& run);           // 0x16
void SetHarbourDock(Run& run);       // 0x17
void PromoteSoldiers(Run& run);      // 0x18
void LoadAmmunition(Run& run);       // 0x19
void HoldPosition(Run& run);         // 0x1b
void SetStorehouseGoods(Run& run);   // 0x1c
void RevealMap(Run& run);            // 0xf1
void PrioritizeSite(Run& run);       // 0xf5
void UnprioritizeSite(Run& run);     // 0xf6

// execute_commands_units.cpp
void MoveUnits(Run& run);  // 0x09, 0x0d, 0x0e, 0x0f

// execute_commands_trade.cpp
void SetTradeRoute(Run& run);          // 0x12
void SetWorkshopProduction(Run& run);  // 0x13

// execute_commands_areas.cpp
void ChangeTransportOrder(Run& run);  // 0x0a
void ChangeToolSettings(Run& run);    // 0x0b
void ChangeGarrison(Run& run);        // 0x0c
void ConvertCarriers(Run& run);       // 0x10

// execute_commands_net.cpp
void DestroyBuilding(Run& run);  // 0x06
void ClearPlayerFlag(Run& run);  // 0xf2
void SyncCheck(Run& run);        // 0xf4
void SaveRequest(Run& run);      // 0xf7
void SaveDone(Run& run);         // 0xf8
void SaveFailed(Run& run);       // 0xf9
void SaveAllowed(Run& run);      // 0xfa
void SyncRandomCheck(Run& run);  // 0xfb
void PlayerLost(Run& run);       // 0xfc
void PlayerWon(Run& run);        // 0xfd
void DropPlayer(Run& run);       // 0xfe
void PlayerLeft(Run& run);       // 0xff
// The network messages other than Command and StepGrant.
void NetPlayerLost(Run& run);       // 3
void NetFilmEnd(Run& run);          // 4
void NetKillPlayer(Run& run);       // 5
void NetInGameChat(Run& run);       // 6
void NetChecksumFailure(Run& run);  // 8
void NetLagReport(Run& run);        // 0x22

}  // namespace s3re::game::commands
