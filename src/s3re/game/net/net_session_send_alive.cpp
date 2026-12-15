// CNetSession::SendAliveToPlayers (0x004715b0; was Net_sub_4715b0;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0; the only caller is
// Menus::CNetThread::PollSession 0x4625e0 (in the join/create states, every
// 2.5 s), so probably a keep-alive of the game setup.
//
// A 12-byte message on the stack: +0 type 0x10, +2 size 12, +4 the local
// player id's low byte (GameSettings::LocalPlayerId 0x434cb0), +8 the time;
// bytes +1, +3 and +5..+7 are never written. With a local player (the
// id's low byte not 0xff): a local WCValVector<int> (0x4376b0(10, 5),
// vtable 0x655a0c) assigned the settings' player ids of type 1 (0x434cd0
// into a temporary; unless it is the local itself: resize 0x429a00(0), on
// success a non-zero length set to 0; assign 0x463ab0), the temporary
// destroyed (vtable 0x6559f8, 0x414590). For each id (the length re-read)
// other than LocalPlayerId() (asked again each time, all 32 bits): +8 =
// timeGetTime(), and the message sent through the local player (+0xf8;
// its vtable read before the lookup, the object after) slot 4 (to the
// player's record NetPlayerOfId(id) 0x471590, flags 0, message, 12). The
// local destroyed the same way. EAX: its destructor's (0x414590).
//
// The inlined operator[] paths for an index outside 0 .. length - 1 are
// left out (unreachable, as in net_thread_min_step.cpp).
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the original sends five bytes of its own frame (+1, +3, +5..+7); ours
// sends 0 there. The receiver reads the type, the player byte and the time.

#include "game/call.h"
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
std::uint32_t __fastcall GameSettings_LocalPlayerId(::s3re::game::GameSettings* self,
                                                    void*);  // game/ui/game_settings_access.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id);                   // game/net/net_small.cpp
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
constexpr std::uintptr_t kPlayerOfId = 0x00471590;          // NetPlayerOfId(id)
constexpr std::uint32_t kIdsCapacity = 10;
constexpr std::uint32_t kIdsGrow = 5;
constexpr std::uint8_t kMessageAlive = 0x10;
constexpr std::uint32_t kMessageBytes = 12;
constexpr std::uint8_t kNoPlayerByte = 0xff;
constexpr std::uint32_t kSendSlot = 4;  // DirectX::CLocalPlayer: send
constexpr std::uint32_t kSendFlags = 0;

#pragma pack(push, 1)
struct AliveMessage {
    std::uint8_t type;    // +0
    std::uint8_t unk1;    // never written
    std::uint8_t size;    // +2
    std::uint8_t unk3;    // never written
    std::uint8_t player;  // +4 the local player id's low byte
    std::uint8_t unk5[3];  // never written
    std::uint32_t time;   // +8 timeGetTime()
};
struct SessionView {
    std::uint8_t unk000[0xf8];
    std::uint32_t local_player;  // +0xf8
};
#pragma pack(pop)
static_assert(sizeof(AliveMessage) == kMessageBytes);
static_assert(offsetof(SessionView, local_player) == 0xf8);

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using SendFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t to, std::uint32_t flags,
                                          std::uint32_t data, std::uint32_t size);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }

}  // namespace

std::uint32_t __fastcall CNetSession_SendAliveToPlayers(std::uintptr_t self, void* edx);
using SendAliveFn = decltype(&CNetSession_SendAliveToPlayers);

S3RE_HOOK(0x004715b0, CNetSession_SendAliveToPlayers, SendAliveFn, Original_CNetSession_SendAliveToPlayers,
          CNetSession_SendAliveToPlayers);

// Purpose: Sends every other player of the network game setup a small
// timestamped message from the local player (probably a keep-alive).
std::uint32_t __fastcall CNetSession_SendAliveToPlayers(std::uintptr_t self, void*) {
    auto* const session = reinterpret_cast<SessionView*>(self);
    VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kIdsCapacity, kIdsGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    AliveMessage message{};
    message.type = kMessageAlive;
    message.size = static_cast<std::uint8_t>(kMessageBytes);
    message.player = static_cast<std::uint8_t>(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr));
    if (message.player != kNoPlayerByte) {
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
            message.time = g_importTimeGetTime.get()();
            const std::uint32_t vtable =
                *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(session->local_player));
            data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data));
            const std::uint32_t to =
                S3RE_CALL_AS(kPlayerOfId, NetPlayerOfId, Member1)(Word(session), nullptr, data[i]);
            const std::uint32_t send = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable))[kSendSlot];
            reinterpret_cast<SendFn>(send)(session->local_player, nullptr, to, kSendFlags, Word(&message), kMessageBytes);
        }
    }
    ids.vtable = vtables::kWCVectorBase_int;
    return S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&ids, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the session at kThis in a random
// buffer; the ids fetched (a block of 0..10 ids in the buffer, some equal
// to the local id), resize's result and the local id chosen per case;
// assign a stub that copies the source's block and length; the send a
// recording stub that hashes the message without its unwritten bytes;
// timeGetTime a fake clock.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdBlock = 0x0100;
constexpr std::size_t kNewBlock = 0x0200;
constexpr std::size_t kPlayer = 0x2c00;
constexpr std::size_t kSendVtable = 0x3b00;

struct Choices {
    std::uint32_t resize;
    std::uint32_t local;
    VectorBase list;
};
Choices g_choices;
std::uint32_t g_time;

std::uint32_t __stdcall FakeTimeGetTime() { return g_time += 13; }

class FakeClock {
public:
    FakeClock() {
        const void* fake = reinterpret_cast<const void*>(&FakeTimeGetTime);
        test::PatchBytes(Entry(), &fake, sizeof(fake));
    }
    ~FakeClock() { test::UnpatchBytes(Entry()); }
    FakeClock(const FakeClock&) = delete;
    FakeClock& operator=(const FakeClock&) = delete;

private:
    static std::uintptr_t Entry() { return reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime); }
};

std::uint32_t __fastcall AssignStub(std::uint32_t self, void*, std::uint32_t source) {
    auto* const to = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    const auto* const from = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(source));
    to->data = from->data;
    to->length = from->length;
    const std::uint32_t args[2] = {from->data, from->length};
    return kit::Record(kIntVectorAssign, self, args, 2, false);
}

std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t to, std::uint32_t flags,
                                  std::uint32_t data, std::uint32_t size) {
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(data));
    std::uint32_t words[3];
    std::memcpy(words, bytes, sizeof(words));
    words[0] &= 0x00ff00ffu;  // bytes 1 and 3 never written
    words[1] &= 0x000000ffu;  // bytes 5..7 never written
    const std::uint32_t args[7] = {to, flags, words[0], words[1], words[2], size, 0};
    return kit::Record(0xf1000010u, self, args, 7, false);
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
    kit::Link(b, kThis + 0xf8, kPlayer);
    kit::Link(b, kPlayer, kSendVtable);
    kit::Put(b, kSendVtable + 4 * kSendSlot, Word(reinterpret_cast<const void*>(&SendStub)));
}

void CompareAll(test::Context& ctx, SendAliveFn ours, int cases) {
    kit::Stubs stubs;
    stubs.ThisOut<kSortedPlayerIds, 1>()
        .This<kLocalPlayerId, 0>()
        .This<kIntVectorResize, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kPlayerOfId, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignStub));
    const FakeClock clock;
    kit::Compare(
        ctx, "CNetSession::SendAliveToPlayers", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            g_time = 500;
            return Original_CNetSession_SendAliveToPlayers(base + kThis, nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) {
            g_time = 500;
            return ours(base + kThis, nullptr);
        },
        0xffffffffu, Effect);
}

// Wrong: the local player's id compared by its low byte.
std::uint32_t __fastcall WrongSendAlive(std::uintptr_t self, void* edx) {
    const std::uint32_t local = g_choices.local;
    g_choices.local = local & 0xff;
    const std::uint32_t result = CNetSession_SendAliveToPlayers(self, edx);
    g_choices.local = local;
    return result;
}

}  // namespace

S3RE_TEST(NetSessionSendAlive_MatchOriginal) {
    CompareAll(ctx, &CNetSession_SendAliveToPlayers, 400);
}

S3RE_TEST(NetSessionSendAlive_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongSendAlive, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
