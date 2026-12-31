#pragma once

// Shared access to a CListView's fields for the list view members of
// wip/listview-r10 (Dirk\dialog.cpp). Layout in re/ui_classes.md
// ("CListView (vbase +0x59c)"); `self` is the list view's start, its
// CScreenElement virtual base behind the vbptr at +4.
//
// The column vector (+0xc8, WCValOrderedVector<CColumn>, 0x20-byte entries)
// and the line vector (+0xe4, WCValOrderedVector<CLine>, 0x14-byte entries)
// are read through the Watcom checked operator[], which the original either
// calls (IndexCheck 0x429180 / 0x429510) or inlines in one of two variants
// (the library's error hooks are the empty function 0x59f200; ours leaves
// their calls out):
// - "bare": in range (0 <= i <= length - 1, signed) i; a non-empty vector 0
//   or length - 1; an empty one: with capacity 0 the bare vector's resize(1)
//   (CColumn 0x429a80, CLine 0x429b50; on failure index 0 at once), then a
//   length above 1 (unsigned) clamped to 1; then / else the vector's slot 1
//   with 0, length = 1, index 0. (The same code as IndexCheck.)
// - "ordered": the same, except that the resize is the ordered vector's
//   (CColumn 0x429940, CLine 0x429960) and the clamp to 1 is missing.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <type_traits>
#include <functional>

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

// The cell's dictionary slot (CListView::GetCell 0x424e60 inlined: find,
// else insert; both failing gives 0, whose slot read faults as the
// original's).
inline CScreenElement** CellSlot(CListView* view, std::uint32_t key) {
    return view->cells.ValueOf(static_cast<int>(key));
}

inline CScreenElement* LookUpCell(CListView* view, std::uint32_t key) {
    return *static_cast<CScreenElement* volatile*>(CellSlot(view, key));
}

// The cell as a Control (null: it is something else).
template <typename Control>
Control* CellAs(CListView* view, std::uint32_t key) {
    return dynamic_cast<Control*>(LookUpCell(view, key));
}

}  // namespace s3re::game::ui::list_view
