// CNetThread::ReportSilentPlayers (0x0046de70; was CNetThread::ReportSilentPlayers 0x46de70; Dirk\Net.cpp,
// r20-part3): thiscall () ret 0, called by CNetThread::Step 0x46b9b0 (EAX
// clobbered there).
//
//   A local WCValSortedVector<int> (constructor 0x4376b0(10, 5), vtable
//   0x655a0c) and a message {type 3, player, 8, 0, elapsed ms (dword +4)}.
//   Only when +0xa4 is set and the TTP is not refused (+0x30c): the
//   players' ids (GameSettings::SortedPlayerIdsOfType1 0x434cd0 into a
//   second local) assigned to the local unless that is the local itself
//   (resize 0x437fe0(0), DwordVector_Assign 0x463ab0), the second local
//   destroyed (vtable 0x655a38, 0x4145f0). Then for each id i (the checked
//   operator[] 0x428ee0 before each read):
//   - skipped when no packets came from it (+0x23d[i] zero) or when it is
//     the local player (+0x9c);
//   - late = now - its last packet's time (+0x268[i]) > the timeout
//     (+0x308), unsigned;
//   - oldest = now; for each pending packet (+0x198, the length re-read; the
//     id and the packet each read through a checked operator[], the
//     packet twice more for its send time): unless it has been acknowledged
//     by i (NetPendingPacket::IsAcknowledged 0x49d8c0, AL), its send time
//     (0x49d8f0) replaces oldest when it is smaller (signed);
//   - when now - oldest > timeout + 10000 (unsigned) or late: unless i was
//     reported (+0x2b8[i] non-zero) no more than `timeout` ms ago, the
//     message (player i as a byte, now - +0x268[i]) is pushed to the
//     net -> logic queue (+0x4c, MessageQueue::Push 0x4309c0(message, 2,
//     0)) and +0x2b8[i] = now.
//   The local destroyed inline (vtable 0x655a5c; with a block: the empty
//   error hook 0x59f200, operator delete). EAX: left over (unused).
//
//   The message part reads the ids through inlined copies of the checked
//   operator[] whose out-of-range paths (0x46e0be..0x46e118 and two more
//   copies) can't run: the index is below the local's length, which
//   nothing in the loop changes. Ours reads the element directly.
//
// Unwinding (EH map 0x676040, handler 0x63b068; only out of memory in the
// vector code): the local (state 0, ~WCValSortedVector<int> 0x4143b0), the
// second local while it is assigned (1, the same), the local's base part
// while it is destroyed inline (2, 0x423a10); ours: framework::UndoOnUnwind
// per state (c5).

#include "game/net/net_thread_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
std::uint32_t __fastcall NetPendingPacket_IsAcknowledged(s3re::game::net::NetPendingPacket* self, void*,
                                                         std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __fastcall GetMemberDword2C(void* self, void*);           // game/net/net_help_types.cpp
void NoOp();                                                                     // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4145f0(::s3re::watcom::VectorBase* self,
                                                 void*);                // watcom/bare_vectors.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;     // DwordVector_Assign
constexpr std::uintptr_t kIntVectorDestroy = 0x004145f0;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kIntSortedDestroy = 0x004143b0;    // ~WCValSortedVector<int> (unwinding)
constexpr std::uintptr_t kVectorBaseDestroy = 0x00423a10;   // the vectors' empty base destructor (unwinding)
constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;      // NetPendingPacket::IsAcknowledged(player) (AL)
constexpr std::uintptr_t kSendTime = 0x0049d8f0;            // GetMemberDword2C: the packet's send time
constexpr std::uintptr_t kQueuePush = 0x004309c0;           // MessageQueue::Push(message, dwords, 0)
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;      // the library's (empty) error hook

const std::uint32_t kSortedIntVectorVtable = vtables::kWCValSortedVector_int;
const std::uint32_t kSortedIntBaseVtable = vtables::kWCSortedVectorBase_int;  // the second local's destructor's
const std::uint32_t kIntBareVtable = vtables::kWCBareVectorBase_int;          // the local's destructor's
constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint8_t kMessageSilentPlayer = 3;  // net -> logic: a player has been silent (byte 1, ms at +4)
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kMessageDwords = 2;
constexpr std::uint32_t kPendingGraceMs = 10000;  // an unacknowledged packet may be this much older

#pragma pack(push, 1)
// The CNetThread members used here (net_thread_layout.h's NetThread has most
// of them; +0x198 and +0x308 are not there).
#pragma pack(pop)

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

// The element's address through the checked operator[].
std::uint32_t* At(VectorBase* vector, std::uint32_t i) {
    return Words(vector->data) + reinterpret_cast<watcom::PtrVector*>(vector)->Index(i);
}

}  // namespace

using ReportSilentPlayersFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx);
std::uint32_t __fastcall CNetThread_ReportSilentPlayers(net::NetThread* self, void* edx);

S3RE_HOOK(0x0046de70, CNetThread_ReportSilentPlayers, decltype(&CNetThread_ReportSilentPlayers), Original_CNetThread_ReportSilentPlayers,
          CNetThread_ReportSilentPlayers);

// Purpose: In a network game, tells the game (net -> logic message 3) about
// players that have been silent too long: nothing received from them, or
// our packets unacknowledged by them, for longer than the timeout. Probably
// what shows the "waiting for player" state; repeated at most once per
// timeout per player.
std::uint32_t __fastcall CNetThread_ReportSilentPlayers(net::NetThread* self, void*) {
    VectorBase players;
    std::uint8_t message[kMessageBytes] = {kMessageSilentPlayer, 0, kMessageBytes, 0, 0, 0, 0, 0};
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&players, nullptr, kLocalCapacity, kLocalGrow);
    players.vtable = kSortedIntVectorVtable;
    framework::UndoOnUnwind(  // state 0
        [&] {
            if (self->is_host != 0 && self->ttp_refused == 0) {
                const std::uint32_t now = self->now;
                VectorBase ids;
                const std::uint32_t from =
                    Word(g_gameSettings->SortedPlayerIdsOfType1(reinterpret_cast<watcom::VectorBase*>(&ids)));
                framework::UndoOnUnwind(  // state 1
                    [&] {
                        if (Word(&players) != from) {
                            reinterpret_cast<watcom::PtrVector*>(&players)->ResizeClampLength(0);
                            S3RE_CALL(kIntVectorAssign, watcom::DwordVector_Assign)(
                                reinterpret_cast<watcom::VectorBase*>(&players), nullptr,
                                reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
                        }
                    },
                    [&] {
                        S3RE_CALL(kIntSortedDestroy, watcom::VectorDestructor_4143b0)(
                            reinterpret_cast<watcom::VectorBase*>(&ids), nullptr);
                    });
                ids.vtable = kSortedIntBaseVtable;
                S3RE_CALL(kIntVectorDestroy, watcom::VectorDestructor_4145f0)(
                    reinterpret_cast<watcom::VectorBase*>(&ids), nullptr);
                for (std::uint32_t i = 0; i < players.length; ++i) {
                    if (self->player_active[*At(&players, i)] == 0 || *At(&players, i) == self->local_index) {
                        continue;
                    }
                    const bool late = now - self->player_times[*At(&players, i)] > self->silence_timeout;
                    std::uint32_t oldest = now;
                    // 0x46dfc4: the oldest packet this player hasn't acknowledged.
                    for (std::uint32_t k = 0; k < self->pending.length; ++k) {
                        const std::uint32_t* const player = At(&players, i);
                        const std::uint32_t packet = *At(&self->pending, k);
                        if ((S3RE_CALL(kIsAcknowledged, NetPendingPacket_IsAcknowledged)(reinterpret_cast<s3re::game::net::NetPendingPacket*>(packet), nullptr,
                                                                                         *player) &
                             0xff) != 0) {
                            continue;
                        }
                        if (static_cast<std::int32_t>(S3RE_CALL(kSendTime, GetMemberDword2C)(
                                reinterpret_cast<void*>(static_cast<std::uintptr_t>(*At(&self->pending, k))),
                                nullptr)) < static_cast<std::int32_t>(oldest)) {
                            oldest = S3RE_CALL(kSendTime, GetMemberDword2C)(
                                reinterpret_cast<void*>(static_cast<std::uintptr_t>(*At(&self->pending, k))), nullptr);
                        }
                    }
                    if (now - oldest <= self->silence_timeout + kPendingGraceMs && !late) {
                        continue;
                    }
                    // 0x46e064: report it, at most once per timeout.
                    if (self->player_misses[*At(&players, i)] != 0 &&
                        now - self->player_misses[*At(&players, i)] <= self->silence_timeout) {
                        continue;
                    }
                    const std::uint32_t* const list = Words(players.data);  // i < length: the inlined checks pass
                    message[1] = static_cast<std::uint8_t>(list[i]);
                    const std::uint32_t elapsed = now - self->player_times[list[i]];
                    std::memcpy(message + 4, &elapsed, 4);
                    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
                        self->from_net_queue,
                        nullptr, reinterpret_cast<const std::uint32_t*>(message), kMessageDwords, 0);
                    self->player_misses[list[i]] = now;
                }
            }
        },
        [&] {
            S3RE_CALL(kIntSortedDestroy, watcom::VectorDestructor_4143b0)(
                reinterpret_cast<watcom::VectorBase*>(&players), nullptr);
        });
    // 0x46e24a: the local destroyed.
    std::uint32_t eax = 0;
    framework::UndoOnUnwind(  // state 2
        [&] {
            players.vtable = kIntBareVtable;
            if (players.data != 0) {
                S3RE_CALL_AS(kEmptyErrorHook, NoOp, Member0)(Word(&players), nullptr);
                eax = msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(players.data)));
            }
        },
        [&] {
            S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(
                reinterpret_cast<std::uint32_t*>(&players), nullptr);
        });
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit (test/scene.h; operator new / delete on its heap, the
// vector code runs). The thread at kThis; GameSettings' id list a stub that
// builds a vector of 0..6 ids (0..19, some repeated) on the heap; the
// pending packets (0..5) at kPackets, IsAcknowledged / the send time / Push
// stubs (Push logs the message's bytes). Times near the thresholds.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kPackets = 0x100;     // 8 packet pointers
constexpr std::size_t kPacketObjects = 0x200;

struct Plan {
    std::uint32_t ids[8];
    std::uint32_t count;
    std::uint32_t acknowledged;   // bit per call
    std::uint32_t sendTimes[16];  // per call (rotated)
    std::uint32_t calls;
};
Plan g_plan{};

std::uint32_t Raw(game::CGameData* world, std::uint32_t self) {
    return self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
}

void InstallStubs(test::CalleeStubs& stubs) {
    stubs.Install<1, kSortedPlayerIds>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        auto* const out = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(args[0]));
        std::memset(out, 0, sizeof(*out));
        out->capacity = g_plan.count;
        out->filled = static_cast<std::int32_t>(g_plan.count);
        out->length = g_plan.count;
        out->grow = 5;
        if (g_plan.count != 0) {
            void* const block = msvc6::GameOperatorNew(4 * g_plan.count);
            std::memcpy(block, g_plan.ids, 4 * g_plan.count);
            out->data = Word(block);
        }
        return args[0];
    });
    stubs.Install<1, kIsAcknowledged>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        const std::uint32_t bit = (g_plan.acknowledged >> (g_plan.calls++ & 31)) & 1;
        return bit != 0 ? 0x12345601u : 0x12345600u;
    });
    stubs.Install<0, kSendTime>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return g_plan.sendTimes[g_plan.calls++ & 15];
    });
    stubs.Install<3, kQueuePush>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        std::uint32_t words[2];
        std::memcpy(words, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0])), 8);
        test::scene::Log({0x9e5e0000u, words[0], words[1]});
        return 0x77u;
    });
}

void Setup(test::Rng& rng) {
    auto* const thread = reinterpret_cast<net::NetThread*>(ScenePtr(kThis));
    thread->is_host = static_cast<std::uint8_t>(rng.Chance(1, 6) ? 0 : 1 + rng.Below(255));
    thread->ttp_refused = static_cast<std::uint8_t>(rng.Chance(5, 6) ? 0 : 1);
    thread->local_index = rng.Below(20);
    const std::uint32_t now = rng.Chance(1, 4) ? rng.Below(30000) : rng.Next32();
    thread->now = now;
    thread->silence_timeout = rng.Chance(1, 8) ? rng.Next32() : 1000 + rng.Below(8000);
    for (int p = 0; p < 20; ++p) {
        thread->player_active[p] = static_cast<std::uint8_t>(rng.Chance(1, 5) ? 0 : 1 + rng.Below(3));
        const std::uint32_t t = thread->silence_timeout;
        const std::uint32_t edge = t + rng.Below(3) - 1;
        thread->player_times[p] = rng.Chance(1, 3) ? now - edge : now - rng.Below(2 * t + 2);
        thread->player_misses[p] = rng.Chance(1, 3) ? 0 : rng.Chance(1, 2) ? now - (t + rng.Below(3) - 1) : rng.Next32();
    }
    const std::uint32_t packets = rng.Below(6);
    thread->pending.data = SceneAt(kPackets);
    thread->pending.length = packets;
    for (std::uint32_t k = 0; k < 8; ++k) {
        Put32(kPackets + 4 * k, SceneAt(kPacketObjects + 0x20 * k));
    }
    g_plan.count = rng.Chance(1, 10) ? 0 : 1 + rng.Below(6);
    for (std::uint32_t& id : g_plan.ids) {
        id = rng.Chance(1, 6) ? thread->local_index : rng.Below(20);
    }
    g_plan.acknowledged = rng.Next32();
    for (std::uint32_t& t : g_plan.sendTimes) {
        const std::uint32_t grace = thread->silence_timeout + kPendingGraceMs;
        t = rng.Chance(1, 3) ? now - grace - (rng.Below(3) - 1) : rng.Chance(1, 2) ? now - rng.Below(grace) : rng.Next32();
    }
}

int Compare(test::Context& ctx, ReportSilentPlayersFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        const Plan plan = g_plan;
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](ReportSilentPlayersFn fn) {
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            g_plan = plan;
            g_plan.calls = 0;
            return test::scene::Run(initial.data(), options, [&] { return fn(reinterpret_cast<net::NetThread*>(SceneAt(kThis)), nullptr); }, &stubs);
        };
        const test::scene::Result a = run(Original_CNetThread_ReportSilentPlayers);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ReportSilentPlayers", i)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the grace period is one millisecond shorter.
std::uint32_t __fastcall WrongReport(net::NetThread* self, void* edx) {
    auto* const thread = self;
    ++thread->silence_timeout;
    const std::uint32_t eax = CNetThread_ReportSilentPlayers(self, edx);
    --thread->silence_timeout;
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadSilentPlayers_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_ReportSilentPlayers, 3000), 0);
}

S3RE_TEST(NetThreadSilentPlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongReport, 1000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
