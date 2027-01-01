// Construction and reset of the game settings (g_gameSettings, game_settings_layout.h).

#include "game/framework/framework_layout.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/strings.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstdint>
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
    std::ranges::fill(game_guid, 0u);
    saved_tick = 0;
    saved_seed = 0;
    silence_choice = 0;
    randomRaceAmazons = 0;
    goods_objective = 0;
}

// (The original's also seeded the random numbers with the time: PrepareGlobalObjects does.)
GameSettings::GameSettings() { Reset(); }

S3RE_METHOD(0x00433810, GameSettings::Reset);
S3RE_METHOD(0x00431780, GameSettings::GameSettings);
S3RE_METHOD(0x0040cf10, GameSettings::~GameSettings);

}  // namespace s3re::game
