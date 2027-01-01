// Destructors of the list controls.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/control_building.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {

using namespace ui;

// Its items; then the scroll bar and the control, by their destructors.
// 0x421fc0
ui::CListBox::~CListBox() noexcept(false) = default;

// The list box, the arrow button, the edit field, then the control, by their
// destructors.
// 0x42b380
CDropdown::~CDropdown() noexcept(false) = default;

// Its cells; then the header group, the scroll bar, the cell dictionary, the
// line and column vectors and the control, by their destructors.
// 0x423870
ui::CListView::~CListView() noexcept(false) { Clear(); }

}  // namespace s3re::game
