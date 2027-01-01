#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/strings.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {}  // namespace

// Builds a group: no children yet, room for ten, placed at `place`.
ui::CScreenGroup::CScreenGroup(const PixelRect& place) : CScreenElement(place) {
    only_inside = 1;
    focus = nullptr;
    unk2c = 0;
    captured = nullptr;
    SetRect(place);
}

S3RE_METHOD(0x00416c70, ui::CScreenGroup::CScreenGroup);

}  // namespace s3re::game
