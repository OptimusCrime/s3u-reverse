// Queries on the UI state that lives in the world object, the camera, the settler groups' menu, and what lies under a
// point of the screen. Tile rows are 9 pixels high and tiles 16 pixels wide; the map is drawn skewed, hence the y terms
// in x. Divisions truncate toward zero.

#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "game/thread_order.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {

namespace {

constexpr std::uint32_t kUiFeedbackCapacity = 10;
static_assert(sizeof(CGameData::ui_feedback) / sizeof(CGameData::ui_feedback[0]) == kUiFeedbackCapacity);

std::uint32_t U32(std::int32_t value) { return static_cast<std::uint32_t>(value); }

// Signed division by a positive constant, truncating toward zero, of a 32-bit wrapped sum.
std::uint32_t DivideTruncating(std::uint32_t value, std::int32_t divisor) {
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(value) / divisor);
}

// Rows of 9 pixels above the camera centre, offset by 0x640 pixels.
std::uint32_t CameraRow(CGameData* world) { return DivideTruncating(U32(world->camera_y) + 0x640u, 18); }

std::uint32_t ScreenRows(std::uint32_t shift) {
    const std::uint32_t height = g_screenHeight;
    return (DivideTruncating(height + 0xffu, 9) + 0xbu) >> shift;
}

}  // namespace

// Whether the user interface is in a given selection mode (e.g. building placement). The UI state happens to live
// inside the world object.
std::uint32_t CGameData::IsUiSelectionMode(std::uint32_t mode) { return U32(ui_selection_mode) == mode ? 1 : 0; }

// Whether a UI state field (meaning unknown) has a given value.
std::uint32_t CGameData::IsUiField298(std::uint32_t value) { return U32(ui_special_menu) == value ? 1 : 0; }

// Whether the first parameter of the current UI selection (e.g. which building type) has a given value.
std::uint32_t CGameData::IsUiSelectionParam1(std::uint32_t value) { return U32(ui_selection_param1) == value ? 1 : 0; }

// Whether the second parameter of the current UI selection has a given value.
std::uint32_t CGameData::IsUiSelectionParam2(std::uint32_t value) { return U32(ui_selection_param2) == value ? 1 : 0; }

// Whether the UI is in selection mode 4 with a particular sub-state. A shortcut check used by the UI.
std::uint32_t CGameData::IsUiSelectionMode4Field298Is2() {
    return (U32(ui_selection_mode) == 4 && U32(ui_special_menu) == 2) ? 1 : 0;
}

// Whether the game has ended with outcome 1 (probably 'won'). Queried by the user interface.
std::uint32_t CGameData::IsGameOutcome1(std::uint32_t) { return g_gameOutcome == 1 ? 1 : 0; }

// Which tile is at the centre of the screen (x). Used e.g. to know where the player is looking.
std::uint32_t CGameData::ScreenCenterTileX() {
    const std::uint32_t rowsBelowTop = 100u - CameraRow(this);
    const std::uint32_t skew = (map_size + rowsBelowTop * 2u) >> 1;
    const std::uint32_t width = g_screenWidth;
    const std::uint32_t halfColumns = (DivideTruncating(width + 0x17u, 16) + 0xau) >> 1;
    const std::uint32_t column = DivideTruncating(U32(camera_x) - 0xd0u, 16);
    return column + (ScreenRows(2) - skew + halfColumns);
}

// Which tile is at the centre of the screen (y).
std::uint32_t CGameData::ScreenCenterTileY() { return ScreenRows(1) + CameraRow(this) * 2u - 200u; }

// Keeps the camera inside the map after it has been moved. Quirk kept: the limit of y uses the view's width, not its
// height.
std::uint32_t CGameData::ClampCamera() {
    std::int32_t& cameraX = camera_x;
    std::int32_t& cameraY = camera_y;
    const std::uint32_t size = map_size;
    const std::uint32_t width = g_screenWidth;
    if (cameraX < 0) {
        cameraX = 0;
    }
    const std::uint32_t maxX = size * 24u - width + 0x167u;
    if (cameraX >= static_cast<std::int32_t>(maxX + 1u)) {
        cameraX = static_cast<std::int32_t>(maxX);
    }
    if (cameraY < 0) {
        cameraY = 0;
    }
    std::uint32_t result = size * 9u - width;
    if (cameraY >= static_cast<std::int32_t>(result + 0x177u)) {
        result += 0x176u;
        cameraY = static_cast<std::int32_t>(result);
    }
    return result;
}

// Queues a small notification from the game for the drawing/sound side (probably sounds or messages for the player).
// The queue holds up to ten, PrepareDrawData drains it; the returned count is its new length.
std::uint32_t CGameData::PushUiFeedback(std::uint32_t value) {
    std::uint32_t& count = ui_feedback_count;
    if (count == kUiFeedbackCapacity) {
        return count;
    }
    ui_feedback[count] = value;  // (a count above 10 indexes past the list, as in the original)
    count = count + 1;
    return count;
}

// Moves the camera so that a tile is in the middle of the screen (e.g. when jumping to a message's location).
std::uint32_t CGameData::CenterCameraOnTile(std::uint32_t x, std::uint32_t y) {
    const auto width = static_cast<std::int32_t>(g_screenWidth);
    const auto height = static_cast<std::int32_t>(g_screenHeight);
    const std::uint32_t size = map_size;
    camera_x = static_cast<std::int32_t>((size + x * 2u + 0x18u - y) * 8u - static_cast<std::uint32_t>(width / 2));
    // (x, y unchecked)
    const std::uint32_t height4 = TileAtOffset(this, TileOffset(x, y)).height;
    camera_y = static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(height / 2) - height4 + y * 9u + 0xc8u);
    return ClampCamera();
}

// The same as CGameData::PushUiFeedback, called from the user interface code through the logic thread.
std::uint32_t CLogicThread::PushUiFeedback(std::uint32_t value) {
    CGameData* world = this->world.get();
    return world->PushUiFeedback(value);
}

// Moves the camera to the local player's home position (probably their castle), e.g. at the start of a game.
std::uint32_t CGameData::CenterCameraOnLocalPlayer() {
    // (The local player number is not range-checked.)
    const layout::Player& player = players[U32(local_player)];
    const std::uint32_t result = CenterCameraOnTile(U32(player.start_x), U32(player.start_y));
    redraw = 0;
    return result;
}

S3RE_METHOD(0x0051b6b0, CGameData::CenterCameraOnLocalPlayer);
S3RE_METHOD(0x0051b560, CGameData::CenterCameraOnTile);
S3RE_METHOD(0x0053f560, CLogicThread::PushUiFeedback);

S3RE_METHOD(0x005157b0, CGameData::IsUiSelectionMode);
S3RE_METHOD(0x005157d0, CGameData::IsUiField298);
S3RE_METHOD(0x005157f0, CGameData::IsUiSelectionParam1);
S3RE_METHOD(0x00515810, CGameData::IsUiSelectionParam2);
S3RE_METHOD(0x00515830, CGameData::IsUiSelectionMode4Field298Is2);
S3RE_METHOD(0x00515ad0, CGameData::IsGameOutcome1);
S3RE_METHOD(0x005158f0, CGameData::ScreenCenterTileX);
S3RE_METHOD(0x00515980, CGameData::ScreenCenterTileY);
S3RE_METHOD(0x0051b4d0, CGameData::ClampCamera);
S3RE_METHOD(0x004febe0, CGameData::PushUiFeedback);

S3RE_METHOD(0x00542990, CLogicThread::UpdateGroupMenu);

// Chooses which special command menu the game shows for a group of settlers: 1 for a single mage of the local player;
// for a group of one type 2 ferries, 3 trade ships, 4 war machines, 5 type 0x28, 6 and 7 pioneers (types 0x16, 0x17);
// else 0. Probably after the group changed or was selected.
CGameData* CLogicThread::UpdateGroupMenu(std::uint32_t group) {
    CGameData* world = this->world.get();
    const std::uint32_t count = SettlersInGroup(static_cast<std::int32_t>(group));  // (-1: no group)
    const std::uint16_t* settlers = count != 0 ? GlobalSettlerGroups().lists[group] : nullptr;
    auto owner = [&](std::uint32_t settler) { return static_cast<std::uint32_t>(world->settlers[settler].owner); };
    auto type = [&](std::uint32_t settler) { return static_cast<std::uint32_t>(world->settlers[settler].art); };
    std::uint32_t changed = 1;
    if (count == 1) {
        const std::uint32_t settler = settlers[0];
        if (owner(settler) == U32(world->local_player) && type(settler) == Value(SettlerType::Mage) &&
            U32(world->ui_special_menu) != 1) {
            world->ui_special_menu = 1;
            world->ui_2d29c = 0;
            world->refresh_ui = 1;
            return world;
        }
    }
    if (count != 0) {
        const std::uint32_t firstType = type(settlers[0]);
        bool same = true;
        for (std::uint32_t i = 0; i < count; ++i) {
            if (type(settlers[i]) != firstType) {
                same = false;
            }
        }
        if (same) {
            std::uint32_t menu = 0;
            switch (firstType) {
            case Value(SettlerType::Ferry): menu = 2; break;
            case Value(SettlerType::TradeShip): menu = 3; break;
            case Value(SettlerType::Catapult): menu = 4; break;
            case Value(SettlerType::Pioneer): menu = 5; break;
            case Value(SettlerType::Geologist): menu = 6; break;
            case Value(SettlerType::Thief): menu = 7; break;
            default: break;
            }
            if (menu != 0) {
                world->ui_special_menu = static_cast<std::int32_t>(menu);
                world->refresh_ui = 1;
                return world;
            }
        }
        changed = 1;
    }
    if (world->ui_special_menu != 0) {
        world->ui_special_menu = 0;
        world->refresh_ui = static_cast<std::int32_t>(changed);
    }
    return world;
}

namespace {

static_assert(offsetof(CGameData, ui_feedback_count) ==
              offsetof(CGameData, ui_feedback) + sizeof(CGameData::ui_feedback));

}  // namespace

S3RE_METHOD(0x0053f530, CLogicThread::ClearPendingUiRefresh);

// Turns a pending UI request of the logic thread (+0x84) into a redraw of the menus (probably after an input event was
// handled).
CGameData* CLogicThread::ClearPendingUiRefresh() {
    CLogicThread* thread = this;
    thread->idle_steps = 0;
    if (thread->pending_ui_refresh == 0) {
        return nullptr;
    }
    thread->pending_ui_refresh = 0;
    CGameData* world = thread->world.get();
    world->refresh_ui = 1;
    return world;
}

namespace {

constexpr std::int32_t kPickRadiusSquared = 2000;
constexpr std::int32_t kNoneYet = 0x7fffffff;

}  // namespace

// Whether the tutorial's wait before the next lesson is over (counting it down on each call). StartTutorialWait sets
// it, a click ends it.
std::uint32_t CGameData::TutorialWaitDone() {
    if (tutorial_wait == 0) {
        return 1;
    }
    tutorial_wait = tutorial_wait - 1;
    return 0;
}

// Finds the drawn object nearest to a click on the screen, at most about 45 pixels away (from the hit areas the draw
// thread recorded) and puts its tile into last_search_x / _y; without one both are 0.
std::uint32_t CGameData::PickHitArea(std::int32_t x, std::int32_t y) {
    const std::int32_t count = Published(g_hitAreaReadCount);
    if (count == 0) {
        return 0;
    }
    std::int32_t best = kNoneYet;
    std::uint32_t value1 = 0, value2 = 0;
    if (count > 0) {
        // Every second entry, from entry g_hitAreaReadHalf (not checked).
        const HitArea* area = &g_hitAreas.get()[static_cast<std::uint32_t>(Published(g_hitAreaReadHalf))];
        for (std::int32_t n = count; n != 0; --n, area += 2) {
            const std::uint32_t dx = static_cast<std::uint32_t>(x) - static_cast<std::uint32_t>(area->x);
            const std::uint32_t dy = static_cast<std::uint32_t>(y) - static_cast<std::uint32_t>(area->y);
            const auto distance = static_cast<std::int32_t>(dy * dy + dx * dx);
            if (distance < kPickRadiusSquared && distance < best) {
                value1 = area->value1;
                value2 = area->value2;
                best = distance;
            }
        }
    }
    if (best == kNoneYet) {
        last_search_x = 0;
        last_search_y = 0;
    } else {
        last_search_x = static_cast<std::int32_t>(value1);
        last_search_y = static_cast<std::int32_t>(value2);
    }
    return 0;
}

S3RE_METHOD(0x00515b00, CGameData::TutorialWaitDone);
S3RE_METHOD(0x004ff0a0, CGameData::PickHitArea);

namespace {

constexpr std::int32_t kViewOriginX = 280;  // 0x118
constexpr std::int32_t kViewOriginY = 200;  // 0xc8
constexpr std::int32_t kColumnBias = 796;   // 0x31c
constexpr std::int32_t kRowBias = 1800;     // 0x708
constexpr std::int32_t kGridBias = 100;     // 0x64
constexpr std::int32_t kRowPixels = 18;     // a tile row (two y steps)
constexpr std::int32_t kHalfRowPixels = 9;
constexpr std::int32_t kColumnPixels = 8;

std::int32_t Wrap(std::uint32_t value) { return static_cast<std::int32_t>(value); }
std::int32_t Add(std::int32_t a, std::int32_t b) {
    return Wrap(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

// The sidebar shift per display mode.
std::int32_t DisplayModeShift(std::int32_t mode) {
    switch (mode) {
    case 1: return 32;
    case 2: return 64;
    case 3: return 96;
    default: return 0;
    }
}

// The height of the tile at row offset `rowOffset` (x * 0x300) and y; 0 off the map.
std::uint8_t HeightAt(const CGameData* world, std::int32_t rowOffset, std::int32_t y) {
    const std::int32_t index = rowOffset + y;
    return (&world->tiles[0][0] + index)->height;
}

}  // namespace

// Finds the map tile under a screen position (a click or the mouse cursor) and puts it into last_search_x / _y; nothing
// when it is left of the game view.
// The point becomes a tile of the flat grid, then the tiles down the screen are walked (x + 1, y + 2: 18 pixels per
// step) until a tile's height no longer reaches the point; of that tile and the one before the nearer is taken. Quirk
// kept: the walk tests the row offset x * 0x300, not x, so positions far outside the map can read outside the world.
void CGameData::TileAtScreenPoint(std::int32_t screenX, std::int32_t screenY) {
    if (screenX < g_sidebarWidth) {
        return;
    }
    std::int32_t px = Add(Add(camera_drawn_x, screenX), -kViewOriginX);
    px = Add(px, -DisplayModeShift(g_displayMode));
    std::int32_t py = Add(Add(camera_drawn_y, screenY), -kViewOriginY);
    const auto size = static_cast<std::int32_t>(map_size);

    const std::int32_t column = Add(Add(Add(px, kColumnBias) / kColumnPixels, -size), -kGridBias);
    std::int32_t x;
    std::int32_t y;
    if ((column & 1) == 0) {
        x = column >> 1;
        y = 0;
    } else {
        x = (column >> 1) + 1;
        y = 1;
        py = Add(py, -kHalfRowPixels);
    }
    const std::int32_t row = Add(Add(py, kRowBias) / kRowPixels, -kGridBias);
    x = Add(x, row);
    y = Add(y, Add(row, row));
    const std::int32_t offset =
        Add(py, Wrap(static_cast<std::uint32_t>(row) * static_cast<std::uint32_t>(-kRowPixels)));

    // How far the point is below the start tile's top (its height counted).
    std::int32_t below = offset;
    if (x >= 0 && x < size && y >= 0 && y < size) {
        below = Add(tiles[x][y].height, offset);
    }
    // Walk down until a tile's top is below the point.
    std::int32_t step = -offset;
    std::int32_t rowOffset = Wrap(static_cast<std::uint32_t>(x) * static_cast<std::uint32_t>(layout::kMapRowTiles));
    std::int32_t above = 0;
    while (above == 0) {
        rowOffset = Add(rowOffset, static_cast<std::int32_t>(layout::kMapRowTiles));
        x = Add(x, 1);
        y = Add(y, 2);
        step = Add(step, kRowPixels);
        std::int32_t distance = step;
        if (rowOffset >= 0 && x < size && y >= 0 && y < size) {
            distance = Add(step, -static_cast<std::int32_t>(HeightAt(this, rowOffset, y)));
        }
        if (distance < 0) {
            below = Wrap(0u - static_cast<std::uint32_t>(distance));
        } else {
            above = distance;
        }
    }
    if (static_cast<std::uint32_t>(below) < static_cast<std::uint32_t>(above)) {
        x = Add(x, -1);
        y = Add(y, -2);
    }
    x = Add(x, 1);
    y = Add(y, 2);
    x = x < 0 ? 0 : x;
    x = x < size ? x : size - 1;
    y = y < 0 ? 0 : y;
    y = y < size ? y : size - 1;
    last_search_x = x;
    last_search_y = y;
}

S3RE_METHOD(0x004ff170, CGameData::TileAtScreenPoint);

}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::int32_t kTutorialWaitTicks = 100000;

}  // namespace

// Starts the pause before the tutorial's next lesson.
void CGameData::StartTutorialWait() { tutorial_wait = kTutorialWaitTicks; }

S3RE_METHOD(0x00515af0, CGameData::StartTutorialWait);

}  // namespace s3re::game
