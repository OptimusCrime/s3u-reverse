// Notifications of the local player (messages such as "a building is under
// attack", with a position the player can jump to).
//
// CGameData::NotifyLocalPlayer (0x004fec10): (player, type, x, y). Only for
//   the local player (world+0x2d2d4). The kind table at S3.EXE 0x659dd0
//   (20 bytes per type: list 1..4, level, icon/graphics id, repeat time,
//   radius) decides: nothing happens if the type's level is below
//   9 - the notification level setting (GetMemberDword64 on the config
//   object 0x7a7af0; signed compare). With a radius, a notification of the
//   same type within that distance (TileDistance < radius) of a running
//   repeat timer (world+0x2e5e0, 10 per type, the list ends at the first
//   free one) is suppressed. Otherwise the notification {type, x, y} goes
//   into the first free entry (type 0) of its list (world+0x2d320, 4 x
//   100; nothing if full) with a sound/UI feedback (PushUiFeedback 0x50
//   for types 3 and 20; 0x50 then 0x5a for types 4 and 10; else 0x6e), and
//   with a radius a repeat timer {repeat time, x, y} starts in the first
//   free timer slot of the type (none if all 10 run; the timer is set even
//   when the list was full). EAX: callers don't use it. ret 0x10.
// thiscall (ECX = world).

#include "game/call.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
layout::MapEffectTable* __fastcall MapEffects_Construct(layout::MapEffectTable* self, void*);  // environment/map_effect_queries.cpp

std::uint32_t __fastcall GameConfig_NotificationLevel(const GameConfig* self, void* edx);

namespace {

using layout::Notification;
using layout::NotificationTimer;

constexpr std::uint32_t kListEntries = 100;
constexpr std::uint32_t kTimersPerType = 10;

}  // namespace

// Purpose: Tells the local player about an event at a place (e.g. an attack, a mine running out), unless
// the notification level hides it or the same message came from nearby a short while ago.
std::uint32_t __fastcall CGameData_NotifyLocalPlayer(CGameData* world, void*, std::uint32_t player,
                                                     std::uint32_t type, std::uint32_t x, std::uint32_t y) {
    if (static_cast<std::int32_t>(player) != world->local_player) {
        return 0;
    }
    const NotificationKind& kind = g_notificationKinds[type];
    const auto setting = static_cast<std::int32_t>(GameConfig_NotificationLevel(&g_config, nullptr));
    if (kind.level < 9 - setting) {
        return 0;
    }
    NotificationTimer* const timers = world->notification_timers[type];
    if (kind.radius != 0) {
        bool recent = false;
        for (std::uint32_t k = 0; k < kTimersPerType && timers[k].countdown != 0; ++k) {
            if (TileDistance(x, y, static_cast<std::uint32_t>(timers[k].x), static_cast<std::uint32_t>(timers[k].y)) <
                kind.radius) {
                recent = true;
            }
        }
        if (recent) {
            return 0;
        }
    }
    // The original indexes with list - 1 in 32 bits (list 0 lies before the array).
    Notification* const list = &world->notifications[0][0] + (kind.list - 1) * static_cast<std::int32_t>(kListEntries);
    for (std::uint32_t k = 0; k < kListEntries; ++k) {
        if (list[k].type != 0) {
            continue;
        }
        list[k].type = static_cast<std::int32_t>(type);
        list[k].x = static_cast<std::int32_t>(x);
        list[k].y = static_cast<std::int32_t>(y);
        switch (type) {
        case 3:
        case 20:
            CGameData_PushUiFeedback(world, nullptr, 0x50);
            break;
        case 4:
        case 10:
            CGameData_PushUiFeedback(world, nullptr, 0x50);
            CGameData_PushUiFeedback(world, nullptr, 0x5a);
            break;
        default:
            CGameData_PushUiFeedback(world, nullptr, 0x6e);
            break;
        }
        break;
    }
    if (kind.radius == 0) {
        return 0;
    }
    for (std::uint32_t k = 0; k < kTimersPerType; ++k) {
        if (timers[k].countdown == 0) {
            timers[k].countdown = kind.repeat;
            timers[k].x = static_cast<std::int32_t>(x);
            timers[k].y = static_cast<std::int32_t>(y);
            break;
        }
    }
    return 0;  // callers don't use EAX
}

using NotifyFn = decltype(&CGameData_NotifyLocalPlayer);
S3RE_HOOK(0x004fec10, CGameData_NotifyLocalPlayer, NotifyFn, Original_CGameData_NotifyLocalPlayer,
          CGameData_NotifyLocalPlayer);

// CGameData::GoToNotification (0x004fee90): (list) thiscall, ret 4; ProcessEvents calls it when the player
//   clicks one of the four notification buttons (list 1..4, not checked). Takes the list's oldest entry:
//   notification_icon = the icon of its type (g_notificationKinds); unless the last jump (jump_tick) was at
//   most 20 seconds ago (ticks * 64 ms, unsigned 32-bit) and a return position is stored (jump_return_x !=
//   0), the screen-centre tile becomes the return position; jump_tick = now; the camera centres on the
//   entry (CenterCameraOnTile) and a marker effect starts there (MapEffects::Spawn_5450d0(tick, screen x,
//   screen y, x + 3, y + 6) with TileScreenY then TileScreenX). The list then moves up by one: entries 0..98
//   take the next one's values up to the first empty entry (type 0, as it was before the move); entry 99's
//   type becomes 0. EAX not used.

namespace {

constexpr std::uint32_t kJumpMemorySeconds = 20;
constexpr std::uint32_t kTickMilliseconds = 64;
constexpr std::int32_t kMarkerOffsetX = 3;  // the marker effect's end tile, relative to the entry
constexpr std::int32_t kMarkerOffsetY = 6;

}  // namespace

// Purpose: Shows the oldest message of a notification list: the camera
// jumps to its place (remembering where it was, for jumping back), a marker
// appears there, and the message leaves the list.
std::uint32_t __fastcall CGameData_GoToNotification(CGameData* world, void*, std::uint32_t list) {
    // (list - 1) * 100 in 32 bits, as the original.
    Notification* const entries = &world->notifications[0][0] + (list - 1) * kListEntries;
    world->notification_icon = g_notificationKinds[static_cast<std::uint32_t>(entries[0].type)].icon;
    const std::uint32_t seconds = (g_gameTick - world->jump_tick) * kTickMilliseconds / 1000u;
    if (world->jump_return_x == 0 || seconds > kJumpMemorySeconds) {
        world->jump_return_x = static_cast<std::int32_t>(world->ScreenCenterTileX());
        world->jump_return_y = static_cast<std::int32_t>(world->ScreenCenterTileY());
    }
    world->jump_tick = g_gameTick;
    world->CenterCameraOnTile(entries[0].x, entries[0].y);
    const std::int32_t x = entries[0].x;
    const std::int32_t y = entries[0].y;
    const std::uint32_t screenY = world->TileScreenY(x, y);
    const std::uint32_t screenX = world->TileScreenX(x, y);
    world->map_effects.Spawn_5450d0(g_gameTick, screenX, screenY, static_cast<std::uint32_t>(x + kMarkerOffsetX),
                                    static_cast<std::uint32_t>(y + kMarkerOffsetY));
    for (std::uint32_t k = 0; k + 1 < kListEntries && entries[k].type != 0; ++k) {
        entries[k] = entries[k + 1];
    }
    entries[kListEntries - 1].type = 0;
    return 0;
}

using GoToFn = decltype(&CGameData_GoToNotification);
S3RE_HOOK(0x004fee90, CGameData_GoToNotification, GoToFn, Original_CGameData_GoToNotification,
          CGameData_GoToNotification);

}  // namespace s3re::game
