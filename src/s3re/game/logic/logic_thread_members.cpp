// Small CLogicThread members: its wiring, the message lines' time, the settler groups and the selection
// (re/logic_thread.md).

#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kMessageLines = sizeof(CLogicThread::messages) / sizeof(CLogicThread::messages[0]);
static_assert(kMessageLines == 20);

constexpr int kAreaLimit = 0x1000;        // area numbers below this are checked
constexpr std::uint8_t kFreeArea = 0xff;  // Area::player of an unused area
constexpr int kNoGroup = -1;              // g_currentSettlerGroup: no group shown

}  // namespace

// Hands the logic thread its connections before it starts: the queues to and from the network thread, the draw-data
// exchange with the draw thread and the lobby objects.
void CLogicThread::Setup(s3re::game::MessageQueue* a1, s3re::game::MessageQueue* a2, s3re::game::MessageQueue* a3,
                         int a4, DrawDataSlot* a5, s3re::game::framework::CEvent* a6, s3re::game::framework::CEvent* a7,
                         int a8, lobby::LobbyClient* a9, CLobbyManager* a10) {
    CLogicThread* thread = this;
    thread->ui_events = a1;
    thread->toNet = a2;
    thread->fromNet = a3;
    thread->setup_3b8 = static_cast<std::uint8_t>(a4);
    thread->draw_slot = a5;
    thread->draw_event = a6;
    thread->draw_request_event = a7;
    thread->setup_3a8 = a8;
    thread->lobby = a9;
    thread->lobby_client = a10;
}

// Removes all messages from the screen (their lines expire at once and are redrawn).
void CLogicThread::ClearMessages() {
    CLogicThread* thread = this;
    for (MessageLine& line : thread->messages) {
        line.lifetime = 0;
        line.dirty = 1;
    }
    thread->message_index = thread->message_count - 1;
}

// Counts down the time the on-screen messages stay visible, once per game tick.
void CLogicThread::AgeMessages() {
    for (MessageLine& line : messages) {
        if (line.lifetime > 0) {
            line.lifetime = line.lifetime - 1;
            line.dirty = 1;
        }
    }
}

// Deselects everything in the user interface (no settler group, no building) and resets the group's special menu.
// (UpdateGroupMenu(-1) reads the counts and lists one group before the first.)
void CLogicThread::ClearSelection() {
    g_currentSettlerGroup = kNoGroup;
    if (g_selectedBuilding != 0) {
        g_selectedBuilding = 0;
        group_selection_changed = 0;
    }
    UpdateGroupMenu(g_currentSettlerGroup.get());
}

// Stores the settlers of the current selection as settler group `slot` (probably the player's numbered groups), taking
// them out of the other groups, and shows that group. An empty selection leaves everything alone.
void CLogicThread::StoreSettlerGroup(int slot) {
    SettlerGroups& groups = GlobalSettlerGroups();
    const int current = g_currentSettlerGroup.get();
    const std::uint16_t count = SettlersInGroup(current);  // (-1 without a selection)
    if (count == 0) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        groups.lists[slot][i] = groups.lists[current][i];
    }
    groups.counts[slot] = count;
    g_settlerGroupChanged[slot] = 1;
    for (int i = 0; i < groups.counts[slot]; ++i) {
        RemoveSettlerFromGroups(groups.lists[slot][i], slot);
    }
    g_currentSettlerGroup = slot;
    UpdateGroupMenu(slot);
}

// Where a good stands in an area's transport order (0..35; probably shown by the transport priority menu). 0 when the
// area is free or the good isn't in its list.
int CLogicThread::GoodsPriorityPosition(int area, int good) {
    if (area >= kAreaLimit) {
        return 0;
    }
    const layout::Area& record = world->areas[area];
    if (record.player == kFreeArea) {
        return 0;
    }
    for (int position = 0; position < layout::kGoodsTypes; ++position) {
        if (record.transport_rank[position] == good) {
            return position;
        }
    }
    return 0;
}

S3RE_METHOD(0x0053c970, CLogicThread::Setup);
S3RE_METHOD(0x0051e650, CLogicThread::ClearMessages);
S3RE_METHOD(0x0051e680, CLogicThread::AgeMessages);
S3RE_METHOD(0x00542630, CLogicThread::ClearSelection);
S3RE_METHOD(0x00542820, CLogicThread::StoreSettlerGroup);
S3RE_METHOD(0x00542d40, CLogicThread::GoodsPriorityPosition);

namespace {

constexpr int kGroupSelectionMode = 5;  // ui_selection_mode of a selected settler group

// What becomes of the UI when a settler group is selected (0x54270f, 0x542ce1).
void ShowGroup(CLogicThread* thread) {
    thread->group_selection_changed = 1;
    g_selectedBuilding = 0;
    thread->world->ui_selection_mode = kGroupSelectionMode;
    thread->world->ui_special_menu = 0;
    thread->world->refresh_ui = 1;
}

}  // namespace

// Selects a numbered settler group (hotkey); pressing it again moves the camera to the average position of its
// settlers. An empty group does nothing.
void CLogicThread::SelectSettlerGroup(int group) {
    CLogicThread* thread = this;
    SettlerGroups& groups = GlobalSettlerGroups();
    const std::uint16_t count = groups.counts[group];
    if (count == 0) {
        return;
    }
    if (g_currentSettlerGroup.get() != group) {
        g_currentSettlerGroup = group;
        ShowGroup(thread);
        UpdateGroupMenu(g_currentSettlerGroup.get());
        return;
    }
    CGameData* world = thread->world.get();
    int sumX = 0, sumY = 0, own = 0;
    for (int i = 0; i < count; ++i) {
        const layout::Settler& settler = world->settlers[groups.lists[group][i]];
        if (settler.owner == world->local_player) {
            sumX += settler.x;
            sumY += settler.y;
            ++own;
        }
    }
    if (own == 0) {
        return;
    }
    world->CenterCameraOnTile(sumX / own, sumY / own);
    thread->world->redraw = 0;
}

// Selects the local player's settlers of one type around the screen centre (probably a double click on a settler) as
// settler group 0: mode 1 the nearest one, mode 2 up to 100 within the first 3000 map offsets, mode 3 within 19995.
void CLogicThread::SelectSettlersOfType(int type, int mode) {
    if (mode != 1 && mode != 2 && mode != 3) {
        return;
    }
    CLogicThread* thread = this;
    const int centreX = thread->world->ScreenCenterTileX();
    const int centreY = thread->world->ScreenCenterTileY();
    const int wanted = mode == 1 ? 1 : 100;
    const int offsets = mode == 3 ? 19995 : 3000;
    SettlerGroups& groups = GlobalSettlerGroups();
    std::uint16_t* const list = groups.lists[0];
    int found = 0;
    for (int i = 0; i < offsets && found != wanted; ++i) {
        CGameData* world = thread->world.get();
        const layout::MapOffset& offset = world->offsets[i];
        const int x = centreX + offset.dx;
        const int y = centreY + offset.dy;
        if (!world->IsOnMap(x, y)) {
            continue;
        }
        CGameData* const w = thread->world.get();
        const int number = TileAtOffset(w, TileOffset(x, y)).settler;
        if (number == 0) {
            continue;
        }
        const layout::Settler& settler = w->settlers[number];
        if (settler.owner != w->local_player || static_cast<int>(settler.art) != type) {
            continue;
        }
        bool known = false;
        for (int k = 0; k < found; ++k) {
            if (list[k] == number) {
                known = true;
            }
        }
        if (known) {
            continue;
        }
        list[found] = static_cast<std::uint16_t>(number);
        RemoveSettlerFromGroups(number, 0);
        ++found;
    }
    if (found == 0) {
        return;
    }
    groups.counts[0] = static_cast<std::uint16_t>(found);
    g_currentSettlerGroup = 0;
    g_settlerGroupChanged[0] = 1;
    ShowGroup(thread);
    UpdateGroupMenu(g_currentSettlerGroup.get());
}

S3RE_METHOD(0x00542660, CLogicThread::SelectSettlerGroup);
S3RE_METHOD(0x00542b60, CLogicThread::SelectSettlersOfType);

}  // namespace s3re::game
