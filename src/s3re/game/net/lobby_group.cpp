// A chat room or a game of the lobby, with its players and the groups inside it (Dirk\lobbyclient.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

using lobby::Group;

namespace {

// the full constructor fills the memory block (a flag; raw-ok)
constexpr std::uint32_t kFlagAppendBlock = 0x40000;

}  // namespace

S3RE_METHOD(0x005da750, lobby::Group::Group);
S3RE_METHOD(0x005da8a0, lobby::Group::Group);
S3RE_METHOD(0x005daa50, lobby::Group::Group);
S3RE_METHOD(0x005dac50, lobby::Group::~Group);
S3RE_METHOD(0x005dadf0, lobby::Group::Clear);
S3RE_METHOD(0x005db260, lobby::Group::GetText);
S3RE_METHOD(0x005db590, lobby::Group::operator=);
S3RE_METHOD(0x005db7e0, lobby::Group::RemovePlayer);
S3RE_METHOD(0x005dd3d0, lobby::LobbyClient::GetGroups);

// An empty group.
lobby::Group::Group() = default;

// A group from the server's data (id, name, text, flags, its entry and an optional data block).
lobby::Group::Group(std::uint32_t id_, std::uint32_t joined_, const std::string* name_, const std::string* text,
                    std::uint32_t flags_, const GroupRecord* entry_, const void* data, std::uint32_t size)
    : id(id_),
      name(*name_),
      description(*text),
      joined(static_cast<std::uint8_t>(joined_)),
      flags(flags_),
      entry(*entry_) {
    if ((flags & kFlagAppendBlock) != 0) {
        user_data.AppendBytes(data, size);
    }
}

// Makes the group an empty one (when the lobby leaves or releases it).
void lobby::Group::Clear() { *this = Group(); }

// Removes a player from the group's player list (probably when the server reports that the player left the group).
void lobby::Group::RemovePlayer(lobby::Player* player) {
    if (const std::int32_t index = players.IndexOf(*player); index >= 0) {
        players.RemoveAt(index);
    }
}

// Returns a copy of the lobby's group list (empty without a session), probably for the lobby dialogs.
lobby::Groups lobby::LobbyClient::GetGroups() { return session != nullptr ? session->groups : Groups(); }

}  // namespace s3re::game
