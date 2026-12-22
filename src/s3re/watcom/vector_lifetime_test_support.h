#pragma once

// The comparisons of the vectors' constructors and destructors
// (watcom/vectors_*.cpp), original against ours, on random objects:
// - constructors: capacity 0..64 (sometimes 2^30 + 0..3, so the product
//   wraps); the objects' bytes (data only as null or not) and EAX;
// - destructors: a block from the game's operator new (or none), filled
//   -2..6; the objects' bytes and, without a block, EAX (with one it is the
//   heap's), and how the elements were destroyed: ~DirkPlayer, ~CTeam,
//   ~CColumn and ~CLine are recording stubs (their calls compared as offsets
//   into the block), elements with a vtable point at a fake one whose slot 0
//   records (offset, flags).

#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

#if S3RE_WITH_TESTS
namespace s3re::watcom {
namespace {  // (each file its own copy, as the tests had)

using DestructorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx);
using ConstructorFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity,
                                               std::uint32_t grow);
using BareConstructorFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity);
using ElementVectorDestructorFn = DestructorFn;

constexpr std::uint32_t kBlockBytes = 6 * 0xcc;  // the largest elements here (Dirk::CPlayer), 6 of them

struct DestructorPair {
    DestructorFn original;
    DestructorFn ours;
    std::uint32_t address;
};
struct ConstructorPair {
    ConstructorFn original;
    ConstructorFn ours;
    std::uint32_t address;
};
struct BareConstructorPair {
    BareConstructorFn original;
    BareConstructorFn ours;
    std::uint32_t address;
};

[[maybe_unused]] std::uint32_t RandomCapacity(test::Rng& rng) {
    if (rng.Chance(1, 4)) {
        return 0;
    }
    if (rng.Chance(1, 10)) {
        // The product wraps to a small block for every element size here
        // (the emulator spec tries any value; a huge block may succeed for
        // one side and fail for the other in the real heap).
        return 0x40000000u + rng.Below(4);
    }
    return rng.Below(65);
}

// Compares two constructed objects (the data pointers only as null or
// not) and frees their blocks.
[[maybe_unused]] bool SameConstructed(test::Context& ctx, VectorBase& a, VectorBase& b) {
    const bool nullA = a.data == 0, nullB = b.data == 0;
    msvc6::GameOperatorDelete(a.data);
    msvc6::GameOperatorDelete(b.data);
    a.data = b.data = 0;
    return S3RE_EXPECT_EQ(nullA, nullB) && S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
}

[[maybe_unused]] bool CompareConstructors(test::Context& ctx, const ConstructorPair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase a, b;
        ctx.rng().Fill(&a, sizeof(a));
        std::memcpy(&b, &a, sizeof(a));
        const std::uint32_t capacity = RandomCapacity(ctx.rng());
        const std::uint32_t grow = ctx.rng().Next32();
        VectorBase* ra = pair.original(&a, nullptr, capacity, grow);
        VectorBase* rb = pair.ours(&b, nullptr, capacity, grow);
        if (!S3RE_EXPECT(ra == &a && rb == &b) || !SameConstructed(ctx, a, b)) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: capacity %u", pair.address, i, capacity);
            return false;
        }
    }
    return true;
}

[[maybe_unused]] bool CompareBareConstructors(test::Context& ctx, const BareConstructorPair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase a, b;
        ctx.rng().Fill(&a, sizeof(a));
        std::memcpy(&b, &a, sizeof(a));
        const std::uint32_t capacity = RandomCapacity(ctx.rng());
        VectorBase* ra = pair.original(&a, nullptr, capacity);
        VectorBase* rb = pair.ours(&b, nullptr, capacity);
        if (!S3RE_EXPECT(ra == &a && rb == &b) || !SameConstructed(ctx, a, b)) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: capacity %u", pair.address, i, capacity);
            return false;
        }
    }
    return true;
}

// Runs a destructor with ~DirkPlayer and ~CTeam stubbed; its calls are recorded
// as offsets into the vector's block.
[[maybe_unused]] std::vector<test::StubCall> RunDestructor(DestructorFn fn, VectorBase& vector, std::uint32_t& eax) {
    test::CalleeStubs stubs;
    stubs.Install<0, 0x0049ec80>();
    stubs.Install<0, 0x004a04d0>();
    stubs.SetWorld(reinterpret_cast<game::CGameData*>(vector.data));
    eax = fn(&vector, nullptr);
    return stubs.Take();
}

[[maybe_unused]] bool CompareDestructors(test::Context& ctx, const DestructorPair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase a, b;
        ctx.rng().Fill(&a, sizeof(a));
        a.filled = ctx.rng().Range(-2, 6);
        std::memcpy(&b, &a, sizeof(a));
        const bool block = ctx.rng().Chance(3, 4);
        a.data = block ? msvc6::GameOperatorNew(kBlockBytes) : 0;
        b.data = block ? msvc6::GameOperatorNew(kBlockBytes) : 0;
        std::uint32_t ra = 0, rb = 0;
        const auto callsA = RunDestructor(pair.original, a, ra);
        const auto callsB = RunDestructor(pair.ours, b, rb);
        a.data = b.data = 0;  // freed (or none)
        bool same = S3RE_EXPECT(callsA == callsB) && S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!block) {
            same = S3RE_EXPECT_EQ(ra, rb) && same;
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: block %d, filled %d", pair.address, i, block, a.filled);
            return false;
        }
    }
    return true;
}

struct ElementPair {
    ElementVectorDestructorFn original;
    ElementVectorDestructorFn ours;
    std::uint32_t address;
    std::uint32_t elementSize;
};

constexpr int kMaxElements = 6;

// The fake element vtable's slot 0: records (offset into the block, flags).
std::uint32_t g_block = 0;
std::vector<std::uint32_t> g_elementCalls;

std::uint32_t __fastcall RecordElementDestroy(std::uint32_t self, void*, std::uint32_t flags) {
    g_elementCalls.push_back(self - g_block);
    g_elementCalls.push_back(flags);
    return self;
}
const std::uint32_t kFakeElementVtable[1] = {reinterpret_cast<std::uint32_t>(&RecordElementDestroy)};

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> elementCalls;
    std::vector<test::StubCall> stubCalls;
};

[[maybe_unused]] Run RunElementDestructor(ElementVectorDestructorFn fn, VectorBase& vector, std::uint32_t elementSize) {
    Run run;
    g_block = reinterpret_cast<std::uintptr_t>(vector.data);
    g_elementCalls.clear();
    if (vector.data != 0) {
        for (int k = 0; k < kMaxElements; ++k) {
            *reinterpret_cast<std::uint32_t*>(vector.Bytes() + k * elementSize) =
                reinterpret_cast<std::uint32_t>(kFakeElementVtable);
        }
    }
    test::CalleeStubs stubs;
    stubs.Install<0, 0x004275e0>();
    stubs.Install<0, 0x004277d0>();
    stubs.SetWorld(reinterpret_cast<game::CGameData*>(vector.data));
    run.eax = fn(&vector, nullptr);
    run.stubCalls = stubs.Take();
    run.elementCalls = g_elementCalls;
    return run;
}

[[maybe_unused]] bool CompareElementDestructor(test::Context& ctx, const ElementPair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase a, b;
        ctx.rng().Fill(&a, sizeof(a));
        a.filled = ctx.rng().Range(-2, kMaxElements);
        std::memcpy(&b, &a, sizeof(a));
        const bool block = ctx.rng().Chance(3, 4);
        const std::uint32_t bytes = kMaxElements * pair.elementSize;
        a.data = block ? msvc6::GameOperatorNew(bytes) : 0;
        b.data = block ? msvc6::GameOperatorNew(bytes) : 0;
        const Run ra = RunElementDestructor(pair.original, a, pair.elementSize);
        const Run rb = RunElementDestructor(pair.ours, b, pair.elementSize);
        a.data = b.data = 0;  // freed (or none)
        bool same = S3RE_EXPECT(ra.elementCalls == rb.elementCalls) && S3RE_EXPECT(ra.stubCalls == rb.stubCalls) &&
                    S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!block) {
            same = S3RE_EXPECT_EQ(ra.eax, rb.eax) && same;
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: block %d, filled %d", pair.address, i, block, a.filled);
            return false;
        }
    }
    return true;
}

// The string-element destructors: each element's strings are null or share
// a buffer (count byte 1..0xfd, so the destructor copies, frees the copy
// and only decrements the shared buffer's count; the buffers outlive the
// block). Compared: the objects' bytes, EAX without a block, and every
// shared buffer's bytes.
struct StringElementPair {
    ElementVectorDestructorFn original;
    ElementVectorDestructorFn ours;
    std::uint32_t address;
    std::uint32_t elementSize;
    std::uint32_t offsets[2];
    int strings;
};

constexpr std::uint32_t kSharedBytes = 24;  // count byte, up to 20 characters, the zero

struct StringRun {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> shared;  // the shared buffers' bytes afterwards
};

[[maybe_unused]] StringRun RunStringElements(ElementVectorDestructorFn fn, VectorBase vector,
                                             const StringElementPair& pair,
                            test::Rng plan, bool block) {
    StringRun run;
    std::vector<std::uint8_t*> buffers;
    if (block) {
        const std::uint32_t bytes = kMaxElements * pair.elementSize;
        auto* data = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(bytes));
        plan.Fill(data, bytes);
        for (int k = 0; k < kMaxElements; ++k) {
            for (int m = 0; m < pair.strings; ++m) {
                auto* string = reinterpret_cast<msvc6::String*>(data + k * pair.elementSize + pair.offsets[m]);
                if (plan.Chance(1, 3)) {
                    string->ptr = nullptr;
                    continue;
                }
                auto* buffer = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kSharedBytes));
                std::memset(buffer, 0, kSharedBytes);  // (the bytes past the text are compared too)
                const std::uint32_t len = plan.Below(21);
                buffer[0] = static_cast<std::uint8_t>(1 + plan.Below(0xfd));
                for (std::uint32_t c = 0; c < len; ++c) {
                    buffer[1 + c] = static_cast<std::uint8_t>('a' + plan.Below(26));
                }
                buffer[1 + len] = 0;
                string->ptr = reinterpret_cast<char*>(buffer + 1);
                string->len = len;
                string->res = len + plan.Below(3);
                buffers.push_back(buffer);
            }
        }
        vector.data = data;
    } else {
        vector.data = 0;
    }
    run.eax = fn(&vector, nullptr);
    for (std::uint8_t* buffer : buffers) {
        run.shared.insert(run.shared.end(), buffer, buffer + kSharedBytes);
        msvc6::GameOperatorDelete(buffer);
    }
    vector.data = 0;
    run.shared.insert(run.shared.end(), reinterpret_cast<std::uint8_t*>(&vector),
                      reinterpret_cast<std::uint8_t*>(&vector) + sizeof(vector));
    return run;
}

[[maybe_unused]] bool CompareStringElements(test::Context& ctx, const StringElementPair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase start;
        ctx.rng().Fill(&start, sizeof(start));
        start.filled = ctx.rng().Range(-2, kMaxElements);
        const bool block = ctx.rng().Chance(3, 4);
        const test::Rng plan(ctx.rng().Next64());
        const StringRun ra = RunStringElements(pair.original, start, pair, plan, block);
        const StringRun rb = RunStringElements(pair.ours, start, pair, plan, block);
        bool same = S3RE_EXPECT(ra.shared == rb.shared);
        if (!block) {
            same = S3RE_EXPECT_EQ(ra.eax, rb.eax) && same;
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: block %d, filled %d", pair.address, i, block, start.filled);
            return false;
        }
    }
    return true;
}

}  // namespace
}  // namespace s3re::watcom
#endif  // S3RE_WITH_TESTS
