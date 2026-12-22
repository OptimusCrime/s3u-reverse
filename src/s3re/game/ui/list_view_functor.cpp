// CListViewFunctor<Dialog>::Invoke (0x00499120; Dirk\netdialogs.cpp,
// wip/netdialogs-r16): slot 0 of CListViewFunctor<CGameLaunchDialog>
// (vtable 0x6581b8) and <CGameSetupDialog> (0x6580f0), the callback of a
// list view's cell. thiscall (list view, line, column) ret 0xc (ui/functors.h). The functor holds the
// dialog (+4) and a pointer to one of its members: the function (+8), the
// `this` adjustment (+0xc) and the offset of the virtual base's entry in
// the dialog's vbtable (+0x10; the vbptr at dialog + 4). The member is
// called on dialog + 4 + vbtable[entry] + adjustment with (a, b, c); EAX
// = its.

#include "game/raw.h"
#include "game/ui/functors.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// The two instances share this code; one stands for both.
using ListViewFunctor = ui::CListViewFunctor<CGameSetupDialog>;

// Purpose: Calls the dialog member a list view cell was bound to (the game
// setup and game launch dialogs' player lists).
std::uint32_t __fastcall CListViewFunctor_Invoke(ui::CListViewFunctor<CGameSetupDialog>* self, void*,
                                                 ui::CScreenElement* sender, std::int32_t line, std::int32_t column) {
    return self->CListViewFunctor::Invoke(sender, line, column);
}

using InvokeFn = decltype(&CListViewFunctor_Invoke);
S3RE_HOOK(0x00499120, CListViewFunctor_Invoke, InvokeFn, Original_CListViewFunctor_Invoke, CListViewFunctor_Invoke);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the functor at kThis, its dialog at
// kDialog with a vbtable of random entries in the buffer, the member a
// recording stub, the entry offset and adjustment random (small).
// Compared: EAX, the call (its `this` and arguments), the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kDialog = 0x2000;
constexpr std::size_t kVbTable = 0x2800;
constexpr std::uint32_t kMemberId = 0xa1990120u;

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 4, kDialog);
    kit::Put(b, kThis + 8,
             static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                 kit::ThisStubFor<kMemberId>(std::make_index_sequence<3>{}))));
    kit::Put(b, kThis + 0xc, static_cast<std::uint32_t>(r.Range(-0x40, 0x40)));
    kit::Put(b, kThis + 0x10, 4 * r.Below(4));
    kit::Link(b, kDialog + 4, kVbTable);
    for (std::size_t k = 0; k < 4; ++k) {
        kit::Put(b, kVbTable + 4 * k, static_cast<std::uint32_t>(r.Range(-0x100, 0x100)));
    }
}

void Compare(test::Context& ctx, InvokeFn ours, int cases) {
    const auto run = [](InvokeFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t a = r.Next32();
        const std::uint32_t b = r.Next32();
        return fn(reinterpret_cast<ListViewFunctor*>(base + kThis), nullptr, reinterpret_cast<ui::CScreenElement*>(a),
                  static_cast<std::int32_t>(b), static_cast<std::int32_t>(r.Next32()));
    };
    kit::Compare(
        ctx, "CListViewFunctor::Invoke", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return run(Original_CListViewFunctor_Invoke, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return run(ours, base, r); });
}

// Wrong: the adjustment applied before the vbptr (vbtable read from the
// adjusted address).
std::uint32_t __fastcall WrongInvoke(ListViewFunctor* self, void*, ui::CScreenElement* sender, std::int32_t line,
                                     std::int32_t column) {
    using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, ui::CScreenElement* sender,
                                               std::int32_t line, std::int32_t column);
    const auto functor = reinterpret_cast<std::uintptr_t>(self);
    const auto word = [functor](std::size_t offset) { return RawAtAddress<std::int32_t>(functor + offset); };
    const auto dialog = static_cast<std::uintptr_t>(word(4));
    const auto vbtable = RawAtAddress<std::uintptr_t>(dialog + 4);
    const auto displacement = RawAtAddress<std::int32_t>(vbtable + static_cast<std::uint32_t>(word(0x10)));
    const std::uintptr_t target = dialog + static_cast<std::uint32_t>(displacement + word(0xc));
    return reinterpret_cast<Member3>(static_cast<std::uintptr_t>(word(8)))(target, nullptr, sender, line, column);
}

}  // namespace

S3RE_TEST(ListViewFunctor_MatchOriginal) {
    Compare(ctx, &CListViewFunctor_Invoke, 300);
}

S3RE_TEST(ListViewFunctor_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongInvoke, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
