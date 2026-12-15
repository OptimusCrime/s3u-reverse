// CNetSession::BecomeHost (0x00470b40, CNetSession slot 7; was
// CNetSession::vf07; Dirk\Net.cpp, wip/r18-part4). thiscall (unused) ret 4.
//
// A local WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c). When the
// session is closed (+0x100, CloseJoining 0x471510) and this has not run
// yet (+0x101 clear): +0xfc = 0; the game settings' is_host byte (+0x7c)
// set (0x5b7160(1), an identical-code-folded setter); the local assigned
// the settings' player ids of type 1 (0x434cd0 into a temporary; unless it
// is the local itself: resize 0x429a00(0), on success a non-zero length
// set to 0; assign 0x463ab0), the temporary destroyed (vtable 0x6559f8,
// 0x414590); for each id (the length re-read) other than LocalPlayerId()
// (0x434cb0, asked each time): GameSettings::DestroyPlayer(id, 1)
// (0x434a00; marks the setup as type 3). Always: +0x101 = 1. The local
// destroyed the same way. EAX: its destructor's (0x414590).
// Probably DirectPlay's host migration while a game runs: the local player
// becomes the host and the other players are marked as gone.
//
// The inlined operator[] paths for an index outside 0 .. length - 1 are
// left out (unreachable, as in net_thread_min_step.cpp).

#include "game/call.h"
#include "game/framework/directx_drawer.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
std::uint32_t __fastcall GameSettings_LocalPlayerId(::s3re::game::GameSettings* self,
                                                    void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_DestroyPlayer(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id,
    std::uint32_t flag);  // game/ui/game_settings_player_update.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kSetIsHost = 0x005b7160;           // SetMemberByte7CToOne (+0x7c = 1)
constexpr std::uintptr_t kDestroyPlayer = 0x00434a00;       // GameSettings::DestroyPlayer(id, flag)
constexpr std::uint32_t kIdsCapacity = 10;
constexpr std::uint32_t kIdsGrow = 5;
constexpr std::uint32_t kSetIsHostArgument = 1;  // ignored by the setter
constexpr std::uint32_t kMarkGone = 1;          // DestroyPlayer's flag: SetType(3)

#pragma pack(push, 1)
struct SessionView {
    std::uint8_t unk000[0xfc];
    std::uint32_t unk0fc;       // +0xfc cleared here
    std::uint8_t closed;        // +0x100 CloseJoining sets it
    std::uint8_t became_host;   // +0x101 set here (once)
};
#pragma pack(pop)
static_assert(offsetof(SessionView, closed) == 0x100);
static_assert(offsetof(SessionView, became_host) == 0x101);


std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }

}  // namespace

std::uint32_t __fastcall CNetSession_BecomeHost(std::uintptr_t self, void* edx, std::uint32_t unused);
using BecomeHostFn = decltype(&CNetSession_BecomeHost);

S3RE_HOOK(0x00470b40, CNetSession_BecomeHost, BecomeHostFn, Original_CNetSession_BecomeHost, CNetSession_BecomeHost);

// Purpose: Probably called when the local player becomes the session's
// host while the game runs: marks the game settings as host and every
// other player as gone (once per session).
std::uint32_t __fastcall CNetSession_BecomeHost(std::uintptr_t self, void*, std::uint32_t) {
    auto* const session = reinterpret_cast<SessionView*>(self);
    VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kIdsCapacity, kIdsGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    if (session->closed != 0 && session->became_host == 0) {
        session->unk0fc = 0;
        S3RE_CALL(kSetIsHost, SetMemberByte7CToOne)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Settings())), nullptr, kSetIsHostArgument);
        VectorBase fetched;  // filled by the callee
        const std::uint32_t from = Word(S3RE_CALL(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr,
            reinterpret_cast<watcom::VectorBase*>(&fetched)));
        if (Word(&ids) != from) {
            if (S3RE_CALL(kIntVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&ids),
                                                                      nullptr, 0) != 0 &&
                ids.length != 0) {
                ids.length = 0;
            }
            S3RE_CALL(kIntVectorAssign, watcom::DwordVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
        }
        fetched.vtable = vtables::kWCVectorBase_int;
        S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&fetched, nullptr);
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const std::uint32_t local = S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr);
            const auto* data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data));
            if (data[i] == local) {
                continue;
            }
            S3RE_CALL(kDestroyPlayer, GameSettings_DestroyPlayer)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr, data[i],
                kMarkGone);
        }
    }
    session->became_host = 1;
    ids.vtable = vtables::kWCVectorBase_int;
    return S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&ids, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the session at kThis in a random
// buffer; the ids fetched (a block of 0..10 ids in the buffer, some equal
// to the local id), resize's result and the local id chosen per case;
// assign a stub that copies the source's block and length; DestroyPlayer
// and the is-host setter recording stubs; +0x100 / +0x101 random.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdBlock = 0x0100;
constexpr std::size_t kNewBlock = 0x0200;

struct Choices {
    std::uint32_t resize;
    std::uint32_t local;
    VectorBase list;
};
Choices g_choices;

std::uint32_t __fastcall AssignStub(std::uint32_t self, void*, std::uint32_t source) {
    auto* const to = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    const auto* const from = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(source));
    to->data = from->data;
    to->length = from->length;
    const std::uint32_t args[2] = {from->data, from->length};
    return kit::Record(kIntVectorAssign, self, args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    case kIntVectorResize:
        return g_choices.resize;
    case kLocalPlayerId:
        return g_choices.local;
    case kSortedPlayerIds:
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), &g_choices.list, sizeof(VectorBase));
        return raw[0];
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    static const std::uint32_t kLocals[] = {0, 3, 7, 0xffffffffu, 0x1ff, 0x105};
    g_choices.local = kLocals[r.Below(6)];
    const std::uint32_t count = r.Chance(1, 6) ? 0 : r.Below(11);
    for (std::uint32_t i = 0; i < count; ++i) {
        kit::Put(b, kIdBlock + 4 * i, r.Chance(1, 4) ? g_choices.local : r.Below(9));
    }
    r.Fill(&g_choices.list, sizeof(VectorBase));
    g_choices.list.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kIdBlock);
    g_choices.list.length = count;
    g_choices.resize = r.Chance(1, 4) ? 0 : 1;
    b[kThis + offsetof(SessionView, closed)] = r.Chance(1, 4) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
    b[kThis + offsetof(SessionView, became_host)] = r.Chance(3, 4) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
}

void CompareAll(test::Context& ctx, BecomeHostFn ours, int cases) {
    kit::Stubs stubs;
    stubs.ThisOut<kSortedPlayerIds, 1>()
        .This<kLocalPlayerId, 0>()
        .This<kIntVectorResize, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kSetIsHost, 1>()
        .This<kDestroyPlayer, 2>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignStub));
    kit::Compare(
        ctx, "CNetSession::BecomeHost", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetSession_BecomeHost(base + kThis, nullptr, 0x1234);
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours(base + kThis, nullptr, 0x1234);
        },
        0xffffffffu, Effect);
}

// Wrong: the local player's id compared by its low byte.
std::uint32_t __fastcall WrongBecomeHost(std::uintptr_t self, void* edx, std::uint32_t unused) {
    const std::uint32_t local = g_choices.local;
    g_choices.local = local & 0xff;
    const std::uint32_t result = CNetSession_BecomeHost(self, edx, unused);
    g_choices.local = local;
    return result;
}

}  // namespace

S3RE_TEST(NetSessionBecomeHost_MatchOriginal) {
    CompareAll(ctx, &CNetSession_BecomeHost, 400);
}

S3RE_TEST(NetSessionBecomeHost_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongBecomeHost, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
