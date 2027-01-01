// How a game begins: the world is built from a savegame, a random map or a map file, the players and computer players
// are set up, and the tick timer and the music start.

#include "game/ai/ai_state.h"
#include "game/framework/wait_times.h"
#include "game/framework/win32_timer_queue.h"
#include "game/logic/message_lines.h"
#include "game/world/random.h"
#include "game/ai/ai_layout.h"
#include "game/fileformats/map_file.h"
#include "game/world.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/replacements.h"
#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/framework/app_thread.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/handles.h"
#include "system/threads.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using layout::Player;

// --- values -----------------------------------------------------------------
constexpr std::uint32_t kWaitGraphicsLock = 7;  // App::WaitTime kinds
constexpr std::uint32_t kThrowOnTimeout = 1;
constexpr std::int32_t kFirstMessageCount = 5;
constexpr std::int32_t kFirstMessageIndex = 4;
constexpr std::uint32_t kRandomMapChunk = 5;
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kNoSlot = 0xff;
constexpr std::uint32_t kStartSlots = 20;
constexpr std::int32_t kRacesWithAmazons = 4;
constexpr std::int32_t kRacesWithoutAmazons = 3;
constexpr std::uint8_t kSearchGenerationReset = 0xff;
constexpr std::int32_t kObjectiveWarningMinutes = 10;
constexpr std::uint32_t kObjectives = 7;
constexpr std::uint32_t kTimerPeriodMs = 64;
constexpr std::uint32_t kAppMessageLogicStarted = 0x800;
constexpr std::uint32_t kCdTries = 10;
constexpr std::uint32_t kCdRetryMs = 500;
constexpr std::int32_t kNoCampaignMission = 0xff;
constexpr std::int32_t kAllPlaylists = -1;
constexpr std::uint32_t kMinimapSlices = 64;
constexpr std::uint8_t kRevealedDrawFlags = 0x3f;

// The setup's player types (DirkPlayer +0x5c) and the world's
// Player::active they give.
constexpr std::uint32_t kSetupHuman = 1;
constexpr std::uint32_t kSetupComputer = 2;
constexpr std::uint32_t kSetupHuman3 = 3;
constexpr std::int32_t kActiveNone = 0;
constexpr std::int32_t kActiveHuman = 1;
constexpr std::int32_t kActiveComputer = 2;

GameSettings* Settings() { return &g_gameSettings.get(); }

Player& PlayerOf(CGameData* world, std::uint32_t i) { return world->players[i]; }

// Shows a text as a message line, without a player's colour.
void ShowWideText(CLogicThread* self, const GameWideText& text) {
    std::u16string wide(text.c_str());
    CLogicThread_ShowMessage(self, wide, 0);
}

void LogReadingPlayer(const DirkPlayer* setup, std::uint32_t i) {
    const std::uint32_t race = setup->Race();
    const std::uint32_t party = setup->Party();
    const std::uint32_t type = setup->Type();
    DebugLog(texts::kReadingPlayer, i, type, party, race);
}

// Player::active from the setup's type (1 and 3: human, 2: computer).
void SetPlayerKind(CGameData* world, const DirkPlayer* setup, std::uint32_t i) {
    const std::uint32_t type = setup->Type();
    if (type == kSetupHuman || setup->Type() == kSetupHuman3) {
        PlayerOf(world, i).active = kActiveHuman;
    } else if (setup->Type() == kSetupComputer) {
        PlayerOf(world, i).active = kActiveComputer;
    } else {
        PlayerOf(world, i).active = kActiveNone;
    }
}

// A computer player for player i; the first one created is told so, and the world's flag is set afterwards.
ai::ComputerPlayer* NewComputerPlayer(CLogicThread* self, std::uint32_t i) {
    CGameData* const world = self->world.get();
    self->computer_players[i] =
        std::make_unique<ai::ComputerPlayer>(world, self->toNet, i, world->flag15394b0 == 0 ? 1 : 0);
    return self->computer_players[i].get();
}

void ResetGameState(CLogicThread* self) {
    self->framework::CGameThread::OnStart();
    for (std::uint8_t& flag : self->player_flags) {
        flag = 0;
    }
    g_scrollMode = static_cast<std::int32_t>(g_config.get().ScrollMode());
    g_scrollSpeed = static_cast<std::int32_t>(g_config.get().ScrollSpeed() << 2);
    g_buildHelp = static_cast<std::int32_t>(g_config.get().BuildHelp());
    g_placeOneBuilding = 1;
    g_minimapMode = 2;
    g_minimapShowBuildings = 1;
    g_minimapShowSettlers = 1;
    g_revealMap = 0;
    self->pause_state = 0;
    g_worldUpdateDisabled = 0;
    g_victoryProtectActive = 0;
    g_global7deb50 = 0;
    g_lastSaveTick = 0;
    g_showBuildCosts = 1;
    g_flag7deb48 = 1;
    self->game_finished = 0;
    self->save_request_tick = 0;
    self->save_failures = 0;
    self->save_acks = 0;
    g_simulationPaused = 0;
    self->message_count = kFirstMessageCount;
    self->message_index = kFirstMessageIndex;
    for (MessageLine& line : self->messages) {
        line.lifetime = 0;
    }
    self->tick = 0;
    self->panel_value_count = 0;
    self->published_panel_values = 0;
    const std::uint32_t timeout = App_WaitTime(kWaitGraphicsLock);
    g_graphicsDataLock.get()->Wait(timeout, kThrowOnTimeout);
}

void CreateWorld(CLogicThread* self) { self->world = std::make_unique<CGameData>(); }

// A savegame (0x53cba1).
void StartFromSavegame(CLogicThread* self, DirkPlayer* setup) {
    self->LoadSaveGame(Settings()->GetMapFile());
    self->tick = g_gameTick.get();
    const std::uint32_t tickAgain = g_gameTick.get();  // (read again, as the original does)
    g_lastSaveTick = tickAgain;
    for (std::uint32_t i = 0; i < Settings()->PlayerCount(); ++i) {
        *setup = *Settings()->PlayerSetup(static_cast<std::int32_t>(i));
        LogReadingPlayer(setup, i);
        SetPlayerKind(self->world.get(), setup, i);
    }
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        *setup = *Settings()->PlayerSetup(static_cast<std::int32_t>(i));
        if (PlayerOf(self->world.get(), i).active != kActiveNone) {
            PlayerOf(self->world.get(), i).team = static_cast<std::int32_t>(setup->Party());
            PlayerOf(self->world.get(), i).net_slot = static_cast<std::int32_t>(setup->PlayerId());
            CGameData* world = self->world.get();
            world->player_races[i] = world->players[i].race;
        }
        if (PlayerOf(self->world.get(), i).active != kActiveComputer) {
            self->computer_players[i] = nullptr;
            continue;
        }
        if (self->world->objectives_enabled != 0) {
            continue;  // (computer_players[i] is left as it is)
        }
        ai::ComputerPlayer* const computer = NewComputerPlayer(self, i);
        AI_LoadGlobals(computer, Settings()->GetMapFile());
        self->world->flag15394b0 = 1;
    }
    self->world->search_generation = kSearchGenerationReset;
    self->world->NextSearchGeneration();
    Settings()->DeleteMapFile();
}

// A player's race; 0xff draws one (0x53cf6e).
std::int32_t ChooseRace(CLogicThread* self, const DirkPlayer* setup) {
    if (setup->Race() != kRandomRace) {
        return static_cast<std::int32_t>(setup->Race());
    }
    if (static_cast<std::uint8_t>(Settings()->RandomRaceAmazons()) != 0) {
        const auto draw = static_cast<std::int32_t>(self->world->Random());
        return draw % kRacesWithAmazons;
    }
    const auto draw = static_cast<std::int32_t>(self->world->Random());
    return draw % kRacesWithoutAmazons;
}

// The players of a map (0x53ce77). The local player is the one whose network id is the thread's own.
void ReadMapPlayers(CLogicThread* self, DirkPlayer* setup, std::uint32_t* slotToPlayer) {
    for (std::uint32_t i = 0; i < Settings()->PlayerCount(); ++i) {
        *setup = *Settings()->PlayerSetup(static_cast<std::int32_t>(i));
        LogReadingPlayer(setup, i);
        SetPlayerKind(self->world.get(), setup, i);
        if (PlayerOf(self->world.get(), i).active == kActiveNone) {
            continue;
        }
        PlayerOf(self->world.get(), i).team = static_cast<std::int32_t>(setup->Party());
        PlayerOf(self->world.get(), i).net_slot = static_cast<std::int32_t>(setup->PlayerId());
        const std::int32_t race = ChooseRace(self, setup);
        PlayerOf(self->world.get(), i).race = static_cast<Race>(race);
        CGameData* world = self->world.get();
        world->player_races[i] = world->players[i].race;
        std::uint32_t slot = 0, startX = 0, startY = 0;  // (written by SavedValues)
        Player& player = PlayerOf(self->world.get(), i);
        setup->SavedValues(&slot, &startX, &startY);
        player.start_x = static_cast<std::int32_t>(startX);
        player.start_y = static_cast<std::int32_t>(startY);
        if (slot < kStartSlots) {
            slotToPlayer[slot] = i;
        }
        if (setup->PlayerId() == self->setup_3b8) {
            self->world->local_player = static_cast<std::int32_t>(i);
        }
    }
}

// The lobby id of human player i: the one of the member of the game's group with the same name (0x53d0af).
void ReadLobbyId(CLogicThread* self, std::uint32_t i) {
    if (self->lobby == nullptr || static_cast<std::uint8_t>(self->lobby->IsLoggedIn()) == 0 ||
        PlayerOf(self->world.get(), i).active != kActiveHuman) {
        return;
    }
    const lobby::Group group = self->lobby_client->GetStateGroup(0);
    self->player_flags[i] = 1;
    std::string name = Settings()->PlayerSetup(static_cast<std::int32_t>(i))->Name();
    for (const lobby::Player& member : group.players) {
        if (member.name == name) {
            self->world->per_player_1195d7c[i] = static_cast<std::int32_t>(member.id);
            break;
        }
    }
    Settings()->Option2A();
}

// Per player slot of a map: its lobby id and its computer player (0x53d0af).
void SetUpMapPlayerSlots(CLogicThread* self) {
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        ReadLobbyId(self, i);
        std::string name;
        DirkPlayer* setup = Settings()->PlayerSetup(static_cast<std::int32_t>(i));
        name = setup->Name();
        DebugLog(texts::kSlotLobbyId, i, self->world->per_player_1195d7c[i], name.c_str());
        if (PlayerOf(self->world.get(), i).active != kActiveComputer) {
            self->computer_players[i] = nullptr;
            continue;
        }
        NewComputerPlayer(self, i);
        self->world->flag15394b0 = 1;
    }
}

// A map, which a random-map chunk makes a random one (0x53cdf9).
void StartFromMap(CLogicThread* self, DirkPlayer* setup, fileformats::CMapFile* mapFile, std::uint32_t* slotToPlayer) {
    if (const auto* const random =
            static_cast<const fileformats::RandomMapChunk*>(mapFile->GetChunk(kRandomMapChunk, 0));
        random != nullptr) {
        DebugLog(texts::kCreateRandomWorld, random->seed, random->map_size, random->symmetry);
        self->world->GenerateRandomMap(random->seed, random->map_size, random->symmetry);
        mapFile->ReleaseChunk(kRandomMapChunk, 0);
    }
    CGameData_SeedRandom(self->world.get(),
                         Settings()->GetRandomSeed());  // (only 16 bits are used)
    DebugLog(texts::kGameLogicSeed, static_cast<std::uint32_t>(Settings()->GetRandomSeed()));
    ReadMapPlayers(self, setup, slotToPlayer);
    self->world->LoadMap(mapFile, slotToPlayer);
    self->world->InitAfterMapLoad();
    SetUpMapPlayerSlots(self);
    Settings()->DeleteMapFile();
    self->world->RecountPlayerGoods();
    self->world->objectives_enabled = static_cast<std::uint8_t>(Settings()->GoodsObjective());
    self->world->ChooseNewGameObjectives();
}

void LogGameSetup(CLogicThread* self) {
    CGameData* world = self->world.get();
    if (world->players[world->local_player].map_revealed != 0) {
        g_revealMap = 1;
        DebugLog(texts::kOptionViewAllSet);
    } else {
        DebugLog(texts::kOptionViewAllNot);
    }
    if (self->world->objectives_enabled != 0) {
        DebugLog(texts::kObjectivesEnabled, self->world->objective_timeout);
        self->world->end_warning_minutes = kObjectiveWarningMinutes;
        for (std::uint32_t k = 0; k < kObjectives; ++k) {
            DebugLog(texts::kObjectiveGood, k, static_cast<std::uint32_t>(self->world->objectives[k]));
        }
    } else {
        DebugLog(texts::kObjectivesDisabled);
    }
    self->world->warmap_max_player = 0;
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        CGameData* w = self->world.get();
        const auto team = static_cast<std::uint32_t>(w->players[i].team);
        if (team > w->warmap_max_player) {
            w->warmap_max_player = team;
        }
    }
    DebugLog(texts::kEverythingFine, self->world->local_player);
    DebugLog(texts::kPlayerTableHeader);
    for (std::uint32_t i = 0; i < layout::kPlayers; ++i) {
        const Player& p = self->world->players[i];
        DebugLog(texts::kPlayerTableRow, p.active, p.team, p.race, p.start_x, p.start_y);
    }
}

void StartTimers(CLogicThread* self) {
    self->volume = static_cast<std::int32_t>(static_cast<std::uint32_t>(g_soundData.get()->GetVolume()));
    self->SetPriority(1);
    Win32_CTimer_Create(&self->timer, nullptr, 0, nullptr);
    Win32_CTimer_StartPeriodic(&self->timer, kTimerPeriodMs);
    self->wait_set.Append(&self->timer);
    self->wait_set.Append(self->draw_request_event);
    framework::AppMessagedThread()->Post(kAppMessageLogicStarted, self->setup_3a8, 0);
    self->caption_format = 0;
    self->caption_text = -1;
    self->tooltip = 0xffffffffu;
    self->hover_state = 0;
    self->idle_steps = 0;
    self->pending_ui_refresh = 0;
    self->unk068 = 0;
    self->unk06c = -1;
    self->unk668 = 0;
}

void CheckCd(CLogicThread* self) {
    if (g_worldUpdateDisabled == 0) {
        for (std::uint32_t tries = 0; tries < kCdTries; ++tries) {
            if (static_cast<std::uint8_t>(g_config.get().FindCDByValue(g_installedCdCopy0.get())) != 0) {
                break;
            }
            PauseThread(kCdRetryMs);
        }
        if (static_cast<std::uint8_t>(g_config.get().FindCDByValue(g_installedCd.get())) == 0) {
            g_gameOutcome = 0;
            ShowWideText(self, texts::kWideNeedsCd);
            if ((g_installedCdCopy4.get() & g_installedCd.get()) == 0) {
                ShowWideText(self, texts::kWideInsertCd1);
            } else if ((g_installedCdCopy3.get() | g_installedCdCopy0.get()) == 1) {
                ShowWideText(self, texts::kWideInsertCd2);
            } else if ((g_installedCdCopy3.get() | g_installedCdCopy0.get()) == 2) {
                ShowWideText(self, texts::kWideInsertMissionCd);
            } else {
                ShowWideText(self, texts::kWideInsertCd);
            }
        }
    }
    if (static_cast<std::uint8_t>(Settings()->IsMultiplayer()) != 0 && g_campaignMission == kNoCampaignMission) {
        g_campaignMission = 0;
        g_gameOutcome = 0;
        ShowWideText(self, texts::kWideInvalidCd);
        ShowWideText(self, texts::kWideInsertCorrectCd);
    }
}

// With g_worldUpdateDisabled, the revealed map: every tile of the map_size x map_size square gets draw flags 0x3f
// (0x53d9df).
void RevealWholeMap(CLogicThread* self) {
    for (std::int16_t a = 0; a < static_cast<std::int32_t>(self->world->map_size); ++a) {
        for (std::int16_t b = 0; b < static_cast<std::int32_t>(self->world->map_size); ++b) {
            TileAtOffset(self->world.get(), TileOffset(static_cast<std::uint32_t>(static_cast<std::int32_t>(a)),
                                                       static_cast<std::uint32_t>(static_cast<std::int32_t>(b))))
                .draw_flags = kRevealedDrawFlags;
        }
    }
    self->world->minimap_ready = 1;
    for (std::uint32_t slice = 0; slice < kMinimapSlices; ++slice) {
        self->world->UpdateMinimapSlice(slice);
    }
    self->world->UpdateAllBorderFlags();
}

}  // namespace

S3RE_METHOD(0x0053c9e0, CLogicThread::OnStart);

// Starts the logic thread: builds the game's world from the savegame, random map or map chosen in the menus, sets up
// the players and computer players, starts the 64 ms tick timer and the music.
void CLogicThread::OnStart() {
    DirkPlayer setup;
    {
        ResetGameState(this);
        std::uint32_t slotToPlayer[kStartSlots];
        for (std::uint32_t& player : slotToPlayer) {
            player = kNoSlot;
        }
        CreateWorld(this);
        fileformats::CMapFile* mapFile = Settings()->GetMapFile();
        if (static_cast<std::uint8_t>(Settings()->IsSavegame()) != 0) {
            StartFromSavegame(this, &setup);
        } else {
            StartFromMap(this, &setup, mapFile, slotToPlayer);
        }
        LogGameSetup(this);
        StartTimers(this);
        CheckCd(this);
        if (static_cast<std::uint8_t>(g_config.get().Byte5F()) != 0) {
            StartMusic(kAllPlaylists);
        } else {
            CGameData* world = this->world.get();
            StartMusic(Value(world->players[world->local_player].race));
        }
        if (g_worldUpdateDisabled != 0) {
            RevealWholeMap(this);
        }
        SendGameStatusToLobby(1);
        DebugLog(texts::kLogicInitDone);
    }
}

}  // namespace s3re::game
