// Constructors and small members of the lobby client's objects (Dirk\
// lobbyclient.cpp and the code around it; layouts in lobby_client_layout.h).
// All thiscall; names are ours.
//
// Lobby::CLMGetLobbyServerList::CLMGetLobbyServerList (0x005e16f0): the
//   generic message constructor CLMGeneric(5) (0x601e80), then the vtable
//   0x65d300. EAX = this.
// CHelperThread's scalar deleting destructor, entered through its
//   Win32::CThread base (0x005e1690) (flags) ret 4: the object starts 0x1c
//   bytes before ECX; ~CHelperThread (0x5c44a0) on the base, the member at
//   object + 0x44 destroyed (0x5befd0), ~CThread (0x60dff0) on the base,
//   operator delete on the object when flags & 1. EAX = the object.
// CLobbySession::AdjustConnectionTimeout (0x005cba60) (timeout) ret 4: under the
//   session's lock (Win32::CLock on +0x4c, a local; unlocked on unwind too),
//   unless IsConnectionLost (0x5cb7d0), the timeout handed to the protocol
//   (+0x54: AdjustPlayerTimeout 0x6091c0 (+0x58, timeout)). EAX: ~CLock's.
// CPlayer::CPlayer() (0x005d9e20) and CPlayer(id) (0x005d9ec0) ret 4: id
//   (+4; 0 for the first), +8 = 0, two empty strings (+0xc, +0x1c), the
//   address record (+0x2c: 0x5ec9f0 (0, 0); the strings are destroyed on
//   unwind), +0x50 = 0, the vtable 0x65d230. EAX = this. The strings'
//   allocator bytes: CPlayer(id) takes them from its argument's slot (the
//   id's low byte, replicated); CPlayer() from an uninitialized local of its
//   frame (not reproducible: ours are 0, docs/reimplementation_notes.md;
//   the in-process test and the emulator spec leave out bytes +0xc and
//   +0x1c).
// CGroup::InsertVector9c (0x005db790) (value) ret 4: the index from the
//   vector at +0x9c's base_find_with_index (vtable slot 3: value, 3, &index)
//   when it has entries (+0xb0), else 0; then insert-at (0x5e04e0: index,
//   value) on the vector. EAX: the insert's.
// CChatMessage::operator== (0x005dc460) (other) ret 4: dwords +4 and +8
//   equal and the strings at +0xc equal (compare of min(length) bytes of
//   both buffers, the other's null buffer read as "", then the lengths).
//   EAX 1 or 0.
// CLobbyClient::NewSession (0x005dcbd0): the old session (+4) deleted
//   (its vtable slot 1 with 1), +4 = 0, bytes +0xb1 and +0xb0 = 0; a new
//   CLobbySession (operator new 0x24c, constructor 0x5c4930, the block freed
//   when the constructor throws); none: Win32::ThrowOutOfMemory ("lpSession",
//   lobbyclient.cpp, 2730). Then its SetVector60 (0x5c5040) with +8. EAX:
//   SetVector60's (no caller reads it).

#include "game/framework/virtuals.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall LobbyClient_CHelperThread_Destroy(framework::ThreadThis<lobby::CHelperThread>* self,
                                                           void*);  // game/net/lobby_helper_thread_lifetime.cpp
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);  // game/framework/win32_thread_destructors.cpp
void __fastcall Lobby_CLobbyProtocol_AdjustPlayerTimeout(
    lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key, std::uint32_t timeout);  // game/net/protocol_lifetime.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
lobby::LobbySession* __fastcall LobbyClient_CLobbySession_Construct(lobby::LobbySession* self,
                                                                    void* edx);  // game/net/lobby_session_construct.cpp (naked)
}  // namespace s3re::game
namespace s3re::msvc6 {

}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    const s3re::game::lobby::Player* value);  // watcom/lobby_vector_members.cpp
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void*,
                                                      const s3re::watcom::VectorBase* other);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbyClient;
using lobby::LobbySession;
using lobby::Player;

s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetLobbyServerList_Construct(s3re::game::framework::CLMGeneric* self, void* edx);
lobby::CHelperThread* __fastcall LobbyClient_CHelperThread_DeletingDestructor(framework::ThreadThis<lobby::CHelperThread>* self, void* edx, std::uint32_t flags);
void __fastcall LobbyClient_CLobbySession_AdjustConnectionTimeout(game::lobby::LobbySession* self, void* edx, std::uint32_t timeout);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Construct(s3re::game::lobby::Player* self, void* edx);
lobby::Player* __fastcall LobbyClient_CPlayer_ConstructWithId(s3re::game::lobby::Player* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall LobbyClient_CGroup_InsertVector9c(lobby::Group* self, void* edx, lobby::Player* value);
std::uint32_t __fastcall LobbyClient_CChatMessage_Equal(lobby::ChatMessage* self, void* edx, const s3re::game::lobby::ChatMessage* other);
void __fastcall LobbyClient_CLobbyClient_NewSession(lobby::LobbyClient* self, void* edx);

namespace {

constexpr std::uint32_t kGetLobbyServerListId = 5;
constexpr std::uintptr_t kHelperThreadDestroy = 0x005c44a0;  // CHelperThread::~CHelperThread
constexpr std::uintptr_t kMember44Destroy = 0x005befd0;      // destructor of the member at +0x44
constexpr std::uintptr_t kThreadDestroy = 0x0060dff0;        // Win32::CThread::~CThread
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;
constexpr std::uintptr_t kConnectionSend = 0x006091c0;       // CLobbyProtocol::AdjustPlayerTimeout
constexpr std::uintptr_t kAddressConstruct = 0x005ec9f0;     // Lobby::CAddress (a, b)
constexpr std::uintptr_t kVectorInsertAt = 0x005e04e0;       // the vector's insert-at (index, value)
constexpr std::uint32_t kSlotFindWithIndex = 3;
constexpr std::uint32_t kFindInsertPoint = 3;                // base_find_with_index's mode (as passed)
constexpr std::uint32_t kGroupVector9c = 0x9c;
constexpr std::uint32_t kGroupVector9cCount = 0xb0;
constexpr std::uintptr_t kSessionConstruct = 0x005c4930;     // CLobbySession::CLobbySession
constexpr std::uint32_t kSessionBytes = sizeof(lobby::LobbySession);  // 0x24c
constexpr std::uintptr_t kSessionSetVector60 = 0x005c5040;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (never returns)
constexpr std::uint32_t kNewSessionLine = 2730;
constexpr std::uint32_t kSlotDeletingDestructor = 1;
constexpr std::uint32_t kDeleteFlag = 1;

void EmptyString(msvc6::String& s, std::uint8_t allocator) {
    s.allocator = allocator;
    s.ptr = nullptr;
    s.len = 0;
    s.res = 0;
}

// The constructors' body after the id: the strings, the address record
// (strings destroyed when it throws), +0x50. (The original stores the vtable
// last; the real class's constructor stores it first, docs/
// virtual_classes_plan.md.)
void BuildPlayer(Player* player, std::uint32_t id, std::uint8_t allocator) {
    player->id = id;
    player->clan = 0;
    EmptyString(player->name, allocator);
    EmptyString(player->text1c, allocator);
    S3RE_TRY {
        player->address->Construct(0, 0);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(&player->text1c, nullptr);
            msvc6::String_Destroy(&player->name, nullptr);
        }
    } S3RE_END;
    player->unk50 = 0;
}

// new CLobbySession, freed when its constructor throws.
lobby::LobbySession* NewSession() {
    auto* const block = static_cast<lobby::LobbySession*>(msvc6::GameOperatorNew(kSessionBytes));
    if (block == nullptr) {
        return nullptr;
    }
    lobby::LobbySession* session = nullptr;
    S3RE_TRY {
        session = S3RE_CALL(kSessionConstruct, LobbyClient_CLobbySession_Construct)(block, nullptr);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return session;
}

}  // namespace

S3RE_HOOK(0x005e16f0, Lobby_CLMGetLobbyServerList_Construct, decltype(&Lobby_CLMGetLobbyServerList_Construct), Original_Lobby_CLMGetLobbyServerList_Construct,
          Lobby_CLMGetLobbyServerList_Construct);

// Purpose: constructor of the lobby message that asks for the list of
// lobby servers.
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetLobbyServerList_Construct(framework::CLMGeneric* self, void* /*edx*/) {
    return ::new (self) lobby::CLMGetLobbyServerList();
}

lobby::CLMGetLobbyServerList::CLMGetLobbyServerList() : CLMGeneric(kGetLobbyServerListId) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGetLobbyServerList);
}

S3RE_HOOK(0x005e1690, LobbyClient_CHelperThread_DeletingDestructor, decltype(&LobbyClient_CHelperThread_DeletingDestructor),
          Original_LobbyClient_CHelperThread_DeletingDestructor, LobbyClient_CHelperThread_DeletingDestructor);

// Purpose: deletes the lobby client's helper thread object (called through
// its thread base).
lobby::CHelperThread* __fastcall LobbyClient_CHelperThread_DeletingDestructor(framework::ThreadThis<lobby::CHelperThread>* self, void* /*edx*/,
                                                                             std::uint32_t flags) {
    lobby::CHelperThread* const object = framework::ObjectFromThread(self);
    S3RE_CALL(kHelperThreadDestroy, LobbyClient_CHelperThread_Destroy)(self, nullptr);
    S3RE_CALL(kMember44Destroy, Win32_CObject_Destroy)(framework::QueueOverridePlace(object), nullptr);
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return object;
}

S3RE_HOOK(0x005cba60, LobbyClient_CLobbySession_AdjustConnectionTimeout,decltype(&LobbyClient_CLobbySession_AdjustConnectionTimeout), Original_LobbyClient_CLobbySession_AdjustConnectionTimeout,
          LobbyClient_CLobbySession_AdjustConnectionTimeout);

// Purpose: changes the connection timeout of the lobby server (the lobby
// manager sets 60 seconds or 10 minutes), unless the connection is lost (CLobbyClient::Forward_5cba60 0x5dd730).
void __fastcall LobbyClient_CLobbySession_AdjustConnectionTimeout(game::lobby::LobbySession* self, void* /*edx*/, std::uint32_t timeout) {
    LobbySession* const session = self;
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(session->lock);
    S3RE_TRY {
        if (static_cast<std::uint8_t>(
                self->IsConnectionLost()) == 0) {
            S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_AdjustPlayerTimeout)(
                session->connection, nullptr, session->server,
                timeout);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

S3RE_HOOK(0x005d9e20, LobbyClient_CPlayer_Construct, decltype(&LobbyClient_CPlayer_Construct), Original_LobbyClient_CPlayer_Construct,
          LobbyClient_CPlayer_Construct);

// Purpose: constructor of an empty lobby player record.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Construct(s3re::game::lobby::Player* self, void* /*edx*/) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [self] { ::new (self) Player(); });
    return self;
}

lobby::Player::Player() {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCPlayer);
    BuildPlayer(this, 0, 0);  // allocator bytes: see the header
}

S3RE_HOOK(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId, decltype(&LobbyClient_CPlayer_ConstructWithId), Original_LobbyClient_CPlayer_ConstructWithId,
          LobbyClient_CPlayer_ConstructWithId);

// Purpose: constructor of a lobby player record for a player id.
lobby::Player* __fastcall LobbyClient_CPlayer_ConstructWithId(s3re::game::lobby::Player* self, void* /*edx*/, std::uint32_t id) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [self, id] { ::new (self) Player(id); });
    return self;
}

lobby::Player::Player(std::uint32_t id) {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCPlayer);
    BuildPlayer(this, id, static_cast<std::uint8_t>(id));  // allocator bytes: the id's slot
}

S3RE_HOOK(0x005db790, LobbyClient_CGroup_InsertVector9c, decltype(&LobbyClient_CGroup_InsertVector9c), Original_LobbyClient_CGroup_InsertVector9c,
          LobbyClient_CGroup_InsertVector9c);

// Purpose: inserts a value into the group's sorted vector at +0x9c at its
// place (probably the group's member list).
std::uint32_t __fastcall LobbyClient_CGroup_InsertVector9c(lobby::Group* self, void* /*edx*/, lobby::Player* value) {
    watcom::VectorBase* const vector = &self->players;
    std::int32_t index = 0;
    if (self->players.length != 0) {
        vector->Find(value, kFindInsertPoint, &index);
    }
    return S3RE_CALL(kVectorInsertAt, watcom::LobbyPlayerVector_InsertAt)(
        vector, nullptr, static_cast<std::uint32_t>(index), value);
}

S3RE_HOOK(0x005dc460, LobbyClient_CChatMessage_Equal, decltype(&LobbyClient_CChatMessage_Equal), Original_LobbyClient_CChatMessage_Equal,
          LobbyClient_CChatMessage_Equal);

// Purpose: whether two lobby chat messages are the same (sender, kind and
// text).
std::uint32_t __fastcall LobbyClient_CChatMessage_Equal(lobby::ChatMessage* self, void* /*edx*/, const s3re::game::lobby::ChatMessage* other) {
    const auto* const a = self;
    const auto* const b = other;
    if (a->unk04 != b->unk04 || a->unk08 != b->unk08) {
        return 0;
    }
    const char* const bText = b->text.ptr != nullptr ? b->text.ptr : g_stringNullBuffer.get();
    const std::uint32_t n = a->text.len < b->text.len ? a->text.len : b->text.len;
    if (n != 0 && std::memcmp(a->text.ptr, bText, n) != 0) {
        return 0;
    }
    return a->text.len == b->text.len ? 1 : 0;
}

S3RE_HOOK(0x005dcbd0, LobbyClient_CLobbyClient_NewSession,decltype(&LobbyClient_CLobbyClient_NewSession), Original_LobbyClient_CLobbyClient_NewSession,
          LobbyClient_CLobbyClient_NewSession);

// Purpose: replaces the lobby client's session by a fresh one (before a
// login), handing it the client's saved vector.
void __fastcall LobbyClient_CLobbyClient_NewSession(lobby::LobbyClient* self, void* /*edx*/) {
    LobbyClient* const client = self;
    if (client->session != 0) {
        delete client->session;
    }
    client->session = 0;
    client->unkB1 = 0;
    client->loggedIn = 0;
    client->session = NewSession();
    if (client->session == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpSession.c_str(), texts::kLobbyClientSourceFile.c_str(), kNewSessionLine);
    }
    client->session->SetVector60(client->indexServerAddresses.Plain());
}

}  // namespace s3re::game
