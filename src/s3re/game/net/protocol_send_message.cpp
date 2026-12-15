// Lobby::CLobbyProtocol::SendMessage (0x00606ff0, Dirk\protocol.cpp; was
// Lobby_sub_606ff0; r19-part7; our name): (key, const CLMGeneric* message,
// bool direct) ret 0Ch, on a Lobby::CLobbyProtocol (its player index, a
// WCValOrderedVector<CPlayerIndex> of 12-byte entries {vtable, key,
// CPlayerProtocol*}, at +0x20, length +0x34; the listener at +0x3c; the
// statistics below). 19 callers; EAX: callers ignore it.
//
// A local CLMMessageBlock(key, 0) 0x601370. Then:
// - key not 0: the statistics: bytes[GetId] (+0x4c + 4 * id) += GetSize,
//   count[GetId] (+0x450 + 4 * id) += 1 (GetId 0x6021a0, GetSize 0x6021b0).
//   - direct: the message is appended to the block (0x6017f0); +0x48 +=
//     block size (0x601550), +0x44c += block size (again), +0x850 += 1; the
//     listener's slot 0 (&block).
//   - otherwise: +0x48 += GetSize; the player is looked up: a
//     CPlayerIndex(key) 0x6065f0, index = 0, the vector's slot 3 (+0xc;
//     (&probe, 1, &index)) unless the vector is empty; not found (or empty):
//     -1; the probe destroyed (0x606950). The entry at the inlined checked
//     index (watcom::CheckedIndex with bare_resize(1) 0x60a820): its
//     protocol's Send(message) 0x6051a0.
// - key 0 (to every player): for i = 0 while i < length (unsigned): the
//   same statistics, +0x48 += GetSize, entry i's protocol's Send(message)
//   (the inlined checked index cannot leave the range inside the loop; its
//   out-of-range code, with an inlined resize of its own, is left out).
// The block destroyed (0x6014b0). The original's unwinding (FuncInfo
// 0x68ccd8) destroys the probe (0x606950) and the block (0x6014b0); ours
// does the same in __finally blocks. The library's empty error-hook calls
// (0x59f200) are left out.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CPlayerProtocol_Send(void* self, void*,
                                                    std::uint32_t message);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Construct(void* self, void*,
                                                      std::uint32_t a);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Destroy(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessage(
    void* self, void*, const void* message);                                    // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(void* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);         // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);  // game/net/protocol_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uint32_t kMessageIds = 256;

#pragma pack(push, 1)
struct SendEntry {  // Lobby::priv::CPlayerIndex
    std::uint32_t vtable;
    std::uint32_t key;
    std::uint32_t protocol;  // the player's CPlayerProtocol
};
// Lobby::CLobbyProtocol: the fields used here.
struct LobbyProtocolSend {
    std::uint8_t unk00[0x20];
    VectorBase players;                     // +0x20 (length +0x34)
    std::uint32_t listener;                 // +0x3c
    std::uint32_t unk40;                    // +0x40
    std::uint32_t unk44;                    // +0x44
    std::uint32_t bytesSent;                // +0x48 all bytes sent
    std::uint32_t bytesById[kMessageIds];   // +0x4c per message id
    std::uint32_t directBytes;              // +0x44c the bytes sent directly (as blocks)
    std::uint32_t countById[kMessageIds];   // +0x450 messages per id
    std::uint32_t directCount;              // +0x850 the blocks sent directly
};
#pragma pack(pop)
static_assert(sizeof(SendEntry) == 12);
static_assert(offsetof(LobbyProtocolSend, players) == 0x20);
static_assert(offsetof(LobbyProtocolSend, listener) == 0x3c);
static_assert(offsetof(LobbyProtocolSend, bytesSent) == 0x48);
static_assert(offsetof(LobbyProtocolSend, bytesById) == 0x4c);
static_assert(offsetof(LobbyProtocolSend, directBytes) == 0x44c);
static_assert(offsetof(LobbyProtocolSend, countById) == 0x450);
static_assert(offsetof(LobbyProtocolSend, directCount) == 0x850);

constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;  // CLMMessageBlock(key, messageId)
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;    // ~CLMMessageBlock
constexpr std::uintptr_t kMessageBlockSize = 0x00601550;       // CLMMessageBlock::GetSize
constexpr std::uintptr_t kAppendMessage = 0x006017f0;          // CLMMessageBlock::AppendMessage
constexpr std::uintptr_t kPlayerIndexConstruct = 0x006065f0;   // CPlayerIndex(key)
constexpr std::uintptr_t kPlayerIndexDestroy = 0x00606950;     // ~CPlayerIndex
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;      // bare_resize
constexpr std::uintptr_t kPlayerSend = 0x006051a0;             // CPlayerProtocol::Send(message)
constexpr std::uint32_t kSlotFind = 3;                         // the vector's +0xc: (const T*, mode, int* index)
constexpr std::uint32_t kFindMode = 1;
constexpr std::uint32_t kSlotListenerSend = 0;                 // the listener's +0: (CLMMessageBlock*)

using Fn0 = std::uint32_t(__fastcall*)(void* self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

std::uint32_t MessageId(void* message) {
    return reinterpret_cast<Fn0>(protocol::kGetId)(message, nullptr) & 0xff;
}

std::uint32_t MessageSize(void* message) {
    return reinterpret_cast<Fn0>(protocol::kGetSize)(message, nullptr);
}

// The per-id statistics of one message sent. The original calls GetId
// before GetSize (0x607031, 0x607041); the order is spelled out, as the
// compiler may evaluate `bytes[GetId()] += GetSize()` either way.
void CountMessage(LobbyProtocolSend* self, void* message) {
    const std::uint32_t id = MessageId(message);
    self->bytesById[id] += MessageSize(message);
    self->countById[MessageId(message)] += 1;
}

void SendToEntry(LobbyProtocolSend* self, std::uint32_t index, void* message) {
    const auto* entry = static_cast<const SendEntry*>(Ptr(self->players.data + index * sizeof(SendEntry)));
    S3RE_CALL(kPlayerSend, Lobby_CPlayerProtocol_Send)(Ptr(entry->protocol), nullptr, Word(message));
}

// The index of the player `key` in the index (-1: none).
std::int32_t FindPlayer(LobbyProtocolSend* self, std::uint32_t key) {
    SendEntry probe;
    std::int32_t found = -1;
    S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&probe, nullptr, key);
    __try {
        std::uint32_t index = 0;
        if (self->players.length != 0) {
            const auto* vtable = static_cast<const Fn3*>(Ptr(self->players.vtable));
            if (vtable[kSlotFind](&self->players, nullptr, Word(&probe), kFindMode, Word(&index)) != 0) {
                found = static_cast<std::int32_t>(index);
            }
        }
    } __finally {
        S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&probe, nullptr);
    }
    return found;
}

void SendMessage(LobbyProtocolSend* self, std::uint32_t key, void* message, bool direct,
                 framework::CLMMessageBlock* block) {
    if (key != 0) {
        CountMessage(self, message);
        if (direct) {
            S3RE_CALL(kAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(block, nullptr, message);
            self->bytesSent += S3RE_CALL(kMessageBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr);
            self->directBytes += S3RE_CALL(kMessageBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr);
            self->directCount += 1;
            const auto* vtable = static_cast<const Fn1*>(Ptr(*static_cast<const std::uint32_t*>(Ptr(self->listener))));
            vtable[kSlotListenerSend](Ptr(self->listener), nullptr, Word(block));
            return;
        }
        self->bytesSent += MessageSize(message);
        const std::int32_t found = FindPlayer(self, key);
        VectorBase* const players = &self->players;
        const std::uint32_t index = watcom::CheckedIndex(players, found, [players] {
            return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(players), nullptr, 1);
        });
        SendToEntry(self, index, message);
        return;
    }
    for (std::uint32_t i = 0; i < self->players.length; ++i) {
        CountMessage(self, message);
        self->bytesSent += MessageSize(message);
        SendToEntry(self, i, message);
    }
}

}  // namespace

using SendMessageFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, void* message,
                                                 std::uint32_t direct);

// Purpose: Sends a lobby protocol message to one player (queued in its
// protocol, or directly as a block through the listener) or to every
// player (key 0), counting the bytes and messages sent per message id.
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(void* self, void* /*edx*/, std::uint32_t key, void* message,
                                                          std::uint32_t direct) {
    framework::CLMMessageBlock block;
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(&block, nullptr, key, 0);
    __try {
        SendMessage(static_cast<LobbyProtocolSend*>(self), key, message, static_cast<std::uint8_t>(direct) != 0,
                    &block);
    } __finally {
        S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(&block, nullptr);
    }
    return 0;
}

S3RE_HOOK(0x00606ff0, Lobby_CLobbyProtocol_SendMessage, SendMessageFn, Original_Lobby_CLobbyProtocol_SendMessage,
          Lobby_CLobbyProtocol_SendMessage);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CLobbyProtocol at scene 0x100 (random
// statistics), its player index (the real WCValOrderedVector<CPlayerIndex>
// vtable, so the lookup is the real slot 3) holding 0..5 entries at 0x1000
// (capacity 0 now and then), the listener a fake thiscall object at 0xc00, a
// message (CLMGeneric) at 0xd00 whose bytes are at 0xe00. The key: one of
// the entries' keys, another one, or 0; direct random. CPlayerProtocol::Send
// 0x6051a0 is a recording stub. Compared: the scene, the heap, the logs.
// EAX is not compared (callers ignore it).
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kProtocol = 0x100;
constexpr std::size_t kListener = 0xc00;
constexpr std::size_t kMessage = 0xd00;
constexpr std::size_t kMessageBytes = 0xe00;
constexpr std::size_t kEntries = 0x1000;

void Compare(test::Context& ctx, SendMessageFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kProtocol, sizeof(LobbyProtocolSend));
        const std::uint32_t count = rng.Below(6);
        std::vector<std::uint32_t> keys;
        for (std::uint32_t i = 0; i < count; ++i) {
            keys.push_back(1 + rng.Below(20));
        }
        const std::uint8_t id = static_cast<std::uint8_t>(rng.Next32());
        const std::uint32_t payload = rng.Below(16);
        std::uint32_t key = 0;
        if (rng.Chance(2, 3)) {
            key = !keys.empty() && rng.Chance(3, 4) ? keys[rng.Below(count)] : 1 + rng.Below(20);
        }
        const std::uint32_t direct = rng.Chance(1, 3) ? (rng.Chance(1, 2) ? 1 : 0x100) : 0;
        const bool noCapacity = count == 0 && rng.Chance(1, 2);
        const std::uint32_t seed = rng.Next32();
        auto run = [&](SendMessageFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, kPlayerSend>();
            test::scene::ThisSlot(kSlotListenerSend * 4, 1);
            test::scene::RunOptions options;
            options.seed = seed;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* p = reinterpret_cast<LobbyProtocolSend*>(test::scene::ScenePtr(kProtocol));
                    p->players.vtable = vtables::kWCValOrderedVector_LobbyPlayerIndex;
                    p->players.data = noCapacity ? 0 : test::scene::SceneAt(kEntries);
                    p->players.capacity = noCapacity ? 0 : 8;
                    p->players.filled = static_cast<std::int32_t>(count);
                    p->players.length = count;
                    p->players.grow = 5;
                    for (std::uint32_t i = 0; i < count; ++i) {
                        auto* e = reinterpret_cast<SendEntry*>(test::scene::ScenePtr(kEntries + i * 12));
                        e->vtable = vtables::kCPlayerIndex;
                        e->key = keys[i];
                        e->protocol = 0x7000 + i;
                    }
                    p->listener = test::scene::SceneAt(kListener);
                    test::scene::Put32(kListener, test::scene::ThisVtableAddress());
                    std::uint8_t* bytes = test::scene::ScenePtr(kMessageBytes);
                    const std::uint32_t size = 4 + payload;
                    bytes[0] = id;
                    bytes[1] = 0;
                    bytes[2] = static_cast<std::uint8_t>(size);
                    bytes[3] = 0;
                    for (std::uint32_t i = 0; i < payload; ++i) {
                        bytes[4 + i] = static_cast<std::uint8_t>(i * 37 + id);
                    }
                    test::scene::Put32(kMessage, vtables::kCLMGeneric);
                    test::scene::Put32(kMessage + 4, 0);
                    test::scene::Put32(kMessage + 8, test::scene::SceneAt(kMessageBytes));
                    test::scene::Put32(kMessage + 0xc, size);
                    test::scene::Put32(kMessage + 0x10, size);
                    f(p, nullptr, key, test::scene::ScenePtr(kMessage), direct);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_SendMessage);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "SendMessage", n)) {
            return;
        }
    }
}

// Wrong: the direct count is not counted.
std::uint32_t __fastcall WrongSendMessage(void* self, void* edx, std::uint32_t key, void* message,
                                          std::uint32_t direct) {
    const std::uint32_t before = static_cast<LobbyProtocolSend*>(self)->directCount;
    Lobby_CLobbyProtocol_SendMessage(self, edx, key, message, direct);
    static_cast<LobbyProtocolSend*>(self)->directCount = before;
    return 0;
}

}  // namespace

S3RE_TEST(LobbySendMessage_MatchOriginal) {
    Compare(ctx, &Lobby_CLobbyProtocol_SendMessage, 2000);
}

S3RE_TEST(LobbySendMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongSendMessage, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
