// Construction and reset of the game settings (g_gameSettings, game_settings_layout.h).

#include "game/framework/virtuals.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/strings.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "msvc6/dates.h"
#include "msvc6/random.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <new>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoPlayer = 0xffffffffu;

}  // namespace

// Puts the settings back to "no game set up": default texts, no teams or players, no map file, no network ids.
void GameSettings::Reset() {
    GameLock lock(&this->lock);
    string18 = texts::kSiedler3Evt.c_str();
    map_name = texts::kEmpty.c_str();
    is_savegame = 0;
    multiplayer = 0;
    option2a = 0;
    by_clan = 0;
    teams.Clear();
    player_setups.Clear();
    start_goods = 0;
    local_player_id = kNoPlayer;
    is_host = 0;
    slot_infos_requested = 0;
    map_file.reset();
    net_ids.Clear();
    local_net_id = kNoPlayer;
    std::memcpy(game_guid, &g_guidNull.get(), sizeof(game_guid));
    saved_tick = 0;
    saved_seed = 0;
    silence_choice = 0;
    randomRaceAmazons = 0;
    goods_objective = 0;
}

// Builds the global game settings object at program start.
GameSettings::GameSettings() {
    Reset();
    msvc6::SeedRand(static_cast<std::uint32_t>(msvc6::SecondsNow()));
}

S3RE_METHOD(0x00433810, GameSettings::Reset);
S3RE_METHOD(0x00431780, GameSettings::GameSettings);
S3RE_METHOD(0x0040cf10, GameSettings::~GameSettings);

}  // namespace s3re::game
