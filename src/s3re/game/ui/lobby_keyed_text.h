#pragma once

// An entry of the lobby manager's entry list as it is inserted: the key and
// a copy of its text (constructor 0x458060, lobby_manager_members.cpp).

#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::ui {

// The bytes of the dictionary's pair (WCValSkipListDict inserts copies of it).
struct LobbyKeyedText {
    std::uint32_t key;
    std::string text;
};
static_assert(sizeof(LobbyKeyedText) == sizeof(watcom::KeyValue<std::string>) &&
              offsetof(LobbyKeyedText, text) == offsetof(watcom::KeyValue<std::string>, value));

}  // namespace s3re::game::ui

namespace s3re::game {

ui::LobbyKeyedText* LobbyKeyedText_Construct(ui::LobbyKeyedText* self, const std::uint32_t* key,
                                             const std::string* text);

}  // namespace s3re::game
