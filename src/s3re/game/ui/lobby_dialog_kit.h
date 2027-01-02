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

#include <cstdint>
#include <string>

namespace s3re::game::ui::lobby_pages {

constexpr int kNone = -1;  // no line, no player, no private chat

// ShowMessageBox's buttons and answers.
constexpr std::uint32_t kBoxOk = 1;
constexpr std::uint32_t kBoxCancel = 2;  // probably
constexpr std::uint32_t kBoxYesNo = 3;   // probably
constexpr int kAnswerYes = 1;

inline const char* TextOf(const CLobbyDialog& dialog, int id) { return dialog.graphics->TextAddress(id); }

inline std::string TextOf(CEditControl& edit) {
    std::string text = edit.GetText();
    return text;
}

inline int ShowMessage(CLobbyDialog& dialog, const std::string& text, int buttons = kBoxOk) {
    return dialog.menu_thread->ShowMessageBox(text, buttons);
}

inline int PlayerIndex(CLobbyDialog& dialog, int id) { return dialog.players.IndexOf(game::lobby::Player(id)); }

}  // namespace s3re::game::ui::lobby_pages
