// The lobby message that describes a game on offer (Dirk\LobbyManager.cpp).

#include "game/net/lobby_game_description.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kGameDescriptionId = 0;
constexpr std::int32_t kNameCursor = 12;  // behind the three dwords

void AppendDword(framework::CLMGeneric* self, std::uint32_t value) { (self)->WriteDword(value); }

void AppendString(framework::CLMGeneric* self, const std::string* text) { (self)->WriteString(text); }

}  // namespace

// Builds the message from the game's name and three values, probably when a game is announced in the lobby.
lobby::CLMGameDescription::CLMGameDescription(const std::string* name, std::uint32_t a, std::uint32_t b,
                                              std::uint32_t c)
    : CLMGeneric(kGameDescriptionId) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c & 0xff);
    AppendString(this, name);
}

lobby::CLMGameDescription::CLMGameDescription(const void* data, std::uint32_t size) : CLMGeneric(data, size, 0) {}

// Reads the name of the game a received game description message describes.
std::string CLMGameDescription_GetName(s3re::game::framework::CLMGeneric* self) {
    std::int32_t cursor = kNameCursor;
    return self->ReadString(&cursor);
}

S3RE_METHOD(0x004504e0, lobby::CLMGameDescription::CLMGameDescription);
S3RE_METHOD(0x00450560, lobby::CLMGameDescription::CLMGameDescription);
S3RE_FUNCTION(0x00450590, CLMGameDescription_GetName);

}  // namespace s3re::game
