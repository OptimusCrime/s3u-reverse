// Lobby::CLobbyProtocol::OnOpenConnection (0x00609600; was Lobby_sub_609600;
// r19-part7; our name): (key, const CLMGeneric* message, bool accept) ret
// 0Ch, on a Lobby::CLobbyProtocol (its player index, a
// WCValOrderedVector<CPlayerIndex> of 12-byte entries {vtable, key,
// CPlayerProtocol*}, at +0x20, length +0x34; the three open arguments at
// +0x3c). Called by the receive code 0x6081b0 for a CLMOpenConnection.
//
// - The player is not in the index (HasPlayer 0x608ee0, AL 0) and accept:
//   a CPlayerIndex(key) 0x6065f0 is inserted at the end (insertAt(length,
//   &probe) 0x60a9d0), the probe destroyed (0x606950); the player is looked
//   up (a second probe, index 0, the vector's slot 3 (&probe, 1, &index)
//   unless empty; not found: -1; destroyed); the entry at the inlined
//   checked index (watcom::CheckedIndex with bare_resize(1) 0x60a820):
//   Answer(+0x3c, +0x40, +0x44, 1, ReadMessageDword(message) 0x5e9b60)
//   0x606a10.
// - Otherwise: the player looked up the same way; the entry at the inlined
//   checked index, whose empty-vector resize is inlined here: with capacity
//   0, a block of one entry (operator new(12); null: index 0 at once), the
//   min(filled, 1) entries copied (0x606630), the old `filled` destroyed
//   (slot 0 with 0), the old block freed, filled = that count, capacity 1,
//   a length above 1 clamped to 1; then the vector's slot 1 (0), length 1,
//   index 0. Its protocol's ReceivedOpenConnection(ReadMessageDword(message),
//   accept) 0x605e90.
// The original's unwinding (FuncInfo 0x68d5a8) destroys a live probe
// (0x606950); ours does the same in __finally blocks. (Its state 3, a copy
// constructor of the inlined resize throwing, cannot happen: 0x606630 does
// not throw.) The library's empty error-hook calls (0x59f200) are left out.

#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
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
std::uint32_t __fastcall Lobby_CPlayerIndex_Construct(void* self, void*,
                                                      std::uint32_t a);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Destroy(void* self, void*);  // game/net/protocol_players.cpp
void* __fastcall Lobby_CPlayerIndex_Copy(void* selfPtr, void*,
                                         const void* otherPtr);  // game/net/protocol_player_index_copy.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void*,
                                                        std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword(void* self, void*);          // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Answer(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t c, std::uint32_t accept,
                                                   std::uint32_t value);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedOpenConnection(
    void* self, void*, std::uint32_t value, std::uint32_t flag);  // game/net/protocol_player_state.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                         std::int32_t index,
                                                         std::uint32_t value);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

#pragma pack(push, 1)
struct OpenEntry {  // Lobby::priv::CPlayerIndex
    std::uint32_t vtable;
    std::uint32_t key;
    std::uint32_t protocol;  // the player's CPlayerProtocol
};
struct LobbyProtocolOpen {
    std::uint8_t unk00[0x20];
    VectorBase players;          // +0x20 (length +0x34)
    std::uint32_t openArgs[3];   // +0x3c the arguments of CPlayerIndex::Open / Answer
};
#pragma pack(pop)
static_assert(sizeof(OpenEntry) == 12);
static_assert(offsetof(LobbyProtocolOpen, openArgs) == 0x3c);

constexpr std::uintptr_t kHasPlayer = 0x00608ee0;            // CLobbyProtocol::HasPlayer(key) -> AL
constexpr std::uintptr_t kPlayerIndexConstruct = 0x006065f0; // CPlayerIndex(key)
constexpr std::uintptr_t kPlayerIndexCopy = 0x00606630;      // CPlayerIndex copy constructor
constexpr std::uintptr_t kPlayerIndexDestroy = 0x00606950;   // ~CPlayerIndex
constexpr std::uintptr_t kPlayerIndexAnswer = 0x00606a10;    // CPlayerIndex::Answer(a, b, c, accept, value)
constexpr std::uintptr_t kPlayerIndexInsertAt = 0x0060a9d0;  // insertAt(index, const CPlayerIndex*)
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;    // bare_resize
constexpr std::uintptr_t kReadMessageDword = 0x005e9b60;     // Lobby::ReadMessageDword
constexpr std::uintptr_t kReceivedOpenConnection = 0x00605e90;  // CPlayerProtocol member (value, bool)
constexpr std::uint32_t kSlotFind = 3;                       // the vector's +0xc: (const T*, mode, int* index)
constexpr std::uint32_t kFindMode = 1;
constexpr std::uint32_t kSlotLengthChanged = 1;              // the vector's +4: (0)
constexpr std::uint32_t kAnswerAccept = 1;

using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

// The index of the player `key` (-1: none), through a probe CPlayerIndex.
std::int32_t FindPlayer(VectorBase* players, std::uint32_t key) {
    OpenEntry probe;
    std::int32_t found = -1;
    S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&probe, nullptr, key);
    __try {
        std::uint32_t index = 0;
        if (players->length != 0) {
            const auto* vtable = static_cast<const Fn3*>(Ptr(players->vtable));
            if (vtable[kSlotFind](players, nullptr, Word(&probe), kFindMode, Word(&index)) != 0) {
                found = static_cast<std::int32_t>(index);
            }
        }
    } __finally {
        S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&probe, nullptr);
    }
    return found;
}

void CallLengthChanged(VectorBase* players) {
    const auto* vtable = static_cast<const Fn1*>(Ptr(players->vtable));
    vtable[kSlotLengthChanged](players, nullptr, 0);
}

// The second branch's inlined checked index, with its own copy of the
// bare resize to one entry.
std::uint32_t CheckedIndexInlineResize(VectorBase* players, std::int32_t index) {
    const auto last = static_cast<std::int32_t>(players->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (players->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (players->capacity == 0) {
        const std::int32_t keep = players->filled < 1 ? players->filled : 1;
        void* const block = msvc6::GameOperatorNew(sizeof(OpenEntry));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t offset = static_cast<std::uint32_t>(i) * sizeof(OpenEntry);
            S3RE_CALL(kPlayerIndexCopy, Lobby_CPlayerIndex_Copy)(static_cast<std::uint8_t*>(block) + offset,
                                                                 nullptr, Ptr(players->data + offset));
        }
        for (std::int32_t i = 0; i < players->filled; ++i) {
            void* const element = Ptr(players->data + static_cast<std::uint32_t>(i) * sizeof(OpenEntry));
            const auto* vtable = static_cast<const Fn1*>(Ptr(*static_cast<const std::uint32_t*>(element)));
            vtable[0](element, nullptr, 0);
        }
        msvc6::GameOperatorDelete(Ptr(players->data));
        players->filled = keep;
        players->data = Word(block);
        players->capacity = 1;
        if (players->length > 1) {
            players->length = 1;
        }
    }
    CallLengthChanged(players);
    players->length = 1;
    return 0;
}

const OpenEntry* EntryAt(const VectorBase* players, std::uint32_t index) {
    return static_cast<const OpenEntry*>(Ptr(players->data + index * sizeof(OpenEntry)));
}

}  // namespace

using OnOpenConnectionFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, void* message,
                                                      std::uint32_t accept);

// Purpose: Handles a lobby player's request to open a connection: a new
// player (when accepted) is added to the index and answered; a known one's
// protocol takes the request.
std::uint32_t __fastcall Lobby_CLobbyProtocol_OnOpenConnection(void* self, void* /*edx*/, std::uint32_t key,
                                                               void* message, std::uint32_t accept) {
    auto* const p = static_cast<LobbyProtocolOpen*>(self);
    VectorBase* const players = &p->players;
    const bool known =
        static_cast<std::uint8_t>(S3RE_CALL(kHasPlayer, Lobby_CLobbyProtocol_HasPlayer)(self, nullptr, key)) != 0;
    if (!known && static_cast<std::uint8_t>(accept) != 0) {
        OpenEntry probe;
        S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&probe, nullptr, key);
        __try {
            S3RE_CALL(kPlayerIndexInsertAt, watcom::LobbyPlayerIndexVector_InsertAt)(
                reinterpret_cast<watcom::VectorBase*>(players), nullptr, players->length, Word(&probe));
        } __finally {
            S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&probe, nullptr);
        }
        const std::int32_t found = FindPlayer(players, key);
        const std::uint32_t index = watcom::CheckedIndex(players, found, [players] {
            return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(players), nullptr, 1);
        });
        const OpenEntry* const entry = EntryAt(players, index);
        const std::uint32_t value = S3RE_CALL(kReadMessageDword, Lobby_ReadMessageDword)(message, nullptr);
        return S3RE_CALL(kPlayerIndexAnswer, Lobby_CPlayerIndex_Answer)(const_cast<OpenEntry*>(entry), nullptr,
                                                                        p->openArgs[0], p->openArgs[1],
                                                                        p->openArgs[2], kAnswerAccept, value);
    }
    const std::int32_t found = FindPlayer(players, key);
    const std::uint32_t index = CheckedIndexInlineResize(players, found);
    const OpenEntry* const entry = EntryAt(players, index);
    const std::uint32_t value = S3RE_CALL(kReadMessageDword, Lobby_ReadMessageDword)(message, nullptr);
    return S3RE_CALL(kReceivedOpenConnection, Lobby_CPlayerProtocol_ReceivedOpenConnection)(
        Ptr(entry->protocol), nullptr, value, accept);
}

S3RE_HOOK(0x00609600, Lobby_CLobbyProtocol_OnOpenConnection, OnOpenConnectionFn,
          Original_Lobby_CLobbyProtocol_OnOpenConnection, Lobby_CLobbyProtocol_OnOpenConnection);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CLobbyProtocol at scene 0x100 (random), its
// player index (the real WCValOrderedVector<CPlayerIndex> vtable: the real
// find, insertAt and resizes) with 0..5 entries at 0x1000 (often capacity 0
// for an empty one, sometimes `filled` above the length), a message whose
// payload dword is read. The key: one of the entries' keys or another one;
// accept random (also with junk in the upper bytes). Stubs: Answer 0x606a10
// and ReceivedOpenConnection 0x605e90 (recording; EAX random). Compared:
// EAX, the scene, the heap, the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kProtocol = 0x100;
constexpr std::size_t kMessage = 0xd00;
constexpr std::size_t kMessageBytes = 0xe00;
constexpr std::size_t kEntries = 0x1000;

std::uint32_t g_stubResult = 0;

void Compare(test::Context& ctx, OnOpenConnectionFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kProtocol, sizeof(LobbyProtocolOpen));
        const std::uint32_t count = rng.Below(6);
        std::vector<std::uint32_t> keys;
        for (std::uint32_t i = 0; i < count; ++i) {
            keys.push_back(1 + rng.Below(20));
        }
        const std::uint32_t key =
            !keys.empty() && rng.Chance(1, 2) ? keys[rng.Below(count)] : 1 + rng.Below(20);
        const std::uint32_t accept = (rng.Next32() & 0xffffff00u) | (rng.Chance(2, 3) ? 1 : 0);
        const bool noCapacity = count == 0 && rng.Chance(2, 3);
        const std::int32_t filled =
            noCapacity ? 0 : static_cast<std::int32_t>(count + (rng.Chance(1, 4) ? rng.Below(2) : 0));
        const std::uint32_t value = rng.Next32();
        g_stubResult = rng.Next32();
        auto run = [&](OnOpenConnectionFn f) {
            test::CalleeStubs stubs;
            stubs.Install<5, kPlayerIndexAnswer>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_stubResult; });
            stubs.Install<2, kReceivedOpenConnection>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_stubResult ^ 0x5a5a; });
            test::scene::RunOptions options;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* p = reinterpret_cast<LobbyProtocolOpen*>(test::scene::ScenePtr(kProtocol));
                    p->players.vtable = vtables::kWCValOrderedVector_LobbyPlayerIndex;
                    p->players.unk04 = 0;
                    p->players.data = noCapacity ? 0 : test::scene::SceneAt(kEntries);
                    p->players.capacity = noCapacity ? 0 : 8;
                    p->players.filled = filled;
                    p->players.length = count;
                    p->players.grow = 5;
                    for (std::int32_t i = 0; i < filled; ++i) {
                        auto* e = reinterpret_cast<OpenEntry*>(test::scene::ScenePtr(kEntries + i * 12));
                        e->vtable = vtables::kCPlayerIndex;
                        e->key = static_cast<std::uint32_t>(i) < count ? keys[i] : 99;
                        e->protocol = 0x7000 + i;
                    }
                    std::uint8_t* bytes = test::scene::ScenePtr(kMessageBytes);
                    bytes[0] = 255;
                    bytes[1] = 0;
                    bytes[2] = 8;
                    bytes[3] = 0;
                    std::memcpy(bytes + 4, &value, 4);
                    test::scene::Put32(kMessage, vtables::kCLMGeneric);
                    test::scene::Put32(kMessage + 4, 0);
                    test::scene::Put32(kMessage + 8, test::scene::SceneAt(kMessageBytes));
                    test::scene::Put32(kMessage + 0xc, 8);
                    test::scene::Put32(kMessage + 0x10, 8);
                    return f(p, nullptr, key, test::scene::ScenePtr(kMessage), accept);
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CLobbyProtocol_OnOpenConnection);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "OnOpenConnection", n)) {
            return;
        }
    }
}

// Wrong: the index vector's grow field changed.
std::uint32_t __fastcall WrongOnOpenConnection(void* self, void* edx, std::uint32_t key, void* message,
                                               std::uint32_t accept) {
    const std::uint32_t r = Lobby_CLobbyProtocol_OnOpenConnection(self, edx, key, message, accept);
    static_cast<LobbyProtocolOpen*>(self)->players.grow += 1;
    return r;
}

}  // namespace

S3RE_TEST(LobbyOpenConnection_MatchOriginal) {
    Compare(ctx, &Lobby_CLobbyProtocol_OnOpenConnection, 2000);
}

S3RE_TEST(LobbyOpenConnection_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnOpenConnection, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
