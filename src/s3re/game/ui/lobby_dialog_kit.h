#pragma once

// What the handlers of the lobby's pages (lobby_dialog_*.cpp) share.

#include "game/framework/critical_section.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::ui::lobby_pages {

constexpr std::uint32_t kNone = 0xffffffffu;  // no line, no player, no private chat

// ShowMessageBox's buttons and answers.
constexpr std::uint32_t kBoxOk = 1;
constexpr std::uint32_t kBoxCancel = 2;  // probably
constexpr std::uint32_t kBoxYesNo = 3;   // probably
constexpr std::uint32_t kAnswerYes = 1;

inline const char* TextOf(const CLobbyDialog& dialog, std::uint32_t id) {
    return dialog.graphics->TextAddress(id, 0xffffffffu);
}

inline msvc6::String TextOf(CEditControl& edit) {
    msvc6::String text;
    edit.GetText(&text);
    return text;
}

inline std::uint32_t ShowMessage(CLobbyDialog& dialog, const msvc6::String& text, std::uint32_t buttons = kBoxOk) {
    return dialog.menu_thread->ShowMessageBox(&text, buttons);
}

// The position of the element equal to `wanted`, -1: there is none.
template <typename List, typename Element>
std::int32_t IndexIn(List& list, const Element& wanted) {
    std::int32_t index = 0;
    return list.length != 0 && list.Find(&wanted, watcom::FindMode::Any, &index) != 0 ? index : -1;
}

inline std::int32_t PlayerIndex(CLobbyDialog& dialog, std::uint32_t id) {
    return IndexIn(dialog.players, game::lobby::Player(id));
}

}  // namespace s3re::game::ui::lobby_pages
