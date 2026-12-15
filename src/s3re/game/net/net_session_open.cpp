// CNetSession: creating or joining a DirectPlay session (Dirk\Net.cpp,
// wip/net-r16). thiscall; CNetSession is a DirectX::CGameNetSession (a
// CDirectPlay: +0xc the DirectPlay interface version).
//
// CNetSession::OpenGame (0x0046ff80; was Net_sub_46ff80; callers
//   Menus::CNetThread::OpenSession 0x4605f0 and Menu_sub_4611e0):
//   (CRunningSession* session, const string* name, const string* password,
//   bool private) ret 0x10: a zeroed DPCAPS (dwSize 0x28) filled by
//   CDirectPlay::DPGetCaps(caps, 1) 0x5c0a20; a zeroed DPSESSIONDESC2:
//   dwSize 0x50, flags DPSESSION_MIGRATEHOST | KEEPALIVE (0x44), the
//   game's application GUID (0x6970f8), max players =
//   GameSettings::HumanPlayerCount 0x435ac0, the name and password (their
//   buffers, or the empty string 0x6553a0), user data: the build info
//   (0x7a8000, two dwords), the version (0x6970f0) and
//   GameSettings::RandomRaceAmazons 0x437450 (AL) as 0 / 1. With
//   interface version 4 or more (signed) and without DPCAPS_GUARANTEED
//   SUPPORTED (0x40): DPSESSION_DIRECTPLAYPROTOCOL (0x2000); private:
//   DPSESSION_PRIVATE (0x200). Without a session: CGameNetSession::Open(
//   desc, DPOPEN_CREATE) 0x5bb840; with one: its instance GUID
//   (CRunningSession::GetInstance 0x5bb200) and Open(desc, DPOPEN_JOIN).
//   EAX: Open's.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetCaps(void* self, void*, std::uint32_t a,
                                                       std::uint32_t b);  // game/framework/directx_play.cpp
std::uint32_t __fastcall GameSettings_HumanPlayerCount(::s3re::game::GameSettings* self,
                                                       void*);  // game/ui/game_settings_counts.cpp
std::uint8_t __fastcall GameSettings_RandomRaceAmazons(const ::s3re::game::GameSettings* self,
                                                       void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_Open(
    void* self, void*, std::uint32_t desc, std::uint32_t flags);  // game/framework/directx_netsession_game.cpp
const void* __fastcall DirectX_CRunningSession_GetInstance(void* self,
                                                           void*);  // game/framework/directx_netsession.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGetCaps = 0x005c0a20;           // DirectX::CDirectPlay::DPGetCaps (ours)
constexpr std::uintptr_t kHumanPlayerCount = 0x00435ac0;  // GameSettings::HumanPlayerCount (ours)
constexpr std::uintptr_t kRandomRaceAmazons = 0x00437450;  // GameSettings::RandomRaceAmazons (ours; AL)
constexpr std::uintptr_t kGetInstance = 0x005bb200;       // DirectX::CRunningSession::GetInstance (ours)
constexpr std::uintptr_t kOpen = 0x005bb840;              // DirectX::CGameNetSession::Open (ours)

constexpr std::uint32_t kCapsBytes = 0x28;
constexpr std::uint32_t kDescBytes = 0x50;
constexpr std::uint32_t kGetCapsFlags = 1;
constexpr std::uint32_t kCapsGuaranteedSupported = 0x40;      // DPCAPS_GUARANTEEDSUPPORTED
constexpr std::uint32_t kSessionMigrateHost = 0x04;           // DPSESSION_MIGRATEHOST
constexpr std::uint32_t kSessionKeepAlive = 0x40;             // DPSESSION_KEEPALIVE
constexpr std::uint32_t kSessionPrivate = 0x200;              // DPSESSION_PRIVATE
constexpr std::uint32_t kSessionDirectPlayProtocol = 0x2000;  // DPSESSION_DIRECTPLAYPROTOCOL
constexpr std::uint32_t kOpenJoin = 1;                        // DPOPEN_JOIN
constexpr std::uint32_t kOpenCreate = 2;                      // DPOPEN_CREATE
constexpr std::int32_t kProtocolVersion = 4;                  // IDirectPlay4

#pragma pack(push, 1)
struct DpCaps {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t rest[8];
};
struct DpSessionDesc2 {  // DPSESSIONDESC2
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t instance[4];     // +0x08 guidInstance
    std::uint32_t application[4];  // +0x18 guidApplication
    std::uint32_t max_players;     // +0x28
    std::uint32_t current_players;
    std::uint32_t name;            // +0x30 lpszSessionNameA
    std::uint32_t password;        // +0x34 lpszPasswordA
    std::uint32_t reserved[2];
    std::uint32_t user[4];         // +0x40 dwUser1..4
};
#pragma pack(pop)
static_assert(sizeof(DpCaps) == kCapsBytes);
static_assert(sizeof(DpSessionDesc2) == kDescBytes);
static_assert(offsetof(DpSessionDesc2, max_players) == 0x28);
static_assert(offsetof(DpSessionDesc2, user) == 0x40);

struct NetSessionView {
    std::uint8_t unk000[0x0c];
    std::int32_t version;  // +0x0c the DirectPlay interface version (CDirectPlay)
};

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// c_str() of a std::string: its buffer, or the static empty string.
std::uint32_t TextOf(const msvc6::String* text) {
    return text->ptr != nullptr ? Word(text->ptr) : g_stringNullBuffer.address();
}

}  // namespace

using OpenGameFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);
std::uint32_t __fastcall CNetSession_OpenGame(std::uint32_t self, void* edx, std::uint32_t session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate);

S3RE_HOOK(0x0046ff80, CNetSession_OpenGame, OpenGameFn, Original_CNetSession_OpenGame, CNetSession_OpenGame);

// Purpose: Creates the game's DirectPlay session (as the host) or joins a
// listed one, with the game's application GUID, name, password and version.
std::uint32_t __fastcall CNetSession_OpenGame(std::uint32_t self, void*, std::uint32_t session,
                                              const msvc6::String* name, const msvc6::String* password,
                                              std::uint32_t isPrivate) {
    DpCaps caps{};
    caps.size = kCapsBytes;
    S3RE_CALL(kGetCaps, DirectX_CDirectPlay_DPGetCaps)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)),
                                                       nullptr, Word(&caps), kGetCapsFlags);
    DpSessionDesc2 desc{};
    desc.size = kDescBytes;
    desc.flags = kSessionMigrateHost | kSessionKeepAlive;
    std::memcpy(desc.application, &g_applicationGuid.get(), sizeof(desc.application));
    desc.max_players = S3RE_CALL(kHumanPlayerCount, GameSettings_HumanPlayerCount)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr);
    desc.name = TextOf(name);
    desc.password = TextOf(password);
    desc.user[0] = g_buildInfo.get()[0];
    desc.user[1] = g_buildInfo.get()[1];
    desc.user[2] = static_cast<std::uint32_t>(g_versionNumber.get());
    desc.user[3] =
        (static_cast<std::uint32_t>(S3RE_CALL(kRandomRaceAmazons, GameSettings_RandomRaceAmazons)(
             reinterpret_cast<const GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())),
             nullptr)) &
         0xff) != 0
            ? 1
            : 0;
    const auto* const netSession = reinterpret_cast<const NetSessionView*>(static_cast<std::uintptr_t>(self));
    if (netSession->version >= kProtocolVersion && (caps.flags & kCapsGuaranteedSupported) == 0) {
        desc.flags |= kSessionDirectPlayProtocol;
    }
    if ((isPrivate & 0xff) != 0) {
        desc.flags |= kSessionPrivate;
    }
    if (session == 0) {
        return S3RE_CALL(kOpen, DirectX_CGameNetSession_Open)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Word(&desc), kOpenCreate);
    }
    const auto* const instance = reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(Word(S3RE_CALL(kGetInstance, DirectX_CRunningSession_GetInstance)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(session)), nullptr))));
    std::memcpy(desc.instance, instance, sizeof(desc.instance));
    return S3RE_CALL(kOpen, DirectX_CGameNetSession_Open)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Word(&desc), kOpenJoin);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kName = 0x2000;      // the name string (its buffer at 0x2100)
constexpr std::size_t kPassword = 0x2010;  // the password string (its buffer at 0x2140)
constexpr std::size_t kSession = 0x2200;   // the running session
constexpr std::size_t kGuid = 0x2300;      // GetInstance's GUID

std::uint32_t Hash(const std::uint8_t* bytes, std::uint32_t count, std::uint32_t seed) {
    std::uint32_t hash = 0x811c9dc5u ^ seed;
    for (std::uint32_t i = 0; i < count; ++i) {
        hash = (hash ^ bytes[i]) * 16777619u;
    }
    return hash;
}

// GetCaps writes random flags into the caps; Open's EAX is a hash of the
// whole session description (its pointers are buffer or image addresses,
// the same in both runs); GetInstance returns the buffer's GUID.
std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0];
    switch (call.callee) {
    case kGetCaps: {
        auto* const caps = reinterpret_cast<DpCaps*>(static_cast<std::uintptr_t>(raw[0]));
        caps->flags = *reinterpret_cast<const std::uint32_t*>(kit::Current().base + 0x2400);
        return h;
    }
    case kOpen:
        return Hash(reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(raw[0])), kDescBytes, raw[1]);
    case kGetInstance:
        return static_cast<std::uint32_t>(kit::Current().base + kGuid);
    case kRandomRaceAmazons:
        return *reinterpret_cast<const std::uint32_t*>(kit::Current().base + 0x2404);
    default:
        return h;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kThis + 0x0c, static_cast<std::uint32_t>(r.Range(2, 6)));
    for (const std::size_t at : {kName, kPassword}) {
        if (r.Chance(1, 3)) {
            kit::Put(b, at + 4, 0);
        } else {
            kit::Link(b, at + 4, at == kName ? 0x2100 : 0x2140);
        }
    }
    kit::Put(b, 0x2400, r.Chance(1, 2) ? 0x40 : r.Next32());
}

int Compare(test::Context& ctx, OpenGameFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kGetCaps, 2>().This<kHumanPlayerCount, 0>().This<kRandomRaceAmazons, 0>().This<kGetInstance, 0>().This<kOpen, 2>();
    const auto call = [](OpenGameFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t session = r.Chance(1, 2) ? 0 : static_cast<std::uint32_t>(base + kSession);
        return fn(static_cast<std::uint32_t>(base + kThis), nullptr, session,
                  reinterpret_cast<const msvc6::String*>(base + kName),
                  reinterpret_cast<const msvc6::String*>(base + kPassword), r.Chance(1, 2) ? 0 : r.Next32());
    };
    kit::Compare(
        ctx, "OpenGame", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(Original_CNetSession_OpenGame, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, 0xffffffffu, &Effects);
    return ctx.failures() - before;
}

// Wrong: the protocol flag without the version check.
std::uint32_t __fastcall WrongOpenGame(std::uint32_t self, void* edx, std::uint32_t session,
                                       const msvc6::String* name, const msvc6::String* password,
                                       std::uint32_t isPrivate) {
    auto* const view = reinterpret_cast<NetSessionView*>(static_cast<std::uintptr_t>(self));
    const std::int32_t version = view->version;
    view->version = kProtocolVersion;
    const std::uint32_t result = CNetSession_OpenGame(self, edx, session, name, password, isPrivate);
    view->version = version;
    return result;
}

}  // namespace

S3RE_TEST(NetSessionOpen_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetSession_OpenGame, 4000), 0);
}

S3RE_TEST(NetSessionOpen_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOpenGame, 4000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
