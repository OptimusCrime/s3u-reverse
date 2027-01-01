#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTextMessageSet = 0x90172;    // raw-ok: a text id
constexpr std::uint32_t kTextLabelSet = 0x90170;      // raw-ok: a text id
constexpr std::uint32_t kTextMessageClear = 0x90173;  // raw-ok: a text id
constexpr std::uint32_t kTextLabelClear = 0x90171;    // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;       // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

const char* Text(const CMainMenu* menu, std::uint32_t id) { return (menu->graphics)->TextAddress(id, kAnyRace); }

}  // namespace

// Toggles a configuration option (GameConfig byte +0x189) from a main menu check button and tells the player about it
// in a message box, relabelling the button.
void CMainMenu::OnOptionButton(ui::CScreenElement* /*sender*/) {
    CMainMenu* const menu = this;
    ui::CTextButton* button = &option_button;
    GameConfig* config = &g_config.get();
    config->SetByte189(button->IsChecked());
    const bool set = config->GetByte189() != 0;
    const std::string message = OrEmpty(Text(menu, set ? kTextMessageSet : kTextMessageClear));
    (menu->draw_thread)->ShowMessageBox(&message, kMessageBoxOk);
    const std::string label = OrEmpty(Text(menu, set ? kTextLabelSet : kTextLabelClear));
    button->SetText(&label);
}

S3RE_METHOD(0x00475640, CMainMenu::OnOptionButton);

}  // namespace s3re::game
