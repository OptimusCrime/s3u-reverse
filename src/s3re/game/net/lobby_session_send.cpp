// CLobbySession members that send one lobby message under the session's
// lock (Dirk\lobbyclient.cpp; layout lobby::LobbySession in
// lobby_client_layout.h). All thiscall; names are ours. Each one:
// Win32::CLock (0x60da00) on the critical section +0x4c (a local); unless
// IsConnectionLost (0x5cb7d0, AL), a message built in a 0x14-byte local
// (its constructor's EAX, the message, is what is sent) is handed to the
// connection (+0x54: 0x606ff0 (+0x58, message, 0)) and destroyed (Lobby::
// CLMGeneric::~CLMGeneric 0x602190 on the local); then ~CLock (0x60da20).
// EAX: ~CLock's. Unwinding: a throw while sending destroys the message, any
// throw the lock (as the original's two unwind states do). Ids are read
// with Folded_GetMember4 (0x618250: the object's +4).
//
// UpdateGroup (0x005caa90) (group, a2..a10) ret 0x28: Lobby::CLMUpdateGroup
//   (0x5ea320) (id of group, a2..a10).
// RemoveGroup (0x005caf60) (group, parent) ret 8: Lobby::
//   CLMRemoveGroupFromGroup (0x5e4900) (id of group, id of parent); the
//   parent's id is read first.
// SendGameStatus (0x005cb000) (group, a2..a6) ret 0x18: Lobby::CLMGameStatus
//   (0x5ec280) (id of group, a2..a6).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
// game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2, const msvc6::String* text3, std::uint32_t c, std::uint32_t d, const lobby::GroupRecord* group, const void* data, std::uint32_t size);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const msvc6::String* text, watcom::VectorBase* players, std::uint32_t b, std::uint32_t c, std::uint32_t d);
}  // namespace s3re::game

namespace s3re::game {
// game/net/lobby_messages.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2, const msvc6::String* text3, std::uint32_t c, std::uint32_t d, const lobby::GroupRecord* group, const void* data, std::uint32_t size);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const msvc6::String* text, watcom::VectorBase* players, std::uint32_t b, std::uint32_t c, std::uint32_t d);

using lobby::LobbySession;

using Send2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Send6Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);
using Send10Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                            std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                            std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10);

void __fastcall LobbyClient_CLobbySession_UpdateGroup(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                              std::uint32_t a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4,
                                                              const s3re::msvc6::String* a5, std::uint32_t a6, std::uint32_t a7,
                                                              const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10);
void __fastcall LobbyClient_CLobbySession_RemoveGroup(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                              const s3re::game::lobby::Group* parent);
void __fastcall LobbyClient_CLobbySession_SendGameStatus(lobby::LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                                 const msvc6::String* a2, s3re::watcom::VectorBase* a3,
                                                                 std::uint32_t a4, std::uint32_t a5,
                                                                 std::uint32_t a6);

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kGetId = 0x00618250;             // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (arg, message, 0)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGroupConstruct = S3RE_CODE(0x005ea320, Lobby_CLMUpdateGroup_Construct);  // Lobby::CLMUpdateGroup (10 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kRemoveGroupConstruct = S3RE_CODE(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct);  // Lobby::CLMRemoveGroupFromGroup (2)
S3RE_CODE_CONSTANT std::uintptr_t kGameStatusConstruct = S3RE_CODE(0x005ec280, Lobby_CLMGameStatus_Construct);   // Lobby::CLMGameStatus (6)

// The message handed to the connection; destroyed when that throws.
void SendBuilt(LobbySession* session, framework::CLMGeneric* message, framework::CLMGeneric* built) {
    S3RE_TRY {
        session->connection
            ->SendProtocolMessage(session->server, built, 0);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message->Destroy();
        }
    } S3RE_END;
    message->Destroy();
}

// `build` constructs the message (the groups' ids are read there, after the
// connection test, as in the original).
template <typename Build>
void SendIfConnected(LobbySession* session, framework::CLock* lock, Build build) {
    S3RE_TRY {
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) == 0) {
            msvc6::ObjectBytes<framework::CLMGeneric> message;
            SendBuilt(session, message.get(), build(message.get()));
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock->Unlock();
        }
    } S3RE_END;
}

template <typename Build>
void SendLocked(LobbySession* session, Build build) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(session->lock);
    SendIfConnected(session, &lock, build);
    lock.Unlock();
}

}  // namespace

S3RE_HOOK(0x005caa90, LobbyClient_CLobbySession_UpdateGroup,decltype(&LobbyClient_CLobbySession_UpdateGroup), Original_LobbyClient_CLobbySession_UpdateGroup,
          LobbyClient_CLobbySession_UpdateGroup);

// Purpose: sends the lobby server a group's changed settings.
void __fastcall LobbyClient_CLobbySession_UpdateGroup(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                              std::uint32_t a2, const s3re::msvc6::String* a3, const s3re::msvc6::String* a4,
                                                              const s3re::msvc6::String* a5, std::uint32_t a6, std::uint32_t a7,
                                                              const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        return S3RE_CALL(0x005ea320, Lobby_CLMUpdateGroup_Construct)(message, nullptr, group->GetId(), a2, a3, a4, a5,
                                                                     a6, a7, a8, a9, a10);
    });
}

S3RE_HOOK(0x005caf60, LobbyClient_CLobbySession_RemoveGroup,decltype(&LobbyClient_CLobbySession_RemoveGroup), Original_LobbyClient_CLobbySession_RemoveGroup,
          LobbyClient_CLobbySession_RemoveGroup);

// Purpose: asks the lobby server to remove a group from its parent group.
void __fastcall LobbyClient_CLobbySession_RemoveGroup(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                              const s3re::game::lobby::Group* parent) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        const std::uint32_t parentId = parent->GetId();
        return S3RE_CALL(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct)(message, nullptr, group->GetId(),
                                                                              parentId);
    });
}

S3RE_HOOK(0x005cb000, LobbyClient_CLobbySession_SendGameStatus,decltype(&LobbyClient_CLobbySession_SendGameStatus),
          Original_LobbyClient_CLobbySession_SendGameStatus, LobbyClient_CLobbySession_SendGameStatus);

// Purpose: sends the lobby server the status of a game group.
void __fastcall LobbyClient_CLobbySession_SendGameStatus(lobby::LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                                 const msvc6::String* a2, s3re::watcom::VectorBase* a3,
                                                                 std::uint32_t a4, std::uint32_t a5,
                                                                 std::uint32_t a6) {
    SendLocked(self, [&](framework::CLMGeneric* message) {
        return S3RE_CALL(0x005ec280, Lobby_CLMGameStatus_Construct)(message, nullptr, group->GetId(), a2, a3, a4, a5,
                                                                    a6);
    });
}

}  // namespace s3re::game
