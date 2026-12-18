// WCValOrderedVector<Lobby::CLMLobbyServerList::CServerData>::insertAt
// (0x005f40f0, was Lobby_sub_5f40f0; lobby-r16; between Dirk\Lobby.cpp and
// Dirk\graphicsdata.cpp). Layout in vector_base.h. The element (0x20
// bytes) is two std::strings, handled inline; GetServers 0x5e1710 fills such
// a vector. thiscall (index, const CServerData* value) ret 8:
//   The index clamped to 0..length (signed). A full vector (length ==
//   capacity) grows by its step (+0x18; 0: EAX 0) through the vector's bare
//   resize 0x5df470 (0: EAX 0), then length is clamped to the new capacity.
//   At the end: unless its address is null, the new element's strings are
//   constructed by string(x, 0, -1, allocator) 0x4078a0: the first with the
//   allocator argument's address = the value argument's stack slot (so its
//   allocator byte is the low byte of `value`), the second with an
//   uninitialized byte of the frame (not reproducible: ours is 0, see
//   docs/reimplementation_notes.md; the tests leave that byte out).
//   Otherwise the last element is copied into the slot after it (skipped for
//   a null address): its first string's allocator byte set to the low byte
//   of the clamped index, _Tidy(false), assign(x, 0, -1); the second by
//   string(x, 0, -1, allocator) with the index's stack slot as the allocator
//   (the same byte). Then elements length-2..index are assigned one up (both
//   strings, assign(x, 0, npos)) and value is assigned to `index` (the
//   first by assign 0x401d60, the second by an inlined operator=, i.e.
//   assign(x, 0, npos)). length and filled grow by one. EAX = 1.
// The unwinding (0x64f26b) only destroys a half-built element's first
// string when the second's construction throws (out of memory); the
// emulator ends the run at a throw and the in-process test doesn't throw.
// Ours does the same with a __finally.
// The second string-pair vector's insertAt (0x005e0ea0, was Lobby_sub_5e0ea0;
// lobby-r17) is the same code with its own bare resize 0x5e1460 (the same
// bytes as 0x5df470; lobby_pair_vectors.cpp), the same uninitialized byte
// and the unwinding 0x64c33b.

#include "game/call.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

using msvc6::String;

namespace {

constexpr std::uintptr_t kServerDataBareResize = 0x005df470;  // the CServerData vector's bare resize (original)
constexpr std::uint32_t kServerDataBytes = 0x20;              // two strings
constexpr std::uint32_t kSecondText = 0x10;
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the inlined copies pass a literal -1

using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);

String* Text(std::uint32_t address) {
    return reinterpret_cast<String*>(static_cast<std::uintptr_t>(address));
}

// string(x, 0, -1, allocator) into an unbuilt slot; the first string is
// destroyed again when the second's construction throws.
void ConstructSecond(std::uint32_t element, std::uint32_t from, const std::uint8_t* allocator) {
    bool done = false;
    __try {
        msvc6::String_FromSubstr(Text(element + kSecondText), nullptr, Text(from + kSecondText), 0, kLiteralNpos,
                                 allocator);
        done = true;
    } __finally {
        if (!done) {
            msvc6::String_Destroy(Text(element), nullptr);
        }
    }
}

void AssignServer(std::uint32_t to, std::uint32_t from) {
    msvc6::String_AssignSubstr(Text(to), nullptr, Text(from), 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(Text(to + kSecondText), nullptr, Text(from + kSecondText), 0, msvc6::detail::Npos());
}

}  // namespace

using ServerInsertFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index,
                                                  std::uint32_t value);
std::uint32_t __fastcall ServerDataVector_InsertAt(VectorBase* self, void* edx, std::int32_t index,
                                                   std::uint32_t value);
std::uint32_t __fastcall LobbyPairVector_InsertAt2(VectorBase* self, void* edx, std::int32_t index,
                                                   std::uint32_t value);
S3RE_HOOK(0x005f40f0, ServerDataVector_InsertAt, decltype(&ServerDataVector_InsertAt), Original_ServerDataVector_InsertAt,
          ServerDataVector_InsertAt);
S3RE_HOOK(0x005e0ea0, LobbyPairVector_InsertAt2, decltype(&LobbyPairVector_InsertAt2), Original_LobbyPairVector_InsertAt2,
          LobbyPairVector_InsertAt2);

namespace {

constexpr std::uintptr_t kPairBareResize2 = 0x005e1460;  // the second pair vector's bare resize

std::uint32_t InsertPair(VectorBase* self, std::int32_t index, std::uint32_t value, ResizeFn bareResize) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + self->grow;
        if (bareResize(self, nullptr, capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    const auto indexByte = static_cast<std::uint8_t>(index);  // (the clamped index's stack slot)
    if (at == self->length) {
        const std::uint32_t slot = reinterpret_cast<std::uintptr_t>(self->data) + at * kServerDataBytes;
        if (slot != 0) {
            const auto valueByte = static_cast<std::uint8_t>(value);  // (the value argument's stack slot)
            msvc6::String_FromSubstr(Text(slot), nullptr, Text(value), 0, kLiteralNpos, &valueByte);
            const std::uint8_t uninitialized = 0;  // (an uninitialized byte of the original's frame)
            ConstructSecond(slot, value, &uninitialized);
        }
    } else {
        const std::uint32_t last = reinterpret_cast<std::uintptr_t>(self->data) + self->length * kServerDataBytes;
        if (last != 0) {
            String* const first = Text(last);
            first->allocator = indexByte;
            msvc6::String_Tidy(first, nullptr, 0);
            msvc6::String_AssignSubstr(first, nullptr, Text(last - kServerDataBytes), 0, kLiteralNpos);
            ConstructSecond(last, last - kServerDataBytes, &indexByte);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            const std::uint32_t from = reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(k) * kServerDataBytes;
            AssignServer(from + kServerDataBytes, from);
        }
        AssignServer(reinterpret_cast<std::uintptr_t>(self->data) + at * kServerDataBytes, value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

}  // namespace

// Purpose: inserts a copy of a server record (two texts) into the lobby
// server list's vector at a position, growing it when full.
std::uint32_t __fastcall ServerDataVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                   std::uint32_t value) {
    return InsertPair(self, index, value, S3RE_CALL_AS(kServerDataBareResize, LobbyPairVector_BareResize, ResizeFn));
}

// Purpose: the same for the second vector of string pairs (0x5e0ea0).
std::uint32_t __fastcall LobbyPairVector_InsertAt2(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                   std::uint32_t value) {
    return InsertPair(self, index, value, S3RE_CALL_AS(kPairBareResize2, LobbyPairVector_BareResize, ResizeFn));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a vector (random fields) with a block of 6 elements whose strings
// are built with random texts and counts (no buffer, unshared, shared,
// frozen), length = filled = 0..capacity, capacity 0..5, grow 0..3; the
// value is element 0 of a second block. The resize 0x5df470 and the string
// calls are real. Compared: EAX, the vector fields (data as null or not),
// the vector's `length` elements and the value's strings (by contents and
// counts; the appended element's second allocator byte left out).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kElements = 6;

struct TextSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    char text[8];
};

struct Case {
    TextSpec specs[2][kElements][2];
    bool block;
    VectorBase vector;
    std::int32_t index;
};

TextSpec RandomText(test::Rng& rng) {
    TextSpec spec{};
    spec.none = rng.Chance(1, 6);
    spec.length = rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "xy%\xe4"[rng.Below(4)];
    }
    return spec;
}

void BuildText(String* s, const TextSpec& spec, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
    if (spec.none) {
        return;
    }
    auto* const block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s->ptr = block + 1;
    s->len = spec.length;
    s->res = spec.length;
}

std::uint32_t BuildBlock(const Case& c, int which) {
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kElements * kServerDataBytes));
    for (std::uint32_t i = 0; i < kElements; ++i) {
        for (std::uint32_t t = 0; t < 2; ++t) {
            BuildText(reinterpret_cast<String*>(block + i * kServerDataBytes + t * kSecondText), c.specs[which][i][t],
                      static_cast<std::uint8_t>(i * 2 + t));
        }
    }
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
}

void Contents(const String& s, bool withAllocator, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {withAllocator ? s.allocator : 0x100u, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Run {
    std::uint32_t eax = 0;
    VectorBase vector{};
    std::vector<std::uint32_t> contents;
};

Run RunOne(ServerInsertFn fn, const Case& c) {
    Run run;
    VectorBase v = c.vector;
    v.data = reinterpret_cast<void*>(c.block ? BuildBlock(c, 0) : 0);
    const std::uint32_t value = BuildBlock(c, 1);
    const std::uint32_t oldLength = v.length;
    run.eax = fn(&v, nullptr, c.index, value);
    std::int32_t appended = -1;
    if (run.eax != 0) {
        appended = c.index > static_cast<std::int32_t>(oldLength) ? static_cast<std::int32_t>(oldLength)
                   : c.index < 0                                  ? 0
                                                                   : c.index;
        if (appended != static_cast<std::int32_t>(oldLength)) {
            appended = -1;
        }
    }
    if (appended >= 0) {
        // The appended element's first allocator byte is the low byte of
        // `value` (its stack slot): compared relative to it.
        Text(reinterpret_cast<std::uintptr_t>(v.data) + static_cast<std::uint32_t>(appended) * kServerDataBytes)->allocator -=
            static_cast<std::uint8_t>(value);
    }
    for (std::uint32_t i = 0; v.data != 0 && i < v.length && i < kElements + 4; ++i) {
        for (std::uint32_t t = 0; t < 2; ++t) {
            const bool withAllocator = !(t == 1 && static_cast<std::int32_t>(i) == appended);
            Contents(*Text(reinterpret_cast<std::uintptr_t>(v.data) + i * kServerDataBytes + t * kSecondText), withAllocator, &run.contents);
        }
    }
    for (std::uint32_t t = 0; t < 2; ++t) {
        Contents(*Text(value + t * kSecondText), true, &run.contents);
    }
    run.vector = v;
    run.vector.data = reinterpret_cast<void*>(v.data != nullptr ? 1 : 0);  // the blocks are leaked: a few bytes per case
    return run;
}

bool Compare(test::Context& ctx, ServerInsertFn original, ServerInsertFn insert, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        Case c{};
        for (auto& block : c.specs) {
            for (auto& element : block) {
                for (TextSpec& spec : element) {
                    spec = RandomText(rng);
                }
            }
        }
        rng.Fill(&c.vector, sizeof(c.vector));
        c.vector.capacity = rng.Below(6);
        c.vector.length = rng.Below(c.vector.capacity + 1);
        c.vector.filled = static_cast<std::int32_t>(c.vector.length);
        c.vector.grow = rng.Chance(1, 5) ? 0 : rng.Below(4);
        c.block = c.vector.capacity != 0 || rng.Chance(1, 2);
        c.index = rng.Chance(5, 6) ? rng.Range(-2, 7) : static_cast<std::int32_t>(rng.Next32());
        const Run a = RunOne(original, c);
        const Run b = RunOne(insert, c);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_MEM_EQ(&a.vector, &b.vector, sizeof(VectorBase));
        same &= S3RE_EXPECT(a.contents == b.contents);
        for (std::size_t q = 0; q < a.contents.size() && q < b.contents.size(); ++q) {  // (reports the first difference)
            if (a.contents[q] != b.contents[q]) {
                ctx.Fail(__FILE__, __LINE__, "  at %u: %x vs %x (sizes %u %u)", unsigned(q), a.contents[q], b.contents[q],
                         unsigned(a.contents.size()), unsigned(b.contents.size()));
                break;
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (index %d, length %u, capacity %u)", n, c.index, c.vector.length,
                     c.vector.capacity);
            return false;
        }
    }
    return true;
}

// Wrong: the moved elements' strings swapped.
std::uint32_t __fastcall WrongInsert(VectorBase* self, void* edx, std::int32_t index, std::uint32_t value) {
    const std::uint32_t eax = ServerDataVector_InsertAt(self, edx, index, value);
    if (eax != 0 && self->length >= 2) {
        String* const a = Text(reinterpret_cast<std::uintptr_t>(self->data) + (self->length - 1) * kServerDataBytes);
        String tmp = a[0];
        a[0] = a[1];
        a[1] = tmp;
    }
    return eax;
}

}  // namespace

S3RE_TEST(ServerDataVectorInsert_MatchOriginal) {
    Compare(ctx, Original_ServerDataVector_InsertAt, &ServerDataVector_InsertAt, 4000);
}

S3RE_TEST(LobbyPairVectorInsert_MatchOriginal) {
    Compare(ctx, Original_LobbyPairVector_InsertAt2, &LobbyPairVector_InsertAt2, 4000);
}

S3RE_TEST(ServerDataVectorInsert_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_ServerDataVector_InsertAt, &WrongInsert, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
