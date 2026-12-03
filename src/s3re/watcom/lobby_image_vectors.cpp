// Two Watcom vector members of WCValOrderedVector<Lobby::CImageDescription>
// (the vector at LobbyClient::CGroup +0x100; between Dirk\lobbyclient.cpp
// and Dirk\Lobby.cpp). Layout in vector_base.h. The element (0x18 bytes):
// two dwords, then a std::string at +8, all handled inline (no element
// functions). thiscall; names are ours; the library's empty error hook
// 0x59f200 is left out.
//
// bare_resize(n) (0x005de720, was Lobby_sub_5de720) ret 4: keep = min(
//   filled, n) (signed); n != 0: a block of n * 0x18 bytes (operator new
//   0x61efb9; null: EAX 0, nothing changed), the first `keep` elements
//   copied into it (destination null-checked: the two dwords, the string
//   made empty (allocator byte: the low byte of n, from its stack slot) and
//   assigned (0x401d60 (x, 0, npos))); then each of the `filled` old
//   elements' strings destroyed inline (_Split, erase(0, npos), _Tidy(true));
//   the old block freed; filled = keep, data = the block, capacity = n. EAX
//   = 1. Unwinding (0x64bee1): state 0 (an element's copy) DebugLog 0x428720
//   (a bare `ret`, the folded element destructor), state 1 (an old string)
//   _Tidy(true) 0x401d20 on it.
// base copy (const vector& from) (0x005e07b0, was Lobby_sub_5e07b0) ret 4:
//   +4, filled and capacity from `from`; capacity > 0 (signed): a block of
//   capacity * 0x18 bytes (null: filled = capacity = 0, EAX 0), the `filled`
//   elements copied (data and filled re-read, destination null-checked; the
//   string copy-constructed inline with the allocator byte from the low
//   byte of `from`); capacity <= 0: data = 0, EAX = the capacity. EAX:
//   filled after the loop. Unwinding (0x64c2ac): state 0 DebugLog.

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

using msvc6::String;

using ImageVectorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx, std::uint32_t from);

namespace {

constexpr std::uint32_t kImageBytes = 0x18;  // Lobby::CImageDescription
constexpr std::uint32_t kImageText = 0x08;   // its string
constexpr std::uintptr_t kTidyFree = 0x00401d20;  // std::string::_Tidy(true), out of line
constexpr std::uintptr_t kDebugLog = 0x00428720;  // DebugLog (a bare `ret` in this build)

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

void CallDebugLog(std::uint32_t a, std::uint32_t b) {
    using Fn = void(__cdecl*)(std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(kDebugLog)(a, b);
}

// An element copied into raw memory: the two dwords, the string made empty
// and assigned (DebugLog if that throws).
void CopyImage(std::uint32_t to, std::uint32_t from, std::uint8_t allocator, std::uint32_t logArg) {
    auto* const target = AsPointer<std::uint32_t>(to);
    const auto* const source = AsPointer<const std::uint32_t>(from);
    target[0] = source[0];
    target[1] = source[1];
    String* const text = AsPointer<String>(to + kImageText);
    text->allocator = allocator;
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
    __try {
        msvc6::String_AssignSubstr(text, nullptr, AsPointer<const String>(from + kImageText), 0,
                                   msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            CallDebugLog(logArg, to);
        }
    }
}

// An old element's string destroyed inline (_Tidy(true) 0x401d20 if the
// erase throws).
void DestroyImageText(String* text) {
    __try {
        msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            using Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
            reinterpret_cast<Fn>(kTidyFree)(text, nullptr);
        }
    }
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

S3RE_HOOK(0x005de720, LobbyImageVector_BareResize, ImageVectorFn, Original_LobbyImageVector_BareResize,
          LobbyImageVector_BareResize);
S3RE_HOOK(0x005e07b0, LobbyImageVector_CopyPart, ImageVectorFn, Original_LobbyImageVector_CopyPart,
          LobbyImageVector_CopyPart);

// Purpose: reallocates the image description list of a lobby group to n
// entries, keeping the first ones.
std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = Word(msvc6::GameOperatorNew(n * kImageBytes));
        if (block == 0) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(i) * kImageBytes;
            if (to != 0) {
                CopyImage(to, self->data + static_cast<std::uint32_t>(i) * kImageBytes, static_cast<std::uint8_t>(n),
                          Word(self));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyImageText(AsPointer<String>(self->data + static_cast<std::uint32_t>(i) * kImageBytes + kImageText));
    }
    msvc6::GameOperatorDelete(AsPointer<void>(self->data));
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: copies another image description list into an unbuilt one (the
// copy part of its copy constructor and operator=).
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* /*edx*/, std::uint32_t from) {
    const auto* const source = AsPointer<const VectorBase>(from);
    self->unk04 = source->unk04;
    self->filled = source->filled;
    self->capacity = source->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data = Word(msvc6::GameOperatorNew(self->capacity * kImageBytes));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t offset = static_cast<std::uint32_t>(i) * kImageBytes;
        const std::uint32_t to = self->data + offset;
        if (to != 0) {
            CopyImage(to, source->data + offset, static_cast<std::uint8_t>(from), from);
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyImageVectors: both members on a vector at +0x40 of a 0x100-byte
// world (random bytes), the source of the copy at +0x80; their blocks on
// the game heap (or none) with 0..4 elements whose strings are built with
// random texts and counts (no buffer, unshared, shared, frozen; the
// strings beyond `filled` too, so that a wrong count reads valid data);
// filled sometimes negative, n / capacity 0..5. The string calls and
// operator new/delete are real. Compared: EAX, the vector fields (blocks
// as markers), the new block's elements (dwords, strings by contents),
// the source strings, the other bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x100;
constexpr std::uint32_t kSelfAt = 0x40;
constexpr std::uint32_t kFromAt = 0x80;
constexpr std::uint32_t kMaxImages = 6;

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    char text[8];
};

StringSpec RandomSpec(test::Rng& rng) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 6);
    spec.length = rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "ab%\xe4"[rng.Below(4)];
    }
    return spec;
}

void Build(String* s, const StringSpec& spec) {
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

void Contents(const String& s, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {s.allocator, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Case {
    StringSpec specs[2][kMaxImages];
    std::uint32_t dwords[2][kMaxImages][2];
    bool block[2];
    std::int32_t filled[2];
    std::uint32_t capacity[2];
    std::uint32_t arg;
    bool copy;
};

Case g_case;

// A block of kMaxImages elements (all strings built).
std::uint32_t BuildBlock(int which) {
    if (!g_case.block[which]) {
        return 0;
    }
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kMaxImages * kImageBytes));
    for (std::uint32_t i = 0; i < kMaxImages; ++i) {
        std::memcpy(block + i * kImageBytes, g_case.dwords[which][i], 8);
        String* const s = reinterpret_cast<String*>(block + i * kImageBytes + kImageText);
        s->allocator = static_cast<std::uint8_t>(i);
        Build(s, g_case.specs[which][i]);
    }
    return Word(block);
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> contents;
    std::vector<std::uint8_t> world;
};

void TakeBlock(VectorBase* vector, std::uint32_t elements, std::vector<std::uint32_t>* out) {
    if (vector->data == 0) {
        out->push_back(0);
        return;
    }
    out->push_back(0xB10C);
    for (std::uint32_t i = 0; i < elements && i < kMaxImages; ++i) {
        const std::uint32_t element = vector->data + i * kImageBytes;
        out->push_back(AsPointer<const std::uint32_t>(element)[0]);
        out->push_back(AsPointer<const std::uint32_t>(element)[1]);
        Contents(*AsPointer<const String>(element + kImageText), out);
    }
    vector->data = 0xB10C;  // leaked: a few bytes per case
}

Run RunOne(ImageVectorFn fn, const std::vector<std::uint8_t>& start) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    std::uint8_t* const base = scratch.data();
    auto* const self = reinterpret_cast<VectorBase*>(base + kSelfAt);
    auto* const from = reinterpret_cast<VectorBase*>(base + kFromAt);
    self->data = g_case.copy ? self->data : BuildBlock(0);
    from->data = BuildBlock(1);
    const std::uint32_t arg = g_case.copy ? Word(from) : g_case.arg;
    run.eax = fn(self, nullptr, arg);
    // The new block (copied elements: min(filled, capacity) of them), and
    // the source's strings (shared buffers' counts).
    const std::int32_t copied = self->filled < static_cast<std::int32_t>(self->capacity)
                                    ? self->filled
                                    : static_cast<std::int32_t>(self->capacity);
    if (g_case.copy || run.eax != 0) {
        TakeBlock(self, copied > 0 ? static_cast<std::uint32_t>(copied) : 0, &run.contents);
    } else if (self->data != 0) {
        self->data = 0xB10C;  // unchanged (operator new failed)
    }
    TakeBlock(from, kMaxImages, &run.contents);
    run.world = scratch;
    return run;
}

void Compare(test::Context& ctx, ImageVectorFn resize, ImageVectorFn copy, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        for (int w = 0; w < 2; ++w) {
            for (std::uint32_t i = 0; i < kMaxImages; ++i) {
                g_case.specs[w][i] = RandomSpec(rng);
                g_case.dwords[w][i][0] = rng.Next32();
                g_case.dwords[w][i][1] = rng.Next32();
            }
            g_case.block[w] = !rng.Chance(1, 6);
            g_case.filled[w] = rng.Chance(1, 6) ? -static_cast<std::int32_t>(rng.Below(3))
                                                : static_cast<std::int32_t>(rng.Below(5));
            g_case.capacity[w] = rng.Chance(1, 8) ? 0u - rng.Below(3) : rng.Below(6);
            if (!g_case.block[w] && g_case.filled[w] > 0) {
                g_case.filled[w] = 0;
            }
        }
        g_case.arg = rng.Below(6);
        g_case.copy = rng.Chance(1, 2);
        if (g_case.copy && static_cast<std::int32_t>(g_case.capacity[1]) < g_case.filled[1]) {
            g_case.capacity[1] = static_cast<std::uint32_t>(g_case.filled[1]);
        }
        for (int w = 0; w < 2; ++w) {
            auto* const v = reinterpret_cast<VectorBase*>(start.data() + (w == 0 ? kSelfAt : kFromAt));
            v->filled = g_case.filled[w];
            v->capacity = g_case.capacity[w];
        }
        ImageVectorFn original = g_case.copy ? Original_LobbyImageVector_CopyPart : Original_LobbyImageVector_BareResize;
        const Run a = RunOne(original, start);
        const Run b = RunOne(g_case.copy ? copy : resize, start);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.contents == b.contents);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (copy %d, filled %d / %d, capacity %u / %u, n %u)", n,
                     g_case.copy ? 1 : 0, g_case.filled[0], g_case.filled[1], g_case.capacity[0],
                     g_case.capacity[1], g_case.arg);
            return;
        }
    }
}

// Wrong: the copied strings' allocator byte from n + 1.
std::uint32_t __fastcall WrongResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::uint32_t eax = LobbyImageVector_BareResize(self, edx, n);
    if (eax != 0 && self->data != 0 && self->filled > 0) {
        AsPointer<String>(self->data + kImageText)->allocator = static_cast<std::uint8_t>(n + 1);
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyImageVectors_MatchOriginal) {
    Compare(ctx, &LobbyImageVector_BareResize, &LobbyImageVector_CopyPart, 4000);
}

S3RE_TEST(LobbyImageVectors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongResize, &LobbyImageVector_CopyPart, 400);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::watcom
