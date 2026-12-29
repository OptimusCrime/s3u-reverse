// CListView::CreateCell (0x00425ca0; Dirk\dialog.cpp, wip/listview-r10):
// (line, col) ret 8, thiscall on the list view's start (fields and the
// operator[] variants "checked", "bare", "ordered":
// game/ui/list_view_access.h). No caller uses EAX.
//
// The cell's rect: left = the client's left (+0x4e0) for column 0, else the
// previous column's x + width (+0x14, +8; checked); right = left + the
// column's width; top = the client's top (+0x4e4) for line 0, else the
// previous line's y + height (+8, +4; checked); bottom = top + the line's
// height. Then by the column's type (checked) a control of the type's
// class is made with operator new (block sizes below) and its constructor;
// a null result throws Win32::ThrowOutOfMemory 0x610960(expression,
// dialog.cpp, line):
//   0 CStaticText 0x44 (0x41c3e0(&rect, &caption, the column's +0xc
//     (checked), probably the font)): "lpText" 0xf27.
//   1 CStaticImage 0x24 (0x41d7a0(&rect, -1)), 5 CStaticFrame 0x28
//     (0x41d960(&rect, -1, -1)), 8 CStaticColorIndexedFrame 0x2c
//     (0x41db90(&rect, -1, -1, 0)): "lpCell" 0xf34 / 0xf39 / 0xf3e.
//   2 CEditControl 0x90 (0x418820(rect by value, string("") by value
//     (0x401a10 with n = -1), 1)): "lpEdit" 0xf2c; then its slot 0 with 1.
//   3 CImageButton 0x80 (0x41abe0(&rect, the column's +0xc (ordered),
//     -1, 0, 1, -1, 1)): "lpButton" 0xf43.
//   4 CTextButton 0x94 (0x41b470(&rect, &caption, the column's +0xc
//     (ordered), 0x20001, 1)): "lpButton" 0xf4a.
//   6 CUpDown 0x244 (0x422830(&rect, 0, 0, 1)): "lpUpDown" 0xf51.
//   7 CProgressBar 0x12c (0x422ef0(&rect, 1)): "lpCell" 0xf59 (tested on
//     its element, after the vbptr).
//   Others: no control; the cell is the column index itself (as the
//   original stores it).
// Buttons and the edit field get the list view's cell callback (+0x4c8) as
// their listener (+0x38), the up-down field as its listener (+0xb4); those
// and the up-down field get the column's tooltip (+0x10; ordered, the
// up-down's bare) through CControl::SetTooltipTextId 0x418330. The cell is
// the control's CScreenElement (behind the vbptr for the controls with a
// virtual base); the images, frames, up-down and progress bar get slot 6
// (SetFlag1F) with 1. The cell is stored in its dictionary slot (key
// (line << 16) + col; find or insert; a failed insert writes address 0)
// and added to the line's group (+0x10; bare; slot 0).
// The captions (types 0 and 4) are empty strings made as string("") is in
// the original: caption, a temporary assigned "" (0x7a7868), a second one
// assigned from it (0x401d60 with -1), the caption assigned from that, both
// freed; their allocator bytes are the low byte of the new block (type 0)
// or of `col` (type 4), whose argument slot they share; the caption is
// destroyed after the constructor (inlined: erase, _Tidy(true)). The three
// padding bytes after a caption's (and the edit field's string argument's)
// allocator byte are stack leftovers in the original and 0 in ours; the
// constructors never read them (left out of the comparisons).
// Unwinding: where the original's frame has an unwind state for the new
// block (types 0, 2, 3, 4, 6, 7; not 1, 5, 8) a throwing constructor frees
// the block (after the caption's destructor); ours does the same with a
// __finally.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_captions.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/win32_errors.cpp
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/ui_text_control_constructors.cpp

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers
using msvc6::String;
using ui::DestroyCaption;
using ui::MakeCaption;

constexpr std::uint32_t kStaticTextBytes = sizeof(ui::CStaticText);  // 0x44
constexpr std::uint32_t kStaticImageBytes = sizeof(ui::CStaticImage);  // 0x24
constexpr std::uint32_t kStaticFrameBytes = sizeof(ui::CStaticFrame);  // 0x28
constexpr std::uint32_t kIndexedFrameBytes = sizeof(ui::CStaticColorIndexedFrame);  // 0x2c
constexpr std::uint32_t kEditBytes = sizeof(ui::CEditControl);  // 0x90
constexpr std::uint32_t kImageButtonBytes = sizeof(ui::CImageButton);  // 0x80
constexpr std::uint32_t kTextButtonBytes = sizeof(ui::CTextButton);  // 0x94
constexpr std::uint32_t kUpDownBytes = sizeof(CUpDown);  // 0x244
constexpr std::uint32_t kProgressBytes = sizeof(ui::CProgressBar);  // 0x12c

// dialog.cpp lines of the out-of-memory checks.
constexpr std::uint32_t kTextLine = 0xf27;
constexpr std::uint32_t kEditLine = 0xf2c;
constexpr std::uint32_t kImageLine = 0xf34;
constexpr std::uint32_t kFrameLine = 0xf39;
constexpr std::uint32_t kIndexedFrameLine = 0xf3e;
constexpr std::uint32_t kImageButtonLine = 0xf43;
constexpr std::uint32_t kTextButtonLine = 0xf4a;
constexpr std::uint32_t kUpDownLine = 0xf51;
constexpr std::uint32_t kProgressLine = 0xf59;

constexpr std::uint32_t kNone = 0xffffffffu;      // the constructors' "no image / colour" arguments
constexpr std::uint32_t kTextButtonStyle = 0x20001;

// The tail of the edit field and the image button (shared in the original):
// both are controls that tell the list view of a click.
ui::CScreenElement* FinishControl(ui::CListView* self, ui::CControl* control, ui::SenderCallback*& listener,
                                  std::uint32_t column) {
    listener = &self->cell_callback;
    control->SetTooltipTextId(ColumnOrdered(self, column).tooltip_text);
    return control == nullptr ? nullptr : control->Element();
}

}  // namespace

// Purpose: Creates the control of one list view cell (by its column's type),
// places it and adds it to its line.
void ui::CListView::CreateCell(std::uint32_t line, std::uint32_t column) {
    const PixelRect& client = this->client;
    PixelRect rect;
    if (column == 0) {
        rect.left = client.left;
    } else {
        const ListColumn& previous = ColumnChecked(this, column - 1);
        rect.left = ColumnChecked(this, column - 1).width +
                    previous.x;
    }
    rect.right = ColumnChecked(this, column).width + rect.left;
    if (line == 0) {
        rect.top = client.top;
    } else {
        const ListLine& previous = LineChecked(this, line - 1);
        rect.top = LineChecked(this, line - 1).height + previous.y;
    }
    rect.bottom = LineChecked(this, line).height + rect.top;

    ui::CScreenElement* cell = nullptr;
    switch (ColumnChecked(this, column).type) {
    case kStaticTextColumn: {
        String caption;
        MakeCaption(&caption);
        cell = new ui::CStaticText(&rect, &caption, ColumnChecked(this, column).image);
        break;
    }
    case kStaticImageColumn:
        cell = new ui::CStaticImage(&rect, kNone);
        cell->SetFlag1F(1);
        break;
    case kEditColumn: {
        const String text = texts::kEmpty.c_str();
        auto* const edit = new ui::CEditControl(rect, &text);
        edit->SetEnabled(1);
        cell = FinishControl(this, edit, edit->change_functor, column);
        break;
    }
    case kImageButtonColumn: {
        auto* const button = new ui::CImageButton(&rect, ColumnOrdered(this, column).image, kNone, 0, 1, kNone);
        cell = FinishControl(this, button, button->click_functor, column);
        break;
    }
    case kTextImageButtonColumn: {
        String caption;
        MakeCaption(&caption);
        auto* const button =
            new ui::CTextButton(&rect, &caption, ColumnOrdered(this, column).image, kTextButtonStyle);
        cell = FinishControl(this, button, button->click_functor, column);
        break;
    }
    case kStaticFrameColumn:
        cell = new ui::CStaticFrame(&rect, kNone, kNone);
        cell->SetFlag1F(1);
        break;
    case kUpDownColumn: {
        auto* const upDown = new CUpDown(&rect, 0, 0);
        upDown->listener = &cell_callback;
        upDown->SetTooltipTextId(ColumnBare(this, column).tooltip_text);
        cell = upDown->Element();
        cell->SetFlag1F(1);
        break;
    }
    case kProgressColumn:
        cell = (new ui::CProgressBar(&rect))->Element();
        cell->SetFlag1F(1);
        break;
    case kColorIndexedFrameColumn:
        cell = new ui::CStaticColorIndexedFrame(&rect, kNone, kNone, 0u);
        cell->SetFlag1F(1);
        break;
    default:
        break;  // (no such type)
    }

    *static_cast<ui::CScreenElement* volatile*>(CellSlot(this, CellKey(line, column))) = cell;
    LineBare(this, line).cells->AddChild(cell);
}

S3RE_METHOD(0x00425ca0, ui::CListView::CreateCell);

}  // namespace s3re::game
