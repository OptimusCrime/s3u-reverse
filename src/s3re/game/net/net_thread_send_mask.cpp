// CNetThread::SendToPlayerMask (0x0046c6e0, Dirk\Net.cpp; was Net_sub_46c6e0;
// r18-part3). thiscall (const message*) ret 4; only caller Net_sub_46ac80.
//
//   A local WCValSortedVector<int> (WCBareVectorBase<int>(10) 0x437730,
//   length 0, grow 5, vtable 0x655a0c). The message (its size is the byte
//   at +2) copied behind a dword in a 0x400-byte frame buffer, the dword =
//   CNetThread::Crc32(copy, size / 4) 0x46dbd0. The local assigned from
//   GameSettings::SortedPlayerIdsOfType1 0x434cd0 (a temporary; the inlined
//   operator=: resize(0) 0x429a00 and on success a positive length set to
//   0, DwordVector_Assign 0x463ab0; the temporary destroyed inline: the
//   WCBareVectorBase<int> vtable, with a block the empty hook 0x59f200 and
//   operator delete). Then for each player i < 20 whose bit is set in the
//   message's dword +8, when the local is not empty and contains i (its
//   slot 3 find(&i, 0, &found)): the object +0x98's slot 4 (NetPlayer
//   0x49fbb0 of GameSettings::PlayerSetupById(i) 0x435390, 0, &crc, size +
//   4): probably sends the checksummed message to that player. The local
//   destroyed inline at the end. EAX: unused by the caller (not compared).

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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIntVector_ConstructBare(void* self, void*,
                                                   std::uint32_t capacity);  // game/framework/framework_small.cpp
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
::s3re::game::DirkPlayer* __fastcall GameSettings_PlayerSetupById(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id);             // game/ui/game_settings_players.cpp
std::uint32_t __fastcall DirkPlayer_NetPlayer(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIntVectorConstruct = 0x00437730;  // WCBareVectorBase<int>(capacity)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;               // CNetThread::Crc32(data, dwords)
constexpr std::uintptr_t kSortedIds = 0x00434cd0;           // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;     // watcom::PtrVector::resize
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;   // DwordVector_Assign
constexpr std::uintptr_t kEmptyHook = 0x0059f200;           // NoOp (the vector's empty hook)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;     // GameSettings::PlayerSetupById(id)
constexpr std::uintptr_t kNetPlayer = 0x0049fbb0;           // Dirk::CPlayer::NetPlayer

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr int kPlayers = 20;
constexpr std::uint32_t kFindSlot = 3;  // WCValSortedVector<int>: find(&value, occurrence, &found)
constexpr std::uint32_t kSendSlot = 4;  // the sender object (+0x98)
constexpr std::size_t kFrameBuffer = 0x400;

#pragma pack(push, 1)
struct NetMessageHead {
    std::uint8_t unk00[2];
    std::uint8_t size;  // +2 bytes of the whole message
    std::uint8_t unk03[5];
    std::uint32_t players;  // +8 bit i: player i
};
struct NetThreadSendView {
    std::uint8_t unk000[0x98];
    std::uint32_t sender;  // +0x98 an object (slot 4: send to a net player)
};
#pragma pack(pop)
static_assert(offsetof(NetMessageHead, players) == 8);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}
std::uint32_t Slot(std::uint32_t object, std::uint32_t slot) {
    const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable + 4 * slot));
}

// The inlined ~WCBareVectorBase<int>.
std::uint32_t DestroyIntVector(watcom::VectorBase& v) {
    v.vtable = vtables::kWCBareVectorBase_int;
    if (v.data == 0) {
        return 0;
    }
    S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&v), nullptr);
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)));
}

}  // namespace

using SendToPlayerMaskFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const NetMessageHead* message);

std::uint32_t __fastcall CNetThread_SendToPlayerMask(std::uint32_t self, void* edx, const NetMessageHead* message);

S3RE_HOOK(0x0046c6e0, CNetThread_SendToPlayerMask, SendToPlayerMaskFn, Original_CNetThread_SendToPlayerMask,
          CNetThread_SendToPlayerMask);

// Purpose: Probably sends a message, with a checksum in front, to each
// player named in its player mask who is a network player of the game.
std::uint32_t __fastcall CNetThread_SendToPlayerMask(std::uint32_t self, void*, const NetMessageHead* message) {
    watcom::VectorBase ids{};
    S3RE_CALL(kIntVectorConstruct, WCIntVector_ConstructBare)(&ids, nullptr, kLocalCapacity);
    ids.grow = kLocalGrow;
    ids.length = 0;
    ids.vtable = vtables::kWCValSortedVector_int;

    // 0x46c730: the checksummed copy.
    struct {
        std::uint32_t crc;
        std::uint8_t bytes[kFrameBuffer];
    } packet;
    const std::uint32_t size = message->size;
    std::memcpy(packet.bytes, message, size);
    packet.crc = S3RE_CALL(kCrc32, CNetThread_Crc32)(self, nullptr, Word(packet.bytes), size >> 2);

    // 0x46c759: ids = GameSettings::SortedPlayerIdsOfType1().
    watcom::VectorBase found;
    const std::uint32_t result = Word(S3RE_CALL(kSortedIds, GameSettings_SortedPlayerIdsOfType1)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr,
        reinterpret_cast<watcom::VectorBase*>(&found)));
    if (result != Word(&ids)) {
        if (S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&ids),
                                                                  nullptr, 0) != 0 &&
            ids.length > 0) {
            ids.length = 0;
        }
        S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
            reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
            reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(result)));
    }
    DestroyIntVector(found);

    // 0x46c7dd: the players in the mask.
    const auto* const thread = reinterpret_cast<const NetThreadSendView*>(static_cast<std::uintptr_t>(self));
    std::uint32_t bit = 1;
    for (int player = 0; player < kPlayers; ++player, bit <<= 1) {
        if ((message->players & bit) == 0) {
            continue;
        }
        std::uint32_t where = 0;
        if (ids.length == 0) {
            continue;
        }
        if (reinterpret_cast<Member3>(Slot(Word(&ids), kFindSlot))(Word(&ids), nullptr, Word(&player), 0,
                                                                   Word(&where)) == 0) {
            continue;
        }
        const std::uint32_t sender = thread->sender;
        const std::uint32_t setup = Word(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr,
            static_cast<std::uint32_t>(player)));
        const std::uint32_t netPlayer = S3RE_CALL(kNetPlayer, DirkPlayer_NetPlayer)(setup, nullptr);
        reinterpret_cast<Member4>(Slot(sender, kSendSlot))(thread->sender, nullptr, netPlayer, 0, Word(&packet),
                                                           size + 4);
    }
    return DestroyIntVector(ids);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kMessage = 0x3000;   // the message (up to 255 bytes)
constexpr std::size_t kIdSource = 0x3200;  // count byte, then up to 12 id bytes for the stub
constexpr std::size_t kSenderVt = 0x3300;  // the sender's vtable (8 slots)
constexpr std::size_t kSender = 0x3340;    // the sender object

// GameSettings::SortedPlayerIdsOfType1: a sorted WCValSortedVector<int> of
// the ids listed at kIdSource, in a heap block.
std::uint32_t __fastcall SortedIdsStub(std::uint32_t self, void*, std::uint32_t resultAddress) {
    const std::uint32_t args[2] = {resultAddress, 0};
    kit::Record(static_cast<std::uint32_t>(kSortedIds), self, args, 1, false);
    const auto* const source = reinterpret_cast<const std::uint8_t*>(kit::Current().base + kIdSource);
    auto& v = *reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(resultAddress));
    const std::uint32_t count = source[0] % 13;
    int values[12] = {};
    for (std::uint32_t i = 0; i < count; ++i) {
        values[i] = source[1 + i] % 24;
    }
    std::sort(values, values + count);
    v.vtable = vtables::kWCValSortedVector_int;
    v.unk04 = 0;
    v.capacity = 12;
    v.filled = static_cast<std::int32_t>(count);
    v.length = count;
    v.grow = 5;
    v.data = source[13] % 8 == 0 && count == 0 ? 0 : Word(msvc6::GameOperatorNew(12 * 4));
    if (v.data != 0) {
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)), values, sizeof(values));
    }
    return resultAddress;
}

// CNetThread::Crc32: records a hash of the dwords it would read (the frame
// bytes behind a short message are uninitialized).
std::uint32_t __fastcall CrcStub(std::uint32_t self, void*, std::uint32_t data, std::uint32_t dwords) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < dwords * 4; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(data))[i]) * 16777619u;
    }
    const std::uint32_t args[3] = {data, dwords, hash};
    return kit::Record(static_cast<std::uint32_t>(kCrc32), self, args, 3, false);
}

// The sender's slot 4: records its arguments and a hash of the packet.
std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t player, std::uint32_t zero,
                                  std::uint32_t packet, std::uint32_t size) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < size; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(packet))[i]) * 16777619u;
    }
    const std::uint32_t args[5] = {player, zero, size, hash, 0};
    return kit::Record(0xf0000000u + 4 * kSendSlot, self, args, 4, false);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    b[kMessage + 2] = static_cast<std::uint8_t>(r.Below(256));
    if (r.Chance(1, 3)) {
        kit::Put(b, kMessage + 8, r.Next32() & 0xfffff);
    }
    for (std::uint32_t slot = 0; slot < 8; ++slot) {
        kit::Put(b, kSenderVt + 4 * slot, slot == kSendSlot ? Word(reinterpret_cast<const void*>(&SendStub)) : 0);
    }
    kit::Link(b, kSender, kSenderVt);
    kit::Link(b, kThis + 0x98, kSender);
}

int CompareAll(test::Context& ctx, SendToPlayerMaskFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kPlayerSetupById, 1>().This<kNetPlayer, 0>();
    test::ScopedJump crc(kCrc32, reinterpret_cast<const void*>(&CrcStub));
    test::ScopedJump ids(kSortedIds, reinterpret_cast<const void*>(&SortedIdsStub));
    kit::Compare(
        ctx, "SendToPlayerMask", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_SendToPlayerMask(static_cast<std::uint32_t>(base + kThis), nullptr,
                                                        reinterpret_cast<const NetMessageHead*>(base + kMessage));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours(static_cast<std::uint32_t>(base + kThis), nullptr,
                        reinterpret_cast<const NetMessageHead*>(base + kMessage));
        },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: an extra send to player 0 when its bit is set.
std::uint32_t __fastcall WrongSize(std::uint32_t self, void* edx, const NetMessageHead* message) {
    NetMessageHead copy;
    std::memcpy(&copy, message, sizeof(copy));
    (void)edx;
    const auto* const thread = reinterpret_cast<const NetThreadSendView*>(static_cast<std::uintptr_t>(self));
    if ((message->players & 1) != 0) {
        const std::uint32_t netPlayer = Call0(kNetPlayer, Call1(kPlayerSetupById, g_gameSettings.address(), 0));
        reinterpret_cast<Member4>(Slot(thread->sender, kSendSlot))(thread->sender, nullptr, netPlayer, 0, 0, 0);
    }
    return CNetThread_SendToPlayerMask(self, nullptr, message);
}

}  // namespace

S3RE_TEST(NetSendToPlayerMask_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_SendToPlayerMask, 1500), 0);
}

S3RE_TEST(NetSendToPlayerMask_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongSize, 1500) > 0);
}

}  // namespace s3re::game
