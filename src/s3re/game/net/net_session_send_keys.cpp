// CNetSession::SendTypedKeys (0x00471ed0; was Net_sub_471ed0; Dirk\Net.cpp,
// wip/r18-part4). thiscall (WCValOrderedVector<unsigned short>* keys) ret 4;
// the only caller is Menus::CNetThread::SendTypedKeys 0x462650 (ours), which
// passes the keys the local player typed in the game setup's chat.
//
// The frame holds one message object: a WCValSortedVector<int> (bare
// constructor 0x437730(10), grow 5, length 0, vtable 0x655a0c; never used
// otherwise) followed by the packet at +0x1c:
//   +0x1c type 0x1b, +0x1d not written, +0x1e the low byte of the packet
//   size ((count + 2) * 2), +0x1f not written, +0x20 the keys (16 bits each).
// The keys are copied with the inlined bounds-checked operator[] (loop
// i = 0 .. length - 1, the length re-read each step). The packet goes
// through the local player (+0xf8) slot 4 (to 0, flags 1, packet,
// count * 2 + 4). The message is destroyed inline: vtable 0x655a5c, the
// (empty) error hook 0x59f200 and operator delete on the block, if any.
// EAX: operator delete's, or 0 without a block.
//
// Paths of the inlined operator[] that the loop can't reach are left out:
// an index outside 0 .. length - 1 (the empty vector's resize(1) 0x4731e0
// and its slot-1 call, the clamp to the last element). They would need a
// length of 0x80000001 or more, which overflows the frame first.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the packet's bytes +1 and +3 are never written by the original, so it
// sends two bytes of its own stack; ours sends 0. The receiver
// (CNetSession's message handling) reads the type byte and the keys only.
// Known difference: more than 1022 keys overflow the original's frame
// (the keys run into its EH record and saved registers); ours copies at
// most 1022 and sends the same size. The typed keys of one menu tick are
// a handful.

#include "game/call.h"
#include "game/net/net_session_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_ConstructBare(void* self, void*,
                                                   std::uint32_t capacity);  // game/framework/framework_small.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x00437730;  // WCBareVectorBase<int>(capacity) (verified)
constexpr std::uint32_t kRecipientsCapacity = 10;
constexpr std::uint32_t kRecipientsGrow = 5;
constexpr std::uint8_t kMessageTypedKeys = 0x1b;
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kMaxKeys = 1022;  // the room in the original's frame
constexpr std::uint32_t kSendSlot = 4;    // DirectX::CLocalPlayer: send
constexpr std::uint32_t kSendTo = 0;      // everyone
constexpr std::uint32_t kSendGuaranteed = 1;

#pragma pack(push, 1)
struct KeysMessage {
    VectorBase recipients;  // +0x00 WCValSortedVector<int>, probably the recipients (unused here)
    std::uint8_t type;      // +0x1c
    std::uint8_t unk1d;     // never written (see the header)
    std::uint8_t size;      // +0x1e the packet size's low byte
    std::uint8_t unk1f;     // never written
    std::uint16_t keys[kMaxKeys];  // +0x20
};
// The members of CNetSession used here.
#pragma pack(pop)
static_assert(offsetof(KeysMessage, type) == 0x1c);
static_assert(offsetof(KeysMessage, keys) == 0x20);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

}  // namespace

std::uint32_t __fastcall CNetSession_SendTypedKeys(net::NetSession* self, void* edx, const VectorBase* keys);
using SendTypedKeysFn = decltype(&CNetSession_SendTypedKeys);

S3RE_HOOK(0x00471ed0, CNetSession_SendTypedKeys, SendTypedKeysFn, Original_CNetSession_SendTypedKeys,
          CNetSession_SendTypedKeys);

// Purpose: Sends the keys the local player typed in the network game setup
// (its chat line) to the other players as a message of type 0x1b.
std::uint32_t __fastcall CNetSession_SendTypedKeys(net::NetSession* self, void*, const VectorBase* keys) {
    KeysMessage message{};
    S3RE_CALL(kIntVectorConstruct, WCIntVector_ConstructBare)(&message.recipients, nullptr, kRecipientsCapacity);
    message.recipients.grow = kRecipientsGrow;
    message.recipients.length = 0;
    message.recipients.vtable = vtables::kWCValSortedVector_int;
    message.type = kMessageTypedKeys;
    message.size = static_cast<std::uint8_t>((static_cast<std::uint8_t>(keys->length) + 2) * 2);
    // 0x471f3d..0x471fad: the keys, through the inlined operator[].
    for (std::uint32_t i = 0; i < keys->length && i < kMaxKeys; ++i) {
        message.keys[i] = reinterpret_cast<const std::uint16_t*>(static_cast<std::uintptr_t>(keys->data))[i];
    }
    const std::uint32_t count = keys->length;
    const std::uint32_t player = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<const net::NetSession*>(self)->local_player));
    const std::uint32_t send =
        reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(
            static_cast<std::uintptr_t>(player))))[kSendSlot];
    using SendFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t to, std::uint32_t flags,
                                              std::uint32_t data, std::uint32_t size);
    reinterpret_cast<SendFn>(send)(player, nullptr, kSendTo, kSendGuaranteed, Word(&message.type),
                                   count * 2 + kHeaderBytes);
    // 0x471fd1..0x472004: ~WCBareVectorBase<int> inlined.
    message.recipients.vtable = vtables::kWCBareVectorBase_int;
    if (message.recipients.data == 0) {
        return 0;
    }
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(message.recipients.data)));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the session at kThis in a random
// buffer, the keys vector and its block in the buffer, operator new/delete
// recording stubs (new: a block in the buffer, or null), the send a
// recording stub that hashes the packet without its two unwritten bytes.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kKeys = 0x2000;        // the keys vector
constexpr std::size_t kKeyBlock = 0x2100;    // its block (up to 200 keys)
constexpr std::size_t kNewBlock = 0x2300;    // operator new's block (40 bytes)
constexpr std::size_t kPlayer = 0x2c00;      // the local player
constexpr std::size_t kSendVtable = 0x3b00;  // its vtable (slot 4: SendStub)
constexpr std::size_t kFlags = 0x2f00;       // per-case choices

std::uint32_t BufferAddress(std::size_t offset) {
    return static_cast<std::uint32_t>(kit::Current().base + offset);
}

std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t to, std::uint32_t flags,
                                  std::uint32_t data, std::uint32_t size) {
    std::uint32_t hash = 0x811c9dc5u;
    for (std::uint32_t i = 0; i < size; ++i) {
        const std::uint8_t byte =
            (i == 1 || i == 3) ? 0 : reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(data))[i];
        hash = (hash ^ byte) * 16777619u;
    }
    const std::uint32_t args[4] = {to, flags, hash, size};
    return kit::Record(0xf1000010u, self, args, 4, false);
}

std::uint32_t Effects(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == msvc6::kOperatorNew) {
        const bool fails = (*reinterpret_cast<const std::uint32_t*>(kit::Current().base + kFlags) & 7) == 0;
        return fails ? 0 : BufferAddress(kNewBlock);
    }
    return call.callee ^ call.self;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kFlags, r.Next32());
    kit::Link(b, kThis + 0xf8, kPlayer);
    kit::Link(b, kPlayer, kSendVtable);
    kit::Put(b, kSendVtable + 4 * kSendSlot, Word(reinterpret_cast<const void*>(&SendStub)));
    kit::Link(b, kKeys + offsetof(VectorBase, data), kKeyBlock);
    const std::uint32_t length = r.Chance(1, 6) ? 0 : (r.Chance(1, 4) ? r.Range(120, 200) : r.Below(20));
    kit::Put(b, kKeys + offsetof(VectorBase, length), length);
}

using Fn = SendTypedKeysFn;

void CompareAll(test::Context& ctx, Fn ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>();
    kit::Compare(
        ctx, "CNetSession::SendTypedKeys", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetSession_SendTypedKeys(reinterpret_cast<net::NetSession*>(base + kThis), nullptr,
                                                      reinterpret_cast<const VectorBase*>(base + kKeys));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours(test::AnyPointer(base + kThis), nullptr, reinterpret_cast<const VectorBase*>(base + kKeys));
        },
        0xffffffffu, Effects);
}

// Wrong: the last key changed.
std::uint32_t __fastcall WrongSend(std::uintptr_t self, void* edx, const VectorBase* keys) {
    VectorBase shorter = *keys;
    if (shorter.length != 0) {
        auto* const block = reinterpret_cast<std::uint16_t*>(static_cast<std::uintptr_t>(shorter.data));
        const std::uint16_t last = block[shorter.length - 1];
        block[shorter.length - 1] = static_cast<std::uint16_t>(last ^ 1);
        const std::uint32_t result = CNetSession_SendTypedKeys(reinterpret_cast<net::NetSession*>(self), edx, keys);
        block[shorter.length - 1] = last;
        return result;
    }
    return CNetSession_SendTypedKeys(reinterpret_cast<net::NetSession*>(self), edx, keys);
}

}  // namespace

S3RE_TEST(NetSessionSendKeys_MatchOriginal) {
    CompareAll(ctx, &CNetSession_SendTypedKeys, 400);
}

S3RE_TEST(NetSessionSendKeys_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, test::AnyFunction(&WrongSend), 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
