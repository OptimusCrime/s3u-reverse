// CNetThread::OnLogicRequest (0x0046c3d0, Dirk\Net.cpp; was
// Net_sub_46c3d0; r18-part3). thiscall (const message*) ret 4; message
// type 0x21 of CNetThread::Step (net_thread_step.cpp). Named from its DebugLog;
// probably a message of the local player on its way out.
//
//   With the byte +0x88 a DebugLog 0x428720 (0x69cbd4, byte 1, byte 2).
//   A copy 4 bytes longer (operator new(size + 4); null ->
//   Win32::ThrowOutOfMemory 0x610960 (0x69cbcc, 0x69c6c4; 0x40f)): the
//   first dword of the message, size byte + 4, byte 3 = 0, byte 4 = the
//   byte +0x9c, byte 5 = the counter byte +0x1d0 (counted up); bytes 6 and 7
//   stay as the heap left them; then the message from +4 (size - 4 bytes)
//   at +8. Then:
//   - without the byte +0xa4: a 0x14-byte packet (0x49d760(copy, +0x378);
//     null when new fails) appended to the pointer vector +0x160 (the
//     inlined insertAt(length)) and the byte +0x23c = 1;
//   - else with the byte +0x30c: DebugLog(0x69cba4), the same packet
//     appended to the vector +0x17c;
//   - else 0x46c8d0(copy, +0x9c) and the copy deleted.
//   The inlined insertAt: a negative index -> 0 (empty hook 0x59f200); full
//   (length == capacity): the hook, no growth (grow 0) or a failing resize
//   0x429a00 -> nothing inserted (the packet leaks, as in the original);
//   else length clamped to the new capacity; the element stored at the end
//   or the tail moved up one; length and filled counted up.
//   EAX: unused by the caller (not compared).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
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
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall CRequestType_Construct(std::uintptr_t self, void*, std::uint32_t packet,
                                                std::uint32_t value);  // game/net/net_help_types.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::tooling {
std::uint32_t __fastcall OnNetRequestWithTooling(::s3re::game::net::NetThread* self, void* edx,
                                                 const std::uint8_t* message,
                                                 std::uint32_t player);  // tooling/net_schedule.cpp
}  // namespace s3re::tooling

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;         // DebugLog (cdecl)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uintptr_t kPacketConstruct = 0x0049d760;   // the 0x14-byte packet (copy, value)
constexpr std::uintptr_t kEmptyHook = 0x0059f200;         // NoOp (the vector's empty hook)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;   // watcom::PtrVector::resize
constexpr std::uintptr_t kSendDirect = 0x0046c8d0;        // CNetThread member (copy, slot)
const std::uint32_t kLogOwnMessage = texts::kNetOnLogicRequest.address();
const std::uint32_t kLogQueued = texts::kNetLogicRequestBuffered.address();
const std::uint32_t kOutOfMemoryText = texts::kLpNew.address();
const std::uint32_t kOutOfMemoryFile = texts::kNetCppFile.address();
constexpr std::uint32_t kOutOfMemoryLine = 0x40f;
constexpr std::uint32_t kPacketBytes = 0x14;

#pragma pack(push, 1)
struct NetThreadOwnView {
    std::uint8_t unk000[0x88];
    std::uint8_t log_ticks;  // +0x88
    std::uint8_t unk089[0x9c - 0x89];
    std::uint32_t slot;      // +0x9c the local player's slot
    std::uint8_t unk0a0[4];
    std::uint8_t direct;     // +0xa4
    std::uint8_t unk0a5[0x160 - 0xa5];
    watcom::VectorBase outgoing;  // +0x160
    watcom::VectorBase queued;    // +0x17c
    std::uint8_t unk198[0x1d0 - 0x198];
    std::uint8_t sequence;   // +0x1d0
    std::uint8_t unk1d1[0x23c - 0x1d1];
    std::uint8_t outgoing_changed;  // +0x23c
    std::uint8_t unk23d[0x30c - 0x23d];
    std::uint8_t queue_mode;  // +0x30c
    std::uint8_t unk30d[0x378 - 0x30d];
    std::uint32_t packet_owner;  // +0x378
};
#pragma pack(pop)
static_assert(offsetof(NetThreadOwnView, outgoing) == 0x160);
static_assert(offsetof(NetThreadOwnView, queued) == 0x17c);
static_assert(offsetof(NetThreadOwnView, packet_owner) == 0x378);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using LogFn = void(__cdecl*)(std::uint32_t, ...);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Data(const watcom::VectorBase& v) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(v.data));
}

// The inlined insertAt(length) of a pointer vector.
void Append(watcom::VectorBase& v, std::uint32_t value) {
    std::int32_t index = static_cast<std::int32_t>(v.length);
    if (index < 0) {
        S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&v), nullptr);
        index = 0;
    }
    if (v.length == v.capacity) {
        S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&v), nullptr);
        if (v.grow == 0) {
            return;
        }
        const std::uint32_t size = v.capacity + v.grow;
        if (S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&v),
                                                                  nullptr, size) == 0) {
            return;
        }
        if (v.length > size) {
            v.length = size;
        }
    }
    const auto length = static_cast<std::int32_t>(v.length);
    if (index == length) {
        std::uint32_t* const slot = Data(v) + index;
        if (slot != nullptr) {
            *slot = value;
        }
    } else {
        std::uint32_t* const end = Data(v) + length;
        if (end != nullptr) {
            *end = end[-1];
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            Data(v)[k + 1] = Data(v)[k];
        }
        Data(v)[index] = value;
    }
    ++v.length;
    ++v.filled;
}

std::uint32_t NewPacket(const NetThreadOwnView* thread, std::uint8_t* copy) {
    void* const block = msvc6::GameOperatorNew(kPacketBytes);
    if (block == nullptr) {
        return 0;
    }
    return S3RE_CALL(kPacketConstruct, CRequestType_Construct)(Word(block), nullptr, Word(copy),
                                                               thread->packet_owner);
}

}  // namespace

using OnLogicRequestFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const std::uint8_t* message);

std::uint32_t __fastcall CNetThread_OnLogicRequest(std::uint32_t self, void* edx, const std::uint8_t* message);

// The hook (S3RE_HOOK_ALWAYS, for --net-fixed-delay) is registered in
// tooling/net_schedule.cpp.
extern OnLogicRequestFn Original_CNetThread_OnLogicRequest;

// Purpose: Probably takes a message of the local player, stamps it with the
// player's slot and a sequence number and queues it for sending (or sends
// it at once).
std::uint32_t __fastcall CNetThread_OnLogicRequest(std::uint32_t self, void*, const std::uint8_t* message) {
    auto* const thread = reinterpret_cast<NetThreadOwnView*>(static_cast<std::uintptr_t>(self));
    if (thread->log_ticks != 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(kLogOwnMessage, static_cast<std::uint32_t>(message[1]),
                                                        static_cast<std::uint32_t>(message[2]));
    }
    auto* const copy = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(message[2] + 4u));
    if (copy == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            reinterpret_cast<const char*>(static_cast<std::uintptr_t>(kOutOfMemoryText)),
            reinterpret_cast<const char*>(static_cast<std::uintptr_t>(kOutOfMemoryFile)), kOutOfMemoryLine);
    }
    std::memcpy(copy, message, 4);
    copy[2] = static_cast<std::uint8_t>(copy[2] + 4);
    copy[3] = 0;
    copy[4] = static_cast<std::uint8_t>(thread->slot);
    copy[5] = thread->sequence;
    ++thread->sequence;
    std::memcpy(copy + 8, message + 4, static_cast<std::uint32_t>(message[2]) - 4);
    if (thread->direct == 0) {
        Append(thread->outgoing, NewPacket(thread, copy));
        thread->outgoing_changed = 1;
        return 0;
    }
    if (thread->queue_mode != 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(kLogQueued);
        Append(thread->queued, NewPacket(thread, copy));
        return 0;
    }
    S3RE_CALL(kSendDirect, tooling::OnNetRequestWithTooling)(
        reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
        reinterpret_cast<const std::uint8_t*>(copy), thread->slot);
    return msvc6::GameOperatorDelete(copy);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kMessage = 0x3000;
constexpr std::size_t kBlockA = 0x3200;  // the outgoing vector's block (8 slots)
constexpr std::size_t kBlockB = 0x3240;  // the queued vector's block
constexpr std::size_t kFail = 0x3300;    // byte: odd -> the packet's allocation (the second) fails

// operator new: blocks of a per-run arena filled with a pattern (the copy's
// bytes 6 and 7 come from it).
alignas(16) std::uint8_t g_arena[0x2000];
std::uint32_t g_arenaUsed = 0;
std::uint32_t g_allocations = 0;

void ResetArena() {
    std::memset(g_arena, 0xcd, sizeof(g_arena));
    g_arenaUsed = 0;
    g_allocations = 0;
}

void* __cdecl NewStub(std::uint32_t size) {
    const std::uint32_t args[2] = {size, 0};
    kit::Record(static_cast<std::uint32_t>(msvc6::kOperatorNew), 0, args, 1, false);
    ++g_allocations;
    // (The copy's allocation never fails here: ThrowOutOfMemory does not
    // return in the game, and its stub would.)
    if (g_allocations == 2 && *reinterpret_cast<const std::uint8_t*>(kit::Current().base + kFail) % 2 == 1) {
        return nullptr;
    }
    void* const block = g_arena + g_arenaUsed;
    g_arenaUsed += (size + 15) & ~15u;
    return block;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    b[kMessage + 2] = static_cast<std::uint8_t>(4 + r.Below(200));
    for (const std::size_t vector : {kThis + 0x160, kThis + 0x17c}) {
        const std::uint32_t capacity = r.Below(5);
        kit::Link(b, vector + 8, vector == kThis + 0x160 ? kBlockA : kBlockB);
        kit::Put(b, vector + 0xc, capacity);
        kit::Put(b, vector + 0x14, r.Chance(1, 10) ? static_cast<std::uint32_t>(-1) : r.Below(capacity + 1));
        kit::Put(b, vector + 0x18, r.Chance(1, 3) ? 0 : r.Below(4));
    }
    if (r.Chance(1, 2)) {
        b[kThis + 0xa4] = 0;
    }
    if (r.Chance(1, 2)) {
        b[kThis + 0x30c] = 0;
    }
    if (r.Chance(1, 2)) {
        b[kThis + 0x88] = 0;
    }
    if (r.Chance(3, 4)) {
        b[kFail] = 0;
    }
}

// DebugLog: the format and, for the first one, its two arguments.
void __cdecl LogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b) {
    const bool two = format == kLogOwnMessage;
    const std::uint32_t args[4] = {format, two ? a : 0, two ? b : 0, 0};
    kit::Record(static_cast<std::uint32_t>(kDebugLog), 0, args, 3, false);
}

// The resize: fails one time in four, else gives a block of the test buffer
// (the original's own resize would free the buffer's block).
std::uint32_t __fastcall ResizeStub(std::uint32_t self, void*, std::uint32_t size) {
    const std::uint32_t args[2] = {size, 0};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kPtrVectorResize), self, args, 1, false);
    if (h % 4 == 0) {
        return 0;
    }
    auto& v = *reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(self));
    v.capacity = size;
    return 1;
}

int CompareAll(test::Context& ctx, OnLogicRequestFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kPacketConstruct, 2>()
        .This<kSendDirect, 2>()
        .Fast<kThrowOutOfMemory, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&LogStub));
    test::ScopedJump newStub(msvc6::kOperatorNew, reinterpret_cast<const void*>(&NewStub));
    test::ScopedJump resize(kPtrVectorResize, reinterpret_cast<const void*>(&ResizeStub));
    kit::Compare(
        ctx, "OnLogicRequest", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            ResetArena();
            const std::uint32_t eax = Original_CNetThread_OnLogicRequest(
                static_cast<std::uint32_t>(base + kThis), nullptr, reinterpret_cast<const std::uint8_t*>(base + kMessage));
            std::memcpy(reinterpret_cast<std::uint8_t*>(base + 0x3400), g_arena, 0x400);  // the arena compared too
            return eax;
        },
        [&](std::uintptr_t base, test::Rng&) {
            ResetArena();
            const std::uint32_t eax = ours(static_cast<std::uint32_t>(base + kThis), nullptr,
                                           reinterpret_cast<const std::uint8_t*>(base + kMessage));
            std::memcpy(reinterpret_cast<std::uint8_t*>(base + 0x3400), g_arena, 0x400);
            return eax;
        },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: the sequence byte is stored after counting up.
std::uint32_t __fastcall WrongSequence(std::uint32_t self, void* edx, const std::uint8_t* message) {
    auto* const thread = reinterpret_cast<NetThreadOwnView*>(static_cast<std::uintptr_t>(self));
    ++thread->sequence;
    const std::uint32_t result = CNetThread_OnLogicRequest(self, edx, message);
    --thread->sequence;
    return result;
}

}  // namespace

S3RE_TEST(NetOnLogicRequest_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_OnLogicRequest, 3000), 0);
}

S3RE_TEST(NetOnLogicRequest_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongSequence, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
