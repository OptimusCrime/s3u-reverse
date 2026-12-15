// LobbyClient::priv::CLobbySession's private chat members (Dirk\
// lobbyclient.cpp; layout lobby::LobbySession in lobby_client_layout.h).
// thiscall; names are ours.
//
// ClosePrivateChat (0x005ca100) (key) ret 4: a local CPrivateChat
// (constructor 0x5dc4e0); the session's critical section entered (Win32::
// CCriticalSection::Enter 0x60d670 on +0x4c, not a CLock: a throw leaves
// it entered); the chat looked up in the private chats (+0x138; inlined
// WCValSortedVector::find as 0x5dfbe0: the vtable's slot 3 (key, 1,
// &index) on a non-empty vector -> the local assigned the element
// (operator= 0x5dc7a0); else a second local default chat assigned and
// destroyed (0x5dc6f0)); the protocol's 0x608ea0 on the connection (+0x54)
// with the dword at the chat's 0x5dc770 (its id); the section left
// (0x60d680); the local destroyed. EAX: the destructor's. Unwinding: the
// locals' destructors.
//
// SendPrivateChatMessage (0x005c9f60) (key, text) ret 8 (lobbyclient-r17):
// the local chat (0x5dc4e0); unless IsConnectionLost (0x5cb7d0, AL): the
// section entered; in a try block: the chat found as in ClosePrivateChat; a
// Lobby::CLMChatMessage2 (0x5e2ad0: (0, id of the own player +0x5c via
// 0x618250, text, 0)) sent on the connection (0x606ff0 (the chat's id
// 0x5dc770, message, 0)) and destroyed (0x602190); a LobbyClient::
// CChatMessage (0x5dc210: (id of the chat's partner 0x5dc760, id of the
// own player, text, 1)) handed to CLobbySession::AddChatMessage and destroyed
// (0x5dc350); catch(...) leaves the section and rethrows; the section left.
// The local chat destroyed; EAX: its destructor's. Unwinding (EH map
// 0x684190): the temporaries (the CLMChatMessage2 through the thunk
// 0x434680), then the section, then the local chat.
//
// AnswerPrivateChat (0x005ca210) (key, accept: a bool byte) ret 8
// (lobbyclient-r17): the section entered (no try: a throw leaves it
// entered); the chat's index found by the vector's slot 3 (key, 1, &index)
// when it is not empty (else, or not found, -1). A Lobby::CLMResult
// (0x5e1dd0: (100 accepted / 101 declined, id of the own player +0x5c))
// sent on the connection (0x606ff0 (id 0x5dc770 of the chat, message, 0))
// and destroyed (0x602190; unwinding through the thunk 0x434680). Accepted:
// the chat for the id is the checked index (base_index_check 0x44db00),
// and afterwards SetFlag174 (0x5dc800) is called on the chat at the
// inlined operator[]'s index; declined: the chat for the id is the inlined
// operator[]'s. The inlined operator[] (WCValOrderedVector): an index in
// 0..length-1 stays; otherwise with elements the index is clamped (below 0:
// 0, else length-1) after the error hook 0x59f200; with none: the error
// hook twice, then (when the capacity is 0) bare_resize(1) 0x44d9e0 (if it
// fails: index 0, nothing else; if the length is then above 1: length 1),
// the vector's slot 1 (0) and length = 1, index 0. EAX: Leave's.
//
// LeaveGroup (0x005ca5e0) (group) ret 4 (lobbyclient-r17): IsConnectionLost
// (EAX: its own) or: the section entered; in a try block (catch(...) leaves
// the section and rethrows): a Lobby::CLMRemovePlayerFromGroup (0x5e7af0:
// (id of the group, id of the own player)) sent (0x606ff0 (+0x58,
// message, 0)) and destroyed (0x602190; unwinding through 0x434680); then
// every private chat (i < length, re-read) whose 0x5bac80 value matches
// the group (Lobby::EqualField4 0x606ac0 (group), AL) is removed (removeAt
// inlined: none: the error hook only; else the index clamped as by
// operator[], the later chats moved down one by CPrivateChat::operator=
// 0x5dc7a0, the virtual destructor (slot 0, 0) of the last one, length
// and filled - 1), otherwise i + 1. The section left; EAX: Leave's.

#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
void __cdecl JmpThunk_434680();                                             // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CPrivateChat_Construct(void* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Assign(void* self, void*,
                                                         std::uint32_t other);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);   // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Enter(void* self, void*);       // game/framework/win32_locks.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetUnk178Address(void* self,
                                                                   void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ea0(void* self, void*,
                                                            std::uint32_t index);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(void* self, void*);  // game/framework/win32_locks.cpp
void* __fastcall Lobby_CLMChatMessage2_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);  // game/net/lobby_messages.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);      // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(void* self,
                                                             void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(
    void* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_AddChatMessage(
    ::s3re::game::lobby::LobbySession* self, void*, std::uint32_t message);    // game/net/lobby_chat_log.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Destroy(void* self, void*);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(void* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
void NoOp();                                                                 // game/ai/ai_constant_slots.cpp
void* __fastcall Lobby_CLMResult_Construct(void* self, void*, std::uint32_t a,
                                           std::uint32_t b);             // game/net/lobby_messages.cpp
void __fastcall LobbyClient_CPrivateChat_SetFlag174(void* self, void*);  // game/net/lobby_client_records.cpp
void* __fastcall Lobby_CLMRemovePlayerFromGroup_Construct(void* self, void*, std::uint32_t a,
                                                          std::uint32_t b);  // game/net/lobby_messages.cpp
::s3re::game::framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(
    void* self, void*);  // game/framework/directx_netsession.cpp
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void*,
                                           const void* other);  // game/framework/misc_helpers.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

using Session1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

using Session2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t __fastcall LobbyClient_CLobbySession_ClosePrivateChat(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall LobbyClient_CLobbySession_SendPrivateChatMessage(void* self, void* edx, std::uint32_t key,
                                                                         std::uint32_t text);
std::uint32_t __fastcall LobbyClient_CLobbySession_AnswerPrivateChat(void* self, void* edx, std::uint32_t key,
                                                                    std::uint32_t accept);
std::uint32_t __fastcall LobbyClient_CLobbySession_LeaveGroup(void* self, void* edx, std::uint32_t group);

namespace {

constexpr std::uintptr_t kChatConstruct = 0x005dc4e0;  // LobbyClient::CPrivateChat::CPrivateChat()
constexpr std::uintptr_t kChatAssign = 0x005dc7a0;     // LobbyClient::CPrivateChat::operator=
constexpr std::uintptr_t kChatDestroy = 0x005dc6f0;    // LobbyClient::CPrivateChat::~CPrivateChat
constexpr std::uintptr_t kChatIdAddress = 0x005dc770;  // CPrivateChat::GetUnk178Address (its id)
constexpr std::uintptr_t kProtocolClose = 0x00608ea0;  // Lobby::CLobbyProtocol::Update_608ea0 (id)
constexpr std::uintptr_t kSectionEnter = 0x0060d670;   // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;   // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kChatPartner = 0x005dc760;       // CPrivateChat::GetPartner
constexpr std::uintptr_t kChatMessage2Construct = 0x005e2ad0;  // Lobby::CLMChatMessage2 (4 arguments)
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (to, message, 0)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kGenericDestroyThunk = 0x00434680;  // jmp 0x602190 (the EH map's unwind action)
constexpr std::uintptr_t kChatMessageConstruct = 0x005dc210;  // LobbyClient::CChatMessage (4 arguments)
constexpr std::uintptr_t kChatMessageDestroy = 0x005dc350;    // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession::AddChatMessage (the message)
constexpr std::uintptr_t kResultConstruct = 0x005e1dd0;  // Lobby::CLMResult (code, player id)
constexpr std::uintptr_t kChatsIndexCheck = 0x0044db00;  // the private chats' base_index_check
constexpr std::uintptr_t kChatsBareResize = 0x0044d9e0;  // the private chats' bare_resize
constexpr std::uintptr_t kErrorHook = 0x0059f200;        // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kChatSetFlag = 0x005dc800;      // CPrivateChat::SetFlag174
constexpr std::uintptr_t kRemovePlayerConstruct = 0x005e7af0;  // Lobby::CLMRemovePlayerFromGroup (group, player)
constexpr std::uintptr_t kChatGroupField = 0x005bac80;  // the chat's +4 (a folded getter, GetServiceProvider)
constexpr std::uintptr_t kEqualField4 = 0x00606ac0;     // Lobby::EqualField4 (other, AL)
constexpr std::uint32_t kResultAccepted = 100;
constexpr std::uint32_t kResultDeclined = 101;
constexpr int kSlotLengthChanged = 1;  // the vector's slot 1 (0)
constexpr std::uint32_t kChatBytes = 0x17c;
constexpr std::uint32_t kGenericBytes = 0x14;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kChatMessage2First = 0;
constexpr std::uint32_t kChatMessage2Last = 0;
constexpr std::uint32_t kSendLast = 0;
constexpr std::uint32_t kPrivateMessage = 1;  // CChatMessage's last argument
constexpr int kSlotFindWithIndex = 3;  // the vector's base_find_with_index(key, mode, int* index)
constexpr std::uint32_t kFindModeIndex = 1;

using This0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using This3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using This4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                           std::uint32_t d);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call0(std::uintptr_t fn, void* self) { return reinterpret_cast<This0Fn>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<This1Fn>(fn)(self, nullptr, a);
}
std::uint32_t Call2(std::uintptr_t fn, void* self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>(fn)(self, nullptr, a, b);
}
std::uint32_t Call3(std::uintptr_t fn, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<This3Fn>(fn)(self, nullptr, a, b, c);
}

// A Watcom vector's fields (watcom/vector_base.h).
struct ChatVector {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t data;
    std::uint32_t capacity;
    std::int32_t filled;
    std::uint32_t length;
    std::uint32_t grow;
};
static_assert(sizeof(ChatVector) == sizeof(LobbySession::privateChats));

void AssignDefaultChat(void* chat) {
    std::uint8_t local[kChatBytes];
    S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_Construct)(local, nullptr);
    __try {
        S3RE_CALL(kChatAssign, LobbyClient_CPrivateChat_Assign)(chat, nullptr, Word(local));
    } __finally {
        S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(local, nullptr);
    }
}

// The inlined find: the chat with the key, or a default one.
void FindChat(ChatVector* chats, std::uint32_t key, void* chat) {
    std::int32_t index = 0;
    if (chats->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t mode,
                                                  std::int32_t* index);
        const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(chats->vtable));
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(chats, nullptr, key, kFindModeIndex, &index) != 0) {
            S3RE_CALL(kChatAssign, LobbyClient_CPrivateChat_Assign)(
                chat, nullptr, chats->data + static_cast<std::uint32_t>(index) * kChatBytes);
            return;
        }
    }
    AssignDefaultChat(chat);
}

void CloseUnderSection(LobbySession* session, std::uint32_t key, void* chat) {
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
    const auto* const id = static_cast<const std::uint32_t*>(
        AsPointer(S3RE_CALL(kChatIdAddress, LobbyClient_CPrivateChat_GetUnk178Address)(chat, nullptr)));
    S3RE_CALL(kProtocolClose, Lobby_CLobbyProtocol_Update_608ea0)(AsPointer(session->connection), nullptr, *id);
    S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

}  // namespace

S3RE_HOOK(0x005ca100, LobbyClient_CLobbySession_ClosePrivateChat, Session1Fn,
          Original_LobbyClient_CLobbySession_ClosePrivateChat, LobbyClient_CLobbySession_ClosePrivateChat);

// Purpose: closes a private chat with another lobby player (tells the
// server through the protocol).
std::uint32_t __fastcall LobbyClient_CLobbySession_ClosePrivateChat(void* self, void* /*edx*/, std::uint32_t key) {
    std::uint8_t chat[kChatBytes];
    S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_Construct)(chat, nullptr);
    __try {
        CloseUnderSection(static_cast<LobbySession*>(self), key, chat);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(chat, nullptr);
        }
    }
    return S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(chat, nullptr);
}

namespace {

// The lobby message to the server, sent to the chat's id.
void SendToServer(LobbySession* session, void* chat, std::uint32_t text) {
    std::uint8_t message[kGenericBytes];
    const std::uint32_t built = Word(S3RE_CALL(kChatMessage2Construct, Lobby_CLMChatMessage2_Construct)(
        message, nullptr, kChatMessage2First,
        S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(session->ownPlayer), nullptr),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text)), kChatMessage2Last));
    __try {
        const auto* const id = static_cast<const std::uint32_t*>(
            AsPointer(S3RE_CALL(kChatIdAddress, LobbyClient_CPrivateChat_GetUnk178Address)(chat, nullptr)));
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(AsPointer(session->connection), nullptr, *id,
                                                                     AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, This0Fn)(message, nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

// The session's own copy of the message (from the own player to the partner).
void AddOwnCopy(LobbySession* session, void* chat, std::uint32_t text) {
    const std::uint32_t own = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(session->ownPlayer), nullptr);
    const std::uint32_t partner = S3RE_CALL(kGetId, Folded_GetMember4)(
        AsPointer(S3RE_CALL(kChatPartner, LobbyClient_CPrivateChat_GetPartner)(chat, nullptr)), nullptr);
    std::uint8_t message[kChatMessageBytes];
    const std::uint32_t built = S3RE_CALL(kChatMessageConstruct, LobbyClient_CChatMessage_ConstructFull)(
        message, nullptr, partner, own, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text)),
        kPrivateMessage);
    __try {
        S3RE_CALL(kAddChatMessage, LobbyClient_CLobbySession_AddChatMessage)(
            reinterpret_cast<lobby::LobbySession*>(session), nullptr, built);
    } __finally {
        S3RE_CALL(kChatMessageDestroy, LobbyClient_CChatMessage_Destroy)(message, nullptr);
    }
}

void SendUnderSection(LobbySession* session, std::uint32_t key, std::uint32_t text, void* chat) {
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
        SendToServer(session, chat, text);
        AddOwnCopy(session, chat, text);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

}  // namespace

S3RE_HOOK(0x005c9f60, LobbyClient_CLobbySession_SendPrivateChatMessage, Session2Fn,
          Original_LobbyClient_CLobbySession_SendPrivateChatMessage, LobbyClient_CLobbySession_SendPrivateChatMessage);

// Purpose: sends a text to the partner of a private chat through the lobby
// server and adds it to the session's own chat messages.
std::uint32_t __fastcall LobbyClient_CLobbySession_SendPrivateChatMessage(void* self, void* /*edx*/, std::uint32_t key,
                                                                         std::uint32_t text) {
    auto* const session = static_cast<LobbySession*>(self);
    std::uint8_t chat[kChatBytes];
    S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_Construct)(chat, nullptr);
    __try {
        if ((S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr) & 0xFF) ==
            0) {
            SendUnderSection(session, key, text, chat);
        }
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(chat, nullptr);
        }
    }
    return S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(chat, nullptr);
}

namespace {

// WCValOrderedVector<CPrivateChat>::operator[] inlined (see the header).
std::int32_t CheckedIndexInline(ChatVector* chats, std::int32_t index) {
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    if (chats->length != 0) {
        index = index < 0 ? 0 : last;
        S3RE_CALL_AS(kErrorHook, NoOp, This0Fn)(chats, nullptr);
        return index;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, This0Fn)(chats, nullptr);
    S3RE_CALL_AS(kErrorHook, NoOp, This0Fn)(chats, nullptr);
    constexpr std::uint32_t kOne = 1;
    if (chats->capacity == 0) {
        if (S3RE_CALL(kChatsBareResize, watcom::LobbyPrivateChatVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(chats), nullptr, kOne) == 0) {
            return 0;
        }
        if (chats->length > kOne) {
            chats->length = kOne;
        }
    }
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(chats->vtable));
    reinterpret_cast<This1Fn>(vtable[kSlotLengthChanged])(chats, nullptr, 0);
    chats->length = kOne;
    return 0;
}

void* ChatAt(const ChatVector* chats, std::int32_t index) {
    return AsPointer(chats->data + static_cast<std::uint32_t>(index) * kChatBytes);
}

// A CLMResult built, sent to the id of the chat `pick` chooses, destroyed.
template <typename Pick>
void SendResult(LobbySession* session, std::uint32_t code, Pick pick) {
    std::uint8_t message[kGenericBytes];
    const std::uint32_t built = Word(S3RE_CALL(kResultConstruct, Lobby_CLMResult_Construct)(
        message, nullptr, code, S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(session->ownPlayer), nullptr)));
    __try {
        void* const chat = pick();
        const auto* const id = static_cast<const std::uint32_t*>(
            AsPointer(S3RE_CALL(kChatIdAddress, LobbyClient_CPrivateChat_GetUnk178Address)(chat, nullptr)));
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(AsPointer(session->connection), nullptr, *id,
                                                                     AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, This0Fn)(message, nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

}  // namespace

S3RE_HOOK(0x005ca210, LobbyClient_CLobbySession_AnswerPrivateChat, Session2Fn,
          Original_LobbyClient_CLobbySession_AnswerPrivateChat, LobbyClient_CLobbySession_AnswerPrivateChat);

// Purpose: answers another player's request for a private chat (accept or
// decline) through the lobby server; an accepted chat is marked (probably
// as open).
std::uint32_t __fastcall LobbyClient_CLobbySession_AnswerPrivateChat(void* self, void* /*edx*/, std::uint32_t key,
                                                                    std::uint32_t accept) {
    auto* const session = static_cast<LobbySession*>(self);
    auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    std::int32_t index = 0;
    std::int32_t found = -1;
    if (chats->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t mode,
                                                  std::int32_t* index);
        const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(chats->vtable));
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(chats, nullptr, key, kFindModeIndex, &index) != 0) {
            found = index;
        }
    }
    if ((accept & 0xFF) != 0) {
        SendResult(session, kResultAccepted, [&] {
            const std::uint32_t at = S3RE_CALL(kChatsIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(
                reinterpret_cast<watcom::VectorBase*>(chats), nullptr, static_cast<std::uint32_t>(found));
            return AsPointer(chats->data + at * kChatBytes);
        });
        S3RE_CALL(kChatSetFlag, LobbyClient_CPrivateChat_SetFlag174)(
            ChatAt(chats, CheckedIndexInline(chats, found)), nullptr);
    } else {
        SendResult(session, kResultDeclined, [&] { return ChatAt(chats, CheckedIndexInline(chats, found)); });
    }
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

namespace {

// WCValOrderedVector<CPrivateChat>::removeAt inlined.
void RemoveChatAt(ChatVector* chats, std::int32_t index) {
    if (chats->length == 0) {
        S3RE_CALL_AS(kErrorHook, NoOp, This0Fn)(chats, nullptr);
        return;
    }
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    std::int32_t at = index;
    if (index < 0 || index > last) {
        at = index < 0 ? 0 : last;
        S3RE_CALL_AS(kErrorHook, NoOp, This0Fn)(chats, nullptr);
    }
    for (; at < static_cast<std::int32_t>(chats->length - 1); ++at) {
        S3RE_CALL(kChatAssign, LobbyClient_CPrivateChat_Assign)(ChatAt(chats, at), nullptr,
                                                                Word(ChatAt(chats, at + 1)));
    }
    void* const lastChat = ChatAt(chats, static_cast<std::int32_t>(chats->length - 1));
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(*static_cast<std::uint32_t*>(lastChat)));
    reinterpret_cast<This1Fn>(vtable[0])(lastChat, nullptr, 0);
    --chats->length;
    --chats->filled;
}

void LeaveUnderSection(LobbySession* session, std::uint32_t group) {
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        const std::uint32_t own = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(session->ownPlayer), nullptr);
        const std::uint32_t groupId = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(group), nullptr);
        std::uint8_t message[kGenericBytes];
        const std::uint32_t built = Word(S3RE_CALL(
            kRemovePlayerConstruct, Lobby_CLMRemovePlayerFromGroup_Construct)(message, nullptr, groupId, own));
        __try {
            S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(
                AsPointer(session->connection), nullptr, session->connectionArg, AsPointer(built), kSendLast);
        } __finally {
            if (AbnormalTermination()) {
                S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, This0Fn)(message, nullptr);
            }
        }
        S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
        auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
        std::int32_t i = 0;
        while (static_cast<std::uint32_t>(i) < chats->length) {
            void* const chat = ChatAt(chats, CheckedIndexInline(chats, i));
            const std::uint32_t field =
                Word(S3RE_CALL(kChatGroupField, DirectX_CConnectionShortcut_GetServiceProvider)(chat, nullptr));
            if ((S3RE_CALL(kEqualField4, Lobby_EqualField4)(AsPointer(field), nullptr, AsPointer(group)) & 0xFF) !=
                0) {
                RemoveChatAt(chats, i);
            } else {
                ++i;
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
}

}  // namespace

S3RE_HOOK(0x005ca5e0, LobbyClient_CLobbySession_LeaveGroup, Session1Fn, Original_LobbyClient_CLobbySession_LeaveGroup,
          LobbyClient_CLobbySession_LeaveGroup);

// Purpose: leaves a lobby group (tells the server) and drops the private
// chats that belong to it.
std::uint32_t __fastcall LobbyClient_CLobbySession_LeaveGroup(void* self, void* /*edx*/, std::uint32_t group) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost =
        S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr);
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    LeaveUnderSection(session, group);
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionChats: ClosePrivateChat and SendPrivateChatMessage on a
// session in a 0x2000-byte world (random bytes; the chats' vector at +0x138
// with the fake vtable whose slot 3 logs, writes a random index and returns
// a random result; its block at +0x400). Every callee is a logged stub (the
// id address points at a random dword in the world; IsConnectionLost
// returns a random AL; the other results are random but fixed per case);
// one call may throw. Addresses in the log: relative in the world, "local"
// (1) otherwise. Compared: EAX, whether it threw, the log, the world.

namespace {

constexpr std::uint32_t kWorldBytes = 0x2000;
constexpr std::uint32_t kBlockAt = 0x400;
constexpr std::uint32_t kChatsInBlock = 6;
std::uint8_t* g_world = nullptr;
std::vector<test::StubCall>* g_log = nullptr;
std::uint32_t g_index = 0;
std::uint32_t g_found = 0;
std::uint32_t g_idAt = 0;
std::uint32_t g_throwAt = 0;
std::uint32_t g_callIndex = 0;
std::uint32_t g_result = 0;
std::uint32_t g_lost = 0;
std::uint32_t g_index2 = 0;
std::uint32_t g_resized = 0;

std::uint32_t Place(std::uint32_t address) {
    return address - Word(g_world) < kWorldBytes ? address - Word(g_world) : 1;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void Tick() {
    if (++g_callIndex != g_throwAt) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t Log(std::uintptr_t callee, std::uint32_t self, const std::uint32_t* a, int count, std::uint32_t result) {
    test::StubCall call{callee, Place(self), {}};
    for (int i = 0; i < count; ++i) {
        call.args[i] = Place(a[i]);
    }
    g_log->push_back(call);
    Tick();
    return result;
}

std::uint32_t __fastcall FakeFind(void* self, void*, std::uint32_t key, std::uint32_t mode, std::int32_t* index) {
    g_log->push_back({0xF3, Place(Word(self)), {Place(key), mode, Place(Word(index)), static_cast<std::uint32_t>(*index)}});
    Tick();
    *index = static_cast<std::int32_t>(g_index);
    return g_found;
}

std::uintptr_t g_vtable[4] = {};

enum class Op { Close, Send, Answer, Leave };

std::uint32_t __fastcall FakeElementDestroy(void* self, void*, std::uint32_t a) {
    g_log->push_back({0xE0, Place(Word(self)), {a}});
    Tick();
    return g_result;
}
std::uintptr_t g_elementVtable[1] = {};

std::uint32_t __fastcall FakeLengthChanged(void* self, void*, std::uint32_t a) {
    g_log->push_back({0xF1, Place(Word(self)), {a}});
    Tick();
    return g_result;
}

std::uint32_t CallOp(Op op, void* fn, void* self, std::uint32_t key, std::uint32_t text) {
    if (op == Op::Close || op == Op::Leave) {
        return reinterpret_cast<Session1Fn>(fn)(self, nullptr, key);
    }
    return reinterpret_cast<Session2Fn>(fn)(self, nullptr, key, text);  // Send, Answer (key, accept)
}

bool CallGuarded(Op op, void* fn, void* self, std::uint32_t key, std::uint32_t text, std::uint32_t* eax) {
    __try {
        *eax = CallOp(op, fn, self, key, text);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> log;
    std::vector<std::uint8_t> world;
};

Run RunOne(Op op, void* fn, const std::vector<std::uint8_t>& start, std::uint32_t key, std::uint32_t text) {
    Run run;
    static std::vector<std::uint8_t> world;
    world = start;
    g_world = world.data();
    g_log = &run.log;
    g_callIndex = 0;
    g_vtable[3] = reinterpret_cast<std::uintptr_t>(&FakeFind);
    g_vtable[1] = reinterpret_cast<std::uintptr_t>(&FakeLengthChanged);
    g_elementVtable[0] = reinterpret_cast<std::uintptr_t>(&FakeElementDestroy);
    for (std::uint32_t e = 0; e < kChatsInBlock; ++e) {
        std::uint32_t* const element = reinterpret_cast<std::uint32_t*>(world.data() + kBlockAt + e * kChatBytes);
        *element = Word(g_elementVtable);
    }
    auto* const session = reinterpret_cast<LobbySession*>(world.data());
    auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
    chats->vtable = Word(g_vtable);
    chats->data = Word(world.data() + kBlockAt);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(world.data()));
        using A = const std::uint32_t*;
#define S3RE_LOGGED(address, count, result)                                                         \
    stubs.Install<count, address>([](CGameData* w, std::uint32_t self, A a) {                       \
        return Log(address, self + Word(w), a, count, result);                                      \
    })
        S3RE_LOGGED(kChatConstruct, 0, 0u);
        S3RE_LOGGED(kChatAssign, 1, 0u);
        S3RE_LOGGED(kChatDestroy, 0, g_result);
        S3RE_LOGGED(kChatIdAddress, 0, Word(g_world) + g_idAt);
        S3RE_LOGGED(kProtocolClose, 1, 0u);
        S3RE_LOGGED(kSectionEnter, 0, 0u);
        S3RE_LOGGED(kSectionLeave, 0, 0u);
        S3RE_LOGGED(kIsConnectionLost, 0, g_lost);
        S3RE_LOGGED(kGetId, 0, g_result ^ (self + 0x9e3779b9u));
        S3RE_LOGGED(kChatPartner, 0, Word(g_world) + (g_idAt ^ 0x100));
        S3RE_LOGGED(kChatMessage2Construct, 4, g_result + 1);
        S3RE_LOGGED(kConnectionSend, 3, 0u);
        S3RE_LOGGED(kGenericDestroy, 0, 0u);
        S3RE_LOGGED(kChatMessageConstruct, 4, g_result + 2);
        S3RE_LOGGED(kChatMessageDestroy, 0, 0u);
        S3RE_LOGGED(kAddChatMessage, 1, 0u);
        S3RE_LOGGED(kResultConstruct, 2, g_result + 3);
        S3RE_LOGGED(kChatsIndexCheck, 1, g_index2);
        S3RE_LOGGED(kChatsBareResize, 1, g_resized);
        S3RE_LOGGED(kErrorHook, 0, 0u);
        S3RE_LOGGED(kChatSetFlag, 0, 0u);
        S3RE_LOGGED(kRemovePlayerConstruct, 2, g_result + 4);
        S3RE_LOGGED(kChatGroupField, 0, g_result ^ self);
        S3RE_LOGGED(kEqualField4, 1, ((g_callIndex * 0x9e3779b9u + g_result) >> 30) & 0x101);
#undef S3RE_LOGGED
        run.threw = CallGuarded(op, fn, session, key, text, &run.eax);
    }
    run.world = world;
    return run;
}

void Compare(test::Context& ctx, Op op, void* ours, int cases) {
    void* const original =
        op == Op::Close  ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_ClosePrivateChat)
        : op == Op::Send ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_SendPrivateChatMessage)
        : op == Op::Answer ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_AnswerPrivateChat)
                           : reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_LeaveGroup);
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        auto* const chats = reinterpret_cast<ChatVector*>(reinterpret_cast<LobbySession*>(start.data())->privateChats);
        chats->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        chats->capacity = rng.Chance(1, 2) ? 0 : rng.Next32();
        g_index = rng.Chance(1, 6) ? rng.Next32() : rng.Below(6) - 1;
        g_index2 = rng.Below(4);
        g_resized = rng.Chance(1, 3) ? 0 : rng.Next32();
        g_found = rng.Chance(1, 3) ? 0 : rng.Next32() | 1;
        g_idAt = 4 * rng.Below(kWorldBytes / 4);
        g_result = rng.Next32();
        g_lost = rng.Chance(1, 4) ? (rng.Next32() | 1) : (rng.Next32() & 0xFFFFFF00u);
        g_throwAt = rng.Chance(1, 3) ? 1 + rng.Below(16) : 0;
        const std::uint32_t key = rng.Next32();
        std::uint32_t text = rng.Chance(1, 2) ? rng.Next32() : Word(start.data()) + rng.Below(kWorldBytes);
        if (op == Op::Answer && rng.Chance(1, 2)) {
            text &= 0xFFFFFF00u;  // declined (only the low byte counts)
        }
        const Run a = RunOne(op, original, start, key, text);
        const Run b = RunOne(op, ours, start, key, text);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  op %d case %d: length %u, found %u, throw at %u, %zu / %zu calls",
                     static_cast<int>(op), n, chats->length, g_found, g_throwAt, a.log.size(), b.log.size());
            return;
        }
    }
}

// Wrong: the section left before the protocol call.
std::uint32_t __fastcall WrongClose(void* self, void* /*edx*/, std::uint32_t key) {
    auto* const session = static_cast<LobbySession*>(self);
    std::uint8_t chat[kChatBytes];
    Call0(kChatConstruct, chat);
    Call0(kSectionEnter, AsPointer(session->lock));
    FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
    const auto* const id = static_cast<const std::uint32_t*>(AsPointer(Call0(kChatIdAddress, chat)));
    Call0(kSectionLeave, AsPointer(session->lock));
    Call1(kProtocolClose, AsPointer(session->connection), *id);
    return Call0(kChatDestroy, chat);
}

// Wrong: after a removal the next chat is skipped.
std::uint32_t __fastcall WrongLeave(void* self, void* /*edx*/, std::uint32_t group) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost = Call0(kIsConnectionLost, session);
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    Call0(kSectionEnter, AsPointer(session->lock));
    const std::uint32_t own = Call0(kGetId, AsPointer(session->ownPlayer));
    const std::uint32_t groupId = Call0(kGetId, AsPointer(group));
    std::uint8_t message[kGenericBytes];
    const std::uint32_t built = Call2(kRemovePlayerConstruct, message, groupId, own);
    Call3(kConnectionSend, AsPointer(session->connection), session->connectionArg, built, kSendLast);
    Call0(kGenericDestroy, message);
    auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
    for (std::int32_t i = 0; static_cast<std::uint32_t>(i) < chats->length; ++i) {
        void* const chat = ChatAt(chats, CheckedIndexInline(chats, i));
        const std::uint32_t field = Call0(kChatGroupField, chat);
        if ((Call1(kEqualField4, AsPointer(field), group) & 0xFF) != 0) {
            RemoveChatAt(chats, i);
        }
    }
    return Call0(kSectionLeave, AsPointer(session->lock));
}

// Wrong: the accepted chat marked at the checked index.
std::uint32_t __fastcall WrongAnswer(void* self, void* /*edx*/, std::uint32_t key, std::uint32_t accept) {
    auto* const session = static_cast<LobbySession*>(self);
    auto* const chats = reinterpret_cast<ChatVector*>(session->privateChats);
    if ((accept & 0xFF) == 0) {
        return LobbyClient_CLobbySession_AnswerPrivateChat(self, nullptr, key, accept);
    }
    Call0(kSectionEnter, AsPointer(session->lock));
    std::int32_t index = 0;
    std::int32_t found = -1;
    if (chats->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t mode,
                                                  std::int32_t* index);
        const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(chats->vtable));
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(chats, nullptr, key, kFindModeIndex, &index) != 0) {
            found = index;
        }
    }
    std::uint32_t at = 0;
    SendResult(session, kResultAccepted, [&] {
        at = Call1(kChatsIndexCheck, chats, static_cast<std::uint32_t>(found));
        return AsPointer(chats->data + at * kChatBytes);
    });
    Call0(kChatSetFlag, ChatAt(chats, static_cast<std::int32_t>(at)));
    return Call0(kSectionLeave, AsPointer(session->lock));
}

// Wrong: the own copy added before the message is sent.
std::uint32_t __fastcall WrongSend(void* self, void* /*edx*/, std::uint32_t key, std::uint32_t text) {
    auto* const session = static_cast<LobbySession*>(self);
    std::uint8_t chat[kChatBytes];
    Call0(kChatConstruct, chat);
    if ((Call0(kIsConnectionLost, session) & 0xFF) == 0) {
        Call0(kSectionEnter, AsPointer(session->lock));
        FindChat(reinterpret_cast<ChatVector*>(session->privateChats), key, chat);
        AddOwnCopy(session, chat, text);
        SendToServer(session, chat, text);
        Call0(kSectionLeave, AsPointer(session->lock));
    }
    return Call0(kChatDestroy, chat);
}

}  // namespace

S3RE_TEST(LobbySessionChats_MatchOriginal) {
    Compare(ctx, Op::Close, reinterpret_cast<void*>(&LobbyClient_CLobbySession_ClosePrivateChat), 3000);
    Compare(ctx, Op::Send, reinterpret_cast<void*>(&LobbyClient_CLobbySession_SendPrivateChatMessage), 3000);
    Compare(ctx, Op::Answer, reinterpret_cast<void*>(&LobbyClient_CLobbySession_AnswerPrivateChat), 3000);
    Compare(ctx, Op::Leave, reinterpret_cast<void*>(&LobbyClient_CLobbySession_LeaveGroup), 3000);
}

S3RE_TEST(LobbySessionChats_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Op::Close, reinterpret_cast<void*>(&WrongClose), 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Op::Send, reinterpret_cast<void*>(&WrongSend), 300);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 1, /*quiet=*/true);
    Compare(probe3, Op::Answer, reinterpret_cast<void*>(&WrongAnswer), 300);
    S3RE_EXPECT(probe3.failures() > 0);
    test::Context probe4(ctx.name(), 1, /*quiet=*/true);
    Compare(probe4, Op::Leave, reinterpret_cast<void*>(&WrongLeave), 300);
    S3RE_EXPECT(probe4.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
