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
//   the client area (this - 0xbc; PtInRect): AL 0. The line under the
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
#include "game/ui/ui_message.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"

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
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void*, ui::Message);
// ui/ui_constant_slots.cpp
std::uint32_t __fastcall CScreenElement_OnLButtonDown(ui::CScreenElement* self, void* edx, ui::Message message);
// ui/ui_dialog_setters.cpp
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp
std::uint32_t __fastcall CListView_LayoutCells(ui::CListView* self, void*);
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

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

constexpr std::uint32_t kKeyColumnMask = 0xffff;
constexpr std::uint32_t kNextLineKey = 0x10000;    // the key step from one line to the next

// The message of the element handlers (5 dwords by value): ui::Message,
// game/ui/ui_message.h.

void HighlightLine(ui::CListView* self, std::uint32_t column, std::uint32_t on) {
    CellAs<ui::CStaticText>(self, CellKey(static_cast<std::uint32_t>(self->selection), column),
                            type_descriptor::kCStaticText)
        ->SetHighlight(on);
}

// The cell's dictionary entry deleted: the cell (if any) and the entry.
void DeleteCell(ui::CListView* self, std::uint32_t key) {
    ui::CScreenElement* const cell = LookUpCell(self, key);
    if (cell != nullptr) {
        delete cell;
    }
    self->cells.last.key = static_cast<int>(key);
    self->cells.Plain()->BaseRemove(&self->cells.last);
}

// WCValOrderedVector<Entry>::removeAt(index), inlined (see the header).
template <typename Entry>
void RemoveAt(watcom::WCValOrderedVector<Entry>& vector, std::int32_t index) {
    if (vector.length == 0) {
        return;
    }
    const auto entry = [&](std::uint32_t k) { return vector.Elements() + k; };
    const auto last = static_cast<std::int32_t>(vector.length - 1);
    std::int32_t k = index < 0 ? 0 : index > last ? last : index;
    for (; k < static_cast<std::int32_t>(vector.length - 1); ++k) {
        Entry* const at = entry(static_cast<std::uint32_t>(k));
        at->Assign(at + 1);
    }
    entry(vector.length - 1)->Destroy();
    --vector.length;
    --vector.filled;
}

// The first line under y (the line count if none).
std::uint32_t LineAt(ui::CListView* self, std::int32_t y) {
    std::uint32_t line = 0;
    for (; line < self->lines.length; ++line) {
        if (y < LineChecked(self, line).y) {
            continue;
        }
        const ListLine& entry = LineChecked(self, line);
        const auto height = LineChecked(self, line).height;
        if (y < height + entry.y) {
            break;
        }
    }
    return line;
}

// Whether the hit column's type (bare, twice) is 0 or 1.
std::uint32_t IsStaticColumn(ui::CListView* self, std::uint32_t column) {
    if (ColumnBare(self, column).type == kStaticTextColumn) {
        return 1;
    }
    return ColumnBare(self, column).type == kStaticImageColumn ? 1 : 0;
}

}  // namespace

// Purpose: Sets the text of a list view cell (a text button, an edit field
// or a text label, by the column's type).
void __fastcall CListView_SetCellText(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnChecked(self, column).type == kTextImageButtonColumn) {
        CellAs<ui::CTextButton>(self, key, type_descriptor::kCTextButton)->SetText(text);
        return;
    }
    if (ColumnOrdered(self, column).type == kEditColumn) {
        CellAs<ui::CEditControl>(self, key, type_descriptor::kCEditControl)->SetText(text);
        return;
    }
    auto* label = CellAs<ui::CStaticText>(self, key, type_descriptor::kCStaticText);
    msvc6::String copy{};
    copy.AssignSubstr(text, 0, msvc6::detail::Npos());
    S3RE_CALL(kStaticTextSetText, CStaticText_SetText)(label, nullptr, copy);
}

// Purpose: Sets the image of a list view cell (an image or an image button).
void __fastcall CListView_SetCellImage(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t image) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnChecked(self, column).type == kStaticImageColumn) {
        CellAs<ui::CStaticImage>(self, key, type_descriptor::kCStaticImage)->SetImage(image);
        return;
    }
    if (ColumnBare(self, column).type == kImageButtonColumn ||
        ColumnBare(self, column).type == kTextImageButtonColumn) {
        CellAs<ui::CImageButton>(self, key, type_descriptor::kCImageButton)->SetGfxFile(image);
    }
}

// Purpose: Sets the frame (probably its colours) of a frame cell of a list view.
void __fastcall CListView_SetCellFrame(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnOrdered(self, column).type == kStaticFrameColumn) {
        CellAs<ui::CStaticFrame>(self, key, type_descriptor::kCStaticFrame)->SetFrame(a, b);
        return;
    }
    if (ColumnBare(self, column).type == kColorIndexedFrameColumn) {
        CellAs<ui::CStaticColorIndexedFrame>(self, key, type_descriptor::kCStaticColorIndexedFrame)
            ->SetFrame(a, b, c);
    }
}

// Purpose: Selects a list view line (highlights its text cells) and tells
// the selection listener.
void __fastcall CListView_SetSelection(ui::CListView* self, void*, std::uint32_t line) {
    if (static_cast<std::uint32_t>(self->selection) != kNoLine) {
        for (std::uint32_t column = 0; column < self->columns.length; ++column) {
            if (ColumnChecked(self, column).type == kStaticTextColumn) {
                HighlightLine(self, column, 0);
            }
        }
    }
    if (line != kNoLine && LineOrdered(self, line).hidden != 0) {
        line = kNoLine;
    }
    self->selection = static_cast<std::int32_t>(line);
    if (self->no_highlight == 0 && line != kNoLine) {
        for (std::uint32_t column = 0; column < self->columns.length; ++column) {
            if (ColumnBare(self, column).type == kStaticTextColumn) {
                HighlightLine(self, column, 1);
            }
        }
    }
    ui::IndexCallback* const listener = self->selection_listener;
    if (listener != nullptr) {
        listener->Invoke(self->Element(), static_cast<std::uint32_t>(self->selection));
    }
}

// Purpose: Called when a cell of a list view is clicked: tells the list
// view's and the column's click listeners which line and column it was.
void __fastcall CListView_OnCellClicked(ui::CListView* self, void*, ui::CScreenElement* cell) {
    watcom::WCValSkipListDictIter<int, ui::CScreenElement*> iter(self->cells);
    std::uint32_t line = kNoLine;
    std::uint32_t column = kNoLine;
    while (++iter != 0) {
        // (the original's accessors give 0 without a node)
        const auto* const entry = iter.current == nullptr ? nullptr : &iter.Entry();
        if ((entry == nullptr ? nullptr : entry->value) == cell) {
            const std::int32_t key = entry == nullptr ? 0 : entry->key;
            line = static_cast<std::uint32_t>(key >> 16);
            column = static_cast<std::uint32_t>(key) & kKeyColumnMask;
            break;
        }
    }
    ui::CellCallback* const listener = self->cell_listener;
    if (listener != nullptr) {
        listener->Invoke(self->Element(), line, column);
    }
    if (ColumnChecked(self, column).click_listener != nullptr) {
        ColumnOrdered(self, column).click_listener->Invoke(self->Element(), line, column);
    }
}

// Purpose: Places every cell of a list view at its column and line.
std::uint32_t __fastcall CListView_LayoutCells(ui::CListView* self, void*) {
    for (std::uint32_t line = 0; line < self->lines.length; ++line) {
        PixelRect rect;
        rect.top = LineChecked(self, line).y;
        const ListLine& entry = LineChecked(self, line);
        rect.bottom = LineChecked(self, line).height + entry.y;
        for (std::uint32_t column = 0; column < self->columns.length; ++column) {
            rect.left = ColumnOrdered(self, column).x;
            const std::uint32_t at =
                ColumnIndexOrdered(self, column);
            const std::uint32_t width =
                ColumnIndexBare(self, column);
            rect.right = ColumnEntry(self, width).width +
                         ColumnEntry(self, at).x;
            LookUpCell(self, CellKey(line, column))->SetRect(&rect);
        }
    }
    return self->lines.length;
}

// Purpose: Handles a left click on a list view: selects the line under the
// mouse; true if a text or image cell was hit.
std::uint32_t __fastcall CListView_OnLButtonDown(ui::ElementThis<ui::CListView>* element, void*, ui::Message message) {
    auto* self = ui::ObjectFromElement<ui::CListView>(element);
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    self->CControl::OnLButtonDown(message);
    if (!PointInside(self->client, PixelPoint{x, y})) {
        return 0;
    }
    const std::uint32_t line = LineAt(self, y);
    if (line >= self->lines.length) {
        self->SetSelection(kNoLine);
        return 0;
    }
    std::uint32_t column = 0;
    for (; column < self->columns.length; ++column) {
        if (x < ColumnChecked(self, column).x) {
            continue;
        }
        const ListColumn& entry = ColumnChecked(self, column);
        if (x < ColumnOrdered(self, column).width +
                    entry.x) {
            break;
        }
    }
    self->SetSelection(line);
    if (column >= self->columns.length) {
        return 0;
    }
    return IsStaticColumn(self, column);
}

// Purpose: Probably handles a double click on a list view: tells the
// activate listener which line (or -1) it was; true if a text or image cell
// was hit.
std::uint32_t __fastcall CListView_OnMessage13(ui::ElementThis<ui::CListView>* element, void*, ui::Message message) {
    auto* self = ui::ObjectFromElement<ui::CListView>(element);
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    std::uint32_t result = 0;
    S3RE_CALL(kElementOnMessage13, CScreenElement_OnLButtonDown)(self->Element(), nullptr, message);
    if (!PointInside(self->client, PixelPoint{x, y})) {
        return result;
    }
    const std::uint32_t line = LineAt(self, y);
    if (line >= self->lines.length) {
        ui::IndexCallback* const listener = self->activate_listener;
        if (listener != nullptr) {
            listener->Invoke(self->Element(), kNoLine);
        }
        return result;
    }
    std::uint32_t column = 0;
    for (; column < self->columns.length; ++column) {
        if (x < ColumnChecked(self, column).x) {
            continue;
        }
        const std::uint32_t at =
            ColumnIndexOrdered(self, column);
        const std::uint32_t width =
            ColumnIndexOrdered(self, column);
        if (x < ColumnEntry(self, width).width +
                    ColumnEntry(self, at).x) {
            break;
        }
    }
    if (column < self->columns.length) {
        result = IsStaticColumn(self, column);
    }
    ui::IndexCallback* const listener = self->activate_listener;
    if (listener != nullptr) {
        listener->Invoke(self->Element(), line);
    }
    return result;
}

// Purpose: Removes a column from a list view (its cells too) and lays the
// rest out again.
void __fastcall CListView_RemoveColumn(ui::CListView* self, void*, std::uint32_t column) {
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < self->lines.length; ++line, key += kNextLineKey) {
        DeleteCell(self, key);
    }
    RemoveAt(self->columns, static_cast<std::int32_t>(column));
    self->LayoutColumns();
    self->LayoutCells();
}

// Purpose: Removes a line from a list view (its cells too), fixes the top
// line and the selection, and lays the rest out again.
void __fastcall CListView_RemoveLine(ui::CListView* self, void*, std::uint32_t line) {
    std::uint32_t key = line << 16;
    for (std::uint32_t column = 0; column < self->columns.length; ++column, ++key) {
        DeleteCell(self, key);
    }
    auto& top = self->top_line;
    if (top == static_cast<std::int32_t>(line)) {
        const auto above = static_cast<std::int32_t>(static_cast<std::uint32_t>(top) - 1);
        top = above > 0 ? above : 0;
    }
    if (self->selection >= static_cast<std::int32_t>(line)) {
        self->selection = kNoLine;
    }
    ui::CScreenGroup* const cells = LineBare(self, line).cells;
    self->RemoveChild(cells == nullptr ? nullptr : cells->Element());
    RemoveAt(self->lines, static_cast<std::int32_t>(line));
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
using HandlerFn = std::uint32_t(__fastcall*)(std::uintptr_t element, void* edx, ui::Message message);

S3RE_HOOK(0x004245c0, CListView_SetCellText, decltype(&CListView_SetCellText), Original_CListView_SetCellText, CListView_SetCellText);
S3RE_HOOK(0x004248e0, CListView_SetCellImage, decltype(&CListView_SetCellImage), Original_CListView_SetCellImage, CListView_SetCellImage);
S3RE_HOOK(0x00424ab0, CListView_SetCellFrame, decltype(&CListView_SetCellFrame), Original_CListView_SetCellFrame, CListView_SetCellFrame);
S3RE_HOOK(0x00426f60, CListView_SetSelection, decltype(&CListView_SetSelection), Original_CListView_SetSelection, CListView_SetSelection);
S3RE_HOOK(0x00427240, CListView_OnCellClicked, decltype(&CListView_OnCellClicked), Original_CListView_OnCellClicked, CListView_OnCellClicked);
S3RE_HOOK(0x004258f0, CListView_LayoutCells, decltype(&CListView_LayoutCells), Original_CListView_LayoutCells, CListView_LayoutCells);
S3RE_HOOK(0x004268d0, CListView_OnLButtonDown, decltype(&CListView_OnLButtonDown), Original_CListView_OnLButtonDown, CListView_OnLButtonDown);
S3RE_HOOK(0x00426bb0, CListView_OnMessage13, decltype(&CListView_OnMessage13), Original_CListView_OnMessage13, CListView_OnMessage13);
S3RE_HOOK(0x004242a0, CListView_RemoveColumn, decltype(&CListView_RemoveColumn), Original_CListView_RemoveColumn, CListView_RemoveColumn);
S3RE_HOOK(0x004243b0, CListView_RemoveLine, decltype(&CListView_RemoveLine), Original_CListView_RemoveLine, CListView_RemoveLine);

}  // namespace s3re::game
