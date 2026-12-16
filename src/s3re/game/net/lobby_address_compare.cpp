// The lobby's comparisons of addresses and server records (Dirk\Lobby.cpp),
// used by the Watcom containers that keep them sorted or look them up.
//
// The string comparisons are std::string::compare inlined: memcmp of the
// common length (unsigned bytes; the other string's buffer is the static
// empty text 0x6553a0 when it has none), then the shorter string is the
// smaller one. "Has a host name" is compare(0, len, "") != 0 (0x40a140
// with the empty text 0x7a7868; the compiler's inlined variant for a null
// text is dead code), i.e. a host name that is not empty.
//
// CServerData::operator== (0x005e1cb0) (const CServerData& other) ret 4:
//   the strings at +0 and +0x10 both equal (same text and length). EAX =
//   1 or 0.
// CSocketAddress::operator== (0x005ed220) (const CSocketAddress& other)
//   ret 4: when either address has a host name (+0x14): EAX's low byte =
//   this host name < the other's (the original's code; not an equality
//   test), the upper bytes left from the comparison (0xFFFFFF01 when less,
//   else 0); otherwise family (+4), port (+6) and address (+8) all equal:
//   EAX = 1 or 0.
// CSocketAddress::operator< (0x005ed3e0) (const CSocketAddress& other) ret
//   4: host names as in operator==; otherwise the address (+8, unsigned,
//   network byte order as stored), ties broken by the port (+6, unsigned):
//   EAX = 1 or 0.

#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareChars(const String* self, void* edx, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uint32_t kLessLowByte = 0xFFFFFF01;   // EAX after "less" in the host-name branch

#pragma pack(push, 1)
struct CServerData {
    String first;   // +0x00
    String second;  // +0x10
};
static_assert(sizeof(CServerData) == 0x20);

using lobby::SocketAddress;

#pragma pack(pop)

// The inlined std::string::compare(other): <0, 0 or >0 (as -1, 0, 1).
int CompareStrings(const String& self, const String& other) {
    const char* const otherText = other.ptr != nullptr ? other.ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const std::uint32_t common = std::min(self.len, other.len);
    if (common != 0) {
        const int bytes = std::memcmp(self.ptr, otherText, common);
        if (bytes != 0) {
            return bytes < 0 ? -1 : 1;
        }
    }
    if (self.len < other.len) {
        return -1;
    }
    return self.len != other.len ? 1 : 0;
}

bool SameString(const String& self, const String& other) {
    return CompareStrings(self, other) == 0;
}

bool HasHostName(const SocketAddress& address) {
    const char* const empty = texts::kEmpty.c_str();
    return msvc6::String_CompareChars(&address.host, nullptr, 0, address.host.len, empty,
                                      static_cast<std::uint32_t>(std::strlen(empty))) != 0;
}

// The host-name branch's EAX: "this < other" in the low byte, the
// comparison's upper bytes above it.
std::uint32_t HostNameLess(const SocketAddress& self, const SocketAddress& other) {
    return CompareStrings(self.host, other.host) < 0 ? kLessLowByte : 0;
}

}  // namespace

std::uint32_t __fastcall Lobby_CServerData_Equal(const void* self, void* edx, const void* other);
std::uint32_t __fastcall Lobby_CSocketAddress_Equal(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);
std::uint32_t __fastcall Lobby_CSocketAddress_Less(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);

using CompareFn = std::uint32_t(__fastcall*)(const void*, void*, const void*);

S3RE_HOOK(0x005e1cb0, Lobby_CServerData_Equal, CompareFn, Original_Lobby_CServerData_Equal, Lobby_CServerData_Equal);
S3RE_HOOK(0x005ed220, Lobby_CSocketAddress_Equal, decltype(&Lobby_CSocketAddress_Equal), Original_Lobby_CSocketAddress_Equal,
          Lobby_CSocketAddress_Equal);
S3RE_HOOK(0x005ed3e0, Lobby_CSocketAddress_Less, decltype(&Lobby_CSocketAddress_Less), Original_Lobby_CSocketAddress_Less,
          Lobby_CSocketAddress_Less);

// Purpose: Tells whether two entries of the lobby's server list are the
// same (both strings, probably name and address, equal).
std::uint32_t __fastcall Lobby_CServerData_Equal(const void* self, void* /*edx*/, const void* other) {
    const auto& a = *static_cast<const CServerData*>(self);
    const auto& b = *static_cast<const CServerData*>(other);
    return SameString(a.first, b.first) && SameString(a.second, b.second) ? 1 : 0;
}

// Purpose: Tells whether two lobby network addresses are the same (used to
// find a player's or server's address in the lobby's lists). Unresolved
// addresses (with a host name) are compared by name, with the original's
// "less than" instead of "equal".
std::uint32_t __fastcall Lobby_CSocketAddress_Equal(lobby::SocketAddress* self, void* /*edx*/, const s3re::game::lobby::SocketAddress* other) {
    const auto& a = *reinterpret_cast<const SocketAddress*>(self);
    const auto& b = *other;
    if (HasHostName(a) || HasHostName(b)) {
        return HostNameLess(a, b);
    }
    return a.family == b.family && a.port == b.port && a.address == b.address ? 1 : 0;
}

// Purpose: The order of lobby network addresses in the lobby's sorted
// address lists: by host name when unresolved, else by IP address, then
// port.
std::uint32_t __fastcall Lobby_CSocketAddress_Less(lobby::SocketAddress* self, void* /*edx*/, const s3re::game::lobby::SocketAddress* other) {
    const auto& a = *reinterpret_cast<const SocketAddress*>(self);
    const auto& b = *other;
    if (HasHostName(a) || HasHostName(b)) {
        return HostNameLess(a, b);
    }
    if (a.address != b.address) {
        return a.address < b.address ? 1 : 0;
    }
    return a.port < b.port ? 1 : 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random records with strings from a small alphabet (often equal or
// prefixes of each other, sometimes empty or without a buffer) and
// addresses from a few values; EAX compared for both argument orders.
// ---------------------------------------------------------------------------

namespace {

constexpr char kTexts[][8] = {"", "a", "ab", "abc", "b", "ba", "abd", "\x80x"};

void SetText(test::Context& ctx, String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);  // no buffer
    if (ctx.rng().Chance(1, 5)) {
        return;
    }
    const char* text = kTexts[ctx.rng().Below(sizeof(kTexts) / sizeof(kTexts[0]))];
    msvc6::String_AssignChars(s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

void Free(String* s) {
    msvc6::String_Tidy(s, nullptr, 1);
}

void MakeAddress(test::Context& ctx, SocketAddress* address) {
    ctx.rng().Fill(address, sizeof(*address));
    address->family = static_cast<std::uint16_t>(ctx.rng().Below(3));
    address->port = static_cast<std::uint16_t>(ctx.rng().Chance(1, 4) ? ctx.rng().Next32() : ctx.rng().Below(3));
    address->address = ctx.rng().Chance(1, 3) ? ctx.rng().Next32() : 0x7F000000u + ctx.rng().Below(3);
    SetText(ctx, &address->host);
    if (ctx.rng().Chance(1, 2)) {
        Free(&address->host);
        address->host.allocator = 0;
        msvc6::String_Tidy(&address->host, nullptr, 0);
    }
}

int Compare(test::Context& ctx, CompareFn serverEqual, CompareFn addressEqual, CompareFn addressLess, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        CServerData sa{}, sb{};
        SetText(ctx, &sa.first);
        SetText(ctx, &sa.second);
        SetText(ctx, &sb.first);
        SetText(ctx, &sb.second);
        SocketAddress aa{}, ab{};
        MakeAddress(ctx, &aa);
        MakeAddress(ctx, &ab);
        bool same = true;
        for (int order = 0; order < 2; ++order) {
            const void* s1 = order == 0 ? &sa : &sb;
            const void* s2 = order == 0 ? &sb : &sa;
            SocketAddress* a1 = order == 0 ? &aa : &ab;
            SocketAddress* a2 = order == 0 ? &ab : &aa;
            same &= S3RE_EXPECT_EQ(Original_Lobby_CServerData_Equal(s1, nullptr, s2), serverEqual(s1, nullptr, s2));
            same &= S3RE_EXPECT_EQ(Original_Lobby_CServerData_Equal(s1, nullptr, s1), serverEqual(s1, nullptr, s1));
            same &= S3RE_EXPECT_EQ(Original_Lobby_CSocketAddress_Equal(reinterpret_cast<lobby::SocketAddress*>(a1), nullptr, a2), addressEqual(a1, nullptr, a2));
            same &= S3RE_EXPECT_EQ(Original_Lobby_CSocketAddress_Equal(reinterpret_cast<lobby::SocketAddress*>(a1), nullptr, a1), addressEqual(a1, nullptr, a1));
            same &= S3RE_EXPECT_EQ(Original_Lobby_CSocketAddress_Less(reinterpret_cast<lobby::SocketAddress*>(a1), nullptr, a2), addressLess(a1, nullptr, a2));
        }
        Free(&sa.first);
        Free(&sa.second);
        Free(&sb.first);
        Free(&sb.second);
        Free(&aa.host);
        Free(&ab.host);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: a real equality test for host names.
std::uint32_t __fastcall WrongAddressEqual(const void* self, void*, const void* other) {
    const auto& a = *static_cast<const SocketAddress*>(self);
    const auto& b = *static_cast<const SocketAddress*>(other);
    if (HasHostName(a) || HasHostName(b)) {
        return SameString(a.host, b.host) ? 1 : 0;
    }
    return a.family == b.family && a.port == b.port && a.address == b.address ? 1 : 0;
}

// Wrong: ties not broken by the port.
std::uint32_t __fastcall WrongAddressLess(const void* self, void*, const void* other) {
    const auto& a = *static_cast<const SocketAddress*>(self);
    const auto& b = *static_cast<const SocketAddress*>(other);
    if (HasHostName(a) || HasHostName(b)) {
        return HostNameLess(a, b);
    }
    return a.address < b.address ? 1 : 0;
}

// Wrong: only the first string compared.
std::uint32_t __fastcall WrongServerEqual(const void* self, void*, const void* other) {
    return SameString(static_cast<const CServerData*>(self)->first, static_cast<const CServerData*>(other)->first)
               ? 1
               : 0;
}

}  // namespace

S3RE_TEST(LobbyAddressCompare_MatchOriginal) {
    Compare(ctx, &Lobby_CServerData_Equal, reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Equal), reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Less), 4000);
}

S3RE_TEST(LobbyAddressCompare_ComparisonDetectsWrongImplementation) {
    const CompareFn wrongs[3][3] = {
        {&WrongServerEqual, reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Equal), reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Less)},
        {&Lobby_CServerData_Equal, &WrongAddressEqual, reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Less)},
        {&Lobby_CServerData_Equal, reinterpret_cast<CompareFn>(&Lobby_CSocketAddress_Equal), &WrongAddressLess},
    };
    for (const auto& wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(Compare(probe, wrong[0], wrong[1], wrong[2], 500) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
