// LobbyClient::priv::CLobbySession::OpenPrivateChat (0x005cb0b0;
// Dirk\lobbyclient.cpp; r20-part5): (group, partner, a3) ret 0xc, called by
// CLobbyClient::OpenPrivateChat (0x5dd650). `group` is a CGroup of the
// session's list, `partner` a CPlayer of that group.
//
// - A local CPlayer (0x5d9e20), destroyed last (EAX: ~CPlayer's).
// - Unless IsConnectionLost (0x5cb7d0, AL), inside a try block whose
//   catch (...) leaves the critical section and rethrows:
//   Enter (0x60d670) the session's critical section (+0x4c);
//   - the group's index in the session's groups (+0x11c; slot 3 (group, 1,
//     &index) when there are groups, else or not found -1), its element
//     (base_index_check 0x44d600), its players (CGroup::GetVector9c
//     0x5db530); the partner found there (slot 3 (partner, 1, &index)) is
//     assigned to the local (CPlayer::operator= 0x5da500), else a
//     default-constructed temporary CPlayer is;
//   - the partner's address added to the UDP session (CUDPSession::
//     AddSender 0x5ee8a0 (CPlayer::GetAddress 0x5da4e0)), the result (the
//     peer) opened by the connection (CLobbyProtocol::OpenPlayer 0x608a80);
//   - three "" strings (_Tidy(false) with the high byte of `group` as the
//     allocator byte, then two temporaries each), a CGroupInfo, and Lobby::
//     CLMAddGroupToGroup (0x5e2d60) (id of group, 0, third, second, first,
//     a3, -1, &info) sent to the peer (SendMessage 0x606ff0 (peer, message,
//     0)); the message, the info's host string and the strings destroyed
//     (inline erase + _Tidy(true));
//   - a CPrivateChat (0x5dc570 (group, &local, peer, 1)) inserted at the end
//     of the session's private chats (+0x138, InsertAt 0x5df950), destroyed
//     (0x5dc6f0); Leave (0x60d680).
// Unwinding (EH map 0x684500) by stage. The locals sit at the original's
// frame offsets (S3RE_FRAME_THUNK): the CPlayer / CPrivateChat copies take
// allocator bytes from the addresses of their sources.
//
// Known difference (uninitialized stack data): the temporaries' allocator
// bytes (frame bytes and the high byte of `partner` in the original, 0 in
// ours) are never copied anywhere.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void*,
                                                    std::uint32_t other);   // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);    // game/net/lobby_player_records.cpp
void* __fastcall Lobby_CGroupInfo_Construct(void* self, void*);             // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Enter(framework::CCriticalSection* self, void*);    // game/framework/win32_locks.cpp
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(void* self, void*,
                                                     std::uint32_t address);  // game/net/lobby_udp_senders.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void*);   // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OpenPlayer(void* self, void*,
                                                         std::uint32_t key);  // game/net/protocol_index.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructFrom(
    void* self, void*, std::uint32_t group, std::uint32_t partner, std::uint32_t value178,
    std::uint32_t flag175);                                                    // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void*);      // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall PrivateChatVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    std::uint32_t value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;
using lobby::Player;

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kEnter = 0x0060d670;             // Win32::CCriticalSection::Enter
S3RE_CODE_CONSTANT std::uintptr_t kLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);             // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kGroupPlayers = 0x005db530;      // LobbyClient::CGroup::GetVector9c
constexpr std::uintptr_t kPlayerAssign = 0x005da500;      // LobbyClient::CPlayer::operator=
constexpr std::uintptr_t kPlayerAddress = 0x005da4e0;     // LobbyClient::CPlayer::GetAddress
constexpr std::uintptr_t kAddSender = 0x005ee8a0;         // Lobby::CUDPSession::AddSender
constexpr std::uintptr_t kOpenPlayer = 0x00608a80;        // Lobby::CLobbyProtocol::OpenPlayer
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kInfoConstruct = 0x005e2d20;     // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uintptr_t kInfoDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);       // ~CGroupInfo (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kAddGroupConstruct = S3RE_CODE(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct);  // Lobby::CLMAddGroupToGroup (8 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);     // the message's destructor (the EH map's)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage
constexpr std::uintptr_t kChatConstruct = 0x005dc570;     // LobbyClient::CPrivateChat::CPrivateChat_5dc570
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);       // LobbyClient::CPrivateChat::~CPrivateChat
constexpr std::uintptr_t kChatsInsertAt = 0x005df950;     // WCValOrderedVector<CPrivateChat>::InsertAt

constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kInfoHostOffset = 0x14;
constexpr std::uint32_t kMessageNoTarget = 0xFFFFFFFFu;  // CLMAddGroupToGroup's seventh argument
constexpr std::uint32_t kChatOpened = 1;                 // CPrivateChat's last argument

// The original's frame (F = ESP after its prologue; EBP = F + 0x2f4).
constexpr std::size_t kChatAt = 0x0c;
constexpr std::size_t kTemporaryPlayerAt = 0x188;
constexpr std::size_t kInfoAt = 0x19c;
constexpr std::size_t kPlayerAt = 0x1dc;
constexpr std::size_t kMessageAt = 0x230;
constexpr std::size_t kThirdAt = 0x2a4;
constexpr std::size_t kSecondAt = 0x2b4;
constexpr std::size_t kFirstAt = 0x2c4;

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

std::uint32_t FindIn(VectorBase* vector, std::uint32_t value, std::uint32_t* found) {
    const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(vector->vtable));
    return reinterpret_cast<FindFn>(vtable[kFindSlot])(vector, nullptr, Pointer(value), kFindGroupMode, found);
}

// The partner's record from the group's players, else a default one.
void TakePartner(Cleanups& c, LobbySession* session, std::uint32_t group, std::uint32_t partner, Player* local,
                 Player* temporary) {
    std::uint32_t found = 0;
    std::uint32_t index = kNotFound;
    VectorBase* const groups = GroupsOf(session);
    if (groups->length != 0 && FindIn(groups, group, &found) != 0) {
        index = found;
    }
    auto* const players = static_cast<VectorBase*>(
        Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), GroupAt(session, index))));
    found = 0;
    if (players->length != 0 && FindIn(players, partner, &found) != 0) {
        Call(S3RE_CALL(kPlayerAssign, LobbyClient_CPlayer_Assign), local, players->data + found * kPlayerBytes);
        return;
    }
    Call(S3RE_CALL(kPlayerDefault, LobbyClient_CPlayer_Construct), temporary);
    c.Push(kPlayerDestroy, temporary);
    Call(S3RE_CALL(kPlayerAssign, LobbyClient_CPlayer_Assign), local, Address(temporary));
    c.Pop();
    Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), temporary);
}

void SendOpenMessage(Cleanups& c, std::uint8_t* frame, LobbySession* session, std::uint32_t peer,
                     std::uint32_t group, std::uint32_t a3) {
    String* const first = FrameAt<String>(frame, kFirstAt);
    String* const second = FrameAt<String>(frame, kSecondAt);
    String* const third = FrameAt<String>(frame, kThirdAt);
    std::uint8_t* const info = FrameAt<std::uint8_t>(frame, kInfoAt);
    std::uint8_t* const message = FrameAt<std::uint8_t>(frame, kMessageAt);
    const auto allocator = static_cast<std::uint8_t>(group >> 24);  // the original reads [ebp+0Bh]
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, first, empty, kTidyTemps, allocator);
    BuildString(c, second, empty, kTidyTemps, allocator);
    BuildString(c, third, empty, kTidyTemps, allocator);
    const std::uint32_t infoAddress = Call(S3RE_CALL(kInfoConstruct, Lobby_CGroupInfo_Construct), info);
    c.Push(kInfoDestroy, info);
    const std::uint32_t made = Call(kAddGroupConstruct, message,
                                    Call(S3RE_CALL(kGetId, Folded_GetMember4), group), 0, Address(third),
                                    Address(second), Address(first), a3, kMessageNoTarget, infoAddress);
    c.Push(kMessageUnwind, message);
    Call(S3RE_CALL(kSendMessage, Lobby_CLobbyProtocol_SendMessage), session->connection, peer, made, 0);
    c.Pop();
    Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), message);
    c.Pop();
    auto* const host = reinterpret_cast<String*>(info + kInfoHostOffset);
    c.Push(kStringDestroy, host);
    EraseAndFree(c, host);
    EraseAndFree(c, third);
    EraseAndFree(c, second);
    EraseAndFree(c, first);
}

}  // namespace

using OpenPrivateChatFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, std::uint32_t group,
                                                     std::uint32_t partner, std::uint32_t a3);
void LobbyClient_CLobbySession_OpenPrivateChat();
std::uint32_t __fastcall OpenPrivateChatBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args);

S3RE_FRAME_THUNK(LobbyClient_CLobbySession_OpenPrivateChat, OpenPrivateChatBody, 0x2f8, 0xc)

S3RE_HOOK_NAKED(0x005cb0b0, LobbyClient_CLobbySession_OpenPrivateChat, OpenPrivateChatFn,
                Original_LobbyClient_CLobbySession_OpenPrivateChat, LobbyClient_CLobbySession_OpenPrivateChat);

// Purpose: opens a private chat with another player of a lobby group:
// connects to that player directly, tells them, and keeps the chat in the
// session's list.
std::uint32_t __fastcall OpenPrivateChatBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const session = static_cast<LobbySession*>(Pointer(self));
    const std::uint32_t group = args[0];
    const std::uint32_t partner = args[1];
    Player* const local = FrameAt<Player>(frame, kPlayerAt);
    Cleanups c;
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kPlayerDefault, LobbyClient_CPlayer_Construct), local);
        c.Push(kPlayerDestroy, local);
        if (static_cast<std::uint8_t>(
                Call(S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost), session)) == 0) {
            Call(S3RE_CALL(kEnter, Win32_CCriticalSection_Enter), session->lock);
            c.Push(kLeave, session->lock);  // the catch (...)
            TakePartner(c, session, group, partner, local, FrameAt<Player>(frame, kTemporaryPlayerAt));
            const std::uint32_t peer =
                Call(S3RE_CALL(kAddSender, Lobby_CUDPSession_AddSender), session,
                     Call(S3RE_CALL(kPlayerAddress, LobbyClient_CPlayer_GetAddress), local));
            Call(S3RE_CALL(kOpenPlayer, Lobby_CLobbyProtocol_OpenPlayer), session->connection, peer);
            SendOpenMessage(c, frame, session, peer, group, args[2]);
            std::uint8_t* const chat = FrameAt<std::uint8_t>(frame, kChatAt);
            const std::uint32_t made = Call(S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_ConstructFrom),
                                            chat, group, Address(local), peer, kChatOpened);
            c.Push(kChatDestroy, chat);
            auto* const chats = reinterpret_cast<VectorBase*>(session->privateChats);
            Call(S3RE_CALL(kChatsInsertAt, watcom::PrivateChatVector_InsertAt), chats, chats->length, made);
            c.Pop();
            Call(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat);
            c.Pop();
            Call(S3RE_CALL(kLeave, Win32_CCriticalSection_Leave), session->lock);
        }
        c.Pop();
        eax = Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), local);
    });
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene; its groups (+0x11c) and
// every group's players (+0x9c of the four group records over the scene)
// with the kit's logging vtable (slot 3 finds one time in two, an index
// below 4); the players over the scene. Stubs: the lock members, the
// CPlayer members, IsConnectionLost (lost one time in eight), the index
// check, AddSender, OpenPlayer, the info (a random host string), the
// message's constructor and destructors, SendMessage, the CPrivateChat
// members and InsertAt. Real: GetVector9c, GetAddress, the ids, the string
// members. Any stub may throw (one throw per run). Compared: EAX, the
// exception, the stub calls, the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kGroupsAt = 0x1000;
constexpr std::uint32_t kPlayersAt = 0x1800;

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
    stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 8) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kEnter>(plain);
    stubs.Install<0, kLeave>(plain);
    stubs.Install<0, kPlayerDefault>(self);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerAssign>(self);
    stubs.Install<1, kGroupIndexCheck>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    });
    stubs.Install<1, kAddSender>(plain);
    stubs.Install<1, kOpenPlayer>(plain);
    stubs.Install<0, kInfoConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t info = Address(w) + s;
        PutRandomString(static_cast<String*>(Pointer(info + kInfoHostOffset)), 0x3200);
        return info;
    });
    stubs.Install<0, kInfoDestroy>(plain);
    stubs.Install<8, kAddGroupConstruct>(plain);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<4, kChatConstruct>(self);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<2, kChatsInsertAt>(plain);
}

void Compare(test::Context& ctx, OpenPrivateChatFn original, OpenPrivateChatFn ours, int cases) {
    test::scene::ThisSlot(kFindSlot * 4, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Below(4);
        return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const groups = reinterpret_cast<VectorBase*>(session->groups11c);
        groups->vtable = test::scene::ThisVtableAddress();
        groups->data = test::scene::SceneAt(kGroupsAt);
        groups->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        for (std::uint32_t k = 0; k < 4; ++k) {
            auto* const players = reinterpret_cast<VectorBase*>(initial.data() + kGroupsAt + k * kGroupBytes + 0x9c);
            players->vtable = test::scene::ThisVtableAddress();
            players->data = test::scene::SceneAt(kPlayersAt);
            players->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        }
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        const std::uint32_t a3 = rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](OpenPrivateChatFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                         test::scene::SceneAt(0x2800), test::scene::SceneAt(0x2900), a3);
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "open private chat", i)) {
            return;
        }
    }
}

// Wrong: group and partner swapped.
std::uint32_t __fastcall WrongOpenPrivateChat(LobbySession* self, void* edx, std::uint32_t group,
                                              std::uint32_t partner, std::uint32_t a3) {
    return reinterpret_cast<OpenPrivateChatFn>(&LobbyClient_CLobbySession_OpenPrivateChat)(self, edx, partner, group,
                                                                                          a3);
}

}  // namespace

S3RE_TEST(LobbySessionOpenPrivateChat_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OpenPrivateChat,
            reinterpret_cast<OpenPrivateChatFn>(&LobbyClient_CLobbySession_OpenPrivateChat), 3000);
}

S3RE_TEST(LobbySessionOpenPrivateChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OpenPrivateChat, &WrongOpenPrivateChat, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
