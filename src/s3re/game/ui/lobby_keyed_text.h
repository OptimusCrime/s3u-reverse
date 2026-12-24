#pragma once

// An entry of the lobby manager's entry list as it is inserted: the key and
// a copy of its text (constructor 0x458060, lobby_manager_members.cpp).

#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::ui {

struct LobbyKeyedText {
    std::uint32_t key;
    msvc6::String text;
};
static_assert(sizeof(void*) != 4 || sizeof(LobbyKeyedText) == 0x14);

LobbyKeyedText* __fastcall LobbyKeyedText_Construct(LobbyKeyedText* self, void* edx, const std::uint32_t* key,
                                                    const msvc6::String* text);

}  // namespace s3re::game::ui
