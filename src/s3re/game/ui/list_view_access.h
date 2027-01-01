#pragma once

// Access to a CListView's columns, lines and cells for its members. Layout in re/ui_classes.md.
//
// An index out of range is brought into it: below 0 it becomes 0, past the end the last entry; in an empty vector an
// entry is made.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <type_traits>
#include <functional>
#include <memory>

namespace s3re::game::ui::list_view {

constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;  // __RTDynamicCast (CRT)

constexpr std::uint32_t kNoLine = 0xffffffffu;  // the selection / a hit test's "none"

// Column types (re/ui_classes.md).
enum ColumnType : std::uint32_t {
    kStaticTextColumn = 0,
    kStaticImageColumn = 1,
    kEditColumn = 2,
    kImageButtonColumn = 3,
    kTextImageButtonColumn = 4,
    kStaticFrameColumn = 5,
    kUpDownColumn = 6,
    kProgressColumn = 7,
    kColorIndexedFrameColumn = 8,
};

inline ListColumn& ColumnAt(CListView* view, std::uint32_t index) {
    return view->columns.At(static_cast<std::int32_t>(index));
}
inline ListLine& LineAt(CListView* view, std::uint32_t index) {
    return view->lines.At(static_cast<std::int32_t>(index));
}

inline std::uint32_t CellKey(std::uint32_t line, std::uint32_t column) { return (line << 16) + column; }

// The cell's place in the dictionary; a missing one is made, without a cell.
inline std::unique_ptr<CScreenElement>& CellSlot(CListView* view, std::uint32_t key) {
    return view->cells.ValueOf(static_cast<std::int32_t>(key));
}

inline CScreenElement* LookUpCell(CListView* view, std::uint32_t key) { return CellSlot(view, key).get(); }

// The cell as a Control (null: it is something else).
template <typename Control>
Control* CellAs(CListView* view, std::uint32_t key) {
    return dynamic_cast<Control*>(LookUpCell(view, key));
}

}  // namespace s3re::game::ui::list_view
