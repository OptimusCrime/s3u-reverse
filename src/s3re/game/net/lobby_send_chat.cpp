// LobbyClient::priv::CLobbySession::SendChatMessage (0x005c62b0;
// Dirk\lobbyclient.cpp; r20-part5): (group, const string& text) ret 8.
//
// Under the session's lock (Win32::CLock 0x60da00 on +0x4c, a local), with a
// copy of the text (string(text, 0, npos)):
// - connection lost (IsConnectionLost 0x5cb7d0): the copy erased and freed,
//   ~CLock. EAX: ~CLock's.
// - Else a local CGroup (0x5da750) and an empty string (_Tidy(false)); when
//   the session's groups (+0x11c) hold `group` (slot 3 (group, 0, &index)):
//   - the copy's first character upper-cased (Lobby_ToUpperCopy 0x444580 of
//     string(copy, 0, 1)) equal to "/" (compare 0x40a0e0): a command, handed
//     to CLobbySession::RunChatCommand (0x5c67a0) (group, &copy);
//   - else every run of five spaces loses one space (find 0x409b40 twice,
//     the copy = string(copy, 0, at) + string(copy, at + 1) (operator+
//     0x4077f0), repeated until none is left); the group copied into the
//     local (WCValSortedVector<CGroup>::find 0x458810); for each of its
//     players (CGroup::GetPlayers 0x5db530, length re-read) other than the
//     own player (+0x5c; Lobby::EqualField4 0x606ac0): Lobby::
//     CLMChatMessage2 (0x5e2ad0) (id of the group, id of the own player,
//     &copy, 0) sent to the player's address (SendMessage 0x606ff0 (address,
//     message, 1)) and destroyed; then a CChatMessage (0x5dc210) (id of
//     `group`, id of the own player, &copy, 0) handed to
//     CLobbySession::AddChatMessage (0x5cbd00) and destroyed (0x5dc350).
//   The empty string erased and freed, ~CGroup, ~string, ~CLock.
// Unwinding (EH map 0x683950) by stage. The locals sit at the original's
// frame offsets (S3RE_FRAME_THUNK); the copies' allocator bytes are its
// uninitialized frame bytes (+0x09..+0x0b), read from the mirrored frame.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*,
                                            msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall LobbyGroupVector_Find(::s3re::watcom::VectorBase* self, void*, const s3re::game::lobby::Group* value,
                                               s3re::game::lobby::Group* result);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);           // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendProtocolMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void*);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_RunChatCommand(lobby::LobbySession* self, void* edx,
                                                                  const lobby::Group* group,
                                                                  const msvc6::String* text);  // game/net/lobby_chat_command.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;
constexpr std::uintptr_t kGroupDefault = 0x005da750;      // LobbyClient::CGroup::CGroup
constexpr std::uintptr_t kToUpperCopy = 0x00444580;       // Lobby_ToUpperCopy (hidden result)
constexpr std::uintptr_t kGroupsFind = 0x00458810;        // WCValSortedVector<CGroup>::find (value, &out)
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kSamePlayer = 0x00606ac0;        // Lobby::EqualField4 (AL)
constexpr std::uintptr_t kChatMessageConstruct = 0x005e2ad0;  // Lobby::CLMChatMessage2
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendProtocolMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession: a chat message received or sent
S3RE_CODE_CONSTANT std::uintptr_t kRunChatCommand = S3RE_CODE(0x005c67a0, LobbyClient_CLobbySession_RunChatCommand);    // CLobbySession: "/" commands

constexpr std::uint32_t kFindGroupExact = 0;  // the groups' slot 3 mode used here
constexpr std::uint32_t kSendDirect = 1;      // SendMessage's last argument
constexpr std::uint32_t kSpaceRun = 5;        // "     " (0x7a1a88)

// The original's frame (F = ESP after its prologue).
struct SendChatFrame {
    std::uint8_t unk00[9];
    std::uint8_t headAllocator;              // +0x09
    std::uint8_t copyAllocator;              // +0x0a
    std::uint8_t partAllocator;              // +0x0b
    String copy;                             // +0x0c
    framework::CLock lock;                   // +0x1c
    std::uint32_t index;                     // +0x20
    String low;                              // +0x24 the first character / the head
    String high;                             // +0x34 its upper-case copy / the tail
    String empty;                            // +0x44
    union {                                  // +0x54 one after the other
        String joined;
        msvc6::ObjectBytes<framework::CLMGeneric> message;
        msvc6::ObjectBytes<lobby::ChatMessage> chat;
    };
    msvc6::ObjectBytes<lobby::Group> group;  // +0x74
};
static_assert(sizeof(void*) != 4 || (offsetof(SendChatFrame, partAllocator) == 0x0b && offsetof(SendChatFrame, index) == 0x20));
static_assert(sizeof(void*) != 4 || (offsetof(SendChatFrame, joined) == 0x54 && offsetof(SendChatFrame, group) == 0x74));

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

bool IsCommand(Cleanups& c, SendChatFrame* frame, String* copy) {
    String* const first = &frame->low;
    String* const upper = &frame->high;
    first->FromSubstr(copy, 0, 1, &frame->partAllocator);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), first);
    const msvc6::String* const made = S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(first, nullptr, upper);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upper);
    const bool command =
        made->CompareText(texts::kSlash.c_str()) == 0;
    EraseAndFree(c, upper);
    EraseAndFree(c, first);
    return command;
}

// Every run of five spaces loses one space, until none is left.
void ShortenSpaceRuns(Cleanups& c, SendChatFrame* frame, String* copy) {
    const char* const run = texts::kChatSpaceRun.c_str();
    String* const head = &frame->low;
    String* const tail = &frame->high;
    String* const joined = &frame->joined;
    while (copy->Find(run, 0, kSpaceRun) != Npos()) {
        const std::uint32_t at = copy->Find(run, 0, kSpaceRun);
        tail->FromSubstr(copy, at + 1, Npos(), &frame->partAllocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), tail);
        head->FromSubstr(copy, 0, at, &frame->headAllocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), head);
        msvc6::Join(joined, head, tail);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), joined);
        copy->AssignSubstr(joined, 0, Npos());
        EraseAndFree(c, joined);
        EraseAndFree(c, head);
        EraseAndFree(c, tail);
    }
}

void SendToGroup(Cleanups& c, SendChatFrame* frame, LobbySession* session, const lobby::Group* group, String* copy) {
    lobby::Group* const local = frame->group.get();
    framework::CLMGeneric* const message = frame->message.get();
    S3RE_CALL(kGroupsFind, watcom::LobbyGroupVector_Find)(GroupsOf(session), nullptr, group, local);
    auto* players =
        local->GetPlayers();
    for (std::uint32_t i = 0; i < players->length;
         ++i, players = local->GetPlayers()) {
        players = local->GetPlayers();
        const lobby::Player* const player =
            &(*players)[S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, i)];
        if (static_cast<std::uint8_t>(
                S3RE_CALL(kSamePlayer, LobbyClient_CPlayer_IsSame)(player, nullptr, session->ownPlayer)) != 0) {
            continue;
        }
        const std::uint32_t from = session->ownPlayer->GetId();
        framework::CLMGeneric* const made = S3RE_CALL(kChatMessageConstruct, Lobby_CLMChatMessage2_Construct)(
            message, nullptr, local->GetId(), from, copy, 0);
        c.Push(MessageUnwind(), message);
        players = local->GetPlayers();
        lobby::Player* const to =
            &(*players)[S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, i)];
        lobby::SocketAddress* const address = to->GetAddress();
        session->connection->SendProtocolMessage(address, made, kSendDirect);
        c.Pop();
        message->Destroy();
    }
    const std::uint32_t own = session->ownPlayer->GetId();
    lobby::ChatMessage* const block = frame->chat.get();  // the same frame bytes, now a chat message
    lobby::ChatMessage* const chat = block->ConstructFull(group->GetId(), own, copy, 0);
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), block);
    session->AddChatMessage(chat);
    c.Pop();
    block->Destroy();
}

}  // namespace

// The stack arguments.
struct SendChatMessageArgs {
    const lobby::Group* group;
    const String* text;
};

void __fastcall SendChatMessageBody(LobbySession* self, SendChatFrame* frame, const SendChatMessageArgs* args);

#if S3RE_64BIT()
std::uint32_t __fastcall LobbyClient_CLobbySession_SendChatMessage(LobbySession* self, void*, const lobby::Group* group,
                                                                   const String* text) {
    RunInFrame(&SendChatMessageBody, self, SendChatMessageArgs{group, text});
    return 0;  // (left over in the original, no caller reads it)
}
#else
__declspec(naked) std::uint32_t __fastcall LobbyClient_CLobbySession_SendChatMessage(LobbySession* /*self*/, void* /*edx*/,
                                                                                   const lobby::Group* /*group*/,
                                                                                   const String* /*text*/)
    S3RE_FRAME_THUNK(SendChatMessageBody, 0x19c, 8)
#endif  // S3RE_64BIT()

using SendChatMessageFn = decltype(&LobbyClient_CLobbySession_SendChatMessage);
S3RE_HOOK_NAKED(0x005c62b0, LobbyClient_CLobbySession_SendChatMessage, SendChatMessageFn,
                Original_LobbyClient_CLobbySession_SendChatMessage, LobbyClient_CLobbySession_SendChatMessage);

// Purpose: sends a chat line typed in the lobby to the other players of a
// group (and keeps it in the session's chat), or runs it as a command when
// it starts with "/".
void __fastcall SendChatMessageBody(LobbySession* self, SendChatFrame* frame, const SendChatMessageArgs* args) {
    LobbySession* const session = self;
    const lobby::Group* const group = args->group;
    String* const copy = &frame->copy;
    framework::CLock* const lock = &frame->lock;
    Cleanups c;
    Guarded(c, [&] {
        lock->Lock(session->lock);
        c.Push(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lock);
        copy->FromSubstr(args->text, 0, Npos(), &frame->copyAllocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), copy);
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) != 0) {
            EraseAndFree(c, copy);
            c.Pop();
            lock->Unlock();
            return;
        }
        lobby::Group* const local = frame->group.get();
        local->Construct();
        c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), local);
        String* const empty = &frame->empty;
        empty->allocator = frame->copyAllocator;
        empty->Tidy(0);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), empty);
        VectorBase* const groups = GroupsOf(session);
        auto* const index = &frame->index;
        *index = 0;
        if (groups->length != 0) {
            if (groups->Find(group, kFindGroupExact, index) != 0) {
                if (IsCommand(c, frame, copy)) {
                    S3RE_CALL(kRunChatCommand, LobbyClient_CLobbySession_RunChatCommand)(session, nullptr, group, copy);
                } else {
                    ShortenSpaceRuns(c, frame, copy);
                    SendToGroup(c, frame, session, group, copy);
                }
            }
        }
        EraseAndFree(c, empty);
        c.Pop();
        local->Destroy();
        c.Pop();
        copy->Destroy();
        c.Pop();
        lock->Unlock();
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene; its groups with the
// kit's logging vtable (slot 3 finds one time in two); the text a random
// string of spaces, letters and "/" over a scene buffer. Stubs: the lock,
// IsConnectionLost (lost one time in eight), the CGroup members, the
// groups' find (fills the local group's id and players: up to 3 over the
// scene), the index check (the index), EqualField4 (random AL), the
// message and chat message members, SendMessage, AddChatMessage,
// RunChatCommand. Real: the string members (find, substrings, operator+,
// the upper-case copy, compare), GetVector9c, GetAddress, the ids. Any
// stub may throw (one throw per run). Compared: EAX, the exception, the
// stub calls, the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kTextAt = 0x2f00;
constexpr std::uint32_t kTextBufferAt = 0x3400;

// The text (a String at kTextAt, its buffer at kTextBufferAt) in the
// initial scene image.
void PutChatText(std::uint8_t* image, test::Rng& rng) {
    std::uint8_t* const buffer = image + kTextBufferAt;
    buffer[0] = static_cast<std::uint8_t>(rng.Below(3));
    const std::uint32_t length = rng.Below(30);
    static const char kAlphabet[] = "     ab/";
    for (std::uint32_t i = 0; i < length; ++i) {
        buffer[1 + i] = static_cast<std::uint8_t>(kAlphabet[rng.Below(8)]);
    }
    if (length > 0 && rng.Chance(1, 4)) {
        buffer[1] = '/';
    }
    buffer[1 + length] = 0;
    auto* const text = reinterpret_cast<String*>(image + kTextAt);
    text->allocator = static_cast<std::uint8_t>(rng.Next32());
    text->ptr = reinterpret_cast<char*>(test::scene::ScenePtr(kTextBufferAt + 1));
    text->len = length;
    text->res = length + rng.Below(4);
}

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
    stubs.Install<1, kLockConstruct>(plain);
    stubs.Install<0, kLockDestroy>(plain);
    stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 8) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kGroupDefault>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<2, kGroupsFind>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        const std::uint32_t local = a[1];
        *static_cast<std::uint32_t*>(Pointer(local + 4)) = rng.Next32();  // the id
        auto* const players = static_cast<VectorBase*>(Pointer(local + 0x9c));
        players->data = test::scene::ScenePtr(0x1800);
        players->length = rng.Below(4);
        return rng.Next32();
    });
    stubs.Install<1, kPlayersIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    });
    stubs.Install<1, kSamePlayer>(plain);
    stubs.Install<4, kChatMessageConstruct>(self);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<4, kChatConstruct>(self);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kAddChatMessage>(plain);
    stubs.Install<2, kRunChatCommand>(plain);
}

void Compare(test::Context& ctx, SendChatMessageFn original, SendChatMessageFn ours, int cases) {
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
        groups->length = rng.Chance(1, 6) ? 0 : 1 + rng.Below(4);
        session->ownPlayer = reinterpret_cast<lobby::Player*>(test::scene::SceneAt(0x2a00));
        PutChatText(initial.data(), rng);
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](SendChatMessageFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                         reinterpret_cast<const lobby::Group*>(test::scene::ScenePtr(0x2800)),
                         reinterpret_cast<const String*>(test::scene::ScenePtr(kTextAt)));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "send chat message", i)) {
            return;
        }
    }
}

// Wrong: no space runs shortened (the command check only).
std::uint32_t __fastcall WrongSendChatMessage(LobbySession* self, void* edx, const lobby::Group* group, const String* text) {
    String* const shortened = const_cast<String*>(text);
    if (shortened->len > 0) {
        shortened->len = shortened->len - 1;
        shortened->ptr[shortened->len] = 0;
    }
    return LobbyClient_CLobbySession_SendChatMessage(self, edx, group, text);
}

}  // namespace

S3RE_TEST(LobbySendChatMessage_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_SendChatMessage,
            &LobbyClient_CLobbySession_SendChatMessage, 3000);
}

S3RE_TEST(LobbySendChatMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_SendChatMessage, &WrongSendChatMessage, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
