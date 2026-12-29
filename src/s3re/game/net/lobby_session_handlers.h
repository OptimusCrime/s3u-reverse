#pragma once

// Shared parts of the lobby session's members and message handlers
// (Dirk\lobbyclient.cpp). Each handler gets the sender's address and the
// message.

#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "system/compiler.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::game {
void Lobby_ThrowDataError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);
void Lobby_ThrowSyncError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);
}  // namespace s3re::game
namespace s3re::game::ui {
msvc6::String* Lobby_ToUpperCopy(const msvc6::String* self,
                                 msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::watcom {
std::uint32_t LobbyGroupVector_FixIndex(VectorBase* self, std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t StatusList_Append(WCValSList<game::lobby::StatusMessage>* self,
                                game::lobby::StatusMessage* value);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game::lobby_handlers {

using lobby::LobbySession;
using msvc6::String;
using watcom::VectorBase;

// A failed ASSERT of Dirk\lobbyclient.cpp: the message is wrong ...
[[noreturn]] inline void FailWithDataError(const GameText& condition, std::int32_t line) {
    const String text(condition.c_str());
    const String file(texts::kLobbyClientSourceFile.c_str());
    Lobby_ThrowDataError(&text, &file, line);
    S3RE_UNREACHABLE();
}
// ... or doesn't fit what the client knows.
[[noreturn]] inline void FailWithSyncError(const GameText& condition, std::int32_t line) {
    const String text(condition.c_str());
    const String file(texts::kLobbyClientSourceFile.c_str());
    Lobby_ThrowSyncError(&text, &file, line);
    S3RE_UNREACHABLE();
}

inline LobbySession* SessionOf(lobby::CLMMessageHandler* handler) { return handler->Session(); }

inline void AssertFromServer(const LobbySession* session, const lobby::SocketAddress* sender, std::int32_t line) {
    if (sender != session->server) {
        FailWithDataError(texts::kLpFromIsServer, line);
    }
}

// The element equal to `key` (the lobby's records compare by their ids), or
// null.
template <class Vector, class T>
T* FindSame(Vector& vector, const T& key) {
    std::int32_t index = 0;
    if (vector.length == 0 || vector.Find(&key, watcom::FindMode::Any, &index) == 0) {
        return nullptr;
    }
    return vector.data + index;
}

inline lobby::Group* FindGroup(LobbySession* session, std::uint32_t id) {
    lobby::Group key;
    key.id = id;
    return FindSame(session->groups, key);
}
inline lobby::Group* FindGroup(LobbySession* session, std::uint32_t id, std::int32_t line) {
    lobby::Group* const group = FindGroup(session, id);
    if (group == nullptr) {
        FailWithSyncError(texts::kIndexFound, line);
    }
    return group;
}

// The private chat with a player, or null.
inline lobby::PrivateChat* FindPrivateChat(LobbySession* session, std::uint32_t partner) {
    return FindSame(session->privateChats, lobby::PrivateChat(partner));
}

// Group `index`; outside the list the first or last one, in an empty list a
// new empty group.
inline lobby::Group* GroupAt(LobbySession* session, std::uint32_t index) {
    return &session->groups.data[watcom::LobbyGroupVector_FixIndex(session->groups.Plain(), index)];
}

inline void AppendStatus(LobbySession* session, std::uint32_t kind, std::uint32_t value, std::uint32_t id) {
    lobby::StatusMessage status{kind, value, id};
    watcom::StatusList_Append(&session->statusList, &status);
}

inline String UpperCase(const String& text) {
    String upper;
    ui::Lobby_ToUpperCopy(&text, &upper);
    return upper;
}

// Without the spaces at its start and end.
inline void TrimSpaces(String& text) {
    while (*text.At(0) == ' ') {
        text = Substring(text, 1);
    }
    while (*text.At(text.len - 1) == ' ') {
        text = Substring(text, 0, text.len - 1);
    }
}

}  // namespace s3re::game::lobby_handlers
