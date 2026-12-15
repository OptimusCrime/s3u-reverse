// LobbyClient::CGroup::GetAddressText (0x005db390, was Lobby_sub_5db390;
// Dirk\lobbyclient.cpp; layout lobby::Group in lobby_client_layout.h).
// thiscall (std::string* result) ret 4; the name is ours:
//   a local string from the entry's address (+0x30, a Lobby::CSocketAddress)
//   as text without the port (0x5ecee0 (&local, 0), ret 8); the result made
//   empty (allocator byte: the low byte of `result`, from its stack slot)
//   and assigned (0x401d60 (local, 0, -1)); the local destroyed inline
//   (erase(0, npos) with _Split, _Tidy(true)). EAX = result. Unwinding
//   (0x64b8a7): the local's _Tidy_free 0x401d20 when the copy throws.
// Its only caller is CMenuSharedData::RequestJoinLobbyGame (0x467e00).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    void* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
}  // namespace s3re::game

namespace s3re::game::lobby {

using msvc6::String;

using GroupAddressTextFn = String*(__fastcall*)(Group* self, void* edx, String* result);
String* __fastcall LobbyClient_CGroup_GetAddressText(Group* self, void* edx, String* result);
S3RE_HOOK(0x005db390, LobbyClient_CGroup_GetAddressText, GroupAddressTextFn, Original_LobbyClient_CGroup_GetAddressText,
          LobbyClient_CGroup_GetAddressText);

namespace {

constexpr std::uintptr_t kAddressText = 0x005ecee0;  // CSocketAddress: the address as text (result, withPort)
constexpr std::uintptr_t kTidyFree = 0x00401d20;     // std::string::_Tidy(true), out of line
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the copy passes a literal -1

void CopyText(String* result, String* local) {
    __try {
        result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        msvc6::String_AssignSubstr(result, nullptr, local, 0, kLiteralNpos);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kTidyFree, msvc6::String_TidyFree)(local, nullptr);
        }
    }
}

}  // namespace

// Purpose: the lobby group's host address as text (dotted IP, no port),
// probably for joining its game.
String* __fastcall LobbyClient_CGroup_GetAddressText(Group* self, void* /*edx*/, String* result) {
    String local;
    S3RE_CALL(kAddressText, Lobby_CSocketAddress_GetText)(self->record30, nullptr, &local, 0);
    CopyText(result, &local);
    msvc6::detail::Erase(&local, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&local);
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test: a CGroup-sized buffer of random bytes whose entry address has an
// empty host name (no lookup) and a random family/port/IPv4 address; the
// result a random-filled string slot inside a buffer. The address-to-text
// call and the string calls are real. Compared: EAX (relative), the result
// string (allocator byte, contents), all other bytes of both buffers.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kHostName = 0x14;  // the address's host name string

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> text;
    std::vector<std::uint8_t> group;
    std::vector<std::uint8_t> around;
};

Run RunOne(GroupAddressTextFn fn, const std::vector<std::uint8_t>& group, const std::vector<std::uint8_t>& around,
           std::uint32_t resultAt) {
    Run run;
    static std::vector<std::uint8_t> g;
    static std::vector<std::uint8_t> a;
    g = group;
    a = around;
    auto* const self = reinterpret_cast<Group*>(g.data());
    auto* const result = reinterpret_cast<String*>(a.data() + resultAt);
    run.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(self, nullptr, result)) -
                                         reinterpret_cast<std::uintptr_t>(result));
    run.text = {result->allocator, result->len, result->res, result->ptr != nullptr ? 1u : 0u};
    if (result->ptr != nullptr) {
        run.text.push_back(static_cast<std::uint8_t>(result->ptr[-1]));
        for (std::uint32_t i = 0; i <= result->len && i < 64; ++i) {
            run.text.push_back(static_cast<std::uint8_t>(result->ptr[i]));
        }
        msvc6::GameOperatorDelete(result->ptr - 1);
    }
    std::memset(result, 0, sizeof(String));
    run.group = g;
    run.around = a;
    return run;
}

bool Compare(test::Context& ctx, GroupAddressTextFn fn, int cases) {
    std::vector<std::uint8_t> group(sizeof(Group));
    std::vector<std::uint8_t> around(0x40);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(group.data(), group.size());
        rng.Fill(around.data(), around.size());
        auto* const host = reinterpret_cast<String*>(group.data() + offsetof(Group, record30) + kHostName);
        host->ptr = nullptr;
        host->len = 0;
        host->res = 0;
        const std::uint32_t resultAt = 4 + rng.Below(0x20);
        const Run a = RunOne(Original_LobbyClient_CGroup_GetAddressText, group, around, resultAt);
        const Run b = RunOne(fn, group, around, resultAt);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.text == b.text);
        same &= S3RE_EXPECT(a.group == b.group);
        same &= S3RE_EXPECT(a.around == b.around);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (result at %u)", n, resultAt);
            return false;
        }
    }
    return true;
}

// Wrong: the result's allocator byte from the group.
String* __fastcall WrongAddressText(Group* self, void* edx, String* result) {
    String* const eax = LobbyClient_CGroup_GetAddressText(self, edx, result);
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self));
    return eax;
}

}  // namespace

S3RE_TEST(LobbyGroupAddressText_MatchOriginal) {
    Compare(ctx, &LobbyClient_CGroup_GetAddressText, 2000);
}

S3RE_TEST(LobbyGroupAddressText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongAddressText, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::lobby
