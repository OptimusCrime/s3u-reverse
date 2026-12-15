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
//     players (CGroup::GetVector9c 0x5db530, length re-read) other than the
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

#include "game/call.h"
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
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*,
                                            msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareText(const ::s3re::msvc6::String* self, void*,
                                           const char* s);  // msvc6/string.cpp
std::uint32_t __fastcall String_Find(const ::s3re::msvc6::String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // msvc6/string_search.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall LobbyGroupVector_Find(::s3re::watcom::VectorBase* self, void*, std::uint32_t value,
                                               std::uint32_t result);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void*,
                                           const void* other);  // game/framework/misc_helpers.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
void* __fastcall Lobby_CLMChatMessage2_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);           // game/net/lobby_messages.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(
    void* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_AddChatMessage(
    ::s3re::game::lobby::LobbySession* self, void*, std::uint32_t message);    // game/net/lobby_chat_log.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Destroy(void* self, void*);  // game/net/lobby_chat_message.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);      // game/framework/win32_locks.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);             // game/framework/win32_locks.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);    // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);      // game/net/lobby_group.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;
constexpr std::uintptr_t kGroupDefault = 0x005da750;      // LobbyClient::CGroup::CGroup
constexpr std::uintptr_t kToUpperCopy = 0x00444580;       // Lobby_ToUpperCopy (hidden result)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;       // std::string::compare(const char*)
constexpr std::uintptr_t kFindText = 0x00409b40;          // std::string::find(const char*, pos, n)
constexpr std::uintptr_t kConcat = 0x004077f0;            // operator+ (ECX result, EDX left, right)
constexpr std::uintptr_t kGroupsFind = 0x00458810;        // WCValSortedVector<CGroup>::find (value, &out)
constexpr std::uintptr_t kGroupPlayers = 0x005db530;      // LobbyClient::CGroup::GetVector9c
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kSamePlayer = 0x00606ac0;        // Lobby::EqualField4 (AL)
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4
constexpr std::uintptr_t kChatMessageConstruct = 0x005e2ad0;  // Lobby::CLMChatMessage2
constexpr std::uintptr_t kPlayerAddress = 0x005da4e0;     // LobbyClient::CPlayer::GetAddress
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession: a chat message received or sent
S3RE_CODE_CONSTANT std::uintptr_t kRunChatCommand = S3RE_CODE(0x005c67a0, LobbyClient_CLobbySession_RunChatCommand);    // CLobbySession: "/" commands

constexpr std::uint32_t kFindGroupExact = 0;  // the groups' slot 3 mode used here
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kSendDirect = 1;      // SendMessage's last argument
constexpr std::uint32_t kSpaceRun = 5;        // "     " (0x7a1a88)

// The original's frame (F = ESP after its prologue).
constexpr std::size_t kHeadAllocatorAt = 0x09;
constexpr std::size_t kCopyAllocatorAt = 0x0a;
constexpr std::size_t kPartAllocatorAt = 0x0b;
constexpr std::size_t kCopyAt = 0x0c;
constexpr std::size_t kLockAt = 0x1c;
constexpr std::size_t kIndexAt = 0x20;
constexpr std::size_t kLowAt = 0x24;   // the first character / the head
constexpr std::size_t kHighAt = 0x34;  // its upper-case copy / the tail
constexpr std::size_t kEmptyAt = 0x44;
constexpr std::size_t kObjectAt = 0x54;  // the joined text / the messages
constexpr std::size_t kGroupAt = 0x74;


void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

bool IsCommand(Cleanups& c, std::uint8_t* frame, String* copy) {
    String* const first = FrameAt<String>(frame, kLowAt);
    String* const upper = FrameAt<String>(frame, kHighAt);
    Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), first, Address(copy), 0, 1,
         Address(frame + kPartAllocatorAt));
    c.Push(kStringDestroy, first);
    const std::uint32_t made = Call(S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy), first, Address(upper));
    c.Push(kStringDestroy, upper);
    const bool command =
        Call(S3RE_CALL(kCompareText, msvc6::String_CompareText), made, Address(texts::kSlash.c_str())) == 0;
    EraseAndFree(c, upper);
    EraseAndFree(c, first);
    return command;
}

// Every run of five spaces loses one space, until none is left.
void ShortenSpaceRuns(Cleanups& c, std::uint8_t* frame, String* copy) {
    const char* const run = texts::kChatSpaceRun.c_str();
    String* const head = FrameAt<String>(frame, kLowAt);
    String* const tail = FrameAt<String>(frame, kHighAt);
    String* const joined = FrameAt<String>(frame, kObjectAt);
    while (Call(S3RE_CALL(kFindText, msvc6::String_Find), copy, Address(run), 0, kSpaceRun) != Npos()) {
        const std::uint32_t at = Call(S3RE_CALL(kFindText, msvc6::String_Find), copy, Address(run), 0, kSpaceRun);
        Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), tail, Address(copy), at + 1, Npos(),
             Address(frame + kPartAllocatorAt));
        c.Push(kStringDestroy, tail);
        Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), head, Address(copy), 0, at,
             Address(frame + kHeadAllocatorAt));
        c.Push(kStringDestroy, head);
        S3RE_CALL(kConcat, msvc6::String_ConcatString)(joined, head, tail);
        c.Push(kStringDestroy, joined);
        Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), copy, Address(joined), 0, Npos());
        EraseAndFree(c, joined);
        EraseAndFree(c, head);
        EraseAndFree(c, tail);
    }
}

void SendToGroup(Cleanups& c, std::uint8_t* frame, LobbySession* session, std::uint32_t group, String* copy) {
    std::uint8_t* const local = frame + kGroupAt;
    std::uint8_t* const message = frame + kObjectAt;
    Call(S3RE_CALL(kGroupsFind, watcom::LobbyGroupVector_Find), GroupsOf(session), group, Address(local));
    auto* players =
        static_cast<VectorBase*>(Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), local)));
    for (std::uint32_t i = 0; i < players->length;
         ++i, players = static_cast<VectorBase*>(
                  Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), local)))) {
        players = static_cast<VectorBase*>(
            Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), local)));
        const std::uint32_t player =
            players->data +
            Call(S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex), players, i) * kPlayerBytes;
        if (static_cast<std::uint8_t>(
                Call(S3RE_CALL(kSamePlayer, Lobby_EqualField4), player, session->ownPlayer)) != 0) {
            continue;
        }
        const std::uint32_t from = Call(S3RE_CALL(kGetId, Folded_GetMember4), session->ownPlayer);
        const std::uint32_t made = Call(S3RE_CALL(kChatMessageConstruct, Lobby_CLMChatMessage2_Construct), message,
                                        Call(S3RE_CALL(kGetId, Folded_GetMember4), local), from, Address(copy), 0);
        c.Push(kMessageUnwind, message);
        players = static_cast<VectorBase*>(
            Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), local)));
        const std::uint32_t to =
            players->data +
            Call(S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex), players, i) * kPlayerBytes;
        const std::uint32_t address = Call(S3RE_CALL(kPlayerAddress, LobbyClient_CPlayer_GetAddress), to);
        Call(S3RE_CALL(kSendMessage, Lobby_CLobbyProtocol_SendMessage), session->connection, address, made,
             kSendDirect);
        c.Pop();
        Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), message);
    }
    const std::uint32_t own = Call(S3RE_CALL(kGetId, Folded_GetMember4), session->ownPlayer);
    const std::uint32_t chat = Call(S3RE_CALL(kChatConstruct, LobbyClient_CChatMessage_ConstructFull), message,
                                    Call(S3RE_CALL(kGetId, Folded_GetMember4), group), own, Address(copy), 0);
    c.Push(kChatDestroy, message);
    Call(S3RE_CALL(kAddChatMessage, LobbyClient_CLobbySession_AddChatMessage), session, chat);
    c.Pop();
    Call(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), message);
}

}  // namespace

using SendChatMessageFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, std::uint32_t group,
                                                     const String* text);
void LobbyClient_CLobbySession_SendChatMessage();
std::uint32_t __fastcall SendChatMessageBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args);

S3RE_FRAME_THUNK(LobbyClient_CLobbySession_SendChatMessage, SendChatMessageBody, 0x19c, 8)

S3RE_HOOK_NAKED(0x005c62b0, LobbyClient_CLobbySession_SendChatMessage, SendChatMessageFn,
                Original_LobbyClient_CLobbySession_SendChatMessage, LobbyClient_CLobbySession_SendChatMessage);

// Purpose: sends a chat line typed in the lobby to the other players of a
// group (and keeps it in the session's chat), or runs it as a command when
// it starts with "/".
std::uint32_t __fastcall SendChatMessageBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const session = static_cast<LobbySession*>(Pointer(self));
    const std::uint32_t group = args[0];
    String* const copy = FrameAt<String>(frame, kCopyAt);
    std::uint8_t* const lock = frame + kLockAt;
    Cleanups c;
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), lock, session->lock);
        c.Push(kLockDestroy, lock);
        Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), copy, args[1], 0, Npos(),
             Address(frame + kCopyAllocatorAt));
        c.Push(kStringDestroy, copy);
        if (static_cast<std::uint8_t>(
                Call(S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost), session)) != 0) {
            EraseAndFree(c, copy);
            c.Pop();
            eax = Call(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lock);
            return;
        }
        std::uint8_t* const local = frame + kGroupAt;
        Call(S3RE_CALL(kGroupDefault, LobbyClient_CGroup_Construct), local);
        c.Push(kGroupDestroy, local);
        String* const empty = FrameAt<String>(frame, kEmptyAt);
        empty->allocator = frame[kCopyAllocatorAt];
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), empty, 0);
        c.Push(kStringDestroy, empty);
        VectorBase* const groups = GroupsOf(session);
        auto* const index = FrameAt<std::uint32_t>(frame, kIndexAt);
        *index = 0;
        if (groups->length != 0) {
            const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(groups->vtable));
            if (reinterpret_cast<FindFn>(vtable[kFindSlot])(groups, nullptr, Pointer(group), kFindGroupExact,
                                                             index) != 0) {
                if (IsCommand(c, frame, copy)) {
                    Call(kRunChatCommand, session, group, Address(copy));
                } else {
                    ShortenSpaceRuns(c, frame, copy);
                    SendToGroup(c, frame, session, group, copy);
                }
            }
        }
        EraseAndFree(c, empty);
        c.Pop();
        Call(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), local);
        c.Pop();
        Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), copy);
        c.Pop();
        eax = Call(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lock);
    });
    return eax;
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
        players->data = test::scene::SceneAt(0x1800);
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
        groups->length = rng.Chance(1, 6) ? 0 : 1 + rng.Below(4);
        session->ownPlayer = test::scene::SceneAt(0x2a00);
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
                         test::scene::SceneAt(0x2800), reinterpret_cast<const String*>(test::scene::ScenePtr(kTextAt)));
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
std::uint32_t __fastcall WrongSendChatMessage(LobbySession* self, void* edx, std::uint32_t group, const String* text) {
    String* const shortened = const_cast<String*>(text);
    if (shortened->len > 0) {
        shortened->len = shortened->len - 1;
        shortened->ptr[shortened->len] = 0;
    }
    return reinterpret_cast<SendChatMessageFn>(&LobbyClient_CLobbySession_SendChatMessage)(self, edx, group, text);
}

}  // namespace

S3RE_TEST(LobbySendChatMessage_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_SendChatMessage,
            reinterpret_cast<SendChatMessageFn>(&LobbyClient_CLobbySession_SendChatMessage), 3000);
}

S3RE_TEST(LobbySendChatMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_SendChatMessage, &WrongSendChatMessage, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
