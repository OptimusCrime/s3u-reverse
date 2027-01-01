// Small CLogicThread members: its wiring, the message lines' time, the settler groups and the selection
// (re/logic_thread.md).

#include "game/logic/logic_thread_members.h"
#include "game/call.h"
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

constexpr std::uint32_t kAreaLimit = 0x1000;  // area numbers below this are checked
constexpr std::uint8_t kFreeArea = 0xff;      // Area::player of an unused area
constexpr std::int32_t kNoGroup = -1;         // g_currentSettlerGroup: no group shown

}  // namespace

// Hands the logic thread its connections before it starts: the queues to and from the network thread, the draw-data
// exchange with the draw thread and the lobby objects.
void CLogicThread::Setup(s3re::game::MessageQueue* a1, s3re::game::MessageQueue* a2, s3re::game::MessageQueue* a3,
                         std::uint32_t a4, DrawDataSlot* a5, s3re::game::framework::CEvent* a6,
                         s3re::game::framework::CEvent* a7, std::uint32_t a8, lobby::LobbyClient* a9,
                         CLobbyManager* a10) {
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
std::uint32_t CLogicThread::AgeMessages() {
    for (MessageLine& line : messages) {
        if (line.lifetime > 0) {
            line.lifetime = line.lifetime - 1;
            line.dirty = 1;
        }
    }
    return 0;
}

// Deselects everything in the user interface (no settler group, no building) and resets the group's special menu.
// (UpdateGroupMenu(-1) reads the counts and lists one group before the first.)
CGameData* CLogicThread::ClearSelection() {
    g_currentSettlerGroup = kNoGroup;
    if (g_selectedBuilding != 0) {
        g_selectedBuilding = 0;
        group_selection_changed = 0;
    }
    return UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
}

// Stores the settlers of the current selection as settler group `slot` (probably the player's numbered groups), taking
// them out of the other groups, and shows that group. An empty selection leaves everything alone.
CGameData* CLogicThread::StoreSettlerGroup(std::uint32_t slot) {
    SettlerGroups& groups = GlobalSettlerGroups();
    const std::int32_t current = g_currentSettlerGroup.get();
    const std::uint16_t count = SettlersInGroup(current);  // (-1 without a selection)
    if (count == 0) {
        return nullptr;
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        groups.lists[slot][i] = groups.lists[current][i];
    }
    groups.counts[slot] = count;
    g_settlerGroupChanged[slot] = 1;
    for (std::uint32_t i = 0; i < groups.counts[slot]; ++i) {
        RemoveSettlerFromGroups(groups.lists[slot][i], slot);
    }
    g_currentSettlerGroup = static_cast<std::int32_t>(slot);
    return UpdateGroupMenu(slot);
}

// Where a good stands in an area's transport order (0..35; probably shown by the transport priority menu). 0 when the
// area is free or the good isn't in its list.
std::uint32_t CLogicThread::GoodsPriorityPosition(std::uint32_t area, std::uint32_t good) {
    if (area >= kAreaLimit) {
        return 0;
    }
    const layout::Area& record = world->areas[area];
    if (record.player == kFreeArea) {
        return 0;
    }
    for (std::uint32_t position = 0; position < layout::kGoodsTypes; ++position) {
        if (record.settings4[position] == good) {
            return position;
        }
    }
    return 0;
}

// Fills a map-effect draw record (graphic, position, frame and brightness of one visible effect) for the draw thread.
DrawExtraSprite* DrawExtraSprite_Construct_args(DrawExtraSprite* self, std::uint32_t a1, std::uint32_t a2,
                                                std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    self->x = static_cast<std::int32_t>(a1);
    self->y = static_cast<std::int32_t>(a2);
    self->column = static_cast<std::int32_t>(a3);
    self->row = static_cast<std::int32_t>(a4);
    self->animation = a5;
    self->frame = static_cast<std::int32_t>(a6);
    self->colour = a7;
    self->param = static_cast<std::int32_t>(a8);
    self->sound = a9;
    return self;
}

S3RE_METHOD(0x0053c970, CLogicThread::Setup);
S3RE_METHOD(0x0051e650, CLogicThread::ClearMessages);
S3RE_METHOD(0x0051e680, CLogicThread::AgeMessages);
S3RE_METHOD(0x00542630, CLogicThread::ClearSelection);
S3RE_METHOD(0x00542820, CLogicThread::StoreSettlerGroup);
S3RE_METHOD(0x00542d40, CLogicThread::GoodsPriorityPosition);
S3RE_FUNCTION(0x005437e0, DrawExtraSprite_Construct_args);

namespace {

constexpr std::int32_t kGroupSelectionMode = 5;  // ui_selection_mode of a selected settler group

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
void CLogicThread::SelectSettlerGroup(std::uint32_t group) {
    CLogicThread* thread = this;
    SettlerGroups& groups = GlobalSettlerGroups();
    const std::uint16_t count = groups.counts[group];
    if (count == 0) {
        return;
    }
    if (static_cast<std::uint32_t>(g_currentSettlerGroup.get()) != group) {
        g_currentSettlerGroup = static_cast<std::int32_t>(group);
        ShowGroup(thread);
        UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
        return;
    }
    CGameData* world = thread->world.get();
    std::uint32_t sumX = 0, sumY = 0, own = 0;
    for (std::uint32_t i = 0; i < count; ++i) {
        const layout::Settler& settler = world->settlers[groups.lists[group][i]];
        if (static_cast<std::uint32_t>(settler.owner) == static_cast<std::uint32_t>(world->local_player)) {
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
void CLogicThread::SelectSettlersOfType(std::uint32_t type, std::uint32_t mode) {
    if (mode != 1 && mode != 2 && mode != 3) {
        return;
    }
    CLogicThread* thread = this;
    const std::uint32_t centreX = thread->world->ScreenCenterTileX();
    const std::uint32_t centreY = thread->world->ScreenCenterTileY();
    const std::uint32_t wanted = mode == 1 ? 1 : 100;
    const std::uint32_t offsets = mode == 3 ? 19995 : 3000;
    SettlerGroups& groups = GlobalSettlerGroups();
    std::uint16_t* const list = groups.lists[0];
    std::uint32_t found = 0;
    for (std::uint32_t i = 0; i < offsets && found != wanted; ++i) {
        CGameData* world = thread->world.get();
        const layout::MapOffset& offset = world->offsets[i];
        const std::uint32_t x = centreX + static_cast<std::uint32_t>(offset.dx);
        const std::uint32_t y = centreY + static_cast<std::uint32_t>(offset.dy);
        if (world->IsOnMap(x, y) == 0) {
            continue;
        }
        CGameData* const w = thread->world.get();
        const std::uint32_t number = TileAtOffset(w, TileOffset(x, y)).settler;
        if (number == 0) {
            continue;
        }
        const layout::Settler& settler = w->settlers[number];
        if (static_cast<std::uint32_t>(settler.owner) != static_cast<std::uint32_t>(w->local_player) ||
            static_cast<std::uint32_t>(settler.art) != type) {
            continue;
        }
        bool known = false;
        for (std::uint32_t k = 0; k < found; ++k) {
            if (list[k] == number) {
                known = true;
            }
        }
        if (known) {
            continue;
        }
        list[found] = static_cast<std::uint16_t>(number);
        RemoveSettlerFromGroups(number, 0u);
        ++found;
    }
    if (found == 0) {
        return;
    }
    groups.counts[0] = static_cast<std::uint16_t>(found);
    g_currentSettlerGroup = 0;
    g_settlerGroupChanged[0] = 1;
    ShowGroup(thread);
    UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
}

S3RE_METHOD(0x00542660, CLogicThread::SelectSettlerGroup);
S3RE_METHOD(0x00542b60, CLogicThread::SelectSettlersOfType);

namespace {}  // namespace

}  // namespace s3re::game
