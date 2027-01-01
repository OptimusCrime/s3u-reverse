// The answer to a message of an unknown kind (Dirk\protocol.cpp).

#include "game/framework/win32_exceptions.h"
#include "game/net/lobby_invalid_message.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::int32_t kLineInvalid = 821;

}  // namespace

// Logs the message's id and throws the lobby's data error.
void Lobby_CLMMessageHandler_OnInvalidMessage(void* /*self*/, const void* /*block*/, framework::CLMGeneric* message) {
    const std::uint32_t id = message->GetId() & 0xFF;
    DebugLog(texts::kInvalidMessage, id);
    const std::string file = texts::kProtocolFile.c_str();
    const std::string expression = texts::kFalse.c_str();
    Lobby_ThrowDataError(&expression, &file, kLineInvalid);
}

S3RE_FUNCTION(0x00603c20, Lobby_CLMMessageHandler_OnInvalidMessage);

}  // namespace s3re::game
