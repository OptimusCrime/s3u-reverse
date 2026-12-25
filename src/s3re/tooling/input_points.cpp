// What the scripted input (input_inject.h) builds on its messages: clicks, and where the
// controls of a dialog are.

#include "tooling/input_inject.h"

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"

#include <windows.h>

#include <cstdint>

namespace s3re::tooling {

bool InjectChar(unsigned ch) {
    return InjectMessage(WM_CHAR, ch, 1);
}

void InjectClick(int x, int y, bool right) {
    InjectMouse(WM_MOUSEMOVE, 0, x, y);
    InjectMouse(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, right ? MK_RBUTTON : MK_LBUTTON, x, y);
    InjectMouse(right ? WM_RBUTTONUP : WM_LBUTTONUP, 0, x, y);
}

namespace {

// The CScreenElement virtual base of a control or group, whatever its class:
// all have their vbptr right after the vptr.
const game::ui::CScreenElement* ElementOf(std::uintptr_t object) {
    const std::uintptr_t place = object + sizeof(void*);
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(place);  // raw-ok: the vbptr
    return reinterpret_cast<const game::ui::CScreenElement*>(place + vbtable[1]);
}

}  // namespace

RECT ControlRect(std::uintptr_t object) {
    const PixelRect& r = ElementOf(object)->rect;
    return {r.left, r.top, r.right, r.bottom};
}

bool ListViewCellCenter(std::uintptr_t view, std::uint32_t line, std::uint32_t column, int* x, int* y) {
    const auto& list = *reinterpret_cast<const game::ui::CListView*>(view);
    const watcom::VectorBase& lines = *list.lines.Plain();
    const watcom::VectorBase& columns = *list.columns.Plain();
    if (line >= lines.length || column >= columns.length) {
        return false;
    }
    const auto& entry = static_cast<const game::ListLine*>(lines.data)[line];
    const auto& col = static_cast<const game::ListColumn*>(columns.data)[column];
    *x = col.x + col.width / 2;
    *y = entry.y + entry.height / 2;
    return true;
}

void ListBoxLineCenter(std::uintptr_t listBox, std::uint32_t line, int* x, int* y) {
    const auto& box = *reinterpret_cast<const game::ui::CListBox*>(listBox);
    const auto lineHeight = static_cast<std::int32_t>(box.line_height);
    *x = (box.text_rect.left + box.text_rect.right) / 2;
    *y = box.text_rect.top + (static_cast<int>(line) - box.first_visible) * lineHeight + lineHeight / 2;
}

}  // namespace s3re::tooling
