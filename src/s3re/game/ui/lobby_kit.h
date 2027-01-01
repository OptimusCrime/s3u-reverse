#pragma once

// Shared pieces of the lobby manager and the lobby dialog.

#include "game/strings.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/net/lobby_client_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game::ui::lobby {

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

constexpr std::uint32_t kGroupBytes = 0x11c;  // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kEntryBytes = 0x48;   // sizeof(Lobby::CGroupEntry)
constexpr std::uint32_t kEntryHost = 0x14;    // CGroupEntry's host string
constexpr std::uint32_t kAllChars = 0xffffffffu;

namespace fn {}  // namespace fn

}  // namespace s3re::game::ui::lobby
