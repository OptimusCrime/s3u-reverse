#pragma once

// Shared pieces for the lobby manager and lobby dialog members of r20-part2
// (Menus::priv::CLobbyManager, Dirk\LobbyManager.cpp; CLobbyDialog,
// Dirk\LobbyDialogs.cpp): the manager's field offsets (as in
// lobby_manager_members.cpp's header), thiscall helpers, the inlined
// "empty string" constructions and, for the tests (test/scene.h), a
// recorder for the strings and groups the code hands to faked callees.

#include "game/strings.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui::lobby {

using msvc6::String;
using Dword = std::uint32_t;

// The lobby client's records (namespace s3re::game::lobby).
using game::lobby::ChatMessage;
using game::lobby::Group;
using game::lobby::GroupRecord;
using game::lobby::LobbyClient;
using game::lobby::Player;
using game::lobby::PrivateChat;
using game::lobby::StatusMessage;

// Menus::priv::CLobbyManager fields (layout: lobby_manager_members.cpp).
namespace manager {
constexpr std::uint32_t kClient = 0x4;  // LobbyClient::CLobbyClient*
constexpr std::uint32_t kSuspended = 0x8;
constexpr std::uint32_t kState = 0xc;
constexpr std::uint32_t kChatGroup = 0x490;  // CGroup (states 2, 3)
constexpr std::uint32_t kGameGroup = 0x6e8;  // CGroup (state 5)
}  // namespace manager

constexpr std::uint32_t kGroupBytes = 0x11c;      // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kEntryBytes = 0x48;       // sizeof(Lobby::CGroupEntry)
constexpr std::uint32_t kEntryHost = 0x14;        // CGroupEntry's host string
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined copies

namespace fn {}  // namespace fn

// CGroup(id, false, name, text, 0, CGroupEntry(), 0, 0) with the entry in
// the caller's frame. What the constructors leave unset is 0 in ours and a
// frame leftover in the original.
inline const Group* BuildGroup(Group* group, GroupRecord* entry, Dword id, const String* name, const String* text) {
    std::memset(entry, 0, sizeof(*entry));
    const GroupRecord* const built = entry->ConstructEntry();
    return ::new (group) lobby::Group(id, 0, name, text, 0, built, nullptr, 0);
}

}  // namespace s3re::game::ui::lobby
