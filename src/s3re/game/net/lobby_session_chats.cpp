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

#include "game/framework/virtuals.h"
#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_434680();                                             // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const ::s3re::msvc6::String* text,
                                                 std::uint32_t d);  // game/net/lobby_messages.cpp
void NoOp();                                                                 // game/ai/ai_constant_slots.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMResult_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a,
                                           std::uint32_t b);             // game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemovePlayerFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a,
                                                          std::uint32_t b);  // game/net/lobby_messages.cpp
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

void __fastcall LobbyClient_CLobbySession_ClosePrivateChat(lobby::LobbySession* self, void* edx, const s3re::game::lobby::PrivateChat* key);
void __fastcall LobbyClient_CLobbySession_SendPrivateChatMessage(lobby::LobbySession* self, void* edx, const s3re::game::lobby::PrivateChat* key,
                                                                         const msvc6::String* text);
std::uint32_t __fastcall LobbyClient_CLobbySession_AnswerPrivateChat(lobby::LobbySession* self, void* edx, const s3re::game::lobby::PrivateChat* key,
                                                                    std::uint32_t accept);
std::uint32_t __fastcall LobbyClient_CLobbySession_LeaveGroup(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group);

namespace {

constexpr std::uintptr_t kChatConstruct = 0x005dc4e0;  // LobbyClient::CPrivateChat::CPrivateChat()
constexpr std::uintptr_t kChatAssign = 0x005dc7a0;     // LobbyClient::CPrivateChat::operator=
constexpr std::uintptr_t kChatDestroy = 0x005dc6f0;    // LobbyClient::CPrivateChat::~CPrivateChat
constexpr std::uintptr_t kChatIdAddress = 0x005dc770;  // CPrivateChat::GetAddress (its id)
constexpr std::uintptr_t kProtocolClose = 0x00608ea0;  // Lobby::CLobbyProtocol::Update_608ea0 (id)
constexpr std::uintptr_t kSectionEnter = 0x0060d670;   // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;   // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kChatPartner = 0x005dc760;       // CPrivateChat::GetPartner
constexpr std::uintptr_t kChatMessage2Construct = 0x005e2ad0;  // Lobby::CLMChatMessage2 (4 arguments)
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (to, message, 0)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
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
constexpr std::uint32_t kChatBytes = 0x17c;
constexpr std::uint32_t kChatMessage2First = 0;
constexpr std::uint32_t kChatMessage2Last = 0;
constexpr std::uint32_t kSendLast = 0;
constexpr std::uint32_t kPrivateMessage = 1;  // CChatMessage's last argument
constexpr std::uint32_t kFindModeIndex = 1;

using This0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using This3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

void AssignDefaultChat(lobby::PrivateChat* chat) {
    msvc6::ObjectBytes<lobby::PrivateChat> local;
    local->Construct();
    S3RE_TRY {
        (chat)->Assign(local.get());
    } S3RE_FINALLY {
        local->Destroy();
    } S3RE_END;
}

// The inlined find: the chat with the key, or a default one.
void FindChat(lobby::PrivateChatVector* chats, const lobby::PrivateChat* key, lobby::PrivateChat* chat) {
    std::int32_t index = 0;
    if (chats->length != 0) {
        if (chats->Find(key, kFindModeIndex, &index) != 0) {
            (chat)
                ->Assign(&(*chats)[index]);
            return;
        }
    }
    AssignDefaultChat(chat);
}

void CloseUnderSection(LobbySession* session, const lobby::PrivateChat* key, lobby::PrivateChat* chat) {
    session->lock->Enter();
    FindChat(&session->privateChats, key, chat);
    session->connection->Update_608ea0(*chat->GetAddress());
    session->lock->Leave();
}

}  // namespace

S3RE_HOOK(0x005ca100, LobbyClient_CLobbySession_ClosePrivateChat,decltype(&LobbyClient_CLobbySession_ClosePrivateChat),
          Original_LobbyClient_CLobbySession_ClosePrivateChat, LobbyClient_CLobbySession_ClosePrivateChat);

// Purpose: closes a private chat with another lobby player (tells the
// server through the protocol).
void __fastcall LobbyClient_CLobbySession_ClosePrivateChat(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* key) {
    msvc6::ObjectBytes<lobby::PrivateChat> chat;
    chat->Construct();
    S3RE_TRY {
        CloseUnderSection(self, key, chat.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            chat->Destroy();
        }
    } S3RE_END;
    chat->Destroy();
}

namespace {

// The lobby message to the server, sent to the chat's id.
void SendToServer(LobbySession* session, lobby::PrivateChat* chat, const msvc6::String* text) {
    msvc6::ObjectBytes<framework::CLMGeneric> message;
    framework::CLMGeneric* const built = S3RE_CALL(kChatMessage2Construct, Lobby_CLMChatMessage2_Construct)(
        message.get(), nullptr, kChatMessage2First,
        session->ownPlayer->GetId(),
        text, kChatMessage2Last);
    S3RE_TRY {
        session->connection->SendProtocolMessage(*chat->GetAddress(), built, kSendLast);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message->Destroy();
        }
    } S3RE_END;
    message->Destroy();
}

// The session's own copy of the message (from the own player to the partner).
void AddOwnCopy(LobbySession* session, lobby::PrivateChat* chat, const msvc6::String* text) {
    const std::uint32_t own = session->ownPlayer->GetId();
    const std::uint32_t partner = (chat)->GetPartner()->GetId();
    msvc6::ObjectBytes<lobby::ChatMessage> message;
    lobby::ChatMessage* const built = message->ConstructFull(partner, own, text, kPrivateMessage);
    S3RE_TRY {
        session->AddChatMessage(built);
    } S3RE_FINALLY {
        message->Destroy();
    } S3RE_END;
}

void SendUnderSection(LobbySession* session, const lobby::PrivateChat* key, const msvc6::String* text, lobby::PrivateChat* chat) {
    session->lock->Enter();
    S3RE_TRY {
        FindChat(&session->privateChats, key, chat);
        SendToServer(session, chat, text);
        AddOwnCopy(session, chat, text);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            session->lock->Leave();
        }
    } S3RE_END;
    session->lock->Leave();
}

}  // namespace

S3RE_HOOK(0x005c9f60, LobbyClient_CLobbySession_SendPrivateChatMessage,decltype(&LobbyClient_CLobbySession_SendPrivateChatMessage),
          Original_LobbyClient_CLobbySession_SendPrivateChatMessage, LobbyClient_CLobbySession_SendPrivateChatMessage);

// Purpose: sends a text to the partner of a private chat through the lobby
// server and adds it to the session's own chat messages.
void __fastcall LobbyClient_CLobbySession_SendPrivateChatMessage(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* key,
                                                                         const msvc6::String* text) {
    auto* const session = self;
    msvc6::ObjectBytes<lobby::PrivateChat> chat;
    chat->Construct();
    S3RE_TRY {
        if ((session->IsConnectionLost() & 0xFF) == 0) {
            SendUnderSection(session, key, text, chat.get());
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            chat->Destroy();
        }
    } S3RE_END;
    chat->Destroy();
}

namespace {

// WCValOrderedVector<CPrivateChat>::operator[] inlined (see the header).
std::int32_t CheckedIndexInline(lobby::PrivateChatVector* chats, std::int32_t index) {
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    if (chats->length != 0) {
        index = index < 0 ? 0 : last;
        watcom::ErrorHook(chats);
        return index;
    }
    watcom::ErrorHook(chats);
    watcom::ErrorHook(chats);
    constexpr std::uint32_t kOne = 1;
    if (chats->capacity == 0) {
        if (S3RE_CALL(kChatsBareResize, watcom::LobbyPrivateChatVector_BareResize)(
                chats, nullptr, kOne) == 0) {
            return 0;
        }
        if (chats->length > kOne) {
            chats->length = kOne;
        }
    }
    chats->LengthChanged();
    chats->length = kOne;
    return 0;
}

lobby::PrivateChat* ChatAt(const lobby::PrivateChatVector* chats, std::int32_t index) {
    return &(*chats)[index];
}

// A CLMResult built, sent to the id of the chat `pick` chooses, destroyed.
template <typename Pick>
void SendResult(LobbySession* session, std::uint32_t code, Pick pick) {
    msvc6::ObjectBytes<framework::CLMGeneric> message;
    framework::CLMGeneric* const built = S3RE_CALL(kResultConstruct, Lobby_CLMResult_Construct)(
        message.get(), nullptr, code,
        session->ownPlayer->GetId());
    S3RE_TRY {
        lobby::PrivateChat* const chat = pick();
        session->connection->SendProtocolMessage(*chat->GetAddress(), built, kSendLast);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message->Destroy();
        }
    } S3RE_END;
    message->Destroy();
}

}  // namespace

S3RE_HOOK(0x005ca210, LobbyClient_CLobbySession_AnswerPrivateChat, decltype(&LobbyClient_CLobbySession_AnswerPrivateChat),
          Original_LobbyClient_CLobbySession_AnswerPrivateChat, LobbyClient_CLobbySession_AnswerPrivateChat);

// Purpose: answers another player's request for a private chat (accept or
// decline) through the lobby server; an accepted chat is marked (probably
// as open).
std::uint32_t __fastcall LobbyClient_CLobbySession_AnswerPrivateChat(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* key,
                                                                    std::uint32_t accept) {
    auto* const session = self;
    auto* const chats = &session->privateChats;
    session->lock->Enter();
    std::int32_t index = 0;
    std::int32_t found = -1;
    if (chats->length != 0) {
        if (chats->Find(key, kFindModeIndex, &index) != 0) {
            found = index;
        }
    }
    if ((accept & 0xFF) != 0) {
        SendResult(session, kResultAccepted, [&] {
            const std::uint32_t at = S3RE_CALL(kChatsIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(
                chats, nullptr, static_cast<std::uint32_t>(found));
            return &(*chats)[at];
        });
        (ChatAt(chats, CheckedIndexInline(chats, found)))->SetFlag174();
    } else {
        SendResult(session, kResultDeclined, [&] { return ChatAt(chats, CheckedIndexInline(chats, found)); });
    }
    return session->lock->Leave();
}

namespace {

// WCValOrderedVector<CPrivateChat>::removeAt inlined.
void RemoveChatAt(lobby::PrivateChatVector* chats, std::int32_t index) {
    if (chats->length == 0) {
        watcom::ErrorHook(chats);
        return;
    }
    const std::int32_t last = static_cast<std::int32_t>(chats->length - 1);
    std::int32_t at = index;
    if (index < 0 || index > last) {
        at = index < 0 ? 0 : last;
        watcom::ErrorHook(chats);
    }
    for (; at < static_cast<std::int32_t>(chats->length - 1); ++at) {
        (ChatAt(chats, at))
            ->Assign(ChatAt(chats, at + 1));
    }
    lobby::PrivateChat* const lastChat = ChatAt(chats, static_cast<std::int32_t>(chats->length - 1));
    lastChat->~PrivateChat();
    --chats->length;
    --chats->filled;
}

void LeaveUnderSection(LobbySession* session, const lobby::Group* group) {
    session->lock->Enter();
    S3RE_TRY {
        const std::uint32_t own = session->ownPlayer->GetId();
        const std::uint32_t groupId = group->GetId();
        msvc6::ObjectBytes<framework::CLMGeneric> message;
        framework::CLMGeneric* const built = S3RE_CALL(
            kRemovePlayerConstruct, Lobby_CLMRemovePlayerFromGroup_Construct)(message.get(), nullptr, groupId, own);
        S3RE_TRY {
            session->connection->SendProtocolMessage(session->server, built, kSendLast);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                message->Destroy();
            }
        } S3RE_END;
        message->Destroy();
        auto* const chats = &session->privateChats;
        std::int32_t i = 0;
        while (static_cast<std::uint32_t>(i) < chats->length) {
            lobby::PrivateChat* const chat = ChatAt(chats, CheckedIndexInline(chats, i));
            if ((S3RE_CALL(kEqualField4, LobbyClient_CGroup_IsSame)(chat->GetGroup(), nullptr, group) & 0xFF) != 0) {
                RemoveChatAt(chats, i);
            } else {
                ++i;
            }
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            session->lock->Leave();
        }
    } S3RE_END;
}

}  // namespace

S3RE_HOOK(0x005ca5e0, LobbyClient_CLobbySession_LeaveGroup, decltype(&LobbyClient_CLobbySession_LeaveGroup), Original_LobbyClient_CLobbySession_LeaveGroup,
          LobbyClient_CLobbySession_LeaveGroup);

// Purpose: leaves a lobby group (tells the server) and drops the private
// chats that belong to it.
std::uint32_t __fastcall LobbyClient_CLobbySession_LeaveGroup(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group) {
    auto* const session = self;
    const std::uint32_t lost =
        session->IsConnectionLost();
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    LeaveUnderSection(session, group);
    return session->lock->Leave();
}

}  // namespace s3re::game
