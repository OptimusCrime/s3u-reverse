// --give-up-at <tick> (S3RE_GIVE_UP_AT): at that game tick the local player
// demolishes all of its military buildings (small and large towers,
// castles), as a human player could with the demolish button. Without any
// map victory condition CheckVictoryConditions 0x5145c0 then decides "lost"
// for this player and "won" for the last team with military buildings, so a
// network game ends the normal way: Step sends 0xfc / 0xfd and
// SendGameStatusToLobby 0x540500 reports the result to the lobby server
// (tools/check_multiplayer.py --give-up).
//
// The commands are DestroyBuilding (6) messages, 8 bytes: [CommandRequest,
// 6, size 8, 0, building (high byte first), player, 0], the layout of
// AI::SendDestroyBuilding 0x58e5c0, pushed on the logic thread's queue to the
// network thread (+0x3c4) like the commands of the game's own UI. Runs after
// the logic step, on the logic thread, in original mode too.
//
// --finish-at <tick> (S3RE_FINISH_AT): at that game tick the game is
// finished as the "yes" of the quit confirmation (menu 7, page 1) does:
// CLogicThread::FinishGame 0x53e720 on the logic thread (final scores and
// ranks, message 0x801 to the application: the game ends and the menus
// open with the statistics). With --give-up-at before it, a single-player
// game ends lost (tools/check_menus.py, script game-end).

#include "game/call.h"
#include "system/environment.h"
#include "tooling/give_up.h"

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kPush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);  // MessageQueue::Push
S3RE_CODE_CONSTANT std::uintptr_t kFinishGame = S3RE_CODE(0x0053e720, CLogicThread_FinishGame);  // CLogicThread::FinishGame
constexpr std::uint8_t kNoOwner = 0xff;       // Building::owner of a free record
constexpr std::uint8_t kCommandBytes = 8;
constexpr std::uint32_t kSignal = 1;

std::uint32_t TickFromEnvironment(const char* name) {
    char text[32] = {};
    const DWORD length = LauncherOption(name, text, sizeof(text));
    return (length > 0 && length < sizeof(text)) ? static_cast<std::uint32_t>(std::strtoul(text, nullptr, 10)) : 0U;
}

// S3RE_GIVE_UP_AT, or 0 if unset.
std::uint32_t GiveUpTick() {
    static const std::uint32_t value = TickFromEnvironment("S3RE_GIVE_UP_AT");
    return value;
}

// S3RE_FINISH_AT, or 0 if unset.
std::uint32_t FinishTick() {
    static const std::uint32_t value = TickFromEnvironment("S3RE_FINISH_AT");
    return value;
}

bool g_finished = false;  // only touched by the logic thread

bool g_done = false;  // only touched by the logic thread

bool IsMilitary(const game::layout::Building& building) {
    const game::BuildingType type = game::TypeOf(building);
    return type == game::BuildingType::SmallTower || type == game::BuildingType::LargeTower ||
           type == game::BuildingType::Castle;
}

void PushDestroy(game::CLogicThread* self, std::uint32_t building, std::uint8_t player) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = game::Value(game::NetMessage::CommandRequest);
    message[1] = game::Value(game::CommandId::DestroyBuilding);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(building >> 8);
    message[5] = static_cast<std::uint8_t>(building);
    message[6] = player;
    using Fn = void(__fastcall*)(void* queue, void* edx, const std::uint8_t* dwords, std::uint32_t count,
                                 std::uint32_t signal);
    reinterpret_cast<Fn>(kPush)(self->toNet, nullptr, message, kCommandBytes / 4, kSignal);
}

}  // namespace

void GiveUpIfDue(game::CLogicThread* self) {
    const std::uint32_t finishAt = FinishTick();
    if (finishAt != 0 && !g_finished && game::g_gameTick >= finishAt && self->world != nullptr) {
        g_finished = true;
        S3RE_LOG("finish: tick %lu: FinishGame (--finish-at %lu; game outcome %ld)",
                 static_cast<unsigned long>(game::g_gameTick), static_cast<unsigned long>(finishAt),
                 static_cast<long>(game::g_gameOutcome));
        using Fn = void(__fastcall*)(game::CLogicThread* thread, void* edx);
        reinterpret_cast<Fn>(kFinishGame)(self, nullptr);
    }
    const std::uint32_t at = GiveUpTick();
    if (at == 0 || g_done || game::g_gameTick < at || self->world == nullptr) {
        return;
    }
    g_done = true;
    game::CGameData* world = self->world;
    const std::uint8_t player = static_cast<std::uint8_t>(world->local_player);
    int count = 0;
    for (std::uint32_t n = 1; n <= world->building_high_water; ++n) {
        const game::layout::Building& building = world->buildings[n];
        if (building.owner != player || building.owner == kNoOwner || !IsMilitary(building)) {
            continue;
        }
        PushDestroy(self, n, player);
        ++count;
    }
    S3RE_LOG("give-up: tick %lu: player %u demolishes its %d military building(s) (--give-up-at %lu)",
             static_cast<unsigned long>(game::g_gameTick), static_cast<unsigned>(player), count,
             static_cast<unsigned long>(at));
}

}  // namespace s3re::tooling
