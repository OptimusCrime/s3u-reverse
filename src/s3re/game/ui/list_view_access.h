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

#include "game/call.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"

#include <windows.h>

#include <cstdint>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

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
constexpr std::uint32_t kVectorLengthChanged = 0x04;  // the vectors' slot 1 (offset)
constexpr std::uint32_t kNoLine = 0xffffffffu;        // the selection / a hit test's "none"

namespace off {
constexpr std::int32_t kElementVbPtr = 0x04;
constexpr std::int32_t kRowsGroup = 0x38;        // CScreenGroup holding the lines' groups
constexpr std::int32_t kSelectListener = 0xb4;
constexpr std::int32_t kActivateListener = 0xb8;
constexpr std::int32_t kScrollListener = 0xbc;
constexpr std::int32_t kCellListener = 0xc0;
constexpr std::int32_t kColumns = 0xc8;          // WCValOrderedVector<CColumn>
constexpr std::int32_t kColumnCount = 0xdc;      // its length
constexpr std::int32_t kLines = 0xe4;            // WCValOrderedVector<CLine>
constexpr std::int32_t kLineCount = 0xf8;        // its length
constexpr std::int32_t kCells = 0x100;           // WCValSkipListDict<int, CScreenElement*>
constexpr std::int32_t kCellsSearchKey = 0x78;   // in the dictionary
constexpr std::int32_t kHeaderHeight = 0x180;
constexpr std::int32_t kDefaultLineHeight = 0x184;
constexpr std::int32_t kVisibleLines = 0x188;
constexpr std::int32_t kFullyVisible = 0x18c;
constexpr std::int32_t kTopLine = 0x190;
constexpr std::int32_t kSelection = 0x194;
constexpr std::int32_t kClientRect = 0x4e0;
constexpr std::int32_t kNoHighlight = 0x4f1;     // byte: the selected line is not highlighted
constexpr std::int32_t kHeadersShown = 0x4f2;    // byte
constexpr std::int32_t kElement = 0x59c;         // the CScreenElement virtual base (in a complete object)

// Watcom vector fields (watcom/vector_base.h).
constexpr std::int32_t kVectorData = 0x08;
constexpr std::int32_t kVectorCapacity = 0x0c;
constexpr std::int32_t kVectorFilled = 0x10;
constexpr std::int32_t kVectorLength = 0x14;

// CColumn fields.
constexpr std::int32_t kColumnType = 0x04;
constexpr std::int32_t kColumnWidth = 0x08;
constexpr std::int32_t kColumnX = 0x14;
constexpr std::int32_t kColumnListener = 0x18;
constexpr std::int32_t kColumnHeader = 0x1c;

// CLine fields.
constexpr std::int32_t kLineHeight = 0x04;
constexpr std::int32_t kLineY = 0x08;
constexpr std::int32_t kLineHidden = 0x0c;    // byte: the line is hidden (LayoutLines) and cannot be selected
constexpr std::int32_t kLineGroup = 0x10;
}  // namespace off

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

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: fields before a virtual base, see the header
    return *reinterpret_cast<T*>(self + offset);
}

inline std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The object behind a vbptr at `self + vbptr` (its vbtable's entry [1]).
inline std::uintptr_t VirtualBase(std::uintptr_t self, std::int32_t vbptr) {
    return self + vbptr + (*reinterpret_cast<const std::int32_t* const*>(self + vbptr))[1];
}

// The list view's CScreenElement part.
inline std::uintptr_t ElementOf(std::uintptr_t self) {
    return VirtualBase(self, off::kElementVbPtr);
}

template <typename Fn>
Fn Slot(std::uintptr_t object, std::uint32_t slotOffset) {
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(object);
    return reinterpret_cast<Fn>(vtable[slotOffset / 4]);
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Thiscall3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

template <typename Fn = Thiscall1>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

enum class Resize { kBare, kOrdered };

// The inlined operator[] check (see the header).
inline std::uint32_t InlineIndex(std::uintptr_t vector, std::int32_t index, std::uintptr_t resize, Resize variant) {
    auto& length = Field<std::uint32_t>(vector, off::kVectorLength);
    const std::uint32_t count = length;
    const auto last = static_cast<std::int32_t>(count - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (count != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (Field<std::uint32_t>(vector, off::kVectorCapacity) == 0) {
        if (CallAt(resize)(vector, nullptr, 1) == 0) {
            return 0;
        }
        if (variant == Resize::kBare && length > 1) {
            length = 1;
        }
    }
    Slot<Thiscall1>(vector, kVectorLengthChanged)(vector, nullptr, 0);
    length = 1;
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
inline std::uint32_t InlineIndexNewBlock(std::uintptr_t vector, std::int32_t index) {
    auto& length = Field<std::uint32_t>(vector, off::kVectorLength);
    const std::uint32_t count = length;
    const auto last = static_cast<std::int32_t>(count - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (count != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (Field<std::uint32_t>(vector, off::kVectorCapacity) == 0) {
        std::int32_t kept = Field<std::int32_t>(vector, off::kVectorFilled);
        if (kept >= 1) {
            kept = 1;
        }
        auto* block = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(4));
        if (block == nullptr) {
            return 0;
        }
        auto*& data = Field<std::uint32_t*>(vector, off::kVectorData);
        for (std::int32_t k = 0; k < kept; ++k) {
            block[k] = data[k];
        }
        msvc6::GameOperatorDelete(data);
        Field<std::int32_t>(vector, off::kVectorFilled) = kept;
        data = block;
        Field<std::uint32_t>(vector, off::kVectorCapacity) = 1;
        if (length > 1) {
            length = 1;
        }
    }
    Slot<Thiscall1>(vector, kVectorLengthChanged)(vector, nullptr, 0);
    length = 1;
    return 0;
}

inline std::uintptr_t ColumnsOf(std::uintptr_t self) { return self + off::kColumns; }
inline std::uintptr_t LinesOf(std::uintptr_t self) { return self + off::kLines; }

inline std::uintptr_t ColumnEntry(std::uintptr_t self, std::uint32_t index) {
    return Field<std::uint32_t>(ColumnsOf(self), off::kVectorData) + index * kColumnBytes;
}
inline std::uintptr_t LineEntry(std::uintptr_t self, std::uint32_t index) {
    return Field<std::uint32_t>(LinesOf(self), off::kVectorData) + index * kLineBytes;
}

// The column through the called IndexCheck / the bare / the ordered variant.
inline std::uintptr_t ColumnChecked(std::uintptr_t self, std::uint32_t index) {
    return ColumnEntry(self, CallAt(kColumnIndexCheck)(ColumnsOf(self), nullptr, index));
}
inline std::uintptr_t ColumnBare(std::uintptr_t self, std::uint32_t index) {
    return ColumnEntry(self, InlineIndex(ColumnsOf(self), static_cast<std::int32_t>(index), kColumnBareResize,
                                         Resize::kBare));
}
inline std::uintptr_t ColumnOrdered(std::uintptr_t self, std::uint32_t index) {
    return ColumnEntry(self, InlineIndex(ColumnsOf(self), static_cast<std::int32_t>(index), kColumnOrderedResize,
                                         Resize::kOrdered));
}
inline std::uintptr_t LineChecked(std::uintptr_t self, std::uint32_t index) {
    return LineEntry(self, CallAt(kLineIndexCheck)(LinesOf(self), nullptr, index));
}
inline std::uintptr_t LineBare(std::uintptr_t self, std::uint32_t index) {
    return LineEntry(self, InlineIndex(LinesOf(self), static_cast<std::int32_t>(index), kLineBareResize,
                                       Resize::kBare));
}
inline std::uintptr_t LineOrdered(std::uintptr_t self, std::uint32_t index) {
    return LineEntry(self, InlineIndex(LinesOf(self), static_cast<std::int32_t>(index), kLineOrderedResize,
                                       Resize::kOrdered));
}

inline std::uint32_t ColumnCount(std::uintptr_t self) { return Field<std::uint32_t>(self, off::kColumnCount); }
inline std::uint32_t LineCount(std::uintptr_t self) { return Field<std::uint32_t>(self, off::kLineCount); }

inline std::uint32_t CellKey(std::uint32_t line, std::uint32_t column) { return (line << 16) + column; }

// The address of the cell's dictionary slot (CListView::GetCell 0x424e60
// inlined: find, else insert; both failing gives 0, whose slot read faults
// as the original's).
inline std::uint32_t CellSlot(std::uintptr_t self, std::uint32_t key) {
    const std::uintptr_t cells = self + off::kCells;
    std::uint32_t& searchKey = Field<std::uint32_t>(cells, off::kCellsSearchKey);
    searchKey = key;
    std::uint32_t found = CallAt(kSkipFind)(cells, nullptr, Address(&searchKey));
    if (found == 0) {
        found = CallAt(kSkipInsert)(cells, nullptr, Address(&searchKey));
        if (found == 0) {
            return 0;
        }
    }
    return found - 4;
}

inline std::uint32_t LookUpCell(std::uintptr_t self, std::uint32_t key) {
    return *reinterpret_cast<volatile std::uint32_t*>(static_cast<std::uintptr_t>(CellSlot(self, key)));
}

inline std::uint32_t DynamicCast(std::uint32_t object, std::uintptr_t target) {
    using DynamicCastFn = std::uint32_t(__cdecl*)(std::uint32_t object, std::int32_t vfDelta, std::uintptr_t source,
                                                  std::uintptr_t target, std::int32_t isReference);
    return reinterpret_cast<std::uint32_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(object), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCScreenElement),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(target), 0));
}

inline std::uint32_t CellAs(std::uintptr_t self, std::uint32_t key, std::uintptr_t type) {
    return DynamicCast(LookUpCell(self, key), type);
}

// A listener's slot 0 with (the list view's element, a, ...): the
// original's null test of `this` is dead.
inline void Notify(std::uintptr_t listener, std::uintptr_t self, std::uint32_t a) {
    Slot<Thiscall2>(listener, 0)(listener, nullptr, static_cast<std::uint32_t>(ElementOf(self)), a);
}
inline void Notify(std::uintptr_t listener, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    Slot<Thiscall3>(listener, 0)(listener, nullptr, static_cast<std::uint32_t>(ElementOf(self)), a, b);
}

}  // namespace s3re::game::ui::list_view
