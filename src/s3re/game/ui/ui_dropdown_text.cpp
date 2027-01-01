// An edit field's text from an 8-bit string, and a dropdown's reaction to a pick from its list.

#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

// Sets an edit field's text from an 8-bit string (names, chat lines).
std::uint32_t ui::CEditControl::SetText(const std::string* text) {
    const std::u16string wide = NarrowToWideString(*text);
    return SetTextW(&wide);
}

// A dropdown's handler for a pick from its list: closes the list, shows the picked text and tells the dropdown's
// listener.
std::uint32_t CDropdown::OnListSelect(ui::CScreenElement* /*list*/, std::uint32_t index) {
    RemoveChild(list.Element());
    open = 0;
    const std::uint32_t result = edit.SetText(&list.GetItems().At(static_cast<std::int32_t>(index)));
    ui::IndexCallback* listener = this->listener;
    if (listener == nullptr) {
        return result;
    }
    return listener->Invoke(Element(), index);
}

S3RE_METHOD(0x00418b40, ui::CEditControl::SetText);
S3RE_METHOD(0x00422670, CDropdown::OnListSelect);

}  // namespace s3re::game
