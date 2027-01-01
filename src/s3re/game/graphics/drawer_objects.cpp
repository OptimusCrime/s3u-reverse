#include "game/graphics/graphics_helpers.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/global_access.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/tables.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoOwner = 0xff;
constexpr std::uint32_t kFrameMask = 0x7f;
constexpr std::uint32_t kAnimationsPerType = 8;  // 4 shadows, then 4 sprites (by Entry204's value)
constexpr std::uint32_t kSpriteAnimations = 4;

std::uint32_t AnimationId(std::uint32_t index) { return (&g_cellObjectAnimations[0])[index]; }

}  // namespace

S3RE_METHOD(0x004d5a50, CDrawer::QueueCellObject);

// Queues the shadow and the sprite of an animated object of a map cell (from the draw data) for drawing in the frame.
void CDrawer::QueueCellObject(const DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x,
                              std::uint32_t y) {
    // The draw data's cell.
    const DrawCell& cell = (&data->cells[0][0])[column * kDrawCellRows + row];
    const std::uint32_t frames = cell.pile_or_building & kFrameMask;
    if (frames == 0) {
        return;
    }
    std::uint32_t owner = cell.owner;
    if (owner == kNoOwner) {
        owner = 0;
    }
    const std::uint32_t typeBase = ((cell.pile_or_building >> 7) & 0xff) * kAnimationsPerType;
    const std::uint32_t param = static_cast<std::uint32_t>(cell.direction & 0x3f) * 4;
    const std::int32_t frame = static_cast<std::int32_t>(frames) - 1;
    const std::uint32_t screenY = y - cell.lift;

    // The shadow.
    const std::uint32_t k = Render_Entry204(this, owner);
    const gfx::GfxDword shadows = gfx::ShadowAnimation(graphics.get(), AnimationId(typeBase + k));
    const gfx::GfxDword shadow = gfx::ListImageChecked(shadows, static_cast<std::uint32_t>(frame));
    QueueShadow(2 * row, x, screenY, shadow);

    // The sprite.
    const std::uint32_t k2 = Render_Entry204(this, owner);
    const gfx::GfxDword sprites = gfx::Animation(graphics.get(), AnimationId(typeBase + kSpriteAnimations + k2));
    QueueSprite(2 * row - 1, x, screenY, gfx::FrameOf(sprites, frame), param);
}

}  // namespace s3re::game
