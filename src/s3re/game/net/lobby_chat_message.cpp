// LobbyClient::CChatMessage (Dirk\lobbyclient.cpp; layout
// lobby::ChatMessage in lobby_client_layout.h): one line of the lobby's
// chat. The copy constructor and the destructor (0x5dc350) are the
// compiler's.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"

#include <string>

namespace s3re::game {

S3RE_METHOD(0x005dc1e0, lobby::ChatMessage::ChatMessage);
S3RE_METHOD(0x005dc210, lobby::ChatMessage::ChatMessage);
S3RE_METHOD(0x005dc350, lobby::ChatMessage::~ChatMessage);

lobby::ChatMessage::ChatMessage(std::uint32_t unk04_, std::uint32_t unk08_, const std::string* text_,
                                std::uint32_t unk1c_)
    : unk04(unk04_), unk08(unk08_), text(*text_), unk1c(unk1c_) {}

}  // namespace s3re::game
