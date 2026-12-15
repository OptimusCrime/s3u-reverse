// LobbyClient::priv::CLobbySession::OnConnectionClosed (0x005cc840, was
// vf05_sub48) (Dirk\lobbyclient.cpp; r19-part6): thiscall on the
// Lobby::CLMMessageHandler base (+0x48 of the session) (address, byLocal,
// reason) ret 12. A connection of the lobby protocol was closed: the server
// connection or the one of a private chat.
//
// - A local CPlayer (0x5d9e20). The address dynamic_cast from
//   Lobby::CAddress to Lobby::CSocketAddress (__RTDynamicCast 0x61f9f0) and
//   its text with the port (GetText 0x5ecee0 into a local string); DebugLog
//   "ConnectionClosed %s %i %i" (the text or "", the low byte of byLocal,
//   reason); the string destroyed (erase(0, npos) 0x407b10 with npos read
//   from 0x655390, _Tidy(true) 0x402170).
// - The address is the server's (+0x58): byLocal's low byte 0 -> Logout
//   (0x5c5e80). reason != 0: a status message (CStatusMessage 0x5dc820 on a
//   local: (6, reason == 1 ? 2 : 5, 0)) appended to the status list (+0x18c)
//   by base_new_link 0x5e0c80 (none: the error hook 0x59f200), insert
//   0x60b430 and last (+8) = the link. reason 0: (6, 7, 0) appended with the
//   link allocation inlined (the list's allocator at +0x10 called with
//   ECX = 16, else operator new(16); none: the error hook; the link
//   constructed by 0x5e1190, inserted, last = it). Both: the byte +0x7c = 1
//   and the server (+0x58) = 0.
// - Another address: the private-chat partner of it (GetPrivateChatPartner
//   0x5cb7e0 into a temporary) assigned to the local player (0x5da500), the
//   temporary destroyed. Unless the player is set (0x5da3a0): nothing more.
//   byLocal's low byte 0: ClosePrivateChat (0x5ca100) with a local
//   CPrivateChat (0x5dc5f0 (the player's +4, 0x618250)), destroyed
//   (0x5dc6f0). Else a status message (5, reason == 0 ? 0 : 2, the player's
//   +4) appended inline as above (the error hook without the flags), then a
//   local CPrivateChat (the player's +4); the private chats (+0x138) when
//   not empty: their slot 3 (find (&chat, 1, &index)); found: the elements
//   after the index moved down one (CPrivateChat::operator= 0x5dc7a0 from
//   the next), the last one's slot 0 (0), length and `filled` one less. The
//   local chat destroyed.
// - The local player destroyed (~CPlayer 0x5da200; EAX its).
// Unwinding (EH map 0x684890, every state's parent 0, state 0 the local
// player): 1 the string (~string 0x401b60), 2 the string (_Tidy free
// 0x401d20), 3/6/7 the link block's placement delete (the empty 0x428720
// with (block, block)), 4 the temporary player (0x5da200), 5/8 the local
// chat (0x5dc6f0).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType,
                               std::int32_t isReference);  // msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*,
                                          std::uint32_t node);  // game/framework/framework_small.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_Logout(void* self, void*);  // game/net/lobby_session_logout.cpp
std::uint32_t __fastcall LobbyClient_CStatusMessage_Construct(
    void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Assign(void* self, void*,
                                                         std::uint32_t other);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPrivateChatPartner(
    void* self, void*, std::uint32_t result, std::uint32_t id);  // game/net/lobby_chat_partner.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Assign(void* self, void*,
                                                    std::uint32_t other);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);   // game/net/lobby_player_records.cpp
std::uint32_t __fastcall Lobby_HasField4_5da3a0(void* self, void*);        // game/framework/framework_small.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(
    void* self, void*, std::uint32_t id);                       // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_ClosePrivateChat(
    void* self, void*, std::uint32_t key);                                     // game/net/lobby_session_chats.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void*);     // game/net/lobby_client_objects.cpp
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    void* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall StatusLink_Construct(void* self, void*,
                                              std::uint32_t value);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall StatusList_NewLink(void* self, void*,
                                            std::uint32_t value);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

using ConnectionClosedFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t address,
                                                      std::uint32_t byLocal, std::uint32_t reason);

std::uint32_t __fastcall LobbyClient_CLobbySession_OnConnectionClosed(void* self, void* edx, std::uint32_t address,
                                                                      std::uint32_t byLocal, std::uint32_t reason);

namespace {

constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;   // LobbyClient::CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;     // ~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x005da500;      // CPlayer::operator=
constexpr std::uintptr_t kPlayerIsSet = 0x005da3a0;       // Lobby_HasField4_5da3a0 (AL)
constexpr std::uintptr_t kGetMember4 = 0x00618250;        // Folded_GetMember4 (the player's +4)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;       // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kAddressText = 0x005ecee0;       // Lobby::CSocketAddress::GetText (result, withPort)
constexpr std::uintptr_t kStringErase = 0x00407b10;       // std::string::erase(p0, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;        // std::string::_Tidy(bool)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;     // std::string::~string (the EH map's)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;    // _Tidy(true) out of line (the EH map's)
constexpr std::uintptr_t kLogout = 0x005c5e80;            // CLobbySession::Logout
constexpr std::uintptr_t kStatusConstruct = 0x005dc820;   // CStatusMessage::CStatusMessage(a, b, c)
constexpr std::uintptr_t kStatusNewLink = 0x005e0c80;     // WCValSList<CStatusMessage>::base_new_link
constexpr std::uintptr_t kStatusLinkConstruct = 0x005e1190;  // WCNIsvSLink<CStatusMessage>(message)
constexpr std::uintptr_t kListInsert = 0x0060b430;        // WCIsvList::insert
constexpr std::uintptr_t kErrorHook = 0x0059f200;         // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kChatPartner = 0x005cb7e0;       // CLobbySession::GetPrivateChatPartner (result, address)
constexpr std::uintptr_t kChatConstruct = 0x005dc5f0;     // CPrivateChat::CPrivateChat(player id)
constexpr std::uintptr_t kChatDestroy = 0x005dc6f0;       // ~CPrivateChat
constexpr std::uintptr_t kChatAssign = 0x005dc7a0;        // CPrivateChat::operator=
constexpr std::uintptr_t kCloseChat = 0x005ca100;         // CLobbySession::ClosePrivateChat
constexpr std::uintptr_t kNoOp = 0x00428720;              // the empty function (DebugLog; placement delete)
constexpr std::uint32_t kLinkBytes = 16;
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kListLast = 0x08;       // the status list's last link
constexpr std::uint32_t kListAllocator = 0x10;  // its allocator (ECX = size), or 0
constexpr std::uint32_t kFindSlot = 3;          // the private chats' find (key, 1, &index)
constexpr std::uint32_t kDestroySlot = 0;       // an element's virtual destructor (flags)
// The status messages (CStatusMessage (category, code, player)).
constexpr std::uint32_t kServerCategory = 6;
constexpr std::uint32_t kChatCategory = 5;

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Fn3>(fn)(self, nullptr, a, b, c);
}
std::uint32_t& ListWord(std::uint32_t list, std::uint32_t offset) {
    return *static_cast<std::uint32_t*>(AsPointer(list + offset));
}

// Where an exception would leave the function (the EH map's states).
enum Stage : int {
    kNone = -1,
    kPlayer = 0,
    kText = 1,
    kTextErase = 2,
    kLinkServer = 3,
    kPartner = 4,
    kCloseLocalChat = 5,
    kLinkChat = 6,
    kLinkChatCoded = 7,
    kRemoveLocalChat = 8,
};

struct Frame {
    std::uint32_t mem = 0;  // [esp+10] / [esp+14]: the link block
    msvc6::String text;
    std::uint8_t status[8];
    std::uint8_t player[kPlayerBytes];
    std::uint8_t partner[kPlayerBytes];
    std::uint8_t chat[kPrivateChatBytes];
    volatile int stage = kNone;
};

// The inlined new link: the list's allocator or operator new(16); the link
// constructed (EH state `linkStage`) and appended. Without a block only the
// error hook.
bool AppendInline(Frame& f, std::uint32_t list, std::uint32_t message, int linkStage) {
    const std::uint32_t allocator = ListWord(list, kListAllocator);
    std::uint32_t mem;
    if (allocator != 0) {
        mem = reinterpret_cast<Fn0>(allocator)(kLinkBytes, nullptr);
    } else {
        mem = Address(msvc6::GameOperatorNew(kLinkBytes));
    }
    f.mem = mem;
    if (mem == 0) {
        S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(list, nullptr);
        return false;
    }
    f.stage = linkStage;
    S3RE_CALL(kStatusLinkConstruct, watcom::StatusLink_Construct)(AsPointer(mem), nullptr, message);
    f.stage = kPlayer;
    S3RE_CALL(kListInsert, WCIsvList_Insert)(AsPointer(list), nullptr, mem);
    ListWord(list, kListLast) = mem;
    return true;
}

void ServerClosed(Frame& f, LobbySession* session, std::uint32_t byLocal, std::uint32_t reason) {
    if (static_cast<std::uint8_t>(byLocal) == 0) {
        S3RE_CALL(kLogout, LobbyClient_CLobbySession_Logout)(session, nullptr);
    }
    const std::uint32_t list = Address(session->statusList);
    if (reason != 0) {
        const std::uint32_t message = S3RE_CALL(kStatusConstruct, LobbyClient_CStatusMessage_Construct)(
            f.status, nullptr, kServerCategory, reason == 1 ? 2 : 5, 0);
        const std::uint32_t link =
            S3RE_CALL(kStatusNewLink, watcom::StatusList_NewLink)(AsPointer(list), nullptr, message);
        if (link != 0) {
            S3RE_CALL(kListInsert, WCIsvList_Insert)(AsPointer(list), nullptr, link);
            ListWord(list, kListLast) = link;
        } else {
            S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(list, nullptr);
        }
    } else {
        const std::uint32_t message = S3RE_CALL(kStatusConstruct, LobbyClient_CStatusMessage_Construct)(
            f.status, nullptr, kServerCategory, 7, 0);
        AppendInline(f, list, message, kLinkServer);
    }
    session->connectionLost = 1;
    session->connectionArg = 0;
}

// The private chats' element `index` and the ones after it moved down one,
// the last destroyed.
void RemoveChat(Frame& f, LobbySession* session) {
    auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
    std::int32_t index = 0;
    if (chats->length == 0) {
        return;
    }
    using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t one,
                                              std::int32_t* index);
    const auto find = reinterpret_cast<FindFn>(static_cast<std::uint32_t*>(AsPointer(chats->vtable))[kFindSlot]);
    if (find(chats, nullptr, Address(f.chat), 1, &index) == 0) {
        return;
    }
    for (std::int32_t k = index; k < static_cast<std::int32_t>(chats->length - 1); ++k) {
        const std::uint32_t element = chats->data + static_cast<std::uint32_t>(k) * kPrivateChatBytes;
        S3RE_CALL(kChatAssign, LobbyClient_CPrivateChat_Assign)(AsPointer(element), nullptr,
                                                                element + kPrivateChatBytes);
    }
    const std::uint32_t last = chats->data + (chats->length - 1) * kPrivateChatBytes;
    const auto* const vtable = static_cast<const std::uint32_t*>(AsPointer(ListWord(last, 0)));
    const std::uint32_t destroy = vtable[kDestroySlot];
    Call(destroy, last, 0);
    --chats->length;
    --chats->filled;
}

void ChatClosed(Frame& f, LobbySession* session, std::uint32_t address, std::uint32_t byLocal,
                std::uint32_t reason) {
    const std::uint32_t partner = S3RE_CALL(kChatPartner, LobbyClient_CLobbySession_GetPrivateChatPartner)(
        session, nullptr, Address(f.partner), address);
    f.stage = kPartner;
    S3RE_CALL(kPlayerAssign, LobbyClient_CPlayer_Assign)(f.player, nullptr, partner);
    f.stage = kPlayer;
    S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(f.partner, nullptr);
    if (static_cast<std::uint8_t>(S3RE_CALL(kPlayerIsSet, Lobby_HasField4_5da3a0)(f.player, nullptr)) == 0) {
        return;
    }
    if (static_cast<std::uint8_t>(byLocal) == 0) {
        S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_ConstructWithId)(
            f.chat, nullptr, S3RE_CALL(kGetMember4, Folded_GetMember4)(f.player, nullptr));
        f.stage = kCloseLocalChat;
        S3RE_CALL(kCloseChat, LobbyClient_CLobbySession_ClosePrivateChat)(session, nullptr, Address(f.chat));
        f.stage = kPlayer;
        S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(f.chat, nullptr);
        return;
    }
    const std::uint32_t list = Address(session->statusList);
    const std::uint32_t message = S3RE_CALL(kStatusConstruct, LobbyClient_CStatusMessage_Construct)(
        f.status, nullptr, kChatCategory, reason == 0 ? 0 : 2,
        S3RE_CALL(kGetMember4, Folded_GetMember4)(f.player, nullptr));
    AppendInline(f, list, message, reason == 0 ? kLinkChat : kLinkChatCoded);
    S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_ConstructWithId)(
        f.chat, nullptr, S3RE_CALL(kGetMember4, Folded_GetMember4)(f.player, nullptr));
    f.stage = kRemoveLocalChat;
    RemoveChat(f, session);
    f.stage = kPlayer;
    S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(f.chat, nullptr);
}

void Unwind(Frame& f) {
    switch (f.stage) {
        case kText:
            S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(reinterpret_cast<msvc6::String*>(&f.text), nullptr);
            break;
        case kTextErase:
            S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&f.text), nullptr);
            break;
        case kLinkServer:
        case kLinkChat:
        case kLinkChatCoded:
            S3RE_CALL_FOLDED_RET(void(__cdecl*)(std::uint32_t, std::uint32_t))(f.mem, f.mem);
            break;
        case kPartner:
            S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(f.partner, nullptr);
            break;
        case kCloseLocalChat:
        case kRemoveLocalChat:
            S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy)(f.chat, nullptr);
            break;
        default:
            break;
    }
    if (f.stage != kNone) {
        S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(f.player, nullptr);
    }
}

std::uint32_t Body(Frame& f, LobbySession* session, std::uint32_t address, std::uint32_t byLocal,
                   std::uint32_t reason) {
    std::uint32_t eax = 0;
    __try {
        S3RE_CALL(kPlayerConstruct, LobbyClient_CPlayer_Construct)(f.player, nullptr);
        f.stage = kPlayer;
        using CastFn = std::uint32_t(__cdecl*)(std::uint32_t, std::uint32_t, std::uintptr_t, std::uintptr_t,
                                               std::uint32_t);
        const std::uint32_t socket = S3RE_CALL_AS(kDynamicCast, msvc6::Rtti_DynamicCast, CastFn)(
            address, 0, type_descriptor::kLobbyCAddress, type_descriptor::kLobbyCSocketAddress, 0);
        const auto* const text = static_cast<const msvc6::String*>(
            AsPointer(Address(S3RE_CALL(kAddressText, Lobby_CSocketAddress_GetText)(
                AsPointer(socket), nullptr, reinterpret_cast<msvc6::String*>(&f.text), 1))));
        f.stage = kText;
        const char* chars = text->ptr != nullptr ? text->ptr : g_stringNullBuffer.get();
        using DebugLogFn = void(__cdecl*)(const char* format, ...);
        S3RE_CALL_AS(kNoOp, Hooked_DebugLog, DebugLogFn)(texts::kLogConnectionClosed.c_str(), chars,
                                                         byLocal & 0xFF, reason);
        f.stage = kTextErase;
        S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&f.text), nullptr, 0,
                                                     msvc6::detail::Npos());
        f.stage = kPlayer;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&f.text), nullptr, 1);
        if (address == session->connectionArg) {
            ServerClosed(f, session, byLocal, reason);
        } else {
            ChatClosed(f, session, address, byLocal, reason);
        }
        f.stage = kNone;
        eax = S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy)(f.player, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(f);
        }
    }
    return eax;
}

}  // namespace

S3RE_HOOK(0x005cc840, LobbyClient_CLobbySession_OnConnectionClosed, ConnectionClosedFn,
          Original_LobbyClient_CLobbySession_OnConnectionClosed, LobbyClient_CLobbySession_OnConnectionClosed);

// Purpose: a lobby connection was closed: the server's (log out, report it
// in the status messages, forget the server) or a private chat's (close the
// chat or report its partner gone and drop it).
std::uint32_t __fastcall LobbyClient_CLobbySession_OnConnectionClosed(void* self, void* /*edx*/,
                                                                      std::uint32_t address, std::uint32_t byLocal,
                                                                      std::uint32_t reason) {
    auto* const session =
        reinterpret_cast<LobbySession*>(static_cast<std::uint8_t*>(self) - offsetof(LobbySession, vtable48));
    Frame f;
    return Body(f, session, address, byLocal, reason);
}


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyConnectionClosed: the handler on a random session in the scene kit's
// scene (self = scene +0x48; the address is the server's 1 time in 2; up to
// 4 private chats at kElementsAt with the kit's logging vtable: slot 3 finds
// 1 time in 2 and writes a random index -1..length, slot 0 records). Every
// callee is a recording stub (any call may throw a game C++ exception):
// GetText writes a random string (null or over a scene buffer),
// base_new_link gives no link 1 time in 4, the player test gives 0 or 1;
// __RTDynamicCast is redirected to a cdecl stand-in (the address + 8). The
// status list's allocator is 0 or a test function over operator new.
// Compared (scene::Same): EAX, the exception, the stub calls, the heap log
// (operator new), the DebugLog calls, the scene.

namespace {

constexpr std::uint32_t kElementsAt = 0x1000;
constexpr std::uint32_t kElements = 4;
constexpr std::uint32_t kTextBufferAt = 0x3100;

struct TestState {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
};
TestState g_test;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

// The n-th stub call throws.
void MaybeThrow() {
    if (++g_test.calls != g_test.throwAt) {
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

std::uint32_t __cdecl FakeDynamicCast(std::uint32_t object, std::uint32_t, std::uintptr_t, std::uintptr_t,
                                      std::uint32_t) {
    return object + 8;
}

// The status list's allocator (ECX = the size).
std::uint32_t __fastcall TestAllocator(std::uint32_t size, void*) {
    MaybeThrow();
    return Address(msvc6::GameOperatorNew(size));
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto atSelf = [](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        return Address(w) + self;
    };
    auto first = [](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    };
    stubs.Install<0, kPlayerConstruct>(plain);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerAssign>(plain);
    stubs.Install<0, kPlayerIsSet>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 4) ? 0u : 1u);
    });
    stubs.Install<0, kGetMember4>(plain);
    stubs.Install<2, kAddressText>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const text = static_cast<msvc6::String*>(AsPointer(a[0]));
        text->allocator = static_cast<std::uint8_t>(rng.Next32());
        text->ptr = rng.Chance(1, 4) ? nullptr : reinterpret_cast<char*>(test::scene::ScenePtr(kTextBufferAt));
        text->len = rng.Below(16);
        text->res = rng.Next32();
        return a[0];
    });
    stubs.Install<2, kStringErase>(plain);
    stubs.Install<1, kStringTidy>(plain);
    stubs.Install<0, kStringDestroy>(plain);
    stubs.Install<0, kStringTidyFree>(plain);
    stubs.Install<0, kLogout>(plain);
    stubs.Install<3, kStatusConstruct>(atSelf);
    stubs.Install<1, kStatusNewLink>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 4) ? 0u : test::scene::SceneAt(0x3800);
    });
    stubs.Install<1, kStatusLinkConstruct>(atSelf);
    stubs.Install<1, kListInsert>(plain);
    stubs.Install<0, kErrorHook>(plain);
    stubs.Install<2, kChatPartner>(first);
    stubs.Install<1, kChatConstruct>(atSelf);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kChatAssign>(plain);
    stubs.Install<1, kCloseChat>(plain);
}

void Compare(test::Context& ctx, ConnectionClosedFn original, ConnectionClosedFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(kDestroySlot * 4, 1);
    test::scene::ThisSlot(kFindSlot * 4, 3);
    state.thisResult = [](int slot, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        if (slot == static_cast<int>(kFindSlot)) {
            auto* const chats = reinterpret_cast<watcom::VectorBase*>(
                reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0))->privateChats);
            *static_cast<std::int32_t*>(AsPointer(args[2])) =
                static_cast<std::int32_t>(rng.Below(chats->length + 2)) - 1;
            return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
        }
        return rng.Next32();
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        for (std::uint32_t e = 0; e < kElements; ++e) {
            const std::uint32_t vtable = test::scene::ThisVtableAddress();
            std::memcpy(initial.data() + kElementsAt + e * kPrivateChatBytes, &vtable, 4);
        }
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
        chats->vtable = test::scene::ThisVtableAddress();
        chats->data = test::scene::SceneAt(kElementsAt);
        chats->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(kElements);
        const std::uint32_t allocator =
            rng.Chance(1, 2) ? 0 : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&TestAllocator));
        std::memcpy(session->statusList + kListAllocator, &allocator, 4);
        const std::uint32_t address = rng.Chance(1, 2) ? session->connectionArg : rng.Next32();
        const std::uint32_t byLocal = rng.Chance(1, 2) ? (rng.Next32() & ~0xFFu) : rng.Next32();
        const std::uint32_t reason = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        if (rng.Chance(1, 8)) {
            options.failAllocation = 0;
        }
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(16) : 0;
        auto run = [&](ConnectionClosedFn fn) {
            g_test = TestState{0, throwAt};
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            test::ScopedJump cast(kDynamicCast, reinterpret_cast<const void*>(&FakeDynamicCast));
            return test::scene::Run(initial.data(), options, [&] {
                return fn(test::scene::ScenePtr(offsetof(LobbySession, vtable48)), nullptr, address, byLocal, reason);
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "connection closed", i)) {
            return;
        }
    }
}

// Wrong: the server's status code for reason 1 is 5 (as for the others).
std::uint32_t __fastcall WrongConnectionClosed(void* self, void* edx, std::uint32_t address, std::uint32_t byLocal,
                                               std::uint32_t reason) {
    return LobbyClient_CLobbySession_OnConnectionClosed(self, edx, address, byLocal, reason == 1 ? 2 : reason);
}

}  // namespace

S3RE_TEST(LobbyConnectionClosed_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OnConnectionClosed, &LobbyClient_CLobbySession_OnConnectionClosed,
            3000);
}

S3RE_TEST(LobbyConnectionClosed_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OnConnectionClosed, &WrongConnectionClosed, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
