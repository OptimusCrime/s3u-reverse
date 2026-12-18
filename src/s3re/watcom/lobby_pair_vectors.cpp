// Watcom vector members of the lobby client (between Dirk\lobbyclient.cpp
// and Dirk\Lobby.cpp) with inlined element copies, the pattern of
// lobby_image_vectors.cpp. Layout in vector_base.h. thiscall; names are
// ours; the library's empty error hook 0x59f200 is left out.
//
// The string-pair vectors (0x20-byte elements, two std::strings at +0 and
// +0x10: WCValOrderedVector<CLMLobbyServerList::CServerData> (0x5df470,
// 0x5e1280) and a second instantiation with the same element (0x5e1460,
// 0x5e0cc0, its insertAt 0x5e0ea0 in server_data_vector.cpp);
// byte-identical code):
// bare_resize(n) (0x005df470 and 0x005e1460) ret 4: keep = min(filled, n)
//   (signed); n != 0: a block of n * 0x20 bytes (operator new 0x61efb9;
//   null: EAX 0, nothing changed), the first `keep` elements copied into it
//   (destination null-checked; both strings get the low byte of n (its stack
//   slot) as allocator byte; the first by _Tidy(false) 0x402170 and
//   assign(x, 0, -1) 0x401d60, the second emptied inline and assign(x, 0,
//   -1)); then each of the `filled` old elements destroyed: the second
//   string by erase(0, npos) 0x407b10 and an inlined _Tidy(true), the first
//   by erase(0, npos) and _Tidy(true) 0x402170; the old block freed;
//   filled = keep, data = the block (0 for n == 0), capacity = n. EAX = 1.
//   Unwinding (0x64c069 / 0x64c3e9): copying the first string DebugLog
//   (a bare `ret`), the second ~string 0x401b60 on the first; destroying
//   the second _Tidy_free 0x401d20 on it and ~string on the first, the
//   first _Tidy_free on it.
// base copy (const vector& from) (0x005e1280 and 0x005e0cc0) ret 4: +4,
//   filled and capacity from `from`; capacity <= 0 (signed): data = 0, EAX
//   = the capacity. Otherwise a block of capacity * 0x20 bytes (null:
//   filled = capacity = 0, EAX 0), the `filled` elements copied (data,
//   filled and `from` re-read; destination null-checked; both strings get
//   the low byte of `from` as allocator byte, are emptied inline and
//   assigned (x, 0, -1) (the first by 0x401d60, the second by the inlined
//   copy, i.e. assign(x, 0, npos))). EAX: the number of copied elements
//   (0 when filled <= 0). Unwinding (0x64c2e4 / 0x64c3a4): the first
//   string DebugLog, the second ~string on the first.
//
// The CSocketAddress vector (0x24-byte elements, net/lobby_socket_address.cpp):
// bare_resize(n) (0x005deca0) ret 4: as above with the copy constructor
//   CSocketAddress(const&) 0x5ecd50 (destination null-checked) and, for each
//   old element, its host name string (+0x14) destroyed inline (erase(0,
//   npos) with _Split, _Tidy(true)). Unwinding (0x64bf81): the copy
//   DebugLog, the string _Tidy_free.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/socket_address.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h; net/lobby_socket_address.cpp).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CSocketAddress_Copy(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);
}  // namespace s3re::game

namespace s3re::watcom {

using msvc6::String;

using PairVectorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
using PairCopyFn = decltype(&LobbyPairVector_CopyPart);
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

namespace {

constexpr std::uint32_t kPairBytes = 0x20;      // two strings
constexpr std::uint32_t kSecondText = 0x10;     // the second string
constexpr std::uint32_t kAddressBytes = 0x24;   // Lobby::CSocketAddress
constexpr std::uint32_t kHostName = 0x14;       // its host name string
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the copies pass a literal -1
constexpr std::uintptr_t kDebugLog = 0x00428720;     // DebugLog (a bare `ret` in this build)
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;  // CSocketAddress(const CSocketAddress&)

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}
String* Text(std::uint32_t address) { return AsPointer<String>(address); }

void CallDebugLog(std::uint32_t a, std::uint32_t b) {
    S3RE_CALL(kDebugLog, game::Hooked_DebugLog)(reinterpret_cast<const char*>(static_cast<std::uintptr_t>(a)), b);
}

void CallTidyFree(String* text) {
    text->TidyFree();
}

// The fields of an unbuilt string emptied inline, with an allocator byte.
void MakeEmpty(String* text, std::uint8_t allocator) {
    text->allocator = allocator;
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
}

// The second string of a pair made in an unbuilt slot; ~string on the first
// when that throws.
void CopySecond(std::uint32_t to, std::uint32_t from, std::uint8_t allocator, std::uint32_t npos) {
    __try {
        MakeEmpty(Text(to + kSecondText), allocator);
        msvc6::String_AssignSubstr(Text(to + kSecondText), nullptr, Text(from + kSecondText), 0, npos);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(Text(to), nullptr);
        }
    }
}

// A pair copied into an unbuilt slot by the bare resize: the first string by
// _Tidy(false) and assign (DebugLog if that throws), the second inline.
void ResizeCopyPair(std::uint32_t to, std::uint32_t from, std::uint8_t allocator, std::uint32_t logArg) {
    __try {
        Text(to)->allocator = allocator;
        msvc6::String_Tidy(Text(to), nullptr, 0);
        msvc6::String_AssignSubstr(Text(to), nullptr, Text(from), 0, kLiteralNpos);
    } __finally {
        if (AbnormalTermination()) {
            CallDebugLog(logArg, to);
        }
    }
    CopySecond(to, from, allocator, kLiteralNpos);
}

// A pair copied into an unbuilt slot by the base copy: both strings emptied
// inline and assigned.
void BaseCopyPair(std::uint32_t to, std::uint32_t from, std::uint8_t allocator, std::uint32_t logArg) {
    __try {
        MakeEmpty(Text(to), allocator);
        msvc6::String_AssignSubstr(Text(to), nullptr, Text(from), 0, kLiteralNpos);
    } __finally {
        if (AbnormalTermination()) {
            CallDebugLog(logArg, to);
        }
    }
    CopySecond(to, from, allocator, msvc6::detail::Npos());
}

// The second string of an old pair destroyed: erase(0, npos) (_Tidy_free on
// it, then ~string on the first, if that throws) and an inlined _Tidy(true).
void DestroySecond(std::uint32_t element) {
    String* const second = Text(element + kSecondText);
    __try {
        __try {
            msvc6::String_Erase(second, nullptr, 0, msvc6::detail::Npos());
        } __finally {
            if (AbnormalTermination()) {
                CallTidyFree(second);
            }
        }
        msvc6::detail::TidyFreeReturningEax(second);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(Text(element), nullptr);
        }
    }
}

// An old pair destroyed.
void DestroyPair(std::uint32_t element) {
    DestroySecond(element);
    String* const first = Text(element);
    __try {
        msvc6::String_Erase(first, nullptr, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            CallTidyFree(first);
        }
    }
    msvc6::String_Tidy(first, nullptr, 1);
}

// A CSocketAddress copied into an unbuilt slot (DebugLog if that throws).
void CopyAddress(std::uint32_t to, std::uint32_t from, std::uint32_t logArg) {
    __try {
        reinterpret_cast<game::lobby::SocketAddress *>(to)->Copy(reinterpret_cast<const s3re::game::lobby::SocketAddress *>(from));
    } __finally {
        if (AbnormalTermination()) {
            CallDebugLog(logArg, to);
        }
    }
}

// An old CSocketAddress's host name destroyed inline (_Tidy_free if the
// erase throws).
void DestroyHostName(String* text) {
    __try {
        msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            CallTidyFree(text);
        }
    }
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

// The CServerData vector (insertAt 0x5f40f0, assign 0x5f40b0) and the
// second pair vector (insertAt 0x5e0ea0) share the code.
S3RE_HOOK(0x005df470, ServerDataVector_BareResize, decltype(&LobbyPairVector_BareResize), Original_ServerDataVector_BareResize,
          LobbyPairVector_BareResize);
S3RE_HOOK(0x005e1280, ServerDataVector_CopyPart, decltype(&LobbyPairVector_CopyPart), Original_ServerDataVector_CopyPart,
          LobbyPairVector_CopyPart);
S3RE_HOOK(0x005e1460, LobbyPairVector_BareResize, decltype(&LobbyPairVector_BareResize), Original_LobbyPairVector_BareResize,
          LobbyPairVector_BareResize);
S3RE_HOOK(0x005e0cc0, LobbyPairVector_CopyPart, decltype(&LobbyPairVector_CopyPart), Original_LobbyPairVector_CopyPart,
          LobbyPairVector_CopyPart);
S3RE_HOOK(0x005deca0, SocketAddressVector_BareResize, decltype(&SocketAddressVector_BareResize), Original_SocketAddressVector_BareResize,
          SocketAddressVector_BareResize);

// Purpose: reallocates a lobby vector of string pairs (the server list's
// records, probably) to n entries, keeping the first ones.
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = Word(msvc6::GameOperatorNew(n * kPairBytes));
        if (block == 0) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t offset = static_cast<std::uint32_t>(i) * kPairBytes;
            if (block + offset != 0) {
                ResizeCopyPair(block + offset, reinterpret_cast<std::uintptr_t>(self->data) + offset, static_cast<std::uint8_t>(n), Word(self));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyPair(reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(i) * kPairBytes);
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = reinterpret_cast<void*>(block);
    self->capacity = n;
    return 1;
}

// Purpose: copies another string-pair vector into an unbuilt one (the copy
// part of its copy constructor and operator=).
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * kPairBytes);
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    std::int32_t i = 0;
    for (; i < self->filled; ++i) {
        const std::uint32_t offset = static_cast<std::uint32_t>(i) * kPairBytes;
        const std::uint32_t to = reinterpret_cast<std::uintptr_t>(self->data) + offset;
        if (to != 0) {
            BaseCopyPair(to, reinterpret_cast<std::uintptr_t>(from->data) + offset, static_cast<std::uint8_t>(Word(from)), Word(from));
        }
    }
    return static_cast<std::uint32_t>(i);
}

// Purpose: reallocates a lobby vector of socket addresses to n entries,
// keeping the first ones.
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = Word(msvc6::GameOperatorNew(n * kAddressBytes));
        if (block == 0) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t offset = static_cast<std::uint32_t>(i) * kAddressBytes;
            if (block + offset != 0) {
                CopyAddress(block + offset, reinterpret_cast<std::uintptr_t>(self->data) + offset, Word(self));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyHostName(Text(reinterpret_cast<std::uintptr_t>(self->data) + static_cast<std::uint32_t>(i) * kAddressBytes + kHostName));
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = reinterpret_cast<void*>(block);
    self->capacity = n;
    return 1;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each member on a vector at +0x40 of a 0x100-byte world (random bytes),
// the source of the copy at +0x80; their blocks on the game heap (or none)
// with 6 elements whose strings are built with random texts and counts (no
// buffer, unshared, shared, frozen; also beyond `filled`, so that a wrong
// count reads valid data) and whose other bytes are random; filled
// sometimes negative, n / capacity 0..5 (sometimes negative). The string
// calls, the address copy and operator new/delete are real. Compared: EAX,
// the vector fields (blocks as markers), the result block's elements (raw
// bytes outside the strings, strings by contents; a copied address's
// allocator byte, the low byte of its source element, relative to it), the
// source's strings, the other bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x100;
constexpr std::uint32_t kSelfAt = 0x40;
constexpr std::uint32_t kFromAt = 0x80;
constexpr std::uint32_t kMaxElements = 6;

struct Kind {
    std::uint32_t bytes;
    std::uint32_t texts[2];
    std::uint32_t textCount;
    bool address;
};

constexpr Kind kPair{kPairBytes, {0, kSecondText}, 2, false};
constexpr Kind kAddress{kAddressBytes, {kHostName, 0}, 1, true};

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
    const Kind* kind;
    StringSpec specs[2][kMaxElements][2];
    std::uint8_t bytes[2][kMaxElements][kAddressBytes];
    bool block[2];
    std::int32_t filled[2];
    std::uint32_t capacity[2];
    std::uint32_t arg;
    bool copy;
};

Case g_case;

bool IsText(const Kind& kind, std::uint32_t offset) {
    for (std::uint32_t t = 0; t < kind.textCount; ++t) {
        if (offset >= kind.texts[t] && offset < kind.texts[t] + sizeof(String)) {
            return true;
        }
    }
    return false;
}

std::uint32_t BuildBlock(int which) {
    if (!g_case.block[which]) {
        return 0;
    }
    const Kind& kind = *g_case.kind;
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kMaxElements * kind.bytes));
    for (std::uint32_t i = 0; i < kMaxElements; ++i) {
        std::uint8_t* const element = block + i * kind.bytes;
        std::memcpy(element, g_case.bytes[which][i], kind.bytes);
        for (std::uint32_t t = 0; t < kind.textCount; ++t) {
            Build(reinterpret_cast<String*>(element + kind.texts[t]), g_case.specs[which][i][t]);
        }
    }
    return Word(block);
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> contents;
    std::vector<std::uint8_t> world;
};

// `sources`: the old block for a resize (copied address allocator bytes are
// taken relative to their source element), else 0.
void TakeBlock(VectorBase* vector, std::uint32_t elements, std::uint32_t sources, std::vector<std::uint32_t>* out) {
    const Kind& kind = *g_case.kind;
    if (vector->data == 0) {
        out->push_back(0);
        return;
    }
    out->push_back(0xB10C);
    for (std::uint32_t i = 0; i < elements && i < kMaxElements; ++i) {
        const std::uint32_t element = reinterpret_cast<std::uintptr_t>(vector->data) + i * kind.bytes;
        for (std::uint32_t b = 0; b < kind.bytes; ++b) {
            if (!IsText(kind, b)) {
                out->push_back(*AsPointer<const std::uint8_t>(element + b));
            }
        }
        for (std::uint32_t t = 0; t < kind.textCount; ++t) {
            String* const s = Text(element + kind.texts[t]);
            if (kind.address && sources != 0) {
                s->allocator = static_cast<std::uint8_t>(s->allocator - static_cast<std::uint8_t>(sources + i * kind.bytes));
            }
            Contents(*s, out);
        }
    }
    vector->data = reinterpret_cast<void*>(0xB10C);  // leaked: a few bytes per case
}

Run RunOne(PairVectorFn fn, const std::vector<std::uint8_t>& start) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    std::uint8_t* const base = scratch.data();
    auto* const self = reinterpret_cast<VectorBase*>(base + kSelfAt);
    auto* const from = reinterpret_cast<VectorBase*>(base + kFromAt);
    self->data = g_case.copy ? self->data : reinterpret_cast<void*>(BuildBlock(0));
    from->data = reinterpret_cast<void*>(BuildBlock(1));
    const std::uint32_t oldData = reinterpret_cast<std::uintptr_t>(self->data);
    const std::uint32_t arg = g_case.copy ? Word(from) : g_case.arg;
    run.eax = fn(self, nullptr, arg);
    const std::int32_t copied = self->filled < static_cast<std::int32_t>(self->capacity)
                                    ? self->filled
                                    : static_cast<std::int32_t>(self->capacity);
    if (g_case.copy || run.eax != 0) {
        TakeBlock(self, copied > 0 ? static_cast<std::uint32_t>(copied) : 0, g_case.copy ? 0 : oldData,
                  &run.contents);
    } else if (self->data != 0) {
        self->data = reinterpret_cast<void*>(0xB10C);  // unchanged (operator new failed)
    }
    TakeBlock(from, kMaxElements, 0, &run.contents);
    run.world = scratch;
    return run;
}

void Compare(test::Context& ctx, const Kind& kind, PairVectorFn originalResize, PairVectorFn resize,
             PairCopyFn originalCopyFn, PairCopyFn copyFn, int cases) {
    // RunOne passes the source as a number.
    const PairVectorFn originalCopy = reinterpret_cast<PairVectorFn>(originalCopyFn);
    const PairVectorFn copy = reinterpret_cast<PairVectorFn>(copyFn);
    std::vector<std::uint8_t> start(kWorldBytes);
    g_case.kind = &kind;
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        for (int w = 0; w < 2; ++w) {
            for (std::uint32_t i = 0; i < kMaxElements; ++i) {
                for (int t = 0; t < 2; ++t) {
                    g_case.specs[w][i][t] = RandomSpec(rng);
                }
                rng.Fill(g_case.bytes[w][i], sizeof(g_case.bytes[w][i]));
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
        g_case.copy = copy != nullptr && rng.Chance(1, 2);
        if (g_case.copy && static_cast<std::int32_t>(g_case.capacity[1]) < g_case.filled[1]) {
            g_case.capacity[1] = static_cast<std::uint32_t>(g_case.filled[1]);
        }
        for (int w = 0; w < 2; ++w) {
            auto* const v = reinterpret_cast<VectorBase*>(start.data() + (w == 0 ? kSelfAt : kFromAt));
            v->filled = g_case.filled[w];
            v->capacity = g_case.capacity[w];
        }
        const Run a = RunOne(g_case.copy ? originalCopy : originalResize, start);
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

// Wrong: the second string's allocator byte from n + 1.
std::uint32_t __fastcall WrongPairResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::uint32_t eax = LobbyPairVector_BareResize(self, edx, n);
    if (eax != 0 && self->data != 0 && self->filled > 0) {
        Text(reinterpret_cast<std::uintptr_t>(self->data) + kSecondText)->allocator = static_cast<std::uint8_t>(n + 1);
    }
    return eax;
}

// Wrong: the copy's count of copied elements one less.
std::uint32_t __fastcall WrongPairCopy(VectorBase* self, void* edx, const VectorBase* from) {
    const std::uint32_t eax = LobbyPairVector_CopyPart(self, edx, from);
    return eax != 0 && self->filled > 0 ? eax - 1 : eax;
}

// Wrong: the kept count not clamped to n.
std::uint32_t __fastcall WrongAddressResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::int32_t filled = self->filled;
    const std::uint32_t eax = SocketAddressVector_BareResize(self, edx, n);
    if (eax != 0 && filled > static_cast<std::int32_t>(n)) {
        self->filled = filled;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyPairVectors_MatchOriginal) {
    Compare(ctx, kPair, Original_ServerDataVector_BareResize, &LobbyPairVector_BareResize,
            Original_ServerDataVector_CopyPart, &LobbyPairVector_CopyPart, 3000);
    Compare(ctx, kPair, Original_LobbyPairVector_BareResize, &LobbyPairVector_BareResize,
            Original_LobbyPairVector_CopyPart, &LobbyPairVector_CopyPart, 3000);
    Compare(ctx, kAddress, Original_SocketAddressVector_BareResize, &SocketAddressVector_BareResize, nullptr,
            nullptr, 3000);
}

S3RE_TEST(LobbyPairVectors_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, kPair, Original_LobbyPairVector_BareResize, &WrongPairResize, Original_LobbyPairVector_CopyPart,
                &LobbyPairVector_CopyPart, 400);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, kPair, Original_LobbyPairVector_BareResize, &LobbyPairVector_BareResize,
                Original_LobbyPairVector_CopyPart, &WrongPairCopy, 400);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, kAddress, Original_SocketAddressVector_BareResize, &WrongAddressResize, nullptr, nullptr, 400);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// removeAt(index) (0x005e0ab0, was Lobby_sub_5e0ab0) ret 4, on a vector of
// 0x20-byte records (+0 vtable, +4 / +8 dwords, +0xc a std::string, +0x1c a
// dword; the vector of CLobbySession's handler 0x5cbd00, which removes its
// first element). Each element after `index` is assigned one down
// (operator= inlined: the dwords, the string by the inlined assign(x, 0,
// npos), +0x1c), while index < length - 1 (signed, length re-read); then
// the last element's virtual destructor (slot 0, flag 0); length and filled
// drop by one. EAX = the new filled. No unwinding.
// ---------------------------------------------------------------------------

std::uint32_t __fastcall LobbyRecordVector_RemoveAt(VectorBase* self, void* edx, std::int32_t index);
using RecordRemoveFn = decltype(&LobbyRecordVector_RemoveAt);
S3RE_HOOK(0x005e0ab0, LobbyRecordVector_RemoveAt, RecordRemoveFn, Original_LobbyRecordVector_RemoveAt,
          LobbyRecordVector_RemoveAt);

namespace {

constexpr std::uint32_t kRecordBytes = 0x20;

#pragma pack(push, 1)
struct LobbyRecord {
    std::uint32_t vtable;
    std::uint32_t a;
    std::uint32_t b;
    String text;
    std::uint32_t c;
};
#pragma pack(pop)
static_assert(sizeof(LobbyRecord) == kRecordBytes, "must match the game's layout");

LobbyRecord* Record(const VectorBase* v, std::int32_t i) {
    return AsPointer<LobbyRecord>(reinterpret_cast<std::uintptr_t>(v->data) + static_cast<std::uint32_t>(i) * kRecordBytes);
}

}  // namespace

// Purpose: removes one record from a lobby session vector, moving the later
// ones down and destroying the last slot.
std::uint32_t __fastcall LobbyRecordVector_RemoveAt(VectorBase* self, void* /*edx*/, std::int32_t index) {
    for (std::int32_t i = index; i < static_cast<std::int32_t>(self->length) - 1; ++i) {
        LobbyRecord* const to = Record(self, i);
        const LobbyRecord* const from = Record(self, i + 1);
        to->a = from->a;
        to->b = from->b;
        msvc6::String_AssignSubstr(&to->text, nullptr, &from->text, 0, msvc6::detail::Npos());
        to->c = from->c;
    }
    LobbyRecord* const last = Record(self, static_cast<std::int32_t>(self->length) - 1);
    using DestructorFn = void(__fastcall*)(LobbyRecord* self, void* edx, std::uint32_t flags);
    (*AsPointer<const DestructorFn>(last->vtable))(last, nullptr, 0);
    --self->length;
    --self->filled;
    return static_cast<std::uint32_t>(self->filled);
}

#if S3RE_WITH_TESTS
// Test: a vector (random fields) with a block of 6 records (random dwords,
// strings built as above, a fake vtable whose slot 0 records its object and
// flag), length 1..6, filled random, index 0..length-1. Compared: EAX, the
// vector, the records' dwords and strings (by contents), the destructor
// calls.

namespace {

std::vector<std::uint32_t> g_destructions;

void __fastcall RecordDestructor(LobbyRecord* self, void* /*edx*/, std::uint32_t flags) {
    g_destructions.push_back(Word(self));
    g_destructions.push_back(flags);
}

using RecordDestructorFn = void(__fastcall*)(LobbyRecord*, void*, std::uint32_t);
const RecordDestructorFn kFakeRecordVtable[1] = {&RecordDestructor};

bool CompareRemove(test::Context& ctx, RecordRemoveFn remove, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        StringSpec specs[kMaxElements];
        std::uint8_t bytes[kMaxElements][kRecordBytes];
        for (std::uint32_t i = 0; i < kMaxElements; ++i) {
            specs[i] = RandomSpec(rng);
            rng.Fill(bytes[i], kRecordBytes);
        }
        VectorBase start{};
        rng.Fill(&start, sizeof(start));
        start.length = 1 + rng.Below(kMaxElements);
        const auto index = static_cast<std::int32_t>(rng.Below(start.length));
        std::uint32_t eax[2] = {};
        std::vector<std::uint32_t> out[2];
        for (int side = 0; side < 2; ++side) {
            VectorBase v = start;
            auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kMaxElements * kRecordBytes));
            for (std::uint32_t i = 0; i < kMaxElements; ++i) {
                auto* const record = reinterpret_cast<LobbyRecord*>(block + i * kRecordBytes);
                std::memcpy(record, bytes[i], kRecordBytes);
                record->vtable = Word(kFakeRecordVtable);
                Build(&record->text, specs[i]);
            }
            v.data = block;
            g_destructions.clear();
            eax[side] = (side == 0 ? Original_LobbyRecordVector_RemoveAt : remove)(&v, nullptr, index);
            for (std::uint32_t i = 0; i < kMaxElements; ++i) {
                const LobbyRecord* const record = Record(&v, static_cast<std::int32_t>(i));
                out[side].insert(out[side].end(), {record->vtable, record->a, record->b, record->c});
                Contents(record->text, &out[side]);
            }
            for (const std::uint32_t d : g_destructions) {
                out[side].push_back(d - (d >= reinterpret_cast<std::uintptr_t>(v.data) && d < reinterpret_cast<std::uintptr_t>(v.data) + kMaxElements * kRecordBytes ? reinterpret_cast<std::uintptr_t>(v.data) : 0));
            }
            v.data = 0;
            out[side].insert(out[side].end(), reinterpret_cast<const std::uint32_t*>(&v),
                             reinterpret_cast<const std::uint32_t*>(&v) + sizeof(v) / 4);
        }
        bool same = S3RE_EXPECT_EQ(eax[0], eax[1]);
        same &= S3RE_EXPECT(out[0] == out[1]);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  remove case %d (index %d, length %u)", n, index, start.length);
            return false;
        }
    }
    return true;
}

// Wrong: +0x1c not moved.
std::uint32_t __fastcall WrongRemove(VectorBase* self, void* edx, std::int32_t index) {
    const std::uint32_t c = index + 1 < static_cast<std::int32_t>(self->length) ? Record(self, index)->c : 0;
    const std::uint32_t eax = LobbyRecordVector_RemoveAt(self, edx, index);
    if (index < static_cast<std::int32_t>(self->length)) {
        Record(self, index)->c = c;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbyRecordVectorRemove_MatchOriginal) {
    CompareRemove(ctx, &LobbyRecordVector_RemoveAt, 3000);
}

S3RE_TEST(LobbyRecordVectorRemove_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareRemove(probe, &WrongRemove, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
