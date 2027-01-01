#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kResultOk = 1;

}  // namespace

// Closes the menu message box with "OK", handing the text typed into its input field (if it has one) back to the
// caller.
void CMessageBox::OnOk(ui::CScreenElement*) {
    if (input_field != nullptr) {
        std::string text = input_field->GetText();
        *this->text = text;
    }
    Element()->PostCommand(kResultOk, 0);
}

S3RE_METHOD(0x00492d40, CMessageBox::OnOk);

}  // namespace s3re::game
