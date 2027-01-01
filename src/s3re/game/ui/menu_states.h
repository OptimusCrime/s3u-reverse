#pragma once

// What the menus show or do: CDrawThread::menuState, SetActualScreen's first argument.

#include <cstdint>

namespace s3re::game::menus {

enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateQuit = 1,  // the menus end (ExitMenus(2)), also when no CD was chosen
    kStateConnection = 2,
    kStateGameLaunch = 3,
    kStateStartGame = 4,
    kStateLobbyGame = 5,  // a lobby game is starting
    kStateLogon = 6,      // to the lobby
    kStateLobby = 7,
    kStateGameSetup = 9,
    kStateVideo = 10,
    kStateStartup = 13,  // the constructor's default: the startup map is checked, the intro video plays
    kStateGameEnded = 14,
    kStateCampaignGameEnded = 15,
    kStateCampaign = 16,
    kStateNationSelect = 17,
    kStateLoadGame = 18,
    kStateCredits = 19,     // not waited in, always drawn
    kStateStartupMap = 20,  // the `-map` map is started
    kStateBriefing = 21,
    kStateCampaignEnd = 22,
};

}  // namespace s3re::game::menus
