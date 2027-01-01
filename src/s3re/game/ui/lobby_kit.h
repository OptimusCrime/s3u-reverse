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

constexpr std::uint32_t kAllChars = 0xffffffffu;

}  // namespace s3re::game::ui::lobby
