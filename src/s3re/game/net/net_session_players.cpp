// CNetSession::OnDeletePlayer (0x00470980, vtable slot 4; was CNetSession::
// vf04; Dirk\Net.cpp, netb-r17): thiscall (player) ret 4, called when a
// player leaves the DirectPlay session (player +8: its DirectPlay id).
//
//   DebugLog "NET: OnDeletePlayer mit Id %x" (id); index = the game
//   settings' index of the id (GameSetup_sub_434ec0, -1: none); inside
//   try { } catch (...) { DebugLog "LOB: GetPlayerFromId.5"; throw; }:
//   CGameNetSession::GetPlayer(id) 0x5bd080. When that is the record at
//   +0xfc: +0xfc = 0 and, unless +0x100 (closed for joining) is set, +0x101
//   = 1. With an index: when GameSettings::HasPlayerId(index) 0x435590 says
//   so (AL), GameSetup_sub_434a00(index, x) where x is that call's EAX with
//   its low byte replaced by the byte +0x100 (the original loads the byte
//   into AL and pushes EAX). Then the base's CGameNetSession::vf04(player)
//   0x5bcad0; the sync dictionary (+0x928): its key slot (+0x78) = id,
//   base_find 0x60bab0; when found: key slot = id again, base_remove
//   0x60be20 and DebugLog "NET: Deleting Del-Sync entry for dpid %x". EAX:
//   base_find's 0, or the id (loaded into EAX for the
//   last DebugLog, a bare `ret` in this build).
//
// The original's catch (...) logs after the inner frames are unwound and
// rethrows; ours the same through msvc6::CatchAllCleanUpRethrow (b2-part4;
// was a __finally, which logged only after the outer filters had run).
// GetPlayer throws only on a DirectPlay error.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::watcom {
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uintptr_t kSettingsPlayerIndex = 0x00434ec0;  // GameSetup_sub_434ec0 (net id -> index; -1)
constexpr std::uintptr_t kGetPlayer = 0x005bd080;            // DirectX::CGameNetSession::GetPlayer (ours)
constexpr std::uintptr_t kHasPlayerId = 0x00435590;          // GameSettings::HasPlayerId (ours; AL)
constexpr std::uintptr_t kSettings434a00 = 0x00434a00;       // GameSetup_sub_434a00(index, closed)
constexpr std::uintptr_t kBaseOnDeletePlayer = 0x005bcad0;   // DirectX::CGameNetSession::vf04
constexpr std::uintptr_t kSkipListFind = 0x0060bab0;         // WCSkipNonTempBase::base_find (ours)
constexpr std::uintptr_t kSkipListRemove = 0x0060be20;       // WCSkipNonTempBase::base_remove (ours)

constexpr std::uint32_t kNoIndex = 0xffffffffu;
constexpr std::size_t kMessageId = 2;  // DPMSG_DESTROYPLAYERORGROUP: the DirectPlay id (+8)

void Log(const GameText& format, std::uint32_t value) {
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(format.c_str(), value);
}

// The catch (...) around GetPlayer: log, then the exception goes on.
framework::CPlayer* GetPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    framework::CPlayer* player = nullptr;
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            player = (self)->GetPlayer(id);
        },
        [] { GameDebugLog(texts::kLobGetPlayerFromId5); });
    return player;
}

}  // namespace

void __fastcall DirectX_CGameNetSession_OnDestroyPlayer(framework::CGameNetSession* self, void* edx,
                                                        const std::uint32_t* message);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall CNetSession_OnDeletePlayer(net::NetSession* self, void* edx, const std::uint32_t* message);
using OnDeletePlayerFn = decltype(&CNetSession_OnDeletePlayer);
std::uint32_t __fastcall CNetSession_OnDeletePlayer(net::NetSession* self, void* edx, const std::uint32_t* message);

S3RE_HOOK(0x00470980, CNetSession_OnDeletePlayer, decltype(&CNetSession_OnDeletePlayer), Original_CNetSession_OnDeletePlayer,
          CNetSession_OnDeletePlayer);

void net::NetSession::OnDestroyPlayer(const std::uint32_t* message) { CNetSession_OnDeletePlayer(this, nullptr, message); }

// Purpose: handles a player leaving the network session: notes it, updates
// the game settings' player slot and drops the player's sync entry.
std::uint32_t __fastcall CNetSession_OnDeletePlayer(net::NetSession* self, void*, const std::uint32_t* message) {
    const std::uint32_t* const leaving = &message[kMessageId];
    Log(texts::kNetOnDeletePlayer, *leaving);
    const std::uint32_t index =
        g_gameSettings->NetIdOfPlayer(*leaving);
    if (GetPlayerGuarded(self, *leaving) == self->remote_player) {
        self->remote_player = nullptr;
        if (self->closed == 0) {
            self->became_host = 1;
        }
    }
    if (index != kNoIndex) {
        const std::uint32_t has =
            g_gameSettings->HasPlayerId(index);
        if ((has & 0xff) != 0) {
            g_gameSettings->DestroyPlayer(index, (has & 0xffffff00u) | self->closed);
        }
    }
    S3RE_CALL(kBaseOnDeletePlayer, DirectX_CGameNetSession_OnDestroyPlayer)(self, nullptr, message);
    self->sync_list.key = *leaving;
    if (watcom::SkipListOf(&self->sync_list)->BaseFind(&self->sync_list.key) == nullptr) {
        return 0;
    }
    self->sync_list.key = *leaving;
    watcom::SkipListOf(&self->sync_list)->BaseRemove(&self->sync_list.key);
    Log(texts::kNetDeletingDelSyncEntry, *leaving);
    return *leaving;  // DebugLog is a bare `ret`: EAX keeps the id the original pushed from it
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kPlayer = 0x2000;   // the leaving player
constexpr std::size_t kChoices = 0x2400;  // the stubs' answers

// GetPlayer returns +0xfc or something else; the index is -1 or small;
// HasPlayerId's AL and base_find's result vary; the rest are hashes.
std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const auto* const choices = reinterpret_cast<const std::uint32_t*>(kit::Current().base + kChoices);
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
    switch (call.callee) {
    case kGetPlayer:
        return choices[0] & 1 ? *reinterpret_cast<const std::uint32_t*>(kit::Current().base + kThis + 0xfc) : h;
    case kSettingsPlayerIndex:
        return choices[1] & 1 ? kNoIndex : choices[1] % 20;
    case kHasPlayerId:
        return choices[2] & 1 ? (h & 0xffffff00u) : (h | 1);
    case kSkipListFind:
        return choices[3] & 1 ? 0 : h | 1;
    case kDebugLog:
        return raw[1];  // a bare `ret`: EAX stays the pushed id
    default:
        return h;
    }
}

int Compare(test::Context& ctx, OnDeletePlayerFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.Cdecl<kDebugLog, 2>()
        .This<kSettingsPlayerIndex, 1>()
        .This<kGetPlayer, 1>()
        .This<kHasPlayerId, 1>()
        .This<kSettings434a00, 2>()
        .This<kBaseOnDeletePlayer, 1>()
        .This<kSkipListFind, 1>()
        .This<kSkipListRemove, 1>();
    const auto setup = [](test::Rng& r, std::uint8_t* b) {
        if (r.Chance(1, 2)) {
            b[kThis + 0x100] = 0;
        }
    };
    kit::Compare(
        ctx, "OnDeletePlayer", cases, setup,
        [&](std::uintptr_t base, test::Rng&) { return Original_CNetSession_OnDeletePlayer(test::AnyPointer(reinterpret_cast<net::NetSession*>(base + kThis)), nullptr, test::AnyPointer(base + kPlayer)); },
        [&](std::uintptr_t base, test::Rng&) { return ours(test::AnyPointer(base + kThis), nullptr, test::AnyPointer(base + kPlayer)); }, 0xffffffffu,
        &Effects);
    return ctx.failures() - before;
}

// Wrong: the settings call gets the byte alone.
std::uint32_t __fastcall WrongOnDeletePlayer(net::NetSession* self, void* edx, const std::uint32_t* player) {
    auto* const session = self;
    const std::uint8_t closed = session->closed;
    session->closed = closed != 0 ? 0 : 1;
    const std::uint32_t eax = CNetSession_OnDeletePlayer(self, edx, player);
    session->closed = closed;
    return eax;
}

}  // namespace

S3RE_TEST(NetSessionPlayers_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetSession_OnDeletePlayer, 2000), 0);
}

S3RE_TEST(NetSessionPlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOnDeletePlayer, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
