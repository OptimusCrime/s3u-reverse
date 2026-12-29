#pragma once

// The game's functions that our tooling wraps: callers use these instead of the function itself.

#include "game/framework/framework_layout.h"

#include <cstdint>

namespace s3re::watcom {
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
struct CLogicThread;
struct GameConfig;
struct GameSettings;
struct MessageQueue;
namespace fileformats {
struct CMapFile;
}  // namespace fileformats
namespace menus {
struct CDrawThread;
}  // namespace menus
namespace net {
struct NetThread;
}  // namespace net
}  // namespace s3re::game

namespace s3re::replay {

// MessageQueue::Push (0x4309c0) with the recorder and the replay (replay/command_log.cpp).
void Hooked_MessageQueue_Push(game::MessageQueue* self, const void* dwords, int count, int signal);

}  // namespace s3re::replay

namespace s3re::tooling {

// GameSettings::NewGame (0x431ab0) with --random-map and the races (random_map_start.cpp).
void GameSettings_NewGameWithTooling(game::GameSettings* self, std::uint32_t multiplayer, std::uint32_t option2a,
                                     std::uint32_t byClan, watcom::VectorBase* playersPerParty,
                                     watcom::VectorBase* computersPerParty, game::fileformats::CMapFile* mapFile,
                                     const msvc6::String* mapName, std::int32_t setupIndex, std::uint32_t startGoods,
                                     std::uint32_t valueC8, std::uint32_t randomRaceAmazons,
                                     std::uint32_t goodsObjective, std::uint32_t ngoTimeout);

// GameConfig::ReadSettings (0x40d700) with the options of a network game (lobby_start.cpp).
void GameConfig_ReadSettingsWithTooling(game::GameConfig* self);

}  // namespace s3re::tooling

namespace s3re::game {

// CLogicThread::Step (0x53db30) with the trace (logic/logic_thread.cpp).
void Hooked_CLogicThread_Step(CLogicThread* self);

// WinMain (0x45a120, framework/winmain.cpp).
int Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand);

// Menus::CDrawThread::Update (0x493880) with the menu scripts and --load-save (savegame_start.cpp).
std::uint32_t MenuDrawThread_UpdateWithTooling(menus::CDrawThread* self, std::uint32_t redraw);

// CNetThread::OnNetAnnounce (0x46cbd0) with the log of commands (net/net_thread.cpp).
std::uint32_t Hooked_CNetThread_OnNetAnnounce(net::NetThread* self, const std::uint8_t* packet);

}  // namespace s3re::game
