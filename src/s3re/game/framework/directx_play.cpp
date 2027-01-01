// The framework's record of a network player, DirectX::CPlayer (layout: framework_layout.h).

#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/texts.h"
#include "game/ui/upper_case.h"
#include "registration.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// As much of a player's data as the original had room for.
constexpr std::size_t kPlayerDataBytes = 0x400;

}  // namespace

S3RE_METHOD(0x005c0b50, framework::CPlayer::CPlayer);

// Purpose: an empty network player record.
framework::CPlayer::CPlayer() = default;

// 0x5c0bb0.
framework::CPlayer::CPlayer(std::uint32_t playerId, const std::string& playerName, const std::string& computerName)
    : id(playerId), name0c(playerName), name1c(computerName) {}

// 0x5c0d20.
framework::CPlayer::~CPlayer() noexcept(false) {
    if (id != 0) {
        framework::CPlayer::Clear();
    }
}

S3RE_METHOD(0x005c0ef0, framework::CPlayer::Clear);

// Purpose: forgets the player: its session, number and names.
void framework::CPlayer::Clear() {
    session = nullptr;
    id = 0;
    name1c.clear();
    name0c.clear();
}

S3RE_METHOD(0x005c0ee0, framework::CPlayer::SetSession);

// Purpose: sets the session the player belongs to.
void framework::CPlayer::SetSession(CGameNetSession* newSession) { session = newSession; }

// 0x5c0f20.
const std::string* framework::CPlayer::GetName() { return &name0c; }

S3RE_METHOD(0x005c0f30, framework::CPlayer::GetPlayerData);

// Purpose: what the player's computer wants the others to know of it.
std::vector<std::uint8_t> framework::CPlayer::GetPlayerData() {
    std::vector<std::uint8_t> data = session->Network().PlayerData(id);
    if (data.size() > kPlayerDataBytes) {
        ThrowNetworkError(NetworkError::kBufferTooSmall, texts::kDPGetPlayerData);
    }
    return data;
}

S3RE_METHOD(0x005c0f50, framework::CPlayer::SetPlayerData);

// Purpose: tells the other computers this player's data.
void framework::CPlayer::SetPlayerData(std::span<const std::uint8_t> data) {
    session->Network().SetPlayerData(id, data);
}

S3RE_METHOD(0x005c0f80, framework::CPlayer::operator==);

// Purpose: whether two records are the same player.
bool framework::CPlayer::operator==(const CPlayer& other) const { return id == other.id; }

namespace {

bool NameLess(const std::string& mine, const std::string& theirs) {
    return ui::UpperCase(mine) < ui::UpperCase(theirs);
}

}  // namespace

S3RE_METHOD(0x005c0fa0, framework::CPlayer::operator<);

// Purpose: the order of players in lists: by name, then by number.
bool framework::CPlayer::operator<(const CPlayer& other) const {
    return NameLess(name0c, other.name0c) || NameLess(name1c, other.name1c) || id < other.id;
}

}  // namespace s3re::game
