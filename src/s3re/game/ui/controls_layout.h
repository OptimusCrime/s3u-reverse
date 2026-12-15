#pragma once

// The controls built from a CControl and a CScreenGroup part (CGroupControl
// and what derives from it) and the image and text buttons, each up to its
// CScreenElement virtual base. The fields are the ones our code or
// re/ui_classes.md knows; the methods are the functions the original calls
// on the start of the object. Functions entered at the element (destructors,
// Draw, message handlers) stay functions (NOT_METHODS in
// tools/class_methods.py).

#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "watcom/ptr_vector.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {

#pragma pack(push, 1)

// CGroupControl: a control with children. Its parts end with a displacement
// correction (vtordisp) only in a plain CControl / CScreenGroup, so both are
// shorter here.
struct CGroupControl {
    std::uint8_t control[0x38];  // 0x00 the CControl part
    std::uint8_t group[0x7c];    // 0x38 the CScreenGroup part

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(RECT rect, std::uint32_t mostDerived);
    void SetEnabled(std::uint32_t enabled);
    // </generated methods>
};
static_assert(sizeof(CGroupControl) == 0xb4);

// CDialog: the base of the menu dialogs.
struct CDialog {
    CGroupControl base;            // 0x00
    std::uint32_t background;      // 0xb4 a GUI image, or a colour fill
    std::uint32_t default_button;  // 0xb8 clicked by Enter
    std::uint32_t cancel_button;   // 0xbc clicked by Escape

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(RECT rect, std::uint32_t background, std::uint32_t mostDerived);
    std::uint32_t SetCancelButton(std::uint32_t button);
    std::uint32_t SetDefaultButton(std::uint32_t button);
    // </generated methods>
};
static_assert(offsetof(CDialog, default_button) == 0xb8);
static_assert(sizeof(CDialog) == 0xc0);

// CListBox: a list of texts with a scroll bar.
struct CListBox {
    CGroupControl base;              // 0x000
    std::uint32_t listener;          // 0x0b4 told about a selection
    std::uint8_t unk0b8[8];
    std::uint8_t scroll_bar[0x330];  // 0x0c0 the CVScrollBar and its callback
    std::uint8_t fixed_range;        // 0x3f0
    std::uint8_t scroll_bar_allowed; // 0x3f1
    std::uint8_t pad3f2[2];
    std::uint32_t line_height;       // 0x3f4
    std::uint32_t unk3f8;
    RECT text_rect;                  // 0x3fc
    std::int32_t range;              // 0x40c
    std::int32_t first_visible;      // 0x410
    std::int32_t visible;            // 0x414
    std::int32_t selection;          // 0x418 -1 = none
    std::uint32_t max_items;         // 0x41c
    watcom::PtrVector items;         // 0x420 of msvc6::String

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddItem(std::uintptr_t item, std::uint32_t scrollTo);
    std::uint32_t Clear();
    std::uintptr_t Construct(RECT rect, std::uint32_t flags, std::uint32_t mostDerived);
    std::uint32_t GetItems();
    std::uint32_t GetSelection();
    std::uint32_t OnScrollBarMoved(std::uint32_t arg2, std::uint32_t position);
    std::uint32_t SelectString(std::uint32_t text, std::uint32_t ensureVisible);
    std::uint32_t SetItems(std::uintptr_t items);
    std::uint32_t SetSelection(std::uint32_t index, std::uint32_t ensureVisible);
    std::uint32_t UpdateLayout();
    // </generated methods>
};
static_assert(offsetof(CListBox, fixed_range) == 0x3f0);
static_assert(offsetof(CListBox, selection) == 0x418);
static_assert(offsetof(CListBox, items) + offsetof(watcom::PtrVector, length) == 0x434);

// CTextView: several lines of text with a scroll bar.
struct CTextView {
    CGroupControl base;              // 0x000
    std::uint8_t unk0b4[0x0c];
    std::uint8_t scroll_bar[0x330];  // 0x0c0 the CVScrollBar and its callback
    RECT client;                     // 0x3f0
    std::int32_t first_line;         // 0x400
    std::int32_t visible_lines;      // 0x404
    std::int32_t line_count;         // 0x408
    std::int32_t line_height;        // 0x40c
    msvc6::String text;              // 0x410
    std::uint32_t max_lines;         // 0x420 0xffffffff = no limit
    std::uint32_t unk424;
    std::uint32_t format;            // 0x428 DrawTextA's

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AppendLine(const s3re::msvc6::String* line, std::uint32_t scroll);
    std::uint32_t Clear();
    std::uintptr_t Construct(const RECT* rect, std::uint32_t flags, std::uint32_t mostDerived);
    s3re::msvc6::String* GetText(s3re::msvc6::String* result);
    std::uint32_t OnScrollBarMoved(std::uint32_t arg2, std::uint32_t line);
    std::int32_t Reflow();
    std::uint32_t ScrollTo(std::uint32_t line);
    std::uint32_t SetMaxLines(std::uint32_t maxLines);
    std::uint32_t SetText(const s3re::msvc6::String* text);
    std::uint32_t UpdateLayout();
    // </generated methods>
};
static_assert(offsetof(CTextView, client) == 0x3f0);
static_assert(offsetof(CTextView, text) == 0x410);
static_assert(offsetof(CTextView, format) == 0x428);

// CListView: a table with typed cells.
struct CListView {
    CGroupControl base;                // 0x000
    std::uint32_t selection_listener;  // 0x0b4
    std::uint32_t activate_listener;   // 0x0b8
    std::uint32_t scroll_listener;     // 0x0bc
    std::uint32_t cell_listener;       // 0x0c0 told (view, line, column)
    std::uint32_t unk0c4;
    watcom::PtrVector columns;         // 0x0c8 of ListColumn
    std::uint32_t unk0e0;
    watcom::PtrVector lines;           // 0x0e4 of CListView::CLine
    std::uint32_t unk0fc;
    std::uint8_t cells[0x78];          // 0x100 WCValSkipListDict<int, CScreenElement*>, key line << 16 | column
    std::uint32_t cell_key;            // 0x178 the key of the last lookup
    std::uint32_t unk17c;
    std::int32_t header_height;        // 0x180
    std::uint32_t default_line_height; // 0x184
    std::int32_t visible_lines;        // 0x188
    std::int32_t fully_visible_lines;  // 0x18c
    std::int32_t top_line;             // 0x190
    std::int32_t selection;            // 0x194 -1 = none
    std::uint8_t scroll_bar[0x318];    // 0x198 CVScrollBar
    std::uint8_t scroll_callback[0x18];  // 0x4b0
    std::uint8_t cell_callback[0x18];  // 0x4c8
    RECT client;                       // 0x4e0
    std::uint8_t scroll_bar_shown;     // 0x4f0
    std::uint8_t highlight_selection;  // 0x4f1
    std::uint8_t headers_shown;        // 0x4f2
    std::uint8_t pad4f3;
    CScreenGroup header_group;         // 0x4f4

    // <generated methods: python tools/class_methods.py gen>
    void AddColumn(std::uint32_t type, std::uint32_t width, std::uint32_t a, std::uint32_t listener);
    void AddColumnWithTextId(std::uint32_t textId, std::uint32_t type, std::uint32_t width, std::uint32_t a, std::uint32_t listener);
    std::uint32_t AddLine(std::uint32_t height, std::uint32_t flag);
    std::uint32_t Clear();
    std::uintptr_t Construct(const RECT* rect, std::uint32_t flags, std::uint32_t lineHeight, std::uint32_t mostDerived);
    void CreateCell(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCell(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCellEdit(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCellImageButton(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCellStaticFrame(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCellStaticText(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetCellUpDown(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetDefaultLineHeight();
    std::uint32_t GetFullyVisibleLineCount();
    std::uint32_t GetLineCount();
    std::uint32_t LayoutCells();
    void LayoutColumns();
    std::uint32_t LayoutLines();
    void OnCellClicked(std::uint32_t cell);
    std::uint32_t OnScrollBarMoved(std::uint32_t arg2, std::uint32_t top);
    std::uint32_t RemoveAllLines();
    void RemoveColumn(std::uint32_t column);
    void RemoveLine(std::uint32_t line);
    std::uint32_t ScrollTo(std::uint32_t line);
    std::uint32_t SelectLine(std::uint32_t line, std::uint32_t scroll);
    void SetCellFrame(std::uint32_t line, std::uint32_t column, std::uint32_t a, std::uint32_t b, std::uint32_t c);
    void SetCellImage(std::uint32_t line, std::uint32_t column, std::uint32_t image);
    void SetCellProgress(std::uint32_t line, std::uint32_t column, std::uint32_t maximum, std::uint32_t value);
    void SetCellText(std::uint32_t line, std::uint32_t column, const s3re::msvc6::String* text);
    void SetCellTextColor(std::uint32_t line, std::uint32_t column, std::uint32_t colour);
    void SetCellUpDown(std::uint32_t line, std::uint32_t column, std::uint32_t minimum, std::uint32_t maximum, std::uint32_t value);
    void SetColumnTooltip(std::uint32_t column, std::uint32_t textId);
    void SetSelection(std::uint32_t line);
    std::uint32_t UpdateScrollBar();
    // </generated methods>
};
static_assert(offsetof(CListView, columns) + offsetof(watcom::PtrVector, length) == 0xdc);
static_assert(offsetof(CListView, lines) + offsetof(watcom::PtrVector, length) == 0xf8);
static_assert(offsetof(CListView, cell_key) == 0x178);
static_assert(offsetof(CListView, selection) == 0x194);
static_assert(offsetof(CListView, client) == 0x4e0);
static_assert(offsetof(CListView, header_group) == 0x4f4);

// CEditControl: a line of text the player can edit.
struct CEditControl {
    std::uint8_t control[0x38];      // 0x00 the CControl part
    std::uint32_t change_functor;    // 0x38
    std::uint32_t reject_functor;    // 0x3c called for a character that is not allowed
    std::uint8_t flags[0x0c];        // 0x40 which characters and keys are allowed
    msvc6::WString text;             // 0x4c
    std::uint32_t first_visible;     // 0x5c
    std::uint32_t cursor;            // 0x60
    std::uint32_t unk64;
    std::uint32_t max_length;        // 0x68

    // <generated methods: python tools/class_methods.py gen>
    s3re::msvc6::String* GetText(s3re::msvc6::String* result);
    s3re::msvc6::WString* GetTextW(s3re::msvc6::WString* result);
    std::uint32_t NotifyRejectedChar();
    std::int32_t ScrollToCursor();
    void SetMaxLength(std::uint32_t n);
    std::uint32_t SetText(std::uint32_t text);
    std::uint32_t SetTextW(const s3re::msvc6::WString* text);
    // </generated methods>
};
static_assert(offsetof(CEditControl, text) == 0x4c);
static_assert(offsetof(CEditControl, max_length) == 0x68);

// CImageButton: a button drawn from the GUI images.
struct CImageButton {
    ButtonFields button;    // 0x00
    std::uint32_t file;     // 0x4c
    std::uint32_t normal;   // 0x50 frames, -1 = none
    std::uint32_t pressed;  // 0x54
    std::uint32_t hover;    // 0x58

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(const RECT* rect, std::uint32_t toggle, std::uint32_t file, std::uint32_t normal, std::uint32_t pressed, std::uint32_t hover, std::uint32_t mostDerived);
    std::uint32_t SetGfxFile(std::uint32_t file);
    std::uint32_t SetImages(std::uint32_t file, std::uint32_t normal, std::uint32_t pressed, std::uint32_t hover);
    // </generated methods>
};
static_assert(sizeof(CImageButton) == 0x5c);

// CTextButton: an image button with a text on it.
struct CTextButton {
    CImageButton image_button;  // 0x00
    msvc6::String text;         // 0x5c
    std::uint32_t style;        // 0x6c

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(const RECT* rect, const s3re::msvc6::String* text, std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
    std::uintptr_t ConstructTextId(const RECT* rect, std::uint32_t textId, std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
    std::uint32_t SetStyle(std::uint32_t style);
    std::uint32_t SetText(const s3re::msvc6::String* text);
    // </generated methods>
};
static_assert(offsetof(CTextButton, style) == 0x6c);

}  // namespace s3re::game::ui

namespace s3re::game {

// CDropdown: a combo box, a field that opens a list. (In s3re::game like the
// controls of ui_control_fields.h.)
struct CDropdown {
    ui::CGroupControl base;             // 0x000
    std::uint32_t listener;             // 0x0b4 told (dropdown, index) about a selection
    ui::CEditControl edit;              // 0x0b8 the field
    std::uint8_t edit_element[0x24];    // 0x124 its displacement correction and CScreenElement
    ui::CImageButton arrow;             // 0x148 image 0x20009
    std::uint8_t arrow_element[0x24];   // 0x1a4
    ui::CListBox list;                  // 0x1c8 the drop list, a child while it is open
    std::uint8_t list_element[0x30];    // 0x600
    std::uint8_t arrow_callback[0x18];  // 0x630 calls OnArrowClicked
    std::uint8_t list_callback[0x18];   // 0x648 calls OnListSelect
    std::uint8_t open;                  // 0x660 the list is shown
    std::uint8_t pad661[3];
    std::int32_t list_height;           // 0x664

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(const RECT* rect, std::uint32_t mostDerived);
    std::uint32_t OnArrowClicked(std::uint32_t arg2);
    std::uint32_t OnListSelect(std::uint32_t list, std::uint32_t index);
    std::uint32_t SetEnabled(std::uint32_t enabled);
    std::uint32_t SetItems(std::uintptr_t items);
    std::uint32_t SetSelection(std::uint32_t index);
    // </generated methods>
};
static_assert(offsetof(CDropdown, edit) == 0xb8);
static_assert(offsetof(CDropdown, arrow) == 0x148);
static_assert(offsetof(CDropdown, list) == 0x1c8);
static_assert(offsetof(CDropdown, open) == 0x660);
static_assert(offsetof(CDropdown, list_height) == 0x664);

#pragma pack(pop)

std::uint32_t __fastcall CDropdown_OnArrowClicked(CDropdown* self, void*, std::uint32_t);

}  // namespace s3re::game

#include "game/ui/group_control_methods.h"
#include "game/ui/dialog_methods.h"
#include "game/ui/list_box_methods.h"
#include "game/ui/text_view_methods.h"
#include "game/ui/list_view_methods.h"
#include "game/ui/edit_control_methods.h"
#include "game/ui/image_button_methods.h"
#include "game/ui/text_button_methods.h"
#include "game/ui/dropdown_methods.h"
