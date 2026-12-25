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
//     (base_index_check 0x44d600), its players (CGroup::GetPlayers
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

#include "common/word_size.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void*);  // 0x455170
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAddGroupToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const s3re::msvc6::String* text1, const s3re::msvc6::String* text2, const s3re::msvc6::String* text3, std::uint32_t flags, std::uint32_t d, const s3re::game::lobby::GroupRecord* group);  // 0x5e2d60
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self, void*);             // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendProtocolMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void*);      // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall PrivateChatVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    const s3re::game::lobby::PrivateChat* value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;
using lobby::Player;

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kEnter = 0x0060d670;             // Win32::CCriticalSection::Enter
S3RE_CODE_CONSTANT std::uintptr_t kLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);             // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kPlayerAssign = 0x005da500;      // LobbyClient::CPlayer::operator=
constexpr std::uintptr_t kAddSender = 0x005ee8a0;         // Lobby::CUDPSession::AddSender
constexpr std::uintptr_t kOpenPlayer = 0x00608a80;        // Lobby::CLobbyProtocol::OpenPlayer
constexpr std::uintptr_t kInfoConstruct = 0x005e2d20;     // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uintptr_t kInfoDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);       // ~CGroupInfo (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kAddGroupConstruct = S3RE_CODE(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct);  // Lobby::CLMAddGroupToGroup (8 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);     // the message's destructor (the EH map's)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendProtocolMessage
constexpr std::uintptr_t kChatConstruct = 0x005dc570;     // LobbyClient::CPrivateChat::CPrivateChat_5dc570
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);       // LobbyClient::CPrivateChat::~CPrivateChat
constexpr std::uintptr_t kChatsInsertAt = 0x005df950;     // WCValOrderedVector<CPrivateChat>::InsertAt

constexpr std::uint32_t kInfoHostOffset = 0x14;
constexpr std::uint32_t kMessageNoTarget = 0xFFFFFFFFu;  // CLMAddGroupToGroup's seventh argument
constexpr std::uint32_t kChatOpened = 1;                 // CPrivateChat's last argument

// The original's frame (F = ESP after its prologue; EBP = F + 0x2f4). The
// message's group info shares its bytes with the players: only its first
// 0x40 bytes (CGroupInfo) are used, up to `player`.
struct OpenPrivateChatLocals {
    std::uint8_t unk000[0x0c];
    msvc6::ObjectBytes<lobby::PrivateChat> chat;        // +0x00c
    msvc6::ObjectBytes<Player> temporaryPlayer;         // +0x188
    msvc6::ObjectBytes<Player> player;                  // +0x1dc
    msvc6::ObjectBytes<framework::CLMGeneric> message;  // +0x230
    std::uint8_t unk244[0x60];
    String third;                                       // +0x2a4
    String second;                                      // +0x2b4
    String first;                                       // +0x2c4
};
struct OpenPrivateChatInfo {
    std::uint8_t unk000[0x19c];
    lobby::GroupRecord info;                            // +0x19c
};
#if S3RE_64BIT()
struct OpenPrivateChatFrame {  // (the parts are larger than the original's gaps: each its own place)
#else
union OpenPrivateChatFrame {
#endif
    OpenPrivateChatLocals locals;
    OpenPrivateChatInfo place;
};
static_assert(sizeof(void*) != 4 || (offsetof(OpenPrivateChatLocals, temporaryPlayer) == 0x188 && offsetof(OpenPrivateChatLocals, player) == 0x1dc));
static_assert(sizeof(void*) != 4 || (offsetof(OpenPrivateChatLocals, third) == 0x2a4 && offsetof(OpenPrivateChatLocals, first) == 0x2c4));
static_assert(sizeof(void*) != 4 || offsetof(OpenPrivateChatInfo, info) == 0x19c);

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

std::uint32_t FindIn(VectorBase* vector, const void* value, std::uint32_t* found) {
    return vector->Find(value, kFindGroupMode, found);
}

// The partner's record from the group's players, else a default one.
void TakePartner(Cleanups& c, LobbySession* session, const lobby::Group* group, const Player* partner, Player* local,
                 Player* temporary) {
    std::uint32_t found = 0;
    std::uint32_t index = kNotFound;
    VectorBase* const groups = GroupsOf(session);
    if (groups->length != 0 && FindIn(groups, group, &found) != 0) {
        index = found;
    }
    auto* const players = GroupAt(session, index)->GetPlayers();
    found = 0;
    if (players->length != 0 && FindIn(players, partner, &found) != 0) {
        local->Assign(&(*players)[found]);
        return;
    }
    temporary->Construct();
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), temporary);
    local->Assign(temporary);
    c.Pop();
    temporary->Destroy();
}

void SendOpenMessage(Cleanups& c, OpenPrivateChatFrame* frame, LobbySession* session, lobby::SocketAddress* peer,
                     const lobby::Group* group, std::uint32_t a3) {
    String* const first = &frame->locals.first;
    String* const second = &frame->locals.second;
    String* const third = &frame->locals.third;
    auto* const info = &frame->place.info;
    auto* const message = frame->locals.message.get();
    // The original reads [ebp+0Bh]: the high byte of the group's address.
    const auto allocator = msvc6::AllocatorByteFrom(group, msvc6::LeftoverByte::High);
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, first, empty, kTidyTemps, allocator);
    BuildString(c, second, empty, kTidyTemps, allocator);
    BuildString(c, third, empty, kTidyTemps, allocator);
    const lobby::GroupRecord* const madeInfo = info->ConstructInfo();
    c.Push(S3RE_CALL(kInfoDestroy, DestroyStringMember14_455170), info);
    framework::CLMGeneric* const made = S3RE_CALL(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct)(
        message, nullptr, group->GetId(), 0, third, second, first, a3, kMessageNoTarget, madeInfo);
    c.Push(MessageUnwind(), message);
    session->connection->SendProtocolMessage(peer, made, 0);
    c.Pop();
    message->Destroy();
    c.Pop();
    String* const host = &info->address->host;
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), host);
    EraseAndFree(c, host);
    EraseAndFree(c, third);
    EraseAndFree(c, second);
    EraseAndFree(c, first);
}

}  // namespace

// The stack arguments.
struct OpenPrivateChatArgs {
    const lobby::Group* group;
    const Player* partner;
    std::uint32_t a3;  // passed on in the CLMAddGroupToGroup sent to the partner
};
static_assert(sizeof(void*) != 4 || sizeof(OpenPrivateChatArgs) == 0xc);

void __fastcall OpenPrivateChatBody(LobbySession* self, OpenPrivateChatFrame* frame, const OpenPrivateChatArgs* args);

#if S3RE_64BIT()
std::uint32_t __fastcall LobbyClient_CLobbySession_OpenPrivateChat(LobbySession* self, void*, const lobby::Group* group,
                                                                   const Player* partner, std::uint32_t a3) {
    RunInFrame(&OpenPrivateChatBody, self, OpenPrivateChatArgs{group, partner, a3});
    return 0;  // (left over in the original, no caller reads it)
}
#else
__declspec(naked) std::uint32_t __fastcall LobbyClient_CLobbySession_OpenPrivateChat(LobbySession* /*self*/, void* /*edx*/,
                                                                                   const lobby::Group* /*group*/,
                                                                                   const Player* /*partner*/,
                                                                                   std::uint32_t /*a3*/)
    S3RE_FRAME_THUNK(OpenPrivateChatBody, 0x2f8, 0xc)
#endif  // S3RE_64BIT()

using OpenPrivateChatFn = decltype(&LobbyClient_CLobbySession_OpenPrivateChat);
S3RE_HOOK_NAKED(0x005cb0b0, LobbyClient_CLobbySession_OpenPrivateChat, OpenPrivateChatFn,
                Original_LobbyClient_CLobbySession_OpenPrivateChat, LobbyClient_CLobbySession_OpenPrivateChat);

// Purpose: opens a private chat with another player of a lobby group:
// connects to that player directly, tells them, and keeps the chat in the
// session's list.
void __fastcall OpenPrivateChatBody(LobbySession* self, OpenPrivateChatFrame* frame, const OpenPrivateChatArgs* args) {
    LobbySession* const session = self;
    const lobby::Group* const group = args->group;
    const Player* const partner = args->partner;
    Player* const local = frame->locals.player.get();
    Cleanups c;
    Guarded(c, [&] {
        local->Construct();
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), local);
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) == 0) {
            session->lock->Enter();
            c.Push(S3RE_CALL(kLeave, Win32_CCriticalSection_Leave), session->lock);  // the catch (...)
            TakePartner(c, session, group, partner, local, frame->locals.temporaryPlayer.get());
            lobby::SocketAddress* const peer = session->AddSender(local->GetAddress());
            session->connection->OpenPlayer(peer);
            SendOpenMessage(c, frame, session, peer, group, args->a3);
            auto* const chat = frame->locals.chat.get();
            const lobby::PrivateChat* const made =
                chat->ConstructFrom(group, local, peer, kChatOpened);
            c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat);
            auto* const chats = &session->privateChats;
            S3RE_CALL(kChatsInsertAt, watcom::PrivateChatVector_InsertAt)(chats, nullptr, chats->length, made);
            c.Pop();
            chat->Destroy();
            c.Pop();
            session->lock->Leave();
        }
        c.Pop();
        local->Destroy();
    });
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
    test::scene::ThisSlot(0x0c, 3);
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
        auto* const groups = &session->groups;
        groups->vtable = test::scene::ThisVtableAddress();
        groups->data = test::scene::ScenePtr(kGroupsAt);
        groups->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        for (std::uint32_t k = 0; k < 4; ++k) {
            auto* const players = reinterpret_cast<VectorBase*>(initial.data() + kGroupsAt + k * kGroupBytes + 0x9c);
            players->vtable = test::scene::ThisVtableAddress();
            players->data = test::scene::ScenePtr(kPlayersAt);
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
                         reinterpret_cast<const lobby::Group*>(test::scene::ScenePtr(0x2800)),
                         reinterpret_cast<const Player*>(test::scene::ScenePtr(0x2900)), a3);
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
std::uint32_t __fastcall WrongOpenPrivateChat(LobbySession* self, void* edx, const lobby::Group* group,
                                              const Player* partner, std::uint32_t a3) {
    return LobbyClient_CLobbySession_OpenPrivateChat(self, edx, reinterpret_cast<const lobby::Group*>(partner),
                                                     reinterpret_cast<const Player*>(group), a3);
}

}  // namespace

S3RE_TEST(LobbySessionOpenPrivateChat_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OpenPrivateChat,
            &LobbyClient_CLobbySession_OpenPrivateChat, 3000);
}

S3RE_TEST(LobbySessionOpenPrivateChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OpenPrivateChat, &WrongOpenPrivateChat, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
