// CLobbyProtocol::UpdatePlayers (0x00607390, Dirk\protocol.cpp; was
// Lobby_sub_607390; r18-part7; our name): () on a Lobby::CLobbyProtocol
// (its player index, a WCValOrderedVector<CPlayerIndex> of 12-byte entries
// {vtable, key, CPlayerProtocol*}, at +0x20, length +0x34; the listener at
// +0x3c). EAX: callers ignore it.
//
// now = timeGetTime(). For i = 0 while i < length:
//   the entry at IndexCheck(i) (0x60a940): its protocol's 0x6049c0(now);
//   the entry at the inlined checked index (i) (as watcom::CheckedIndex, an
//   empty vector resized with 0x60b280 and no length clamp): when its
//   protocol is not IsClosedOrIdle (0x604980, AL): i + 1, next.
//   Otherwise p = that index again, q = the index once more (this time the
//   resize is 0x60a820 with the clamp); the listener's slot 5 (+0x14)
//   (entry q's key, 1, CloseKind(entry p's protocol) 0x6049a0); then the
//   entry i is removed: an empty vector only calls the error hook, else
//   RemoveAt(the clamped i) 0x60b220 (i stays).
// The library's empty error-hook calls (0x59f200) are left out.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/protocol_player.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_PlayerIndexVector_Resize_60b280(void* self, void*,
                                                               std::uint32_t x);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_Update(::s3re::game::lobby_protocol::PlayerState* p, void*,
                                                      std::uint32_t now);  // game/net/protocol_player_update.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_IsClosedOrIdle(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_CloseKind(void* self, void*);       // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(
    void* self, void*, std::uint32_t index);  // game/net/protocol_lists.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                           std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

#pragma pack(push, 1)
struct IndexEntry {  // Lobby::priv::CPlayerIndex
    std::uint32_t vtable;
    std::uint32_t key;
    std::uint32_t protocol;
};
struct LobbyProtocolPlayers {
    std::uint8_t unk00[0x20];
    VectorBase players;  // +0x20 (length +0x34)
    std::uint32_t listener;  // +0x3c
};
#pragma pack(pop)
static_assert(sizeof(IndexEntry) == 12);
static_assert(offsetof(LobbyProtocolPlayers, listener) == 0x3c);

constexpr std::uintptr_t kIndexCheck = 0x0060a940;     // WCValOrderedVector<CPlayerIndex>::IndexCheck
constexpr std::uintptr_t kUpdatePlayer = 0x006049c0;   // CPlayerProtocol member (now)
constexpr std::uintptr_t kIsClosedOrIdle = 0x00604980;
constexpr std::uintptr_t kCloseKind = 0x006049a0;
constexpr std::uintptr_t kRemoveAt = 0x0060b220;       // Lobby_PlayerIndexVector_RemoveAt_60b220
constexpr std::uintptr_t kResizeNoClamp = 0x0060b280;  // Lobby_PlayerIndexVector_Resize_60b280
constexpr std::uintptr_t kResizeOne = 0x0060a820;      // bare_resize
constexpr std::uint32_t kSlotPlayerClosed = 5;         // the listener's +0x14: (key, 1, kind)

using Fn3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);

std::uintptr_t Address(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

// The inlined checked index whose empty-vector case resizes with 0x60b280
// and does not clamp the length.
std::uint32_t IndexNoClamp(VectorBase* v, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(v->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (v->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (v->capacity == 0 &&
        S3RE_CALL(kResizeNoClamp, Lobby_PlayerIndexVector_Resize_60b280)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(v))), nullptr, 1) == 0) {
        return 0;
    }
    using LengthChangedFn = void(__fastcall*)(VectorBase* vector, void* edx, std::uint32_t value);
    reinterpret_cast<const LengthChangedFn*>(static_cast<std::uintptr_t>(v->vtable))[1](v, nullptr, 0);
    v->length = 1;
    return 0;
}

const IndexEntry& Entry(const VectorBase* v, std::uint32_t index) {
    return reinterpret_cast<const IndexEntry*>(static_cast<std::uintptr_t>(v->data))[index];
}

}  // namespace

using UpdatePlayersFn = std::uint32_t(__fastcall*)(void* self, void* edx);

// Purpose: The lobby protocol's periodic step over its players: updates
// each player's connection with the current time and drops the players
// whose connection closed (telling the listener how it closed).
std::uint32_t __fastcall Lobby_CLobbyProtocol_UpdatePlayers(void* selfPtr, void* /*edx*/) {
    auto* self = static_cast<LobbyProtocolPlayers*>(selfPtr);
    VectorBase* const players = &self->players;
    const TimeGetTimeImport timeGetTimeImport = g_importTimeGetTime;
    const std::uint32_t now = timeGetTimeImport();
    std::uint32_t i = 0;
    while (i < players->length) {
        const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::LobbyPlayerIndexVector_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(Address(players))), nullptr, i);
        S3RE_CALL(kUpdatePlayer, Lobby_CPlayerProtocol_Update)(
            reinterpret_cast<lobby_protocol::PlayerState*>(
                static_cast<std::uintptr_t>(Entry(players, at).protocol)),
            nullptr, now);
        const std::uint32_t idle = IndexNoClamp(players, static_cast<std::int32_t>(i));
        if ((S3RE_CALL(kIsClosedOrIdle, Lobby_CPlayerProtocol_IsClosedOrIdle)(
                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(Entry(players, idle).protocol)), nullptr) &
             0xFF) == 0) {
            ++i;
            continue;
        }
        const std::uint32_t p = IndexNoClamp(players, static_cast<std::int32_t>(i));
        const std::uint32_t q = watcom::CheckedIndex(players, static_cast<std::int32_t>(i), [players] {
            return S3RE_CALL(kResizeOne, watcom::LobbyPlayerIndexVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(Address(players))), nullptr, 1);
        });
        const IndexEntry* const closed =
            reinterpret_cast<const IndexEntry*>(static_cast<std::uintptr_t>(players->data)) + q;
        const std::uintptr_t listener = self->listener;
        const auto* vtable = reinterpret_cast<const Fn3*>(static_cast<std::uintptr_t>(
            *reinterpret_cast<const std::uint32_t*>(listener)));
        const Fn3 notify = vtable[kSlotPlayerClosed];
        const std::uint32_t kind = S3RE_CALL(kCloseKind, Lobby_CPlayerProtocol_CloseKind)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Entry(players, p).protocol)), nullptr);
        notify(listener, nullptr, closed->key, 1, kind);
        if (players->length != 0) {
            const auto last = static_cast<std::int32_t>(players->length - 1);
            const auto index = static_cast<std::int32_t>(i);
            const std::int32_t clamped = index < 0 ? 0 : (index > last ? last : index);
            S3RE_CALL(kRemoveAt, Lobby_PlayerIndexVector_RemoveAt_60b220)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(players))), nullptr,
                static_cast<std::uint32_t>(clamped));
        }
    }
    return 0;
}

S3RE_HOOK(0x00607390, Lobby_CLobbyProtocol_UpdatePlayers, UpdatePlayersFn,
          Original_Lobby_CLobbyProtocol_UpdatePlayers, Lobby_CLobbyProtocol_UpdatePlayers);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the protocol at scene 0x100, its index (0..6
// entries) in the scene at 0x400, the listener a fake thiscall object (slot
// 5 records); 0x6049c0, IsClosedOrIdle (random AL), CloseKind (random) and
// RemoveAt (drops the last entry's length) are recording stubs; IndexCheck
// is the real one; timeGetTime a counter. Compared: the scene, the heap,
// the logs. EAX is not compared (callers ignore it).
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kEntries = 0x400;
constexpr std::size_t kListener = 0x80;

std::uint32_t g_clock = 0;
std::uint32_t __stdcall FakeTimeGetTime() { return g_clock += 7; }
test::Rng g_stubRng{1};

void Compare(test::Context& ctx, UpdatePlayersFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::ThisSlot(kSlotPlayerClosed * 4, 3);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(state.scene, 0x600);
        const std::uint32_t length = rng.Below(7);
        const std::size_t players = kSelf + 0x20;
        test::scene::Put32(players + offsetof(VectorBase, vtable), test::scene::ThisVtableAddress());
        test::scene::Put32(players + offsetof(VectorBase, data), test::scene::SceneAt(kEntries));
        test::scene::Put32(players + offsetof(VectorBase, capacity), 8);
        test::scene::Put32(players + offsetof(VectorBase, filled), length);
        test::scene::Put32(players + offsetof(VectorBase, length), length);
        test::scene::Put32(kSelf + 0x3c, test::scene::SceneAt(kListener));
        test::scene::Put32(kListener, test::scene::ThisVtableAddress());
        std::memcpy(initial.data(), state.scene, initial.size());
        const std::uint64_t seed = rng.Next64();
        auto run = [&](UpdatePlayersFn f) {
            g_stubRng = test::Rng(seed);
            test::CalleeStubs stubs;
            stubs.Install<1, kUpdatePlayer>();
            stubs.Install<0, kIsClosedOrIdle>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return g_stubRng.Chance(1, 2) ? (g_stubRng.Next32() & ~0xFFu) | 1u : g_stubRng.Next32() & ~0xFFu;
            });
            stubs.Install<0, kCloseKind>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return g_stubRng.Below(4);
            });
            stubs.Install<1, kRemoveAt>([](CGameData*, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                std::uint32_t length = 0;
                std::memcpy(&length, test::scene::ScenePtr(self + 0x14), 4);
                --length;
                std::memcpy(test::scene::ScenePtr(self + 0x14), &length, 4);
                return length;
            });
            const auto patch = reinterpret_cast<std::uintptr_t>(&FakeTimeGetTime);
            test::PatchBytes(g_importTimeGetTime.address(), &patch, 4);
            g_clock = 1000;
            const test::scene::Result result = test::scene::Run(
                initial.data(), test::scene::RunOptions{},
                [&] {
                    f(test::scene::ScenePtr(kSelf), nullptr);
                    return 0u;
                },
                &stubs);
            test::UnpatchBytes(g_importTimeGetTime.address());
            return result;
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_UpdatePlayers);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "UpdatePlayers", n)) {
            return;
        }
    }
}

// Wrong: the last entry is skipped.
std::uint32_t __fastcall WrongUpdate(void* self, void* edx) {
    auto* p = static_cast<LobbyProtocolPlayers*>(self);
    const std::uint32_t length = p->players.length;
    if (length > 1) {
        p->players.length = length - 1;
    }
    Lobby_CLobbyProtocol_UpdatePlayers(self, edx);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyUpdatePlayers_MatchOriginal) {
    Compare(ctx, &Lobby_CLobbyProtocol_UpdatePlayers, 3000);
}

S3RE_TEST(LobbyUpdatePlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongUpdate, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
