// CMenuSharedData::RequestCreateSessionTCP (0x00467c80, Dirk\MenuShared.cpp;
// was Menu_sub_467c80; r18-part3). thiscall (gameName, playerName) ret 8;
// the other host path of CGameSetupDialog::OnOk 0x488300.
//
//   Lock 0x467290; builds a std::string from "" (texts::kEmpty) the way the
//   inlined string(const char*) does it: the by-value argument string
//   _Tidy(false) 0x402170; a temporary _Tidy(false) and assign(ptr, n)
//   0x4021c0 with strlen; a second temporary _Tidy(false), assign(temp, 0,
//   -1) 0x401d60; the argument assign(second, 0, npos) 0x401d60; the second
//   _Tidy(true); the first destroyed inline (the reference count byte before
//   its characters: 0 or 0xff -> operator delete 0x61e4ef of the block, else
//   decremented; then ptr, len, res 0). All three strings take their
//   allocator byte from the low byte of playerName (the compiler reads an
//   uninitialized allocator from that stack slot).
//   Then a local CTCPConnectionShortcut constructed from that string (ctor
//   0x5bacb0, the string by value, ret 0x10), the shared data's current
//   shortcut +0x7c assigned from the ctor's EAX (operator= 0x5ba9c0), the
//   local destroyed (0x5ba7b0), RequestCreateSession(gameName, playerName)
//   0x467900, Unlock 0x4672b0. EAX: Unlock's.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the by-value string's first dword holds the allocator byte plus three
// uninitialized stack bytes in the original; ours are 0. The constructor
// never reads them (the allocator is empty). The test masks them.

#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CMenuSharedData_Lock(::s3re::game::MenuSharedData*,
                                              void*);  // game/net/menu_shared_data.cpp
void* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    void* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
void* __fastcall DirectX_CConnectionShortcut_Assign(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* other);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall DirectX_CConnectionShortcut_Destroy(void* self,
                                                             void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall CMenuSharedData_RequestCreateSession(
    std::uintptr_t self, void*, const ::s3re::msvc6::String* gameName,
    const ::s3re::msvc6::String* password);  // game/net/menu_shared_requests.cpp
std::uint32_t __fastcall CMenuSharedData_Unlock(::s3re::game::MenuSharedData*,
                                                void*);  // game/net/menu_shared_data.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLock = 0x00467290;                 // CMenuSharedData::Lock
constexpr std::uintptr_t kUnlock = 0x004672b0;               // CMenuSharedData::Unlock
constexpr std::uintptr_t kRequestCreateSession = 0x00467900;  // CMenuSharedData::RequestCreateSession
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;  // DirectX::CTCPConnectionShortcut(string)
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;        // DirectX::CConnectionShortcut::operator=
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;       // ~CConnectionShortcut
constexpr std::uintptr_t kStringTidy = 0x00402170;            // std::string::_Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;     // std::string::assign(ptr, n)
constexpr std::uintptr_t kStringAssign = 0x00401d60;          // std::string::assign(x, pos, n)

constexpr std::uint32_t kCurrentShortcut = 0x7c;  // CMenuSharedData: the current connection shortcut
constexpr std::uint32_t kShortcutBytes = 0x40;    // a CConnectionShortcut (local)
constexpr std::uint8_t kSharedRefMax = 0xff;      // reference count byte: shared for ever

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

// An empty string object as the compiler lays it out before _Tidy.
msvc6::String NewString(std::uint8_t allocator) {
    msvc6::String s{};
    s.allocator = allocator;
    return s;
}

// The inlined ~string of the first temporary (0x467d6c..0x467d99).
void DestroyInline(msvc6::String& s) {
    if (s.ptr != nullptr) {
        auto* const count = reinterpret_cast<std::uint8_t*>(s.ptr) - 1;
        if (*count == 0 || *count == kSharedRefMax) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    s.ptr = nullptr;
    s.len = 0;
    s.res = 0;
}

}  // namespace

using RequestCreateSessionTcpFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t gameName,
                                                             std::uint32_t playerName);

std::uint32_t __fastcall CMenuSharedData_RequestCreateSessionTCP(std::uint32_t self, void* edx, std::uint32_t gameName,
                                                                 std::uint32_t playerName);

S3RE_HOOK(0x00467c80, CMenuSharedData_RequestCreateSessionTCP, RequestCreateSessionTcpFn,
          Original_CMenuSharedData_RequestCreateSessionTCP, CMenuSharedData_RequestCreateSessionTCP);

namespace {

std::uint32_t RequestCreateSessionTcp(std::uint32_t self, std::uint32_t gameName, std::uint32_t playerName,
                                      std::uint8_t allocator) {
    S3RE_CALL(kLock, CMenuSharedData_Lock)(reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self)),
                                           nullptr);
    // 0x467ca2: string(""), built into the by-value argument.
    msvc6::String name = NewString(allocator);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&name), nullptr, 0);
    msvc6::String chars = NewString(allocator);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&chars), nullptr, 0);
    const char* const empty = texts::kEmpty.c_str();
    S3RE_CALL(kStringAssignChars, msvc6::String_AssignChars)(reinterpret_cast<msvc6::String*>(&chars), nullptr,
                                                             reinterpret_cast<const char*>(empty),
                                                             static_cast<std::uint32_t>(std::strlen(empty)));
    msvc6::String copy = NewString(allocator);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&copy), nullptr, 0);
    S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(&copy), nullptr,
                                                         reinterpret_cast<const msvc6::String*>(&chars), 0,
                                                         0xffffffffu);
    S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(&name), nullptr,
                                                         reinterpret_cast<const msvc6::String*>(&copy), 0,
                                                         g_stringNpos.get());
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&copy), nullptr, 1);
    DestroyInline(chars);
    // 0x467d9d: the shortcut made current.
    alignas(4) std::uint8_t shortcut[kShortcutBytes] = {};
    const std::uint32_t made =
        Word(S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(shortcut, nullptr, name));
    S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + kCurrentShortcut)), nullptr,
        reinterpret_cast<const framework::CConnectionShortcut*>(static_cast<std::uintptr_t>(made)));
    S3RE_CALL(kShortcutDestroy, DirectX_CConnectionShortcut_Destroy)(shortcut, nullptr);
    S3RE_CALL(kRequestCreateSession, CMenuSharedData_RequestCreateSession)(
        self, nullptr, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(gameName)),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(playerName)));
    return S3RE_CALL(kUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(self)), nullptr);
}

}  // namespace

// Purpose: Hosts a new multiplayer game over TCP/IP: makes a TCP connection
// shortcut (no address: this machine) the current one, then requests the
// session as for the other connection types.
std::uint32_t __fastcall CMenuSharedData_RequestCreateSessionTCP(std::uint32_t self, void*, std::uint32_t gameName,
                                                                 std::uint32_t playerName) {
    return RequestCreateSessionTcp(self, gameName, playerName, static_cast<std::uint8_t>(playerName & 0xff));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

// The CTCPConnectionShortcut constructor: records the string argument with
// its three uninitialized padding bytes masked (see the known difference).
std::uint32_t __fastcall TcpShortcutStub(std::uint32_t self, void*, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3) {
    const std::uint32_t values[5] = {a0 & 0xff, a1, a2, a3, 0};
    return kit::Record(static_cast<std::uint32_t>(kTcpShortcutConstruct), self, values, 4, false);
}

int CompareAll(test::Context& ctx, RequestCreateSessionTcpFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kLock, 0>()
        .This<kUnlock, 0>()
        .This<kRequestCreateSession, 2>()
        .ThisOut<kShortcutAssign, 1>()
        .This<kShortcutDestroy, 0>();
    test::ScopedJump tcp(kTcpShortcutConstruct, reinterpret_cast<const void*>(&TcpShortcutStub));
    const auto args = [](std::uintptr_t base, test::Rng& r, std::uint32_t& game, std::uint32_t& player) {
        game = r.Chance(1, 2) ? static_cast<std::uint32_t>(base + 0x3000 + r.Below(0x100)) : r.Next32();
        player = r.Chance(1, 2) ? static_cast<std::uint32_t>(base + 0x3200 + r.Below(0x100)) : r.Next32();
    };
    kit::Compare(
        ctx, "RequestCreateSessionTCP", cases, [](test::Rng&, std::uint8_t*) {},
        [&](std::uintptr_t base, test::Rng& r) {
            std::uint32_t game = 0, player = 0;
            args(base, r, game, player);
            return Original_CMenuSharedData_RequestCreateSessionTCP(static_cast<std::uint32_t>(base + kThis), nullptr,
                                                                    game, player);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            std::uint32_t game = 0, player = 0;
            args(base, r, game, player);
            return ours(static_cast<std::uint32_t>(base + kThis), nullptr, game, player);
        });
    return ctx.failures() - before;
}

// Wrong: the session is requested before the shortcut is made current.
std::uint32_t __fastcall WrongOrder(std::uint32_t self, void*, std::uint32_t gameName, std::uint32_t playerName) {
    Call0(kLock, self);
    msvc6::String name = NewString(static_cast<std::uint8_t>(playerName & 0xff));
    Call1(kStringTidy, Word(&name), 0);
    S3RE_CALL(kRequestCreateSession, CMenuSharedData_RequestCreateSession)(
        self, nullptr, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(gameName)),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(playerName)));
    alignas(4) std::uint8_t shortcut[kShortcutBytes] = {};
    const std::uint32_t made =
        Word(S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(shortcut, nullptr, name));
    Call1(kShortcutAssign, self + kCurrentShortcut, made);
    Call0(kShortcutDestroy, Word(shortcut));
    return Call0(kUnlock, self);
}

// Wrong: the allocator byte comes from gameName.
std::uint32_t __fastcall WrongAllocator(std::uint32_t self, void*, std::uint32_t gameName, std::uint32_t playerName) {
    return RequestCreateSessionTcp(self, gameName, playerName, static_cast<std::uint8_t>(gameName & 0xff));
}

}  // namespace

S3RE_TEST(MenuSharedCreateTcp_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CMenuSharedData_RequestCreateSessionTCP, 500), 0);
}

S3RE_TEST(MenuSharedCreateTcp_ComparisonDetectsWrongImplementation) {
    for (RequestCreateSessionTcpFn wrong : {&WrongOrder, &WrongAllocator}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareAll(probe, wrong, 500) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
