#pragma once

// A game text in a message box, as the menu dialogs' handlers show it
// (Dirk\LobbyDialogs.cpp, Dirk\netdialogs.cpp).

#include "game/graphics/gfx_layout.h"
#include "game/ui/menus_layout.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::ui::message {

constexpr std::uint32_t kAnyRace = 0xffffffffu;  // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

// The game text `textId` in a message box with `buttons`; the button chosen.
inline std::uint32_t ShowTextMessage(gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, std::uint32_t textId,
                                     std::uint32_t buttons = kMessageBoxOk) {
    const char* const text = graphics->TextAddress(textId, kAnyRace);
    const msvc6::String message = text != nullptr ? msvc6::String(text) : msvc6::String();
    return drawThread->ShowMessageBox(&message, buttons);
}

}  // namespace s3re::game::ui::message
