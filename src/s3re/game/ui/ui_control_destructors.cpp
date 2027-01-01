// Destructors of the grouped controls.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace s3re::game {

using namespace ui;

// The group part, then the control part, by their destructors.
// 0x41e210
ui::CGroupControl::~CGroupControl() noexcept(false) = default;

// The control, by its destructor.
// 0x42a0a0
ui::CDialog::~CDialog() noexcept(false) = default;

// The queued messages; then the container, by its destructor.
// 0x42a750
ui::CScreen::~CScreen() noexcept(false) = default;

// The members (the buttons from the last to the first), then the control, by
// their destructors.
// 0x41f010
CVScrollBar::~CVScrollBar() noexcept(false) = default;
// 0x429c70
ui::CProgressBar::~CProgressBar() noexcept(false) = default;
// 0x42b100
CUpDown::~CUpDown() noexcept(false) = default;

// 0x42a380
ui::CTextView::~CTextView() noexcept(false) = default;

}  // namespace s3re::game
