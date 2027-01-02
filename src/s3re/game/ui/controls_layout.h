#pragma once

// The controls that are also groups (CGroupControl and what derives from it) and the image and text buttons. The fields
// are the ones our code or re/ui_classes.md knows.

#include "containers/dictionary.h"
#include "containers/vector.h"
#include "game/graphics/gfx_records.h"
#include "game/ui/functors.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {
struct CButton;
struct CUpDown;
}  // namespace s3re::game

namespace s3re::game::ui {

struct CEditControl;

// CDialog: the base of the menu dialogs.
struct CDialog : CGroupControl {
    CDialog(PixelRect place, gfx::GfxDword image);                                      // 0x427850
    ~CDialog() noexcept(false) override;                                                // 0x42a0a0
    void SetParent(CScreenGroup* newParent) override;                                   // 0x427d20
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;  // 0x427b80
    bool OnKeyDown(Message message) override;                                           // 0x427940

    gfx::GfxDword background;             // 0xb4 a GUI image, or a colour fill (no valid image)
    s3re::game::CButton* default_button;  // 0xb8 clicked by Enter
    s3re::game::CButton* cancel_button;   // 0xbc clicked by Escape

    void SetCancelButton(CButton* button);
    CButton* SetDefaultButton(CButton* button);
};

// A button drawn from the GUI images.
struct CImageButton : CButton {
    CImageButton(const PixelRect& place, int isToggle, int gfxFile, int normalFrame, int pressedFrame,
                 int hoverFrame);  // 0x41abe0
    // 0x41ad70
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    void OnMouseEnter(Message message) override;  // 0x41acf0
    void OnMouseLeave(Message message) override;  // 0x41ad30

    int file;     // 0x4c
    int normal;   // 0x50 frames, -1 = none
    int pressed;  // 0x54
    int hover;    // 0x58

    void SetGfxFile(int file);
    void SetImages(int file, int normal, int pressed, int hover);
};

// A button that cycles through its images.
struct CAnimatedButton : CButton {
    CAnimatedButton(const PixelRect& place, int isToggle, int a, int b, int c,
                    int d);  // 0x41b0a0
    // 0x41b2b0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    bool OnTimer() override;  // 0x41b1b0

    int state;         // 0x4c the current sequence: 0 idle, 1 pressed, 2 / 3 the changes to them
    int frame;         // 0x50 the frame shown, counting down; -1: none
    int sequences[4];  // 0x54 GFX sequence ids by state, -1 = none
};

// The static controls without a text: an element and what it draws.
struct CStaticImage : CStaticControl {
    CStaticImage(const PixelRect& place, int picture);  // 0x41d7a0
    // 0x41d7d0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    int image;  // 0x20

    void SetImage(int image);
};
struct CStaticSurface : CStaticControl {
    explicit CStaticSurface(const PixelRect& place);  // 0x41dd60
    ~CStaticSurface() noexcept(false) override;       // 0x41dea0
    // 0x41df40
    void Draw(framework::CSurface* target, const PixelRect& clip, const PixelRect& b) override;

    std::unique_ptr<framework::COffscreenSurface> surface;  // 0x20 its off-screen surface

    framework::CSurface* GetSurface();
};
struct CStaticFrame : CStaticControl {
    CStaticFrame(const PixelRect& place, int gfxFile, int gfxFrame);  // 0x41d960
    // 0x41d9e0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    int file;   // 0x20 the GFX file
    int frame;  // 0x24

    void SetFrame(int file, int frame);
};
struct CStaticColorIndexedFrame : CStaticControl {
    CStaticColorIndexedFrame(const PixelRect& place, int gfxFile, int gfxFrame,
                             int palette);  // 0x41db90
    // 0x41dbe0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    int file;              // 0x20
    int frame;             // 0x24
    std::uint32_t colour;  // 0x28 probably which palette

    void SetFrame(int file, int frame, std::uint32_t colour);
};

}  // namespace s3re::game::ui

namespace s3re::game {

// CVScrollBar: a vertical scroll bar.
struct CVScrollBar : ui::CGroupControl {
    explicit CVScrollBar(const PixelRect& place);  // 0x41df70
    ~CVScrollBar() noexcept(false) override;       // 0x41f010
    // 0x41e580
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    bool OnLButtonDown(ui::Message message) override;                // 0x41e470
    void OnMoved(const PixelRect& rect, PixelPoint delta) override;  // 0x41e9e0
    void OnResized(const PixelRect& rect) override;                  // 0x41e940

    // A CImageButton with the displacement correction and element of its own
    // most derived object.
    struct Button {
        ui::WithElement<ui::CImageButton> button;
    };

    ui::IndexCallback* scroll_functor;  // 0x0b4 told (element, position)
    Button buttons[4];                  // 0x0b8 images 0x20006, 0x20005 (the two children), 0x20007, 0x20008
    ui::CDefaultFunctor<CVScrollBar> button_callback;  // 0x2b8 calls OnButtonClicked
    PixelRect track;                                   // 0x2d0 between the two buttons
    int range;                                         // 0x2e0
    int position;                                      // 0x2e4
    int page;                                          // 0x2e8 the visible part

    int GetPosition() const;
    void ScrollBy(int delta);
    void SetPosition(int position);
    void SetRange(int position, int range, int page);

    void OnButtonClicked(const ui::CScreenElement* sender);
};

}  // namespace s3re::game

namespace s3re::game::ui {

// CProgressBar: a bar with a text.
struct CProgressBar : CGroupControl {
    explicit CProgressBar(const PixelRect& place);  // 0x422ef0
    ~CProgressBar() noexcept(false) override;       // 0x429c70
    // 0x4232f0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    CStaticText text;           // 0x0b4
    std::uint32_t bar_colour;   // 0x0f8
    std::uint32_t back_colour;  // 0x0fc
    int value;                  // 0x100
    int maximum;                // 0x104

    void SetProgress(int maximum, int value);
};

// CListBox: a list of texts with a scroll bar.
struct CListBox : CGroupControl {
    CListBox(PixelRect place, std::uint32_t flags);  // 0x41ea20
    ~CListBox() noexcept(false) override;            // 0x421fc0
    // 0x41f700
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    // 0x420340
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;
    bool OnLButtonDown(Message message) override;    // 0x4203f0
    void OnResized(const PixelRect& rect) override;  // 0x4204d0

    using ItemVector = containers::Vector<std::string>;

    ui::IndexCallback* listener;                       // 0x0b4 told about a selection
    ui::IndexCallback* scroll_listener;                // 0x0b8 told (list box, first visible item)
    std::uint32_t background_colour;                   // 0x0bc
    ui::WithElement<CVScrollBar> scroll_bar;           // 0x0c0
    ui::CScrollFunctor<ui::CListBox> scroll_callback;  // 0x3d8 calls OnScrollBarMoved
    std::uint8_t fixed_range;                          // 0x3f0
    std::uint8_t scroll_bar_allowed;                   // 0x3f1
    std::uint8_t pad3f2[2];
    int line_height;      // 0x3f4
    int text_height;      // 0x3f8
    PixelRect text_rect;  // 0x3fc
    int range;            // 0x40c
    int first_visible;    // 0x410
    int visible;          // 0x414
    int selection;        // 0x418 -1 = none
    int max_items;        // 0x41c
    ItemVector items;     // 0x420
    std::uint8_t pad43c[4];

    void AddItem(const std::string& item, int scrollTo);
    void Clear();
    ItemVector& GetItems();
    int GetSelection();
    void SelectString(const std::string& text, int ensureVisible);
    void SetItems(const ItemVector& items);
    void SetSelection(int index, int ensureVisible);
    void UpdateLayout();

    void OnScrollBarMoved(ui::CScreenElement* arg1, int position);
    void ScrollTo(int line);
};

// CTextView: several lines of text with a scroll bar.
struct CTextView : CGroupControl {
    CTextView(const PixelRect& place, std::uint32_t flags);  // 0x420510
    ~CTextView() noexcept(false) override;                   // 0x42a380
    // 0x4212b0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    // 0x421a20
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;
    void OnResized(const PixelRect& rect) override;  // 0x421bb0

    ui::IndexCallback* scroll_listener;                 // 0x0b4 told (view, first line)
    std::uint32_t background_colour;                    // 0x0b8
    ui::WithElement<CVScrollBar> scroll_bar;            // 0x0c0
    ui::CScrollFunctor<ui::CTextView> scroll_callback;  // 0x3d8 calls OnScrollBarMoved
    PixelRect client;                                   // 0x3f0
    int first_line;                                     // 0x400
    int visible_lines;                                  // 0x404
    int line_count;                                     // 0x408
    int line_height;                                    // 0x40c
    std::string text;                                   // 0x410
    int max_lines;                                      // 0x420 0xffffffff = no limit
    std::uint8_t word_wrap;                             // 0x424
    std::uint8_t pad425[3];
    std::uint32_t format;  // 0x428 DrawTextA's
    std::uint8_t pad42c[4];

    void AppendLine(const std::string& line, int scroll);
    void Clear();
    std::string GetText();
    void Reflow();
    void SetMaxLines(int maxLines);
    void SetText(const std::string& text);
    void UpdateLayout();

    void OnScrollBarMoved(ui::CScreenElement* arg1, int line);
    void ScrollTo(int line);
};

// CListView: a table with typed cells.
struct CListView : CGroupControl {
    CListView(const PixelRect& place, std::uint32_t flags, int lineHeight);  // 0x423540
    ~CListView() noexcept(false) override;                                   // 0x423870
    // 0x4267c0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    // 0x4273f0
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;
    bool OnLButtonDown(Message message) override;    // 0x4268d0
    bool OnRButtonDown(Message message) override;    // 0x426bb0
    void OnResized(const PixelRect& rect) override;  // 0x4268c0

    ui::IndexCallback* selection_listener;                                        // 0x0b4
    ui::IndexCallback* activate_listener;                                         // 0x0b8
    ui::IndexCallback* scroll_listener;                                           // 0x0bc
    ui::CellCallback* cell_listener;                                              // 0x0c0 told (view, line, column)
    std::uint32_t background_colour;                                              // 0x0c4
    ColumnVector columns;                                                         // 0x0c8
    LineVector lines;                                                             // 0x0e4
    containers::Dictionary<std::int32_t, std::unique_ptr<CScreenElement>> cells;  // 0x100 key: line << 16 | column
    int header_height;                                                            // 0x180
    int default_line_height;                                                      // 0x184
    int visible_lines;                                                            // 0x188
    int fully_visible_lines;                                                      // 0x18c
    int top_line;                                                                 // 0x190
    int selection;                                                                // 0x194 -1 = none
    ui::WithElement<CVScrollBar> scroll_bar;                                      // 0x198
    ui::CScrollFunctor<ui::CListView> scroll_callback;                            // 0x4b0 calls OnScrollBarMoved
    ui::CDefaultFunctor<ui::CListView> cell_callback;                             // 0x4c8 calls OnCellClicked
    PixelRect client;                                                             // 0x4e0
    std::uint8_t scroll_bar_shown;                                                // 0x4f0
    std::uint8_t no_highlight;   // 0x4f1 the selected line is not highlighted
    std::uint8_t headers_shown;  // 0x4f2
    std::uint8_t pad4f3;
    ui::WithElement<CScreenGroup> header_group;  // 0x4f4
    std::uint8_t pad594[4];

    void AddColumn(int type, int width, int a, CellCallback* listener);
    void AddColumnWithTextId(int textId, int type, int width, int a, CellCallback* listener);
    void AddLine(int height, std::uint32_t flag);
    void Clear();
    void CreateCell(int line, int column);
    CScreenElement* GetCell(int line, int column);
    CEditControl* GetCellEdit(int line, int column);
    CImageButton* GetCellImageButton(int line, int column);
    CStaticFrame* GetCellStaticFrame(int line, int column);
    CStaticText* GetCellStaticText(int line, int column);
    CUpDown* GetCellUpDown(int line, int column);
    int GetDefaultLineHeight();
    int GetFullyVisibleLineCount();
    int GetHeaderHeight() const;
    int GetLineCount();
    void LayoutCells();
    void LayoutColumns();
    void LayoutLines();
    void RemoveAllLines();
    void RemoveColumn(int column);
    void RemoveLine(int line);
    void SelectLine(int line, int scroll);
    void SetCellFrame(int line, int column, int a, int b, int c);
    void SetCellImage(int line, int column, int image);
    void SetCellProgress(int line, int column, int maximum, int value);
    void SetCellText(int line, int column, const std::string& text);
    void SetCellTextColor(int line, int column, std::uint32_t colour);
    void SetCellUpDown(int line, int column, int minimum, int maximum, int value);
    void SetColumnTooltip(int column, int textId);
    void SetSelection(int line);
    void UpdateScrollBar();

    void OnCellClicked(CScreenElement* cell);
    void OnScrollBarMoved(ui::CScreenElement* arg1, int top);
    void ScrollTo(int line);
};

// A line of text the player can edit.
struct CEditControl : CControl {
    CEditControl(PixelRect place, const std::string& startText);  // 0x418820
    ~CEditControl() noexcept(false) override;                     // 0x421f50
    // 0x419b80
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    bool OnLButtonDown(Message message) override;  // 0x419b30
    bool OnKeyDown(Message message) override;      // 0x418fe0
    bool OnChar(Message message) override;         // 0x419280
    void OnFocusChanged(bool focused) override;    // 0x419b10

    ui::SenderCallback* change_functor;  // 0x38
    ui::SenderCallback* reject_functor;  // 0x3c called for a character that is not allowed
    std::uint8_t cursor_keys;            // 0x44 the cursor keys move the cursor
    std::uint8_t ascii_only;             // 0x45 only ASCII characters are accepted
    std::uint8_t any_character;          // 0x46 non-ASCII characters too
    std::uint8_t password;               // 0x47 shown as '*'
    std::uint8_t clear_on_delete;        // 0x48 Delete clears the whole text
    std::u16string text;                 // 0x4c
    int first_visible;                   // 0x5c
    std::uint32_t cursor;                // 0x60
    std::uint32_t max_length;            // 0x68

    std::string GetText();
    std::u16string GetTextW();
    void NotifyRejectedChar();
    void ScrollToCursor();
    void SetMaxLength(int n);
    void SetText(const std::string& text);
    void SetTextW(const std::u16string& text);
};

// An image button with a text on it.
struct CTextButton : CImageButton {
    CTextButton(const PixelRect& place, const std::string& label, int isToggle,
                int gfxFile);  // 0x41b470
    // 0x41b640
    CTextButton(const PixelRect& place, int textId, int isToggle, int gfxFile);
    ~CTextButton() noexcept(false) override;  // 0x42ab70
    // 0x41b980
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    std::string text;  // 0x5c
    int style;         // 0x6c

    void SetStyle(int style);
    void SetText(const std::string& text);
};

}  // namespace s3re::game::ui

namespace s3re::game {

// CUpDown: a number with two buttons.
struct CUpDown : ui::CGroupControl {
    CUpDown(const PixelRect& place, int minimum, int maximum);  // 0x422830
    ~CUpDown() noexcept(false) override;                        // 0x42b100
    void OnResized(const PixelRect& rect) override;             // 0x422d90

    ui::SenderCallback* listener;                  // 0x0b4 told about a new value
    ui::CStaticText text;                          // 0x0b8 the value
    ui::WithElement<ui::CImageButton> up;          // 0x0fc image 0x2000a
    ui::WithElement<ui::CImageButton> down;        // 0x17c image 0x2000b
    int min;                                       // 0x1fc
    int max;                                       // 0x200
    int value;                                     // 0x204
    ui::CDefaultFunctor<CUpDown> button_callback;  // 0x208 calls OnButtonClicked

    int GetValue();
    void SetRange(int min, int max);
    void SetValue(int value);
    void UpdateText();

    void OnButtonClicked(ui::CScreenElement* button);
};

// CDropdown: a combo box, a field that opens a list. (In s3re::game like the
// controls of ui_control_fields.h.)
struct CDropdown : ui::CGroupControl {
    explicit CDropdown(const PixelRect& place);  // 0x421c90
    ~CDropdown() noexcept(false) override;       // 0x42b380
    void SetEnabled(bool enabled) override;      // 0x422460
    void MakeTransparent() override;             // 0x422490
    // 0x4227d0
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;
    void OnFocusChanged(bool focused) override;      // 0x422770
    void OnResized(const PixelRect& rect) override;  // 0x4224c0

    ui::IndexCallback* listener;              // 0x0b4 told (dropdown, index) about a selection
    ui::WithElement<ui::CEditControl> edit;   // 0x0b8 the field
    ui::WithElement<ui::CImageButton> arrow;  // 0x148 image 0x20009
    ui::WithElement<ui::CListBox> list;       // 0x1c8 the drop list, a child while it is open
    std::uint8_t list_element_end[0x4];
    ui::CDefaultFunctor<CDropdown> arrow_callback;  // 0x630 calls OnArrowClicked
    ui::CSelectFunctor<CDropdown> list_callback;    // 0x648 calls OnListSelect
    std::uint8_t open;                              // 0x660 the list is shown
    std::uint8_t pad661[3];
    int list_height;  // 0x664

    void SetItems(const ui::CListBox::ItemVector& items);
    void SetSelection(int index);

    void OnArrowClicked(ui::CScreenElement* arg1);
    void OnListSelect(ui::CScreenElement* list, int index);
    int GetSelection();
};

}  // namespace s3re::game
