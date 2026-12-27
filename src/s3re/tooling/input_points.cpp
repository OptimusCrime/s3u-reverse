// What the scripted input (input_inject.h) builds on its messages: clicks, and where the
// controls of a dialog are.

#include "tooling/input_inject.h"

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "tooling/input_codes.h"

#include <cstddef>
#include <cstdint>

namespace s3re::tooling {

bool InjectChar(unsigned ch) {
    return InjectMessage(kCharacterMessage, ch, 1);
}

void InjectClick(int x, int y, bool right) {
    InjectMouse(kMouseMoveMessage, 0, x, y);
    InjectMouse(right ? kRightDownMessage : kLeftDownMessage, right ? kRightHeld : kLeftHeld, x, y);
    InjectMouse(right ? kRightUpMessage : kLeftUpMessage, 0, x, y);
}

namespace {

// The CScreenElement virtual base of a control or group, whatever its class: where it is stands
// in the table of virtual bases, whose pointer all have right after the vptr, and with other
// compilers in the vtable itself, before its address (Itanium C++ ABI, 2.5.2).
const game::ui::CScreenElement* ElementOf(std::uintptr_t object) {
#ifdef _WIN32
    const std::uintptr_t place = object + sizeof(void*);
    const std::ptrdiff_t distance = (*reinterpret_cast<const std::int32_t* const*>(place))[1];  // raw-ok: the vbptr
#else
    const std::uintptr_t place = object;
    constexpr int kFirstVirtualBase = -3;
    const std::ptrdiff_t distance = (*reinterpret_cast<const std::ptrdiff_t* const*>(place))[kFirstVirtualBase];  // raw-ok: the vptr
#endif
    return reinterpret_cast<const game::ui::CScreenElement*>(place + distance);
}

}  // namespace

PixelRect ControlRect(std::uintptr_t object) {
    return ElementOf(object)->rect;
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
