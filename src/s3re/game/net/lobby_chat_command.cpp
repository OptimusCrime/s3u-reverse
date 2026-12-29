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
// a temporary (erased and freed); "/MSG " uses substr (0x408cc0), find(const char*, pos) (0x5d0690),
// string(const char*, n) (0x401a10) and plain destructors.
// Unwinding (EH map 0x683a00, 140 states) with Cleanups.

#include "common/word_size.h"
#include "game/framework/thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
// The functions called here.
namespace s3re::game {
s3re::game::framework::CLMGeneric* Lobby_CLMChatCommand_Construct(s3re::game::framework::CLMGeneric* self, std::uint32_t a, const s3re::msvc6::String* text, std::uint32_t c);  // 0x5e2c80
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
s3re::game::framework::CLMGeneric* Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);           // game/net/lobby_messages.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self,
                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game::ui {
msvc6::String* Lobby_ToUpperCopy(const msvc6::String* self,
                                 msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
std::uint32_t String_FindText(const ::s3re::msvc6::String* self, const char* s,
                              std::uint32_t pos);  // msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_handlers;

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

// The locals.
struct RunChatCommandLocals {
    std::uint8_t match;  // the match flag
    std::uint8_t found;  // somebody found
    String string14;
    String name;
    String string38;
    String message;
    String string58;
    std::uint32_t index;
    msvc6::ObjectBytes<lobby::ChatMessage> chat;
    String string90;
    framework::CLock lock;
    String stringA4;
    String stringB4;
    msvc6::ObjectBytes<framework::CLMGeneric> lobbyMessage;
    msvc6::ObjectBytes<lobby::Group> group;
    msvc6::ObjectBytes<lobby::Group> emptyGroup;
};
// One of its strings.
using FrameString = String RunChatCommandLocals::*;

// How one of the three inlined whispers is compiled.
struct Whisper {
    std::uint32_t cut;           // the prefix's length
    bool plain;                  // "/MSG ": substr, find(text, pos), plain destructors
    FrameString upperName;       // the slots of the comparison
    FrameString playerName;
    FrameString upperPlayer;
    FrameString lineFirst;       // the slots of "Whispering to " + name + ": " + message
    FrameString lineSecond;
    FrameString lineThird;
};

constexpr Whisper kWhisper{9, false, &RunChatCommandLocals::string90, &RunChatCommandLocals::stringB4, &RunChatCommandLocals::string14, &RunChatCommandLocals::string38, &RunChatCommandLocals::string58, &RunChatCommandLocals::stringA4};
constexpr Whisper kW{kWLength, false, &RunChatCommandLocals::stringA4, &RunChatCommandLocals::string58, &RunChatCommandLocals::string38, &RunChatCommandLocals::string14, &RunChatCommandLocals::stringB4, &RunChatCommandLocals::string90};
constexpr Whisper kMsg{kMsgLength, true, &RunChatCommandLocals::stringA4, &RunChatCommandLocals::string58, &RunChatCommandLocals::string38, &RunChatCommandLocals::string14, &RunChatCommandLocals::stringB4, &RunChatCommandLocals::string90};

class Command {
public:
    Command(Cleanups& c, RunChatCommandLocals* locals, LobbySession* session, const lobby::Group* group, const String* text)
        : c_(c), frame_(locals), session_(session), group_(group), text_(text) {}

    void Run();

private:
    String* At(FrameString slot) const { return &(frame_->*slot); }
    String* Name() const { return At(&RunChatCommandLocals::name); }
    String* Message() const { return At(&RunChatCommandLocals::message); }
    // The local group (a copy of the session's).
    lobby::Group* LocalGroup() const { return frame_->group.get(); }
    lobby::PlayerVector* Players() const { return LocalGroup()->GetPlayers(); }
    lobby::Player* PlayerAt(std::uint32_t i) const {
        lobby::PlayerVector* const players = Players();
        const std::uint32_t at =
            watcom::LobbyPlayerVector_FixIndex(players, i);
        return &(*players)[at];
    }

    void EraseAndFree(String* s) {
        c_.Retarget(&msvc6::String::TidyFree);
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
    bool StartsWith(std::uint32_t length, FrameString upperAt, const char* command);
    void IgnorePlayer(std::uint32_t cut, std::uint32_t ignore);
    void AddLine(const msvc6::String* line);
    void Assign(const Whisper& w, String* target, const String* source, std::uint32_t pos, std::uint32_t n);
    std::uint32_t Find(const Whisper& w, const char* what);
    bool ParseWhisper(const Whisper& w);
    bool IsPlayer(const Whisper& w, std::uint32_t i, msvc6::String* upperName);
    void WhisperTo(const Whisper& w, std::uint32_t i);
    void NotFound(const Whisper& w);
    void AddText(const char* text);
    void InvalidSyntax(const Whisper& w);
    void RunWhisper(const Whisper& w);
    void SendCommand();

    Cleanups& c_;
    RunChatCommandLocals* frame_;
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
    c_.Push(&lobby::Group::Destroy, empty);
    local->Assign(empty);
    c_.Pop();
    empty->Destroy();
}

// Whether the text's first `length` characters, upper-cased, are `command`.
bool Command::StartsWith(std::uint32_t length, FrameString upperAt, const char* command) {
    String* const head = At(&RunChatCommandLocals::string14);
    String* const upper = At(upperAt);
    head->FromSubstr(text_, 0, length);
    c_.Push(&msvc6::String::Destroy, head);
    const msvc6::String* const made = game::ui::Lobby_ToUpperCopy(head, upper);
    c_.Push(&msvc6::String::Destroy, upper);
    const bool match = made->CompareText(command) == 0;
    EraseAndFree(upper);
    EraseAndFree(head);
    return match;
}

void Command::IgnorePlayer(std::uint32_t cut, std::uint32_t ignore) {
    String* const rest = At(&RunChatCommandLocals::string14);
    rest->FromSubstr(text_, cut, Npos());
    c_.Push(&msvc6::String::Destroy, rest);
    session_->IgnorePlayer(rest, group_, ignore);
    EraseAndFree(rest);
}

// A line for the group's chat (a CChatMessage handed to AddChatMessage).
void Command::AddLine(const msvc6::String* line) {
    lobby::ChatMessage* const chat = frame_->chat.get();
    const std::uint32_t own = session_->ownPlayer->GetId();
    lobby::ChatMessage* const made =
        chat->ConstructFull(group_->GetId(), own, line, 0);
    c_.Push(&lobby::ChatMessage::Destroy, chat);
    session_->AddChatMessage(made);
    c_.Pop();
    chat->Destroy();
}

// target = string(source, pos, n) through a temporary.
void Command::Assign(const Whisper& w, String* target, const String* source, std::uint32_t pos, std::uint32_t n) {
    if (w.plain) {
        String* const part = At(&RunChatCommandLocals::string38);
        const msvc6::String* const made =
            part->FromSubstrDefault(source, pos, n);
        c_.Push(&msvc6::String::Destroy, part);
        target->AssignSubstr(made, 0, Npos());
        Destroy(part);
        return;
    }
    String* const part = At(&RunChatCommandLocals::string14);
    part->FromSubstr(source, pos, n);
    c_.Push(&msvc6::String::Destroy, part);
    target->AssignSubstr(part, 0, Npos());
    EraseAndFree(part);
}

std::uint32_t Command::Find(const Whisper& w, const char* what) {
    if (w.plain) {
        return msvc6::String_FindText(Name(), what, 0);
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
    c_.Push(&msvc6::String::Destroy, playerName);
    const msvc6::String* const upper =
        game::ui::Lobby_ToUpperCopy(named, upperPlayer);
    c_.Push(&msvc6::String::Destroy, upperPlayer);
    frame_->match = static_cast<std::uint32_t>(
                        upper->Compare(upperName)) == 0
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
    framework::CLMGeneric* const made = Lobby_CLMChatMessage2_Construct(message,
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
    c_.Push(&msvc6::String::Destroy, first);
    const msvc6::String* const b = msvc6::Join(second, a, texts::kColonSpace.c_str());
    c_.Push(&msvc6::String::Destroy, second);
    const msvc6::String* const line = msvc6::Join(third, b, Message());
    c_.Push(&msvc6::String::Destroy, third);
    AddLine(line);
    Free(w, third);
    Free(w, second);
    Free(w, first);
    frame_->found = 1;
}

void Command::NotFound(const Whisper& w) {
    String* const first = At(&RunChatCommandLocals::string58);
    String* const second = At(&RunChatCommandLocals::string38);
    const msvc6::String* const a = msvc6::Join(first, texts::kWhisperPlayer.c_str(), Name());
    c_.Push(&msvc6::String::Destroy, first);
    const msvc6::String* const line = msvc6::Join(second, a, texts::kNotFound.c_str());
    c_.Push(&msvc6::String::Destroy, second);
    AddLine(line);
    Free(w, second);
    Free(w, first);
}

// A line from a text: string(alloc) assigned the text through two
// temporaries (F+0x58, F+0x38), added, erased and freed.
void Command::AddText(const char* text) {
    String* const line = At(&RunChatCommandLocals::string14);
    String* const first = At(&RunChatCommandLocals::string58);
    String* const second = At(&RunChatCommandLocals::string38);
    line->Default();
    c_.Push(&msvc6::String::TidyFree, line);
    first->FromText(text);
    c_.Push(&msvc6::String::TidyFree, first);
    second->FromSubstr(first, 0, Npos());
    c_.Push(&msvc6::String::TidyFree, second);
    line->AssignSubstr(second, 0, Npos());
    c_.Pop();
    second->Tidy(1);
    c_.Pop();
    first->Tidy(1);
    c_.Retarget(&msvc6::String::Destroy);
    AddLine(line);
    EraseAndFree(line);
}

void Command::InvalidSyntax(const Whisper& w) {
    if (!w.plain) {
        AddText(texts::kWhisperInvalidSyntax.c_str());
        AddText(texts::kWhisperUsage.c_str());
        return;
    }
    String* const line = At(&RunChatCommandLocals::string38);
    for (const char* text : {texts::kWhisperInvalidSyntax.c_str(), texts::kWhisperUsage.c_str()}) {
        line->FromChars(text, Npos());
        c_.Push(&msvc6::String::Destroy, line);
        AddLine(line);
        Destroy(line);
    }
}

void Command::RunWhisper(const Whisper& w) {
    String* const message = Message();
    message->Default();
    c_.Push(&msvc6::String::Destroy, message);
    frame_->found = 0;
    if (!ParseWhisper(w)) {
        InvalidSyntax(w);
    } else {
        const char* const empty = g_stringNullBuffer.get();
        GameDebugLog(texts::kLogWhispering, Name()->ptr != nullptr ? Name()->ptr : empty,
                     message->ptr != nullptr ? message->ptr : empty);
        for (std::uint32_t i = 0; i < Players()->length; ++i) {
            String* const upperName = At(w.upperName);
            msvc6::String* const upper = ui::Lobby_ToUpperCopy(Name(), upperName);
            c_.Push(&msvc6::String::Destroy, upperName);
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
    framework::CLMGeneric* const made = Lobby_CLMChatCommand_Construct(message,
                                                           group_->GetId(), text_, 0);
    c_.Push(MessageUnwind(), message);
    session_->connection->SendProtocolMessage(session_->server, made, kSendServer);
    c_.Pop();
    message->Destroy();
}

void Command::Run() {
    FindLocalGroup();
    if (StartsWith(kIgnoreLength, &RunChatCommandLocals::message, texts::kIgnoreCommand.c_str())) {
        IgnorePlayer(kIgnoreLength, kIgnore);
    } else if (StartsWith(kUnignoreLength, &RunChatCommandLocals::message, texts::kUnignoreCommand.c_str())) {
        IgnorePlayer(kUnignoreLength, kUnignore);
    } else if (StartsWith(kChatLogLength, &RunChatCommandLocals::message, texts::kChatLogCommand.c_str())) {
        session_->ToggleChatLog(group_);
    } else if (StartsWith(kWhisperLength, &RunChatCommandLocals::message, texts::kWhisperCommand.c_str())) {
        RunWhisper(kWhisper);
    } else if (StartsWith(kWLength, &RunChatCommandLocals::string38, texts::kWCommand.c_str())) {
        RunWhisper(kW);
    } else if (StartsWith(kMsgLength, &RunChatCommandLocals::string38, texts::kMsgCommand.c_str())) {
        RunWhisper(kMsg);
    } else {
        SendCommand();
    }
}

}  // namespace

S3RE_METHOD(0x005c67a0, lobby::LobbySession::RunChatCommand);

// Purpose: runs a "/" command typed into the lobby chat: ignoring or
// no longer ignoring a player, switching the chat log, whispering to a
// player of the group; any other command goes to the lobby server.
std::uint32_t lobby::LobbySession::RunChatCommand(const lobby::Group* group,
                                                  const String* text) {
    msvc6::ObjectBytes<RunChatCommandLocals> storage{};
    RunChatCommandLocals* const locals = storage.get();
    LobbySession* const session = this;
    framework::CLock* const lock = &locals->lock;
    lobby::Group* const local = locals->group.get();
    String* const name = &locals->name;
    Cleanups c;
    Guarded(c, [&] {
        lock->Lock(session->lock);
        c.Push(&framework::CLock::Unlock, lock);
        local->Construct();
        c.Push(&lobby::Group::Destroy, local);
        name->Default();
        c.Push(&msvc6::String::Destroy, name);
        Command command(c, locals, session, group, text);
        command.Run();
        c.Pop();
        name->Destroy();
        c.Pop();
        local->Destroy();
        c.Pop();
        lock->Unlock();
    });
    return 0;  // (left over in the original, no caller reads it)
}

}  // namespace s3re::game
