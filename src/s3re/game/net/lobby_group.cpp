// LobbyClient::CGroup (Dirk\lobbyclient.cpp; layout lobby::Group in
// lobby_client_layout.h): a chat room or a game of the lobby, with its
// players and the groups inside it. The copies (constructor 0x5daa50,
// assignment 0x5db590) and the destructor (0x5dac50) are the compiler's.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game {

using lobby::Group;
using msvc6::String;

namespace {

constexpr std::uint32_t kFlagAppendBlock = 0x40000;  // unk2c: the full constructor fills the memory block (a flag; raw-ok)

}  // namespace

S3RE_METHOD(0x005da750, lobby::Group::Group);
S3RE_METHOD(0x005da8a0, lobby::Group::Group);
S3RE_METHOD(0x005daa50, lobby::Group::Group);
S3RE_METHOD(0x005dac50, lobby::Group::~Group);
S3RE_METHOD(0x005dadf0, lobby::Group::Clear);
S3RE_METHOD(0x005db130, lobby::Group::GetName);
S3RE_METHOD(0x005db260, lobby::Group::GetText);
S3RE_METHOD(0x005db590, lobby::Group::operator=);
S3RE_METHOD(0x005db7e0, lobby::Group::RemovePlayer);
S3RE_METHOD(0x005dbe30, lobby::Group::AssignTextIds);
S3RE_METHOD(0x005dd3d0, lobby::LobbyClient::GetGroups);

// Purpose: an empty group.
lobby::Group::Group() = default;

// Purpose: a group from the server's data (id, name, text, flags, its entry
// and an optional data block).
lobby::Group::Group(std::uint32_t id_, std::uint32_t joined_, const String* name_, const String* text,
                    std::uint32_t flags_, const GroupRecord* entry_, const void* data, std::uint32_t size)
    : id(id_), name(*name_), description(*text), joined(static_cast<std::uint8_t>(joined_)), flags(flags_),
      entry(*entry_) {
    if ((flags & kFlagAppendBlock) != 0) {
        user_data.AppendBytes(data, size);
    }
}

// Purpose: makes the group an empty one (when the lobby leaves or releases
// it).
void lobby::Group::Clear() { *this = Group(); }

// Purpose: removes a player from the group's player list (probably when
// the server reports that the player left the group).
void lobby::Group::RemovePlayer(lobby::Player* player) {
    auto* const players = &this->players;
    std::int32_t index = 0;
    if (players->length == 0) {
        return;
    }
    if (players->Find(player, watcom::FindMode::Any, &index) == 0) {
        return;
    }
    lobby::Player* const elements = players->Elements();
    for (std::int32_t i = index; i < static_cast<std::int32_t>(players->length - 1); ++i) {
        elements[i].Assign(&elements[i + 1]);
    }
    lobby::Player* const last = &elements[players->length - 1];
    last->~Player();
    players->length -= 1;
    players->filled -= 1;
}

// Purpose: replaces the ids of the group's texts by a copy of another list.
std::uint32_t lobby::Group::AssignTextIds(const s3re::watcom::VectorBase* other) {
    text_ids = *watcom::VectorOf<watcom::WCValSortedVector<std::uint32_t>>(const_cast<watcom::VectorBase*>(other));
    return 0;
}

// Purpose: returns a copy of the lobby's group list (empty without a
// session), probably for the lobby dialogs.
s3re::game::lobby::GroupVector* lobby::LobbyClient::GetGroups(lobby::GroupVector* result) {
    using GroupList = watcom::WCValSortedVector<Group>;
    auto* const out = watcom::VectorOf<GroupList>(result);
    if (session == nullptr) {
        ::new (out) GroupList();
    } else {
        ::new (out) GroupList(*watcom::VectorOf<GroupList>(session->GetMember11c()));
    }
    return result;
}

// Purpose: a copy of the group's name.
String* lobby::Group::GetName(String* result) { return ::new (result) String(name); }

// Purpose: a copy of the group's description.
String* lobby::Group::GetText(String* result) { return ::new (result) String(description); }

// Purpose: a copy of a game player's name (the same code as GetText, which
// the linker folded: both strings are at +0x18; DirkPlayer::Name).
String* DirkPlayer_GetName(const DirkPlayer* self, String* result) { return ::new (result) String(self->text18); }

}  // namespace s3re::game
