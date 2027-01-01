#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, ElementOf, Slot, Thiscall0

}  // namespace

// Changes a text button's caption and redraws it.
std::uint32_t ui::CTextButton::SetText(const std::string* text) {
    this->text = *text;
    ui::CScreenElement* const element = Element();
    return element->Invalidate();
}

S3RE_METHOD(0x0041b810, ui::CTextButton::SetText);

}  // namespace s3re::game
