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
//   the local group (CGroup::GetVector9c 0x5db530, re-read per step) whose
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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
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

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Assign(lobby::Group* self, void*,
                                                   std::uint32_t other);   // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);  // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);    // game/net/lobby_group.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);             // game/framework/folded_getters.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(
    void* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_AddChatMessage(
    ::s3re::game::lobby::LobbySession* self, void*, std::uint32_t message);    // game/net/lobby_chat_log.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Destroy(void* self, void*);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*,
                                                     std::uint32_t result);  // game/net/lobby_player_records.cpp
void* __fastcall Lobby_CLMChatMessage2_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);           // game/net/lobby_messages.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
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
std::int32_t __fastcall String_CompareText(const ::s3re::msvc6::String* self, void*,
                                           const char* s);  // msvc6/string.cpp
std::uint32_t __fastcall String_FindText(const ::s3re::msvc6::String* self, void* edx, const char* s,
                                         std::uint32_t pos);  // msvc6/string_search.cpp
std::uint32_t __fastcall String_Find(const ::s3re::msvc6::String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // msvc6/string_search.cpp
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
constexpr std::uintptr_t kGroupPlayers = 0x005db530;      // LobbyClient::CGroup::GetVector9c
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kPlayerName = 0x005da3b0;        // LobbyClient::CPlayer::GetName (hidden result)
constexpr std::uintptr_t kPlayerAddress = 0x005da4e0;     // LobbyClient::CPlayer::GetAddress
S3RE_CODE_CONSTANT std::uintptr_t kToUpperCopy = S3RE_CODE(0x00444580, Lobby_ToUpperCopy);       // Lobby_ToUpperCopy (hidden result)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;       // std::string::compare(const char*)
constexpr std::uintptr_t kCompareString = 0x00441690;     // std::string::compare(const string&)
constexpr std::uintptr_t kFindTextN = 0x00409b40;         // std::string::find(const char*, pos, n)
constexpr std::uintptr_t kFindText = 0x005d0690;          // std::string::find(const char*, pos)
constexpr std::uintptr_t kCharAt = 0x004142d0;            // std::string::operator[] (non-const)
constexpr std::uintptr_t kSubstr = 0x00408cc0;            // std::string::substr(pos, n) (hidden result)
constexpr std::uintptr_t kConcatTextString = 0x00408e50;  // operator+(const char*, const string&) (fastcall)
constexpr std::uintptr_t kConcatStringText = 0x00401c70;  // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kConcatStrings = 0x004077f0;     // operator+(const string&, const string&) (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kGetId = S3RE_CODE(0x00618250, Folded_GetMember4);             // Folded_GetMember4
constexpr std::uintptr_t kWhisperConstruct = 0x005e2ad0;  // Lobby::CLMChatMessage2
S3RE_CODE_CONSTANT std::uintptr_t kCommandConstruct = S3RE_CODE(0x005e2c80, Lobby_CLMChatCommand_Construct);  // Lobby::CLMChatCommand
S3RE_CODE_CONSTANT std::uintptr_t kSendMessage = S3RE_CODE(0x00606ff0, Lobby_CLobbyProtocol_SendMessage);       // Lobby::CLobbyProtocol::SendMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
S3RE_CODE_CONSTANT std::uintptr_t kMessageDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession::AddChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kIgnorePlayer = S3RE_CODE(0x005c8630, LobbyClient_CLobbySession_IgnorePlayer);      // CLobbySession::IgnorePlayer
S3RE_CODE_CONSTANT std::uintptr_t kToggleChatLog = S3RE_CODE(0x005c8e50, LobbyClient_CLobbySession_ToggleChatLog);     // CLobbySession::ToggleChatLog

constexpr std::uint32_t kPlayerBytes = 0x54;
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
constexpr std::size_t kBelow = 0x31c;
constexpr std::size_t kMatchAt = 0x11;   // the match flag; also an allocator byte
constexpr std::size_t kFoundAt = 0x12;   // somebody found; also an allocator byte
constexpr std::size_t kByte13 = 0x13;    // allocator bytes
constexpr std::size_t kByte27 = 0x27;
constexpr std::size_t kByte6b = 0x6b;
constexpr std::size_t kSlot14 = 0x14;    // string slots
constexpr std::size_t kNameAt = 0x28;
constexpr std::size_t kSlot38 = 0x38;
constexpr std::size_t kMessageAt = 0x48;
constexpr std::size_t kSlot58 = 0x58;
constexpr std::size_t kIndexAt = 0x6c;
constexpr std::size_t kChatAt = 0x70;
constexpr std::size_t kSlot90 = 0x90;
constexpr std::size_t kLockAt = 0xa0;
constexpr std::size_t kSlotA4 = 0xa4;
constexpr std::size_t kSlotB4 = 0xb4;
constexpr std::size_t kLobbyMessageAt = 0xc4;
constexpr std::size_t kGroupAt = 0xd8;
constexpr std::size_t kEmptyGroupAt = 0x1f4;


// How one of the three inlined whispers is compiled.
struct Whisper {
    std::uint32_t cut;           // the prefix's length
    bool plain;                  // "/MSG ": substr, find(text, pos), plain destructors
    std::size_t messageAlloc;    // the message's allocator byte
    std::size_t partAlloc;       // the parts' (string(s, pos, n, alloc))
    std::size_t upperName;       // the slots of the comparison
    std::size_t playerName;
    std::size_t upperPlayer;
    std::size_t lineFirst;       // the slots of "Whispering to " + name + ": " + message
    std::size_t lineSecond;
    std::size_t lineThird;
    // The invalid-syntax lines: the string's allocator byte and its two
    // temporaries' (string(text, alloc), string(first, 0, npos, alloc)).
    std::size_t syntaxAlloc[3];
    std::size_t usageAlloc[3];
};

constexpr Whisper kWhisper{9,       false,   kByte13, kMatchAt, kSlot90, kSlotB4, kSlot14, kSlot38, kSlot58,
                           kSlotA4, {kMatchAt, kFoundAt, kByte27}, {kByte27, kMatchAt, kFoundAt}};
constexpr Whisper kW{kWLength, false,   kByte27, kByte13, kSlotA4, kSlot58, kSlot38, kSlot14, kSlotB4,
                     kSlot90,  {kByte13, kMatchAt, kFoundAt}, {kByte13, kMatchAt, kFoundAt}};
constexpr Whisper kMsg{kMsgLength, true, kByte27, 0, kSlotA4, kSlot58, kSlot38, kSlot14, kSlotB4, kSlot90, {}, {}};

class Command {
public:
    Command(Cleanups& c, std::uint8_t* frame, LobbySession* session, std::uint32_t group, const String* text)
        : c_(c), frame_(frame), session_(session), group_(group), text_(text) {}

    void Run();

private:
    String* At(std::size_t offset) const { return FrameAt<String>(frame_, offset); }
    std::uint32_t Alloc(std::size_t offset) const { return Address(frame_ + offset); }
    String* Name() const { return At(kNameAt); }
    String* Message() const { return At(kMessageAt); }
    VectorBase* Players() const {
        return static_cast<VectorBase*>(
            Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), frame_ + kGroupAt)));
    }
    std::uint32_t PlayerAt(std::uint32_t i) const {
        VectorBase* const players = Players();
        const std::uint32_t at =
            Call(S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex), players, i);
        return players->data + at * kPlayerBytes;
    }

    void EraseAndFree(String* s) {
        c_.Retarget(kStringTidyFree);
        Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos());
        c_.Pop();
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
    }
    void Destroy(String* s) {
        c_.Pop();
        Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s);
    }
    void Free(const Whisper& w, String* s) {
        if (w.plain) {
            Destroy(s);
        } else {
            EraseAndFree(s);
        }
    }

    void FindLocalGroup();
    bool StartsWith(std::uint32_t length, std::size_t alloc, std::size_t upperAt, const char* command);
    void IgnorePlayer(std::uint32_t cut, std::uint32_t ignore);
    void AddLine(std::uint32_t line);
    void Assign(const Whisper& w, String* target, std::uint32_t source, std::uint32_t pos, std::uint32_t n);
    std::uint32_t Find(const Whisper& w, const char* what);
    bool ParseWhisper(const Whisper& w);
    bool IsPlayer(const Whisper& w, std::uint32_t i, std::uint32_t upperName);
    void WhisperTo(const Whisper& w, std::uint32_t i);
    void NotFound(const Whisper& w);
    void AddText(const char* text, const std::size_t (&alloc)[3]);
    void InvalidSyntax(const Whisper& w);
    void RunWhisper(const Whisper& w);
    void SendCommand();

    Cleanups& c_;
    std::uint8_t* frame_;
    LobbySession* session_;
    std::uint32_t group_;
    const String* text_;
};

// The local group: the session's group, or an empty one.
void Command::FindLocalGroup() {
    std::uint8_t* const local = frame_ + kGroupAt;
    VectorBase* const groups = GroupsOf(session_);
    auto* const index = FrameAt<std::uint32_t>(frame_, kIndexAt);
    *index = 0;
    if (groups->length != 0) {
        const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(groups->vtable));
        if (reinterpret_cast<FindFn>(vtable[kFindSlot])(groups, nullptr, Pointer(group_), kFindGroupMode, index) !=
            0) {
            Call(S3RE_CALL(kGroupAssign, LobbyClient_CGroup_Assign), local, groups->data + *index * kGroupBytes);
            return;
        }
    }
    std::uint8_t* const empty = frame_ + kEmptyGroupAt;
    Call(S3RE_CALL(kGroupDefault, LobbyClient_CGroup_Construct), empty);
    c_.Push(kGroupDestroy, empty);
    Call(S3RE_CALL(kGroupAssign, LobbyClient_CGroup_Assign), local, Address(empty));
    c_.Pop();
    Call(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), empty);
}

// Whether the text's first `length` characters, upper-cased, are `command`.
bool Command::StartsWith(std::uint32_t length, std::size_t alloc, std::size_t upperAt, const char* command) {
    String* const head = At(kSlot14);
    String* const upper = At(upperAt);
    Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), head, Address(text_), 0, length, Alloc(alloc));
    c_.Push(kStringDestroy, head);
    const std::uint32_t made = Call(S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy), head, Address(upper));
    c_.Push(kStringDestroy, upper);
    const bool match = Call(S3RE_CALL(kCompareText, msvc6::String_CompareText), made, Address(command)) == 0;
    EraseAndFree(upper);
    EraseAndFree(head);
    return match;
}

void Command::IgnorePlayer(std::uint32_t cut, std::uint32_t ignore) {
    String* const rest = At(kSlot14);
    Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), rest, Address(text_), cut, Npos(), Alloc(kMatchAt));
    c_.Push(kStringDestroy, rest);
    Call(kIgnorePlayer, session_, Address(rest), group_, ignore);
    EraseAndFree(rest);
}

// A line for the group's chat (a CChatMessage handed to AddChatMessage).
void Command::AddLine(std::uint32_t line) {
    std::uint8_t* const chat = frame_ + kChatAt;
    const std::uint32_t own = Call(S3RE_CALL(kGetId, Folded_GetMember4), session_->ownPlayer);
    const std::uint32_t made = Call(S3RE_CALL(kChatConstruct, LobbyClient_CChatMessage_ConstructFull), chat,
                                    Call(S3RE_CALL(kGetId, Folded_GetMember4), group_), own, line, 0);
    c_.Push(kChatDestroy, chat);
    Call(S3RE_CALL(kAddChatMessage, LobbyClient_CLobbySession_AddChatMessage), session_, made);
    c_.Pop();
    Call(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), chat);
}

// target = string(source, pos, n) through a temporary.
void Command::Assign(const Whisper& w, String* target, std::uint32_t source, std::uint32_t pos, std::uint32_t n) {
    if (w.plain) {
        String* const part = At(kSlot38);
        const std::uint32_t made = Call(S3RE_CALL(kSubstr, msvc6::String_FromSubstrDefault), part, source, pos, n);
        c_.Push(kStringDestroy, part);
        Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), target, made, 0, Npos());
        Destroy(part);
        return;
    }
    String* const part = At(kSlot14);
    Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), part, source, pos, n, Alloc(w.partAlloc));
    c_.Push(kStringDestroy, part);
    Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), target, Address(part), 0, Npos());
    EraseAndFree(part);
}

std::uint32_t Command::Find(const Whisper& w, const char* what) {
    if (w.plain) {
        return Call(S3RE_CALL(kFindText, msvc6::String_FindText), Name(), Address(what), 0);
    }
    return Call(S3RE_CALL(kFindTextN, msvc6::String_Find), Name(), Address(what), 0,
                static_cast<std::uint32_t>(std::strlen(what)));
}

std::uint8_t CharAt(String* s, std::uint32_t pos) {
    return *static_cast<const std::uint8_t*>(Pointer(Call(S3RE_CALL(kCharAt, msvc6::String_At), s, pos)));
}

// The text after the prefix split into the name and the message; false:
// invalid syntax.
bool Command::ParseWhisper(const Whisper& w) {
    if (text_->len <= w.cut) {
        return false;
    }
    String* const name = Name();
    Assign(w, name, Address(text_), w.cut, Npos());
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
    Assign(w, Message(), Address(name), at + 1, Npos());
    Assign(w, name, Address(name), 0, at);
    while (CharAt(name, 0) == kSpaceChar) {
        Assign(w, name, Address(name), 1, Npos());
    }
    while (CharAt(name, name->len - 1) == kSpaceChar) {
        Assign(w, name, Address(name), 0, name->len - 1);
    }
    return true;
}

// Whether player i's name, upper-cased, is the upper-cased name (the
// match flag, F+0x11, set).
bool Command::IsPlayer(const Whisper& w, std::uint32_t i, std::uint32_t upperName) {
    String* const playerName = At(w.playerName);
    String* const upperPlayer = At(w.upperPlayer);
    const std::uint32_t named =
        Call(S3RE_CALL(kPlayerName, LobbyClient_CPlayer_GetName), PlayerAt(i), Address(playerName));
    c_.Push(kStringDestroy, playerName);
    const std::uint32_t upper =
        Call(S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy), named, Address(upperPlayer));
    c_.Push(kStringDestroy, upperPlayer);
    frame_[kMatchAt] = Call(S3RE_CALL(kCompareString, msvc6::String_CompareString), upper, upperName) == 0 ? 1 : 0;
    Free(w, upperPlayer);
    Free(w, playerName);
    return frame_[kMatchAt] != 0;
}

// The message sent to player i; the line "Whispering to name: message".
void Command::WhisperTo(const Whisper& w, std::uint32_t i) {
    std::uint8_t* const message = frame_ + kLobbyMessageAt;
    const std::uint32_t own = Call(S3RE_CALL(kGetId, Folded_GetMember4), session_->ownPlayer);
    const std::uint32_t made =
        Call(S3RE_CALL(kWhisperConstruct, Lobby_CLMChatMessage2_Construct), message,
             Call(S3RE_CALL(kGetId, Folded_GetMember4), frame_ + kGroupAt), own, Address(Message()), kWhisperFlag);
    c_.Push(kMessageUnwind, message);
    const std::uint32_t address = Call(S3RE_CALL(kPlayerAddress, LobbyClient_CPlayer_GetAddress), PlayerAt(i));
    Call(S3RE_CALL(kSendMessage, Lobby_CLobbyProtocol_SendMessage), session_->connection, address, made,
         kSendDirect);
    c_.Pop();
    Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), message);
    String* const first = At(w.lineFirst);
    String* const second = At(w.lineSecond);
    String* const third = At(w.lineThird);
    const std::uint32_t a = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kConcatTextString, msvc6::String_ConcatCharsLeft)(
            first, texts::kWhisperingTo.c_str(),
            reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(Address(Name()))))));
    c_.Push(kStringDestroy, first);
    const std::uint32_t b = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kConcatStringText, msvc6::String_ConcatChars)(
            second, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a)),
            texts::kColonSpace.c_str())));
    c_.Push(kStringDestroy, second);
    const std::uint32_t line = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kConcatStrings, msvc6::String_ConcatString)(
            third, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(b)), Message())));
    c_.Push(kStringDestroy, third);
    AddLine(line);
    Free(w, third);
    Free(w, second);
    Free(w, first);
    frame_[kFoundAt] = 1;
}

void Command::NotFound(const Whisper& w) {
    String* const first = At(kSlot58);
    String* const second = At(kSlot38);
    const std::uint32_t a = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kConcatTextString, msvc6::String_ConcatCharsLeft)(
            first, texts::kWhisperPlayer.c_str(),
            reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(Address(Name()))))));
    c_.Push(kStringDestroy, first);
    const std::uint32_t line = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(S3RE_CALL(kConcatStringText, msvc6::String_ConcatChars)(
            second, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a)),
            texts::kNotFound.c_str())));
    c_.Push(kStringDestroy, second);
    AddLine(line);
    Free(w, second);
    Free(w, first);
}

// A line from a text: string(alloc) assigned the text through two
// temporaries (F+0x58, F+0x38), added, erased and freed.
void Command::AddText(const char* text, const std::size_t (&alloc)[3]) {
    String* const line = At(kSlot14);
    String* const first = At(kSlot58);
    String* const second = At(kSlot38);
    Call(S3RE_CALL(kStringDefault, msvc6::String_Default), line, Alloc(alloc[0]));
    c_.Push(kStringTidyFree, line);
    Call(S3RE_CALL(kStringFromText, msvc6::String_FromText), first, Address(text), Alloc(alloc[1]));
    c_.Push(kStringTidyFree, first);
    Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), second, Address(first), 0, Npos(), Alloc(alloc[2]));
    c_.Push(kStringTidyFree, second);
    Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), line, Address(second), 0, Npos());
    c_.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), second, 1);
    c_.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), first, 1);
    c_.Retarget(kStringDestroy);
    AddLine(Address(line));
    EraseAndFree(line);
}

void Command::InvalidSyntax(const Whisper& w) {
    if (!w.plain) {
        AddText(texts::kWhisperInvalidSyntax.c_str(), w.syntaxAlloc);
        AddText(texts::kWhisperUsage.c_str(), w.usageAlloc);
        return;
    }
    String* const line = At(kSlot38);
    for (const char* text : {texts::kWhisperInvalidSyntax.c_str(), texts::kWhisperUsage.c_str()}) {
        Call(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), line, Address(text), Npos());
        c_.Push(kStringDestroy, line);
        AddLine(Address(line));
        Destroy(line);
    }
}

void Command::RunWhisper(const Whisper& w) {
    String* const message = Message();
    Call(kStringDefault, message, Alloc(w.messageAlloc));
    c_.Push(kStringDestroy, message);
    frame_[kFoundAt] = 0;
    if (!ParseWhisper(w)) {
        InvalidSyntax(w);
    } else {
        const char* const empty = g_stringNullBuffer.get();
        GameDebugLog(texts::kLogWhispering, Name()->ptr != nullptr ? Name()->ptr : empty,
                     message->ptr != nullptr ? message->ptr : empty);
        for (std::uint32_t i = 0; i < Players()->length; ++i) {
            String* const upperName = At(w.upperName);
            const std::uint32_t upper = Call(kToUpperCopy, Name(), Address(upperName));
            c_.Push(kStringDestroy, upperName);
            const bool match = IsPlayer(w, i, upper);
            Free(w, upperName);
            if (match) {
                WhisperTo(w, i);
            }
        }
        if (frame_[kFoundAt] == 0) {
            NotFound(w);
        }
    }
    Free(w, message);
}

void Command::SendCommand() {
    std::uint8_t* const message = frame_ + kLobbyMessageAt;
    const std::uint32_t made = Call(kCommandConstruct, message, Call(kGetId, group_), Address(text_), 0);
    c_.Push(kMessageUnwind, message);
    Call(kSendMessage, session_->connection, session_->connectionArg, made, kSendServer);
    c_.Pop();
    Call(kMessageDestroy, message);
}

void Command::Run() {
    FindLocalGroup();
    if (StartsWith(kIgnoreLength, kMatchAt, kMessageAt, texts::kIgnoreCommand.c_str())) {
        IgnorePlayer(kIgnoreLength, kIgnore);
    } else if (StartsWith(kUnignoreLength, kMatchAt, kMessageAt, texts::kUnignoreCommand.c_str())) {
        IgnorePlayer(kUnignoreLength, kUnignore);
    } else if (StartsWith(kChatLogLength, kMatchAt, kMessageAt, texts::kChatLogCommand.c_str())) {
        Call(kToggleChatLog, session_, group_);
    } else if (StartsWith(kWhisperLength, kMatchAt, kMessageAt, texts::kWhisperCommand.c_str())) {
        RunWhisper(kWhisper);
    } else if (StartsWith(kWLength, kByte27, kSlot38, texts::kWCommand.c_str())) {
        RunWhisper(kW);
    } else if (StartsWith(kMsgLength, kByte27, kSlot38, texts::kMsgCommand.c_str())) {
        RunWhisper(kMsg);
    } else {
        SendCommand();
    }
}

}  // namespace

using RunChatCommandFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, std::uint32_t group,
                                                    const String* text);
void LobbyClient_CLobbySession_RunChatCommand();
std::uint32_t __fastcall RunChatCommandBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args);

S3RE_FRAME_THUNK(LobbyClient_CLobbySession_RunChatCommand, RunChatCommandBody, 0x31c, 8)

S3RE_HOOK_NAKED(0x005c67a0, LobbyClient_CLobbySession_RunChatCommand, RunChatCommandFn,
                Original_LobbyClient_CLobbySession_RunChatCommand, LobbyClient_CLobbySession_RunChatCommand);

// Purpose: runs a "/" command typed into the lobby chat: ignoring or
// no longer ignoring a player, switching the chat log, whispering to a
// player of the group; any other command goes to the lobby server.
std::uint32_t __fastcall RunChatCommandBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const session = static_cast<LobbySession*>(Pointer(self));
    const std::uint32_t group = args[0];
    const auto* const text = static_cast<const String*>(Pointer(args[1]));
    std::uint8_t* const lock = frame + kLockAt;
    std::uint8_t* const local = frame + kGroupAt;
    String* const name = FrameAt<String>(frame, kNameAt);
    Cleanups c;
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        Call(kLockConstruct, lock, session->lock);
        c.Push(kLockDestroy, lock);
        Call(kGroupDefault, local);
        c.Push(kGroupDestroy, local);
        Call(kStringDefault, name, Address(frame + kByte6b));
        c.Push(kStringDestroy, name);
        Command command(c, frame, session, group, text);
        command.Run();
        c.Pop();
        Call(kStringDestroy, name);
        c.Pop();
        Call(kGroupDestroy, local);
        c.Pop();
        eax = Call(kLockDestroy, lock);
    });
    return eax;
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
        players->data = test::scene::SceneAt(kPlayersAt);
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
        groups->data = test::scene::SceneAt(kGroupsAt);
        session->ownPlayer = test::scene::SceneAt(kOwnPlayerAt);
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
                         test::scene::SceneAt(kGroupArgumentAt),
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
std::uint32_t __fastcall WrongRunChatCommand(LobbySession* self, void* edx, std::uint32_t group, const String* text) {
    String* const shortened = const_cast<String*>(text);
    if (shortened->len > 0) {
        shortened->len = shortened->len - 1;
        shortened->ptr[shortened->len] = 0;
    }
    return reinterpret_cast<RunChatCommandFn>(&LobbyClient_CLobbySession_RunChatCommand)(self, edx, group, text);
}

}  // namespace

S3RE_TEST(LobbyRunChatCommand_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_RunChatCommand,
            reinterpret_cast<RunChatCommandFn>(&LobbyClient_CLobbySession_RunChatCommand), 4000);
}

S3RE_TEST(LobbyRunChatCommand_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_RunChatCommand, &WrongRunChatCommand, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
