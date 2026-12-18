// The lobby chat log of LobbyClient::priv::CLobbySession (Dirk\lobbyclient.cpp;
// r21-part2). The session keeps every chat line (+0x154); while the chat log
// is on (+0x1d4) each line is also written to the log file stream (+0x1d8,
// an MSVCIRT ofstream on "Chatlog.txt", opened in append mode on first use);
// while it is off the last 100 lines are kept in a backlog (+0x230), which
// goes to the file when the log is switched on.
//
// AddChatMessage (0x005cbd00) (const CChatMessage& message) ret 4:
// - Two local strings, the group's and the sender's name, both "None"
//   (string(alloc) 0x407880, then assigned through two temporaries).
// - The message appended to the chat lines (insertAt 0x458ad0 (length,
//   message)).
// - Its group looked up (FindGroup inlined: two strings "", a CGroupEntry,
//   a CGroup with the message's group id (+4), the groups' slot 3 (group,
//   1, &index)); when found: the group's name (CGroup::GetName 0x5db130);
//   the sender (+8, Folded_GetMember8 0x451100): 0 means the server
//   ("[Server]"); otherwise a CPlayer with that id (0x5d9ec0) is looked up
//   in the group's players (slot 3 (player, 1, &index)) and, when found,
//   gives the sender's name (CPlayer::GetName 0x5da3b0).
// - Log on: the stream opened if its filebuf (0x5c9e10) has no file
//   (+0x4c == -1): open("Chatlog.txt", out | app, filebuf::openprot), three
//   empty lines, "New Chatsession", two empty lines. Then time(), and the
//   line "<asctime's first 24 characters> [<group>] <sender>: <text>" (or
//   " [whispered]: " when bit 0 of the message's +0x1c is set), each line
//   ended by put('\n') and the flush manipulator.
// - Log off: the message appended to the backlog; while it holds more than
//   100 lines the first is removed (removeAt 0x5e0ab0 at base_index_check
//   0x44ddb0 (0)).
// - Both names erased and freed; EAX: _Tidy's.
//
// ToggleChatLog (0x005c8e50, was Lobby_sub_5c8e50) (CGroup* group) ret 4, the
// "/CHATLOG" command (RunChatCommand 0x5c67a0):
// - The same two "None" names.
// - Log on: the line "Chat log deactivated" (a CChatMessage of `group` from
//   the own player, 0x5dc210 (id of the group, id of the own player, &text,
//   0)) through AddChatMessage, then the log is off.
// - Log off: the log is on; the stream opened as above; a non-empty backlog
//   is written: time() once, "Backlog start: ", then for each of the first
//   (at most 100) lines its group and sender looked up as in AddChatMessage
//   (a sender not in the group: "[PID <id>]" by sprintf), the names kept
//   from the line before when the group isn't found, and the line written
//   with that one time stamp; then the backlog emptied (bare_resize(0)
//   0x44e980, length 0) and "Backlog end". Then the line "Chat log
//   activated" through AddChatMessage.
// - The sender's name erased and freed; the group's name erased inline
//   (_Split, memmove, _Grow, _Eos) and freed. EAX: _Tidy's.
//
// Unwinding (EH maps 0x684700 / 0x683f58) by stage through the Cleanups
// stack. Allocator bytes: the locals' are uninitialized frame bytes in the
// original; they never leave the functions except in ToggleChatLog's two
// chat lines (the CChatMessage copies the text's allocator into the chat
// lines), so ToggleChatLog reads those two (+0x15, +0x12) from its mirrored
// frame (S3RE_FRAME_THUNK); everywhere else ours use 0.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/error_hook.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"
#include "game/net/lobby_group_methods.h"
#include "game/net/lobby_player_methods.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void*);  // 0x450ae0
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::msvc6::old_ios {
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ostream_PutText(::s3re::msvc6::old_ios::Ostream* self, void*,
                                                                 const char* text);  // msvc6/host_crt_iostream.cpp
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ostream_PutChar(::s3re::msvc6::old_ios::Ostream* self, void*,
                                                                 std::uint32_t c);  // msvc6/host_crt_iostream.cpp
void __fastcall Host_Ofstream_Open(::s3re::msvc6::old_ios::Ostream* self, void*, const char* name,
                                   std::int32_t mode, std::int32_t prot);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
void* __fastcall ostream_ApplyManipulator(
    void* self, void*, void(__cdecl* manipulator)(void* stream));  // game/framework/console_thread_small.cpp
std::uint32_t __fastcall Lobby_GetVirtualBaseMember4_5c9e10(void* self,
                                                            void*);  // game/net/lobby_client_records.cpp
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self, void*);     // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);       // game/framework/folded_getters.cpp
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*,
                                                     msvc6::String* result);  // game/net/lobby_player_records.cpp
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void*);  // game/net/lobby_chat_message.cpp
}  // namespace s3re::game
namespace s3re::game {
std::uint32_t __fastcall ChatMessageVector_InsertAt(watcom::VectorBase* self, void* edx, std::int32_t index,
                                                    const lobby::ChatMessage* value);  // game/net/lobby_chat_vector_insert.cpp
}  // namespace s3re::game
namespace s3re::game::ui {
std::uint32_t __fastcall Folded_GetMember8(const void* self, void*);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyRecordVector_RemoveAt(::s3re::watcom::VectorBase* self, void*,
                                                    std::int32_t index);  // watcom/lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer);                // msvc6/host_crt_time.cpp
struct Msvc6Tm;                                                        // msvc6/host_crt_time.cpp
Msvc6Tm* __cdecl HostCrt_Localtime(const std::int32_t* timer);         // msvc6/host_crt_time.cpp
char* __cdecl HostCrt_Asctime(const Msvc6Tm* time);                    // msvc6/host_crt_time.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

// _Tidy(bool) as these callers use it: they keep its EAX.
using TidyEaxFn = std::uint32_t(__fastcall*)(msvc6::String* self, void* edx, std::uint32_t built);

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kChatInsertAt = S3RE_CODE(0x00458ad0, ChatMessageVector_InsertAt);     // WCValOrderedVector<CChatMessage>::insertAt (index, &msg)
constexpr std::uintptr_t kChatIndexCheck = 0x0044ddb0;   // WCValOrderedVector<CChatMessage>::base_index_check
constexpr std::uintptr_t kChatRemoveAt = 0x005e0ab0;     // WCValOrderedVector<CChatMessage>::removeAt (as LobbyRecord20)
constexpr std::uintptr_t kChatBareResize = 0x0044e980;   // WCValVector<CChatMessage>::bare_resize
constexpr std::uintptr_t kGetSender = 0x00451100;        // Folded_GetMember8 (the message's sender id)
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kPlayerWithId = 0x005d9ec0;     // CPlayer::CPlayer_id
constexpr std::uintptr_t kChatConstruct = 0x005dc210;    // CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);      // CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;
constexpr std::uintptr_t kMemmove = 0x0061e860;          // the CRT's memmove
// The CRT's clock (platform library).
constexpr std::uintptr_t kTime = 0x0061f6a7;
constexpr std::uintptr_t kLocaltime = 0x0061f547;
constexpr std::uintptr_t kAsctime = 0x0061f455;
// The chat log stream (MSVCIRT, platform library).
constexpr std::uintptr_t kStreamBuffer = 0x005c9e10;     // the ofstream's filebuf (ios::bp through the vbtable)
constexpr std::uintptr_t kStreamOpen = 0x0061cdba;       // ofstream::open(name, mode, prot)
constexpr std::uintptr_t kStreamPut = 0x0061c4f0;        // ostream::put(char)
constexpr std::uintptr_t kStreamPutText = 0x0061c6b2;    // ostream::operator<<(const char*)
constexpr std::uintptr_t kApplyManipulator = 0x004063f0; // ostream_ApplyManipulator
S3RE_CODE_CONSTANT std::uintptr_t kFlushManipulator = S3RE_CODE(0x00406410, ostream_Flush); // flush(ostream&)

constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kChatBytes = 0x20;
constexpr std::uint32_t kFileNoneAt = 0x4c;  // filebuf: the file descriptor (-1: no file)
constexpr std::int32_t kNoFile = -1;
constexpr std::uint32_t kOpenAppend = 0x0a;  // ios::out | ios::app
constexpr std::uint32_t kStampChars = 24;    // asctime's text without its '\n'
constexpr std::uint32_t kBacklogLines = 100;
constexpr std::uint32_t kNewline = '\n';
constexpr std::uint32_t kFindPlayerMode = 1;


const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

VectorBase* ChatLinesOf(LobbySession* session) { return &session->chatMessages; }
VectorBase* BacklogOf(LobbySession* session) { return &session->chatBacklog; }
std::uint32_t StreamOf(LobbySession* session) { return Address(session->chatLog); }

// --- the stream --------------------------------------------------------------

std::uint32_t Put(std::uint32_t stream, const char* text) {
    return reinterpret_cast<std::uint32_t>(S3RE_CALL(kStreamPutText, msvc6::old_ios::Host_Ostream_PutText)(reinterpret_cast<s3re::msvc6::old_ios::Ostream*>(stream), nullptr, text));
}

// "<< endl" as the original writes it: put('\n'), then the flush manipulator.
void EndLine(std::uint32_t stream) {
    void* const put = S3RE_CALL(kStreamPut, msvc6::old_ios::Host_Ostream_PutChar)(
        reinterpret_cast<s3re::msvc6::old_ios::Ostream*>(stream), nullptr, kNewline);
    // flush (0x406410) is declared as an ostream& -> ostream& function; the
    // manipulator parameter as the original's apply takes it.
    S3RE_CALL(kApplyManipulator, ostream_ApplyManipulator)(
        put, nullptr, reinterpret_cast<void(__cdecl*)(void*)>(kFlushManipulator));
}

// The stream opened (with the session header) unless it has a file.
void OpenIfClosed(std::uint32_t stream) {
    const std::uint32_t buffer = S3RE_CALL(kStreamBuffer, Lobby_GetVirtualBaseMember4_5c9e10)(reinterpret_cast<void*>(stream), nullptr);
    if (*static_cast<const std::int32_t*>(Pointer(buffer + kFileNoneAt)) != kNoFile) {
        return;
    }
    S3RE_CALL(kStreamOpen, msvc6::old_ios::Host_Ofstream_Open)(reinterpret_cast<s3re::msvc6::old_ios::Ostream*>(stream), nullptr, texts::kChatLogFile.c_str(), kOpenAppend, g_filebufOpenprot.get());
    EndLine(stream);
    EndLine(stream);
    EndLine(stream);
    const std::uint32_t out = Put(stream, texts::kNewChatSession.c_str());
    EndLine(out);
    EndLine(out);
}

// --- the names ---------------------------------------------------------------

// FindGroup (lobby_session_handlers.h) with the id read by `readId` (called
// after the entry is made).
template <class ReadId>
std::uint32_t FindMessageGroup(Cleanups& c, LobbySession* session, ReadId readId) {
    String first{};
    String second{};
    lobby::GroupRecord entry{};
    lobby::Group group{};
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, &first, empty, kDefaultTemps);
    BuildString(c, &second, empty, kDefaultTemps);
    const lobby::GroupRecord* const entryAddress = entry.ConstructEntry();
    c.Push(S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0), &entry);
    const std::uint32_t id = reinterpret_cast<framework::LobbyIdObject*>(readId())->GetId();
    group.ConstructFull(id, 0, &second, &first, 0, entryAddress, 0, 0);
    c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), &group);
    VectorBase* const groups = GroupsOf(session);
    std::uint32_t found = 0;
    std::uint32_t index = kNotFound;
    if (groups->length != 0) {
        if (groups->Find(&group, kFindGroupMode, &found) != 0) {
            index = found;
        }
    }
    c.Pop();
    group.Destroy();
    c.Pop();
    entry.address.host.Destroy();
    EraseAndFree(c, &second);
    EraseAndFree(c, &first);
    return index;
}

// `target` = the string a getter (CGroup::GetName 0x5db130, CPlayer::GetName
// 0x5da3b0) returns in a temporary: `getName(String* result)`.
template <class GetName>
void AssignFromTemporary(Cleanups& c, String* target, GetName getName) {
    String temporary{};
    const msvc6::String* const made = getName(&temporary);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &temporary);
    target->AssignSubstr(made, 0, Npos());
    EraseAndFree(c, &temporary);
}

// `target` = `text` through a temporary string(text).
void AssignFromText(Cleanups& c, String* target, const char* text) {
    String temporary{};
    const std::uint8_t allocator = 0;
    temporary.FromText(text, &allocator);
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &temporary);
    target->AssignSubstr(&temporary, 0, Npos());
    c.Pop();
    temporary.Tidy(1);
}

lobby::PlayerVector* PlayersOf(LobbySession* session, std::uint32_t group) {
    return GroupAt(session, group)->GetPlayers();
}

// The group's and the sender's names of a message whose group is group
// `index` (0x5cc0a6..0x5cc22e; ToggleChatLog 0x5c9461..0x5c9740).
// `message()` gives the message (ToggleChatLog indexes its backlog each
// time); `pidFallback`: a sender not in the group gets "[PID <id>]"
// (ToggleChatLog) instead of keeping the name it had.
template <class Message>
void ResolveNames(Cleanups& c, LobbySession* session, std::uint32_t index, Message message, bool pidFallback,
                  String* groupName, String* sender) {
    lobby::Group* const group = GroupAt(session, index);
    AssignFromTemporary(c, groupName, [group](String* result) { return group->GetName(result); });
    if (S3RE_CALL(kGetSender, game::ui::Folded_GetMember8)(message(), nullptr) == 0) {
        AssignFromText(c, sender, texts::kServerName.c_str());
        return;
    }
    lobby::Player player{};
    player.ConstructWithId(
        S3RE_CALL(kGetSender, game::ui::Folded_GetMember8)(message(), nullptr));
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), &player);
    auto* const players = PlayersOf(session, index);
    std::uint32_t found = 0;
    std::uint32_t at = kNotFound;
    if (players->length != 0) {
        if (players->Find(&player, kFindPlayerMode, &found) != 0) {
            at = found;
        }
    }
    c.Pop();
    player.Destroy();
    if (static_cast<std::int32_t>(at) >= 0) {
        auto* const list = PlayersOf(session, index);
        const std::uint32_t checked =
            S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex)(list, nullptr, at);
        lobby::Player* const named = &(*list)[checked];
        AssignFromTemporary(c, sender, [named](String* result) { return named->GetName(result); });
    } else if (pidFallback) {
        char buffer[0x800];
        msvc6::Sprintf(
            buffer, texts::kPidName.c_str(), S3RE_CALL(kGetSender, game::ui::Folded_GetMember8)(message(), nullptr));
        AssignFromText(c, sender, buffer);
    }
}

// --- one line of the log -------------------------------------------------------

// How the time stamp string starts: string(alloc) (AddChatMessage) or
// _Tidy(false) (ToggleChatLog).
enum class StampStart { Default, Tidy };

// "<stamp> [<group>] <sender>: <text>" (or " [whispered]: ") with the time
// `now` (0x5cc2f5..0x5cc770; ToggleChatLog 0x5c9740..0x5c9bd7).
template <class Message>
void WriteLine(Cleanups& c, std::uint32_t stream, Message message, const std::uint32_t* now, StampStart start,
               const String* groupName, const String* sender, bool whispered) {
    const msvc6::Msvc6Tm* const calendar =
        S3RE_CALL(kLocaltime, msvc6::HostCrt_Localtime)(reinterpret_cast<const std::int32_t*>(now));
    const char* const asctime = S3RE_CALL(kAsctime, msvc6::HostCrt_Asctime)(calendar);
    String stamp{};
    const std::uint8_t allocator = 0;
    if (start == StampStart::Default) {
        stamp.Default(&allocator);
    } else {
        stamp.Tidy(0);
    }
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &stamp);
    if (asctime != nullptr) {
        AssignThroughTemporaries(c, &stamp, asctime, FirstTemp::FromText);
    }
    c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
    String text{};
    const auto* const textMade = reinterpret_cast<lobby::Player*>(message())->GetName(&text);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
    String clock{};
    clock.FromSubstr(&stamp, 0, kStampChars, &allocator);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &clock);
    Put(stream, CStr(clock));
    std::uint32_t out = Put(stream, texts::kSpaceBracket.c_str());
    Put(out, CStr(*groupName));
    out = Put(out, texts::kBracketSpace.c_str());
    Put(out, CStr(*sender));
    out = Put(out, whispered ? texts::kWhispered.c_str() : texts::kColonSpace.c_str());
    Put(out, CStr(*textMade));
    EndLine(out);
    EraseAndFree(c, &clock);
    EraseAndFree(c, &text);
    EraseAndFree(c, &stamp);
}

// A name string = "None" (0x5cbd1e..0x5cbe54).
void StartName(Cleanups& c, String* name) {
    const std::uint8_t allocator = 0;
    name->Default(&allocator);
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), name);
    AssignThroughTemporaries(c, name, texts::kChatNone.c_str(), FirstTemp::FromText);
    c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
}

}  // namespace

// ---------------------------------------------------------------------------
// AddChatMessage
// ---------------------------------------------------------------------------

using AddChatMessageFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, s3re::game::lobby::ChatMessage* message);
void __fastcall LobbyClient_CLobbySession_AddChatMessage(LobbySession* self, void* edx,
                                                                  s3re::game::lobby::ChatMessage* message);

S3RE_HOOK(0x005cbd00, LobbyClient_CLobbySession_AddChatMessage, decltype(&LobbyClient_CLobbySession_AddChatMessage),
          Original_LobbyClient_CLobbySession_AddChatMessage, LobbyClient_CLobbySession_AddChatMessage);

// Purpose: keeps a chat line (sent, received or a status text) in the lobby
// session and writes it to the chat log file when the log is on (otherwise
// into the backlog of the last 100 lines).
void __fastcall LobbyClient_CLobbySession_AddChatMessage(LobbySession* self, void*, s3re::game::lobby::ChatMessage* message) {
    LobbySession* const session = self;
    Cleanups c;
    String groupName{};
    String sender{};
    Guarded(c, [&] {
        StartName(c, &groupName);
        StartName(c, &sender);
        VectorBase* const lines = ChatLinesOf(session);
        S3RE_CALL(kChatInsertAt, ChatMessageVector_InsertAt)(lines, nullptr, static_cast<std::int32_t>(lines->length),
                                                             message);
        const auto theMessage = [message] { return message; };
        const std::uint32_t index = FindMessageGroup(c, session, theMessage);
        if (static_cast<std::int32_t>(index) >= 0) {
            ResolveNames(c, session, index, theMessage, false, &groupName, &sender);
        }
        if (session->chatLogEnabled != 0) {
            const std::uint32_t stream = StreamOf(session);
            OpenIfClosed(stream);
            std::uint32_t now = 0;
            S3RE_CALL(kTime, msvc6::HostCrt_Time)(reinterpret_cast<std::int32_t*>(&now));
            const bool whispered =
                (message->GetUnk1c() & 1) != 0;
            WriteLine(c, stream, theMessage, &now, StampStart::Default, &groupName, &sender, whispered);
        } else {
            VectorBase* const backlog = BacklogOf(session);
            S3RE_CALL(kChatInsertAt, ChatMessageVector_InsertAt)(backlog, nullptr,
                                                                 static_cast<std::int32_t>(backlog->length), message);
            while (backlog->length > kBacklogLines) {
                if (backlog->length == 0) {
                    watcom::ErrorHook(backlog);  // removeAt(0) inlined: never with more than 100 lines
                } else {
                    S3RE_CALL(kChatRemoveAt, watcom::LobbyRecordVector_RemoveAt)(backlog, nullptr, S3RE_CALL(kChatIndexCheck, watcom::LobbyChatMessageVector_FixIndex)(backlog, nullptr, 0));
                }
            }
        }
        EraseAndFree(c, &sender);
        c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
        groupName.Erase(0, Npos());
        c.Pop();
        S3RE_CALL_AS(kStringTidy, msvc6::String_Tidy, TidyEaxFn)(&groupName, nullptr, 1);
    });
}

// ---------------------------------------------------------------------------
// ToggleChatLog
// ---------------------------------------------------------------------------

namespace {

// The original's frame (F = ESP after its prologue, entry - 0xbbc): the
// allocator bytes of its two chat lines.
constexpr std::size_t kToggleFrameBelow = 0xbbc;
constexpr std::size_t kOffLineAllocatorAt = 0x15;  // "Chat log deactivated"
constexpr std::size_t kOnLineAllocatorAt = 0x12;   // "Chat log activated"

// A chat line of `group` from the own player (0x5c905b..0x5c90ab).
void AddStatusLine(Cleanups& c, LobbySession* session, const lobby::Group* group, const String* text) {
    lobby::ChatMessage chat{};
    const std::uint32_t own = session->ownPlayer->GetId();
    lobby::ChatMessage* const made = chat.ConstructFull(
        group->GetId(), own, text, 0);
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), &chat);
    session->AddChatMessage(made);
    c.Pop();
    chat.Destroy();
}

lobby::ChatMessage* BacklogAt(LobbySession* session, std::uint32_t i) {
    lobby::ChatMessageVector* const backlog = &session->chatBacklog;
    const std::uint32_t at = S3RE_CALL(kChatIndexCheck, watcom::LobbyChatMessageVector_FixIndex)(backlog, nullptr, i);
    return &(*backlog)[at];
}

// 0x5c91ab..0x5c9c0e: the backlog to the stream, then emptied.
void FlushBacklog(Cleanups& c, LobbySession* session, String* groupName, String* sender) {
    const std::uint32_t stream = StreamOf(session);
    std::uint32_t now = 0;
    S3RE_CALL(kTime, msvc6::HostCrt_Time)(reinterpret_cast<std::int32_t*>(&now));
    EndLine(Put(stream, texts::kBacklogStart.c_str()));
    VectorBase* const backlog = BacklogOf(session);
    for (std::uint32_t i = 0; i < (backlog->length > kBacklogLines ? kBacklogLines : backlog->length); ++i) {
        const auto line = [session, i] { return BacklogAt(session, i); };
        const std::uint32_t index = FindMessageGroup(c, session, line);
        if (static_cast<std::int32_t>(index) >= 0) {
            ResolveNames(c, session, index, line, true, groupName, sender);
        }
        const bool whispered = (line()->GetUnk1c() & 1) != 0;
        WriteLine(c, stream, line, &now, StampStart::Tidy, groupName, sender, whispered);
    }
    S3RE_CALL(kChatBareResize, watcom::LobbyChatMessageVector_BareResize)(backlog, nullptr, 0);
    backlog->length = 0;
    EndLine(Put(stream, texts::kBacklogEnd.c_str()));
}

}  // namespace

// The stack argument.
struct ToggleChatLogArgs {
    const lobby::Group* group;
};

void __fastcall ToggleChatLogBody(LobbySession* self, std::uint8_t* frame, const ToggleChatLogArgs* args);

__declspec(naked) std::uint32_t __fastcall LobbyClient_CLobbySession_ToggleChatLog(LobbySession* /*self*/, void* /*edx*/,
                                                                                 const lobby::Group* /*group*/)
    S3RE_FRAME_THUNK(ToggleChatLogBody, 0xbbc, 4)

using ToggleChatLogFn = decltype(&LobbyClient_CLobbySession_ToggleChatLog);
S3RE_HOOK_NAKED(0x005c8e50, LobbyClient_CLobbySession_ToggleChatLog, ToggleChatLogFn,
                Original_LobbyClient_CLobbySession_ToggleChatLog, LobbyClient_CLobbySession_ToggleChatLog);

// Purpose: the lobby chat command "/CHATLOG": switches the chat log file on
// (writing the backlog of lines kept while it was off) or off, and says so
// in the chat.
void __fastcall ToggleChatLogBody(LobbySession* self, std::uint8_t* frame, const ToggleChatLogArgs* args) {
    static_assert(kToggleFrameBelow == 0xbbc);
    LobbySession* const session = self;
    const lobby::Group* const group = args->group;
    Cleanups c;
    String groupName{};
    String sender{};
    Guarded(c, [&] {
        StartName(c, &groupName);
        StartName(c, &sender);
        String line{};
        if (session->chatLogEnabled != 0) {
            line.Default(frame + kOffLineAllocatorAt);
            c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &line);
            AssignThroughTemporaries(c, &line, texts::kChatLogOff.c_str(), FirstTemp::FromText);
            c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
            AddStatusLine(c, session, group, &line);
            EraseAndFree(c, &line);
            session->chatLogEnabled = 0;
        } else {
            session->chatLogEnabled = 1;
            OpenIfClosed(StreamOf(session));
            if (BacklogOf(session)->length != 0) {
                FlushBacklog(c, session, &groupName, &sender);
            }
            line.allocator = frame[kOnLineAllocatorAt];
            line.Tidy(0);
            c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &line);
            AssignThroughTemporaries(c, &line, texts::kChatLogOn.c_str(), FirstTemp::TidyAssign);
            c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
            AddStatusLine(c, session, group, &line);
            EraseAndFree(c, &line);
        }
        EraseAndFree(c, &sender);
        // erase(0, npos) inlined: _Split, the rest moved down, _Grow, _Eos.
        c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
        const std::uint32_t npos = Npos();
        groupName.Split();
        const std::uint32_t erased = groupName.len < npos ? groupName.len : npos;
        if (erased != 0) {
            S3RE_CALL(kMemmove, msvc6::Crt_memmove)(groupName.ptr, groupName.ptr + erased, groupName.len - erased);
            const std::uint32_t left = groupName.len - erased;
            if (static_cast<std::uint8_t>(groupName.Grow(left, 0)) != 0) {
                groupName.Eos(left);
            }
        }
        c.Pop();
        S3RE_CALL_AS(kStringTidy, msvc6::String_Tidy, TidyEaxFn)(&groupName, nullptr, 1);
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene: up to 3 groups (names at
// +8) of up to 3 players (names at +0xc), both vectors with the kit's
// logging vtable (slot 3 finds three times in four, a random index below
// the length); the chat log on or off, its filebuf with or without a file;
// a backlog of 0..3 or 99..101 lines (ToggleChatLog: 0..4 random lines);
// the message random (group id, sender 0 one time in four, text, whispered
// bit). Stubs: the CGroupEntry (a random host string) and CGroup
// constructors and destructors, CPlayer_id and ~CPlayer, the vectors'
// insertAt / removeAt / bare_resize (lengths kept), the stream calls
// (texts recorded by contents), the clock (asctime null one time in six),
// the CChatMessage constructor (text by contents) and destructor,
// AddChatMessage (in ToggleChatLog's test). Real: the strings, GetName,
// the index checks, the ids, sprintf. Any stub may throw (one throw per
// run). Compared: EAX, the exception, the stub calls, the logs, heap and
// scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kGroupsAt = 0x400;
constexpr std::uint32_t kPlayersAt = 0x800;
constexpr std::uint32_t kBacklogAt = 0xc00;  // up to 4 lines
constexpr std::uint32_t kVbtableAt = 0x2c00;
constexpr std::uint32_t kFilebufAt = 0x2c40;
constexpr std::uint32_t kMessageAt = 0x2d00;
constexpr std::uint32_t kGroupArgAt = 0x2800;
constexpr std::uint32_t kOwnPlayerAt = 0x2a00;
constexpr std::uint32_t kTextsAt = 0x3000;  // string buffers, 0x20 bytes each

std::uint32_t g_nextText = 0;
std::uint32_t g_now = 0;
bool g_asctimeNull = false;
std::uint32_t g_calendar[9];
char g_asctime[32];

void PutName(std::uint8_t* image, std::uint32_t at, test::Rng& rng) {
    static const char* const kNames[] = {"ab", "Xy z", "", "player one"};
    auto* const s = reinterpret_cast<String*>(image + at);
    const char* const text = kNames[rng.Below(4)];
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    s->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (length == 0 && rng.Chance(1, 2)) {
        s->ptr = nullptr;
        s->len = 0;
        s->res = 0;
        return;
    }
    const std::uint32_t buffer = kTextsAt + g_nextText;
    g_nextText += 0x20;
    image[buffer] = static_cast<std::uint8_t>(rng.Below(2));
    std::memcpy(image + buffer + 1, text, length + 1);
    s->ptr = reinterpret_cast<char*>(test::scene::ScenePtr(buffer + 1));
    s->len = length;
    s->res = length + rng.Below(4);
}

void PutMessage(std::uint8_t* image, std::uint32_t at, test::Rng& rng) {
    auto* const message = reinterpret_cast<lobby::ChatMessage*>(image + at);
    message->unk04 = rng.Next32();
    message->unk08 = rng.Chance(1, 4) ? 0 : rng.Next32();
    PutName(image, at + 0x0c, rng);
    message->unk1c = rng.Next32();
}

void BuildScene(std::uint8_t* image, test::Rng& rng, bool toggle) {
    g_nextText = 0;
    auto* const session = reinterpret_cast<LobbySession*>(image);
    session->ownPlayer = reinterpret_cast<game::lobby::Player*>(test::scene::SceneAt(kOwnPlayerAt));
    auto* const groups = &session->groups;
    groups->vtable = test::scene::ThisVtableAddress();
    groups->data = test::scene::ScenePtr(kGroupsAt);
    groups->length = rng.Chance(1, 8) ? 0 : 1 + rng.Below(3);
    for (std::uint32_t g = 0; g < 3; ++g) {
        const std::uint32_t groupAt = kGroupsAt + g * kGroupBytes;
        PutName(image, groupAt + 0x08, rng);
        auto* const players = reinterpret_cast<VectorBase*>(image + groupAt + 0x9c);
        players->vtable = test::scene::ThisVtableAddress();
        players->data = test::scene::ScenePtr(kPlayersAt + g * 0x100);
        players->length = rng.Below(4);
        for (std::uint32_t p = 0; p < 3; ++p) {
            PutName(image, kPlayersAt + g * 0x100 + p * kPlayerBytes + 0x0c, rng);
        }
    }
    session->chatLogEnabled = rng.Chance(1, 2) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
    // The ofstream: its vbtable puts the ios at +8, whose bp (+4) is the filebuf.
    const std::uint32_t vbtableAddress = test::scene::SceneAt(kVbtableAt);
    std::memcpy(session->chatLog, &vbtableAddress, 4);
    const std::uint32_t vbtable[2] = {0, 8};
    std::memcpy(image + kVbtableAt, vbtable, sizeof(vbtable));
    const std::uint32_t filebuf = test::scene::SceneAt(kFilebufAt);
    std::memcpy(session->chatLog + 8 + 4, &filebuf, 4);
    const std::int32_t fd = rng.Chance(1, 2) ? -1 : static_cast<std::int32_t>(rng.Below(8));
    std::memcpy(image + kFilebufAt + kFileNoneAt, &fd, 4);
    auto* const lines = &session->chatMessages;
    lines->length = rng.Below(5);
    auto* const backlog = &session->chatBacklog;
    backlog->data = test::scene::ScenePtr(kBacklogAt);
    if (toggle) {
        backlog->length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(4);
        for (std::uint32_t i = 0; i < 4; ++i) {
            PutMessage(image, kBacklogAt + i * kChatBytes, rng);
        }
    } else {
        static const std::uint32_t kLengths[] = {0, 1, 3, 99, 100, 101};
        backlog->length = kLengths[rng.Below(6)];
        PutMessage(image, kMessageAt, rng);
    }
}

std::uint32_t __cdecl TimeStub(std::uint32_t* now) {
    test::scene::Log({0x71e00000u, test::scene::Norm(test::scene::Address(now))});
    MaybeThrow();
    *now = g_now;
    return g_now;
}
std::uint32_t __cdecl LocaltimeStub(const std::uint32_t* now) {
    test::scene::Log({0x71e10000u, *now});
    MaybeThrow();
    return test::scene::Address(g_calendar);
}
std::uint32_t __cdecl AsctimeStub(const std::uint32_t* calendar) {
    test::scene::Log({0x71e20000u, calendar == g_calendar ? 1u : 0u});
    MaybeThrow();
    if (g_asctimeNull) {
        return 0;
    }
    std::memcpy(g_asctime, "Thu Dec  5 21:00:00 2026\n", 26);
    g_asctime[11] = static_cast<char>('0' + g_now % 10);
    return test::scene::Address(g_asctime);
}

void LogText(const char* text) {
    test::scene::Log({0x7e470000u});
    for (const char* p = text; p != nullptr && *p != 0; ++p) {
        test::scene::Log({static_cast<std::uint8_t>(*p)});
    }
}

const String* StringAt(std::uint32_t address) { return static_cast<const String*>(Pointer(address)); }

void InstallStubs(test::CalleeStubs& stubs, bool toggle) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t entry = Address(w) + s;
        PutRandomString(static_cast<String*>(Pointer(entry + kEntryHostOffset)), 0x3f00);
        return entry;
    });
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<8, kGroupConstruct>(plain);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kPlayerWithId>(self);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<2, kChatInsertAt>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const vector = static_cast<VectorBase*>(Pointer(Address(w) + s));
        vector->length = vector->length + 1;
        return 1u;
    });
    stubs.Install<1, kChatRemoveAt>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const vector = static_cast<VectorBase*>(Pointer(Address(w) + s));
        vector->length = vector->length - 1;
        return 1u;
    });
    stubs.Install<1, kChatBareResize>(plain);
    stubs.Install<3, kStreamOpen>([](CGameData* w, std::uint32_t s, A a) {
        LogText(static_cast<const char*>(Pointer(a[0])));
        MaybeThrow();
        return Address(w) + s;
    });
    stubs.Install<1, kStreamPutText>([](CGameData* w, std::uint32_t s, A a) {
        LogText(static_cast<const char*>(Pointer(a[0])));
        MaybeThrow();
        return Address(w) + s + test::scene::Current().rng.Below(2) * 4;
    });
    stubs.Install<1, kStreamPut>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s + test::scene::Current().rng.Below(2) * 4;
    });
    stubs.Install<1, kApplyManipulator>(plain);
    stubs.Install<4, kChatConstruct>([](CGameData* w, std::uint32_t s, A a) {
        const String* const text = StringAt(a[2]);
        test::scene::Log({0x7e480000u, text->allocator, text->len});
        LogText(text->ptr);
        MaybeThrow();
        return Address(w) + s;
    });
    stubs.Install<0, kChatDestroy>(plain);
    if (toggle) {
        stubs.Install<1, kAddChatMessage>(plain);
    }
}

void ThisSlotResult() {
    test::scene::ThisSlot(0x0c, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t self, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        const auto* const list = static_cast<const VectorBase*>(Pointer(self));
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Below(list->length == 0 ? 1 : list->length);
        return rng.Chance(3, 4) ? (rng.Next32() | 1) : 0u;
    };
}

template <class Fn, class Invoke>
void Compare(test::Context& ctx, Fn original, Fn ours, int cases, bool toggle, const char* name, Invoke invoke) {
    ThisSlotResult();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        BuildScene(initial.data(), rng, toggle);
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(toggle ? 60 : 30) : 0;
        const std::uint32_t now = rng.Next32();
        const bool asctimeNull = rng.Chance(1, 6);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](Fn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            g_now = now;
            g_asctimeNull = asctimeNull;
            test::CalleeStubs stubs;
            InstallStubs(stubs, toggle);
            test::ScopedJump time(kTime, reinterpret_cast<const void*>(&TimeStub));
            test::ScopedJump localtime(kLocaltime, reinterpret_cast<const void*>(&LocaltimeStub));
            test::ScopedJump asctime(kAsctime, reinterpret_cast<const void*>(&AsctimeStub));
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return invoke(f);
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, name, i)) {
            return;
        }
    }
}

std::uint32_t InvokeAdd(AddChatMessageFn f) {
    return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr, reinterpret_cast<s3re::game::lobby::ChatMessage*>(test::scene::SceneAt(kMessageAt)));
}

std::uint32_t InvokeToggle(ToggleChatLogFn f) {
    return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
             reinterpret_cast<const lobby::Group*>(test::scene::ScenePtr(kGroupArgAt)));
}

// Wrong: the whispered bit ignored (the message's +0x1c cleared first).
std::uint32_t __fastcall WrongAddChatMessage(LobbySession* self, void* edx, s3re::game::lobby::ChatMessage* message) {
    static_cast<lobby::ChatMessage*>(Pointer(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(message))))
        ->unk1c &= ~1u;
    LobbyClient_CLobbySession_AddChatMessage(self, edx, message);
    return 0;
}

// Wrong: the backlog's first line skipped.
std::uint32_t __fastcall WrongToggleChatLog(LobbySession* self, void* edx, const lobby::Group* group) {
    auto* const backlog = BacklogOf(self);
    if (backlog->length > 1) {
        backlog->data = backlog->Bytes() + kChatBytes;
        backlog->length = backlog->length - 1;
    }
    return LobbyClient_CLobbySession_ToggleChatLog(self, edx, group);
}

}  // namespace

S3RE_TEST(LobbyAddChatMessage_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_AddChatMessage), test::AnyFunction(&LobbyClient_CLobbySession_AddChatMessage), 3000,
            false, "add chat message", &InvokeAdd);
}

S3RE_TEST(LobbyAddChatMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_AddChatMessage), test::AnyFunction(&WrongAddChatMessage), 300, false,
            "add chat message", &InvokeAdd);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LobbyToggleChatLog_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_ToggleChatLog,
            &LobbyClient_CLobbySession_ToggleChatLog, 3000, true,
            "toggle chat log", &InvokeToggle);
}

S3RE_TEST(LobbyToggleChatLog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_ToggleChatLog, &WrongToggleChatLog, 300, true,
            "toggle chat log", &InvokeToggle);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
