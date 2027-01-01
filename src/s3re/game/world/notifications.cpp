// Notifications of the local player (messages such as "a building is under attack", with a position the player can jump to).
//
// The kind table decides: nothing happens if the type's level is below 9 - the notification level setting. With a radius, a
// notification of the same type within that distance of a running repeat timer (10 per type) is suppressed. Otherwise it goes
// into the first free entry of its list (4 lists of 100; nothing if full) with a sound, and with a radius a repeat timer
// starts (even when the list was full).

#include "game/environment/map_effects.h"
#include "game/class_types.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Notification;
using layout::NotificationTimer;

constexpr std::uint32_t kListEntries = 100;
constexpr std::uint32_t kTimersPerType = 10;

}  // namespace

// 0x4fec10: Tells the local player about an event at a place (e.g. an attack, a mine running out), unless the
// notification level hides it or the same message came from nearby a short while ago.
void CGameData::NotifyLocalPlayer(std::uint32_t player, Notice notice, std::uint32_t x, std::uint32_t y) {
    if (static_cast<std::int32_t>(player) != local_player) {
        return;
    }
    const std::uint32_t type = Value(notice);
    const NotificationKind& kind = g_notificationKinds[type];
    const auto setting = static_cast<std::int32_t>(g_config->NotificationLevel());
    if (kind.level < 9 - setting) {
        return;
    }
    NotificationTimer* const timers = notification_timers[type];
    if (kind.radius != 0) {
        bool recent = false;
        for (std::uint32_t k = 0; k < kTimersPerType && timers[k].countdown != 0; ++k) {
            if (TileDistance(x, y, static_cast<std::uint32_t>(timers[k].x), static_cast<std::uint32_t>(timers[k].y)) <
                kind.radius) {
                recent = true;
            }
        }
        if (recent) {
            return;
        }
    }
    // The original indexes with list - 1 in 32 bits (list 0 lies before the array).
    Notification* const list = &notifications[0][0] + (kind.list - 1) * static_cast<std::int32_t>(kListEntries);
    for (std::uint32_t k = 0; k < kListEntries; ++k) {
        if (list[k].type != 0) {
            continue;
        }
        list[k].type = static_cast<std::int32_t>(type);
        list[k].x = static_cast<std::int32_t>(x);
        list[k].y = static_cast<std::int32_t>(y);
        switch (notice) {
        case Notice::kUnderAttack:
        case Notice{20}: PushUiFeedback(0x50); break;
        case Notice::kTowerSoldierDied:
        case Notice::kShipHit:
            PushUiFeedback(0x50);
            PushUiFeedback(0x5a);
            break;
        default: PushUiFeedback(0x6e); break;
        }
        break;
    }
    if (kind.radius == 0) {
        return;
    }
    for (std::uint32_t k = 0; k < kTimersPerType; ++k) {
        if (timers[k].countdown == 0) {
            timers[k].countdown = kind.repeat;
            timers[k].x = static_cast<std::int32_t>(x);
            timers[k].y = static_cast<std::int32_t>(y);
            break;
        }
    }
}

S3RE_METHOD(0x004fec10, CGameData::NotifyLocalPlayer);

// The player clicked one of the four notification buttons (list 1..4, not checked): the camera goes to the list's oldest
// entry, which leaves the list. Unless the last jump was at most 20 seconds ago and a return position is stored, the tile in
// the middle of the screen becomes the return position.

namespace {

constexpr std::uint32_t kJumpMemorySeconds = 20;
constexpr std::uint32_t kTickMilliseconds = 64;
constexpr std::int32_t kMarkerOffsetX = 3;  // the tile whose fog the marker gets, relative to the entry
constexpr std::int32_t kMarkerOffsetY = 6;

}  // namespace

// 0x4fee90: Shows the oldest message of a notification list: the camera jumps to its place (remembering where it was,
// for jumping back), a marker appears there, and the message leaves the list.
void CGameData::GoToNotification(std::uint32_t list) {
    Notification* const entries = &notifications[0][0] + (list - 1) * kListEntries;
    notification_icon = g_notificationKinds[static_cast<std::uint32_t>(entries[0].type)].icon;
    const std::uint32_t seconds = (g_gameTick - jump_tick) * kTickMilliseconds / 1000u;
    if (jump_return_x == 0 || seconds > kJumpMemorySeconds) {
        jump_return_x = static_cast<std::int32_t>(ScreenCenterTileX());
        jump_return_y = static_cast<std::int32_t>(ScreenCenterTileY());
    }
    jump_tick = g_gameTick;
    CenterCameraOnTile(entries[0].x, entries[0].y);
    const std::int32_t x = entries[0].x;
    const std::int32_t y = entries[0].y;
    EffectPlace marker = EffectPlaceOf(this, x, y);
    marker.tile_x += kMarkerOffsetX;
    marker.tile_y += kMarkerOffsetY;
    map_effects.SpawnNoticeMarker(g_gameTick, marker);
    for (std::uint32_t k = 0; k + 1 < kListEntries && entries[k].type != 0; ++k) {
        entries[k] = entries[k + 1];
    }
    entries[kListEntries - 1].type = 0;
}

S3RE_METHOD(0x004fee90, CGameData::GoToNotification);

}  // namespace s3re::game
