// The "user description" data behind an "update group" message's texts and
// group record: CLMUpdateGroup's (0x005eae00) and message 33's (0x005ebbb0)
// (Dirk\lobby.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_message_reader.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

struct Layout {
    ReadMessageTextFn texts[3];
    ReadMessageDwordFn size;
    std::uint32_t fixedBytes;  // everything before the data but the texts
    std::int32_t line;
};
constexpr Layout kUpdateGroup{
    {&Lobby_CLMUpdateGroup_GetText1, &Lobby_CLMUpdateGroup_GetText2, &Lobby_CLMUpdateGroup_GetText3},
    &Lobby_CLMUpdateGroup_GetCount,
    71,
    1603};
constexpr Layout kMessage33{{&Lobby_CLMMessage33_GetText1, &Lobby_CLMMessage33_GetText2, &Lobby_CLMMessage33_GetText3},
                            &Lobby_CLMMessage33_GetCount,
                            79,
                            1709};

const void* DataOf(framework::CLMGeneric* message, const Layout& layout) {
    std::uint32_t pos = layout.fixedBytes;
    for (const ReadMessageTextFn read : layout.texts) {
        msvc6::String text;
        pos += read(message, &text)->len;
    }
    const std::uint32_t size = layout.size(message);
    if (static_cast<std::int32_t>(message->GetSize()) < static_cast<std::int32_t>(pos + size)) {
        lobby_message::Fail(texts::kUserDescriptionFits, layout.line);
    }
    return size != 0 ? message->GetData()->CheckedAt(pos) : nullptr;
}

}  // namespace

// Purpose: the data a group's owner gave it, in a group update.
const void* Lobby_CLMUpdateGroup_GetUserDescriptionData(framework::CLMGeneric* message) {
    return DataOf(message, kUpdateGroup);
}

// Purpose: the same in the message's second form.
const void* Lobby_CLMMessage33_GetUserDescriptionData(framework::CLMGeneric* message) {
    return DataOf(message, kMessage33);
}

S3RE_FUNCTION(0x005eae00, Lobby_CLMUpdateGroup_GetUserDescriptionData);
S3RE_FUNCTION(0x005ebbb0, Lobby_CLMMessage33_GetUserDescriptionData);

}  // namespace s3re::game
