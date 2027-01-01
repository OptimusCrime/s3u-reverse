// One line of the lobby's chat (Dirk\lobbyclient.cpp).

#include "game/net/lobby_client_layout.h"
#include "registration.h"

#include <string>

namespace s3re::game {

S3RE_METHOD(0x005dc1e0, lobby::ChatMessage::ChatMessage);
S3RE_METHOD(0x005dc210, lobby::ChatMessage::ChatMessage);
S3RE_METHOD(0x005dc350, lobby::ChatMessage::~ChatMessage);

lobby::ChatMessage::ChatMessage(std::uint32_t group_id_, std::uint32_t player_id_, const std::string* text_,
                                std::uint32_t flags_)
    : group_id(group_id_), player_id(player_id_), text(*text_), flags(flags_) {}

}  // namespace s3re::game
