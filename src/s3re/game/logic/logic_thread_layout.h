#pragma once

// Fields of the logic thread object (CLogicThread; see "Runtime structure"
// and "Commands and lockstep" in CLAUDE.md) that our code uses. Only these
// fields are named; the object is much larger (its size is not known here).

#include "game/framework/virtuals.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/logic/message_line.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include <cstddef>
#include <cstdint>

namespace s3re::game {

struct CGameData;  // layout.h

#pragma pack(push, 1)

// The ring buffer of dwords between the logic thread and the network thread
// (Push 0x4309c0, Pop 0x430980). Only the fields those two functions and
// ExecuteCommands use; the object is a Win32 waitable (vtable slot 3 waits
// for a message).
// A Win32::CWin32Waitable (RTTI CEventQueue; vtable +0x00, its
// CWin32Handle part at +0x04 holding the event's handle, the bag at +0x10;
// the constructor 0x430780 runs CWin32Waitable::CWin32Waitable 0x60bf50 on it).
struct MessageQueue : framework::CWin32Waitable {
    explicit MessageQueue(std::uint32_t capacity);  // 0x430780
    ~MessageQueue() noexcept(false) override;       // 0x4308e0; the handle part's slot 0: 0x4308b0
    // Until something is in the queue: the number of dwords in it. (Slot 0,
    // Wait, waits for the event and throws Win32::CTimeout* when nothing came.)
    virtual std::int32_t WaitForMessage(std::uint32_t timeout, std::uint32_t throwOnTimeout);  // slot 3: 0x430ca0

    std::uint32_t* buffer;     // +0x14 the ring of dwords
    std::uint32_t capacity;    // +0x18 a power of two (indexes wrap with capacity - 1)
    std::uint32_t read;        // +0x1c index of the next dword Pop returns
    std::uint32_t write;       // +0x20 index of the next dword Push writes
    std::int32_t count;        // +0x24 dwords in the ring
    framework::CEvent* event;  // +0x28 the event Push signals (SetEvent on its handle, +8)
    framework::CCriticalSection* lock;                // +0x2c the CRITICAL_SECTION of both ends
    std::int32_t peak;         // +0x30 largest count so far (Push)
};
static_assert(sizeof(void*) != 4 || offsetof(MessageQueue, event) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(MessageQueue, peak) == 0x30);

struct CLogicThread : framework::CGameThread {
    CLogicThread();                             // 0x53c5e0
    ~CLogicThread() noexcept(false) override;   // 0x53c7d0; the handle part's slot 0: 0x53c7a0
    void OnStart() override;                    // slot 4: 0x53c9e0
    void OnExit() override;                     // slot 6: 0x53dab0
    std::uint32_t Step() override;              // slot 9: 0x53db30

    std::int32_t mouse_x;              // +0x044 the mouse position (screen pixels), set by ProcessEvents' MouseMove events;
                                       //        Step sets both to 1 once FinishInitialising ran (start_state 1)
    std::int32_t mouse_y;              // +0x048
    std::uint32_t group_selection_changed;  // +0x04c set to 1 by ExecuteCommands 0x10 when the local player's carriers became units (new group 0);
                                            //        ProcessEvents: 1 = a settler group is selected, 2 = scrolling by right drag, 0 otherwise
    std::int32_t caption_text;         // +0x050 the side panel caption's text id: PrepareDrawData 0x51f7f2 hands it to the draw data
                                       //        (+0x274, -1 = none) and sets -1; OnStart sets -1
    std::uint32_t tooltip;             // +0x054 the tooltip text (game text id, group 8) of the hovered panel button, set by ProcessEvents' hover event;
                                       //        PrepareDrawData hands it to the draw data's label (+0x270) and sets -1
    std::int32_t caption_format;       // +0x058 the caption's format (draw data +0x284, with the three values); OnStart sets 0
    std::int32_t caption_args[3];      // +0x05c the caption's values (draw data +0x288)
    std::int32_t unk068;               // +0x068 OnStart sets 0
    std::int32_t unk06c;               // +0x06c OnStart sets -1
    std::uint32_t tick;                // +0x070 the game tick (copied to g_gameTick at the end of each Step); SaveGame passes it to GameSettings::SaveSetup
    std::uint32_t idle_steps;          // +0x074 ProcessEvents calls since the last mouse move; cleared by ClearPendingUiRefresh (ui_state.cpp)
    std::int32_t hover_state;          // +0x078 ProcessEvents: 0 a real event, 1 idle, 2 the hover event, 3 hover pending (events::kHover*)
    std::int32_t hover_x;              // +0x07c the mouse position when the hover started
    std::int32_t hover_y;              // +0x080
    std::uint32_t pending_ui_refresh;  // +0x084 turned into the world's refresh_ui (ui_state.cpp)
#pragma warning(push)
#pragma warning(disable : 4201)  // nameless struct in a union
    union {
        // +0x088: the side panel's values for the menu shown (PrepareDrawData 0x51fb8a..0x521fe1 computes them
        // per menu and copies the first panel_value_count to the draw data +0xa4); what each holds depends on
        // the menu and its page (prepare_draw_data.cpp).
        std::int32_t panel_values[(0x218 - 0x88) / 4];
        struct {
            std::int32_t area_in_view;  // +0x088 menus 2 and 3: 1 when an area of the local player is in view (PrepareDrawData 0x521252
                                        //        sets +0x88..+0x90; the area menus need it)
            std::int32_t area_high;     // +0x08c that area's number >> 8 (sent as the area word of the area commands)
            std::int32_t area_low;      // +0x090 that area's number & 0xff
        };
    };
#pragma warning(pop)
    std::uint32_t panel_value_count;   // +0x218 the values PrepareDrawData computed this time (0: none, the last ones are copied again); OnStart sets 0
    std::uint32_t published_panel_values;  // +0x21c the count of the last time (PrepareDrawData); OnStart sets 0
    std::uint32_t pause_state;         // +0x220 Step: 0 runs ticks, 1 paused (no tick; set while g_worldUpdateDisabled), 2 one tick then 1;
                                       //        key P (0x50) in single player toggles it (and opens menu 9); most events are ignored while set
    std::uint32_t save_request_tick;    // +0x224 ExecuteCommands 0xf7/0xfa: game tick of the last multiplayer save request (0 = none)
    std::uint32_t save_failures;        // +0x228 ExecuteCommands 0xf7/0xf9 (multiplayer save)
    std::uint32_t save_acks;            // +0x22c ExecuteCommands 0xf7/0xf8: players that saved
    std::uint32_t chart_shown;          // +0x230 PrepareDrawData: the draw data's chart request (+0x44) of the last time; while set, the
                                        //        statistics chart is built again each time
    std::uint8_t game_finished;         // +0x234 set by FinishGame (it runs once)
    std::uint8_t player_flags[20];      // +0x235 per player, cleared by ExecuteCommands 0xf2/0xfe/0xff
    std::uint8_t unk249[3];
    std::uint32_t last_game_end_check;  // +0x24c game tick of the last CheckGameEnd evaluation (every 50 ticks)
    // +0x250: the save menu's eight slots (menu 7 page 2, ProcessEvents): two MSVC 6
    // std::strings each, the caption lines DrawPanel shows (ReadSaveSlotInfo's texts).
    msvc6::String save_slot_captions[8][2];
    ai::ComputerPlayer* computer_players[20];  // +0x350 per player (null = none); ExecuteCommands 0xfe/0xff create one
    CGameData* world;          // +0x3a0 the world (CGameData)
    std::uint8_t unk3a4[4];
    std::uint32_t setup_3a8;   // +0x3a8 Setup argument 8 (meaning unknown)
    std::uint32_t start_state;  // +0x3ac Step: 1 = FinishInitialising due (then 0), 2 = NoOp then 3; no tick while non-zero
    std::uint32_t step;        // +0x3b0 the lockstep step the logic runs next (0 before the first)
    std::uint32_t granted_step;  // +0x3b4 the last step the network allowed (StepGrant message)
    std::uint8_t setup_3b8;    // +0x3b8 Setup argument 4 (a byte; meaning unknown)
    std::uint8_t unk3b9[3];
    framework::CTimer* timer;  // +0x3bc the Win32::CTimer of the 64 ms ticks (vtable slot 0: Wait(timeout, throw))
    MessageQueue* ui_events;   // +0x3c0 Setup argument 1: the input events from the draw thread (ProcessEvents pops them, 5 dwords each)
    MessageQueue* toNet;       // +0x3c4 logic -> network (0x20 step and 0x21 command messages)
    MessageQueue* fromNet;     // +0x3c8 network -> logic (the replies)
    void* draw_slot;           // +0x3cc the shared draw-data slot (PublishDrawData exchanges into it)
    DrawDataView* draw_data;   // +0x3d0 the draw-data buffer being filled (DrawData, 0xc7720 bytes)
    framework::CEvent* draw_event;          // +0x3d4 event set when new draw data was published
    framework::CEvent* draw_request_event;  // +0x3d8 event the draw thread sets to ask for new draw data
    msvc6::ObjectBytes<framework::CWaitableBag> wait_set;  // +0x3dc Step waits on it (timer, draw request)
    msvc6::WString chat_text;          // +0x3f8 the chat input line (message_lines.cpp)
    std::uint8_t chat_open;            // +0x408 1 while the chat input is open (Enter opens and sends it)
    std::uint8_t unk409[3];
    std::uint32_t chat_prompt_length;  // +0x40c characters of the prompt in front of the input
    std::uint8_t chat_dirty;           // +0x410 1 = redraw the input line
    std::uint8_t unk411[3];
    MessageLine messages[20];  // +0x414 the message lines shown on the screen (a ring)
    std::int32_t message_count;  // +0x644 (ShowMessage 0x51e440)
    std::int32_t message_index;  // +0x648 the current line; ClearMessages sets it to message_count - 1
    std::uint32_t previous_step_time;  // +0x64c timeGetTime of the step before (Step 0x53dc2b)
    std::uint32_t step_time;           // +0x650 timeGetTime() at the start of the last step
    std::uint8_t music_stopped;   // +0x654 1 after StopMusic (PlayNextMusicTrack then does nothing)
    std::uint8_t unk655[3];
    std::int32_t music_track;     // +0x658 index in the playlist of the track playing (-1 before the first)
    std::int32_t music_fixed_playlist;  // +0x65c StartMusic's playlist; -1 = cycle through the four
    std::int32_t music_playlist;  // +0x660 the playlist playing (one per race)
    std::int32_t volume;          // +0x664 -10000..0 (hundredths of dB, probably the sound volume): keys 0x6b/0x6d, PrepareDrawData copies it
    std::uint32_t unk668;         // +0x668 OnStart sets 0
    lobby::LobbyClient* lobby;  // +0x66c the lobby object (Setup argument 9)
    CLobbyManager* lobby_client;        // +0x670 the lobby client (Setup argument 10)
    std::uint8_t game_status_sent;  // +0x674 SendGameStatusToLobby: a winner was reported (sent once unless forced); was unk674
    std::uint8_t desync_detected;  // +0x675 set by ExecuteCommands 0xfb when another player's RNG history word (0x7dfb58) differs ("Desync!")
    std::uint8_t unk676[2];

    // <generated methods: python tools/class_methods.py gen>
    void AdvanceTutorialStep();
    std::uint32_t AgeMessages();
    std::uint32_t ChatInputChar(std::uint32_t character);
    std::uint32_t ChatInputKey(std::uint32_t key);
    std::uint8_t CheckGameEnd();
    void CheckLobbyConnections();
    std::int32_t CheckVictoryConditions();
    void ClearMessages();
    s3re::game::CGameData* ClearPendingUiRefresh();
    s3re::game::CGameData* ClearSelection();
    std::uint32_t CommitMultiplayerSave();
    void CountMilitaryBuildings(std::int32_t* out);
    std::uint32_t CountTilesOwnedBy(std::uint32_t player, const std::int32_t* points, std::int32_t count);
    std::uint32_t CountTilesOwnedByEither(std::uint32_t playerA, std::uint32_t playerB, const std::int32_t* points, std::int32_t count);
    std::uint32_t DiscardMultiplayerTempSave();
    void DrawBuildingRouteOverlay(std::uint32_t building);
    void DrawOverlayLine(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1, std::uint32_t value);
    void DrawWorkAreaOverlay(std::uint32_t building);
    std::uint32_t ExecuteCommands();
    void FinishGame();
    std::uint32_t GoodsPriorityPosition(std::uint32_t area, std::uint32_t good);
    bool IsBuildingNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t type, std::int32_t player);
    void LoadSaveGame(s3re::game::fileformats::CMapFile* file);
    void PlayNextMusicTrack();
    void PollLobbyChat();
    void PollLobbyStatus();
    void PrepareDrawData(std::uint32_t force);
    void ProcessEvents();
    std::uint32_t PublishDrawData();
    std::uint32_t PushUiFeedback(std::uint32_t value);
    std::uint32_t ReadSaveSlotInfo(std::int32_t slot, std::uint32_t unused, s3re::msvc6::String* label, s3re::msvc6::String* race, s3re::msvc6::String* date);
    void RemoveSettlerFromGroups(std::uint32_t settler, std::uint32_t group);
    bool SaveGame(const s3re::msvc6::String* name);
    std::uint32_t SaveGameToSlot(std::uint32_t multiplayer, std::int32_t slot);
    void SelectSettlerGroup(std::uint32_t group);
    void SelectSettlersOfType(std::uint32_t type, std::uint32_t mode);
    void SendGameStatusToLobby(std::uint32_t force);
    void Setup(s3re::game::MessageQueue* a1, s3re::game::MessageQueue* a2, s3re::game::MessageQueue* a3, std::uint32_t a4, void* a5, s3re::game::framework::CEvent* a6, s3re::game::framework::CEvent* a7, std::uint32_t a8, s3re::game::lobby::LobbyClient* a9, s3re::game::CLobbyManager* a10);
    void ShowTutorialText(const s3re::msvc6::WString* text, std::int32_t kind);
    void StartMusic(std::int32_t playlist);
    void StopMusic();
    s3re::game::CGameData* StoreSettlerGroup(std::uint32_t slot);
    void SumGoldPerPlayer(std::int32_t* out);
    std::uint32_t SumGoodsNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t good, std::int32_t player);
    std::uint32_t TakeDrawRequest();
    s3re::game::CGameData* UpdateGroupMenu(std::uint32_t group);
    void UpdateLobby();
    void UpdateTutorial();
    // </generated methods>
};

#pragma pack(pop)

static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, group_selection_changed) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, tick) == 0x70);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, idle_steps) == 0x74);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, mouse_x) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, tooltip) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, hover_state) == 0x78);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, hover_y) == 0x80);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, area_low) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, pause_state) == 0x220);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, chat_text) == 0x3f8);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, chat_open) == 0x408);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, chat_dirty) == 0x410);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, step_time) == 0x650);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, volume) == 0x664);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, pending_ui_refresh) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, save_request_tick) == 0x224);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, player_flags) == 0x235);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, game_finished) == 0x234);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, music_stopped) == 0x654);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, music_playlist) == 0x660);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, last_game_end_check) == 0x24c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, save_slot_captions) == 0x250);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, computer_players) == 0x350);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, step) == 0x3b0);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, granted_step) == 0x3b4);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, desync_detected) == 0x675);
static_assert(sizeof(void*) != 4 || offsetof(MessageQueue, buffer) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(MessageQueue, lock) == 0x2c);
static_assert(sizeof(void*) != 4 || sizeof(MessageQueue) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, world) == 0x3a0);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, toNet) == 0x3c4);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, setup_3a8) == 0x3a8);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, setup_3b8) == 0x3b8);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, ui_events) == 0x3c0);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, draw_slot) == 0x3cc);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, draw_request_event) == 0x3d8);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, messages) == 0x414);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, message_count) == 0x644);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, message_index) == 0x648);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, lobby) == 0x66c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, lobby_client) == 0x670);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, fromNet) == 0x3c8);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, ui_events) == 0x3c0);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, pause_state) == 0x220);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, start_state) == 0x3ac);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, timer) == 0x3bc);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, wait_set) == 0x3dc);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, step_time) == 0x650);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, unk06c) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, published_panel_values) == 0x21c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, panel_value_count) == 0x218);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, caption_args) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, chart_shown) == 0x230);
static_assert(sizeof(void*) != 4 || offsetof(CLogicThread, unk668) == 0x668);

#if S3RE_WITH_TESTS
// The logic thread fields of a CLogicThread pointer or of a test buffer.
template <typename T>
CLogicThread* LogicThreadOf(T* thread) {
    return reinterpret_cast<CLogicThread*>(thread);
}
#endif  // S3RE_WITH_TESTS


}  // namespace s3re::game

#include "game/logic/logic_thread_methods.h"
