#pragma once

// The menus' controls as the scripts that click through them use them
// (menu_script.cpp, lan_start.cpp, lobby_start.cpp, lobby_script.cpp):
// typed, through the game's own functions (also in original mode, where
// S3RE_CALL leads to S3.EXE's).

#include "game/ui/button_methods.h"
#include "game/ui/controls_layout.h"
#include "game/ui/edit_control_methods.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/ui_message.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::tooling {

inline std::string TextOf(const msvc6::String& s) {
    return s.ptr != nullptr ? std::string(s.ptr, s.len) : std::string();
}

// A game string holding `text` (the game's _Tidy and assign), freed at the
// end of its scope.
class GameText {
public:
    explicit GameText(const std::string& text) {
        msvc6::Original_String_Tidy(&text_, nullptr, 0);
        msvc6::Original_String_AssignChars(&text_, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    }
    ~GameText() { msvc6::Original_String_Tidy(&text_, nullptr, 1); }
    GameText(const GameText&) = delete;
    GameText& operator=(const GameText&) = delete;
    const msvc6::String* get() const { return &text_; }

private:
    msvc6::String text_{};
};

inline void Click(game::CButton* button) { button->Click(); }

inline void SetEditText(game::ui::CEditControl* edit, const std::string& text) {
    if (edit != nullptr) {
        edit->SetText(GameText(text).get());
    }
}

inline std::string EditText(game::ui::CEditControl* edit) {
    msvc6::String s{};
    edit->GetText(&s);
    std::string text = TextOf(s);
    msvc6::Original_String_Tidy(&s, nullptr, 1);
    return text;
}

// `c` typed into an edit control, as the screen hands it a character
// message (its OnChar); true when the control took it.
inline bool TypeInto(game::ui::CEditControl* edit, unsigned char c) {
    constexpr std::uint8_t kCharacter = 3;  // the message type of a character
    game::ui::Message message{};
    message.type = kCharacter;
    message.key = c;
    const std::uint16_t wide = c;
    std::memcpy(message.unk05 + 1, &wide, sizeof(wide));
    return (edit->Element()->OnChar(message) & 0xff) != 0;
}

// The text a message box shows ("" without one).
inline std::string MessageBoxText(const game::CMessageBox* box) {
    return box != nullptr && box->text_control != nullptr ? TextOf(box->text_control->text) : std::string();
}

// The control `offset` bytes into a dialog (offsetof its member), for the
// tables of buttons by name.
template <typename Control, typename Dialog>
Control* ControlAt(Dialog* dialog, std::size_t offset) {
    return reinterpret_cast<Control*>(reinterpret_cast<std::uint8_t*>(dialog) + offset);
}

}  // namespace s3re::tooling
