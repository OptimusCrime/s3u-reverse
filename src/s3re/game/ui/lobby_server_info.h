#pragma once

// CLobbyDialog::ShowServerInfo 0x448d20 (lobby_dialog_server_info.cpp) and
// its arguments, called from the dialog's update (lobby_dialog_on_idle.cpp).

#include "game/net/lobby_client_layout.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct CLobbyDialog;
}  // namespace s3re::game

namespace s3re::game::ui {

#pragma pack(push, 1)
struct ServerInfoArgs {
    std::uint32_t received;  // a bool (low byte)
    std::uint32_t showMotd;  // a bool (low byte)
    const msvc6::String* title;
    watcom::VectorBase lines;  // WCValOrderedVector<string>, by value: the callee destroys it
    std::int32_t stats[6];
    game::lobby::ImageDescription banner;  // by value too
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(ServerInfoArgs) == 0x58);
static_assert(sizeof(void*) != 4 || offsetof(ServerInfoArgs, banner) == 0x34 + 0xc);

std::uint32_t __fastcall CLobbyDialog_ShowServerInfo(CLobbyDialog* self, void* edx, ServerInfoArgs args);

}  // namespace s3re::game::ui
