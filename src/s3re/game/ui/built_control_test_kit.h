#pragma once

// For the tests of the controls' destructors: a control built for real by
// its (hooked) constructor in member_test_kit.h's buffer, so that the
// destructors of its bases and members, which the compiler calls, find
// whole objects. Its strings and tooltips are then made up. The game's
// operator new gives blocks of a fixed arena, the same for both runs, and
// operator delete is recorded.

#include "game/ui/controls_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

#if S3RE_WITH_TESTS
namespace s3re::game::ui::kit {

inline constexpr std::size_t kStringBuffers = 0x0200;  // 0x40 bytes each
inline constexpr std::size_t kTooltips = 0x0600;       // 0x10 bytes each
inline constexpr std::size_t kBuiltRect = 0x0100;

struct BlockArena {
    alignas(8) std::uint8_t bytes[0x10000];
    std::uint32_t used;
};
inline BlockArena g_blocks;

inline std::uint32_t __cdecl ArenaNew(std::uint32_t size) {
    const std::uint32_t at = g_blocks.used;
    g_blocks.used += (size + 7) & ~7u;
    if (g_blocks.used > sizeof(g_blocks.bytes)) {
        return 0;
    }
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_blocks.bytes + at));
}
inline std::uint32_t __cdecl RecordedDelete(std::uint32_t block) {
    return Record(msvc6::kOperatorDelete, 0, &block, 1, false);
}

// While a comparison of destructors runs.
class BuiltControls {
public:
    BuiltControls() = default;

private:
    FakeClock clock_;
    test::ScopedJump new_{msvc6::kOperatorNew, reinterpret_cast<const void*>(&ArenaNew)};
    test::ScopedJump delete_{msvc6::kOperatorDelete, reinterpret_cast<const void*>(&RecordedDelete)};
};

// Before a control is built: the arena empty, a rectangle to build it in.
inline const PixelRect* StartBuilding(test::Rng& r, std::uint8_t* buffer) {
    std::memset(&g_blocks, 0, sizeof(g_blocks));
    const PixelRect place{r.Range(0, 300), r.Range(0, 200), r.Range(300, 700), r.Range(200, 500)};
    std::memcpy(buffer + kBuiltRect, &place, sizeof(place));
    return reinterpret_cast<const PixelRect*>(buffer + kBuiltRect);
}

// The bases of a control, as its own constructor builds them (for a control
// whose constructor needs a drawing surface).
template <typename Control>
void BuildBases(Control* control, const PixelRect* place, std::uint32_t vbtable, std::uint32_t groupVbtable) {
    StoreVbptr(control, vbtable);
    StoreVbptr(static_cast<CScreenGroup*>(control), groupVbtable);
    CompleteElement(*control).Construct();
    control->CGroupControl::Construct(*place, 0);
}

// A string member: none, its own buffer, a shared or a frozen one (number
// `slot` in the test's buffer).
inline void MakeString(test::Rng& r, std::uint8_t* buffer, msvc6::String& text, std::size_t slot) {
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
    const std::uint32_t kind = r.Below(4);
    if (kind == 0) {
        return;
    }
    std::uint8_t* const block = buffer + kStringBuffers + 0x40 * slot;
    const std::uint32_t length = r.Below(0x30);
    block[0] = static_cast<std::uint8_t>(kind == 1 ? 0 : kind == 2 ? 1 + r.Below(0xfd) : 0xff);
    for (std::uint32_t k = 0; k < length; ++k) {
        block[1 + k] = static_cast<std::uint8_t>(1 + r.Below(255));
    }
    block[1 + length] = 0;
    text.ptr = reinterpret_cast<char*>(block + 1);
    text.len = length;
    text.res = length + r.Below(8);
}

// An edit field's wide text: none, its own buffer, a shared or a frozen one.
inline void MakeWideString(test::Rng& r, std::uint8_t* buffer, msvc6::WString& text, std::size_t slot) {
    static constexpr std::uint8_t kCounts[] = {0, 0xff, 1, 2, 0xfe};
    std::uint8_t* const block = buffer + kStringBuffers + 0x40 * slot;
    text.ptr = nullptr;
    if (r.Chance(4, 5)) {
        text.ptr = reinterpret_cast<decltype(text.ptr)>(block + 2);
        text.ReferenceCount() = kCounts[r.Below(5)];
    }
}

// A control's tooltip (deleted through its slot 0) and tooltip text.
inline void MakeTooltip(test::Rng& r, std::uint8_t* buffer, CControl& control, std::size_t slot) {
    MakeString(r, buffer, control.tooltip_text, slot);
    if (r.Chance(1, 2)) {
        FakeObject(buffer, kTooltips + 0x10 * slot);
        control.tooltip = reinterpret_cast<CStaticText*>(buffer + kTooltips + 0x10 * slot);
    }
}

// A scroll bar as a member, with its tooltips (the slots from `slot` on).
inline void MakeScrollBar(test::Rng& r, std::uint8_t* buffer, CVScrollBar& bar, const PixelRect* place, std::size_t slot) {
    bar.Construct(place, 0, 1);
    MakeTooltip(r, buffer, bar, slot);
    for (std::size_t k = 0; k < std::size(bar.buttons); ++k) {
        MakeTooltip(r, buffer, bar.buttons[k].button, slot + 1 + k);
    }
}

}  // namespace s3re::game::ui::kit
#endif  // S3RE_WITH_TESTS
