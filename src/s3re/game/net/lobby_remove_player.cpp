// CLobbySession::OnRemovePlayerFromGroup (0x005d6af0, was vf28_sub48;
// Dirk\lobbyclient.cpp; r21-part3): (sender, message) ret 8 on the
// CLMMessageHandler base (+0x48), the handler of Lobby::CLMRemovePlayerFromGroup
// (GetDword4 0x5e7b60: the group's id, GetDword8 0x5e7db0: the player's id).
// Shared parts: lobby_session_handlers.h.
//
// - ASSERT(lpFrom == lpServer) (line 1978; both strings by _Tidy(false) +
//   two temporaries).
// - The group found inline (FindGroup); ASSERT(index != -1) (line 1981; both
//   strings default-constructed + two temporaries; ThrowSyncError).
// - A local CPlayer_id (0x5d9ec0) of the player id; CGroup::RemovePlayer
//   (0x5db7e0) on the group (base_index_check 0x44d600 (index)); the local
//   destroyed.
// - For i = 0 while i < the private chats' length (+0x138, re-read): the
//   group and the chat i (both through their base_index_check, 0x44d600 /
//   0x44db00; the block read after the check). When the chat's group
//   (+4, GetServiceProvider 0x5bac80) has the group's id (EqualField4
//   0x606ac0, AL) and the chat's partner (+0x120, GetPartner 0x5dc760; the
//   chat taken again) is a local CPlayer_id of the player id (read again),
//   DebugLog("LOB: PrivateChat partner left the group %i %i", GetDword4,
//   GetDword8; read in the order GetDword8, GetDword4) and the chat removed
//   (RemoveAt 0x5e0a30 at base_index_check (i); with no chats the error
//   hook 0x59f200 instead); i stays. Otherwise i + 1.
// - When the player is our own (Folded_GetMember4 0x618250 on +0x5c equals
//   GetDword8): the group removed (CGroup vector RemoveAt 0x5e0730 at
//   base_index_check (index); with no groups the error hook), then for
//   j = 0 while j < the chats' length: the group (index check on the old
//   index) and the chat j as above; a chat of the group is removed
//   (RemoveAtChecked 0x5dfce0 (j)), else j + 1.
// EAX: GetDword8's value when the player is not ours, else the final j.
// Unwinding (EH map 0x686398): the assertion strings and the search's
// objects by stage (as lobby_session_handlers.h's helpers), each local
// CPlayer while it lives (states 0x20 / 0x21).
//
// Known difference (uninitialized stack data): the assertion strings', the
// search strings' and the temporaries' allocator bytes are uninitialized
// frame bytes in the original, 0 in ours (as the other handlers).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_RemoveAt(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall GroupVector_RemoveAt(::s3re::watcom::VectorBase* self, void*,
                                              std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall LobbyGroupVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                   std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_RemoveAtChecked(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t index);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void*,
                                           const void* other);  // game/framework/misc_helpers.cpp
::s3re::game::framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(
    framework::CConnectionShortcut* self, void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(
    void* self, void*, std::uint32_t id);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self,
                                                             void*);      // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CGroup_RemovePlayer(lobby::Group* self, void*,
                                                         std::uint32_t player);  // game/net/lobby_group.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kReadGroupId = S3RE_CODE(0x005e7b60, Lobby_CLMRemovePlayerFromGroup_GetDword4);   // CLMRemovePlayerFromGroup::GetDword4
S3RE_CODE_CONSTANT std::uintptr_t kReadPlayerId = S3RE_CODE(0x005e7db0, Lobby_CLMRemovePlayerFromGroup_GetDword8);  // CLMRemovePlayerFromGroup::GetDword8
constexpr std::uintptr_t kPlayerFromId = 0x005d9ec0;  // LobbyClient::CPlayer::CPlayer_id
constexpr std::uintptr_t kGroupRemovePlayer = 0x005db7e0;    // LobbyClient::CGroup::RemovePlayer
constexpr std::uintptr_t kChatIndexCheck = 0x0044db00;       // WCValOrderedVector<CPrivateChat>::base_index_check
constexpr std::uintptr_t kChatGroup = 0x005bac80;            // the chat's +4 (a folded getter)
constexpr std::uintptr_t kChatPartner = 0x005dc760;          // CPrivateChat::GetPartner (+0x120)
constexpr std::uintptr_t kEqualId = 0x00606ac0;              // Lobby::EqualField4 (AL)
constexpr std::uintptr_t kChatRemoveAt = 0x005e0a30;         // WCValOrderedVector<CPrivateChat>::RemoveAt
constexpr std::uintptr_t kChatRemoveAtChecked = 0x005dfce0;  // WCValOrderedVector<CPrivateChat>::RemoveAtChecked
constexpr std::uintptr_t kGroupRemoveAt = 0x005e0730;        // WCValOrderedVector<CGroup>::RemoveAt
constexpr std::uintptr_t kGetMember4 = 0x00618250;           // Folded_GetMember4 (the own player's id)
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);            // the Watcom containers' (empty) error hook
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::int32_t kFromServerLine = 1978;
constexpr std::int32_t kIndexFoundLine = 1981;

VectorBase* ChatsOf(LobbySession* session) { return reinterpret_cast<VectorBase*>(session->privateChats); }

// The chat `i` after the vector's index check (0x44db00).
std::uint32_t ChatAt(VectorBase* chats, std::uint32_t i) {
    const std::uint32_t at = Call(S3RE_CALL(kChatIndexCheck, watcom::LobbyPrivateChatVector_FixIndex), chats, i);
    return chats->data + at * kPrivateChatBytes;
}

bool ChatOfGroup(LobbySession* session, VectorBase* chats, std::uint32_t index, std::uint32_t i) {
    const std::uint32_t group = GroupAt(session, index);
    const std::uint32_t chat = ChatAt(chats, i);
    return (Call(S3RE_CALL(kEqualId, Lobby_EqualField4),
                 Call(S3RE_CALL(kChatGroup, DirectX_CConnectionShortcut_GetServiceProvider), chat), group) &
            0xff) != 0;
}

struct Options {
    bool swapLogArguments = false;  // the wrong implementation of the tests
};

// The private chats of the group whose partner is the removed player are
// closed.
void ClosePartnerChats(Cleanups& c, LobbySession* session, std::uint32_t message, std::uint32_t index,
                       const Options& options) {
    VectorBase* const chats = ChatsOf(session);
    lobby::Player partner{};
    std::uint32_t i = 0;
    while (i < chats->length) {
        if (ChatOfGroup(session, chats, index, i)) {
            Call(S3RE_CALL(kPlayerFromId, LobbyClient_CPlayer_ConstructWithId), &partner,
                 Call(kReadPlayerId, message));
            c.Push(kPlayerDestroy, &partner);
            const std::uint32_t chat = ChatAt(chats, i);
            const bool samePlayer = (Call(S3RE_CALL(kEqualId, Lobby_EqualField4),
                                          Call(S3RE_CALL(kChatPartner, LobbyClient_CPrivateChat_GetPartner), chat),
                                          Address(&partner)) &
                                     0xff) != 0;
            c.Pop();
            Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), &partner);
            if (samePlayer) {
                const std::uint32_t playerId = Call(kReadPlayerId, message);
                const std::uint32_t groupId = Call(kReadGroupId, message);
                if (options.swapLogArguments) {
                    GameDebugLog(texts::kLogChatPartnerLeftGroup, playerId, groupId);
                } else {
                    GameDebugLog(texts::kLogChatPartnerLeftGroup, groupId, playerId);
                }
                if (chats->length == 0) {
                    Call(kErrorHook, chats);
                } else {
                    Call(S3RE_CALL(kChatRemoveAt, watcom::PrivateChatVector_RemoveAt), chats,
                         Call(S3RE_CALL(kChatIndexCheck, watcom::LobbyPrivateChatVector_FixIndex), chats, i));
                }
                continue;
            }
        }
        ++i;
    }
}

// We left the group ourselves: the group and all its private chats go.
std::uint32_t DropOwnGroup(LobbySession* session, std::uint32_t index) {
    VectorBase* const groups = GroupsOf(session);
    if (groups->length == 0) {
        Call(kErrorHook, groups);
    } else {
        Call(S3RE_CALL(kGroupRemoveAt, watcom::GroupVector_RemoveAt), groups,
             Call(S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex), groups, index));
    }
    VectorBase* const chats = ChatsOf(session);
    std::uint32_t j = 0;
    while (j < chats->length) {
        if (ChatOfGroup(session, chats, index, j)) {
            Call(S3RE_CALL(kChatRemoveAtChecked, watcom::PrivateChatVector_RemoveAtChecked), chats, j);
        } else {
            ++j;
        }
    }
    return j;
}

std::uint32_t HandleRemovePlayer(void* self, std::uint32_t sender, std::uint32_t message, const Options& options) {
    LobbySession* const session = SessionOf(self);
    Cleanups c;
    lobby::Player player{};
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        if (sender != session->connectionArg) {
            AssertFromServer(kTidyTemps, kFromServerLine);
        }
        const std::uint32_t index = FindGroup(c, session, message, kReadGroupId);
        if (index == kNotFound) {
            AssertFailed({texts::kLobbyClientSourceFile.c_str(), kDefaultTemps, texts::kIndexFound.c_str(),
                          kDefaultTemps, kThrowSyncError, kIndexFoundLine});
        }
        const std::uint32_t made = Call(S3RE_CALL(kPlayerFromId, LobbyClient_CPlayer_ConstructWithId), &player,
                                        Call(kReadPlayerId, message));
        c.Push(kPlayerDestroy, &player);
        Call(S3RE_CALL(kGroupRemovePlayer, LobbyClient_CGroup_RemovePlayer), GroupAt(session, index), made);
        c.Pop();
        Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), &player);
        ClosePartnerChats(c, session, message, index, options);
        const std::uint32_t ownId = Call(S3RE_CALL(kGetMember4, Folded_GetMember4), session->ownPlayer);
        const std::uint32_t playerId = Call(kReadPlayerId, message);
        eax = playerId;
        if (playerId == ownId) {
            eax = DropOwnGroup(session, index);
        }
    });
    return eax;
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t sender, std::uint32_t message);

std::uint32_t __fastcall LobbyClient_CLobbySession_OnRemovePlayerFromGroup(void* self, void* edx,
                                                                           std::uint32_t sender,
                                                                           std::uint32_t message);

S3RE_HOOK(0x005d6af0, LobbyClient_CLobbySession_OnRemovePlayerFromGroup, HandlerFn,
          Original_LobbyClient_CLobbySession_OnRemovePlayerFromGroup,
          LobbyClient_CLobbySession_OnRemovePlayerFromGroup);

// Purpose: the lobby server removed a player from a group: the session's
// copy of the group loses the player, private chats with that player in
// the group are closed, and when the player is us, the group and all its
// private chats are dropped.
std::uint32_t __fastcall LobbyClient_CLobbySession_OnRemovePlayerFromGroup(void* self, void* /*edx*/,
                                                                           std::uint32_t sender,
                                                                           std::uint32_t message) {
    return HandleRemovePlayer(self, sender, message, Options{});
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48); the groups (+0x11c, the kit's logging vtable: slot 3 finds
// 1 time in 2 and writes a random index; up to 4 groups at 0x1000) and the
// private chats (+0x138, up to 4 at 0x1800) with small ids, so that the
// chats' groups, their partners and the own player (+0x5c, at 0x2000)
// match the message's ids often. Stubs: the CPlayer / CGroup / CGroupEntry
// members, the message readers (small ids), the index checks (below 4),
// the removals (the RemoveAt stubs shorten the vector), both throwers
// (always throw). The getters, EqualField4 and the string members run for
// real. Any stub may throw (one throw per run). Compared: EAX, the
// exception, the stub calls, the DebugLog calls, the heap log and arena,
// the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::size_t kGroupsAt = 0x1000;
constexpr std::size_t kChatsAt = 0x1800;
constexpr std::size_t kOwnPlayerAt = 0x2000;

std::uint32_t SmallId() { return test::scene::Current().rng.Below(3); }

void InstallStubs(test::CalleeStubs& stubs) {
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
    auto id = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return SmallId();
    };
    auto below4 = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    };
    auto shorten = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const vector = static_cast<VectorBase*>(Pointer(Address(w) + s));
        if (vector->length != 0) {
            vector->length = vector->length - 1;
        }
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowSyncErrorAddress>(thrower);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerFromId>([](CGameData* w, std::uint32_t s, A a) {
        MaybeThrow();
        static_cast<std::uint32_t*>(Pointer(Address(w) + s))[1] = a[0];  // its id, compared by EqualField4
        return Address(w) + s;
    });
    stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t entry = Address(w) + s;
        PutRandomString(static_cast<msvc6::String*>(Pointer(entry + kEntryHostOffset)), 0x3100);
        return entry;
    });
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<8, kGroupConstruct>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kGroupIndexCheck>(below4);
    stubs.Install<1, kChatIndexCheck>(below4);
    stubs.Install<1, kGroupRemovePlayer>(plain);
    stubs.Install<1, kChatRemoveAt>(shorten);
    stubs.Install<1, kChatRemoveAtChecked>(shorten);
    stubs.Install<1, kGroupRemoveAt>(shorten);
    stubs.Install<0, kReadGroupId>(id);
    stubs.Install<0, kReadPlayerId>(id);
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, int cases) {
    test::scene::ThisSlot(kFindSlot * 4, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Next32();
        return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    auto put = [&](std::size_t offset, std::uint32_t value) { std::memcpy(initial.data() + offset, &value, 4); };
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const groups = reinterpret_cast<VectorBase*>(session->groups11c);
        groups->vtable = test::scene::ThisVtableAddress();
        groups->data = test::scene::SceneAt(kGroupsAt);
        groups->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        auto* const chats = reinterpret_cast<VectorBase*>(session->privateChats);
        chats->data = test::scene::SceneAt(kChatsAt);
        chats->length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
        for (std::uint32_t k = 0; k < 4; ++k) {
            put(kGroupsAt + k * kGroupBytes + 4, rng.Below(3));             // the group's id
            put(kChatsAt + k * kPrivateChatBytes + 8, rng.Below(3));        // the chat's group's id
            put(kChatsAt + k * kPrivateChatBytes + 0x124, rng.Below(3));    // the partner's id
        }
        session->ownPlayer = test::scene::SceneAt(kOwnPlayerAt);
        put(kOwnPlayerAt + 4, rng.Below(3));
        const std::uint32_t sender = rng.Chance(7, 8) ? session->connectionArg : rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(test::scene::ScenePtr(offsetof(LobbySession, vtable48)), nullptr, sender,
                         test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "remove player", i)) {
            return;
        }
    }
}

// Wrong: the DebugLog's two ids in the other order.
std::uint32_t __fastcall WrongRemovePlayer(void* self, void* /*edx*/, std::uint32_t sender, std::uint32_t message) {
    Options options;
    options.swapLogArguments = true;
    return HandleRemovePlayer(self, sender, message, options);
}

}  // namespace

S3RE_TEST(LobbyRemovePlayer_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OnRemovePlayerFromGroup,
            &LobbyClient_CLobbySession_OnRemovePlayerFromGroup, 5000);
}

S3RE_TEST(LobbyRemovePlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OnRemovePlayerFromGroup, &WrongRemovePlayer, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
