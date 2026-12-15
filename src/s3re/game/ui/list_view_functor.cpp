// CListViewFunctor<Dialog>::Invoke (0x00499120; Dirk\netdialogs.cpp,
// wip/netdialogs-r16): slot 0 of CListViewFunctor<CGameLaunchDialog>
// (vtable 0x6581b8) and <CGameSetupDialog> (0x6580f0), the callback of a
// list view's cell. thiscall (a, b, c) ret 0xc. The functor holds the
// dialog (+4) and a pointer to one of its members: the function (+8), the
// `this` adjustment (+0xc) and the offset of the virtual base's entry in
// the dialog's vbtable (+0x10; the vbptr at dialog + 4). The member is
// called on dialog + 4 + vbtable[entry] + adjustment with (a, b, c); EAX
// = its.

#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)
struct ListViewFunctor {
    std::uint32_t vtable;
    std::uint32_t dialog;       // 0x04
    std::uint32_t member;       // 0x08 the member function
    std::int32_t adjustment;    // 0x0c added to `this`
    std::uint32_t vbaseEntry;   // 0x10 byte offset into the dialog's vbtable
};
#pragma pack(pop)
static_assert(sizeof(ListViewFunctor) == 0x14);

namespace {

using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);


constexpr std::uint32_t kVbPtrOffset = 4;  // the dialog's vbptr

}  // namespace

// Purpose: Calls the dialog member a list view cell was bound to (the game
// setup and game launch dialogs' player lists).
std::uint32_t __fastcall CListViewFunctor_Invoke(ListViewFunctor* self, void*, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c) {
    const std::uint32_t vbptr = self->dialog + kVbPtrOffset;
    const std::uint32_t vbtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vbptr));
    const std::int32_t displacement =
        *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtable + self->vbaseEntry));
    const std::uint32_t target = vbptr + static_cast<std::uint32_t>(displacement + self->adjustment);
    return reinterpret_cast<Member3>(self->member)(target, nullptr, a, b, c);
}

using InvokeFn = std::uint32_t(__fastcall*)(ListViewFunctor* self, void* edx, std::uint32_t a, std::uint32_t b,
                                            std::uint32_t c);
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
        return fn(reinterpret_cast<ListViewFunctor*>(base + kThis), nullptr, a, b, r.Next32());
    };
    kit::Compare(
        ctx, "CListViewFunctor::Invoke", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return run(Original_CListViewFunctor_Invoke, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return run(ours, base, r); });
}

// Wrong: the adjustment applied before the vbptr (vbtable read from the
// adjusted address).
std::uint32_t __fastcall WrongInvoke(ListViewFunctor* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t vbtable =
        *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(self->dialog + kVbPtrOffset));
    const std::int32_t displacement =
        *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtable + self->vbaseEntry));
    const std::uint32_t target = self->dialog + static_cast<std::uint32_t>(displacement + self->adjustment);
    return reinterpret_cast<Member3>(self->member)(target, nullptr, a, b, c);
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
