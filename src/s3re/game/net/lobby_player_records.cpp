// A player in the lobby, and the lobby client's exception (Dirk\lobbyclient.cpp).

#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kDescribeBytes = 0x400;

}  // namespace

S3RE_METHOD(0x005d9e20, lobby::Player::Player);
S3RE_METHOD(0x005d9ec0, lobby::Player::Player);
S3RE_METHOD(0x005d9f40, lobby::Player::Player);
S3RE_METHOD(0x005da0a0, lobby::Player::Player);
S3RE_METHOD(0x005da200, lobby::Player::~Player);
S3RE_METHOD(0x005da500, lobby::Player::operator=);

// An empty player of the lobby.
lobby::Player::Player() = default;

// A player with only an id (to look for one).
lobby::Player::Player(std::uint32_t id_) : id(id_) {}

// A player from the server's data.
lobby::Player::Player(std::uint32_t id_, std::uint32_t clan_, const std::string* name_, const std::string* text,
                      const SocketAddress& address_, std::uint32_t unk50_)
    : id(id_), clan(clan_), name(*name_), text1c(*text), address(address_), unk50(unk50_) {}

S3RE_METHOD(0x005d9a30, lobby::CLobbyClientError::CLobbyClientError);

// Constructor of the lobby client's exception (a runtime error with a code).
lobby::CLobbyClientError::CLobbyClientError(const std::string& text, std::uint32_t code_)
    : CRunTimeError(text), code(code_) {}

S3RE_METHOD(0x005d9cc0, lobby::CLobbyClientError::Describe);

// The error's message, "Lobby Client error #<code> occurred at <text>".
std::string lobby::CLobbyClientError::Describe() const {
    char buffer[kDescribeBytes];
    msvc6::Sprintf(buffer, texts::kLobbyClientErrorFormat.c_str(), code, message.c_str());
    return buffer;
}

}  // namespace s3re::game
