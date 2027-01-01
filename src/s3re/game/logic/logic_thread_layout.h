#pragma once

// The logic thread object (CLogicThread; "Runtime structure" and "Commands and lockstep" in CLAUDE.md; the fields:
// re/logic_thread.md).

#include "game/framework/virtuals.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/logic/message_line.h"
#include "game/framework/framework_layout.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>
#include <vector>

namespace s3re::game {

struct CGameData;  // layout.h

// The ring buffer of dwords between two threads (the original's class CEventQueue), with an event for the thread that
// waits.
struct MessageQueue : framework::CWin32Waitable {
    explicit MessageQueue(std::uint32_t capacity);  // 0x430780
    ~MessageQueue() noexcept(false) override;       // 0x4308e0
    // Until something is in the queue: the number of dwords in it. (Wait waits for the event and throws
    // Win32::CTimeout* when nothing came.)
    virtual std::int32_t WaitForMessage(std::uint32_t timeout, std::uint32_t throwOnTimeout);  // 0x430ca0

    std::vector<std::uint32_t> buffer;  // the ring of dwords
    std::uint32_t capacity;             // a power of two (indexes wrap with capacity - 1)
    std::uint32_t read;                 // index of the next dword Pop returns
    std::uint32_t write;                // index of the next dword Push writes
    std::int32_t count;                 // dwords in the ring
    framework::CEvent event;            // the event Push signals (SetEvent on its handle, +8)
    framework::CCriticalSection lock;   // the CRITICAL_SECTION of both ends
    std::int32_t peak;                  // largest count so far (Push)
};

struct CLogicThread : framework::CGameThread {
    CLogicThread();                            // 0x53c5e0
    ~CLogicThread() noexcept(false) override;  // 0x53c7d0
    void OnStart() override;                   // 0x53c9e0
    void OnExit() override;                    // 0x53dab0
    void Step() override;                      // 0x53db30

    // the mouse position (screen pixels), set by ProcessEvents' MouseMove events;
    //        Step sets both to 1 once FinishInitialising ran (start_state 1)
    std::int32_t mouse_x;
    std::int32_t mouse_y;
    // set to 1 by ExecuteCommands 0x10 when the local player's carriers became units (new group 0);
    //        ProcessEvents: 1 = a settler group is selected, 2 = scrolling by right drag, 0 otherwise
    std::uint32_t group_selection_changed;
    // the side panel caption's text id: PrepareDrawData 0x51f7f2 hands it to the draw data
    //        (+0x274, -1 = none) and sets -1; OnStart sets -1
    std::int32_t caption_text;
    // the tooltip text (game text id, group 8) of the hovered panel button, set by ProcessEvents' hover event;
    //        PrepareDrawData hands it to the draw data's label (+0x270) and sets -1
    std::uint32_t tooltip;
    // the caption's format (draw data +0x284, with the three values); OnStart sets 0
    std::int32_t caption_format;
    std::int32_t caption_args[3];  // the caption's values (draw data +0x288)
    std::int32_t unk068;           // OnStart sets 0
    std::int32_t unk06c;           // OnStart sets -1
    // the game tick (copied to g_gameTick at the end of each Step); SaveGame passes it to GameSettings::SaveSetup
    std::uint32_t tick;
    // ProcessEvents calls since the last mouse move; cleared by ClearPendingUiRefresh (ui_state.cpp)
    std::uint32_t idle_steps;
    // ProcessEvents: 0 a real event, 1 idle, 2 the hover event, 3 hover pending (events::kHover*)
    std::int32_t hover_state;
    std::int32_t hover_x;  // the mouse position when the hover started
    std::int32_t hover_y;
    std::uint32_t pending_ui_refresh;  // turned into the world's refresh_ui (ui_state.cpp)
    union {
        // the side panel's values for the menu shown (PrepareDrawData 0x51fb8a..0x521fe1 computes them
        // per menu and copies the first panel_value_count to the draw data +0xa4); what each holds depends on
        // the menu and its page (prepare_draw_data.cpp).
        std::int32_t panel_values[(0x218 - 0x88) / 4];
        struct {
            // menus 2 and 3: 1 when an area of the local player is in view (PrepareDrawData 0x521252
            //        sets +0x88..+0x90; the area menus need it)
            std::int32_t area_in_view;
            std::int32_t area_high;  // that area's number >> 8 (sent as the area word of the area commands)
            std::int32_t area_low;   // that area's number & 0xff
        };
    };
    // the values PrepareDrawData computed this time (0: none, the last ones are copied again); OnStart sets 0
    std::uint32_t panel_value_count;
    std::uint32_t published_panel_values;  // the count of the last time (PrepareDrawData); OnStart sets 0
    // Step: 0 runs ticks, 1 paused (no tick; set while g_worldUpdateDisabled), 2 one tick then 1;
    //        key P (0x50) in single player toggles it (and opens menu 9); most events are ignored while set
    std::uint32_t pause_state;
    // ExecuteCommands 0xf7/0xfa: game tick of the last multiplayer save request (0 = none)
    std::uint32_t save_request_tick;
    std::uint32_t save_failures;  // ExecuteCommands 0xf7/0xf9 (multiplayer save)
    std::uint32_t save_acks;      // ExecuteCommands 0xf7/0xf8: players that saved
    // PrepareDrawData: the draw data's chart request (+0x44) of the last time; while set, the
    //        statistics chart is built again each time
    std::uint32_t chart_shown;
    std::uint8_t game_finished;     // set by FinishGame (it runs once)
    std::uint8_t player_flags[20];  // per player, cleared by ExecuteCommands 0xf2/0xfe/0xff
    std::uint8_t unk249[3];
    std::uint32_t last_game_end_check;  // game tick of the last CheckGameEnd evaluation (every 50 ticks)
    // the save menu's eight slots (menu 7 page 2): two caption lines each (ReadSaveSlotInfo's texts).
    std::string save_slot_captions[8][2];
    // per player (null = none); ExecuteCommands 0xfe/0xff create one
    std::unique_ptr<ai::ComputerPlayer> computer_players[20];
    std::unique_ptr<CGameData> world;  // the world (CGameData)
    std::uint8_t unk3a4[4];
    std::uint32_t setup_3a8;  // Setup argument 8 (meaning unknown)
    // Step: 1 = FinishInitialising due (then 0), 2 = one step without a tick, then 3; no tick while non-zero
    std::uint32_t start_state;
    std::uint32_t step;          // the lockstep step the logic runs next (0 before the first)
    std::uint32_t granted_step;  // the last step the network allowed (StepGrant message)
    std::uint8_t setup_3b8;      // Setup argument 4 (a byte; meaning unknown)
    std::uint8_t unk3b9[3];
    framework::CTimer timer;  // for the 64 ms ticks
    // Setup argument 1: the input events from the draw thread (ProcessEvents pops them, 5 dwords each)
    MessageQueue* ui_events;
    MessageQueue* toNet;                      // logic -> network (0x20 step and 0x21 command messages)
    MessageQueue* fromNet;                    // network -> logic (the replies)
    DrawDataSlot* draw_slot;                  // the shared draw-data slot (PublishDrawData exchanges into it)
    std::unique_ptr<DrawDataView> draw_data;  // the draw-data buffer being filled (DrawData, 0xc7720 bytes)
    framework::CEvent* draw_event;            // event set when new draw data was published
    framework::CEvent* draw_request_event;    // event the draw thread sets to ask for new draw data
    framework::CWaitableBag wait_set;         // Step waits on it (timer, draw request)
    std::u16string chat_text;                 // the chat input line (message_lines.cpp)
    std::uint8_t chat_open;                   // 1 while the chat input is open (Enter opens and sends it)
    std::uint8_t unk409[3];
    std::uint32_t chat_prompt_length;  // characters of the prompt in front of the input
    std::uint8_t chat_dirty;           // 1 = redraw the input line
    std::uint8_t unk411[3];
    MessageLine messages[20];          // the message lines shown on the screen (a ring)
    std::int32_t message_count;        // (ShowMessage 0x51e440)
    std::int32_t message_index;        // the current line; ClearMessages sets it to message_count - 1
    std::uint32_t previous_step_time;  // timeGetTime of the step before (Step 0x53dc2b)
    std::uint32_t step_time;           // timeGetTime() at the start of the last step
    std::uint8_t music_stopped;        // 1 after StopMusic (PlayNextMusicTrack then does nothing)
    std::uint8_t unk655[3];
    std::int32_t music_track;           // index in the playlist of the track playing (-1 before the first)
    std::int32_t music_fixed_playlist;  // StartMusic's playlist; -1 = cycle through the four
    std::int32_t music_playlist;        // the playlist playing (one per race)
    // -10000..0 (hundredths of dB, probably the sound volume): keys 0x6b/0x6d, PrepareDrawData copies it
    std::int32_t volume;
    std::uint32_t unk668;         // OnStart sets 0
    lobby::LobbyClient* lobby;    // the lobby object (Setup argument 9)
    CLobbyManager* lobby_client;  // the lobby client (Setup argument 10)
    // SendGameStatusToLobby: a winner was reported (sent once unless forced)
    std::uint8_t game_status_sent;
    // set by ExecuteCommands 0xfb when another player's RNG history word differs ("Desync!")
    std::uint8_t desync_detected;
    std::uint8_t unk676[2];

    std::uint32_t AgeMessages();
    std::uint8_t CheckGameEnd();
    void CheckLobbyConnections();
    std::int32_t CheckVictoryConditions();
    void ClearMessages();
    std::uint32_t CountTilesOwnedBy(std::uint32_t player, const std::int32_t* points, std::int32_t count);
    std::uint32_t CountTilesOwnedByEither(std::uint32_t playerA, std::uint32_t playerB, const std::int32_t* points,
                                          std::int32_t count);
    void DrawOverlayLine(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1, std::uint32_t value);
    std::uint32_t ExecuteCommands();
    bool IsBuildingNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t type,
                        std::int32_t player);
    void LoadSaveGame(fileformats::CMapFile* file);
    void PollLobbyChat();
    void PollLobbyStatus();
    void ProcessEvents();
    std::uint32_t PublishDrawData();
    bool SaveGame(const std::string* name);
    void SendGameStatusToLobby(std::uint32_t force);
    void Setup(MessageQueue* a1, MessageQueue* a2, MessageQueue* a3, std::uint32_t a4, DrawDataSlot* a5,
               framework::CEvent* a6, framework::CEvent* a7, std::uint32_t a8, lobby::LobbyClient* a9,
               CLobbyManager* a10);
    void ShowTutorialText(const std::u16string* text, std::int32_t kind);
    void StartMusic(std::int32_t playlist);
    void StopMusic();
    void SumGoldPerPlayer(std::int32_t* out);
    std::uint32_t SumGoodsNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t good,
                               std::int32_t player);
    std::uint32_t TakeDrawRequest();
    void UpdateLobby();
    void UpdateTutorial();

    void AdvanceTutorialStep();
    std::uint32_t ChatInputChar(std::uint32_t character);
    std::uint32_t ChatInputKey(std::uint32_t key);
    CGameData* ClearPendingUiRefresh();
    CGameData* ClearSelection();
    std::uint32_t CommitMultiplayerSave();
    void CountMilitaryBuildings(std::int32_t* out);
    std::uint32_t DiscardMultiplayerTempSave();
    void DrawBuildingRouteOverlay(std::uint32_t building);
    void DrawWorkAreaOverlay(std::uint32_t building);
    void FinishGame();
    std::uint32_t GoodsPriorityPosition(std::uint32_t area, std::uint32_t good);
    void PlayNextMusicTrack();
    void PrepareDrawData(std::uint32_t force);
    std::uint32_t PushUiFeedback(std::uint32_t value);
    std::uint32_t ReadSaveSlotInfo(std::int32_t slot, std::uint32_t unused, std::string* label, std::string* race,
                                   std::string* date);
    std::uint32_t SaveGameToSlot(std::uint32_t multiplayer, std::int32_t slot);
    void SelectSettlerGroup(std::uint32_t group);
    void SelectSettlersOfType(std::uint32_t type, std::uint32_t mode);
    CGameData* StoreSettlerGroup(std::uint32_t slot);
    CGameData* UpdateGroupMenu(std::uint32_t group);

    void RemoveSettlerFromGroups(std::uint32_t settler, std::uint32_t group);
};

}  // namespace s3re::game
