#pragma once

// Internal header of CLogicThread::ProcessEvents (0x524fa0), our version.
// The original is one 65 KB function (15,600 instructions); ours is split
// into the frame (the event loop) and one handler per group of events:
//   process_events.cpp        the frame: pops the events, idle/hover
//                             tracking, dispatch, edge scrolling at the end
//   events_keys.cpp           key presses (type 1): the key switch, the chat
//                             key, the cheat input
//   events_panel.cpp          a left click (or hover) on the side panel: the
//                             minimap and its buttons, the menu tabs and the
//                             buttons below, then the open menu's handler:
//   events_build_menu.cpp     menu 1 (build menu)
//   events_statistics.cpp     menu 2 (statistics, areas)
//   events_settler_menus.cpp  menu 3 (settler menus)
//   events_message_menus.cpp  menus 8 and 7 (messages, save/load)
//   events_players.cpp        menu 6 (players)
//   events_soldiers.cpp       menu 5 (settler groups and soldiers)
//   events_building_info.cpp  menu 4 (building info)
//   events_map.cpp            a left click on the map, the drag selection
//                             (left button up), the right click (command)
//   events_mouse.cpp          mouse moves and right-button drags (scrolling),
//                             edge scrolling, and the events while
//                             g_worldUpdateDisabled is set
// The original is one function. Analysis and the
// list of events: re/process_events.md.

#include "game/enums/commands.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/replacements.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {
std::uint32_t GoodAllowedForRace(std::uint32_t race, std::uint32_t good);
}  // namespace s3re::game

namespace s3re::game::events {

// ---------------------------------------------------------------- events
// Byte 0 of an event (the draw thread's input, 5 dwords per event on the
// queue CLogicThread+0x3c0).
enum class UiEventType : std::uint8_t {
    None = 0x00,        // the synthesized hover event (idle mouse), or nothing
    KeyDown = 0x01,     // key: virtual key code at +4 (signed byte), modifiers at +1
    Char = 0x03,        // a typed character (dword at +6) for the chat input
    LeftDown = 0x10,    // left button pressed at the mouse position (+0x44/+0x48)
    LeftDouble = 0x11,  // probably the double click; handled like 0x10
    LeftUp = 0x12,      // left button released: the drag selection (0x7dfd38.. to 0x7dfb9c..)
    RightDown = 0x13,   // right button pressed (remembers the time, 0x7dfd70)
    RightUp = 0x15,     // right button released: a short click sends the selection somewhere
    MouseMove = 0x16,   // new mouse position (x, y at +8/+10)
    RightDrag = 0x17,   // mouse moved with the right button: scrolls by (dx, dy) at +8/+10
    Music = 0x20,       // the music thread: byte 2 == 1 = track ended
};

// Modifier bits of event byte 1 (CSiedlerMainWindow::OnKey).
constexpr std::uint8_t kModShift = 1;
constexpr std::uint8_t kModAlt = 2;
constexpr std::uint8_t kModCtrl = 4;

// One event.
#pragma pack(push, 1)
union UiEvent {
    struct {
        UiEventType type;
        std::uint8_t modifiers;  // kMod* bits (keys and clicks)
        std::uint8_t arg2;       // (Music: 1 = track ended)
        std::uint8_t arg3;
        std::int8_t key;  // KeyDown: the virtual key code
        std::uint8_t arg5;
        std::uint8_t char_lo[2];  // (Char: the low half of `character`)
        std::uint16_t x;          // MouseMove: position; RightDrag: signed delta
        std::uint16_t y;
        std::uint8_t rest[8];
    };
    struct {
        std::uint8_t before_character[6];
        std::uint32_t character;  // Char: ChatInputChar's argument
    };
    std::uint32_t dwords[5];  // as the input event queue carries it
};
#pragma pack(pop)
static_assert(sizeof(UiEvent) == 20);
static_assert(offsetof(UiEvent, x) == 8);
static_assert(offsetof(UiEvent, character) == 6);

// The chat line message to the network (type 6).
struct ChatLine {
    std::uint8_t type;         // 6
    std::uint8_t unk01;        // 0
    std::uint8_t size;         // in bytes, a multiple of 4
    std::uint8_t unk03;        // 0
    std::uint8_t sender;       // the player's network id
    std::uint8_t length;       // characters
    std::uint8_t unused6[2];   // never written
    std::uint32_t recipients;  // a bit per network id
    char16_t text[0x1fa];
};
static_assert(sizeof(ChatLine) == 0x400);
static_assert(offsetof(ChatLine, recipients) == 8);
static_assert(offsetof(ChatLine, text) == 12);

// CLogicThread::hover_state: what the current event is.
constexpr std::int32_t kHoverNone = 0;     // a real event
constexpr std::int32_t kHoverIdle = 1;     // the mouse has been still for more than 10 calls
constexpr std::int32_t kHoverEvent = 2;    // the synthesized hover event: handlers set the tooltip (+0x54)
constexpr std::int32_t kHoverPending = 3;  // exactly 10 calls without a move: synthesize the hover event

// CLogicThread::PushUiFeedback values (probably sounds).
constexpr std::uint32_t kFeedbackClick = 0x3d;  // a panel button was pressed

// A tooltip: game text id (group 8) shown for the hovered button.
constexpr std::uint32_t Tooltip(std::uint32_t index) { return 8u << 16 | index; }

// ---------------------------------------------------------------- what a call keeps From one event to the next. A
// handler that reads a field it didn't write for the same event reads what an earlier one left.
struct FrameLocals {
    UiEvent event;  // a hover event writes only its type, the rest stays
    // The command message being built (byte 0 type 0x21, byte 1 the command, byte 2 the size; the payload from byte 4).
    // Each push writes only the bytes it needs; the rest stay from the previous command of the same call.
    std::uint8_t command[0x100];
    // The chat line sent by Enter ({6, 0, size, 0, slot, length, ?, ?, recipients, wide text}; bytes 6 and 7 are never
    // written).
    ChatLine chat_message;
    // The buffer of the formatted texts.
    char text[0x400];
    // The work-area search of MapClick: the last candidate tile; used again when the search doesn't run
    // (events_map.cpp).
    std::uint32_t work_area_x;
    std::uint32_t work_area_y;
    // The area search of the storehouse's goods choice (events_building_info.cpp): the last tile searched.
    std::uint32_t area_search_x;
    std::uint32_t area_search_y;
    // The owner of the attacked tile (RightUp, a byte).
    std::uint8_t target_owner;
    // Written by the players menu (menu 6, events_players.cpp) and read by the key F5 of a later event
    // (events_keys.cpp); the cheat input clears it or makes it non-zero.
    std::uint32_t targets_were_team;
};

// ---------------------------------------------------------------- run
// What a handler works with.
struct Run {
    CLogicThread* thread;
    FrameLocals* frame;
    // The panel cell of the click/hover (events_panel.cpp): (mouse - draw origin) / g_uiCellSize, column and row.
    std::int32_t column = 0;
    std::int32_t row = 0;

    CGameData* world() const { return thread->world.get(); }
    const UiEvent& event() const { return frame->event; }
    UiEventType type() const { return frame->event.type; }
    // True when the event is a real one (not the hover event): the
    // handlers act; otherwise they only set the tooltip.
    bool Acting() const { return thread->hover_state == kHoverNone; }
};

// The settler groups by group number; -1 (g_currentSettlerGroup without a
// selection) has no settlers (events_keys.cpp).
std::uint16_t GroupCount(std::int32_t group);
std::uint16_t& GroupEntry(std::int32_t group, std::int32_t index);
// CLogicThread::ShowMessage(text, colour of the local player) (events_keys.cpp).
void ShowWideMessage(Run& run, const std::u16string& text);

// Helpers of the frame (process_events.cpp).
// CLogicThread::PushUiFeedback(value).
void Feedback(Run& run, std::uint32_t value = kFeedbackClick);
// Starts a command message ({0x21, id, size}); the caller writes the payload from byte 4. Byte 3 is never written.
std::uint8_t* BeginCommand(Run& run, CommandId id, std::uint8_t size);
// The command being built, to the network; `dwords` of it.
void PushCommand(Run& run, std::uint32_t dwords);
// The same while the game runs (g_gameOutcome != 0).
void SendCommand(Run& run, std::uint32_t dwords);
// A button of the usual kind: true with its sound on a real click; on the hover event its tooltip is set.
bool Press(Run& run, std::uint32_t tooltip, std::uint32_t feedback = kFeedbackClick);
// The world's refresh_ui = 1 (the panel is redrawn).
void RefreshUi(Run& run);
// g_gameSettings.IsMultiplayer().
bool IsMultiplayer();

// ---------------------------------------------------------------- handlers
// events_mouse.cpp: the event while g_worldUpdateDisabled is set (only
// Escape, mouse moves/drags, the finish button and the minimap).
void RestrictedEvent(Run& run);
// events_keys.cpp: a KeyDown event (not consumed by the chat input).
void KeyDown(Run& run);
// events_panel.cpp: a left click (LeftDown / LeftDouble) or the hover event
// on the panel, the tutorial click and the map click (0x525866..0x5339a1).
void LeftClick(Run& run);
// The menus' parts of LeftClick; each checks its menu (world ui_selection_mode) itself. Called in this order of menus:
// 1, 2, 3, 8, 7, 6, 5, 4, 11.
void BuildMenuClick(Run& run);     // events_build_menu.cpp: menu 1, 0x526e14..0x528a38
void StatisticsClick(Run& run);    // events_statistics.cpp: menu 2, 0x528a38..0x52c237
void SettlerMenusClick(Run& run);  // events_settler_menus.cpp: menu 3, 0x52c237..0x52e1b0
void MessageMenusClick(Run& run);  // events_message_menus.cpp: menus 8 and 7, 0x52e1b0..0x52ea09
void PlayersClick(Run& run);       // events_players.cpp: menu 6, 0x52ea09..0x52ec5a
void SoldiersClick(Run& run);      // events_soldiers.cpp: menu 5, 0x52ec5a..0x52fe70
void BuildingInfoClick(Run& run);  // events_building_info.cpp: menu 4, 0x52fe70..0x532f4f
// events_map.cpp
void MapClick(Run& run);  // a left click on the map (0x532fe4..0x53398b)
void LeftUp(Run& run);    // LeftUp: the drag selection (0x5339a1..0x534301)
void RightUp(Run& run);   // RightUp: the command for the selection (0x534317..0x5348fa)
// events_mouse.cpp
void MouseMove(Run& run);                   // MouseMove (0x5348fa..)
void RightDrag(Run& run, bool restricted);  // RightDrag (restricted: the copy of the restricted mode)
void EdgeScroll(CLogicThread* thread);      // after the loop: scrolling at the screen edges (0x534abe)

}  // namespace s3re::game::events
