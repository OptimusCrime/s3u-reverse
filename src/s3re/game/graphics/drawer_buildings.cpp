// Queueing a building of a draw cell, for the frame drawer.

#include "game/graphics/drawer_queues.h"
#include "game/graphics/graphics_helpers.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/debug_log.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/enums/buildings.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr int kParamMask = 0x3f;
constexpr int kDetailParam = 0x48;    // hit areas, smoke and sequences only above this
constexpr int kMenuMarker = 0x4000b;  // raw-ok: an animation id (group 4)
constexpr int kRowMenuMarker = 0xf8;
constexpr int kParamMenuMarker = 0xff;
constexpr int kHitAreaKind = 100;
constexpr int kConstructionHalf = 125;  // progress: the frame-1 part is complete here
constexpr int kPartScale = 0x20c;       // fraction per progress step (16.16)
constexpr int kSmallPartScale = 0x106;  // types 1 and 0x22
constexpr int kSmoke = 0xd002b;         // raw-ok: an animation id (group 13)
constexpr int kSmokeFrames = 40;
// raw-ok: not an offset; between the phases of a building's smoke puffs / sequences
constexpr int kPhaseStep = 0xdbd0bb;
constexpr int kAssertLine = 250;

// g_raceAnimations slots.
constexpr int kWorkerColourSlot = 351;  // the worker's colour layer
constexpr int kWorkerSpriteSlot = 352;
constexpr int kExtraWorkerColourSlot = 276;  // the extra workers of types 0xf, 0x10, 0x12
constexpr int kExtraWorkerSpriteSlot = 277;
constexpr int kExtraSpriteSlot = 443;  // the extra sprite of types 0x2a, 0x2c, 0x2e, 0x36
constexpr int kType22Slot = 125;

// The shadow slot of a finished building per type 1..0x38 (the sprite is
// the next slot); 0 for type 0x22 (no shadow).
constexpr std::uint16_t kBuildingSlots[0x39] = {
    0,   0,   2,   4,   6,   8,   10,  54,  56,  58,  60,  62,  64,  66,  135, 71,  73,  97,  75,
    137, 107, 95,  115, 101, 103, 105, 109, 111, 113, 117, 99,  119, 155, 157, 0,   127, 147, 143,
    145, 129, 149, 139, 141, 133, 131, 153, 151, 121, 123, 356, 402, 404, 406, 408, 425, 427, 117,
};
// The construction slot per type 2..0x38 (types 0x36 / 0x37 use the slots of 0x2e / 0x2d there).
constexpr std::uint16_t kConstructionSlots[0x39] = {
    0,   0,   2,   4,   6,   8,   10,  54,  56,  58,  60,  62,  64,  66,  135, 71,  73,  97,  75,
    137, 107, 95,  115, 101, 103, 105, 109, 111, 113, 117, 99,  119, 155, 157, 0,   127, 147, 143,
    145, 129, 149, 139, 141, 133, 131, 153, 151, 121, 123, 356, 402, 404, 406, 408, 151, 153, 117,
};

// The eight hit areas around a building (dx, dy).
constexpr int kHitAreas[8][2] = {{-40, 0}, {-10, 0}, {-30, 0}, {0, 15}, {0, -15}, {30, 0}, {10, 0}, {40, 0}};

struct Pile {
    int dx, dy;
};
// Stock piles of types 0x1f, 0x2f, 0x30: the animation and five pile places.
struct StockLayout {
    int animation;
    Pile piles[5];
};
constexpr StockLayout kStock1f = {0x10058, {{0x10, 0x30}, {0x30, 0x20}, {0x58, 8}, {0x20, 0x28}, {0x44, 0x14}}};
constexpr StockLayout kStock2f = {0x10057, {{0, 0x40}, {0x30, 0x30}, {0x58, 0x18}, {0x18, 0x38}, {0x44, 0x24}}};
constexpr StockLayout kStock30 = {0x10056, {{0, 0x30}, {0x30, 0x20}, {0x50, 0x10}, {0x18, 0x28}, {0x40, 0x18}}};
constexpr int kPileMax = 6;

struct Drawing {
    CDrawer* self;
    const DrawDataView* data;
    const DrawCell* cell;
    int column, row, x, y;
    int param;

    int ScreenY() const { return y - cell->lift; }
    int Row2() const { return 2 * row; }
    int Race() const { return cell->race_or_resources; }
    int RaceAnimation(int slot) const { return g_raceAnimations[slot][Race()]; }

    gfx::GfxDword ShadowAnimation(int id) const { return self->graphics->ShadowAnimationPointer(id); }
    gfx::GfxDword ColourAnimation(int id) const { return self->graphics->ColorIndexedAnimationPointer(id); }
    gfx::GfxDword Animation(int id) const { return self->graphics->AnimationPointer(id); }
    static gfx::GfxDword ImageAt(gfx::GfxDword list, int frame) { return list.ListImage(frame); }
    // Frame 0 when out of range.
    static gfx::GfxDword ImageChecked(gfx::GfxDword list, int frame) { return list.ListImageChecked(frame); }
    static gfx::GfxDword FrameOf(gfx::GfxDword animation, int frame) { return animation.ListImageChecked(frame); }
    gfx::GfxDword Shadow(int slot, int frame) const {
        return Drawing::ImageChecked(ShadowAnimation(RaceAnimation(slot)), frame);
    }
    const std::uint16_t* Palette() const {
        return self->graphics->PalettePointer(g_playerColourIndex[cell->owner] + 0x10000u, param);
    }

    void QueueShadow(int queueRow, gfx::GfxDword image) const { self->QueueShadow(queueRow, x, ScreenY(), image); }
    void QueueSprite(int queueRow, int sx, int sy, gfx::GfxDword image) const {
        self->QueueSprite(queueRow, sx, sy, image, param);
    }
    void QueueSprite(int queueRow, gfx::GfxDword image) const { QueueSprite(queueRow, x, ScreenY(), image); }
    void QueueShadowPart(int queueRow, gfx::GfxDword image, int fraction) const {
        self->QueueShadowPart(queueRow, x, ScreenY(), image, fraction);
    }
    void QueueSpritePart(int queueRow, gfx::GfxDword image, int fraction) const {
        self->QueueSpritePart(queueRow, x, ScreenY(), image, param, fraction);
    }
    // A sprite with a colour layer at (sx, sy).
    void QueueColoured(int queueRow, int sx, int sy, gfx::GfxDword colourImage, const std::uint16_t* palette,
                       gfx::GfxDword sprite) const {
        const int layer = self->QueueColourLayer(queueRow, sx, sy, colourImage, palette);
        self->QueueSpriteWithColour(queueRow, sx, sy, sprite, param, layer);
    }
    // A phase that varies per building position: ((row + origin_row) * 0x1847d
    // + (column + origin_column) * 18 + (clock >> shift)) - offset.
    std::uint32_t PositionPhase(int shift, std::uint32_t offset) const {
        return (row + static_cast<std::uint32_t>(data->origin_row)) * 0x1847du +
               (column + static_cast<std::uint32_t>(data->origin_column)) * 18u + (data->clock >> shift) - offset;
    }
};

// --- 2. a building under construction.
void QueueConstruction(const Drawing& d, int progress) {
    const int type = d.cell->building_type;
    if (type == 1) {
        const int fraction = progress * kSmallPartScale;
        d.QueueShadowPart(d.Row2(), d.Shadow(0, 0), fraction);
        const gfx::GfxDword animation = d.Animation(d.RaceAnimation(1));
        constexpr int kRows[6] = {-8, -4, 4, 8, 4, -4};
        for (int frame = 0; frame < 6; ++frame) {
            d.QueueSpritePart(d.Row2() + kRows[frame], Drawing::FrameOf(animation, frame), fraction);
        }
        return;
    }
    if (type == Value(BuildingType::Marketplace)) {
        const int fraction = progress * kSmallPartScale;
        const gfx::GfxDword animation = d.Animation(d.RaceAnimation(kType22Slot));
        d.QueueSpritePart(d.Row2() - 20, Drawing::FrameOf(animation, 0), fraction);
        d.QueueSpritePart(d.Row2(), Drawing::FrameOf(animation, 1), fraction);
        return;
    }
    if (type < Value(BuildingType::Woodcutter) || type > Value(BuildingType::AmazonSulfurMine)) {
        DebugLog(texts::kBuildingPhaseUndefinedLog, type);
        Win32_ThrowAssertmentFailed(texts::kBuildingPhaseUndefined, texts::kDrawBuildingFile, kAssertLine);
        return;
    }
    const int slot = kConstructionSlots[type];
    if (progress < kConstructionHalf) {
        const int fraction = progress * kPartScale;
        d.QueueShadowPart(d.Row2(), d.Shadow(slot, 1), fraction);
        d.QueueSpritePart(d.Row2(), Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 1), fraction);
        return;
    }
    d.QueueShadow(d.Row2(), d.Shadow(slot, 1));
    d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 1));
    const int fraction = (progress - kConstructionHalf) * kPartScale;
    d.QueueShadowPart(d.Row2(), d.Shadow(slot, 0), fraction);
    d.QueueSpritePart(d.Row2(), Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 0), fraction);
}

// --- 3. finished buildings.

// The worker animation with the owner's colour (flag +0x12): frame
// p(1) % 12 at the type's work offset.
void QueueWorker(const Drawing& d) {
    if (d.cell->workers[0] == 0) {
        return;
    }
    const DrawDataView& data = *d.data;
    const int frame = ((data.clock >> 1) + data.origin_row + data.origin_column + d.column + d.row) % 12;
    const std::uint16_t* const palette = d.Palette();
    const gfx::GfxDword colourImage = Drawing::ImageAt(d.ColourAnimation(d.RaceAnimation(kWorkerColourSlot)), frame);
    const auto& offset = g_buildingWorkOffsets[d.Race() + d.cell->building_type * 4u];
    const int sx = d.x + offset[0];
    const int sy = offset[1] - d.cell->lift + d.y;
    // (the colour layer is queued before the sprite's image is looked up)
    const int layer = d.self->QueueColourLayer(d.Row2(), sx, sy, colourImage, palette);
    const gfx::GfxDword sprite = Drawing::FrameOf(d.Animation(d.RaceAnimation(kWorkerSpriteSlot)), frame);
    d.self->QueueSpriteWithColour(d.Row2(), sx, sy, sprite, d.param, layer);
}

// Extra workers of types 0xf, 0x10, 0x12 (one per flag +0x12 + i), the
// owner's race by Render::Entry204.
void QueueExtraWorkers(const Drawing& d, int first, int count) {
    const int owner = d.cell->owner;
    for (int i = 0; i < count; ++i) {
        if (d.cell->workers[i] == 0) {
            continue;
        }
        const auto& entry = g_buildingWorkerSprites[d.Race()][first + i];
        const int sx = entry[0] + d.x;
        const int sy = entry[1] - d.cell->lift + d.y;
        const std::uint16_t* const palette = d.Palette();
        const int k = d.self->RaceOfPlayer(owner);
        const gfx::GfxDword colour = d.ColourAnimation(g_raceAnimations[kExtraWorkerColourSlot][k]);
        const gfx::GfxDword colourImage = Drawing::ImageAt(colour, entry[2]);
        const int layer = d.self->QueueColourLayer(d.Row2(), sx, sy, colourImage, palette);
        const int k2 = d.self->RaceOfPlayer(owner);
        const gfx::GfxDword sprite =
            Drawing::FrameOf(d.Animation(g_raceAnimations[kExtraWorkerSpriteSlot][k2]), entry[2]);
        d.self->QueueSpriteWithColour(d.Row2(), sx, sy, sprite, d.param, layer);
    }
}

// The smoke of types 0xf, 0x10, 0x12: up to (255 - smoke) * scale / 256
// puffs at the positions of the race.
void QueueSmoke(const Drawing& d, int scale, const int (*positions)[2]) {
    if (static_cast<int>(d.param) <= kDetailParam) {
        return;
    }
    const gfx::GfxDword animation = d.Animation(kSmoke);
    auto puffs = [&] { return ((255 - static_cast<int>(d.cell->health_level)) * scale) / 256; };
    std::uint32_t offset = 0;
    for (int i = 0; i < puffs(); ++i) {
        const int frame = d.PositionPhase(3, offset) % kSmokeFrames;
        const gfx::GfxDword sprite = Drawing::FrameOf(animation, frame);
        d.QueueSprite(d.Row2() + 2, d.x + positions[i][0], positions[i][1] - d.cell->lift + d.y, sprite);
        offset += kPhaseStep;
    }
}

// Types 0xf, 0x10, 0x12: a building whose shadow and sprite go to row
// 2 * row - 1, its workers, the sprite frame 2 at 2 * row + 1, smoke.
void QueueWorkshop(const Drawing& d, int slot, int firstWorker, int workers, int smokeScale, const int (*smoke)[2]) {
    d.QueueShadow(d.Row2() - 1, d.Shadow(slot, 0));
    d.QueueSprite(d.Row2() - 1, Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 0));
    QueueExtraWorkers(d, firstWorker, workers);
    d.QueueSprite(d.Row2() + 1, Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 2));
    QueueSmoke(d, smokeScale, smoke);
}

// Stock piles (+0x13): up to five piles of up to six units.
void QueueStock(const Drawing& d, const StockLayout& layout) {
    int left = d.cell->workers[1];
    if (left == 0) {
        return;
    }
    const gfx::GfxDword animation = d.Animation(layout.animation);
    for (const Pile& pile : layout.piles) {
        const int units = left > kPileMax ? kPileMax : left;
        d.QueueSprite(d.Row2() + 1, d.x + pile.dx, d.ScreenY() + pile.dy, Drawing::FrameOf(animation, units - 1));
        left -= units;
        if (left == 0) {
            return;
        }
    }
}

// Sequence animations (+0x11) of types 0x17 (sprite only) and 0x31
// (with colour layers).
void QueueSequences(const Drawing& d, int sequence, int shift, const int (*positions)[2], bool coloured) {
    if (d.cell->sequences == 0 || static_cast<int>(d.param) <= kDetailParam) {
        return;
    }
    std::uint32_t offset = 0;
    for (int i = 0; i < d.cell->sequences; ++i) {
        const std::uint32_t phase = d.PositionPhase(shift, offset);
        const int frames = d.self->graphics->SequenceFrameCount(sequence);
        gfx::SequenceFrame frame = d.self->graphics->GetSequenceFrame(sequence, phase % frames);
        const gfx::GfxDword body = frame.BodyImage();
        const int sx = positions[i][0] + d.x;
        const int sy = positions[i][1] - d.cell->lift + d.y;
        if (coloured) {
            const gfx::GfxDword colour = frame.ColorIndexedImage();
            const std::uint16_t* const palette = d.Palette();
            d.QueueColoured(d.Row2() + 1, sx, sy, colour, palette, body);
        } else {
            d.QueueSprite(d.Row2() + 1, sx, sy, body);
        }
        offset += kPhaseStep;
    }
}

// The extra sprite (frame +0xe) of types 0x2a, 0x2c, 0x2e, 0x36 at the
// type's position (0x36: 8 right and 0x2f lower).
void QueueExtraSprite(const Drawing& d, int dx, int dy) {
    const gfx::GfxDword sprite =
        Drawing::FrameOf(d.Animation(d.RaceAnimation(kExtraSpriteSlot)), d.cell->pile_amounts[0]);
    const auto& position = g_buildingExtraSpritePositions[d.cell->building_type + d.Race() * 57u];
    d.QueueSprite(d.Row2() + 1, position[0] + dx + d.x, position[1] - d.cell->lift + dy + d.y, sprite);
}

void QueueFinished(const Drawing& d) {
    const int type = d.cell->building_type;
    if (type < Value(BuildingType::Storehouse) || type > Value(BuildingType::AmazonSulfurMine)) {
        return;
    }
    const int slot = kBuildingSlots[type];
    switch (type) {
    case Value(BuildingType::Storehouse): {  // six parts
        d.QueueShadow(d.Row2(), d.Shadow(0, 0));
        const gfx::GfxDword animation = d.Animation(d.RaceAnimation(1));
        constexpr int kRows[6] = {-8, -4, -4, 4, 4, 8};
        constexpr int kFrames[6] = {0, 1, 5, 2, 4, 3};
        for (int i = 0; i < 6; ++i) {
            d.QueueSprite(d.Row2() + kRows[i], Drawing::FrameOf(animation, kFrames[i]));
        }
        return;
    }
    case Value(BuildingType::SmallTower): QueueWorkshop(d, slot, 0, 1, 4, g_smokePositionsSmall[d.Race()]); return;
    case Value(BuildingType::LargeTower): QueueWorkshop(d, slot, 12, 3, 7, g_smokePositionsMedium[d.Race()]); return;
    case Value(BuildingType::Castle): QueueWorkshop(d, slot, 24, 6, 11, g_smokePositionsLarge[d.Race()]); return;
    case Value(BuildingType::Marketplace): {
        const gfx::GfxDword animation = d.Animation(d.RaceAnimation(kType22Slot));
        d.QueueSprite(d.Row2() - 20, Drawing::FrameOf(animation, 0));
        d.QueueSprite(d.Row2(), Drawing::FrameOf(animation, 1));
        return;
    }
    default: break;
    }
    // The shadow and the sprite.
    d.QueueShadow(d.Row2(), d.Shadow(slot, 0));
    if (type != Value(BuildingType::Mill) || (d.cell->building_flags & 2) == 0) {
        d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(d.RaceAnimation(slot + 1)), 0));
    }
    switch (type) {
    // Without extras.
    case Value(BuildingType::LookoutTower):
    case Value(BuildingType::Barracks):
    case Value(BuildingType::SmallResidence):
    case Value(BuildingType::MediumResidence):
    case Value(BuildingType::LargeResidence):
    case Value(BuildingType::Pyramid):
    case Value(BuildingType::LargeTemple):
    case Value(BuildingType::LargePagoda):
    case Value(BuildingType::AmazonLargeTemple): return;
    case Value(BuildingType::PigFarm):
        QueueSequences(d, 0xf0223, 3, g_buildingSequencePositions17[d.Race()], false);
        break;
    case Value(BuildingType::DonkeyFarm):
        QueueSequences(d, 0xf0226, 2, g_buildingSequencePositions31[d.Race()], true);
        break;
    case Value(BuildingType::CatapultWorkshop): QueueStock(d, kStock1f); break;
    case Value(BuildingType::BallistaWorkshop): QueueStock(d, kStock2f); break;
    case Value(BuildingType::CannonWorkshop): QueueStock(d, kStock30); break;
    case Value(BuildingType::Sphinx):
    case Value(BuildingType::SmallTemple):
    case Value(BuildingType::SmallPagoda): QueueExtraSprite(d, 0, 0); return;
    case Value(BuildingType::AmazonSmallTemple): QueueExtraSprite(d, 8, 0x2f); return;
    default: break;
    }
    QueueWorker(d);
}

}  // namespace

S3RE_METHOD(0x004a9960, CDrawer::QueueBuilding);

// Queues a building of a visible map cell (finished or under construction, with its workers, smoke and stock) and its
// hit areas for drawing in the frame.
void CDrawer::QueueBuilding(const DrawDataView* data, int column, int row, int x, int y) {
    const DrawCell* const cell = &data->cells[0][0] + (column * kDrawCellRows + row);
    const Drawing d{this, data, cell, column, row, x, y, (cell->direction & kParamMask) * 4};
    if (cell->pile_or_building == g_selectedBuilding) {
        QueueSprite(kRowMenuMarker, x, d.ScreenY(), Drawing::FrameOf(d.Animation(kMenuMarker), 0), kParamMenuMarker);
    }
    if (static_cast<int>(d.param) > kDetailParam) {
        for (const auto& area : kHitAreas) {
            AddHitArea(kHitAreaKind, x + area[0], d.ScreenY() + area[1], cell->pile_or_building, 0);
        }
    }
    const int progress = cell->building_progress;
    if (progress >= 2) {
        QueueConstruction(d, progress);
    }
    if (progress == 0) {
        QueueFinished(d);
    }
}

}  // namespace s3re::game
