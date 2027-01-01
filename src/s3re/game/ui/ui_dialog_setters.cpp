// Small members of the UI controls: getters, setters that redraw the element, short wrappers.

#include "game/framework/win32_errors.h"
#include "game/ui/screen_element.h"
#include "game/ui/ui_dialog_init.h"
#include "game/ui/ui_dialog_setters.h"
#include "game/strings.h"
#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_message.h"
#include "msvc6/game_heap.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::int32_t kPostMessageLine = 434;         // dialog.cpp line of the "connected to a screen" assert
constexpr std::uint32_t kNoTextVariant = 0xffffffffu;  // TextAddress's second argument

using Thiscall1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);

using Message = ui::Message;
}  // namespace

// ---- Getters ----

// Whether a toggle button is checked.
std::uint8_t CButton::IsChecked() { return checked; }

// The off-screen surface a CStaticSurface element shows.
framework::CSurface* ui::CStaticSurface::GetSurface() { return surface.get(); }

// The item strings of a list box.
ui::CListBox::ItemVector& ui::CListBox::GetItems() { return items; }

// The selected item of a list box (-1: none).
std::uint32_t ui::CListBox::GetSelection() { return static_cast<std::uint32_t>(selection); }

// The selected item of a dropdown (-1: none): its list's.
std::uint32_t CDropdown_GetSelection(CDropdown* self) { return self->list.GetSelection(); }

// How many lines of a list view fit into its client area.
std::uint32_t ui::CListView::GetFullyVisibleLineCount() { return static_cast<std::uint32_t>(fully_visible_lines); }

// The number of lines of a list view.
std::uint32_t ui::CListView::GetLineCount() { return lines.size(); }

// The line height a list view uses when a line is added without one.
std::uint32_t ui::CListView::GetDefaultLineHeight() { return default_line_height; }

// ---- Setters ----

// Selects the GFX file an image button's frames come from.
void ui::CImageButton::SetGfxFile(std::uint32_t file) { this->file = file; }

// Sets a static text's DrawTextA format flags (its alignment).
void ui::CStaticText::SetFormat(std::uint32_t format) { this->format = format; }

// Sets the text id of a list view column's tooltip (the same code sets a map file's error code).
void ListColumn::SetTooltipTextId(std::uint32_t textId) { tooltip_text = textId; }

// The button a dialog clicks on Enter.
s3re::game::CButton* ui::CDialog::SetDefaultButton(s3re::game::CButton* button) {
    default_button = button;
    return button;
}

// The button a dialog clicks on Escape.
void ui::CDialog::SetCancelButton(s3re::game::CButton* button) { cancel_button = button; }

// Highlights a static text (a list view's selected line) or not.
void ui::CStaticText::SetHighlight(std::uint32_t highlight) {
    unk38 = static_cast<std::uint8_t>(highlight);
    Invalidate();
}

// Gives a static text its own colour.
void ui::CStaticText::SetColor(std::uint32_t colour) {
    unk20 = 1;
    text_colour = colour;
    Invalidate();
}

// Changes the GUI image a static image shows.
void ui::CStaticImage::SetImage(std::uint32_t image) {
    this->image = image;
    Invalidate();
}

// Changes the sprite (file, frame) a static frame shows.
void ui::CStaticFrame::SetFrame(std::uint32_t file, std::uint32_t frame) {
    this->file = file;
    this->frame = frame;
    Invalidate();
}

// Changes the palette-indexed image a static frame shows.
void ui::CStaticColorIndexedFrame::SetFrame(std::uint32_t file, std::uint32_t frame, std::uint32_t colour) {
    this->file = file;
    this->frame = frame;
    this->colour = colour;
    Invalidate();
}

// Sets an image button's GFX file and its normal, pressed and hover frames.
std::uint32_t ui::CImageButton::SetImages(std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                          std::uint32_t hover) {
    this->file = file;
    this->normal = normal;
    this->pressed = pressed;
    this->hover = hover;
    return Element()->Invalidate();
}

// Sets a text button's text style.
void ui::CTextButton::SetStyle(std::uint32_t style) {
    this->style = style;
    Element()->Invalidate();
}

// Redraws an edit field when it gains or loses the focus (the cursor).
std::uint32_t ui::CEditControl::OnFocusChanged(std::uint32_t /*focused*/) {
    const std::uint32_t result = Element()->Invalidate();
    return (result & 0xffffff00u) | 1;  // mov al, 1 over Invalidate's EAX
}

// ---- Wrappers ----

// Sets up the dialog globals (surface, graphics, fonts) for a screen.
void* ui::CScreen::InitDialogs(s3re::game::framework::CSurface* surface, gfx::CGraphicsData* graphicsData) {
    return Dialog_Init(Element(), surface, graphicsData);
}

// Limits how many lines a text view keeps (older lines are dropped).
void ui::CTextView::SetMaxLines(std::uint32_t maxLines) {
    if (maxLines == max_lines) {
        return;
    }
    max_lines = maxLines;
    Reflow();
}

// Empties a text view (chat and message windows).
std::uint32_t ui::CTextView::Clear() {
    text.clear();
    first_line = 0;
    return Reflow();
}

// Scrolls a text view so that `line` is its first visible line.
std::uint32_t ui::CTextView::ScrollTo(std::uint32_t line) {
    scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return Element()->Invalidate();
}

// Scrolls a list view so that `line` is its top line.
std::uint32_t ui::CListView::ScrollTo(std::uint32_t line) {
    scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return Element()->Invalidate();
}

// Sets a static text to one of the game's texts (by text id).
void ui::CStaticText::SetTextId(std::uint32_t textId) {
    auto* graphics = Dialog_GraphicsData();
    const char* const text = (graphics)->TextAddress(textId, kNoTextVariant);
    this->text = OrEmpty(text);
    Invalidate();
}

// Enables or disables a dropdown together with its drop list.
std::uint32_t CDropdown::SetEnabled(std::uint32_t enabled) {
    ui::CControl::SetEnabled(enabled);
    return list.SetEnabled(enabled);
}

// Tells an edit field's listener that a typed character was refused (probably to beep).
void ui::CEditControl::NotifyRejectedChar() {
    ui::SenderCallback* functor = reject_functor;
    if (functor == nullptr) {
        return;
    }
    functor->Invoke(this == nullptr ? nullptr : Element());
}

// The instances of CFunctor2 share this code; one stands for all.
using ScrollFunctor = ui::CFunctor2<ui::CScreenElement*, std::int32_t, ui::CListView>;

// Recomputes a list view's scroll bar after it was resized.
std::uint32_t ui::CListView::OnResized(const PixelRect* /*rect*/, const std::int32_t* /*delta*/) {
    return UpdateScrollBar();
}

void RemoveLines(ui::CListView* self) {
    for (auto line = static_cast<std::int32_t>(self->lines.size() - 1); line >= 0; --line) {
        self->RemoveLine(static_cast<std::uint32_t>(line));
    }
    self->top_line = 0;
    self->selection = -1;
}

// Removes every column and line of a list view.
std::uint32_t ui::CListView::Clear() {
    for (auto column = static_cast<std::int32_t>(columns.size() - 1); column >= 0; --column) {
        RemoveColumn(static_cast<std::uint32_t>(column));
    }
    RemoveLines(this);
    return LayoutLines();
}

// Removes every line of a list view (keeps the columns).
void ui::CListView::RemoveAllLines() {
    RemoveLines(this);
    LayoutLines();
    LayoutCells();
}

// The control in a list view cell (line, column), creating an empty entry for it if there is none.
ui::CScreenElement* ui::CListView::GetCell(std::uint32_t line, std::uint32_t column) {
    return ui::list_view::LookUpCell(this, ui::list_view::CellKey(line, column));
}

// Scrolls a list box to a line.
std::uint32_t CListBox_ScrollTo(ui::CListBox* self, std::uint32_t line) {
    self->scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return self->Element()->Invalidate();
}

// Gets a GDI device context for a DirectDraw surface (text drawing).
std::int32_t framework::CSurface::DDGetDC(ddraw::DeviceContext* dcOut) {
    const std::int32_t hr = surface->GetDC(dcOut);
    if (hr == 0 || hr == ddraw::kWasStillDrawing) {
        return hr;
    }
    return CheckResult(hr, texts::kDDGetDC);
}

// Gives a surface's device context back (after drawing text).
std::int32_t ui::CScreenElement::ReleaseDC(framework::CSurface* surface, ddraw::DeviceContext dc) {
    return ddraw::ReleaseDCChecked(surface, dc);
}

// Passes a message up to the element's container (to the screen's queue).
std::uint32_t ui::CScreenElement::QueueMessage(Message message) {
    const auto* const parent = this->parent;
    if (parent == nullptr) {
        Win32_ThrowAssertmentFailed(texts::kNotConnectedToScreen, texts::kDialogFile, kPostMessageLine);
        return 0;  // (not reached: it throws)
    }
    return parent->Element()->QueueMessage(message);
}

S3RE_METHOD(0x00417f90, ui::CScreen::GetScreen);
S3RE_METHOD(0x0041a9a0, CButton::IsChecked);
S3RE_METHOD(0x0041df30, ui::CStaticSurface::GetSurface);
S3RE_METHOD(0x0041f240, ui::CListBox::GetItems);
S3RE_METHOD(0x0041f3a0, ui::CListBox::GetSelection);
S3RE_METHOD(0x00424570, ui::CListView::GetFullyVisibleLineCount);
S3RE_METHOD(0x00424580, ui::CListView::GetLineCount);
S3RE_METHOD(0x004245b0, ui::CListView::GetDefaultLineHeight);
S3RE_METHOD(0x0041acb0, ui::CImageButton::SetGfxFile);
S3RE_METHOD(0x0041ca50, ui::CStaticText::SetFormat);
S3RE_METHOD(0x004276a0, ListColumn::SetTooltipTextId);
S3RE_METHOD(0x00427920, ui::CDialog::SetDefaultButton);
S3RE_METHOD(0x00427930, ui::CDialog::SetCancelButton);
S3RE_METHOD(0x0041ca20, ui::CStaticText::SetHighlight);
S3RE_METHOD(0x0041ca30, ui::CStaticText::SetColor);
S3RE_METHOD(0x0041d7c0, ui::CStaticImage::SetImage);
S3RE_METHOD(0x0041d9c0, ui::CStaticFrame::SetFrame);
S3RE_METHOD(0x0041dbc0, ui::CStaticColorIndexedFrame::SetFrame);
S3RE_METHOD(0x0041acc0, ui::CImageButton::SetImages);
S3RE_METHOD(0x0041b960, ui::CTextButton::SetStyle);
S3RE_METHOD(0x00419b10, ui::CEditControl::OnFocusChanged);
S3RE_METHOD(0x00417f30, ui::CScreen::InitDialogs);
S3RE_METHOD(0x00420d40, ui::CTextView::SetMaxLines);
S3RE_METHOD(0x00420730, ui::CTextView::Clear);
S3RE_METHOD(0x00420d60, ui::CTextView::ScrollTo);
S3RE_METHOD(0x00425110, ui::CListView::ScrollTo);
S3RE_METHOD(0x0041c9f0, ui::CStaticText::SetTextId);
S3RE_METHOD(0x00422460, CDropdown::SetEnabled);
S3RE_METHOD(0x0041a570, ui::CEditControl::NotifyRejectedChar);
S3RE_METHOD(0x004268c0, ui::CListView::OnResized);
S3RE_METHOD(0x00423a20, ui::CListView::Clear);
S3RE_METHOD(0x00423a70, ui::CListView::RemoveAllLines);
S3RE_METHOD(0x00424e60, ui::CListView::GetCell);
S3RE_METHOD(0x00419ae0, framework::CSurface::DDGetDC);
S3RE_METHOD(0x00416080, ui::CScreenElement::ReleaseDC);
S3RE_METHOD(0x004160f0, ui::CScreenElement::QueueMessage);

}  // namespace s3re::game
