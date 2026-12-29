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
#include "game/vtables.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <type_traits>

namespace s3re::game {
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_CColumn_IndexCheck(ColumnVector* self, void*, std::int32_t index);
std::uint32_t __fastcall WCValOrderedVector_CLine_IndexCheck(LineVector* self, void*, std::int32_t index);
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(ColumnVector* self, void*, std::uint32_t n);
std::uint32_t __fastcall WCBareVectorBase_CLine_resize(LineVector* self, void*, std::uint32_t n);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall WCValOrderedVector_CColumn_resize(ColumnVector* self, void*, std::uint32_t size);
std::uint32_t __fastcall WCValOrderedVector_CLine_resize(LineVector* self, void*, std::uint32_t size);
}  // namespace s3re::game

namespace s3re::game::ui::list_view {

S3RE_CODE_CONSTANT std::uintptr_t kColumnIndexCheck = S3RE_CODE(0x00429180, WCValOrderedVector_CColumn_IndexCheck);    // WCValOrderedVector<CColumn>::IndexCheck (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineIndexCheck = S3RE_CODE(0x00429510, WCValOrderedVector_CLine_IndexCheck);      // WCValOrderedVector<CLine>::IndexCheck (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnBareResize = S3RE_CODE(0x00429a80, WCBareVectorBase_CColumn_resize);    // WCBareVectorBase<CColumn>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineBareResize = S3RE_CODE(0x00429b50, WCBareVectorBase_CLine_resize);      // WCBareVectorBase<CLine>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnOrderedResize = S3RE_CODE(0x00429940, WCValOrderedVector_CColumn_resize);  // WCValOrderedVector<CColumn>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineOrderedResize = S3RE_CODE(0x00429960, WCValOrderedVector_CLine_resize);   // WCValOrderedVector<CLine>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSkipFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);            // WCSkipNonTempBase::base_find
S3RE_CODE_CONSTANT std::uintptr_t kSkipInsert = S3RE_CODE(0x0060bbe0, WCSkipNonTempBase_BaseInsert);          // WCSkipNonTempBase::base_insert
S3RE_CODE_CONSTANT std::uintptr_t kSkipRemove = S3RE_CODE(0x0060be20, WCSkipNonTempBase_BaseRemove);          // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;         // __RTDynamicCast (CRT)

constexpr std::uint32_t kColumnBytes = 0x20;
constexpr std::uint32_t kLineBytes = 0x14;
constexpr std::uint32_t kNoLine = 0xffffffffu;        // the selection / a hit test's "none"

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

enum class Resize { kBare, kOrdered };

// The vector's slot 1 with the old length 0.
template <typename Vector>
void LengthChanged(Vector& vector) {
    if constexpr (std::is_base_of_v<watcom::WCExcept, Vector>) {
        vector.InitUpTo(0);
    } else {
        watcom::VectorAt(vector).LengthChanged(0);
    }
}

// The inlined operator[] check (see the header); `resize` is the vector's
// resize function.
template <typename Vector, typename ResizeVector>
std::uint32_t InlineIndex(Vector& vector, std::int32_t index, ResizeVector resize, Resize variant) {
    const std::uint32_t count = vector.length;
    const auto last = static_cast<std::int32_t>(count - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (count != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (vector.capacity == 0) {
        if (resize(&vector, nullptr, 1) == 0) {
            return 0;
        }
        if (variant == Resize::kBare && vector.length > 1) {
            vector.length = 1;
        }
    }
    LengthChanged(vector);
    vector.length = 1;
    return 0;
}

// The variant of the check for 4-byte element vectors that grows an empty
// vector without capacity inline (wip/dialog-r12: CGroupControl::SetEnabled,
// CDialog::OnKeyDown, Dirk::CTeam's members): kept = the filled count
// clamped to at most 1 (signed), operator new(4) (null: index 0 at once, no
// slot call), the first `kept` elements copied, operator delete(old data),
// filled = kept, data = the block, capacity = 1, a length above 1 clamped to
// 1 (dead: the vector is empty there); then the vector's slot 1 with 0,
// length 1, index 0. In range and non-empty as InlineIndex.
template <typename Vector>
std::uint32_t InlineIndexNewBlock(Vector& vector, std::int32_t index) {
    const std::uint32_t count = vector.length;
    const auto last = static_cast<std::int32_t>(count - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (count != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (vector.capacity == 0) {
        std::int32_t kept = vector.filled;
        if (kept >= 1) {
            kept = 1;
        }
        // (a plain vector struct has untyped data)
        using Data = decltype(vector.data);
        using Element = std::conditional_t<std::is_same_v<Data, void*>, std::uint32_t, std::remove_pointer_t<Data>>;
        static_assert(sizeof(Element) == 4 || std::is_pointer_v<Element>);
        auto* block = static_cast<Element*>(msvc6::GameOperatorNew(sizeof(Element)));
        if (block == nullptr) {
            return 0;
        }
        auto* const old = static_cast<Element*>(vector.data);
        for (std::int32_t k = 0; k < kept; ++k) {
            block[k] = old[k];
        }
        msvc6::GameOperatorDelete(old);
        vector.filled = kept;
        vector.data = block;
        vector.capacity = 1;
        if (vector.length > 1) {
            vector.length = 1;
        }
    }
    LengthChanged(vector);
    vector.length = 1;
    return 0;
}

inline ListColumn& ColumnEntry(CListView* view, std::uint32_t index) {
    return (view->columns)[index];
}
inline ListLine& LineEntry(CListView* view, std::uint32_t index) {
    return (view->lines)[index];
}

// The column through the called IndexCheck / the bare / the ordered variant.
inline ListColumn& ColumnChecked(CListView* view, std::uint32_t index) {
    return ColumnEntry(view, S3RE_CALL(kColumnIndexCheck, WCValOrderedVector_CColumn_IndexCheck)(
                                 &view->columns, nullptr, static_cast<std::int32_t>(index)));
}
inline std::uint32_t ColumnIndexBare(CListView* view, std::uint32_t index) {
    return InlineIndex(view->columns, static_cast<std::int32_t>(index),
                       S3RE_CALL(kColumnBareResize, WCBareVectorBase_CColumn_resize), Resize::kBare);
}
inline std::uint32_t ColumnIndexOrdered(CListView* view, std::uint32_t index) {
    return InlineIndex(view->columns, static_cast<std::int32_t>(index),
                       S3RE_CALL(kColumnOrderedResize, WCValOrderedVector_CColumn_resize), Resize::kOrdered);
}
inline ListColumn& ColumnBare(CListView* view, std::uint32_t index) {
    return ColumnEntry(view, ColumnIndexBare(view, index));
}
inline ListColumn& ColumnOrdered(CListView* view, std::uint32_t index) {
    return ColumnEntry(view, ColumnIndexOrdered(view, index));
}
inline ListLine& LineChecked(CListView* view, std::uint32_t index) {
    return LineEntry(view, S3RE_CALL(kLineIndexCheck, WCValOrderedVector_CLine_IndexCheck)(
                               &view->lines, nullptr, static_cast<std::int32_t>(index)));
}
inline ListLine& LineBare(CListView* view, std::uint32_t index) {
    return LineEntry(view, InlineIndex(view->lines, static_cast<std::int32_t>(index),
                                       S3RE_CALL(kLineBareResize, WCBareVectorBase_CLine_resize), Resize::kBare));
}
inline ListLine& LineOrdered(CListView* view, std::uint32_t index) {
    return LineEntry(view, InlineIndex(view->lines, static_cast<std::int32_t>(index),
                                       S3RE_CALL(kLineOrderedResize, WCValOrderedVector_CLine_resize), Resize::kOrdered));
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

// The cell as a control of type `type`, whose class is Control.
template <typename Control>
Control* CellAs(CListView* view, std::uint32_t key, const msvc6::rtti::TypeDescriptor* type) {
    return msvc6::DynamicCast<Control>(LookUpCell(view, key), type_descriptor::kCScreenElement, type);
}

}  // namespace s3re::game::ui::list_view
