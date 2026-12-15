// CNetThread::OnNetRequest (0x0046c8d0; was Net_sub_46c8d0; Dirk\Net.cpp,
// wip/r18-part4). thiscall (message, player) ret 8: the handler of net
// message 0x21 (CNetThread::Step 0x46b9b0 ignores EAX).
//
//   With debug logging DebugLog "NET: OnNetRequest %i %i %i" (player,
//   message bytes +1, +2). ttp_refused (+0x30c): with debug logging
//   DebugLog "NET: Request due to TTP not accepted"; nothing else.
//   Otherwise requests (+0x68) + 1; the pending packets (+0x198, the length
//   +0x1ac re-read; inlined operator[]) are searched for one whose data has
//   the message's bytes +4 and +5. Found: duplicates (+0x74) + 1. Not
//   found: the request becomes an announce: new (size byte +2 of the
//   message + 4; none: Win32::ThrowOutOfMemory("lpNew", Net.cpp, 1155))
//   gets the message's first dword, then type 0x12, size + 4, byte +3 = 0,
//   bytes +4 / +5 the message's, at +6 (unaligned) the step: the larger of
//   last_step + 1 and MinActivePlayerStep() 0x46dc60 + ping_steps22c (the
//   call made again for the value), with debug logging DebugLog "NET:
//   Announce %u, %u" (MinActivePlayerStep() + ping_steps22c, last_step + 1);
//   bytes +0xc.. the message's from +8 (new size - 12 bytes; +0xa and +0xb
//   are left as operator new gave them). A NetPendingPacket (new 0x30;
//   0x49d820(packet, now +0x378, player_active +0x23d); null when new
//   fails) is inserted into the pending list (find, slot 3 with mode 3, on
//   a non-empty list; insertAt 0x428d10), the announce handled locally
//   (CNetThread::OnNetAnnounce 0x46cbd0) and step_changed (+0x23c) = 1.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetThread_OnNetAnnounce(net::NetThread* self, void*,
                                                  const std::uint8_t* packet);  // game/net/net_thread_announce.cpp
std::uint32_t __fastcall CNetThread_MinActivePlayerStep(::s3re::game::net::NetThread* self,
                                                        void*);  // game/net/net_thread_min_step.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall NetPendingPacket_Construct(std::uintptr_t self, void*, std::uint32_t data,
                                                    std::uint32_t time,
                                                    std::uint32_t present);  // game/net/net_help_types.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kMinActivePlayerStep = 0x0046dc60;  // CNetThread::MinActivePlayerStep (ours)
constexpr std::uintptr_t kPendingConstruct = 0x0049d820;     // NetPendingPacket::NetPendingPacket(data, now, active)
constexpr std::uintptr_t kInsertAt = 0x00428d10;             // insertAt(pos, value*)
constexpr std::uintptr_t kOnNetAnnounce = 0x0046cbd0;        // CNetThread::OnNetAnnounce(packet)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory(expression, file, line)
constexpr std::uint32_t kLineNew = 1155;
constexpr std::uint8_t kMessageAnnounce = 0x12;
constexpr std::uint32_t kAnnounceExtra = 4;     // the announce is 4 bytes longer (the step)
constexpr std::uint32_t kAnnounceHeader = 12;   // bytes before the copied payload
constexpr std::uint32_t kRequestPayload = 8;    // the request's payload offset
constexpr std::uint32_t kPendingBytes = 0x30;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kModeInsert = 3;

#pragma pack(push, 1)
// The members of CNetThread used here besides net_thread_layout.h's.
struct RequestView {
    std::uint8_t unk000[0x68];
    std::uint32_t requests;    // +0x68 OnNetRequest calls (not refused)
    std::uint8_t unk06c[0x74 - 0x6c];
    std::uint32_t duplicates;  // +0x74 requests already pending
    std::uint8_t unk078[0x198 - 0x78];
    VectorBase pending;        // +0x198 WCValOrderedVector<NetPendingPacket*>
};
#pragma pack(pop)
static_assert(offsetof(RequestView, requests) == 0x68);
static_assert(offsetof(RequestView, duplicates) == 0x74);
static_assert(offsetof(RequestView, pending) == 0x198);

using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) { return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address)); }
std::uint8_t* Bytes(std::uint32_t address) { return reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(address)); }

std::uint32_t AheadStep(NetThread* self) {
    return S3RE_CALL(kMinActivePlayerStep, CNetThread_MinActivePlayerStep)(reinterpret_cast<net::NetThread*>(self),
                                                                           nullptr) +
           static_cast<std::uint32_t>(self->ping_steps22c);
}

// 0x46ca47..0x46cb8b: the request turned into a pending announce.
void Announce(NetThread* self, RequestView* view, const std::uint8_t* message) {
    const std::uint32_t packet = Word(msvc6::GameOperatorNew(message[2] + kAnnounceExtra));
    if (packet == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpNew.c_str(), texts::kNetCppFile.c_str(),
                                                             kLineNew);
    }
    std::uint8_t* const bytes = Bytes(packet);
    std::memcpy(bytes, message, 4);
    const std::uint8_t size = static_cast<std::uint8_t>(bytes[2] + kAnnounceExtra);
    bytes[0] = kMessageAnnounce;
    bytes[2] = size;
    bytes[3] = 0;
    bytes[4] = message[4];
    bytes[5] = message[5];
    const std::uint32_t next = self->last_step + 1;
    const std::uint32_t step = AheadStep(self) > next ? AheadStep(self) : next;
    std::memcpy(bytes + 6, &step, 4);
    if (self->debug_log != 0) {
        const std::uint32_t lastPlusOne = self->last_step + 1;
        GameDebugLog(texts::kNetAnnounce, AheadStep(self), lastPlusOne);
    }
    const std::int32_t payload = static_cast<std::int32_t>(bytes[2]) - static_cast<std::int32_t>(kAnnounceHeader);
    std::memcpy(bytes + kAnnounceHeader, message + kRequestPayload, static_cast<std::size_t>(payload));
    const std::uint32_t block = Word(msvc6::GameOperatorNew(kPendingBytes));
    std::uint32_t pending = 0;
    if (block != 0) {
        pending = S3RE_CALL(kPendingConstruct, NetPendingPacket_Construct)(block, nullptr, packet, self->now,
                                                                           Word(self->player_active));
    }
    std::uint32_t pos = 0;
    if (view->pending.length != 0) {
        reinterpret_cast<Member3>(Words(view->pending.vtable)[kFindSlot])(Word(&view->pending), nullptr, Word(&pending),
                                                                          kModeInsert, Word(&pos));
    }
    S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(&view->pending),
                                                     nullptr, pos, Word(&pending));
    S3RE_CALL_TOOLED(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce, decltype(&CNetThread_OnNetAnnounce))(
        reinterpret_cast<net::NetThread*>(self), nullptr,
        reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(packet)));
    self->step_changed = 1;
}

}  // namespace

std::uint32_t __fastcall CNetThread_OnNetRequest(NetThread* self, void* edx, const std::uint8_t* message,
                                                 std::uint32_t player);
using OnNetRequestFn = decltype(&CNetThread_OnNetRequest);

// The hook (S3RE_HOOK_ALWAYS, for --net-fixed-delay) is registered in
// tooling/net_schedule.cpp: it runs this function, or the original in
// original mode, with the tooling around it.
extern OnNetRequestFn Original_CNetThread_OnNetRequest;

// Purpose: Another player asks us to announce its command: unless it is
// already pending, the request is stamped with the step it may execute
// at, queued for resending until everyone acknowledges it, and handled
// like an announce.
std::uint32_t __fastcall CNetThread_OnNetRequest(NetThread* self, void*, const std::uint8_t* message,
                                                 std::uint32_t player) {
    auto* const view = reinterpret_cast<RequestView*>(self);
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetRequest, player, static_cast<std::uint32_t>(message[1]),
                     static_cast<std::uint32_t>(message[2]));
    }
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetRequestRefused);
        }
        return 0;
    }
    ++view->requests;
    std::uint32_t i = 0;
    for (; i < view->pending.length; ++i) {
        const std::uint8_t* const data = Bytes(Words(Words(view->pending.data)[i])[0]);
        if (data[4] == message[4] && data[5] == message[5]) {
            break;
        }
    }
    if (i != view->pending.length) {
        ++view->duplicates;
        return 0;
    }
    Announce(self, view, message);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer; 0..6 pending packets (data sharing the message's bytes now and
// then); a message of 8..40 bytes; recording stubs: operator new
// (successive blocks in the buffer), MinActivePlayerStep (a value per
// case), the pending packet's constructor, OnNetAnnounce, the pending
// list's find (writes a position), insertAt, DebugLog (format and values).
// The announce's bytes are compared through the buffer. EAX not compared.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kMessage = 0x0100;
constexpr std::size_t kPendingBlock = 0x0200;
constexpr std::size_t kPackets = 0x0300;
constexpr std::size_t kPacketData = 0x0400;
constexpr std::size_t kBlocks = 0x2000;  // operator new's blocks (0x80 bytes each)
constexpr std::size_t kVectorVtable = 0x3b00;

std::uint32_t g_blocks, g_minStep;

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const bool three = format == texts::kNetOnNetRequest.address();
    const bool two = format == texts::kNetAnnounce.address();
    const std::uint32_t args[4] = {format, two || three ? a : 0, two || three ? b : 0, three ? c : 0};
    return kit::Record(kDebugLog, 0, args, 4, false);
}

std::uint32_t __fastcall FindStub(std::uint32_t self, void*, std::uint32_t value, std::uint32_t mode,
                                  std::uint32_t pos) {
    Words(pos)[0] = Words(value)[0] % 5;
    const std::uint32_t args[2] = {Words(value)[0], mode};
    return kit::Record(0xf3000000u, self, args, 2, false);
}
std::uint32_t __fastcall InsertStub(std::uint32_t self, void*, std::uint32_t pos, std::uint32_t value) {
    const std::uint32_t args[2] = {pos, Words(value)[0]};
    return kit::Record(kInsertAt, self, args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(kit::Current().base + kBlocks + 0x80 * (g_blocks++ % 4));
    case kMinActivePlayerStep:
        return g_minStep;
    case kPendingConstruct:
        return call.self;
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const auto base = reinterpret_cast<std::uintptr_t>(b);
    auto* const self = reinterpret_cast<NetThread*>(b + kThis);
    auto* const view = reinterpret_cast<RequestView*>(b + kThis);
    self->ttp_refused = r.Chance(1, 6) ? 1 : 0;
    self->debug_log = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    self->last_step = 100 + r.Below(10);
    self->ping_steps22c = static_cast<std::int32_t>(r.Below(8));
    g_minStep = 95 + r.Below(15);
    const std::uint32_t count = r.Chance(1, 5) ? 0 : r.Below(7);
    view->pending.vtable = static_cast<std::uint32_t>(base + kVectorVtable);
    kit::Put(b, kVectorVtable + 4 * kFindSlot, Word(reinterpret_cast<const void*>(&FindStub)));
    view->pending.data = static_cast<std::uint32_t>(base + kPendingBlock);
    view->pending.length = count;
    for (std::uint32_t i = 0; i < 8; ++i) {
        kit::Link(b, kPendingBlock + 4 * i, kPackets + 0x10 * i);
        kit::Link(b, kPackets + 0x10 * i, kPacketData + 0x10 * i);
        b[kPacketData + 0x10 * i + 4] = static_cast<std::uint8_t>(r.Below(3));
        b[kPacketData + 0x10 * i + 5] = static_cast<std::uint8_t>(r.Below(3));
    }
    b[kMessage + 2] = static_cast<std::uint8_t>(8 + r.Below(33));
    b[kMessage + 4] = static_cast<std::uint8_t>(r.Below(3));
    b[kMessage + 5] = static_cast<std::uint8_t>(r.Below(3));
}

void CompareAll(test::Context& ctx, OnNetRequestFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kMinActivePlayerStep, 0>()
        .This<kPendingConstruct, 3>()
        .This<kOnNetAnnounce, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    test::ScopedJump insert(kInsertAt, reinterpret_cast<const void*>(&InsertStub));
    kit::Compare(
        ctx, "CNetThread::OnNetRequest", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            g_blocks = 0;
            const std::uint32_t player = r.Below(20);
            return Original_CNetThread_OnNetRequest(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                                                    reinterpret_cast<const std::uint8_t*>(base + kMessage), player);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            g_blocks = 0;
            const std::uint32_t player = r.Below(20);
            return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                        reinterpret_cast<const std::uint8_t*>(base + kMessage), player);
        },
        0, Effect);
}

// Wrong: the step not raised to last_step + 1.
std::uint32_t __fastcall WrongRequest(NetThread* self, void* edx, const std::uint8_t* message, std::uint32_t player) {
    const std::uint32_t last = self->last_step;
    self->last_step = 0;
    const std::uint32_t result = CNetThread_OnNetRequest(self, edx, message, player);
    self->last_step = last;
    return result;
}

}  // namespace

S3RE_TEST(NetThreadRequest_MatchOriginal) {
    CompareAll(ctx, &CNetThread_OnNetRequest, 400);
}

S3RE_TEST(NetThreadRequest_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongRequest, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
