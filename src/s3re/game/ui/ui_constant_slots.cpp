#include "game/ui/ui_constant_slots.h"
#include "game/class_types.h"
#include "game/ui/ui_message.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CScreenElement_OnLButtonDown(ui::CScreenElement* /*self*/, ui::Message /*message*/) { return 0; }

std::uint32_t CScreenElement_OnFocusChanged(ui::CScreenElement* /*self*/, std::uint32_t /*focused*/) { return 0; }

std::uint32_t CScreenElement_AcceptsFocus(ui::CScreenElement* /*self*/) { return 0; }

S3RE_FUNCTION(0x00415c80, CScreenElement_OnLButtonDown);
S3RE_FUNCTION(0x00415c90, CScreenElement_OnFocusChanged);
S3RE_FUNCTION(0x00416180, CScreenElement_AcceptsFocus);

}  // namespace s3re::game
