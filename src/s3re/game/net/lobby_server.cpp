// LobbyClient::priv::CLobbyServer, a lobby record of two strings (layout:
// framework_layout.h; the code sits in the DirectX\Dsound.cpp range). All
// thiscall; names are ours.
//
// CLobbyServer() (0x005c46b0): both strings empty; their allocator bytes
//   are the top byte of ECX (an uninitialized local sharing the pushed
//   ECX's slot). EAX = this.
// CLobbyServer(const string& first, const string& second) (0x005c46e0,
//   was Sound_sub_5c46e0) ret 8: first made empty (allocator byte: the low
//   byte of the `first` pointer, whose stack slot the compiler reuses) and
//   assigned through assign(first, 0, npos) (0x401d60); second the same
//   (same allocator byte) with assign(second, 0, npos) inlined (the same
//   steps: share a whole unfrozen buffer, else _Grow and copy). EAX = this.
// GetSecond (0x005c4820, was Sound_sub_5c4820): EAX = this + 0x10 (4
//   bytes; the nop padding after it takes the Detours jump).
// operator< (0x005c4830) (const CLobbyServer& o) ret 4: second < o.second,
//   or equal seconds and first < o.first (std::string::compare inlined:
//   memcmp of the shorter length, then the lengths; a missing text of `o`
//   reads as ""). AL is the result; the upper bytes of EAX are leftovers
//   of the comparisons (callers test AL).
// ~CLobbyServer (0x005c5a70; b2-part2, a start Ghidra missed; only the
//   unwind funclet 0x647692 of GetLobbyServer's local reaches it): second,
//   then first: each erase(0, npos) (split a shared buffer, memmove,
//   _Grow(0, 0) and _Eos) and _Tidy(true) inlined. EAX = 0. EH map
//   0x6837b8: while second is erased (state 1) an exception frees second's
//   buffer (_Tidy_free 0x401d20) and destroys first (~string 0x401b60);
//   while first is erased (state 2) it frees first's buffer.

#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLobbyServer;
using msvc6::String;

using LobbyServerCtorFn = void*(__fastcall*)(s3re::game::framework::CLobbyServer* self, void* edx);
using LobbyServerCtor2Fn = void*(__fastcall*)(s3re::game::framework::CLobbyServer* self, void* edx, const String* first, const String* second);
using LobbyServerGetFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLobbyServer* self, void* edx);
using LobbyServerLessFn = std::uint32_t(__fastcall*)(framework::CLobbyServer* self, void* edx, const void* other);

void* __fastcall LobbyClient_CLobbyServer_Construct(s3re::game::framework::CLobbyServer* self, void* edx);
void* __fastcall LobbyClient_CLobbyServer_ConstructFrom(s3re::game::framework::CLobbyServer* self, void* edx, const String* first,
                                                        const String* second);
std::uint32_t __fastcall LobbyClient_CLobbyServer_GetSecond(framework::CLobbyServer* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyServer_Less(framework::CLobbyServer* self, void* edx, const s3re::game::framework::CLobbyServer* other);
void __fastcall LobbyClient_CLobbyServer_Destroy(s3re::game::framework::CLobbyServer* self, void* edx);

namespace {

constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // npos, as the original pushes it

CLobbyServer* AsServer(void* self) { return static_cast<CLobbyServer*>(self); }

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// The inlined std::string::compare(const string&): <0, 0 or >0 as the
// original computes it (the bytes compared unsigned, then the lengths).
int CompareStrings(const String& mine, const String& theirs) {
    const char* const other = msvc6::detail::CStr(&theirs);
    const std::uint32_t count = mine.len < theirs.len ? mine.len : theirs.len;
    const int bytes = count == 0 ? 0 : std::memcmp(mine.ptr, other, count);
    if (bytes != 0) {
        return bytes;
    }
    if (mine.len < theirs.len) {
        return -1;
    }
    return mine.len != theirs.len ? 1 : 0;
}

}  // namespace

S3RE_HOOK(0x005c46b0, LobbyClient_CLobbyServer_Construct, LobbyServerCtorFn,
          Original_LobbyClient_CLobbyServer_Construct, LobbyClient_CLobbyServer_Construct);

// Purpose: constructor of an empty lobby server record.
void* __fastcall LobbyClient_CLobbyServer_Construct(s3re::game::framework::CLobbyServer* self, void* /*edx*/) {
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self) >> 24);
    MakeEmpty(&self->first, allocator);
    MakeEmpty(&self->second, allocator);
    return self;
}

S3RE_HOOK(0x005c46e0, LobbyClient_CLobbyServer_ConstructFrom, LobbyServerCtor2Fn,
          Original_LobbyClient_CLobbyServer_ConstructFrom, LobbyClient_CLobbyServer_ConstructFrom);

// Purpose: constructor of a lobby server record from its two strings.
void* __fastcall LobbyClient_CLobbyServer_ConstructFrom(s3re::game::framework::CLobbyServer* self, void* /*edx*/, const String* first,
                                                        const String* second) {
    CLobbyServer* const server = self;
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(first));
    MakeEmpty(&server->first, allocator);
    msvc6::String_AssignSubstr(&server->first, nullptr, first, 0, kWhole);
    MakeEmpty(&server->second, allocator);
    msvc6::String_AssignSubstr(&server->second, nullptr, second, 0, kWhole);
    return self;
}

S3RE_HOOK(0x005c4820, LobbyClient_CLobbyServer_GetSecond, decltype(&LobbyClient_CLobbyServer_GetSecond),
          Original_LobbyClient_CLobbyServer_GetSecond, LobbyClient_CLobbyServer_GetSecond);

// Purpose: the record's sort key (the string at +0x10).
std::uint32_t __fastcall LobbyClient_CLobbyServer_GetSecond(framework::CLobbyServer* self, void* /*edx*/) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&self->second));
}

S3RE_HOOK(0x005c4830, LobbyClient_CLobbyServer_Less, decltype(&LobbyClient_CLobbyServer_Less), Original_LobbyClient_CLobbyServer_Less,
          LobbyClient_CLobbyServer_Less);

// Purpose: the order of the Watcom container of lobby servers: by the
// second string, then by the first.
std::uint32_t __fastcall LobbyClient_CLobbyServer_Less(framework::CLobbyServer* self, void* /*edx*/, const s3re::game::framework::CLobbyServer* other) {
    const CLobbyServer* const mine = self;
    const CLobbyServer* const theirs = other;
    if (CompareStrings(mine->second, theirs->second) < 0) {
        return 1;
    }
    if (CompareStrings(mine->second, theirs->second) != 0) {
        return 0;
    }
    return CompareStrings(mine->first, theirs->first) < 0 ? 1 : 0;
}

namespace {

// The inlined `erase(0, npos)` and `_Tidy(true)` of a member going away.
void EraseAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

}  // namespace

S3RE_HOOK(0x005c5a70, LobbyClient_CLobbyServer_Destroy, decltype(&LobbyClient_CLobbyServer_Destroy), Original_LobbyClient_CLobbyServer_Destroy,
          LobbyClient_CLobbyServer_Destroy);

// Purpose: destructor of a lobby server record (GetLobbyServer's local, when
// an exception unwinds it).
void __fastcall LobbyClient_CLobbyServer_Destroy(s3re::game::framework::CLobbyServer* self, void* /*edx*/) {
    CLobbyServer* const server = self;
    __try {
        EraseAndFree(&server->second);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(&server->second, nullptr);
            msvc6::String_Destroy(&server->first, nullptr);
        }
    }
    __try {
        EraseAndFree(&server->first);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(&server->first, nullptr);
        }
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyServer: the four functions on two records (inside guarded buffers)
// with random strings: texts from a small alphabet (so that equal prefixes
// and equal strings are common), no buffer, shared or frozen counts. The
// constructor from strings gets its own copies of the sources on each
// side. Compared: EAX (`this` by name; operator< by AL), the strings by
// contents, all other bytes, the sources' count bytes afterwards.

namespace {

struct Functions {
    LobbyServerCtorFn construct;
    LobbyServerCtor2Fn constructFrom;
    LobbyServerGetFn getSecond;
    LobbyServerLessFn less;
};

struct Spec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    std::uint8_t allocator;
    char text[8];
};

Spec RandomSpec(test::Rng& rng) {
    Spec spec{};
    spec.none = rng.Chance(1, 8);
    spec.length = rng.Below(5);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    spec.allocator = static_cast<std::uint8_t>(rng.Next32());
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "ab\xe4"[rng.Below(3)];
    }
    return spec;
}

String Build(const Spec& spec) {
    String s{};
    s.allocator = spec.allocator;
    if (spec.none) {
        return s;
    }
    auto* const block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s.ptr = block + 1;
    s.len = spec.length;
    s.res = spec.length;
    return s;
}

// The fields and the text (with its count byte) of a string.
std::vector<std::uint32_t> Contents(const String& s) {
    std::vector<std::uint32_t> words{s.allocator, s.ptr != nullptr ? 1u : 0u, s.len, s.res};
    if (s.ptr != nullptr) {
        words.push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len; ++i) {
            words.push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
    return words;
}

// Frees a string's buffer when this test owns it alone (a frozen or still
// shared buffer is leaked: a few bytes per case).
void Free(String* s) {
    if (s->ptr != nullptr && (s->ptr[-1] == 0)) {
        msvc6::GameOperatorDelete(s->ptr - 1);
    }
    s->ptr = nullptr;
}

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

constexpr std::uint32_t kGuard = 8;
constexpr std::uint32_t kBytes = sizeof(CLobbyServer) + 2 * kGuard;

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    const Functions originals{Original_LobbyClient_CLobbyServer_Construct,
                              Original_LobbyClient_CLobbyServer_ConstructFrom,
                              reinterpret_cast<LobbyServerGetFn>(Original_LobbyClient_CLobbyServer_GetSecond), test::AnyFunction(Original_LobbyClient_CLobbyServer_Less)};
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t op = rng.Below(4);
        Spec specs[4];
        for (auto& spec : specs) {
            spec = RandomSpec(rng);
        }
        if (rng.Chance(1, 3)) {
            specs[2] = specs[0];  // equal second strings ...
            if (rng.Chance(1, 2)) {
                specs[3] = specs[1];  // ... and equal first strings
            }
        }
        std::uint8_t a[2][kBytes], b[2][kBytes];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        auto* const sa = reinterpret_cast<CLobbyServer*>(a[0] + kGuard);
        auto* const sb = reinterpret_cast<CLobbyServer*>(b[0] + kGuard);
        auto* const oa = reinterpret_cast<CLobbyServer*>(a[1] + kGuard);
        auto* const ob = reinterpret_cast<CLobbyServer*>(b[1] + kGuard);
        bool same = true;
        switch (op) {
            case 0: {
                same &= S3RE_EXPECT(originals.construct(sa, nullptr) == sa && ours.construct(sb, nullptr) == sb);
                // The allocator bytes: the top byte of `this` (the same
                // stack page here, so equal).
                same &= S3RE_EXPECT_EQ(sa->first.allocator, sb->first.allocator);
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                break;
            }
            case 1: {
                String firstA = Build(specs[0]), secondA = Build(specs[1]);
                String firstB = Build(specs[0]), secondB = Build(specs[1]);
                const bool aliased = rng.Chance(1, 8);  // `second` is the target's own +0x10
                void* ra = originals.constructFrom(sa, nullptr, &firstA, aliased ? &sa->second : &secondA);
                void* rb = ours.constructFrom(sb, nullptr, &firstB, aliased ? &sb->second : &secondB);
                same &= S3RE_EXPECT(ra == sa && rb == sb);
                // The allocator byte: the low byte of the `first` pointer
                // (different stack slots here): compared against it.
                same &= S3RE_EXPECT_EQ(sa->first.allocator, static_cast<std::uint8_t>(Word(&firstA)));
                same &= S3RE_EXPECT_EQ(sb->first.allocator, static_cast<std::uint8_t>(Word(&firstB)));
                same &= S3RE_EXPECT_EQ(sa->second.allocator, sa->first.allocator);
                same &= S3RE_EXPECT_EQ(sb->second.allocator, sb->first.allocator);
                sa->first.allocator = sa->second.allocator = sb->first.allocator = sb->second.allocator = 0;
                same &= S3RE_EXPECT(Contents(sa->first) == Contents(sb->first));
                same &= S3RE_EXPECT(Contents(sa->second) == Contents(sb->second));
                same &= S3RE_EXPECT(Contents(firstA) == Contents(firstB));
                same &= S3RE_EXPECT(Contents(secondA) == Contents(secondB));
                sa->first.ptr = sa->second.ptr = sb->first.ptr = sb->second.ptr = nullptr;
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                Free(&firstA);
                Free(&secondA);
                Free(&firstB);
                Free(&secondB);
                break;
            }
            case 2: {
                same &= S3RE_EXPECT_EQ(originals.getSecond(sa, nullptr), Word(&sa->second));
                same &= S3RE_EXPECT_EQ(ours.getSecond(sb, nullptr), Word(&sb->second));
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                break;
            }
            default: {
                String* const strings[2][4] = {{&sa->second, &sa->first, &oa->second, &oa->first},
                                               {&sb->second, &sb->first, &ob->second, &ob->first}};
                for (int side = 0; side < 2; ++side) {
                    for (int k = 0; k < 4; ++k) {
                        *strings[side][k] = Build(specs[k]);
                    }
                }
                const std::uint32_t ra = originals.less(sa, nullptr, oa);
                const std::uint32_t rb = ours.less(sb, nullptr, ob);
                same &= S3RE_EXPECT_EQ(ra & 0xff, rb & 0xff);
                for (int k = 0; k < 4; ++k) {
                    same &= S3RE_EXPECT(Contents(*strings[0][k]) == Contents(*strings[1][k]));
                    Free(strings[0][k]);
                    Free(strings[1][k]);
                }
                same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
                break;
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u", n, op);
            return;
        }
    }
}

// The destructor (b2-part2): a record of two random strings on each side
// (own blocks; shared and frozen counts). Compared: EAX, the record bytes,
// and for each source block that stays alive (a shared one) its count byte
// and text; then the leftovers are freed.
bool CompareDestroy(test::Context& ctx, LobbyServerGetFn ours, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        const Spec specs[2] = {RandomSpec(rng), RandomSpec(rng)};
        std::uint8_t a[kBytes], b[kBytes];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        auto* const sa = reinterpret_cast<CLobbyServer*>(a + kGuard);
        auto* const sb = reinterpret_cast<CLobbyServer*>(b + kGuard);
        sa->first = Build(specs[0]);
        sa->second = Build(specs[1]);
        sb->first = Build(specs[0]);
        sb->second = Build(specs[1]);
        // The blocks that survive (shared ones keep a count).
        const auto survivors = [&](CLobbyServer* s) {
            std::vector<String> kept;
            for (const Spec* spec : {&specs[0], &specs[1]}) {
                String* const member = spec == &specs[0] ? &s->first : &s->second;
                if (member->ptr != nullptr && spec->count != 0 && spec->count != 0xff) {
                    kept.push_back(*member);
                }
            }
            return kept;
        };
        std::vector<String> keptA = survivors(sa);
        std::vector<String> keptB = survivors(sb);
        Original_LobbyClient_CLobbyServer_Destroy(sa, nullptr);
        const std::uint32_t eaxA = 0;
        const std::uint32_t eaxB = ours(sb, nullptr);
        bool same = S3RE_EXPECT_EQ(eaxA, eaxB) && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a)) &&
                    S3RE_EXPECT_EQ(keptA.size(), keptB.size());
        for (std::size_t k = 0; same && k < keptA.size(); ++k) {
            same &= S3RE_EXPECT(Contents(keptA[k]) == Contents(keptB[k]));
        }
        for (auto* kept : {&keptA, &keptB}) {
            for (String& s : *kept) {
                Free(&s);
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  destroy case %d", n);
            return false;
        }
    }
    return true;
}

// Wrong: destroys the first string first and changes second's allocator
// byte.
std::uint32_t __fastcall WrongDestroy(framework::CLobbyServer* self, void* /*edx*/) {
    CLobbyServer* const server = AsServer(self);
    EraseAndFree(&server->first);
    const std::uint8_t allocator = server->second.allocator;
    EraseAndFree(&server->second);
    server->second.allocator = static_cast<std::uint8_t>(allocator + 1);
    return 0;
}

// Wrong: compares the first strings first.
std::uint32_t __fastcall WrongLess(framework::CLobbyServer* self, void* /*edx*/, const void* other) {
    const CLobbyServer* const mine = AsServer(self);
    const CLobbyServer* const theirs = static_cast<const CLobbyServer*>(other);
    const int first = CompareStrings(mine->first, theirs->first);
    if (first != 0) {
        return first < 0 ? 1 : 0;
    }
    return CompareStrings(mine->second, theirs->second) < 0 ? 1 : 0;
}

}  // namespace

S3RE_TEST(LobbyServer_MatchOriginal) {
    Compare(ctx,
            {&LobbyClient_CLobbyServer_Construct, &LobbyClient_CLobbyServer_ConstructFrom,
             reinterpret_cast<LobbyServerGetFn>(&LobbyClient_CLobbyServer_GetSecond), test::AnyFunction(&LobbyClient_CLobbyServer_Less)},
            20000);
    CompareDestroy(ctx, test::AnyFunction(&LobbyClient_CLobbyServer_Destroy), 3000);
}

S3RE_TEST(LobbyServer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe,
            {&LobbyClient_CLobbyServer_Construct, &LobbyClient_CLobbyServer_ConstructFrom,
             reinterpret_cast<LobbyServerGetFn>(&LobbyClient_CLobbyServer_GetSecond), &WrongLess},
            2000);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareDestroy(probe2, test::AnyFunction(&WrongDestroy), 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
