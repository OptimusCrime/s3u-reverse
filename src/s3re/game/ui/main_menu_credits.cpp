#include "game/call.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCreditsCD = 6;          // PromptForCD's first argument here
constexpr std::uint32_t kCreditsPromptFlag = 1;  // and its second
constexpr std::uint32_t kResultCredits = 0x18;   // the menu thread's "open the credits"

}  // namespace

// Opens the credits from the main menu, once the CD the menu thread asks for is there.
std::uint32_t CMainMenu::OnCredits(ui::CScreenElement*) {
    if (draw_thread->PromptForCD(kCreditsCD, kCreditsPromptFlag).empty()) {
        return 0;
    }
    return Element()->PostCommand(kResultCredits, 0);
}

S3RE_METHOD(0x00476770, CMainMenu::OnCredits);

}  // namespace s3re::game
