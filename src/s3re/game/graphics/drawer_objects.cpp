// Queueing the animated objects of the draw data's cells (the unnamed object
// file 0x4d3050..0x4d65e0 between Volker\DrawBuilding.cpp and
// GameDataSave.cpp; called twice by the frame drawer 0x4b26c0).
//
// CDrawer::QueueCellObject (0x004d5a50; was Logic_sub_4d5a50): (DrawData*
//   data, column, row, x, y) thiscall, ret 0x14. The cell is the 48-byte
//   record [column][row] of the 130 x 130 grid at DrawData +0x500
//   (DrawCell, draw_data_layout.h). Four GfxDword locals are constructed with 0
//   (0x5fc540). Nothing more if the frame count (the low 7 bits of the word
//   +0xa) is 0. Otherwise, with owner = byte +0x4 (0xff -> 0), type = bits
//   7..14 of the word (masked to a byte) and k = Render::Entry204(owner)
//   0x4c7ab0 (probably the owner's race):
//   - the shadow: CGraphicsData::ShadowAnimationPointer(id) 0x5fabb0 with
//     id = g_cellObjectAnimations[type * 8 + k] into the `data` argument's
//     stack slot, then its frame (count - 1) as GfxDword::ListImageChecked
//     0x5fcce0 (the animation pointer in a local as `this`, the result
//     again into the `data` slot), queued by CDrawer::QueueShadow 0x4d7c90
//     (row 2 * row, x, y - byte +0x0, image);
//   - the sprite: Render::Entry204(owner) again (the owner in the `row`
//     slot, 0 for 0xff), CGraphicsData::AnimationPointer(id) 0x5faaf0 with
//     id = g_cellObjectAnimations[type * 8 + 4 + k] into that slot, the
//     frame's image inlined: frame (count - 1) if below the animation's
//     byte +7, else frame 0, the dword +8 + 4 * frame added to the
//     animation's address; queued by CDrawer::QueueSprite 0x4d7e10 (row
//     2 * row - 1, x, y - byte +0x0, image, 4 * (byte +0x5 & 0x3f)).
//   The table index is 32-bit arithmetic, as the original's.
//   The second call site passes only 4 arguments; the fifth (y) is then
//   whatever its caller's stack holds there (ours reads the same slot).

#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/global_access.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/tables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Render_Entry204(CDrawer* self, void*, std::uint32_t i);  // graphics/graphics_helpers.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_ShadowAnimationPointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);  // graphics/gfx_images.cpp
s3re::game::gfx::GfxDword* __fastcall GfxDword_ListImageChecked(s3re::game::gfx::GfxDword* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t index);  // graphics/gfx_images.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_AnimationPointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);  // framework/framework_small.cpp

namespace {

constexpr std::uint32_t kNoOwner = 0xff;
constexpr std::uint32_t kFrameMask = 0x7f;
constexpr std::uint32_t kAnimationsPerType = 8;  // 4 shadows, then 4 sprites (by Entry204's value)
constexpr std::uint32_t kSpriteAnimations = 4;

constexpr std::uintptr_t kEntry204 = 0x004c7ab0;
constexpr std::uintptr_t kShadowAnimationPointer = 0x005fabb0;
constexpr std::uintptr_t kListImageChecked = 0x005fcce0;
constexpr std::uintptr_t kAnimationPointer = 0x005faaf0;
constexpr std::uintptr_t kQueueShadow = 0x004d7c90;
constexpr std::uintptr_t kQueueSprite = 0x004d7e10;

std::uint32_t AnimationId(std::uint32_t index) {
    return (&g_cellObjectAnimations[0])[index];  // 32-bit index, as the original
}

}  // namespace

void __fastcall CDrawer_QueueCellObject(CDrawer* self, void* edx, const DrawDataView* data, std::uint32_t column,
                                        std::uint32_t row, std::uint32_t x, std::uint32_t y);
using QueueCellObjectFn = decltype(&CDrawer_QueueCellObject);
S3RE_HOOK(0x004d5a50, CDrawer_QueueCellObject, QueueCellObjectFn, Original_CDrawer_QueueCellObject,
          CDrawer_QueueCellObject);

// Purpose: Queues the shadow and the sprite of an animated object of a map
// cell (from the draw data) for drawing in the frame.
void __fastcall CDrawer_QueueCellObject(CDrawer* self, void*, const DrawDataView* data, std::uint32_t column,
                                        std::uint32_t row, std::uint32_t x, std::uint32_t y) {
    // The draw data's cell (32-bit index, as the original).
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
    const std::uint32_t k = S3RE_CALL(kEntry204, Render_Entry204)(self, nullptr, owner);
    const gfx::GfxDword shadows = gfx::ShadowAnimation(self->graphics, AnimationId(typeBase + k));
    const gfx::GfxDword shadow = gfx::ListImageChecked(shadows, static_cast<std::uint32_t>(frame));
    self->QueueShadow(2 * row, x, screenY, shadow);

    // The sprite (the frame's image inlined).
    const std::uint32_t k2 = S3RE_CALL(kEntry204, Render_Entry204)(self, nullptr, owner);
    const gfx::GfxDword sprites =
        gfx::Animation(self->graphics, AnimationId(typeBase + kSpriteAnimations + k2));
    self->QueueSprite(2 * row - 1, x, screenY, gfx::FrameOf(sprites, frame), param);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random cells and arguments; the callees replaced by recording stubs
// (values passed, with pointer arguments to the stack recorded by what they
// point to); the getters write values derived from their arguments, the
// animation pointer one into a random sequence record.
// ---------------------------------------------------------------------------

namespace {

struct Log {
    std::vector<std::uint32_t> values;
    std::uint8_t* sequence = nullptr;  // where AnimationPointer's results point
};
Log* g_log = nullptr;

std::uint32_t Mix(std::uint32_t v) {
    v ^= v >> 13;
    v *= 0x9e3779b1u;
    return v ^ (v >> 16);
}

void RunQueueCellObject(QueueCellObjectFn fn, test::Rng& rng, CDrawer* drawer, const DrawDataView* data, Log& log) {
    test::CalleeStubs stubs;
    stubs.SetWorld(reinterpret_cast<CGameData*>(drawer));
    stubs.Install<1, kEntry204>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        log.values.insert(log.values.end(), {1, self, a[0]});
        return Mix(a[0]) & 3;
    });
    stubs.Install<2, kShadowAnimationPointer>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        auto* out = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[0]));
        log.values.insert(log.values.end(), {2, self, a[1]});
        *out = Mix(a[1] + 1);
        return a[0];
    });
    stubs.Install<2, kListImageChecked>([&](CGameData* world, std::uint32_t self, const std::uint32_t* a) {
        // `this` is a GfxDword local on the stack: its value is recorded.
        const std::uint32_t value =
            *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<std::uintptr_t>(world) + self);
        auto* out = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[0]));
        log.values.insert(log.values.end(), {3, value, a[1]});
        *out = Mix(a[1] + 7);
        return a[0];
    });
    stubs.Install<2, kAnimationPointer>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        auto* out = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[0]));
        log.values.insert(log.values.end(), {4, self, a[1]});
        *out = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(log.sequence));
        return a[0];
    });
    stubs.Install<4, kQueueShadow>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        log.values.insert(log.values.end(), {5, self, a[0], a[1], a[2], a[3]});
        return a[0];
    });
    stubs.Install<5, kQueueSprite>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        log.values.insert(log.values.end(), {6, self, a[0], a[1], a[2], a[3] - static_cast<std::uint32_t>(
                                                                              reinterpret_cast<std::uintptr_t>(log.sequence)),
                                            a[4]});
        return a[0];
    });
    const std::uint32_t column = rng.Below(kDrawCellRows);
    const std::uint32_t row = rng.Below(kDrawCellRows);
    const std::uint32_t x = rng.Next32();
    const std::uint32_t y = rng.Chance(1, 2) ? rng.Below(600) : rng.Next32();
    fn(drawer, nullptr, data, column, row, x, y);
}

void CompareQueueCellObject(test::Context& ctx, QueueCellObjectFn candidate, int cases) {
    constexpr std::size_t kDataSize = offsetof(DrawDataView, cells) + sizeof(DrawDataView::cells);
    std::vector<std::uint8_t> data(kDataSize);
    std::vector<std::uint8_t> drawerBytes(sizeof(CDrawer));
    std::uint8_t sequence[8 + 4 * 128];
    ctx.rng().Fill(data.data(), data.size());  // random cells; the drawer's bytes are only passed on
    ctx.rng().Fill(drawerBytes.data(), drawerBytes.size());
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(sequence, sizeof(sequence));
        sequence[7] = static_cast<std::uint8_t>(ctx.rng().Below(130));
        const std::uint64_t seed = ctx.rng().Next64();
        Log a, b;
        a.sequence = b.sequence = sequence;
        test::Rng ra(seed), rb(seed);
        auto* drawer = reinterpret_cast<CDrawer*>(drawerBytes.data());
        RunQueueCellObject(Original_CDrawer_QueueCellObject, ra, drawer, test::AnyPointer(data.data()), a);
        RunQueueCellObject(candidate, rb, drawer, test::AnyPointer(data.data()), b);
        if (!S3RE_EXPECT(a.values == b.values)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

// Wrong: one pixel lower.
void __fastcall WrongQueueCellObject(CDrawer* self, void* edx, const DrawDataView* data, std::uint32_t column,
                                     std::uint32_t row, std::uint32_t x, std::uint32_t y) {
    CDrawer_QueueCellObject(self, edx, data, column, row, x, y + 1);
}

}  // namespace

S3RE_TEST(CDrawer_QueueCellObject_MatchesOriginal) {
    CompareQueueCellObject(ctx, &CDrawer_QueueCellObject, 3000);
}

S3RE_TEST(CDrawer_QueueCellObject_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareQueueCellObject(probe, &WrongQueueCellObject, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
