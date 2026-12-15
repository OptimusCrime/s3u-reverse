// The index fix of a Watcom WCValOrderedVector with 8-byte plain elements
// (wip/net-r16; Dirk\Net.cpp's code range; used by Net_sub_471a60 on the
// net thread's sync list and by DirectX::CDirectPlay::GetPlayers on the
// player list at CDirectPlay +0x10). Layout in vector_base.h. thiscall.
//
// Record8Vector_FixIndex (0x004729a0; was Net_sub_4729a0): (index) ret 4:
//   an index in 0..length-1 is returned as it is; a non-empty vector clamps
//   it (below 0: 0, else length - 1). An empty one without capacity first
//   gets room for one element (the inlined resize(1): operator new(8), the
//   kept elements, min(filled, 1), copied as two dwords, the old block
//   freed, filled = kept, capacity 1; on failure 0 is returned at once);
//   then vtable slot 1 (0) (the "length changed" call), length = 1, and 0
//   is returned. The resize's clamp of a length above 1 is dead (the length
//   was 0). The library's empty error hook 0x59f200 calls are left out (as
//   in the other vectors, lobby_record_vectors.cpp).

#include "watcom/vector_base.h"

#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

constexpr std::uint32_t kRecordBytes = 8;
constexpr std::uint32_t kSlotLengthChanged = 1;

std::uint32_t& DwordAt(std::uint32_t address) {
    return *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

// resize(1) of an empty vector, inlined: false when operator new fails.
bool MakeRoomForOne(VectorBase* self) {
    const std::int32_t keep = self->filled < 1 ? self->filled : 1;
    const auto block = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(kRecordBytes)));
    if (block == 0) {
        return false;
    }
    for (std::int32_t i = 0; i < keep; ++i) {
        const std::uint32_t to = block + static_cast<std::uint32_t>(i) * kRecordBytes;
        if (to != 0) {
            const std::uint32_t from = self->data + static_cast<std::uint32_t>(i) * kRecordBytes;
            DwordAt(to) = DwordAt(from);
            DwordAt(to + 4) = DwordAt(from + 4);
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
    self->filled = keep;
    self->data = block;
    self->capacity = 1;
    return true;
}

void LengthChanged(VectorBase* self) {
    using Fn = std::uint32_t(__fastcall*)(VectorBase*, void*, std::uint32_t);
    const auto* vtable = reinterpret_cast<const Fn*>(static_cast<std::uintptr_t>(self->vtable));
    vtable[kSlotLengthChanged](self, nullptr, 0);
}

}  // namespace

std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
using Record8FixIndexFn = decltype(&Record8Vector_FixIndex);

S3RE_HOOK(0x004729a0, Record8Vector_FixIndex, Record8FixIndexFn, Original_Record8Vector_FixIndex,
          Record8Vector_FixIndex);

// Purpose: Clamps an index into a vector of 8-byte records (the DirectPlay
// player list, the net thread's sync list), making room for one record
// when the vector is empty.
std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    const auto signedIndex = static_cast<std::int32_t>(index);
    const std::uint32_t length = self->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (signedIndex >= 0 && signedIndex <= last) {
        return index;
    }
    if (length != 0) {
        return signedIndex < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    if (self->capacity == 0 && !MakeRoomForOne(self)) {
        return 0;
    }
    LengthChanged(self);
    self->length = 1;
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;

constexpr std::size_t kVector = 0x100;
constexpr std::size_t kBlock = 0x400;

int Compare(test::Context& ctx, Record8FixIndexFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x04, 1);
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Put32(kVector, test::scene::ThisVtableAddress());
        const std::uint32_t capacity = rng.Chance(1, 2) ? 0 : rng.Below(4);
        Put32(kVector + 8, capacity == 0 && rng.Chance(1, 2) ? 0 : SceneAt(kBlock));
        Put32(kVector + 0xc, capacity);
        Put32(kVector + 0x10, static_cast<std::uint32_t>(rng.Range(-1, 3)));
        const std::uint32_t length = rng.Chance(1, 2) ? 0 : (rng.Chance(1, 4) ? rng.Next32() : rng.Below(6));
        Put32(kVector + 0x14, length);
        std::memcpy(initial.data(), state.scene, initial.size());
        const std::uint32_t index = rng.Chance(1, 4) ? rng.Next32() : static_cast<std::uint32_t>(rng.Range(-3, 7));
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 5)) {
            options.failAllocation = 0;
        }
        const auto run = [&](Record8FixIndexFn fn) {
            return test::scene::Run(initial.data(), options, [&] {
                return fn(reinterpret_cast<VectorBase*>(SceneAt(kVector)), nullptr, index);
            });
        };
        const test::scene::Result a = run(Original_Record8Vector_FixIndex);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "Record8FixIndex", i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the new block keeps no element.
std::uint32_t __fastcall WrongFixIndex(VectorBase* self, void* edx, std::uint32_t index) {
    if (self->length == 0 && self->capacity == 0 && self->filled > 0) {
        self->filled = 0;
    }
    return Record8Vector_FixIndex(self, edx, index);
}

}  // namespace

S3RE_TEST(Record8Vector_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &Record8Vector_FixIndex, 4000), 0);
}

S3RE_TEST(Record8Vector_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongFixIndex, 4000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
