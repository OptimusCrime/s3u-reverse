// LobbyClient::priv::CLobbySession::RunChatCommand (0x005c67a0;
// Dirk\lobbyclient.cpp; r21-part2): (CGroup* group, const string& text) ret
// 8; called by SendChatMessage (0x5c62b0) for a chat line starting with "/".
//
// Under the session's lock (Win32::CLock 0x60da00 on +0x4c, a local), with
// a local CGroup (0x5da750) assigned (0x5db590) the session's group that
// the groups' slot 3 (group, 1, &index) finds (else an empty CGroup) and an
// empty string `name` (0x407880):
// - "/IGNORE " / "/UNIGNORE " (the first 8 / 10 characters upper-cased,
//   Lobby_ToUpperCopy 0x444580, compared 0x40a0e0): IgnorePlayer (0x5c8630)
//   (the rest of the text, group, 1 / 0);
// - "/CHATLOG": ToggleChatLog (0x5c8e50) (group);
// - "/WHISPER" (8 compared, 9 cut), "/W " (3) and "/MSG " (5): a whisper:
//   the rest (longer than the prefix, else "invalid syntax") split at the
//   first ":" (else the first " ") into the name and the message (nothing
//   after it: invalid syntax), the name stripped of spaces on both ends;
//   DebugLog "LOBBY: Whispering to [%s]: [%s]"; then for every player of
//   the local group (CGroup::GetPlayers 0x5db530, re-read per step) whose
//   upper-cased name (GetName 0x5da3b0) equals the upper-cased name: a
//   Lobby::CLMChatMessage2 (0x5e2ad0) (id of the local group, id of the own
//   player (+0x5c), &message, 1) sent to the player's address (GetAddress
//   0x5da4e0; SendMessage 0x606ff0 (address, message, 1)), and the line
//   "Whispering to " + name + ": " + message added (a CChatMessage 0x5dc210
//   (id of `group`, id of the own player, &line, 0) handed to
//   AddChatMessage 0x5cbd00); nobody found: "Whisper: Player " + name +
//   " not found!" added; invalid syntax: "Whisper: Invalid Syntax!" and
//   "Whisper: Use /whisper [Player]: [Message]" added;
// - anything else: a Lobby::CLMChatCommand (0x5e2c80) (id of `group`,
//   &text, 0) sent to the server (SendMessage (+0x58, message, 0)).
// EAX: ~CLock's.
// The three whispers are inlined copies that differ in their string code:
// "/WHISPER" and "/W " build every part as string(s, pos, n, alloc) through
// a temporary (erased and freed), with their own frame slots and allocator
// bytes; "/MSG " uses substr (0x408cc0), find(const char*, pos) (0x5d0690),
// string(const char*, n) (0x401a10) and plain destructors. The locals sit
// at the original's frame offsets (S3RE_FRAME_THUNK; F = ESP after its
// prologue): the allocator bytes come from the frame bytes +0x11 (also the
// match flag), +0x12 (also the "found" flag), +0x13, +0x27 and +0x6b.
// Unwinding (EH map 0x683a00, 140 states) mirrored with Cleanups.

#include "common/word_size.h"
#include "game/framework/thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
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
// The functions called here.
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatCommand_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const s3re::msvc6::String* text, std::uint32_t c);  // 0x5e2c80
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(s3re::game::lobby::Group* self, void*);  // game/net/lobby_group.cpp
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void*);  // game/net/lobby_chat_message.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);           // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendProtocolMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
void __fastcall Lobby_CLMGeneric_Destroy(s3re::game::framework::CLMGeneric* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IgnorePlayer(lobby::LobbySession* self, void* edx, const msvc6::String* name,
                                                                const lobby::Group* group,
                                                                std::uint32_t ignore);  // game/net/lobby_ignore_player.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_ToggleChatLog(lobby::LobbySession* self, void* edx,
                                                                 const lobby::Group* group);  // game/net/lobby_chat_log.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game::ui {
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*,
                                            msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
std::uint32_t __fastcall String_FindText(const ::s3re::msvc6::String* self, void* edx, const char* s,
                                         std::uint32_t pos);  // msvc6/string_search.cpp
std::int32_t __fastcall String_CompareString(const ::s3re::msvc6::String* self, void*,
                                             const ::s3re::msvc6::String* other);  // msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);      // LobbyClient::CGroup::CGroup
constexpr std::uintptr_t kGroupAssign = 0x005db590;       // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kPlayerName = 0x005da3b0;        // LobbyClient::CPlayer::GetName (hidden result)
S3RE_CODE_CONSTANT std::uintptr_t kToUpperCopy = S3RE_CODE(0x00444580, Lobby_ToUpperCopy);       // Lobby_ToUpperCopy (hidden result)
constexpr std::uintptr_t kCompareString = 0x00441690;     // std::string::compare(const string&)
constexpr std::uintptr_t kFindText = 0x005d0690;          // std::string::find(const char*, pos)
constexpr std::uintptr_t kWhisperConstruct = 0x005e2ad0;  // Lobby::CLMChatMessage2
S3RE_CODE_CONSTANT std::uintptr_t kCommandConstruct = S3RE_CODE(0x005e2c80, Lobby_CLMChatCommand_Construct);  // Lobby::CLMChatCommand
S3RE_CODE_CONSTANT std::uintptr_t kSendMessage = S3RE_CODE(0x00606ff0, Lobby_CLobbyProtocol_SendProtocolMessage);       // Lobby::CLobbyProtocol::SendProtocolMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
S3RE_CODE_CONSTANT std::uintptr_t kMessageDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession::AddChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kIgnorePlayer = S3RE_CODE(0x005c8630, LobbyClient_CLobbySession_IgnorePlayer);      // CLobbySession::IgnorePlayer
S3RE_CODE_CONSTANT std::uintptr_t kToggleChatLog = S3RE_CODE(0x005c8e50, LobbyClient_CLobbySession_ToggleChatLog);     // CLobbySession::ToggleChatLog

constexpr std::uint32_t kSendDirect = 1;   // SendMessage's last argument for the whisper
constexpr std::uint32_t kSendServer = 0;   // and for the command
constexpr std::uint32_t kWhisperFlag = 1;  // CLMChatMessage2's last argument
constexpr std::uint32_t kIgnore = 1;       // IgnorePlayer's last argument
constexpr std::uint32_t kUnignore = 0;
constexpr std::uint32_t kIgnoreLength = 8;     // "/IGNORE "
constexpr std::uint32_t kUnignoreLength = 10;  // "/UNIGNORE "
constexpr std::uint32_t kChatLogLength = 8;    // "/CHATLOG"
constexpr std::uint32_t kWhisperLength = 8;    // "/WHISPER" (compared; the text cut after 9)
constexpr std::uint32_t kWLength = 3;          // "/W "
constexpr std::uint32_t kMsgLength = 5;        // "/MSG "
constexpr char kSpaceChar = ' ';

// The original's frame (F = ESP after its prologue).
struct RunChatCommandFrame {
    std::uint8_t unk00[0x11];
    std::uint8_t match;                                   // +0x11 the match flag; also an allocator byte
    std::uint8_t found;                                   // +0x12 somebody found; also an allocator byte
    std::uint8_t byte13;                                  // +0x13 allocator bytes (+0x27, +0x6b too)
    String string14;                                      // +0x14
    std::uint8_t unk24[3];
    std::uint8_t byte27;                                  // +0x27
    String name;                                          // +0x28
    String string38;                                      // +0x38
    String message;                                       // +0x48
    String string58;                                      // +0x58
    std::uint8_t unk68[3];
    std::uint8_t byte6b;                                  // +0x6b
    std::uint32_t index;                                  // +0x6c
    msvc6::ObjectBytes<lobby::ChatMessage> chat;          // +0x70
    String string90;                                      // +0x90
    framework::CLock lock;                                // +0xa0
    String stringA4;                                      // +0xa4
    String stringB4;                                      // +0xb4
    msvc6::ObjectBytes<framework::CLMGeneric> lobbyMessage;  // +0xc4
    msvc6::ObjectBytes<lobby::Group> group;               // +0xd8
    msvc6::ObjectBytes<lobby::Group> emptyGroup;          // +0x1f4
};
static_assert(sizeof(void*) != 4 || (offsetof(RunChatCommandFrame, byte27) == 0x27 && offsetof(RunChatCommandFrame, byte6b) == 0x6b));
static_assert(sizeof(void*) != 4 || (offsetof(RunChatCommandFrame, chat) == 0x70 && offsetof(RunChatCommandFrame, stringB4) == 0xb4));
static_assert(sizeof(void*) != 4 || (offsetof(RunChatCommandFrame, group) == 0xd8 && offsetof(RunChatCommandFrame, emptyGroup) == 0x1f4));
// One of its strings, one of its allocator bytes.
using FrameString = String RunChatCommandFrame::*;
using FrameByte = std::uint8_t RunChatCommandFrame::*;

// How one of the three inlined whispers is compiled.
struct Whisper {
    std::uint32_t cut;           // the prefix's length
    bool plain;                  // "/MSG ": substr, find(text, pos), plain destructors
    FrameByte messageAlloc;    // the message's allocator byte
    FrameByte partAlloc;       // the parts' (string(s, pos, n, alloc))
    FrameString upperName;       // the slots of the comparison
    FrameString playerName;
    FrameString upperPlayer;
    FrameString lineFirst;       // the slots of "Whispering to " + name + ": " + message
    FrameString lineSecond;
    FrameString lineThird;
    // The invalid-syntax lines: the string's allocator byte and its two
    // temporaries' (string(text, alloc), string(first, 0, npos, alloc)).
    FrameByte syntaxAlloc[3];
    FrameByte usageAlloc[3];
};

constexpr Whisper kWhisper{9,       false,   &RunChatCommandFrame::byte13, &RunChatCommandFrame::match, &RunChatCommandFrame::string90, &RunChatCommandFrame::stringB4, &RunChatCommandFrame::string14, &RunChatCommandFrame::string38, &RunChatCommandFrame::string58,
                           &RunChatCommandFrame::stringA4, {&RunChatCommandFrame::match, &RunChatCommandFrame::found, &RunChatCommandFrame::byte27}, {&RunChatCommandFrame::byte27, &RunChatCommandFrame::match, &RunChatCommandFrame::found}};
constexpr Whisper kW{kWLength, false,   &RunChatCommandFrame::byte27, &RunChatCommandFrame::byte13, &RunChatCommandFrame::stringA4, &RunChatCommandFrame::string58, &RunChatCommandFrame::string38, &RunChatCommandFrame::string14, &RunChatCommandFrame::stringB4,
                     &RunChatCommandFrame::string90,  {&RunChatCommandFrame::byte13, &RunChatCommandFrame::match, &RunChatCommandFrame::found}, {&RunChatCommandFrame::byte13, &RunChatCommandFrame::match, &RunChatCommandFrame::found}};
constexpr Whisper kMsg{kMsgLength, true, &RunChatCommandFrame::byte27, nullptr, &RunChatCommandFrame::stringA4, &RunChatCommandFrame::string58, &RunChatCommandFrame::string38, &RunChatCommandFrame::string14, &RunChatCommandFrame::stringB4, &RunChatCommandFrame::string90, {}, {}};

class Command {
public:
    Command(Cleanups& c, RunChatCommandFrame* frame, LobbySession* session, const lobby::Group* group, const String* text)
        : c_(c), frame_(frame), session_(session), group_(group), text_(text) {}

    void Run();

private:
    String* At(FrameString slot) const { return &(frame_->*slot); }
    const std::uint8_t* Alloc(FrameByte byte) const { return &(frame_->*byte); }
    String* Name() const { return At(&RunChatCommandFrame::name); }
    String* Message() const { return At(&RunChatCommandFrame::message); }
    // The local group (a copy of the session's).
    lobby::Group* LocalGroup() const { return frame_->group.get(); }
    lobby::PlayerVector* Players() const { return LocalGroup()->GetPlayers(); }
    lobby::Player* PlayerAt(std::uint32_t i) const {
        lobby::PlayerVector* const players = Players();
        const std::uint32_t at =
            S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, i);
        return &(*players)[at];
    }

    void EraseAndFree(String* s) {
        c_.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
        s->Erase(0, Npos());
        c_.Pop();
        s->Tidy(1);
    }
    void Destroy(String* s) {
        c_.Pop();
        s->Destroy();
    }
    void Free(const Whisper& w, String* s) {
        if (w.plain) {
            Destroy(s);
        } else {
            EraseAndFree(s);
        }
    }

    void FindLocalGroup();
    bool StartsWith(std::uint32_t length, FrameByte alloc, FrameString upperAt, const char* command);
    void IgnorePlayer(std::uint32_t cut, std::uint32_t ignore);
    void AddLine(const msvc6::String* line);
    void Assign(const Whisper& w, String* target, const String* source, std::uint32_t pos, std::uint32_t n);
    std::uint32_t Find(const Whisper& w, const char* what);
    bool ParseWhisper(const Whisper& w);
    bool IsPlayer(const Whisper& w, std::uint32_t i, msvc6::String* upperName);
    void WhisperTo(const Whisper& w, std::uint32_t i);
    void NotFound(const Whisper& w);
    void AddText(const char* text, const FrameByte (&alloc)[3]);
    void InvalidSyntax(const Whisper& w);
    void RunWhisper(const Whisper& w);
    void SendCommand();

    Cleanups& c_;
    RunChatCommandFrame* frame_;
    LobbySession* session_;
    const lobby::Group* group_;
    const String* text_;
};

// The local group: the session's group, or an empty one.
void Command::FindLocalGroup() {
    lobby::Group* const local = LocalGroup();
    lobby::GroupVector* const groups = &session_->groups;
    auto* const index = &frame_->index;
    *index = 0;
    if (groups->length != 0) {
        if (groups->Find(group_, kFindGroupMode, index) != 0) {
            local->Assign(&(*groups)[*index]);
            return;
        }
    }
    lobby::Group* const empty = frame_->emptyGroup.get();
    empty->Construct();
    c_.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), empty);
    local->Assign(empty);
    c_.Pop();
    empty->Destroy();
}

// Whether the text's first `length` characters, upper-cased, are `command`.
bool Command::StartsWith(std::uint32_t length, FrameByte alloc, FrameString upperAt, const char* command) {
    String* const head = At(&RunChatCommandFrame::string14);
    String* const upper = At(upperAt);
    head->FromSubstr(text_, 0, length, Alloc(alloc));
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), head);
    const msvc6::String* const made = S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(head, nullptr, upper);
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upper);
    const bool match = made->CompareText(command) == 0;
    EraseAndFree(upper);
    EraseAndFree(head);
    return match;
}

void Command::IgnorePlayer(std::uint32_t cut, std::uint32_t ignore) {
    String* const rest = At(&RunChatCommandFrame::string14);
    rest->FromSubstr(text_, cut, Npos(), Alloc(&RunChatCommandFrame::match));
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), rest);
    S3RE_CALL(kIgnorePlayer, LobbyClient_CLobbySession_IgnorePlayer)(session_, nullptr, rest, group_, ignore);
    EraseAndFree(rest);
}

// A line for the group's chat (a CChatMessage handed to AddChatMessage).
void Command::AddLine(const msvc6::String* line) {
    lobby::ChatMessage* const chat = frame_->chat.get();
    const std::uint32_t own = session_->ownPlayer->GetId();
    lobby::ChatMessage* const made =
        chat->ConstructFull(group_->GetId(), own, line, 0);
    c_.Push(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), chat);
    session_->AddChatMessage(made);
    c_.Pop();
    chat->Destroy();
}

// target = string(source, pos, n) through a temporary.
void Command::Assign(const Whisper& w, String* target, const String* source, std::uint32_t pos, std::uint32_t n) {
    if (w.plain) {
        String* const part = At(&RunChatCommandFrame::string38);
        const msvc6::String* const made =
            part->FromSubstrDefault(source, pos, n);
        c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), part);
        target->AssignSubstr(made, 0, Npos());
        Destroy(part);
        return;
    }
    String* const part = At(&RunChatCommandFrame::string14);
    part->FromSubstr(source, pos, n, Alloc(w.partAlloc));
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), part);
    target->AssignSubstr(part, 0, Npos());
    EraseAndFree(part);
}

std::uint32_t Command::Find(const Whisper& w, const char* what) {
    if (w.plain) {
        return S3RE_CALL(kFindText, msvc6::String_FindText)(Name(), nullptr, what, 0);
    }
    return Name()->Find(what, 0, static_cast<std::uint32_t>(std::strlen(what)));
}

std::uint8_t CharAt(String* s, std::uint32_t pos) {
    return static_cast<std::uint8_t>(*s->At(pos));
}

// The text after the prefix split into the name and the message; false:
// invalid syntax.
bool Command::ParseWhisper(const Whisper& w) {
    if (text_->len <= w.cut) {
        return false;
    }
    String* const name = Name();
    Assign(w, name, text_, w.cut, Npos());
    std::uint32_t at = Find(w, texts::kColon.c_str());
    if (at == Npos()) {
        at = Find(w, texts::kSpace.c_str());
        if (at == Npos()) {
            return false;
        }
    }
    if (name->len <= at + 1) {
        return false;
    }
    Assign(w, Message(), name, at + 1, Npos());
    Assign(w, name, name, 0, at);
    while (CharAt(name, 0) == kSpaceChar) {
        Assign(w, name, name, 1, Npos());
    }
    while (CharAt(name, name->len - 1) == kSpaceChar) {
        Assign(w, name, name, 0, name->len - 1);
    }
    return true;
}

// Whether player i's name, upper-cased, is the upper-cased name (the
// match flag, F+0x11, set).
bool Command::IsPlayer(const Whisper& w, std::uint32_t i, msvc6::String* upperName) {
    String* const playerName = At(w.playerName);
    String* const upperPlayer = At(w.upperPlayer);
    const msvc6::String* const named =
        PlayerAt(i)->GetName(playerName);
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), playerName);
    const msvc6::String* const upper =
        S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(named, nullptr, upperPlayer);
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upperPlayer);
    frame_->match = static_cast<std::uint32_t>(
                        S3RE_CALL(kCompareString, msvc6::String_CompareString)(upper, nullptr, upperName)) == 0
                        ? 1
                        : 0;
    Free(w, upperPlayer);
    Free(w, playerName);
    return frame_->match != 0;
}

// The message sent to player i; the line "Whispering to name: message".
void Command::WhisperTo(const Whisper& w, std::uint32_t i) {
    framework::CLMGeneric* const message = frame_->lobbyMessage.get();
    const std::uint32_t own = session_->ownPlayer->GetId();
    framework::CLMGeneric* const made = S3RE_CALL(
        kWhisperConstruct, Lobby_CLMChatMessage2_Construct)(message, nullptr,
                                                            LocalGroup()->GetId(),
                                                            own, Message(), kWhisperFlag);
    c_.Push(MessageUnwind(), message);
    lobby::SocketAddress* const address = PlayerAt(i)->GetAddress();
    session_->connection->SendProtocolMessage(address, made, kSendDirect);
    c_.Pop();
    message->Destroy();
    String* const first = At(w.lineFirst);
    String* const second = At(w.lineSecond);
    String* const third = At(w.lineThird);
    const msvc6::String* const a = msvc6::Join(first, texts::kWhisperingTo.c_str(), Name());
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), first);
    const msvc6::String* const b = msvc6::Join(second, a, texts::kColonSpace.c_str());
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), second);
    const msvc6::String* const line = msvc6::Join(third, b, Message());
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), third);
    AddLine(line);
    Free(w, third);
    Free(w, second);
    Free(w, first);
    frame_->found = 1;
}

void Command::NotFound(const Whisper& w) {
    String* const first = At(&RunChatCommandFrame::string58);
    String* const second = At(&RunChatCommandFrame::string38);
    const msvc6::String* const a = msvc6::Join(first, texts::kWhisperPlayer.c_str(), Name());
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), first);
    const msvc6::String* const line = msvc6::Join(second, a, texts::kNotFound.c_str());
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), second);
    AddLine(line);
    Free(w, second);
    Free(w, first);
}

// A line from a text: string(alloc) assigned the text through two
// temporaries (F+0x58, F+0x38), added, erased and freed.
void Command::AddText(const char* text, const FrameByte (&alloc)[3]) {
    String* const line = At(&RunChatCommandFrame::string14);
    String* const first = At(&RunChatCommandFrame::string58);
    String* const second = At(&RunChatCommandFrame::string38);
    line->Default(Alloc(alloc[0]));
    c_.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), line);
    first->FromText(text, Alloc(alloc[1]));
    c_.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), first);
    second->FromSubstr(first, 0, Npos(), Alloc(alloc[2]));
    c_.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), second);
    line->AssignSubstr(second, 0, Npos());
    c_.Pop();
    second->Tidy(1);
    c_.Pop();
    first->Tidy(1);
    c_.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
    AddLine(line);
    EraseAndFree(line);
}

void Command::InvalidSyntax(const Whisper& w) {
    if (!w.plain) {
        AddText(texts::kWhisperInvalidSyntax.c_str(), w.syntaxAlloc);
        AddText(texts::kWhisperUsage.c_str(), w.usageAlloc);
        return;
    }
    String* const line = At(&RunChatCommandFrame::string38);
    for (const char* text : {texts::kWhisperInvalidSyntax.c_str(), texts::kWhisperUsage.c_str()}) {
        line->FromChars(text, Npos());
        c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), line);
        AddLine(line);
        Destroy(line);
    }
}

void Command::RunWhisper(const Whisper& w) {
    String* const message = Message();
    message->Default(Alloc(w.messageAlloc));
    c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), message);
    frame_->found = 0;
    if (!ParseWhisper(w)) {
        InvalidSyntax(w);
    } else {
        const char* const empty = g_stringNullBuffer.get();
        GameDebugLog(texts::kLogWhispering, Name()->ptr != nullptr ? Name()->ptr : empty,
                     message->ptr != nullptr ? message->ptr : empty);
        for (std::uint32_t i = 0; i < Players()->length; ++i) {
            String* const upperName = At(w.upperName);
            msvc6::String* const upper = S3RE_CALL(kToUpperCopy, ui::Lobby_ToUpperCopy)(Name(), nullptr, upperName);
            c_.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upperName);
            const bool match = IsPlayer(w, i, upper);
            Free(w, upperName);
            if (match) {
                WhisperTo(w, i);
            }
        }
        if (frame_->found == 0) {
            NotFound(w);
        }
    }
    Free(w, message);
}

void Command::SendCommand() {
    framework::CLMGeneric* const message = frame_->lobbyMessage.get();
    framework::CLMGeneric* const made = S3RE_CALL(
        kCommandConstruct, Lobby_CLMChatCommand_Construct)(message, nullptr,
                                                           group_->GetId(), text_, 0);
    c_.Push(MessageUnwind(), message);
    session_->connection->SendProtocolMessage(session_->server, made, kSendServer);
    c_.Pop();
    message->Destroy();
}

void Command::Run() {
    FindLocalGroup();
    if (StartsWith(kIgnoreLength, &RunChatCommandFrame::match, &RunChatCommandFrame::message, texts::kIgnoreCommand.c_str())) {
        IgnorePlayer(kIgnoreLength, kIgnore);
    } else if (StartsWith(kUnignoreLength, &RunChatCommandFrame::match, &RunChatCommandFrame::message, texts::kUnignoreCommand.c_str())) {
        IgnorePlayer(kUnignoreLength, kUnignore);
    } else if (StartsWith(kChatLogLength, &RunChatCommandFrame::match, &RunChatCommandFrame::message, texts::kChatLogCommand.c_str())) {
        S3RE_CALL(kToggleChatLog, LobbyClient_CLobbySession_ToggleChatLog)(session_, nullptr, group_);
    } else if (StartsWith(kWhisperLength, &RunChatCommandFrame::match, &RunChatCommandFrame::message, texts::kWhisperCommand.c_str())) {
        RunWhisper(kWhisper);
    } else if (StartsWith(kWLength, &RunChatCommandFrame::byte27, &RunChatCommandFrame::string38, texts::kWCommand.c_str())) {
        RunWhisper(kW);
    } else if (StartsWith(kMsgLength, &RunChatCommandFrame::byte27, &RunChatCommandFrame::string38, texts::kMsgCommand.c_str())) {
        RunWhisper(kMsg);
    } else {
        SendCommand();
    }
}

}  // namespace

// The stack arguments.
struct RunChatCommandArgs {
    const lobby::Group* group;
    const String* text;
};

void __fastcall RunChatCommandBody(LobbySession* self, RunChatCommandFrame* frame, const RunChatCommandArgs* args);

#if S3RE_64BIT()
std::uint32_t __fastcall LobbyClient_CLobbySession_RunChatCommand(LobbySession* self, void*, const lobby::Group* group,
                                                                  const String* text) {
    RunInFrame(&RunChatCommandBody, self, RunChatCommandArgs{group, text});
    return 0;  // (left over in the original, no caller reads it)
}
#else
__declspec(naked) std::uint32_t __fastcall LobbyClient_CLobbySession_RunChatCommand(LobbySession* /*self*/, void* /*edx*/,
                                                                                  const lobby::Group* /*group*/,
                                                                                  const String* /*text*/)
    S3RE_FRAME_THUNK(RunChatCommandBody, 0x31c, 8)
#endif  // S3RE_64BIT()

using RunChatCommandFn = decltype(&LobbyClient_CLobbySession_RunChatCommand);
S3RE_HOOK_NAKED(0x005c67a0, LobbyClient_CLobbySession_RunChatCommand, RunChatCommandFn,
                Original_LobbyClient_CLobbySession_RunChatCommand, LobbyClient_CLobbySession_RunChatCommand);

// Purpose: runs a "/" command typed into the lobby chat: ignoring or
// no longer ignoring a player, switching the chat log, whispering to a
// player of the group; any other command goes to the lobby server.
void __fastcall RunChatCommandBody(LobbySession* self, RunChatCommandFrame* frame, const RunChatCommandArgs* args) {
    LobbySession* const session = self;
    const lobby::Group* const group = args->group;
    const String* const text = args->text;
    framework::CLock* const lock = &frame->lock;
    lobby::Group* const local = frame->group.get();
    String* const name = &frame->name;
    Cleanups c;
    Guarded(c, [&] {
        lock->Lock(session->lock);
        c.Push(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lock);
        local->Construct();
        c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), local);
        name->Default(&frame->byte6b);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), name);
        Command command(c, frame, session, group, text);
        command.Run();
        c.Pop();
        name->Destroy();
        c.Pop();
        local->Destroy();
        c.Pop();
        lock->Unlock();
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene; its groups with the
// kit's logging vtable (slot 3 finds one time in two); the text a command
// ("/ignore ", "/UNIGNORE ", "/chatlog", "/whisper", "/W ", "/msg ", other
// "/" texts) followed by random characters of " :aAb", over a scene buffer.
// Stubs: the lock, the CGroup members (operator= fills the local group's
// id and up to 3 players), the index check (the index), GetName (a random
// short name of "aAb " on the game heap), the messages' members,
// SendMessage, AddChatMessage / IgnorePlayer (log their strings by
// contents and allocator byte), ToggleChatLog. Real: the string members,
// GetVector9c, GetAddress, the ids. Any stub may throw (one throw per run).
// Compared: EAX, the exception, the stub calls, the logs, DebugLog calls,
// heap and scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kTextAt = 0x2f00;
constexpr std::uint32_t kTextBufferAt = 0x3400;
constexpr std::uint32_t kGroupsAt = 0x400;
constexpr std::uint32_t kPlayersAt = 0x1800;
constexpr std::uint32_t kOwnPlayerAt = 0x2a00;
constexpr std::uint32_t kGroupArgumentAt = 0x2800;

void LogString(std::uint32_t tag, const String* s) {
    test::scene::Log({tag, s->allocator, s->len});
    for (std::uint32_t k = 0; s->ptr != nullptr && k < s->len; ++k) {
        test::scene::Log({static_cast<std::uint8_t>(s->ptr[k])});
    }
}

void PutCommandText(std::uint8_t* image, test::Rng& rng) {
    static const char* const kStarts[] = {"/ignore ", "/IGNORE ab", "/unignore ", "/chatlog", "/CHATLOG x",
                                          "/whisper ", "/Whisper", "/WHISPER:", "/w ", "/W", "/msg ", "/MSG",
                                          "/x", "/", "/who"};
    std::uint8_t* const buffer = image + kTextBufferAt;
    buffer[0] = static_cast<std::uint8_t>(rng.Below(3));
    const char* const start = kStarts[rng.Below(sizeof(kStarts) / sizeof(kStarts[0]))];
    std::uint32_t length = static_cast<std::uint32_t>(std::strlen(start));
    std::memcpy(buffer + 1, start, length);
    const std::uint32_t extra = rng.Below(12);
    static const char kAlphabet[] = "  ::aAb";
    for (std::uint32_t i = 0; i < extra; ++i) {
        buffer[1 + length++] = static_cast<std::uint8_t>(kAlphabet[rng.Below(7)]);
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
    stubs.Install<0, kGroupDefault>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kGroupAssign>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        const std::uint32_t local = Address(w) + s;
        *static_cast<std::uint32_t*>(Pointer(local + 4)) = rng.Next32();  // the id
        auto* const players = static_cast<VectorBase*>(Pointer(local + 0x9c));
        players->data = test::scene::ScenePtr(kPlayersAt);
        players->length = rng.Below(4);
        return local;
    });
    stubs.Install<1, kPlayersIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    });
    stubs.Install<1, kPlayerName>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const name = static_cast<String*>(Pointer(a[0]));
        static const char* const kNames[] = {"a", "A", "b", "ab", "AB", "a a", "aA"};
        const char* const text = kNames[rng.Below(7)];
        const auto length = static_cast<std::uint32_t>(std::strlen(text));
        auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(length + 2));
        block[0] = 0;
        std::memcpy(block + 1, text, length + 1);
        name->allocator = static_cast<std::uint8_t>(rng.Next32());
        name->ptr = reinterpret_cast<char*>(block + 1);
        name->len = length;
        name->res = length;
        return a[0];
    });
    stubs.Install<4, kWhisperConstruct>(self);
    stubs.Install<3, kCommandConstruct>(self);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<4, kChatConstruct>([](CGameData* w, std::uint32_t s, A a) {
        LogString(0xc4a70000u, static_cast<const String*>(Pointer(a[2])));
        MaybeThrow();
        return Address(w) + s;
    });
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kAddChatMessage>(plain);
    stubs.Install<3, kIgnorePlayer>([](CGameData*, std::uint32_t, A a) {
        LogString(0x16900000u, static_cast<const String*>(Pointer(a[0])));
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    });
    stubs.Install<1, kToggleChatLog>(plain);
}

void Compare(test::Context& ctx, RunChatCommandFn original, RunChatCommandFn ours, int cases) {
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
        groups->data = test::scene::ScenePtr(kGroupsAt);
        session->ownPlayer = reinterpret_cast<lobby::Player*>(test::scene::SceneAt(kOwnPlayerAt));
        PutCommandText(initial.data(), rng);
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](RunChatCommandFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                         reinterpret_cast<const lobby::Group*>(test::scene::ScenePtr(kGroupArgumentAt)),
                         reinterpret_cast<const String*>(test::scene::ScenePtr(kTextAt)));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "run chat command", i)) {
            return;
        }
    }
}

// Wrong: a text one character shorter.
std::uint32_t __fastcall WrongRunChatCommand(LobbySession* self, void* edx, const lobby::Group* group, const String* text) {
    String* const shortened = const_cast<String*>(text);
    if (shortened->len > 0) {
        shortened->len = shortened->len - 1;
        shortened->ptr[shortened->len] = 0;
    }
    return LobbyClient_CLobbySession_RunChatCommand(self, edx, group, text);
}

}  // namespace

S3RE_TEST(LobbyRunChatCommand_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_RunChatCommand,
            &LobbyClient_CLobbySession_RunChatCommand, 4000);
}

S3RE_TEST(LobbyRunChatCommand_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_RunChatCommand, &WrongRunChatCommand, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
