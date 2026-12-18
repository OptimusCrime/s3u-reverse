// The CLobbySession handlers that add a player to a group (Dirk\lobbyclient.cpp;
// r20-part5): vf09_sub48 (0x005d5990, CLMAddPlayerToGroup), vf10_sub48
// (0x005d5f60, CLMMessage37) and vf11_sub48 (0x005d6520, CLMMessage38), each
// (sender, message) ret 8 on the CLMMessageHandler base (+0x48). Shared
// parts: lobby_session_handlers.h.
//
// - An unused local CPlayer (0x5d9e20), destroyed last (0x5da200; EAX is
//   that destructor's).
// - ASSERT(lpFrom == lpServer) (lines 1936 / 1950 / 1964; the condition
//   string default-constructed in vf09 / vf10, by _Tidy(false) in vf11).
// - The group the message names (GetDword4: 0x5e4ed0 / 0x5e5940 / 0x5e6920)
//   found inline; ASSERT(index != -1) (lines 1939 / 1953 / 1967).
// - A CPlayer made by CPlayer_full (0x5d9f40; ret 0x38) from the message:
//   (GetDword8, a count, text A, text B, the CSocketAddress by value (built
//   by GetAddress right in the argument area), a last dword):
//     vf09: (0x5e5120, 0, GetText 0x5e55f0's text, "" (a string(text, -1)
//       made first), 0x5e5370, 0);
//     vf10: (0x5e5b90, GetCount 0x5e6550, GetText1 0x5e6060, GetText3
//       0x5e6740, 0x5e5de0, 0);
//     vf11: (0x5e6b70, GetCount 0x5e7530, GetText1 0x5e7040, GetText3
//       0x5e7720, 0x5e6dc0, GetCount2 0x5e7900 (read first)).
//   The readers run in the order the original pushes: the last dword, the
//   address, text B (vf09: text A), text A, the count, GetDword8.
// - The player inserted into the group (CGroup::InsertVector9c 0x5db790 on
//   the element at base_index_check 0x44d600 (index)); the player and the
//   texts destroyed.
// Unwinding (EH maps 0x686010, 0x686138, 0x686268) by stage, as the
// original's (the address object while the texts are read, by 0x411980).
//
// Known difference (uninitialized stack data): the assertion strings',
// the search strings' and the temporaries' allocator bytes are
// uninitialized frame bytes in the original, 0 in ours; only
// ThrowDataError's / ThrowSyncError's copies and CGroup_full's copies (in
// the local CGroup, destroyed right away) see them.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::lobby {
struct SocketAddress;
}  // namespace s3re::game::lobby

namespace s3re::game {
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructFull(
    s3re::game::lobby::Player* self, void* edx, std::uint32_t id, std::uint32_t unk08, const msvc6::String* name,
    const msvc6::String* text, lobby::SocketAddress address,
    std::uint32_t unk50);  // game/net/lobby_player_records.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uintptr_t kGroupInsertPlayer = 0x005db790;  // LobbyClient::CGroup::InsertVector9c(&player)

enum class Shape { AddPlayer, Message37, Message38 };

struct PlayerHandler {
    Shape shape;
    std::int32_t fromServerLine;
    StringRecipe conditionRecipe;
    std::int32_t foundLine;
    std::uintptr_t readGroupId;
    std::uintptr_t readPlayerId;  // GetDword8
    std::uintptr_t readAddress;   // GetAddress (result in place)
    std::uintptr_t readTextA;     // GetText / GetText1 (result string)
    std::uintptr_t readTextB;     // GetText3 (vf10, vf11)
    std::uintptr_t readCount;     // GetCount (vf10, vf11)
    std::uintptr_t readLast;      // GetCount2 (vf11)
};

S3RE_CODE_CONSTANT PlayerHandler kAddPlayer{Shape::AddPlayer, 1936, kDefaultTemps, 1939, S3RE_CODE(0x005e4ed0, Lobby_CLMAddPlayerToGroup_GetDword4), S3RE_CODE(0x005e5120, Lobby_CLMAddPlayerToGroup_GetDword8),
                                   S3RE_CODE(0x005e5370, Lobby_CLMAddPlayerToGroup_GetAddress), S3RE_CODE(0x005e55f0, Lobby_CLMAddPlayerToGroup_GetText), 0, 0, 0};
S3RE_CODE_CONSTANT PlayerHandler kMessage37{Shape::Message37, 1950, kDefaultTemps, 1953, S3RE_CODE(0x005e5940, Lobby_CLMMessage37_GetDword4), S3RE_CODE(0x005e5b90, Lobby_CLMMessage37_GetDword8),
                                   S3RE_CODE(0x005e5de0, Lobby_CLMMessage37_GetAddress), S3RE_CODE(0x005e6060, Lobby_CLMMessage37_GetText1), S3RE_CODE(0x005e6740, Lobby_CLMMessage37_GetText3), S3RE_CODE(0x005e6550, Lobby_CLMMessage37_GetCount), 0};
S3RE_CODE_CONSTANT PlayerHandler kMessage38{Shape::Message38, 1964, kTidyTemps, 1967, S3RE_CODE(0x005e6920, Lobby_CLMMessage38_GetDword4), S3RE_CODE(0x005e6b70, Lobby_CLMMessage38_GetDword8),
                                   S3RE_CODE(0x005e6dc0, Lobby_CLMMessage38_GetAddress), S3RE_CODE(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CODE(0x005e7720, Lobby_CLMMessage38_GetText3), S3RE_CODE(0x005e7530, Lobby_CLMMessage38_GetCount), S3RE_CODE(0x005e7900, Lobby_CLMMessage38_GetCount2)};

// The player made from the message and inserted into group `index`.
std::uint32_t AddPlayer(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, std::uint32_t index,
                        const PlayerHandler& h) {
    const int base = c.Depth();
    String empty{};
    String textA{};
    String textB{};
    AddressByValue address{};
    lobby::Player player{};
    std::uint32_t last = 0;
    std::uint32_t textAAddress = 0;
    std::uint32_t textBAddress = 0;
    std::uint32_t count = 0;
    if (h.shape == Shape::AddPlayer) {
        empty.FromChars(texts::kEmpty.c_str(), 0xFFFFFFFFu);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &empty);
        Call(h.readAddress, message, Address(&address));
        c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), &address);
        textAAddress = Call(h.readTextA, message, Address(&textA));
        c.Pop();  // the address now belongs to the call
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textA);
        textBAddress = Address(&empty);
    } else {
        if (h.shape == Shape::Message38) {
            last = Call(h.readLast, message);
        }
        Call(h.readAddress, message, Address(&address));
        c.Push(S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980), &address);
        textBAddress = Call(h.readTextB, message, Address(&textB));
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textB);
        textAAddress = Call(h.readTextA, message, Address(&textA));
        c.PopTo(base);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textA);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &textB);
        count = Call(h.readCount, message);
    }
    const std::uint32_t id = Call(h.readPlayerId, message);
    lobby::Player* const made = reinterpret_cast<lobby::Player*>(S3RE_CALL_AS(kPlayerFull, LobbyClient_CPlayer_ConstructFull, PlayerFullFn)(
        &player, nullptr, id, count, textAAddress, textBAddress, address, last));
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), &player);
    GroupAt(session, index)->InsertVector9c(made);
    c.Pop();
    player.Destroy();
    if (h.shape == Shape::AddPlayer) {
        c.Pop();
        textA.Destroy();
        c.Pop();
        empty.Destroy();
    } else {
        // As the original's states: the second text's entry goes first, then
        // the first text is destroyed while it is still listed.
        c.Pop();
        textA.Destroy();
        c.Pop();
        textB.Destroy();
    }
    return 0;
}

void HandlePlayerToGroup(s3re::game::lobby::MessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const PlayerHandler& h) {
    LobbySession* const session = self->Session();
    Cleanups c;
    lobby::Player unused{};
    Guarded(c, [&] {
        unused.Construct();
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), &unused);
        if (sender != session->server) {
            AssertFromServer(h.conditionRecipe, h.fromServerLine);
        }
        const std::uint32_t index = FindGroup(c, session, message, h.readGroupId);
        if (index == kNotFound) {
            AssertIndexFound(h.foundLine);
        }
        AddPlayer(c, session, message, index, h);
        c.Pop();
        unused.Destroy();
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnAddPlayerToGroup(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage37(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnMessage38(s3re::game::lobby::MessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d5990, LobbyClient_CLobbySession_OnAddPlayerToGroup, decltype(&LobbyClient_CLobbySession_OnAddPlayerToGroup),
          Original_LobbyClient_CLobbySession_OnAddPlayerToGroup, LobbyClient_CLobbySession_OnAddPlayerToGroup);
S3RE_HOOK(0x005d5f60, LobbyClient_CLobbySession_OnMessage37, decltype(&LobbyClient_CLobbySession_OnMessage37), Original_LobbyClient_CLobbySession_OnMessage37,
          LobbyClient_CLobbySession_OnMessage37);
S3RE_HOOK(0x005d6520, LobbyClient_CLobbySession_OnMessage38, decltype(&LobbyClient_CLobbySession_OnMessage38), Original_LobbyClient_CLobbySession_OnMessage38,
          LobbyClient_CLobbySession_OnMessage38);

// Purpose: the lobby server added a player to a group: the session's copy
// of the group gets the player.
void __fastcall LobbyClient_CLobbySession_OnAddPlayerToGroup(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, kAddPlayer);
}

// Purpose: probably the lobby server's full player record for a group
// (message 37: a player with two texts and a count) added to the session's
// copy of the group.
void __fastcall LobbyClient_CLobbySession_OnMessage37(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, kMessage37);
}

// Purpose: as message 37 with one more count (message 38).
void __fastcall LobbyClient_CLobbySession_OnMessage38(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                               s3re::game::framework::CLMGeneric* message) {
    HandlePlayerToGroup(self, sender, message, kMessage38);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48); the groups vector at +0x11c with the kit's logging vtable
// (slot 3 finds 1 time in 2 and writes a random index); stubs for the
// CPlayer / CGroup / CGroupEntry members (the entry gets a random host
// string over a scene buffer), the message readers (texts as random
// strings over scene buffers, the address as random words), the index
// check, the group's insert, both throwers (always throw); CPlayer_full
// (14 dwords, beyond CalleeStubs) through a jump to a recording fake. The
// string members run for real on the scene heap. Any stub may throw (one
// throw per run). Compared: EAX, the exception, the stub calls, the heap
// log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

void InstallStubs(test::CalleeStubs& stubs, const PlayerHandler& h) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    auto thrower = [](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    };
    auto text = [](std::uint32_t buffer) {
        return [buffer](CGameData*, std::uint32_t, A a) {
            MaybeThrow();
            PutRandomString(static_cast<msvc6::String*>(Pointer(a[0])), buffer);
            return a[0];
        };
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowSyncErrorAddress>(thrower);
    stubs.Install<0, kPlayerDefault>(self);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t entry = Address(w) + s;
        PutRandomString(static_cast<msvc6::String*>(Pointer(entry + kEntryHostOffset)), 0x3100);
        return entry;
    });
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<8, kGroupConstruct>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kGroupIndexCheck>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    });
    stubs.Install<1, kGroupInsertPlayer>(plain);
    stubs.Install<0, kAddressDestroy>(plain);
    // The readers of all three handlers (only one handler's run at a time).
    switch (h.shape) {
    case Shape::AddPlayer:
        stubs.Install<0, kAddPlayer.readGroupId>(plain);
        stubs.Install<0, kAddPlayer.readPlayerId>(plain);
        stubs.Install<1, kAddPlayer.readTextA>(text(0x3200));
        break;
    case Shape::Message37:
        stubs.Install<0, kMessage37.readGroupId>(plain);
        stubs.Install<0, kMessage37.readPlayerId>(plain);
        stubs.Install<1, kMessage37.readTextA>(text(0x3200));
        stubs.Install<1, kMessage37.readTextB>(text(0x3300));
        stubs.Install<0, kMessage37.readCount>(plain);
        break;
    case Shape::Message38:
        stubs.Install<0, kMessage38.readGroupId>(plain);
        stubs.Install<0, kMessage38.readPlayerId>(plain);
        stubs.Install<1, kMessage38.readTextA>(text(0x3200));
        stubs.Install<1, kMessage38.readTextB>(text(0x3300));
        stubs.Install<0, kMessage38.readCount>(plain);
        stubs.Install<0, kMessage38.readLast>(plain);
        break;
    }
    auto address = [](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        auto* const words = static_cast<std::uint32_t*>(Pointer(a[0]));
        for (int k = 0; k < 9; ++k) {
            words[k] = test::scene::Current().rng.Next32();
        }
        return a[0];
    };
    switch (h.shape) {
    case Shape::AddPlayer:
        stubs.Install<1, kAddPlayer.readAddress>(address);
        break;
    case Shape::Message37:
        stubs.Install<1, kMessage37.readAddress>(address);
        break;
    case Shape::Message38:
        stubs.Install<1, kMessage38.readAddress>(address);
        break;
    }
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, const PlayerHandler& h, int cases) {
    test::scene::ThisSlot(0x0c, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Next32();
        return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const groups = &session->groups;
        groups->vtable = test::scene::ThisVtableAddress();
        groups->data = test::scene::ScenePtr(0x1000);
        groups->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        s3re::game::lobby::SocketAddress* const sender =
            rng.Chance(7, 8) ? session->server : test::AnyPointer(rng.Next32());
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs, h);
            test::ScopedJump fake(kPlayerFull, reinterpret_cast<const void*>(&FakePlayerFull));
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<lobby::MessageHandler*>(test::scene::ScenePtr(offsetof(LobbySession, handler))), nullptr, sender,
                         reinterpret_cast<s3re::game::framework::CLMGeneric*>(test::scene::SceneAt(kMessageAt)));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "player handler", i)) {
            return;
        }
    }
}

// Wrong: message 37's texts passed in the other order.
std::uint32_t __fastcall WrongMessage37(s3re::game::lobby::MessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message) {
    PlayerHandler h = kMessage37;
    std::swap(h.readTextA, h.readTextB);
    HandlePlayerToGroup(self, sender, message, h);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyGroupPlayers_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnAddPlayerToGroup), test::AnyFunction(&LobbyClient_CLobbySession_OnAddPlayerToGroup),
            kAddPlayer, 3000);
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage37), test::AnyFunction(&LobbyClient_CLobbySession_OnMessage37), kMessage37,
            3000);
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage38), test::AnyFunction(&LobbyClient_CLobbySession_OnMessage38), kMessage38,
            3000);
}

S3RE_TEST(LobbyGroupPlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage37), &WrongMessage37, kMessage37, 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, test::AnyFunction(Original_LobbyClient_CLobbySession_OnMessage38), test::AnyFunction(&LobbyClient_CLobbySession_OnMessage37), kMessage38,
            300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
