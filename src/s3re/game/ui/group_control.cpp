// CGroupControl, a control with children: construction and periodic tick.

#include "game/ui/ui_constant_slots.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/strings.h"
#include "registration.h"
#include "msvc6/address_number.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Builds a control that is also a group.
ui::CGroupControl::CGroupControl(PixelRect place) : CScreenElement(&place), CControl(place), CScreenGroup(&place) {}

// The periodic tick of a control that is also a group (list boxes, dropdowns, scroll bars): the control's, then the
// group's.
std::uint32_t ui::CGroupControl::OnTimer() {
    CControl::OnTimer();
    CScreenElement_AcceptsFocus(Element());
    return 0;
}

S3RE_METHOD(0x0041a5a0, ui::CGroupControl::CGroupControl);
S3RE_METHOD(0x00429f10, ui::CGroupControl::OnTimer);

}  // namespace s3re::game
