// An edit field's text and maximum length.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

// Sets an edit field's (wide) text, cut to its maximum length, and puts the cursor at the end.
std::uint32_t ui::CEditControl::SetTextW(const std::u16string* text) {
    std::u16string& current = this->text;
    if (current == *text) {
        return 0;
    }
    current = *text;
    if (current.size() > max_length) {
        current = current.substr(current.size() - max_length);
    }
    cursor = static_cast<std::uint32_t>(current.size());
    first_visible = 0;
    ScrollToCursor();
    ui::CScreenElement* const element = Element();
    return element->Invalidate();
}

// Sets how many characters an edit field takes (player names, the logon dialog); a longer text keeps its last
// characters.
void ui::CEditControl::SetMaxLength(std::uint32_t n) {
    std::uint32_t& maximum = max_length;
    if (maximum == n) {
        return;
    }
    maximum = n;
    std::u16string& text = this->text;
    if (text.size() <= n) {
        return;
    }
    text = text.substr(text.size() - n);
}

S3RE_METHOD(0x00418d40, ui::CEditControl::SetTextW);
S3RE_METHOD(0x00418e50, ui::CEditControl::SetMaxLength);

}  // namespace s3re::game
