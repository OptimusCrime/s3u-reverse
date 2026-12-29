// Small CLogicThread members (Volker\LogicInit.cpp, LogicDraw.cpp; see
// re/logic_thread.md for the fields).
//
// CLogicThread::Setup (0x0053c970): (a1..a10) thiscall, ret 0x28. Stores the
//   wiring the app (0x405630) hands over before the thread runs: +0x3c0 = a1,
//   the net queues +0x3c4 = a2 / +0x3c8 = a3, byte +0x3b8 = a4, the shared
//   draw slot +0x3cc = a5, the draw event +0x3d4 = a6, the draw-request event
//   +0x3d8 = a7, +0x3a8 = a8, the lobby +0x66c = a9, the lobby client +0x670 =
//   a10. EAX not used (it holds a9 at the end).
// CLogicThread::ClearMessages (0x0051e650): () thiscall: every one of the 20
//   message lines gets lifetime 0 and dirty 1; the current line becomes
//   message_count - 1. EAX not used.
// CLogicThread::AgeMessages (0x0051e680): () thiscall, called once per tick
//   by Step: every line with a lifetime > 0 (signed) loses one tick and is
//   marked dirty. EAX not used.
// CLogicThread::ClearSelection (0x00542630): () thiscall: no settler group
//   shown (g_currentSettlerGroup = -1); if a building was selected,
//   g_selectedBuilding = 0 and +0x4c = 0; then UpdateGroupMenu(-1) (which
//   reads the counts and lists one group before the first, as in the
//   original) and returns its EAX (the world pointer).
// CLogicThread::StoreSettlerGroup (0x00542820): (slot) thiscall, ret 4: when
//   the current group (g_currentSettlerGroup) has settlers, copies its list
//   into group `slot` (probably Ctrl+number), marks that group changed,
//   calls RemoveSettlerFromGroups(settler, slot) for each of its settlers
//   (the count is re-read every time), makes `slot` the current group and
//   returns UpdateGroupMenu(slot) (the world pointer). An empty current group
//   leaves everything alone; EAX is then the caller's (callers don't use
//   it). Neither group number is range-checked.
// CLogicThread::GoodsPriorityPosition (0x00542d40): (area, good) thiscall,
//   ret 8: the position (0..35) of `good` in the transport order list of
//   area `area` (Area::settings4, compared as zero-extended bytes with the
//   whole dword), or 0 when the area number is 0x1000 or more (unsigned),
//   the area is free (player 0xff) or the good isn't in the list.
// DrawExtraSprite::DrawExtraSprite (0x005437e0, was LogicRecord24_args): (a1..a9)
//   thiscall, ret 0x24: the nine dwords of a map-effect draw record in
//   argument order; EAX = this. Called by MapEffect::MakeDrawRecord 0x544100.
//   (The default constructor 0x5437b0 is in graphics_helpers.cpp.)

#include "game/world_methods.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kMessageLines = sizeof(CLogicThread::messages) / sizeof(CLogicThread::messages[0]);
static_assert(kMessageLines == 20);

constexpr std::uint32_t kAreaLimit = 0x1000;     // area numbers below this are checked
constexpr std::uint8_t kFreeArea = 0xff;         // Area::player of an unused area
constexpr std::int32_t kNoGroup = -1;            // g_currentSettlerGroup: no group shown

}  // namespace

using ThreadFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx);
// Purpose: Hands the logic thread its connections before it starts: the
// queues to and from the network thread, the draw-data exchange with the
// draw thread and the lobby objects.
void __fastcall CLogicThread_Setup(CLogicThread* self, void*, s3re::game::MessageQueue* a1, s3re::game::MessageQueue* a2,
                                            s3re::game::MessageQueue* a3, std::uint32_t a4, void* a5, s3re::game::framework::CEvent* a6,
                                            s3re::game::framework::CEvent* a7, std::uint32_t a8, lobby::LobbyClient* a9, CLobbyManager* a10) {
    CLogicThread* thread = self;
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

// Purpose: Removes all messages from the screen (their lines expire at once
// and are redrawn).
void __fastcall CLogicThread_ClearMessages(CLogicThread* self, void*) {
    CLogicThread* thread = self;
    for (MessageLine& line : thread->messages) {
        line.lifetime = 0;
        line.dirty = 1;
    }
    thread->message_index = thread->message_count - 1;
}

// Purpose: Counts down the time the on-screen messages stay visible, once per
// game tick.
std::uint32_t __fastcall CLogicThread_AgeMessages(CLogicThread* self, void*) {
    for (MessageLine& line : self->messages) {
        if (line.lifetime > 0) {
            line.lifetime = line.lifetime - 1;
            line.dirty = 1;
        }
    }
    return 0;
}

// Purpose: Deselects everything in the user interface (no settler group, no
// building) and resets the group's special menu.
CGameData* __fastcall CLogicThread_ClearSelection(CLogicThread* self, void*) {
    g_currentSettlerGroup = kNoGroup;
    if (g_selectedBuilding != 0) {
        g_selectedBuilding = 0;
        self->group_selection_changed = 0;
    }
    return self->UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
}

// Purpose: Stores the settlers of the current selection as settler group
// `slot` (probably the player's numbered groups), taking them out of the
// other groups, and shows that group.
CGameData* __fastcall CLogicThread_StoreSettlerGroup(CLogicThread* self, void*, std::uint32_t slot) {
    SettlerGroups& groups = GlobalSettlerGroups();
    const std::int32_t current = g_currentSettlerGroup.get();
    const std::uint16_t count = SettlersInGroup(current);  // (-1 without a selection)
    if (count == 0) {
        return nullptr;  // (the original leaves the caller's EAX; no caller uses it)
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        groups.lists[slot][i] = groups.lists[current][i];
    }
    groups.counts[slot] = count;
    g_settlerGroupChanged[slot] = 1;
    // The count is re-read after every call (RemoveSettlerFromGroups skips
    // `slot`, so it doesn't change).
    for (std::uint32_t i = 0; i < groups.counts[slot]; ++i) {
        self->RemoveSettlerFromGroups(groups.lists[slot][i], slot);
    }
    g_currentSettlerGroup = static_cast<std::int32_t>(slot);
    return self->UpdateGroupMenu(slot);
}

// Purpose: Where a good stands in an area's transport order (probably shown
// by the transport priority menu).
std::uint32_t __fastcall CLogicThread_GoodsPriorityPosition(CLogicThread* self, void*, std::uint32_t area,
                                                            std::uint32_t good) {
    if (area >= kAreaLimit) {
        return 0;
    }
    const layout::Area& record = self->world->areas[area];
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

// Purpose: Fills a map-effect draw record (graphic, position, frame and
// brightness of one visible effect) for the draw thread.
DrawExtraSprite* __fastcall DrawExtraSprite_Construct_args(DrawExtraSprite* self, void*, std::uint32_t a1,
                                                       std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                       std::uint32_t a5, std::uint32_t a6, std::uint32_t a7,
                                                       std::uint32_t a8, std::uint32_t a9) {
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

S3RE_HOOK(0x0053c970, CLogicThread_Setup,decltype(&CLogicThread_Setup), Original_CLogicThread_Setup, CLogicThread_Setup);
S3RE_HOOK(0x0051e650, CLogicThread_ClearMessages, decltype(&CLogicThread_ClearMessages), Original_CLogicThread_ClearMessages,
          CLogicThread_ClearMessages);
S3RE_HOOK(0x0051e680, CLogicThread_AgeMessages, decltype(&CLogicThread_AgeMessages), Original_CLogicThread_AgeMessages,
          CLogicThread_AgeMessages);
S3RE_HOOK(0x00542630, CLogicThread_ClearSelection, decltype(&CLogicThread_ClearSelection), Original_CLogicThread_ClearSelection,
          CLogicThread_ClearSelection);
S3RE_HOOK(0x00542820, CLogicThread_StoreSettlerGroup, decltype(&CLogicThread_StoreSettlerGroup), Original_CLogicThread_StoreSettlerGroup,
          CLogicThread_StoreSettlerGroup);
using ThreadPairFn = decltype(&CLogicThread_GoodsPriorityPosition);
S3RE_HOOK(0x00542d40, CLogicThread_GoodsPriorityPosition, ThreadPairFn,
          Original_CLogicThread_GoodsPriorityPosition, CLogicThread_GoodsPriorityPosition);
using Record24Fn = decltype(&DrawExtraSprite_Construct_args);
S3RE_HOOK(0x005437e0, DrawExtraSprite_Construct_args, Record24Fn, Original_DrawExtraSprite_Construct_args,
          DrawExtraSprite_Construct_args);

// CLogicThread::SelectSettlerGroup (0x00542660): (group) thiscall, ret 4; ProcessEvents calls it for a
//   group hotkey. An empty group does nothing. A group that isn't the current one becomes current: the
//   thread's +0x4c = 1, no building selected, selection mode 5, special menu 0, refresh the UI, and
//   UpdateGroupMenu(group) (its EAX is returned; the original also sums the positions of the local
//   player's settlers there without using them). Pressing the current group again centres the camera
//   on the average position (unsigned division) of its settlers that belong to the local player (none:
//   nothing) and clears world+0x2d264 (redraw). The group number is not range-checked. EAX not used
//   by the caller.
// CLogicThread::SelectSettlersOfType (0x00542b60): (type, mode) thiscall, ret 8; ProcessEvents calls it
//   (probably for a double click on a settler, mode 1..3; any other mode does nothing). From the tile at
//   the screen centre, the first 3000 (mode 3: 19995) entries of the world's ring table (offsets
//   sorted by distance) are visited in order: a tile on the map (IsOnMap) with a settler of the local
//   player (owner compared with the whole dword) and of `type` (the type byte compared with the whole
//   dword) that is not yet in the list is appended to settler group 0's list (RemoveSettlerFromGroups(
//   settler, 0) for each), up to 100 settlers (mode 1: one). If any were found, group 0 holds them and
//   becomes current (changed, thread +0x4c = 1, no building, selection mode 5, special menu 0, refresh)
//   and UpdateGroupMenu(0) runs. EAX not used by the callers.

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

// Purpose: Selects a numbered settler group (hotkey); pressing it again
// moves the camera to the group.
void __fastcall CLogicThread_SelectSettlerGroup(CLogicThread* self, void*, std::uint32_t group) {
    CLogicThread* thread = self;
    SettlerGroups& groups = GlobalSettlerGroups();
    const std::uint16_t count = groups.counts[group];
    if (count == 0) {
        return;
    }
    if (static_cast<std::uint32_t>(g_currentSettlerGroup.get()) != group) {
        g_currentSettlerGroup = static_cast<std::int32_t>(group);
        ShowGroup(thread);
        self->UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
        return;
    }
    CGameData* world = thread->world;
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

// Purpose: Selects the local player's settlers of one type around the
// screen centre (probably a double click on a settler: the nearest one, or
// up to 100 nearby, or on a larger area) as settler group 0.
void __fastcall CLogicThread_SelectSettlersOfType(CLogicThread* self, void*, std::uint32_t type,
                                                           std::uint32_t mode) {
    if (mode != 1 && mode != 2 && mode != 3) {
        return;
    }
    CLogicThread* thread = self;
    const std::uint32_t centreX = thread->world->ScreenCenterTileX();
    const std::uint32_t centreY = thread->world->ScreenCenterTileY();
    const std::uint32_t wanted = mode == 1 ? 1 : 100;
    const std::uint32_t offsets = mode == 3 ? 19995 : 3000;
    SettlerGroups& groups = GlobalSettlerGroups();
    std::uint16_t* const list = groups.lists[0];
    std::uint32_t found = 0;
    for (std::uint32_t i = 0; i < offsets && found != wanted; ++i) {
        CGameData* world = thread->world;
        const layout::MapOffset& offset = world->offsets[i];
        const std::uint32_t x = centreX + static_cast<std::uint32_t>(offset.dx);
        const std::uint32_t y = centreY + static_cast<std::uint32_t>(offset.dy);
        if (world->IsOnMap(x, y) == 0) {
            continue;
        }
        CGameData* const w = thread->world;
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
        self->RemoveSettlerFromGroups(number, 0u);
        ++found;
    }
    if (found == 0) {
        return;
    }
    groups.counts[0] = static_cast<std::uint16_t>(found);
    g_currentSettlerGroup = 0;
    g_settlerGroupChanged[0] = 1;
    ShowGroup(thread);
    self->UpdateGroupMenu(static_cast<std::uint32_t>(g_currentSettlerGroup.get()));
}

S3RE_HOOK(0x00542660, CLogicThread_SelectSettlerGroup, decltype(&CLogicThread_SelectSettlerGroup), Original_CLogicThread_SelectSettlerGroup,
          CLogicThread_SelectSettlerGroup);
S3RE_HOOK(0x00542b60, CLogicThread_SelectSettlersOfType, decltype(&CLogicThread_SelectSettlersOfType), Original_CLogicThread_SelectSettlersOfType,
          CLogicThread_SelectSettlersOfType);

namespace {

std::uint32_t CallSelectGroup(CLogicThread* thread, std::uint32_t group, std::uint32_t, bool original) {
    // (EAX: not used by the one caller, ProcessEvents 0x525cfa; only the
    // side effects are compared.)
    if (original) {
        Original_CLogicThread_SelectSettlerGroup(thread, nullptr, group);
    } else {
        CLogicThread_SelectSettlerGroup(thread, nullptr, group);
    }
    return 0;
}

}  // namespace

}  // namespace s3re::game
