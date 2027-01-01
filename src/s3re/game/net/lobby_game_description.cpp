// The lobby message that describes a game on offer (Dirk\LobbyManager.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kGameDescriptionId = 0;
constexpr std::int32_t kNameCursor = 12;  // behind the three dwords

}  // namespace

// Builds the message from the game's name and three values, probably when a game is announced in the lobby.
lobby::CLMGameDescription::CLMGameDescription(const std::string* name, std::uint32_t a, std::uint32_t b,
                                              std::uint32_t c)
    : CLMGeneric(kGameDescriptionId) {
    WriteDword(a);
    WriteDword(b);
    WriteDword(c & 0xff);
    WriteString(name);
}

lobby::CLMGameDescription::CLMGameDescription(const void* data, std::uint32_t size) : CLMGeneric(data, size, 0) {}

// Reads the name of the game a received game description message describes.
std::string lobby::CLMGameDescription::GetName() {
    std::int32_t cursor = kNameCursor;
    return ReadString(&cursor);
}

S3RE_METHOD(0x004504e0, lobby::CLMGameDescription::CLMGameDescription);
S3RE_METHOD(0x00450560, lobby::CLMGameDescription::CLMGameDescription);
S3RE_METHOD(0x00450590, lobby::CLMGameDescription::GetName);

}  // namespace s3re::game
