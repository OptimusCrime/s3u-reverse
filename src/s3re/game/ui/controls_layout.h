#pragma once

// The controls built from a CControl and a CScreenGroup part (CGroupControl
// and what derives from it) and the image and text buttons, each up to its
// CScreenElement virtual base. The fields are the ones our code or
// re/ui_classes.md knows; the methods are the functions the original calls
// on the start of the object. Functions entered at the element (destructors,
// Draw, message handlers) stay functions (NOT_METHODS in
// tools/class_methods.py).

#include "game/graphics/gfx_records.h"
#include "game/ui/functors.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "watcom/ptr_vector.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct CButton;
struct CUpDown;
}

namespace s3re::game::ui {

struct CEditControl;

// CDialog: the base of the menu dialogs.
struct CDialog : CGroupControl {
    CDialog(PixelRect place, gfx::GfxDword image);           // 0x427850
    virtual ~CDialog() noexcept(false);                 // 0x42a0a0
    std::uint32_t SetParent(CScreenGroup* newParent) override;                            // slot 1: 0x427d20
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;  // slot 11: 0x427b80
    std::uint32_t OnKeyDown(Message message) override;                                    // slot 17: 0x427940

    gfx::GfxDword background;      // 0xb4 a GUI image, or a colour fill (no valid image)
    s3re::game::CButton* default_button;  // 0xb8 clicked by Enter
    s3re::game::CButton* cancel_button;   // 0xbc clicked by Escape

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CDialog* Construct(s3re::PixelRect rect, s3re::game::gfx::GfxDword background, std::uint32_t mostDerived);
    void Destroy();
    void SetCancelButton(s3re::game::CButton* button);
    s3re::game::CButton* SetDefaultButton(s3re::game::CButton* button);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDialog, default_button) == 0xb8);
static_assert(sizeof(void*) != 4 || sizeof(CDialog) == 0xe4);

// CImageButton (vtables 0x655f94, the element's 0x655f10): a button drawn
// from the GUI images. Its destructor is ~CButton's.
struct CImageButton : CButton {
    CImageButton(const PixelRect* place, std::uint32_t isToggle, std::uint32_t gfxFile, std::uint32_t normalFrame,
                 std::uint32_t pressedFrame, std::uint32_t hoverFrame);  // 0x41abe0
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41ad70
    std::uint32_t OnMouseEnter(Message message) override;       // slot 23: 0x41acf0
    std::uint32_t OnMouseLeave(Message message) override;       // slot 24: 0x41ad30

    std::uint32_t file;     // 0x4c
    std::uint32_t normal;   // 0x50 frames, -1 = none
    std::uint32_t pressed;  // 0x54
    std::uint32_t hover;    // 0x58

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CImageButton* Construct(const s3re::PixelRect* rect, std::uint32_t toggle, std::uint32_t file, std::uint32_t normal, std::uint32_t pressed, std::uint32_t hover, std::uint32_t mostDerived);
    void SetGfxFile(std::uint32_t file);
    std::uint32_t SetImages(std::uint32_t file, std::uint32_t normal, std::uint32_t pressed, std::uint32_t hover);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CImageButton) == 0x80);

// CAnimatedButton (vtables 0x656034, the element's 0x655fb0): a button that
// cycles through its images. Its destructor is ~CButton's.
struct CAnimatedButton : CButton {
    CAnimatedButton(const PixelRect* place, std::uint32_t isToggle, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                    std::uint32_t d);                           // 0x41b0a0
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41b2b0
    std::uint32_t OnTimer() override;                           // slot 21: 0x41b1b0

    std::int32_t state;          // 0x4c the current sequence: 0 idle, 1 pressed, 2 / 3 the changes to them
    std::int32_t frame;          // 0x50 the frame shown, counting down; -1: none
    std::uint32_t sequences[4];  // 0x54 GFX sequence ids by state, -1 = none

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CAnimatedButton* Construct(const s3re::PixelRect* rect, std::uint32_t toggle, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CAnimatedButton) == 0x88);

// The static controls without a text: an element and what it draws.
struct CStaticImage : CStaticControl {
    CStaticImage(const PixelRect* place, std::uint32_t picture);  // 0x41d7a0
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41d7d0

    std::uint32_t image;  // 0x20

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CStaticImage* Construct(const s3re::PixelRect* rect, std::uint32_t image);
    void SetImage(std::uint32_t image);
    // </generated methods>
};
struct CStaticSurface : CStaticControl {
    explicit CStaticSurface(const PixelRect* place);          // 0x41dd60
    virtual ~CStaticSurface() noexcept(false);           // 0x41dea0
    std::uint32_t Draw(framework::CSurface* target, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41df40

    framework::COffscreenSurface* surface;  // 0x20 its off-screen surface (made by Construct)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CStaticSurface* Construct(const s3re::PixelRect* rect);
    void Destroy();
    s3re::game::framework::CSurface* GetSurface();
    // </generated methods>
};
struct CStaticFrame : CStaticControl {
    CStaticFrame(const PixelRect* place, std::uint32_t gfxFile, std::uint32_t gfxFrame);  // 0x41d960
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41d9e0

    std::uint32_t file;   // 0x20 the GFX file
    std::uint32_t frame;  // 0x24

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CStaticFrame* Construct(const s3re::PixelRect* rect, std::uint32_t file, std::uint32_t frame);
    void SetFrame(std::uint32_t file, std::uint32_t frame);
    // </generated methods>
};
struct CStaticColorIndexedFrame : CStaticControl {
    CStaticColorIndexedFrame(const PixelRect* place, std::uint32_t gfxFile, std::uint32_t gfxFrame,
                             std::uint32_t palette);  // 0x41db90
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41dbe0

    std::uint32_t file;    // 0x20
    std::uint32_t frame;   // 0x24
    std::uint32_t colour;  // 0x28 probably which palette

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CStaticColorIndexedFrame* Construct(const s3re::PixelRect* rect, std::uint32_t file, std::uint32_t frame, std::uint32_t colour);
    void SetFrame(std::uint32_t file, std::uint32_t frame, std::uint32_t colour);
    // </generated methods>
};

}  // namespace s3re::game::ui

namespace s3re::game {

// CVScrollBar: a vertical scroll bar.
struct CVScrollBar : ui::CGroupControl {
    CVScrollBar(const PixelRect* place, std::uint32_t unused);       // 0x41df70
    virtual ~CVScrollBar() noexcept(false);                     // 0x41f010
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41e580
    std::uint32_t OnLButtonDown(ui::Message message) override;  // slot 12: 0x41e470
    std::uint32_t OnMoved(const PixelRect* rect, const std::int32_t* delta) override;    // slot 28: 0x41e9e0
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x41e940

    // A CImageButton with the displacement correction and element of its own
    // most derived object.
    struct Button {
        ui::WithElement<ui::CImageButton> button;
    };

    ui::IndexCallback* scroll_functor;    // 0x0b4 told (element, position)
    Button buttons[4];           // 0x0b8 images 0x20006, 0x20005 (the two children), 0x20007, 0x20008
    ui::CDefaultFunctor<CVScrollBar> button_callback;    // 0x2b8 calls OnButtonClicked
    PixelRect track;                  // 0x2d0 between the two buttons
    std::int32_t range;          // 0x2e0
    std::int32_t position;       // 0x2e4
    std::int32_t page;           // 0x2e8 the visible part
    std::uint32_t unk2ec;        // 0x2ec 0x1111 after construction (the elements' fill colour)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CVScrollBar* Construct(const s3re::PixelRect* rect, std::uint32_t unused, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t GetPosition() const;
    void OnButtonClicked(const s3re::game::ui::CScreenElement* sender);
    std::uint32_t ScrollBy(std::int32_t delta);
    void SetPosition(std::int32_t position);
    void SetRange(std::int32_t position, std::int32_t range, std::int32_t page);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CVScrollBar, scroll_functor) == 0xb4);
static_assert(sizeof(void*) != 4 || offsetof(CVScrollBar, buttons[1]) == 0x138);
static_assert(sizeof(void*) != 4 || offsetof(CVScrollBar, button_callback) == 0x2b8);
static_assert(sizeof(void*) != 4 || offsetof(CVScrollBar, range) == 0x2e0);
static_assert(sizeof(void*) != 4 || sizeof(CVScrollBar) == 0x314);

}  // namespace s3re::game

namespace s3re::game::ui {

// CProgressBar: a bar with a text.
struct CProgressBar : CGroupControl {
    explicit CProgressBar(const PixelRect* place);           // 0x422ef0
    virtual ~CProgressBar() noexcept(false);            // 0x429c70
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x4232f0

    CStaticText text;             // 0x0b4
    std::uint32_t bar_colour;     // 0x0f8
    std::uint32_t back_colour;    // 0x0fc
    std::uint32_t value;          // 0x100
    std::uint32_t maximum;        // 0x104

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CProgressBar* Construct(const s3re::PixelRect* rect, std::uint32_t mostDerived);
    void Destroy();
    void SetProgress(std::uint32_t maximum, std::uint32_t value);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CProgressBar, bar_colour) == 0xf8);
static_assert(sizeof(void*) != 4 || sizeof(CProgressBar) == 0x12c);

// CListBox: a list of texts with a scroll bar.
struct CListBox : CGroupControl {
    CListBox(PixelRect place, std::uint32_t flags);          // 0x41ea20
    virtual ~CListBox() noexcept(false);                // 0x421fc0
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41f700
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;       // slot 11: 0x420340
    std::uint32_t OnLButtonDown(Message message) override;                          // slot 12: 0x4203f0
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x4204d0

    using ItemVector = watcom::WCValOrderedVector<msvc6::String>;

    ui::IndexCallback* listener;          // 0x0b4 told about a selection
    ui::IndexCallback* scroll_listener;   // 0x0b8 told (list box, first visible item)
    std::uint32_t background_colour; // 0x0bc
    ui::WithElement<CVScrollBar> scroll_bar;          // 0x0c0
    std::uint8_t scroll_bar_element_end[0x4];
    ui::CScrollFunctor<ui::CListBox> scroll_callback;        // 0x3d8 calls OnScrollBarMoved
    std::uint8_t fixed_range;        // 0x3f0
    std::uint8_t scroll_bar_allowed; // 0x3f1
    std::uint8_t pad3f2[2];
    std::uint32_t line_height;       // 0x3f4
    std::uint32_t text_height;       // 0x3f8
    PixelRect text_rect;                  // 0x3fc
    std::int32_t range;              // 0x40c
    std::int32_t first_visible;      // 0x410
    std::int32_t visible;            // 0x414
    std::int32_t selection;          // 0x418 -1 = none
    std::uint32_t max_items;         // 0x41c
    ItemVector items;                // 0x420 (its grow at 0x438)
    std::uint8_t pad43c[4];

    // <generated methods: python tools/class_methods.py gen>
    void AddItem(const s3re::msvc6::String* item, std::uint32_t scrollTo);
    std::uint32_t Clear();
    s3re::game::ui::CListBox* Construct(s3re::PixelRect rect, std::uint32_t flags, std::uint32_t mostDerived);
    void Destroy();
    s3re::watcom::StringVector* GetItems();
    std::uint32_t GetSelection();
    std::uint32_t OnScrollBarMoved(std::uintptr_t arg2, std::uint32_t position);
    void SelectString(const s3re::msvc6::String* text, std::uint32_t ensureVisible);
    void SetItems(const s3re::watcom::VectorBase* items);
    void SetSelection(std::uint32_t index, std::uint32_t ensureVisible);
    std::uint32_t UpdateLayout();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CListBox, fixed_range) == 0x3f0);
static_assert(sizeof(void*) != 4 || offsetof(CListBox, selection) == 0x418);
static_assert(sizeof(void*) != 4 || offsetof(CListBox, items) + offsetof(CListBox::ItemVector, length) == 0x434);

// CTextView: several lines of text with a scroll bar.
struct CTextView : CGroupControl {
    CTextView(const PixelRect* place, std::uint32_t flags);  // 0x420510
    virtual ~CTextView() noexcept(false);               // 0x42a380
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x4212b0
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;       // slot 11: 0x421a20
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x421bb0

    ui::IndexCallback* scroll_listener;       // 0x0b4 told (view, first line)
    std::uint32_t background_colour; // 0x0b8
    std::uint32_t unk0bc;
    ui::WithElement<CVScrollBar> scroll_bar;          // 0x0c0
    std::uint8_t scroll_bar_element_end[0x4];
    ui::CScrollFunctor<ui::CTextView> scroll_callback;        // 0x3d8 calls OnScrollBarMoved
    PixelRect client;                     // 0x3f0
    std::int32_t first_line;         // 0x400
    std::int32_t visible_lines;      // 0x404
    std::int32_t line_count;         // 0x408
    std::int32_t line_height;        // 0x40c
    msvc6::String text;              // 0x410
    std::uint32_t max_lines;         // 0x420 0xffffffff = no limit
    std::uint8_t word_wrap;          // 0x424
    std::uint8_t pad425[3];
    std::uint32_t format;            // 0x428 DrawTextA's
    std::uint8_t pad42c[4];

    // <generated methods: python tools/class_methods.py gen>
    void AppendLine(const s3re::msvc6::String* line, std::uint32_t scroll);
    std::uint32_t Clear();
    s3re::game::ui::CTextView* Construct(const s3re::PixelRect* rect, std::uint32_t flags, std::uint32_t mostDerived);
    void Destroy();
    s3re::msvc6::String* GetText(s3re::msvc6::String* result);
    std::uint32_t OnScrollBarMoved(std::uintptr_t arg2, std::uint32_t line);
    std::int32_t Reflow();
    std::uint32_t ScrollTo(std::uint32_t line);
    void SetMaxLines(std::uint32_t maxLines);
    std::uint32_t SetText(const s3re::msvc6::String* text);
    std::uint32_t UpdateLayout();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CListBox) == 0x464);
static_assert(sizeof(void*) != 4 || sizeof(CTextView) == 0x454);
static_assert(sizeof(void*) != 4 || offsetof(CTextView, client) == 0x3f0);
static_assert(sizeof(void*) != 4 || offsetof(CTextView, text) == 0x410);
static_assert(sizeof(void*) != 4 || offsetof(CTextView, format) == 0x428);

// CListView: a table with typed cells.
using CellDict = watcom::WCValSkipListDict<int, CScreenElement*>;
struct CListView : CGroupControl {
    CListView(const PixelRect* place, std::uint32_t flags, std::uint32_t lineHeight);  // 0x423540
    virtual ~CListView() noexcept(false);                                         // 0x423870
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x4267c0
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;       // slot 11: 0x4273f0
    std::uint32_t OnLButtonDown(Message message) override;                          // slot 12: 0x4268d0
    std::uint32_t OnMessage13(Message message) override;                            // slot 14: 0x426bb0
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x4268c0

    ui::IndexCallback* selection_listener;  // 0x0b4
    ui::IndexCallback* activate_listener;   // 0x0b8
    ui::IndexCallback* scroll_listener;     // 0x0bc
    ui::CellCallback* cell_listener;       // 0x0c0 told (view, line, column)
    std::uint32_t background_colour;   // 0x0c4
    ColumnVector columns;              // 0x0c8
    LineVector lines;                  // 0x0e4
    CellDict cells;                    // 0x100 key: line << 16 | column
    std::int32_t header_height;        // 0x180
    std::uint32_t default_line_height; // 0x184
    std::int32_t visible_lines;        // 0x188
    std::int32_t fully_visible_lines;  // 0x18c
    std::int32_t top_line;             // 0x190
    std::int32_t selection;            // 0x194 -1 = none
    ui::WithElement<CVScrollBar> scroll_bar;            // 0x198
    std::uint8_t scroll_bar_element_end[0x4];
    ui::CScrollFunctor<ui::CListView> scroll_callback;          // 0x4b0 calls OnScrollBarMoved
    ui::CDefaultFunctor<ui::CListView> cell_callback;            // 0x4c8 calls OnCellClicked
    PixelRect client;                       // 0x4e0
    std::uint8_t scroll_bar_shown;     // 0x4f0
    std::uint8_t no_highlight;         // 0x4f1 the selected line is not highlighted
    std::uint8_t headers_shown;        // 0x4f2
    std::uint8_t pad4f3;
    ui::WithElement<CScreenGroup> header_group;  // 0x4f4
    std::uint8_t pad594[4];

    // <generated methods: python tools/class_methods.py gen>
    void AddColumn(std::uint32_t type, std::uint32_t width, std::uint32_t a, s3re::game::ui::CellCallback* listener);
    void AddColumnWithTextId(std::uint32_t textId, std::uint32_t type, std::uint32_t width, std::uint32_t a, s3re::game::ui::CellCallback* listener);
    void AddLine(std::uint32_t height, std::uint32_t flag);
    std::uint32_t Clear();
    s3re::game::ui::CListView* Construct(const s3re::PixelRect* rect, std::uint32_t flags, std::uint32_t lineHeight, std::uint32_t mostDerived);
    void CreateCell(std::uint32_t line, std::uint32_t column);
    void Destroy();
    s3re::game::ui::CScreenElement* GetCell(std::uint32_t line, std::uint32_t column);
    s3re::game::ui::CEditControl* GetCellEdit(std::uint32_t line, std::uint32_t column);
    s3re::game::ui::CImageButton* GetCellImageButton(std::uint32_t line, std::uint32_t column);
    s3re::game::ui::CStaticFrame* GetCellStaticFrame(std::uint32_t line, std::uint32_t column);
    s3re::game::ui::CStaticText* GetCellStaticText(std::uint32_t line, std::uint32_t column);
    s3re::game::CUpDown* GetCellUpDown(std::uint32_t line, std::uint32_t column);
    std::uint32_t GetDefaultLineHeight();
    std::uint32_t GetFullyVisibleLineCount();
    std::uint32_t GetHeaderHeight() const;
    std::uint32_t GetLineCount();
    std::uint32_t LayoutCells();
    void LayoutColumns();
    std::uint32_t LayoutLines();
    void OnCellClicked(s3re::game::ui::CScreenElement* cell);
    std::uint32_t OnScrollBarMoved(std::uintptr_t arg2, std::uint32_t top);
    void RemoveAllLines();
    void RemoveColumn(std::uint32_t column);
    void RemoveLine(std::uint32_t line);
    std::uint32_t ScrollTo(std::uint32_t line);
    void SelectLine(std::uint32_t line, std::uint32_t scroll);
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
static_assert(sizeof(void*) != 4 || offsetof(CListView, columns) + offsetof(ColumnVector, length) == 0xdc);
static_assert(sizeof(void*) != 4 || offsetof(CListView, lines) + offsetof(LineVector, length) == 0xf8);
static_assert(sizeof(void*) != 4 || offsetof(CListView, cells) + offsetof(CellDict, last) == 0x178);
static_assert(sizeof(void*) != 4 || sizeof(CListView) == 0x5bc);
static_assert(sizeof(void*) != 4 || offsetof(CListView, selection) == 0x194);
static_assert(sizeof(void*) != 4 || offsetof(CListView, client) == 0x4e0);
static_assert(sizeof(void*) != 4 || offsetof(CListView, header_group) == 0x4f4);

// CEditControl (vtables 0x655dbc, the element's 0x655d38): a line of text the
// player can edit.
struct CEditControl : CControl {
    CEditControl(PixelRect place, const msvc6::String* startText);   // 0x418820
    virtual ~CEditControl() noexcept(false);                    // 0x421f50
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x419b80
    std::uint32_t OnLButtonDown(Message message) override;      // slot 12: 0x419b30
    std::uint32_t OnKeyDown(Message message) override;          // slot 17: 0x418fe0
    std::uint32_t OnChar(Message message) override;             // slot 19: 0x419280
    std::uint32_t OnFocusChanged(std::uint32_t focused) override;  // slot 25: 0x419b10

    ui::SenderCallback* change_functor;    // 0x38
    ui::SenderCallback* reject_functor;    // 0x3c called for a character that is not allowed
    std::uint32_t unk40;
    std::uint8_t cursor_keys;        // 0x44 the cursor keys move the cursor
    std::uint8_t ascii_only;         // 0x45 only ASCII characters are accepted
    std::uint8_t any_character;      // 0x46 non-ASCII characters too
    std::uint8_t password;           // 0x47 shown as '*'
    std::uint8_t clear_on_delete;    // 0x48 Delete clears the whole text
    std::uint8_t pad49[3];
    msvc6::WString text;             // 0x4c
    std::int32_t first_visible;      // 0x5c
    std::uint32_t cursor;            // 0x60
    std::uint32_t unk64;
    std::uint32_t max_length;        // 0x68

    // <generated methods: python tools/class_methods.py gen>
    void Destroy();
    s3re::msvc6::String* GetText(s3re::msvc6::String* result);
    s3re::msvc6::WString* GetTextW(s3re::msvc6::WString* result);
    void NotifyRejectedChar();
    void ScrollToCursor();
    void SetMaxLength(std::uint32_t n);
    std::uint32_t SetText(const s3re::msvc6::String* text);
    std::uint32_t SetTextW(const s3re::msvc6::WString* text);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CEditControl, text) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(CEditControl, max_length) == 0x68);
static_assert(sizeof(void*) != 4 || sizeof(CEditControl) == 0x90);

// CTextButton (vtables 0x6560c8, the element's 0x656044): an image button
// with a text on it.
struct CTextButton : CImageButton {
    CTextButton(const PixelRect* place, const msvc6::String* label, std::uint32_t isToggle,
                std::uint32_t gfxFile);                         // 0x41b470
    CTextButton(const PixelRect* place, std::uint32_t textId, std::uint32_t isToggle, std::uint32_t gfxFile);  // 0x41b640
    virtual ~CTextButton() noexcept(false);                     // 0x42ab70
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41b980

    msvc6::String text;         // 0x5c
    std::uint32_t style;        // 0x6c

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CTextButton* Construct(const s3re::PixelRect* rect, const s3re::msvc6::String* text, std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
    s3re::game::ui::CTextButton* ConstructTextId(const s3re::PixelRect* rect, std::uint32_t textId, std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
    void Destroy();
    void SetStyle(std::uint32_t style);
    std::uint32_t SetText(const s3re::msvc6::String* text);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CTextButton, style) == 0x6c);
static_assert(sizeof(void*) != 4 || sizeof(CTextButton) == 0x94);

}  // namespace s3re::game::ui

namespace s3re::game {

// CUpDown: a number with two buttons.
struct CUpDown : ui::CGroupControl {
    CUpDown(const PixelRect* place, std::uint32_t minimum, std::uint32_t maximum);  // 0x422830
    virtual ~CUpDown() noexcept(false);                 // 0x42b100
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x422d90

    ui::SenderCallback* listener;             // 0x0b4 told about a new value
    ui::CStaticText text;               // 0x0b8 the value
    ui::WithElement<ui::CImageButton> up;                // 0x0fc image 0x2000a
    ui::WithElement<ui::CImageButton> down;              // 0x17c image 0x2000b
    std::int32_t min;                   // 0x1fc
    std::int32_t max;                   // 0x200
    std::int32_t value;                 // 0x204
    ui::CDefaultFunctor<CUpDown> button_callback;       // 0x208 calls OnButtonClicked

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CUpDown* Construct(const s3re::PixelRect* rect, std::uint32_t minimum, std::uint32_t maximum, std::uint32_t mostDerived);
    void Destroy();
    std::int32_t GetValue();
    void OnButtonClicked(s3re::game::ui::CScreenElement* button);
    void SetRange(std::int32_t min, std::int32_t max);
    void SetValue(std::int32_t value);
    void UpdateText();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CUpDown, up) == 0xfc);
static_assert(sizeof(void*) != 4 || offsetof(CUpDown, down) == 0x17c);
static_assert(sizeof(void*) != 4 || offsetof(CUpDown, min) == 0x1fc);
static_assert(sizeof(void*) != 4 || offsetof(CUpDown, value) == 0x204);
static_assert(sizeof(void*) != 4 || sizeof(CUpDown) == 0x244);

// CDropdown: a combo box, a field that opens a list. (In s3re::game like the
// controls of ui_control_fields.h.)
struct CDropdown : ui::CGroupControl {
    explicit CDropdown(const PixelRect* place);              // 0x421c90
    virtual ~CDropdown() noexcept(false);               // 0x42b380
    std::uint32_t SetEnabled(std::uint32_t enabled) override;    // own slot 0: 0x422460
    std::uint32_t SetFlag1F(std::uint32_t flag) override;        // slot 6: 0x422490
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x4227d0
    std::uint32_t OnFocusChanged(std::uint32_t focused) override;                   // slot 25: 0x422770
    std::uint32_t OnResized(const PixelRect* rect, const std::int32_t* delta) override;  // slot 29: 0x4224c0

    ui::IndexCallback* listener;             // 0x0b4 told (dropdown, index) about a selection
    ui::WithElement<ui::CEditControl> edit;              // 0x0b8 the field
    ui::WithElement<ui::CImageButton> arrow;             // 0x148 image 0x20009
    ui::WithElement<ui::CListBox> list;                  // 0x1c8 the drop list, a child while it is open
    std::uint8_t list_element_end[0x4];
    ui::CDefaultFunctor<CDropdown> arrow_callback;        // 0x630 calls OnArrowClicked
    ui::CSelectFunctor<CDropdown> list_callback;        // 0x648 calls OnListSelect
    std::uint8_t open;                  // 0x660 the list is shown
    std::uint8_t pad661[3];
    std::int32_t list_height;           // 0x664

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CDropdown* Construct(const s3re::PixelRect* rect, std::uint32_t mostDerived);
    void Destroy();
    void OnArrowClicked(s3re::game::ui::CScreenElement* arg2);
    std::uint32_t OnListSelect(std::uintptr_t list, std::uint32_t index);
    void SetItems(s3re::watcom::VectorBase* items);
    void SetSelection(std::uint32_t index);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDropdown, edit) == 0xb8);
static_assert(sizeof(void*) != 4 || offsetof(CDropdown, arrow) == 0x148);
static_assert(sizeof(void*) != 4 || offsetof(CDropdown, list) == 0x1c8);
static_assert(sizeof(void*) != 4 || offsetof(CDropdown, open) == 0x660);
static_assert(sizeof(void*) != 4 || offsetof(CDropdown, list_height) == 0x664);

void __fastcall CVScrollBar_SetPosition(CVScrollBar* self, void*, std::int32_t position);
void __fastcall CVScrollBar_SetRange(CVScrollBar* self, void*, std::int32_t position, std::int32_t range,
                                              std::int32_t page);
void __fastcall CDropdown_OnArrowClicked(CDropdown* self, void*, ui::CScreenElement*);

}  // namespace s3re::game

#include "game/ui/dialog_methods.h"
#include "game/ui/list_box_methods.h"
#include "game/ui/text_view_methods.h"
#include "game/ui/list_view_methods.h"
#include "game/ui/edit_control_methods.h"
#include "game/ui/image_button_methods.h"
#include "game/ui/text_button_methods.h"
#include "game/ui/dropdown_methods.h"
#include "game/ui/up_down_methods.h"
#include "game/ui/animated_button_methods.h"
#include "game/ui/static_frame_methods.h"
#include "game/ui/static_image_methods.h"
#include "game/ui/static_indexed_frame_methods.h"
#include "game/ui/static_surface_methods.h"
#include "game/ui/progress_bar_methods.h"
#include "game/ui/scroll_bar_methods.h"
