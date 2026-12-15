// CListView cell setters, selection, hit tests, cell layout and removal
// (Dirk\dialog.cpp, wip/listview-r10). All thiscall; `self` is the list
// view's start unless said otherwise. Field names and the operator[]
// variants ("checked" = the called IndexCheck, "bare", "ordered"):
// game/ui/list_view_access.h. A cell is the dictionary entry of key
// (line << 16) + column, looked up as CListView::GetCell 0x424e60 does
// (inlined) and dynamic_cast from CScreenElement to the cell's class.
// EAX is not used by any caller unless given.
//
// CListView::SetCellText (0x004245c0): (line, col, const string& text) ret
//   0xc: column type (checked) 4: CTextButton::SetText 0x41b810(text); else
//   type (ordered) 2: CEditControl::SetText 0x418b40(text); else the cell as
//   CStaticText gets CStaticText::SetText 0x41c810 with a copy of text by
//   value (an empty string, then assign(text, 0, npos) 0x401d60). Its
//   allocator byte is the low byte of the argument slot's address in the
//   original (the compiler stored ESP into a dead argument slot and took
//   its low byte); ours is 0: the copy is freed by SetText, which never
//   reads the byte (docs/reimplementation_notes.md, case b).
// CListView::SetCellImage (0x004248e0): (line, col, image) ret 0xc: type
//   (checked) 1: CStaticImage::SetImage 0x41d7c0(image); else type (bare) 3
//   or (bare again) 4: CImageButton::SetGfxFile 0x41acb0(image).
// CListView::SetCellFrame (0x00424ab0): (line, col, a, b, c) ret 0x14: type
//   (ordered) 5: CStaticFrame::SetFrame 0x41d9c0(a, b); else type (bare) 8:
//   CStaticColorIndexedFrame::SetFrame 0x41dbc0(a, b, c).
// CListView::SetSelection (0x00426f60): (line) ret 4: with a selection
//   (+0x194 != -1) every column of type (checked) 0 gets its cell of the
//   selected line SetHighlight(0) (0x41ca20). A line (not -1) whose hidden
//   byte (+0xc; ordered) is set becomes -1. +0x194 = line; unless the
//   no-highlight byte +0x4f1 is set or the line is -1, every column of type
//   (bare) 0 gets SetHighlight(1). Then the selection listener (+0xb4) with
//   (the element, the selection). Column counts and +0x194 re-read.
// CListView::OnCellClicked (0x00427240): (cell) ret 4: the callback of the
//   cells. A WCValSkipListDictIter over the cells (built inline: vtable
//   0x656950, dictionary, current 0) finds the entry whose value is the
//   cell (operator++ 0x499df0); line = its key >> 16 (signed), column = key
//   & 0xffff; none found: both -1. The cell-click listener (+0xc0), then the
//   column's listener (+0x18; tested through the checked index, called
//   through the ordered one) with (the element, line, column). The
//   iterator's unwind action (it has a trivial destructor) is left out.
// CListView::LayoutCells (0x004258f0): every line (count re-read) and
//   column: CScreenElement::SetRect 0x4156e0 of the cell to {column x
//   (+0x14; ordered), line y (+8; checked), x (ordered) + width (+8; bare),
//   y + height (+4; checked)}. EAX = the line count last read.
// CListView::OnLButtonDown (0x004268d0) and OnMessage13 (0x00426bb0, probably
//   the double click): `this` is the CScreenElement virtual base (list view
//   + 0x59c); the message (5 dwords by value, ret 0x14) has the mouse point
//   at +8 (x, y words). First the base handler (OnLButtonDown:
//   CControl::OnLButtonDown 0x418380 on this - 0x560; OnMessage13:
//   CScreenElement::vf12 0x415c80 on the element behind the vbptr). Outside
//   the element's rect (this - 0xbc; PtInRect): AL 0. The line under the
//   point: the first line with y >= its y and y < its y + height (signed;
//   all checked). OnLButtonDown: none: SetSelection(-1), AL 0. The column:
//   the first with x >= its x (checked) and x < x + width (OnLButtonDown:
//   x checked, width ordered; OnMessage13: both ordered). OnLButtonDown
//   selects the line; AL = 1 if a column was hit and its type (bare) is 0,
//   or (bare again) 1. OnMessage13: the same AL, and the activate listener
//   (+0xb8) with (the element, line or -1). Only AL counts (EAX's upper
//   bytes are leftovers in the original).
// CListView::RemoveColumn (0x004242a0): (col) ret 4: for every line (count
//   re-read) the cell (key (line << 16) + col) is deleted (its slot 0, the
//   scalar deleting destructor, with 1; a null cell not) and its entry
//   removed (base_remove 0x60be20). Then the column removed from the vector
//   (WCValOrderedVector::removeAt inlined: nothing if empty; the index
//   clamped to 0..length - 1; the following entries assigned one down
//   (CColumn::operator= 0x427600; length and data re-read), the last one
//   destroyed (~CColumn 0x4275e0), length and filled count - 1), then
//   LayoutColumns 0x425150 and LayoutCells 0x4258f0.
// CListView::RemoveLine (0x004243b0): (line) ret 4: the same for the line's
//   cells (key (line << 16) + col, every column); a top line (+0x190) equal
//   to the line moves up one (not below 0); a selection at or after it
//   (signed) becomes -1; the line's group (bare; +0x10) element (behind its
//   vbptr, null stays null) is removed from the rows group (+0x38, slot 1);
//   the line removed as above (CLine::operator= 0x427800, ~CLine 0x4277d0);
//   then LayoutLines 0x4252c0 and LayoutCells.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message_views.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_message.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct SkipListIterBase;
// watcom/list_iterators.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
std::uint32_t __fastcall CControl_OnLButtonDown(ui::CControl* self, void*, ui::Message);
// ui/ui_constant_slots.cpp
void CScreenElement_OnLButtonDown();
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CStaticColorIndexedFrame_SetFrame(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b,
                                                           std::uint32_t c);
std::uint32_t __fastcall CStaticFrame_SetFrame(std::uintptr_t self, void*, std::uint32_t file, std::uint32_t frame);
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp
std::uint32_t __fastcall CListView_LayoutCells(ui::CListView* self, void*);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

S3RE_CODE_CONSTANT std::uintptr_t kTextButtonSetText = S3RE_CODE(0x0041b810, CTextButton_SetText);  // CTextButton::SetText
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);        // CEditControl::SetText (ours)
constexpr std::uintptr_t kStaticTextSetText = 0x0041c810;  // CStaticText::SetText (ours; string by value)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(x, pos, n) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticImageSetImage = S3RE_CODE(0x0041d7c0, CStaticImage_SetImage);  // CStaticImage::SetImage (ours)
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonSetGfx = S3RE_CODE(0x0041acb0, CImageButton_SetGfxFile);   // CImageButton::SetGfxFile (ours)
constexpr std::uintptr_t kStaticFrameSet = 0x0041d9c0;      // CStaticFrame::SetFrame (ours)
constexpr std::uintptr_t kIndexedFrameSet = 0x0041dbc0;     // CStaticColorIndexedFrame::SetFrame (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextSetHighlight = S3RE_CODE(0x0041ca20, CStaticText_SetHighlight);  // CStaticText::SetHighlight (ours)
constexpr std::uintptr_t kIterIncrement = 0x00499df0;       // WCSkipListIterBase::operator++ (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);      // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kControlOnLButtonDown = 0x00418380;  // CControl::OnLButtonDown (ours)
constexpr std::uintptr_t kElementOnMessage13 = 0x00415c80;  // CScreenElement::vf12 (xor al,al; ret 0x14)
S3RE_CODE_CONSTANT std::uintptr_t kSetSelection = S3RE_CODE(0x00426f60, CListView_SetSelection);        // CListView::SetSelection (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnAssign = S3RE_CODE(0x00427600, CColumn_Assign);        // CColumn::operator= (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnDestroy = S3RE_CODE(0x004275e0, CColumn_Destroy);       // CColumn::~CColumn (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineAssign = S3RE_CODE(0x00427800, CLine_Assign);          // CLine::operator= (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineDestroy = S3RE_CODE(0x004277d0, CLine_Destroy);         // CLine::~CLine (ours)
constexpr std::uintptr_t kLayoutColumns = 0x00425150;       // CListView::LayoutColumns (ours)
constexpr std::uintptr_t kLayoutLines = 0x004252c0;         // CListView::LayoutLines
constexpr std::uintptr_t kLayoutCells = 0x004258f0;         // CListView::LayoutCells (ours)

constexpr std::uint32_t kDeleteFlag = 1;           // a scalar deleting destructor's "free the block"
constexpr std::uint32_t kRemoveChildSlot = 0x04;   // CScreenGroup slot 1
constexpr std::uint32_t kKeyColumnMask = 0xffff;
constexpr std::uint32_t kNextLineKey = 0x10000;    // the key step from one line to the next
constexpr std::int32_t kElementRect = -0xbc;       // from the element part: the element's rect
constexpr std::int32_t kControlFromElement = -0x560;  // from the element part: the CControl base

// The message of the element handlers (5 dwords by value): ListMessage,
// game/ui/ui_message_views.h.

// The inlined WCValSkipListDictIter (watcom/list_iterators.cpp).
struct CellsIter {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t dict;
    std::uint32_t current;  // the current node (its key at -8, its value at -4)
    std::uint32_t past_end;
};

std::uint32_t Type(std::uintptr_t column) { return Field<std::uint32_t>(column, off::kColumnType); }

std::uint32_t Selection(std::uintptr_t self) { return Field<std::uint32_t>(self, off::kSelection); }

void HighlightLine(std::uintptr_t self, std::uint32_t column, std::uint32_t on) {
    const std::uint32_t text = CellAs(self, CellKey(Selection(self), column), type_descriptor::kCStaticText);
    CallAt(kStaticTextSetHighlight)(text, nullptr, on);
}

// The cell's dictionary entry deleted: the cell (if any) and the entry.
void DeleteCell(std::uintptr_t self, std::uint32_t key) {
    const std::uint32_t cell = LookUpCell(self, key);
    if (cell != 0) {
        Slot<Thiscall1>(cell, 0)(cell, nullptr, kDeleteFlag);
    }
    const std::uintptr_t cells = self + off::kCells;
    std::uint32_t& searchKey = Field<std::uint32_t>(cells, off::kCellsSearchKey);
    searchKey = key;
    CallAt(kSkipRemove)(cells, nullptr, Address(&searchKey));
}

// WCValOrderedVector::removeAt(index), inlined (see the header).
void RemoveAt(std::uintptr_t vector, std::int32_t index, std::uint32_t bytes, std::uintptr_t assign,
              std::uintptr_t destroy) {
    auto& length = Field<std::uint32_t>(vector, off::kVectorLength);
    if (length == 0) {
        return;
    }
    const auto last = static_cast<std::int32_t>(length - 1);
    std::int32_t k = index < 0 ? 0 : index > last ? last : index;
    for (; k < static_cast<std::int32_t>(length - 1); ++k) {
        const std::uint32_t data = Field<std::uint32_t>(vector, off::kVectorData);
        const std::uint32_t at = data + static_cast<std::uint32_t>(k) * bytes;
        CallAt(assign)(at, nullptr, at + bytes);
    }
    CallAt<Thiscall0>(destroy)(Field<std::uint32_t>(vector, off::kVectorData) + length * bytes - bytes, nullptr);
    --length;
    --Field<std::uint32_t>(vector, off::kVectorFilled);
}

// The first line under y (the line count if none).
std::uint32_t LineAt(std::uintptr_t self, std::int32_t y) {
    std::uint32_t line = 0;
    for (; line < LineCount(self); ++line) {
        if (y < Field<std::int32_t>(LineChecked(self, line), off::kLineY)) {
            continue;
        }
        const std::uintptr_t entry = LineChecked(self, line);
        const auto height = Field<std::int32_t>(LineChecked(self, line), off::kLineHeight);
        if (y < height + Field<std::int32_t>(entry, off::kLineY)) {
            break;
        }
    }
    return line;
}

// Whether the hit column's type (bare, twice) is 0 or 1.
std::uint32_t IsStaticColumn(std::uintptr_t self, std::uint32_t column) {
    if (Type(ColumnBare(self, column)) == kStaticTextColumn) {
        return 1;
    }
    return Type(ColumnBare(self, column)) == kStaticImageColumn ? 1 : 0;
}

std::uintptr_t ListViewOf(std::uintptr_t element) { return element - off::kElement; }

}  // namespace

// Purpose: Sets the text of a list view cell (a text button, an edit field
// or a text label, by the column's type).
void __fastcall CListView_SetCellText(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text) {
    const std::uint32_t key = CellKey(line, column);
    if (Type(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column)) == kTextImageButtonColumn) {
        CallAt(kTextButtonSetText)(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCTextButton), nullptr, Address(text));
        return;
    }
    if (Type(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column)) == kEditColumn) {
        CallAt(kEditSetText)(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCEditControl), nullptr, Address(text));
        return;
    }
    auto* label = reinterpret_cast<ui::CStaticText*>(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCStaticText));
    msvc6::String copy{};
    copy.AssignSubstr(text, 0, msvc6::detail::Npos());
    using SetTextFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, msvc6::String text);
    S3RE_CALL(kStaticTextSetText, CStaticText_SetText)(label, nullptr, copy);
}

// Purpose: Sets the image of a list view cell (an image or an image button).
void __fastcall CListView_SetCellImage(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t image) {
    const std::uint32_t key = CellKey(line, column);
    if (Type(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column)) == kStaticImageColumn) {
        CallAt(kStaticImageSetImage)(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCStaticImage), nullptr, image);
        return;
    }
    if (Type(ColumnBare(reinterpret_cast<std::uintptr_t>(self), column)) == kImageButtonColumn ||
        Type(ColumnBare(reinterpret_cast<std::uintptr_t>(self), column)) == kTextImageButtonColumn) {
        CallAt(kImageButtonSetGfx)(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCImageButton), nullptr, image);
    }
}

// Purpose: Sets the frame (probably its colours) of a frame cell of a list view.
void __fastcall CListView_SetCellFrame(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t key = CellKey(line, column);
    if (Type(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column)) == kStaticFrameColumn) {
        S3RE_CALL(kStaticFrameSet, CStaticFrame_SetFrame)(CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCStaticFrame), nullptr, a,
                                                          b);
        return;
    }
    if (Type(ColumnBare(reinterpret_cast<std::uintptr_t>(self), column)) == kColorIndexedFrameColumn) {
        S3RE_CALL(kIndexedFrameSet, CStaticColorIndexedFrame_SetFrame)(
            CellAs(reinterpret_cast<std::uintptr_t>(self), key, type_descriptor::kCStaticColorIndexedFrame), nullptr, a, b, c);
    }
}

// Purpose: Selects a list view line (highlights its text cells) and tells
// the selection listener.
void __fastcall CListView_SetSelection(ui::CListView* self, void*, std::uint32_t line) {
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) != kNoLine) {
        for (std::uint32_t column = 0; column < ColumnCount(reinterpret_cast<std::uintptr_t>(self)); ++column) {
            if (Type(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column)) == kStaticTextColumn) {
                HighlightLine(reinterpret_cast<std::uintptr_t>(self), column, 0);
            }
        }
    }
    if (line != kNoLine && Field<std::uint8_t>(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line), off::kLineHidden) != 0) {
        line = kNoLine;
    }
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kSelection) = line;
    if (Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), off::kNoHighlight) == 0 && line != kNoLine) {
        for (std::uint32_t column = 0; column < ColumnCount(reinterpret_cast<std::uintptr_t>(self)); ++column) {
            if (Type(ColumnBare(reinterpret_cast<std::uintptr_t>(self), column)) == kStaticTextColumn) {
                HighlightLine(reinterpret_cast<std::uintptr_t>(self), column, 1);
            }
        }
    }
    const auto listener = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kSelectListener);
    if (listener != 0) {
        Notify(listener, reinterpret_cast<std::uintptr_t>(self), Selection(reinterpret_cast<std::uintptr_t>(self)));
    }
}

// Purpose: Called when a cell of a list view is clicked: tells the list
// view's and the column's click listeners which line and column it was.
void __fastcall CListView_OnCellClicked(ui::CListView* self, void*, std::uint32_t cell) {
    CellsIter iter{vtables::kListViewCellsIter, 0, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + off::kCells), 0, 0};
    std::uint32_t line = kNoLine;
    std::uint32_t column = kNoLine;
    while (S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment)(
               reinterpret_cast<watcom::SkipListIterBase*>(Address(&iter)), nullptr) != 0) {
        const std::uint32_t value = iter.current == 0 ? 0 : Field<std::uint32_t>(iter.current, -4);
        if (value == cell) {
            const std::uint32_t key = iter.current == 0 ? 0 : Field<std::uint32_t>(iter.current, -8);
            line = static_cast<std::uint32_t>(static_cast<std::int32_t>(key) >> 16);
            column = key & kKeyColumnMask;
            break;
        }
    }
    const auto listener = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kCellListener);
    if (listener != 0) {
        Notify(listener, reinterpret_cast<std::uintptr_t>(self), line, column);
    }
    if (Field<std::uint32_t>(ColumnChecked(reinterpret_cast<std::uintptr_t>(self), column), off::kColumnListener) != 0) {
        Notify(Field<std::uint32_t>(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column), off::kColumnListener), reinterpret_cast<std::uintptr_t>(self), line, column);
    }
}

// Purpose: Places every cell of a list view at its column and line.
std::uint32_t __fastcall CListView_LayoutCells(ui::CListView* self, void*) {
    for (std::uint32_t line = 0; line < LineCount(reinterpret_cast<std::uintptr_t>(self)); ++line) {
        RECT rect;
        rect.top = Field<LONG>(LineChecked(reinterpret_cast<std::uintptr_t>(self), line), off::kLineY);
        const std::uintptr_t entry = LineChecked(reinterpret_cast<std::uintptr_t>(self), line);
        rect.bottom = Field<LONG>(LineChecked(reinterpret_cast<std::uintptr_t>(self), line), off::kLineHeight) + Field<LONG>(entry, off::kLineY);
        for (std::uint32_t column = 0; column < ColumnCount(reinterpret_cast<std::uintptr_t>(self)); ++column) {
            rect.left = Field<LONG>(ColumnOrdered(reinterpret_cast<std::uintptr_t>(self), column), off::kColumnX);
            const std::uint32_t at = InlineIndex(ColumnsOf(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::int32_t>(column),
                                                 kColumnOrderedResize, Resize::kOrdered);
            const std::uint32_t width = InlineIndex(ColumnsOf(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::int32_t>(column),
                                                    kColumnBareResize, Resize::kBare);
            rect.right = Field<LONG>(ColumnEntry(reinterpret_cast<std::uintptr_t>(self), width), off::kColumnWidth) +
                         Field<LONG>(ColumnEntry(reinterpret_cast<std::uintptr_t>(self), at), off::kColumnX);
            const std::uint32_t cell = LookUpCell(reinterpret_cast<std::uintptr_t>(self), CellKey(line, column));
            CallAt(kElementSetRect)(cell, nullptr, Address(&rect));
        }
    }
    return LineCount(reinterpret_cast<std::uintptr_t>(self));
}

// Purpose: Handles a left click on a list view: selects the line under the
// mouse; true if a text or image cell was hit.
std::uint32_t __fastcall CListView_OnLButtonDown(std::uintptr_t element, void*, ListMessage message) {
    const std::uintptr_t self = ListViewOf(element);
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, ListMessage message);
    S3RE_CALL_AS(kControlOnLButtonDown, CControl_OnLButtonDown, MessageFn)(element + kControlFromElement, nullptr,
                                                                           message);
    if (PtInRect(&Field<RECT>(element, kElementRect), POINT{x, y}) == 0) {
        return 0;
    }
    const std::uint32_t line = LineAt(self, y);
    if (line >= LineCount(self)) {
        CallAt(kSetSelection)(self, nullptr, kNoLine);
        return 0;
    }
    std::uint32_t column = 0;
    for (; column < ColumnCount(self); ++column) {
        if (x < Field<std::int32_t>(ColumnChecked(self, column), off::kColumnX)) {
            continue;
        }
        const std::uintptr_t entry = ColumnChecked(self, column);
        if (x < Field<std::int32_t>(ColumnOrdered(self, column), off::kColumnWidth) +
                    Field<std::int32_t>(entry, off::kColumnX)) {
            break;
        }
    }
    CallAt(kSetSelection)(self, nullptr, line);
    if (column >= ColumnCount(self)) {
        return 0;
    }
    return IsStaticColumn(self, column);
}

// Purpose: Probably handles a double click on a list view: tells the
// activate listener which line (or -1) it was; true if a text or image cell
// was hit.
std::uint32_t __fastcall CListView_OnMessage13(std::uintptr_t element, void*, ListMessage message) {
    const std::uintptr_t self = ListViewOf(element);
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    std::uint32_t result = 0;
    using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, ListMessage message);
    S3RE_CALL_AS(kElementOnMessage13, CScreenElement_OnLButtonDown, MessageFn)(ElementOf(self), nullptr, message);
    if (PtInRect(&Field<RECT>(element, kElementRect), POINT{x, y}) == 0) {
        return result;
    }
    const std::uint32_t line = LineAt(self, y);
    if (line >= LineCount(self)) {
        const auto listener = Field<std::uint32_t>(self, off::kActivateListener);
        if (listener != 0) {
            Notify(listener, self, kNoLine);
        }
        return result;
    }
    std::uint32_t column = 0;
    for (; column < ColumnCount(self); ++column) {
        if (x < Field<std::int32_t>(ColumnChecked(self, column), off::kColumnX)) {
            continue;
        }
        const std::uint32_t at = InlineIndex(ColumnsOf(self), static_cast<std::int32_t>(column), kColumnOrderedResize,
                                             Resize::kOrdered);
        const std::uint32_t width = InlineIndex(ColumnsOf(self), static_cast<std::int32_t>(column),
                                                kColumnOrderedResize, Resize::kOrdered);
        if (x < Field<std::int32_t>(ColumnEntry(self, width), off::kColumnWidth) +
                    Field<std::int32_t>(ColumnEntry(self, at), off::kColumnX)) {
            break;
        }
    }
    if (column < ColumnCount(self)) {
        result = IsStaticColumn(self, column);
    }
    const auto listener = Field<std::uint32_t>(self, off::kActivateListener);
    if (listener != 0) {
        Notify(listener, self, line);
    }
    return result;
}

// Purpose: Removes a column from a list view (its cells too) and lays the
// rest out again.
void __fastcall CListView_RemoveColumn(ui::CListView* self, void*, std::uint32_t column) {
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < LineCount(reinterpret_cast<std::uintptr_t>(self)); ++line, key += kNextLineKey) {
        DeleteCell(reinterpret_cast<std::uintptr_t>(self), key);
    }
    RemoveAt(ColumnsOf(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::int32_t>(column), kColumnBytes, kColumnAssign, kColumnDestroy);
    self->LayoutColumns();
    self->LayoutCells();
}

// Purpose: Removes a line from a list view (its cells too), fixes the top
// line and the selection, and lays the rest out again.
void __fastcall CListView_RemoveLine(ui::CListView* self, void*, std::uint32_t line) {
    std::uint32_t key = line << 16;
    for (std::uint32_t column = 0; column < ColumnCount(reinterpret_cast<std::uintptr_t>(self)); ++column, ++key) {
        DeleteCell(reinterpret_cast<std::uintptr_t>(self), key);
    }
    auto& top = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine);
    if (top == static_cast<std::int32_t>(line)) {
        const auto above = static_cast<std::int32_t>(static_cast<std::uint32_t>(top) - 1);
        top = above > 0 ? above : 0;
    }
    if (Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), off::kSelection) >= static_cast<std::int32_t>(line)) {
        Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kSelection) = kNoLine;
    }
    const auto group = Field<std::uint32_t>(LineBare(reinterpret_cast<std::uintptr_t>(self), line), off::kLineGroup);
    const std::uintptr_t groupElement = group == 0 ? 0 : VirtualBase(group, off::kElementVbPtr);
    const std::uintptr_t rows = reinterpret_cast<std::uintptr_t>(self) + off::kRowsGroup;
    Slot<Thiscall1>(rows, kRemoveChildSlot)(rows, nullptr, static_cast<std::uint32_t>(groupElement));
    RemoveAt(LinesOf(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::int32_t>(line), kLineBytes, kLineAssign, kLineDestroy);
    self->LayoutLines();
    self->LayoutCells();
}

using SetTextFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                    const msvc6::String* text);
using SetImageFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                     std::uint32_t image);
using SetFrameFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                     std::uint32_t a, std::uint32_t b, std::uint32_t c);
using OneArgFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t a);
using LayoutFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx);
using HandlerFn = std::uint32_t(__fastcall*)(std::uintptr_t element, void* edx, ListMessage message);

S3RE_HOOK(0x004245c0, CListView_SetCellText, decltype(&CListView_SetCellText), Original_CListView_SetCellText, CListView_SetCellText);
S3RE_HOOK(0x004248e0, CListView_SetCellImage, decltype(&CListView_SetCellImage), Original_CListView_SetCellImage, CListView_SetCellImage);
S3RE_HOOK(0x00424ab0, CListView_SetCellFrame, decltype(&CListView_SetCellFrame), Original_CListView_SetCellFrame, CListView_SetCellFrame);
S3RE_HOOK(0x00426f60, CListView_SetSelection, decltype(&CListView_SetSelection), Original_CListView_SetSelection, CListView_SetSelection);
S3RE_HOOK(0x00427240, CListView_OnCellClicked, decltype(&CListView_OnCellClicked), Original_CListView_OnCellClicked, CListView_OnCellClicked);
S3RE_HOOK(0x004258f0, CListView_LayoutCells, decltype(&CListView_LayoutCells), Original_CListView_LayoutCells, CListView_LayoutCells);
S3RE_HOOK(0x004268d0, CListView_OnLButtonDown, HandlerFn, Original_CListView_OnLButtonDown, CListView_OnLButtonDown);
S3RE_HOOK(0x00426bb0, CListView_OnMessage13, HandlerFn, Original_CListView_OnMessage13, CListView_OnMessage13);
S3RE_HOOK(0x004242a0, CListView_RemoveColumn, decltype(&CListView_RemoveColumn), Original_CListView_RemoveColumn, CListView_RemoveColumn);
S3RE_HOOK(0x004243b0, CListView_RemoveLine, decltype(&CListView_RemoveLine), Original_CListView_RemoveLine, CListView_RemoveLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the list view at kThis with its column
// and line vectors (fake vtables, data in the buffer, small or empty), the
// element behind the vbptr +4 (and at kThis + 0x59c for the handlers),
// listeners 0 or fake objects, cells (in the dictionary slots) 0 or a fake
// object. Every callee is a recording stub; find returns a slot or 0.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kColumnData = 0x0200;  // 8 columns of 0x20 bytes
constexpr std::size_t kLineData = 0x0400;    // 8 lines of 0x14 bytes
constexpr std::size_t kSlots = 0x0600;       // 8 dictionary slots
constexpr std::size_t kCellObject = 0x0640;  // a fake cell
constexpr std::size_t kNodes = 0x0700;       // iterator nodes, 0x10 bytes each (key at +0, value at +4, node at +8)
constexpr std::size_t kNodeCount = 0x07f0;   // nodes the iterator walks
constexpr std::size_t kListener = 0x0800;    // a fake listener with 2 arguments
constexpr std::size_t kListener3 = 0x0820;   // a fake listener with 3 arguments
constexpr std::size_t kListenerTable = 0x0840;
constexpr std::uint32_t kListenerId = 0xc0000000u;
constexpr std::size_t kGroup = 0x0880;       // a line group: vbptr +4 to a fake element
constexpr std::size_t kElementPart = kThis + off::kElement;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    if (call.callee == kSkipFind) {
        return hash % 4 == 0 ? 0 : base + static_cast<std::uint32_t>(kSlots) + 4 + 4 * (hash % 8);
    }
    if (call.callee == kSkipInsert) {
        return base + static_cast<std::uint32_t>(kSlots) + 4;
    }
    if (call.callee == kColumnBareResize || call.callee == kColumnOrderedResize || call.callee == kLineBareResize ||
        call.callee == kLineOrderedResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kColumnIndexCheck || call.callee == kLineIndexCheck) {
        return hash % 8;
    }
    return (hash ^ (hash >> 9)) & 0x7fffffff;
}

// operator++ of the iterator: walks the nodes (count at kNodeCount; the
// iterator's own count of steps in its +4), recorded with its fields.
std::uint32_t __fastcall IterStub(std::uint32_t iter, void*) {
    auto* it = reinterpret_cast<CellsIter*>(static_cast<std::uintptr_t>(iter));
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    const std::uint32_t values[3] = {it->vtable, it->dict, it->current};
    kit::Record(kIterIncrement, 0, values, 3);
    const std::uint32_t step = it->unk04++;
    if (step >= *reinterpret_cast<const std::uint32_t*>(base + kNodeCount)) {
        it->current = 0;
        return 0;
    }
    it->current = base + static_cast<std::uint32_t>(kNodes + 0x10 * step + 8);
    return 1;
}

// CStaticText::SetText's string by value, recorded without its allocator
// byte (the original's is a stack address's low byte, ours 0).
std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, msvc6::String text) {
    const std::uint32_t values[3] = {Address(text.ptr), text.len, text.res};
    return kit::Record(kStaticTextSetText, self, values, 3);
}

std::uint32_t Small(test::Rng& r, std::int32_t low, std::int32_t high) {
    return static_cast<std::uint32_t>(r.Chance(1, 10) ? static_cast<std::int32_t>(r.Next32()) : r.Range(low, high));
}

void ListView(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t v : {kThis + off::kColumns, kThis + off::kLines}) {
        kit::FakeObject(b, v);
        kit::Put(b, v + off::kVectorCapacity, r.Chance(1, 2) ? 0 : r.Below(8));
        kit::Put(b, v + off::kVectorLength, r.Chance(1, 3) ? 0 : r.Below(8));
    }
    kit::Link(b, kThis + off::kColumns + off::kVectorData, kColumnData);
    kit::Link(b, kThis + off::kLines + off::kVectorData, kLineData);
    const bool noColumnListeners = r.Chance(1, 3);
    for (int k = 0; k < 8; ++k) {
        const std::size_t column = kColumnData + kColumnBytes * k;
        kit::Put(b, column + off::kColumnType, r.Below(10));
        kit::Put(b, column + off::kColumnWidth, Small(r, -5, 60));
        kit::Put(b, column + off::kColumnX, Small(r, -10, 200));
        if (noColumnListeners) {  // all or none: OnCellClicked tests one and calls another
            kit::Put(b, column + off::kColumnListener, 0);
        } else {
            kit::Link(b, column + off::kColumnListener, kListener3);
        }
        const std::size_t line = kLineData + kLineBytes * k;
        kit::Put(b, line + off::kLineHeight, Small(r, -5, 40));
        kit::Put(b, line + off::kLineY, Small(r, -10, 200));
        b[line + off::kLineHidden] = static_cast<std::uint8_t>(r.Chance(1, 3) ? r.Below(3) : 0);
        if (r.Chance(1, 4)) {
            kit::Put(b, line + off::kLineGroup, 0);
        } else {
            kit::Link(b, line + off::kLineGroup, kGroup);
        }
        if (r.Chance(1, 3)) {
            kit::Put(b, kSlots + 4 * k, 0);
        } else {
            kit::Link(b, kSlots + 4 * k, kCellObject);
        }
        kit::Put(b, kSlots + 4 * 8, 0);
        // Iterator nodes: keys of small lines/columns (sometimes negative lines), values the cell 0x1000 + k % 4.
        kit::Put(b, kNodes + 0x10 * k, (static_cast<std::uint32_t>(r.Range(-2, 4)) << 16) + r.Below(0x20000));
        kit::Put(b, kNodes + 0x10 * k + 4, 0x1000 + r.Below(4));
    }
    kit::Put(b, kNodeCount, r.Below(9));
    kit::FakeObject(b, kCellObject);
    kit::Link(b, kListener, kListenerTable);
    kit::Put(b, kListenerTable, Address(reinterpret_cast<const void*>(&kit::ThisStub<kListenerId, 0, 1>)));
    kit::FakeObject3(b, kListener3);
    kit::VbPtr(b, kGroup + 4, 0x40, 1);
    kit::VbPtr(b, kThis + off::kElementVbPtr, static_cast<std::int32_t>(off::kElement - off::kElementVbPtr), 0);
    kit::FakeObject(b, kThis + off::kRowsGroup);
    for (const std::int32_t listener : {off::kSelectListener, off::kActivateListener, off::kCellListener}) {
        if (r.Chance(1, 3)) {
            kit::Put(b, kThis + listener, 0);
        } else {
            kit::Link(b, kThis + listener, listener == off::kCellListener ? kListener3 : kListener);
        }
    }
    kit::Put(b, kThis + off::kTopLine, Small(r, -2, 6));
    kit::Put(b, kThis + off::kSelection, r.Chance(1, 3) ? kNoLine : Small(r, -2, 8));
    b[kThis + off::kNoHighlight] = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : r.Below(3));
    // The element's rect (from the element part, -0xbc).
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, kElementPart - 0xbc + 4 * k, static_cast<std::uint32_t>(k < 2 ? r.Range(-20, 100)
                                                                               : r.Range(0, 400)));
    }
}

std::uint32_t Index(test::Rng& r) {
    return static_cast<std::uint32_t>(r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-2, 9));
}

ListMessage MessageFrom(test::Rng& r) {
    ListMessage m{};
    m.unk00[0] = r.Next32();
    m.unk00[1] = r.Next32();
    m.x = static_cast<std::uint16_t>(r.Chance(1, 8) ? r.Next32() : r.Below(300));
    m.y = static_cast<std::uint16_t>(r.Chance(1, 8) ? r.Next32() : r.Below(300));
    m.unk0c[0] = r.Next32();
    m.unk0c[1] = r.Next32();
    return m;
}

struct Members {
    SetTextFn text = &CListView_SetCellText;
    SetImageFn image = &CListView_SetCellImage;
    SetFrameFn frame = &CListView_SetCellFrame;
    OneArgFn select = &CListView_SetSelection;
    OneArgFn clicked = &CListView_OnCellClicked;
    LayoutFn layout = &CListView_LayoutCells;
    HandlerFn down = &CListView_OnLButtonDown;
    HandlerFn message13 = &CListView_OnMessage13;
    OneArgFn removeColumn = &CListView_RemoveColumn;
    OneArgFn removeLine = &CListView_RemoveLine;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kSkipFind, 1>()
        .This<kSkipInsert, 1>()
        .This<kSkipRemove, 1>()
        .Cdecl<kDynamicCast, 5>()
        .This<kColumnIndexCheck, 1>()
        .This<kLineIndexCheck, 1>()
        .This<kColumnBareResize, 1>()
        .This<kColumnOrderedResize, 1>()
        .This<kLineBareResize, 1>()
        .This<kLineOrderedResize, 1>()
        .This<kTextButtonSetText, 1>()
        .This<kEditSetText, 1>()
        .This<kStringAssignSubstr, 3>()
        .This<kStaticImageSetImage, 1>()
        .This<kImageButtonSetGfx, 1>()
        .This<kStaticFrameSet, 2>()
        .This<kIndexedFrameSet, 3>()
        .This<kStaticTextSetHighlight, 1>()
        .This<kElementSetRect, 1>()
        .This<kControlOnLButtonDown, 5>()
        .This<kSetSelection, 1>()
        .This<kColumnAssign, 1>()
        .This<kColumnDestroy, 0>()
        .This<kLineAssign, 1>()
        .This<kLineDestroy, 0>()
        .This<kLayoutColumns, 0>()
        .This<kLayoutLines, 0>()
        .This<kLayoutCells, 0>();
    test::ScopedJump iter(kIterIncrement, reinterpret_cast<const void*>(&IterStub));
    test::ScopedJump setText(kStaticTextSetText, reinterpret_cast<const void*>(&SetTextStub));
    // The string argument of SetCellText: in the buffer.
    constexpr std::size_t kText = 0x0900;
    kit::Compare(
        ctx, "SetCellText", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            Original_CListView_SetCellText(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column,
                                           reinterpret_cast<const msvc6::String*>(base + kText));
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            ours.text(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, reinterpret_cast<const msvc6::String*>(base + kText));
            return 0u;
        },
        0, &Effect);
    kit::Compare(
        ctx, "SetCellImage", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            Original_CListView_SetCellImage(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            ours.image(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, r.Next32());
            return 0u;
        },
        0, &Effect);
    kit::Compare(
        ctx, "SetCellFrame", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32(), b = r.Next32();
            Original_CListView_SetCellFrame(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, b, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32(), b = r.Next32();
            ours.frame(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, b, r.Next32());
            return 0u;
        },
        0, &Effect);
    struct OneArg {
        const char* name;
        OneArgFn original;
        OneArgFn ours;
    };
    // SetSelection is a stub for the handlers; run it with its own patch removed.
    for (const OneArg& m : {OneArg{"OnCellClicked", Original_CListView_OnCellClicked, ours.clicked},
                            OneArg{"RemoveColumn", Original_CListView_RemoveColumn, ours.removeColumn},
                            OneArg{"RemoveLine", Original_CListView_RemoveLine, ours.removeLine}}) {
        kit::Compare(
            ctx, m.name, cases, ListView,
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t a = r.Chance(1, 2) ? 0x1000 + r.Below(5) : Index(r);
                m.original(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, a);
                return 0u;
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t a = r.Chance(1, 2) ? 0x1000 + r.Below(5) : Index(r);
                m.ours(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, a);
                return 0u;
            },
            0, &Effect);
    }
    kit::Compare(
        ctx, "LayoutCells", cases, ListView,
        [&](std::uintptr_t base, test::Rng&) { return Original_CListView_LayoutCells(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.layout(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); }, 0xffffffffu, &Effect);
    struct Handler {
        const char* name;
        HandlerFn original;
        HandlerFn ours;
    };
    for (const Handler& m : {Handler{"OnLButtonDown", Original_CListView_OnLButtonDown, ours.down},
                             Handler{"OnMessage13", Original_CListView_OnMessage13, ours.message13}}) {
        kit::Compare(
            ctx, m.name, cases, ListView,
            // Only AL (masked before the kit's pointer normalization).
            [&](std::uintptr_t base, test::Rng& r) {
                return m.original(base + kElementPart, nullptr, MessageFrom(r)) & 0xffu;
            },
            [&](std::uintptr_t base, test::Rng& r) { return m.ours(base + kElementPart, nullptr, MessageFrom(r)) & 0xffu; },
            0xffu, &Effect);
    }
}

// SetSelection runs with its own address free (the handlers above stub it).
void CompareSelection(test::Context& ctx, OneArgFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kSkipFind, 1>()
        .This<kSkipInsert, 1>()
        .Cdecl<kDynamicCast, 5>()
        .This<kColumnIndexCheck, 1>()
        .This<kColumnBareResize, 1>()
        .This<kLineOrderedResize, 1>()
        .This<kStaticTextSetHighlight, 1>();
    kit::Compare(
        ctx, "SetSelection", cases, ListView,
        [&](std::uintptr_t base, test::Rng& r) {
            Original_CListView_SetSelection(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, r.Chance(1, 4) ? kNoLine : Index(r));
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            ours(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, r.Chance(1, 4) ? kNoLine : Index(r));
            return 0u;
        },
        0, &Effect);
}

void __fastcall WrongText(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                          const msvc6::String* text) {
    CListView_SetCellText(self, edx, column, line, text);  // line and column swapped
}
void __fastcall WrongImage(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                           std::uint32_t image) {
    CListView_SetCellImage(self, edx, line, column, image + 1);
}
void __fastcall WrongFrame(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column, std::uint32_t a,
                           std::uint32_t b, std::uint32_t c) {
    CListView_SetCellFrame(self, edx, line, column, b, a, c);  // a and b swapped
}
void __fastcall WrongSelect(ui::CListView* self, void* edx, std::uint32_t line) {
    Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), off::kNoHighlight) ^= 1;  // the highlight flag inverted
    CListView_SetSelection(self, edx, line);
    Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), off::kNoHighlight) ^= 1;
}
void __fastcall WrongClicked(ui::CListView* self, void* edx, std::uint32_t cell) {
    CListView_OnCellClicked(self, edx, cell + 1);
}
std::uint32_t __fastcall WrongLayout(ui::CListView* self, void* edx) {
    return CListView_LayoutCells(self, edx) + 1;
}
std::uint32_t __fastcall WrongDown(std::uintptr_t element, void* edx, ListMessage message) {
    ++message.y;  // one pixel lower
    return CListView_OnLButtonDown(element, edx, message);
}
std::uint32_t __fastcall WrongMessage13(std::uintptr_t element, void* edx, ListMessage message) {
    message.x = static_cast<std::uint16_t>(message.x / 2);  // the column hit test at half the x
    return CListView_OnMessage13(element, edx, message);
}
void __fastcall WrongRemoveColumn(ui::CListView* self, void* edx, std::uint32_t column) {
    CListView_RemoveColumn(self, edx, column + 1);
}
void __fastcall WrongRemoveLine(ui::CListView* self, void* edx, std::uint32_t line) {
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), off::kSelection) -= 1;  // the selection compared one lower
    CListView_RemoveLine(self, edx, line);
}

}  // namespace

S3RE_TEST(UiListViewSetters_MatchOriginal) {
    CompareAll(ctx, Members{}, 500);
    CompareSelection(ctx, &CListView_SetSelection, 500);
}

S3RE_TEST(UiListViewSetters_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 10; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.text = &WrongText; break;
        case 1: wrong.image = &WrongImage; break;
        case 2: wrong.frame = &WrongFrame; break;
        case 3: wrong.clicked = &WrongClicked; break;
        case 4: wrong.layout = &WrongLayout; break;
        case 5: wrong.down = &WrongDown; break;
        case 6: wrong.message13 = &WrongMessage13; break;
        case 7: wrong.removeColumn = &WrongRemoveColumn; break;
        case 8: wrong.removeLine = &WrongRemoveLine; break;
        default: break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        if (k == 9) {
            CompareSelection(probe, &WrongSelect, 300);
        } else {
            CompareAll(probe, wrong, 300);
        }
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
