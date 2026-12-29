// Small members of the UI controls of Dirk\dialog.cpp (wip/dialog-r8): field
// getters and setters, setters that redraw the element, and short wrappers.
// All thiscall unless noted; layouts in re/ui_classes.md. "Invalidate" is
// CScreenElement slot 7 (0x1c) on the element part, reached through the
// object's vbptr where the class derives virtually from CScreenElement
// (element = vbptr address + vbtable[1]). EAX is what the original leaves
// in it: the stored value for a plain setter, the last call's result
// otherwise.
//
// Getters: CScreen::GetScreen (0x00417f90, slot 30 of CScreen's element
//   part: this - 0x98, the screen itself), CButton::IsChecked (0x0041a9a0,
//   AL = +0x4a; the rest of EAX is the caller's), CStaticSurface::GetSurface
//   (0x0041df30, +0x20), CListBox::GetItems (0x0041f240, this + 0x420),
//   CListBox::GetSelection (0x0041f3a0, +0x418), CListView::
//   GetFullyVisibleLineCount / GetLineCount / GetDefaultLineHeight
//   (0x00424570 / 0x00424580 / 0x004245b0: +0x18c / +0xf8 / +0x184).
// Plain setters (value) ret 4, EAX = value: CImageButton::SetGfxFile
//   (0x0041acb0, +0x4c), CStaticText::SetFormat (0x0041ca50, +0x3c),
//   CListView::CColumn::SetTooltipTextId (0x004276a0, +0x10; the same
//   folded body sets Dirk::CMapFile's error code), CDialog::SetDefaultButton
//   / SetCancelButton (0x00427920 / 0x00427930, +0xb8 / +0xbc).
// Setters that redraw (EAX = Invalidate's): CStaticText::SetHighlight
//   (0x0041ca20, byte +0x38; Draw uses another font for it; CListView::
//   SetSelection sets it on the selected line's text cells), CStaticText::
//   SetColor (0x0041ca30, +0x20 = 1, +0x24 = colour), CStaticImage::SetImage
//   (0x0041d7c0, +0x20), CStaticFrame::SetFrame (0x0041d9c0, +0x20/+0x24),
//   CStaticColorIndexedFrame::SetFrame (0x0041dbc0, +0x20/+0x24/+0x28),
//   CImageButton::SetImages (0x0041acc0, file, normal, pressed, hover at
//   +0x4c..+0x58; this = the button's start, vbptr +4), CTextButton::
//   SetStyle (0x0041b960, +0x6c; vbptr +4). CEditControl::OnFocusChanged
//   (0x00419b10, slot 25, (bool) ret 4: Invalidate through the vbptr at
//   this - 0x6c, then AL = 1 over Invalidate's EAX).
// Wrappers:
//   CScreen::InitDialogs (0x00417f30): (surface, graphicsData) ret 8:
//     Dialog::Init 0x416190 with ECX = the element part (vbptr +4).
//   CTextView::SetMaxLines (0x00420d40): (n) ret 4: if n != +0x420: store
//     it and Reflow 0x420eb0 (EAX = its); else EAX = n.
//   CTextView::Clear (0x00420730): text +0x410 = "" (assign_cstr_or_empty
//     0x413d70), +0x400 = 0, Reflow. EAX = Reflow's.
//   CTextView::ScrollTo (0x00420d60) / CListView::ScrollTo (0x00425110):
//     (line) ret 4: the scroll bar (+0xc0 / +0x198) SetPosition 0x41e330,
//     then Invalidate (vbptr +4).
//   CStaticText::SetTextId (0x0041c9f0): (id) ret 4: Dialog::GraphicsData
//     0x4168c0, CGraphicsData::TextAddress 0x5faaa0(id, -1) on it, the
//     text +0x28 = that (0x413d70), Invalidate.
//   CDropdown::SetEnabled (0x00422460; slot 0 of CDropdown's own vtable,
//     this = the dropdown's control part): (bool) ret 4: CControl::
//     SetEnabled 0x418810, then the list box (+0x1c8) own vtable slot 0
//     with the same value. EAX = the list box's. Was SetControlFlag0C.
//   CEditControl::NotifyRejectedChar (0x0041a570; this = the edit control's
//     start): with a functor at +0x3c: its slot 0 with the element part
//     (vbptr +4; a null `this` would pass 0, dead); EAX = its. Without:
//     EAX = this.
//   CFunctor2::Invoke (0x004281a0; slot 0 of the CFunctor2 family): (a, b)
//     ret 8: calls the member-function pointer +8 (thiscall) on the object
//     +4 adjusted like a virtual-inheritance pointer to member: object + 4
//     + its vbtable (object+4)[+0x10 bytes] + the offset +0xc. EAX = its.
//   CListView::OnResized (0x004268c0; slot 29 through a thunk): (rect,
//     delta) ret 8: UpdateScrollBar 0x425b50 on this - 0x59c. EAX = its.
//   CListView::Clear (0x00423a20): RemoveColumn 0x4242a0 for column count
//     (+0xdc) - 1 down to 0, RemoveLine 0x4243b0 for line count (+0xf8) - 1
//     down to 0 (each count read once), top line (+0x190) = 0, selection
//     (+0x194) = -1, LayoutLines 0x4252c0. EAX = its.
//   CListView::RemoveAllLines (0x00423a70): the line loop, the two fields,
//     LayoutLines, LayoutCells 0x4258f0. EAX = LayoutCells'.
//   CListView::GetCell (0x00424e60): (line, col) ret 8: the key line << 16
//     + col stored at +0x178 (the cell dictionary's search key, +0x78 of
//     the dictionary at +0x100), WCSkipNonTempBase::base_find 0x60bab0
//     (&key); not found: base_insert 0x60bbe0(&key) (a null cell). EAX =
//     the dword before the returned pointer (the cell); a failed insert
//     reads address 0 (crashes, kept).
//   WCSkipListBase::insert (0x00428180; slot 5): (link) ret 4: base_insert
//     0x60bbe0(link - 8); EAX = (its result != 0).
//   WCValOrderedVector<CColumn>::resize (0x00429940) / <CLine> (0x00429960):
//     (n) ret 4: WCBareVectorBase resize 0x429a80 / 0x429b50; if it
//     succeeded and the entry count (+0x14) > n (unsigned), count = n. EAX
//     = the resize's result, or the count's old... see the code: EAX stays
//     the bare resize's result.
//   WCValSList<bool>::NewLink (0x004298d0): (const bool&) ret 4: an 8-byte
//     link from the list's allocator (+0x10, called with the size in ECX)
//     or operator new; if not null: next = 0, the byte at +4 = the value.
//     EAX = the link.
//   DirectX::CSurface::DDGetDC (0x00419ae0): (HDC*) ret 4: the interface's
//     (+8) GetDC (COM slot 0x44); unless DD_OK or DDERR_WASSTILLDRAWING:
//     CheckResult 0x5bf2e0(hr, "CSurface::DDGetDC"). EAX = hr or its.
//   CScreenElement::ReleaseDC (0x00416080; `this` unused): (surface, hdc)
//     ret 8: the interface's ReleaseDC (COM slot 0x68), CheckResult(hr,
//     "CSurface::DDReleaseDC"); if that gives DDERR_SURFACELOST once more
//     (ReleaseDC, CheckResult). EAX = the last CheckResult's.
//   CScreenElement::QueueMessage (0x004160f0; slot 31): (message by value)
//     ret 0x14: the parent (+0x18) element part's slot 31 with the message;
//     no parent: Win32::ThrowAssertmentFailed 0x6119b0("Not connected to
//     screen", dialog.cpp, 434). EAX = the call's.

#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_message.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
// msvc6/thunks_adjustor.cpp
void __cdecl AdjustorThunk_422110();  // naked
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// graphics/directx_surface.cpp
// graphics/graphics_helpers.cpp
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_control_members.cpp
// ui/ui_dialog_init.cpp
void* __fastcall Dialog_Init(ui::CScreenElement*, void*, framework::CSurface* surface, gfx::CGraphicsData* graphicsData);
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp
// ui/ui_text_reflow.cpp

namespace {

// Callees (S3.EXE addresses; ours where replaced).
constexpr std::uintptr_t kDialogInit = 0x00416190;       // Dialog::Init
constexpr std::uintptr_t kGraphicsData = 0x004168c0;     // Dialog::GraphicsData (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kAssignText = 0x00413d70;       // std::string::assign_cstr_or_empty (ours)
constexpr std::uintptr_t kReflow = 0x00420eb0;           // CTextView::Reflow
constexpr std::uintptr_t kScrollSetPosition = 0x0041e330;  // CVScrollBar::SetPosition (ours)
constexpr std::uintptr_t kControlSetEnabled = 0x00418810;  // CControl::SetEnabled (ours)
constexpr std::uintptr_t kUpdateScrollBar = 0x00425b50;  // CListView::UpdateScrollBar
constexpr std::uintptr_t kRemoveColumn = 0x004242a0;     // CListView::RemoveColumn
constexpr std::uintptr_t kRemoveLine = 0x004243b0;       // CListView::RemoveLine
constexpr std::uintptr_t kLayoutLines = 0x004252c0;      // CListView::LayoutLines
constexpr std::uintptr_t kLayoutCells = 0x004258f0;      // CListView::LayoutCells
constexpr std::uintptr_t kSkipFind = 0x0060bab0;         // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kSkipInsert = 0x0060bbe0;       // WCSkipNonTempBase::base_insert
S3RE_CODE_CONSTANT std::uintptr_t kColumnBareResize = S3RE_CODE(0x00429a80, WCBareVectorBase_CColumn_resize);  // WCBareVectorBase<CColumn>::resize
S3RE_CODE_CONSTANT std::uintptr_t kLineBareResize = S3RE_CODE(0x00429b50, WCBareVectorBase_CLine_resize);   // WCBareVectorBase<CLine>::resize
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;      // the game's operator new
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;      // DirectX::CSurface::CheckResult (ours)
constexpr std::uintptr_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed (ours)

constexpr std::int32_t kPostMessageLine = 434;  // dialog.cpp line of the "connected to a screen" assert
constexpr std::uint32_t kNoTextVariant = 0xffffffffu;  // TextAddress's second argument
constexpr std::uint32_t kLinkBytes = sizeof(watcom::ValueLink<std::uint8_t>);         // WCValSList<bool> link: next, value

using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;
}  // namespace

using Set1Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Set2Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
// ---------------------------------------------------------------------------
// Getters
// ---------------------------------------------------------------------------

// Purpose: The root screen of an element tree (a CScreen answers with itself).
ui::CScreen* __fastcall CScreen_GetScreen(ui::ElementThis<ui::CScreen>* self, void*) {
    return ui::ObjectFromElement<ui::CScreen>(self);
}

// Purpose: Whether a toggle button is checked.
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*) {
    return self->checked;
}

// Purpose: The off-screen surface a CStaticSurface element shows.
framework::CSurface* __fastcall CStaticSurface_GetSurface(ui::CStaticSurface* self, void*) {
    return self->surface;
}

// Purpose: The item strings of a list box.
watcom::StringVector* __fastcall CListBox_GetItems(ui::CListBox* self, void*) {
    return watcom::StringVectorOf(&self->items);
}

// Purpose: The selected item of a list box (-1: none).
std::uint32_t __fastcall CListBox_GetSelection(ui::CListBox* self, void*) {
    return static_cast<std::uint32_t>(self->selection);
}

// Purpose: The selected item of a dropdown (-1: none): its list's. The
// adjustor thunk 0x422110 (add ecx,1C8h; jmp CListBox::GetSelection) under
// this type (S3RE_FOLDED, game/call.h).
std::uint32_t __fastcall CDropdown_GetSelection(CDropdown* self, void*) {
    return CListBox_GetSelection(&self->list, nullptr);
}
S3RE_FOLDED(0x00422110, msvc6::AdjustorThunk_422110, CDropdown_GetSelection);

// Purpose: How many lines of a list view fit into its client area.
std::uint32_t __fastcall CListView_GetFullyVisibleLineCount(ui::CListView* self, void*) {
    return static_cast<std::uint32_t>(self->fully_visible_lines);
}

// Purpose: The number of lines of a list view.
std::uint32_t __fastcall CListView_GetLineCount(ui::CListView* self, void*) {
    return self->lines.length;
}

// Purpose: The line height a list view uses when a line is added without one.
std::uint32_t __fastcall CListView_GetDefaultLineHeight(ui::CListView* self, void*) {
    return self->default_line_height;
}

// ---------------------------------------------------------------------------
// Setters
// ---------------------------------------------------------------------------

// Purpose: Selects the GFX file an image button's frames come from.
void __fastcall CImageButton_SetGfxFile(ui::CImageButton* self, void*, std::uint32_t file) {
    self->file = file;
}

// Purpose: Sets a static text's DrawTextA format flags (its alignment).
void __fastcall CStaticText_SetFormat(ui::CStaticText* self, void*, std::uint32_t format) {
    self->format = format;
}

// Purpose: Sets the text id of a list view column's tooltip (the same code
// sets a map file's error code).
void __fastcall CColumn_SetTooltipTextId(ListColumn* self, void*, std::uint32_t textId) {
    self->tooltip_text = textId;
}

// Purpose: The button a dialog clicks on Enter.
s3re::game::CButton* __fastcall CDialog_SetDefaultButton(ui::CDialog* self, void*, s3re::game::CButton* button) {
    self->default_button = button;
    return button;
}

// Purpose: The button a dialog clicks on Escape.
void __fastcall CDialog_SetCancelButton(ui::CDialog* self, void*, s3re::game::CButton* button) {
    self->cancel_button = button;
}

// Purpose: Highlights a static text (a list view's selected line) or not.
void __fastcall CStaticText_SetHighlight(ui::CStaticText* self, void*, std::uint32_t highlight) {
    self->unk38 = static_cast<std::uint8_t>(highlight);
    self->Invalidate();
}

// Purpose: Gives a static text its own colour.
void __fastcall CStaticText_SetColor(ui::CStaticText* self, void*, std::uint32_t colour) {
    self->unk20 = 1;
    self->text_colour = colour;
    self->Invalidate();
}

// Purpose: Changes the GUI image a static image shows.
void __fastcall CStaticImage_SetImage(ui::CStaticImage* self, void*, std::uint32_t image) {
    self->image = image;
    self->Invalidate();
}

// Purpose: Changes the sprite (file, frame) a static frame shows.
void __fastcall CStaticFrame_SetFrame(ui::CStaticFrame* self, void*, std::uint32_t file,
                                               std::uint32_t frame) {
    self->file = file;
    self->frame = frame;
    self->Invalidate();
}

// Purpose: Changes the palette-indexed image a static frame shows.
void __fastcall CStaticColorIndexedFrame_SetFrame(ui::CStaticColorIndexedFrame* self, void*,
                                                           std::uint32_t file, std::uint32_t frame,
                                                           std::uint32_t colour) {
    self->file = file;
    self->frame = frame;
    self->colour = colour;
    self->Invalidate();
}

// Purpose: Sets an image button's GFX file and its normal, pressed and hover frames.
std::uint32_t __fastcall CImageButton_SetImages(ui::CImageButton* self, void*, std::uint32_t file, std::uint32_t normal,
                                                std::uint32_t pressed, std::uint32_t hover) {
    self->file = file;
    self->normal = normal;
    self->pressed = pressed;
    self->hover = hover;
    return self->Element()->Invalidate();
}

// Purpose: Sets a text button's text style.
void __fastcall CTextButton_SetStyle(ui::CTextButton* self, void*, std::uint32_t style) {
    self->style = style;
    self->Element()->Invalidate();
}

// Purpose: Redraws an edit field when it gains or loses the focus (the cursor).
std::uint32_t __fastcall CEditControl_OnFocusChanged(ui::ElementThis<ui::CEditControl>* self, void*, std::uint32_t /*focused*/) {
    const std::uint32_t result =
        ui::ObjectFromElement<ui::CEditControl>(self)->Element()->Invalidate();
    return (result & 0xffffff00u) | 1;  // mov al, 1 over Invalidate's EAX
}

// ---------------------------------------------------------------------------
// Wrappers
// ---------------------------------------------------------------------------

// Purpose: Sets up the dialog globals (surface, graphics, fonts) for a screen.
void* __fastcall CScreen_InitDialogs(ui::CScreen* self, void*, s3re::game::framework::CSurface* surface,
                                             gfx::CGraphicsData* graphicsData) {
    return S3RE_CALL(kDialogInit, Dialog_Init)(
        self->Element(), nullptr, surface, graphicsData);
}

// Purpose: Limits how many lines a text view keeps (older lines are dropped).
void __fastcall CTextView_SetMaxLines(ui::CTextView* self, void*, std::uint32_t maxLines) {
    if (maxLines == self->max_lines) {
        return;
    }
    self->max_lines = maxLines;
    self->Reflow();
}

// Purpose: Empties a text view (chat and message windows).
std::uint32_t __fastcall CTextView_Clear(ui::CTextView* self, void*) {
    (&self->text)
        ->AssignTextOrEmpty(texts::kEmpty.c_str());
    self->first_line = 0;
    return self->Reflow();
}

// Purpose: Scrolls a text view so that `line` is its first visible line.
std::uint32_t __fastcall CTextView_ScrollTo(ui::CTextView* self, void*, std::uint32_t line) {
    self->scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return self->Element()->Invalidate();
}

// Purpose: Scrolls a list view so that `line` is its top line.
std::uint32_t __fastcall CListView_ScrollTo(ui::CListView* self, void*, std::uint32_t line) {
    self->scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return self->Element()->Invalidate();
}

// Purpose: Sets a static text to one of the game's texts (by text id).
void __fastcall CStaticText_SetTextId(ui::CStaticText* self, void*, std::uint32_t textId) {
    using GraphicsDataFn = std::uint32_t(__stdcall*)();
    auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
    const char* const text = (graphics)->TextAddress(textId, kNoTextVariant);
    (&self->text)
        ->AssignTextOrEmpty(text);
    self->Invalidate();
}

// Purpose: Enables or disables a dropdown together with its drop list.
std::uint32_t __fastcall CDropdown_SetEnabled(CDropdown* self, void*, std::uint32_t enabled) {
    self->ui::CControl::SetEnabled(enabled);
    return self->list.SetEnabled(enabled);
}

// Purpose: Tells an edit field's listener that a typed character was refused
// (probably to beep).
void __fastcall CEditControl_NotifyRejectedChar(ui::CEditControl* self, void*) {
    ui::SenderCallback* functor = self->reject_functor;
    if (functor == nullptr) {
        return;
    }
    functor->Invoke(self == nullptr ? nullptr : self->Element());
}

// The instances of CFunctor2 share this code; one stands for all.
using ScrollFunctor = ui::CFunctor2<ui::CScreenElement*, std::int32_t, ui::CListView>;

// Purpose: Calls the member function a two-argument UI callback (button
// click, scroll, selection) is bound to.
std::uint32_t __fastcall CFunctor2_Invoke(ui::CFunctor2<ui::CScreenElement*, std::int32_t, ui::CListView>* self, void*,
                                          ui::CScreenElement* sender, std::int32_t value) {
    return self->CFunctor2::Invoke(sender, value);
}

// Purpose: Recomputes a list view's scroll bar after it was resized.
std::uint32_t __fastcall CListView_OnResized(ui::ElementThis<ui::CListView>* self, void*, const PixelRect* /*rect*/,
                                             const std::int32_t* /*delta*/) {
    return ui::ObjectFromElement<ui::CListView>(self)->UpdateScrollBar();
}

void RemoveLines(ui::CListView* self) {
    for (auto line = static_cast<std::int32_t>(self->lines.length - 1); line >= 0; --line) {
        self->RemoveLine(static_cast<std::uint32_t>(line));
    }
    self->top_line = 0;
    self->selection = -1;
}

// Purpose: Removes every column and line of a list view.
std::uint32_t __fastcall CListView_Clear(ui::CListView* self, void*) {
    for (auto column = static_cast<std::int32_t>(self->columns.length - 1); column >= 0; --column) {
        self->RemoveColumn(static_cast<std::uint32_t>(column));
    }
    RemoveLines(self);
    return self->LayoutLines();
}

// Purpose: Removes every line of a list view (keeps the columns).
void __fastcall CListView_RemoveAllLines(ui::CListView* self, void*) {
    RemoveLines(self);
    self->LayoutLines();
    self->LayoutCells();
}

// Purpose: The control in a list view cell (line, column), creating an
// empty entry for it if there is none.
ui::CScreenElement* __fastcall CListView_GetCell(ui::CListView* self, void*, std::uint32_t line,
                                                 std::uint32_t column) {
    return ui::list_view::LookUpCell(self, ui::list_view::CellKey(line, column));
}

// Purpose: The skip-list dictionaries' insert slot: inserts an entry (its
// key two dwords before the address given), true on success.
std::uint32_t __fastcall WCSkipListBase_insert(watcom::SkipNonTempBase* self, void*, const std::uint32_t* item) {
    return self->BaseInsert(item - 2) != nullptr ? 1 : 0;
}

template <typename Vector, typename BareResize>
std::uint32_t ResizeAndClamp(Vector* vector, BareResize bareResize, std::uint32_t size) {
    const std::uint32_t result = bareResize(vector, nullptr, size);
    if (result != 0 && vector->length > size) {
        vector->length = size;
    }
    return result;
}

// The list box's ScrollTo: the same code as the text view's (the scroll bar
// lies at the same offset), folded into one function by the linker.
std::uint32_t __fastcall CListBox_ScrollTo(ui::CListBox* self, void*, std::uint32_t line) {
    self->scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return self->Element()->Invalidate();
}
S3RE_FOLDED(0x00420d60, CTextView_ScrollTo, CListBox_ScrollTo);

// Purpose: Resizes a list view's column vector.
std::uint32_t __fastcall WCValOrderedVector_CColumn_resize(ColumnVector* self, void*, std::uint32_t size) {
    return ResizeAndClamp(self, S3RE_CALL(kColumnBareResize, WCBareVectorBase_CColumn_resize), size);
}

// Purpose: Resizes a list view's line vector.
std::uint32_t __fastcall WCValOrderedVector_CLine_resize(LineVector* self, void*, std::uint32_t size) {
    return ResizeAndClamp(self, S3RE_CALL(kLineBareResize, WCBareVectorBase_CLine_resize), size);
}

// Purpose: Allocates a link of a list of bools.
watcom::SLink* __fastcall WCValSList_bool_NewLink(watcom::IsvSList* self, void*, const std::uint8_t* value) {
    void* const block = self->allocator != nullptr ? self->allocator(kLinkBytes)
                                                   : S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kLinkBytes);
    if (block != nullptr) {
        auto* const link = static_cast<watcom::ValueLink<std::uint8_t>*>(block);
        link->next = nullptr;
        link->value = *value;
    }
    return static_cast<watcom::SLink*>(block);
}

// Purpose: Gets a GDI device context for a DirectDraw surface (text drawing).
std::int32_t __fastcall DirectX_CSurface_DDGetDC(framework::CSurface* self, void*, ddraw::DeviceContext* dcOut) {
    const std::int32_t hr =
        self->surface->GetDC(dcOut);
    if (hr == 0 || hr == ddraw::kWasStillDrawing) {
        return hr;
    }
    return self->CheckResult(hr, texts::kDDGetDC);
}

// Purpose: Gives a surface's device context back (after drawing text).
std::int32_t __fastcall CScreenElement_ReleaseDC(ui::CScreenElement* /*self*/, void*, framework::CSurface* surface,
                                                 ddraw::DeviceContext dc) {
    return ddraw::ReleaseDCChecked(surface, dc);
}

// Purpose: Passes a message up to the element's container (to the screen's queue).
std::uint32_t __fastcall CScreenElement_QueueMessage(ui::CScreenElement* self, void*, Message message) {
    const auto* const parent = self->parent;
    if (parent == nullptr) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kNotConnectedToScreen, texts::kDialogFile,
                                                            kPostMessageLine);
        return 0;  // (not reached: it throws)
    }
    return parent->Element()->QueueMessage(message);
}

using GetFn = decltype(&CScreen_GetScreen);
S3RE_HOOK(0x00417f90, CScreen_GetScreen, GetFn, Original_CScreen_GetScreen, CScreen_GetScreen);
S3RE_HOOK(0x0041a9a0, CButton_IsChecked, decltype(&CButton_IsChecked), Original_CButton_IsChecked, CButton_IsChecked);
S3RE_HOOK(0x0041df30, CStaticSurface_GetSurface, decltype(&CStaticSurface_GetSurface), Original_CStaticSurface_GetSurface, CStaticSurface_GetSurface);
S3RE_HOOK(0x0041f240, CListBox_GetItems, decltype(&CListBox_GetItems), Original_CListBox_GetItems, CListBox_GetItems);
S3RE_HOOK(0x0041f3a0, CListBox_GetSelection, decltype(&CListBox_GetSelection), Original_CListBox_GetSelection, CListBox_GetSelection);
S3RE_HOOK(0x00424570, CListView_GetFullyVisibleLineCount, decltype(&CListView_GetFullyVisibleLineCount), Original_CListView_GetFullyVisibleLineCount,
          CListView_GetFullyVisibleLineCount);
S3RE_HOOK(0x00424580, CListView_GetLineCount, decltype(&CListView_GetLineCount), Original_CListView_GetLineCount, CListView_GetLineCount);
S3RE_HOOK(0x004245b0, CListView_GetDefaultLineHeight, decltype(&CListView_GetDefaultLineHeight), Original_CListView_GetDefaultLineHeight,
          CListView_GetDefaultLineHeight);
S3RE_HOOK(0x0041acb0, CImageButton_SetGfxFile,decltype(&CImageButton_SetGfxFile), Original_CImageButton_SetGfxFile, CImageButton_SetGfxFile);
S3RE_HOOK(0x0041ca50, CStaticText_SetFormat,decltype(&CStaticText_SetFormat), Original_CStaticText_SetFormat, CStaticText_SetFormat);
S3RE_HOOK(0x004276a0, CColumn_SetTooltipTextId,decltype(&CColumn_SetTooltipTextId), Original_CColumn_SetTooltipTextId, CColumn_SetTooltipTextId);
S3RE_HOOK(0x00427920, CDialog_SetDefaultButton, decltype(&CDialog_SetDefaultButton), Original_CDialog_SetDefaultButton, CDialog_SetDefaultButton);
S3RE_HOOK(0x00427930, CDialog_SetCancelButton,decltype(&CDialog_SetCancelButton), Original_CDialog_SetCancelButton, CDialog_SetCancelButton);
S3RE_HOOK(0x0041ca20, CStaticText_SetHighlight,decltype(&CStaticText_SetHighlight), Original_CStaticText_SetHighlight, CStaticText_SetHighlight);
S3RE_HOOK(0x0041ca30, CStaticText_SetColor,decltype(&CStaticText_SetColor), Original_CStaticText_SetColor, CStaticText_SetColor);
S3RE_HOOK(0x0041d7c0, CStaticImage_SetImage,decltype(&CStaticImage_SetImage), Original_CStaticImage_SetImage, CStaticImage_SetImage);
S3RE_HOOK(0x0041d9c0, CStaticFrame_SetFrame,decltype(&CStaticFrame_SetFrame), Original_CStaticFrame_SetFrame, CStaticFrame_SetFrame);
S3RE_HOOK(0x0041dbc0, CStaticColorIndexedFrame_SetFrame,decltype(&CStaticColorIndexedFrame_SetFrame), Original_CStaticColorIndexedFrame_SetFrame,
          CStaticColorIndexedFrame_SetFrame);
S3RE_HOOK(0x0041acc0, CImageButton_SetImages, decltype(&CImageButton_SetImages), Original_CImageButton_SetImages, CImageButton_SetImages);
S3RE_HOOK(0x0041b960, CTextButton_SetStyle,decltype(&CTextButton_SetStyle), Original_CTextButton_SetStyle, CTextButton_SetStyle);
S3RE_HOOK(0x00419b10, CEditControl_OnFocusChanged, decltype(&CEditControl_OnFocusChanged), Original_CEditControl_OnFocusChanged,
          CEditControl_OnFocusChanged);
S3RE_HOOK(0x00417f30, CScreen_InitDialogs, decltype(&CScreen_InitDialogs), Original_CScreen_InitDialogs, CScreen_InitDialogs);
S3RE_HOOK(0x00420d40, CTextView_SetMaxLines,decltype(&CTextView_SetMaxLines), Original_CTextView_SetMaxLines, CTextView_SetMaxLines);
S3RE_HOOK(0x00420730, CTextView_Clear, decltype(&CTextView_Clear), Original_CTextView_Clear, CTextView_Clear);
S3RE_HOOK(0x00420d60, CTextView_ScrollTo, decltype(&CTextView_ScrollTo), Original_CTextView_ScrollTo, CTextView_ScrollTo);
S3RE_HOOK(0x00425110, CListView_ScrollTo, decltype(&CListView_ScrollTo), Original_CListView_ScrollTo, CListView_ScrollTo);
S3RE_HOOK(0x0041c9f0, CStaticText_SetTextId,decltype(&CStaticText_SetTextId), Original_CStaticText_SetTextId, CStaticText_SetTextId);
S3RE_HOOK(0x00422460, CDropdown_SetEnabled, decltype(&CDropdown_SetEnabled), Original_CDropdown_SetEnabled, CDropdown_SetEnabled);
S3RE_HOOK(0x0041a570, CEditControl_NotifyRejectedChar,decltype(&CEditControl_NotifyRejectedChar), Original_CEditControl_NotifyRejectedChar,
          CEditControl_NotifyRejectedChar);
S3RE_HOOK(0x004281a0, CFunctor2_Invoke, decltype(&CFunctor2_Invoke), Original_CFunctor2_Invoke, CFunctor2_Invoke);
S3RE_HOOK(0x004268c0, CListView_OnResized, decltype(&CListView_OnResized), Original_CListView_OnResized, CListView_OnResized);
S3RE_HOOK(0x00423a20, CListView_Clear, decltype(&CListView_Clear), Original_CListView_Clear, CListView_Clear);
S3RE_HOOK(0x00423a70, CListView_RemoveAllLines,decltype(&CListView_RemoveAllLines), Original_CListView_RemoveAllLines, CListView_RemoveAllLines);
S3RE_HOOK(0x00424e60, CListView_GetCell, decltype(&CListView_GetCell), Original_CListView_GetCell, CListView_GetCell);
S3RE_HOOK(0x00428180, WCSkipListBase_insert, decltype(&WCSkipListBase_insert), Original_WCSkipListBase_insert, WCSkipListBase_insert);
S3RE_HOOK(0x00429940, WCValOrderedVector_CColumn_resize, decltype(&WCValOrderedVector_CColumn_resize), Original_WCValOrderedVector_CColumn_resize,
          WCValOrderedVector_CColumn_resize);
S3RE_HOOK(0x00429960, WCValOrderedVector_CLine_resize, decltype(&WCValOrderedVector_CLine_resize), Original_WCValOrderedVector_CLine_resize,
          WCValOrderedVector_CLine_resize);
using NewLinkFn = decltype(&WCValSList_bool_NewLink);
S3RE_HOOK(0x004298d0, WCValSList_bool_NewLink, NewLinkFn, Original_WCValSList_bool_NewLink, WCValSList_bool_NewLink);
S3RE_HOOK(0x00419ae0, DirectX_CSurface_DDGetDC, decltype(&DirectX_CSurface_DDGetDC), Original_DirectX_CSurface_DDGetDC, DirectX_CSurface_DDGetDC);
using ReleaseDCFn = decltype(&CScreenElement_ReleaseDC);
S3RE_HOOK(0x00416080, CScreenElement_ReleaseDC, ReleaseDCFn, Original_CScreenElement_ReleaseDC,
          CScreenElement_ReleaseDC);
S3RE_HOOK(0x004160f0, CScreenElement_QueueMessage, decltype(&CScreenElement_QueueMessage), Original_CScreenElement_QueueMessage,
          CScreenElement_QueueMessage);

}  // namespace s3re::game
