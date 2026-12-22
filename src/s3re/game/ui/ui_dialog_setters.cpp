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
//   CScreenElement::PostMessage (0x004160f0; slot 31): (message by value)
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
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "test/difftest.h"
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
constexpr std::uint32_t kLinkBytes = 8;         // WCValSList<bool> link: next, value

using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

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
    return &self->items;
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
    self->Virtual().Invalidate();
}

// Purpose: Gives a static text its own colour.
void __fastcall CStaticText_SetColor(ui::CStaticText* self, void*, std::uint32_t colour) {
    self->unk20 = 1;
    self->text_colour = colour;
    self->Virtual().Invalidate();
}

// Purpose: Changes the GUI image a static image shows.
void __fastcall CStaticImage_SetImage(ui::CStaticImage* self, void*, std::uint32_t image) {
    self->image = image;
    self->Virtual().Invalidate();
}

// Purpose: Changes the sprite (file, frame) a static frame shows.
void __fastcall CStaticFrame_SetFrame(ui::CStaticFrame* self, void*, std::uint32_t file,
                                               std::uint32_t frame) {
    self->file = file;
    self->frame = frame;
    self->Virtual().Invalidate();
}

// Purpose: Changes the palette-indexed image a static frame shows.
void __fastcall CStaticColorIndexedFrame_SetFrame(ui::CStaticColorIndexedFrame* self, void*,
                                                           std::uint32_t file, std::uint32_t frame,
                                                           std::uint32_t colour) {
    self->file = file;
    self->frame = frame;
    self->colour = colour;
    self->Virtual().Invalidate();
}

// Purpose: Sets an image button's GFX file and its normal, pressed and hover frames.
std::uint32_t __fastcall CImageButton_SetImages(ui::CImageButton* self, void*, std::uint32_t file, std::uint32_t normal,
                                                std::uint32_t pressed, std::uint32_t hover) {
    self->file = file;
    self->normal = normal;
    self->pressed = pressed;
    self->hover = hover;
    return self->Element()->Virtual().Invalidate();
}

// Purpose: Sets a text button's text style.
void __fastcall CTextButton_SetStyle(ui::CTextButton* self, void*, std::uint32_t style) {
    self->style = style;
    self->Element()->Virtual().Invalidate();
}

// Purpose: Redraws an edit field when it gains or loses the focus (the cursor).
std::uint32_t __fastcall CEditControl_OnFocusChanged(ui::ElementThis<ui::CEditControl>* self, void*, std::uint32_t /*focused*/) {
    const std::uint32_t result =
        ui::ObjectFromElement<ui::CEditControl>(self)->Element()->Virtual().Invalidate();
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
    return self->Element()->Virtual().Invalidate();
}

// Purpose: Scrolls a list view so that `line` is its top line.
std::uint32_t __fastcall CListView_ScrollTo(ui::CListView* self, void*, std::uint32_t line) {
    self->scroll_bar.SetPosition(static_cast<std::int32_t>(line));
    return self->Element()->Virtual().Invalidate();
}

// Purpose: Sets a static text to one of the game's texts (by text id).
void __fastcall CStaticText_SetTextId(ui::CStaticText* self, void*, std::uint32_t textId) {
    using GraphicsDataFn = std::uint32_t(__stdcall*)();
    auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
    const char* const text = (graphics)->TextAddress(textId, kNoTextVariant);
    (&self->text)
        ->AssignTextOrEmpty(text);
    self->Virtual().Invalidate();
}

// Purpose: Enables or disables a dropdown together with its drop list.
std::uint32_t __fastcall CDropdown_SetEnabled(CDropdown* self, void*, std::uint32_t enabled) {
    self->ui::CControl::SetEnabled(enabled);
    return self->list.ControlVirtual().SetEnabled(enabled);
}

// Purpose: Tells an edit field's listener that a typed character was refused
// (probably to beep).
void __fastcall CEditControl_NotifyRejectedChar(ui::CEditControl* self, void*) {
    ui::CFunctor* functor = self->reject_functor;
    if (functor == nullptr) {
        return;
    }
    functor->Invoke(self == nullptr ? nullptr : self->Element());
}

// Purpose: Calls the member function a two-argument UI callback (button
// click, scroll, selection) is bound to.
std::uint32_t __fastcall CFunctor2_Invoke(const ui::CFunctor* self, void*, std::uint32_t a, std::uint32_t b) {
    const auto method = reinterpret_cast<Thiscall2>(self->handler);
    // The pointer to member's `this`: the owner's virtual base that
    // base_index picks in its vbtable (counted from the vbptr at +4).
    const std::int32_t* const* const vbptr = &self->owner->vbptr;
    const std::int32_t displacement = (*vbptr)[self->base_index / 4];
    return method(reinterpret_cast<std::uintptr_t>(vbptr) + displacement + self->this_delta, nullptr, a, b);
}

// Purpose: Recomputes a list view's scroll bar after it was resized.
std::uint32_t __fastcall CListView_OnResized(ui::ElementThis<ui::CListView>* self, void*, std::uint32_t /*rect*/,
                                             std::uint32_t /*delta*/) {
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

template <typename BareResize>
std::uint32_t ResizeAndClamp(watcom::VectorBase* vector, BareResize bareResize, std::uint32_t size) {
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
    return self->Element()->Virtual().Invalidate();
}
S3RE_FOLDED(0x00420d60, CTextView_ScrollTo, CListBox_ScrollTo);

// Purpose: Resizes a list view's column vector.
std::uint32_t __fastcall WCValOrderedVector_CColumn_resize(watcom::VectorBase* self, void*, std::uint32_t size) {
    return ResizeAndClamp(self, S3RE_CALL(kColumnBareResize, WCBareVectorBase_CColumn_resize), size);
}

// Purpose: Resizes a list view's line vector.
std::uint32_t __fastcall WCValOrderedVector_CLine_resize(watcom::VectorBase* self, void*, std::uint32_t size) {
    return ResizeAndClamp(self, S3RE_CALL(kLineBareResize, WCBareVectorBase_CLine_resize), size);
}

// A WCValSList<bool> and its links.
struct BoolList {
    std::uint8_t unk00[0x10];
    void*(__fastcall* allocate)(std::uint32_t size);  // 0x10 the link allocator (0: operator new)
};
struct BoolLink {
    std::uint32_t next;
    std::uint8_t value;
};

// Purpose: Allocates a link of a list of bools.
BoolLink* __fastcall WCValSList_bool_NewLink(const BoolList* self, void*, const std::uint8_t* value) {
    const auto allocator = self->allocate;
    auto* const link =
        allocator != nullptr
            ? static_cast<BoolLink*>(allocator(kLinkBytes))
            : static_cast<BoolLink*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kLinkBytes));
    if (link != nullptr) {
        link->next = 0;
        link->value = *value;
    }
    return link;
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
std::uint32_t __fastcall CScreenElement_PostMessage(ui::CScreenElement* self, void*, Message message) {
    const auto* const parent = self->parent;
    if (parent == nullptr) {
        using AssertFn = std::uint32_t(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        return S3RE_CALL_AS(kThrowAssert, Win32_ThrowAssertmentFailed, AssertFn)(texts::kNotConnectedToScreen,
                                                                                 texts::kDialogFile, kPostMessageLine);
    }
    return parent->Element()->Virtual().Post(message);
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
S3RE_HOOK(0x004160f0, CScreenElement_PostMessage, decltype(&CScreenElement_PostMessage), Original_CScreenElement_PostMessage,
          CScreenElement_PostMessage);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h)
// ---------------------------------------------------------------------------

namespace {

// Field offsets (from `this` as each member gets it).
namespace off {
constexpr std::int32_t kListViewColumnCount = 0xdc;
constexpr std::int32_t kListViewLineCount = 0xf8;
constexpr std::int32_t kEditVbPtr = -0x6c;          // from the edit control's element part
constexpr std::int32_t kEditRejectFunctor = 0x3c;   // from the edit control's start
constexpr std::int32_t kTextViewMaxLines = 0x420;
constexpr std::int32_t kDropdownList = 0x1c8;
constexpr std::int32_t kVectorEntries = 0x14;       // WCValOrderedVector's entry count
constexpr std::int32_t kListAllocator = 0x10;       // WCValSList's allocator function
constexpr std::int32_t kSurfaceInterface = 0x08;    // DirectX::CSurface's IDirectDrawSurface
}  // namespace off

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: the tests' buffers
    return *reinterpret_cast<T*>(self + offset);
}

namespace kit = ui::kit;
using kit::At;
using kit::kThis;

constexpr std::uint32_t kListBuffer = 0x2c00;  // what the allocation stubs return
constexpr std::size_t kDisplacement = 0x100;    // virtual bases sit this far after their vbptr

// The allocation stubs and the find/insert stubs sometimes return a pointer
// into the buffer, sometimes 0.
std::uint32_t AllocatingEffect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u + call.args[0];
    for (std::uint32_t i = 1; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    if (call.callee == kOperatorNew || call.callee == kSkipFind || call.callee == kSkipInsert) {
        return (hash >> 8) % 4 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kListBuffer + 4 * (hash % 8));
    }
    if (call.callee == kCheckResult) {
        return (hash >> 8) % 3 == 0 ? static_cast<std::uint32_t>(ddraw::kSurfaceLost) : hash;
    }
    return hash;
}

std::uint32_t Arg(test::Rng& rng) {
    switch (rng.Below(4)) {
    case 0: return 0;
    case 1: return rng.Below(4);
    default: return rng.Next32();
    }
}

void NoSetup(test::Rng&, std::uint8_t*) {}

// The element at `this` has the fake vtable.
void ElementSetup(test::Rng&, std::uint8_t* buffer) { kit::FakeObject(buffer, kThis); }

// A vbptr at this + delta leading to an element with the fake vtable.
template <std::int32_t Delta>
void VbSetup(test::Rng&, std::uint8_t* buffer) {
    kit::VbPtr(buffer, static_cast<std::size_t>(static_cast<std::int32_t>(kThis) + Delta), kDisplacement, 0);
}

// Members whose comparison differs from the plain one (for the harness check).
struct Members {
    Set1Fn setTextId = static_cast<Set1Fn>(test::AnyFunction(&CStaticText_SetTextId));
    Set2Fn invoke = static_cast<Set2Fn>(test::AnyFunction(&CFunctor2_Invoke));
    GetFn clear = reinterpret_cast<GetFn>(&CListView_Clear);
    Set2Fn getCell = reinterpret_cast<Set2Fn>(&CListView_GetCell);
    ReleaseDCFn releaseDC = &CScreenElement_ReleaseDC;
};

template <typename Fn, typename Setup>
void CompareGet(test::Context& ctx, const char* name, Fn original, Fn ours, Setup setup, int cases,
                std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng&) { return original(test::AnyPointer(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours(test::AnyPointer(base + kThis), nullptr); }, mask, &AllocatingEffect);
}

template <typename Setup>
void CompareSet1(test::Context& ctx, const char* name, Set1Fn original, Set1Fn ours, Setup setup, int cases,
                 std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, setup,
        [&](std::uintptr_t base, test::Rng& r) { return original(base + kThis, nullptr, Arg(r)); },
        [&](std::uintptr_t base, test::Rng& r) { return ours(base + kThis, nullptr, Arg(r)); }, mask,
        &AllocatingEffect);
}

template <typename Setup>
void CompareSet2(test::Context& ctx, const char* name, Set2Fn original, Set2Fn ours, Setup setup, int cases) {
    kit::Compare(
        ctx, name, cases, setup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            return original(base + kThis, nullptr, a, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            return ours(base + kThis, nullptr, a, Arg(r));
        },
        0xffffffffu, &AllocatingEffect);
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kDialogInit, 2>()
        .Std<kGraphicsData, 0>()
        .This<kTextAddress, 2>()
        .This<kAssignText, 1>()
        .This<kReflow, 0>()
        .This<kScrollSetPosition, 1>()
        .This<kControlSetEnabled, 1>()
        .This<kUpdateScrollBar, 0>()
        .This<kRemoveColumn, 1>()
        .This<kRemoveLine, 1>()
        .This<kLayoutLines, 0>()
        .This<kLayoutCells, 0>()
        .This<kSkipFind, 1>()
        .This<kSkipInsert, 1>()
        .This<kColumnBareResize, 1>()
        .This<kLineBareResize, 1>()
        .Cdecl<kOperatorNew, 1>()
        .This<kCheckResult, 2>()
        .Fast<kThrowAssert, 1>();

    CompareGet(ctx, "GetScreen", Original_CScreen_GetScreen, &CScreen_GetScreen, NoSetup, cases);
    CompareGet(ctx, "IsChecked", Original_CButton_IsChecked, &CButton_IsChecked, NoSetup, cases, 0xff);
    CompareGet(ctx, "GetSurface", Original_CStaticSurface_GetSurface, &CStaticSurface_GetSurface, NoSetup, cases);
    CompareGet(ctx, "GetItems", reinterpret_cast<GetFn>(Original_CListBox_GetItems), reinterpret_cast<GetFn>(&CListBox_GetItems), NoSetup, cases);
    CompareGet(ctx, "GetSelection", reinterpret_cast<GetFn>(Original_CListBox_GetSelection), reinterpret_cast<GetFn>(&CListBox_GetSelection), NoSetup, cases);
    CompareGet(ctx, "FullyVisible", reinterpret_cast<GetFn>(Original_CListView_GetFullyVisibleLineCount), reinterpret_cast<GetFn>(&CListView_GetFullyVisibleLineCount),
               NoSetup, cases);
    CompareGet(ctx, "LineCount", reinterpret_cast<GetFn>(Original_CListView_GetLineCount), reinterpret_cast<GetFn>(&CListView_GetLineCount), NoSetup, cases);
    CompareGet(ctx, "DefaultHeight", reinterpret_cast<GetFn>(Original_CListView_GetDefaultLineHeight), reinterpret_cast<GetFn>(&CListView_GetDefaultLineHeight),
               NoSetup, cases);
    CompareSet1(ctx, "SetGfxFile", static_cast<Set1Fn>(test::AnyFunction(Original_CImageButton_SetGfxFile)), static_cast<Set1Fn>(test::AnyFunction(&CImageButton_SetGfxFile)), NoSetup, cases);
    CompareSet1(ctx, "SetFormat", static_cast<Set1Fn>(test::AnyFunction(Original_CStaticText_SetFormat)), static_cast<Set1Fn>(test::AnyFunction(&CStaticText_SetFormat)), NoSetup, cases);
    CompareSet1(ctx, "SetTooltipTextId", static_cast<Set1Fn>(test::AnyFunction(Original_CColumn_SetTooltipTextId)), static_cast<Set1Fn>(test::AnyFunction(&CColumn_SetTooltipTextId)), NoSetup, cases);
    CompareSet1(ctx, "SetDefaultButton", reinterpret_cast<Set1Fn>(Original_CDialog_SetDefaultButton), reinterpret_cast<Set1Fn>(&CDialog_SetDefaultButton), NoSetup, cases);
    CompareSet1(ctx, "SetCancelButton", static_cast<Set1Fn>(test::AnyFunction(Original_CDialog_SetCancelButton)), static_cast<Set1Fn>(test::AnyFunction(&CDialog_SetCancelButton)), NoSetup, cases);
    CompareSet1(ctx, "SetHighlight", static_cast<Set1Fn>(test::AnyFunction(Original_CStaticText_SetHighlight)), static_cast<Set1Fn>(test::AnyFunction(&CStaticText_SetHighlight)), ElementSetup, cases);
    CompareSet1(ctx, "SetColor", static_cast<Set1Fn>(test::AnyFunction(Original_CStaticText_SetColor)), static_cast<Set1Fn>(test::AnyFunction(&CStaticText_SetColor)), ElementSetup, cases);
    CompareSet1(ctx, "SetImage", static_cast<Set1Fn>(test::AnyFunction(Original_CStaticImage_SetImage)), static_cast<Set1Fn>(test::AnyFunction(&CStaticImage_SetImage)), ElementSetup, cases);
    CompareSet2(ctx, "SetFrame", static_cast<Set2Fn>(test::AnyFunction(Original_CStaticFrame_SetFrame)), static_cast<Set2Fn>(test::AnyFunction(&CStaticFrame_SetFrame)), ElementSetup, cases);
    kit::Compare(
        ctx, "ColorIndexedSetFrame", cases, ElementSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r);
            return Original_CStaticColorIndexedFrame_SetFrame(reinterpret_cast<ui::CStaticColorIndexedFrame*>(base + kThis), nullptr, a, b, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r);
            return CStaticColorIndexedFrame_SetFrame(reinterpret_cast<ui::CStaticColorIndexedFrame*>(base + kThis), nullptr, a, b, Arg(r));
        });
    kit::Compare(
        ctx, "SetImages", cases, VbSetup<4>,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r), c = Arg(r);
            return Original_CImageButton_SetImages(reinterpret_cast<ui::CImageButton*>(base + kThis), nullptr, a, b, c, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r), c = Arg(r);
            return CImageButton_SetImages(reinterpret_cast<ui::CImageButton*>(base + kThis), nullptr, a, b, c, Arg(r));
        });
    CompareSet1(ctx, "TextButtonSetStyle", static_cast<Set1Fn>(test::AnyFunction(Original_CTextButton_SetStyle)), static_cast<Set1Fn>(test::AnyFunction(&CTextButton_SetStyle)), VbSetup<4>, cases);
    CompareSet1(ctx, "EditOnFocusChanged", static_cast<Set1Fn>(test::AnyFunction(Original_CEditControl_OnFocusChanged)),
                static_cast<Set1Fn>(test::AnyFunction(&CEditControl_OnFocusChanged)),
                VbSetup<off::kEditVbPtr>, cases);
    CompareSet2(ctx, "InitDialogs", reinterpret_cast<Set2Fn>(Original_CScreen_InitDialogs),
                reinterpret_cast<Set2Fn>(&CScreen_InitDialogs), VbSetup<4>, cases);
    // SetMaxLines: the stored maximum sometimes equal to the argument (0..3).
    CompareSet1(ctx, "SetMaxLines", static_cast<Set1Fn>(test::AnyFunction(Original_CTextView_SetMaxLines)), static_cast<Set1Fn>(test::AnyFunction(&CTextView_SetMaxLines)),
                [](test::Rng& r, std::uint8_t* b) { kit::Put(b, kThis + off::kTextViewMaxLines, r.Below(4)); },
                cases);
    CompareGet(ctx, "TextViewClear", reinterpret_cast<GetFn>(Original_CTextView_Clear), reinterpret_cast<GetFn>(&CTextView_Clear), NoSetup, cases);
    CompareSet1(ctx, "TextViewScrollTo", reinterpret_cast<Set1Fn>(Original_CTextView_ScrollTo), reinterpret_cast<Set1Fn>(&CTextView_ScrollTo), VbSetup<4>, cases);
    CompareSet1(ctx, "ListViewScrollTo", reinterpret_cast<Set1Fn>(Original_CListView_ScrollTo), reinterpret_cast<Set1Fn>(&CListView_ScrollTo), VbSetup<4>, cases);
    CompareSet1(ctx, "SetTextId", static_cast<Set1Fn>(test::AnyFunction(Original_CStaticText_SetTextId)), ours.setTextId, ElementSetup, cases);
    CompareSet1(ctx, "DropdownSetEnabled", reinterpret_cast<Set1Fn>(Original_CDropdown_SetEnabled), reinterpret_cast<Set1Fn>(&CDropdown_SetEnabled),
                [](test::Rng&, std::uint8_t* b) { kit::FakeObject(b, kThis + off::kDropdownList); }, cases);
    // NotifyRejectedChar: no functor, or a functor object with the fake vtable.
    CompareGet(ctx, "NotifyRejectedChar", static_cast<GetFn>(test::AnyFunction(Original_CEditControl_NotifyRejectedChar)), static_cast<GetFn>(test::AnyFunction(&CEditControl_NotifyRejectedChar)),
               [](test::Rng& r, std::uint8_t* b) {
                   kit::VbPtr(b, kThis + 4, kDisplacement, 0);
                   if (r.Chance(1, 3)) {
                       kit::Put(b, kThis + off::kEditRejectFunctor, 0);
                   } else {
                       kit::Link(b, kThis + off::kEditRejectFunctor, 0x2a00);
                       kit::FakeObject(b, 0x2a00);
                   }
               },
               cases);
    // Invoke: the object at 0x2000 (its vbptr at +4 -> a vbtable at
    // kVbTables + 8 with random small entries), the method one of the fake
    // virtual stubs (thiscall, 2 arguments: slot 11).
    CompareSet2(ctx, "FunctorInvoke", static_cast<Set2Fn>(test::AnyFunction(Original_CFunctor2_Invoke)), ours.invoke,
                [](test::Rng& r, std::uint8_t* b) {
                    kit::Link(b, kThis + 4, 0x2000);
                    kit::Link(b, 0x2004, kit::kVbTables + 8);
                    for (int k = 0; k < 2; ++k) {
                        kit::Put(b, kit::kVbTables + 8 + 4 * k, static_cast<std::uint32_t>(r.Range(-0x80, 0x80)));
                    }
                    std::uint32_t method = 0;
                    std::memcpy(&method, b + kit::kVtable + 4 * 11, 4);
                    kit::Put(b, kThis + 8, method);
                    kit::Put(b, kThis + 0xc, static_cast<std::uint32_t>(r.Range(-0x40, 0x40)));
                    kit::Put(b, kThis + 0x10, 4 * r.Below(2));
                },
                cases);
    CompareSet2(ctx, "ListViewOnResized", static_cast<Set2Fn>(test::AnyFunction(Original_CListView_OnResized)),
                static_cast<Set2Fn>(test::AnyFunction(&CListView_OnResized)), NoSetup, cases);
    // The counts small (sometimes 0 or negative).
    auto counts = [](test::Rng& r, std::uint8_t* b) {
        kit::Put(b, kThis + off::kListViewColumnCount, static_cast<std::uint32_t>(r.Range(-2, 5)));
        kit::Put(b, kThis + off::kListViewLineCount, static_cast<std::uint32_t>(r.Range(-2, 5)));
    };
    CompareGet(ctx, "ListViewClear", reinterpret_cast<GetFn>(Original_CListView_Clear), ours.clear, counts, cases);
    CompareGet(ctx, "RemoveAllLines", static_cast<GetFn>(test::AnyFunction(Original_CListView_RemoveAllLines)), static_cast<GetFn>(test::AnyFunction(&CListView_RemoveAllLines)), counts, cases);
    // GetCell: find/insert return a pointer into the buffer or 0; both 0
    // would read address 0 (as the original): those cases are skipped by
    // giving insert's 0 a pointer (the effect returns 0 only for find then).
    kit::Compare(
        ctx, "GetCell", cases, NoSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            return reinterpret_cast<std::uint32_t>(
                Original_CListView_GetCell(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, a, Arg(r)));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            return ours.getCell(base + kThis, nullptr, a, Arg(r));
        },
        0xffffffffu, [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            if (call.callee == kSkipFind) {
                return AllocatingEffect(call, raw);
            }
            return static_cast<std::uint32_t>(kit::Current().base + kListBuffer + 0x40);
        });
    CompareSet1(ctx, "SkipListInsert", test::AnyFunction(Original_WCSkipListBase_insert), test::AnyFunction(&WCSkipListBase_insert), NoSetup, cases);
    auto smallCount = [](test::Rng& r, std::uint8_t* b) {
        kit::Put(b, kThis + off::kVectorEntries, r.Below(6));
    };
    CompareSet1(ctx, "ColumnResize", test::AnyFunction(Original_WCValOrderedVector_CColumn_resize),
                test::AnyFunction(&WCValOrderedVector_CColumn_resize), smallCount, cases);
    CompareSet1(ctx, "LineResize", test::AnyFunction(Original_WCValOrderedVector_CLine_resize),
                test::AnyFunction(&WCValOrderedVector_CLine_resize), smallCount, cases);
    // NewLink: the allocator a fake virtual stub (fastcall-compatible: it
    // takes ECX and pops nothing: slot 4, no arguments) or none.
    kit::Compare(
        ctx, "NewLink", cases,
        [](test::Rng& r, std::uint8_t* b) {
            if (r.Chance(1, 2)) {
                kit::Put(b, kThis + off::kListAllocator, 0);
            } else {
                std::uint32_t stub = 0;
                std::memcpy(&stub, b + kit::kVtable + 4 * 4, 4);
                kit::Put(b, kThis + off::kListAllocator, stub);
            }
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return reinterpret_cast<std::uintptr_t>(Original_WCValSList_bool_NewLink(reinterpret_cast<const game::BoolList*>(base + kThis), nullptr,
                                                    reinterpret_cast<const std::uint8_t*>(base + 0x100 + r.Below(8))));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return reinterpret_cast<std::uintptr_t>(WCValSList_bool_NewLink(reinterpret_cast<const game::BoolList*>(base + kThis), nullptr,
                                           reinterpret_cast<const std::uint8_t*>(base + 0x100 + r.Below(8))));
        },
        0xffffffffu, [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            if (call.callee == kit::kVirtualId + 16 || call.callee == kOperatorNew) {
                return (call.self + call.args[0]) % 4 == 0 ? 0
                                                           : static_cast<std::uint32_t>(kit::Current().base + kListBuffer);
            }
            return AllocatingEffect(call, raw);
        });
    // DDGetDC: the interface at 0x2400 (fake COM vtable; GetDC returns DD_OK,
    // still drawing or another code by the hash).
    auto surface = [](test::Rng&, std::uint8_t* b) {
        kit::Link(b, kThis + off::kSurfaceInterface, 0x2400);
        kit::FakeComObject(b, 0x2400);
    };
    auto hresults = [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
        const std::uint32_t h = AllocatingEffect(call, raw);
        if (call.callee >= kit::kComId) {
            switch (h % 4) {
            case 0: return 0;
            case 1: return static_cast<std::uint32_t>(ddraw::kWasStillDrawing);
            case 2: return static_cast<std::uint32_t>(ddraw::kSurfaceLost);
            default: return h;
            }
        }
        return h;
    };
    kit::Compare(
        ctx, "DDGetDC", cases, surface,
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(Original_DirectX_CSurface_DDGetDC(reinterpret_cast<framework::CSurface*>(base + kThis), nullptr, reinterpret_cast<ddraw::DeviceContext*>(static_cast<std::uintptr_t>(Arg(r)))));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(DirectX_CSurface_DDGetDC(reinterpret_cast<framework::CSurface*>(base + kThis), nullptr, reinterpret_cast<ddraw::DeviceContext*>(static_cast<std::uintptr_t>(Arg(r)))));
        },
        0xffffffffu, hresults);
    kit::Compare(
        ctx, "ReleaseDC", cases, surface,
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(Original_CScreenElement_ReleaseDC(test::AnyPointer(Arg(r)), nullptr, reinterpret_cast<s3re::game::framework::CSurface*>(base + kThis), test::AnyPointer(Arg(r))));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(ours.releaseDC(test::AnyPointer(Arg(r)), nullptr, reinterpret_cast<s3re::game::framework::CSurface*>(base + kThis), test::AnyPointer(Arg(r))));
        },
        0xffffffffu, hresults);
    // PostMessage: no parent, or a parent at 0x2200 whose vbptr (+4) leads
    // to an element with the fake vtable.
    kit::Compare(
        ctx, "PostMessage", cases,
        [](test::Rng& r, std::uint8_t* b) {
            if (r.Chance(1, 4)) {
                kit::Put(b, kThis + offsetof(ui::CScreenElement, parent), 0);
            } else {
                kit::Link(b, kThis + offsetof(ui::CScreenElement, parent), 0x2200);
                kit::VbPtr(b, 0x2204, 0x40, 1);
            }
        },
        [&](std::uintptr_t base, test::Rng& r) {
            Message m{};
            for (auto& w : ui::MessageWords(m)) {
                w = Arg(r);
            }
            return Original_CScreenElement_PostMessage(reinterpret_cast<ui::CScreenElement*>(base + kThis), nullptr, m);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            Message m{};
            for (auto& w : ui::MessageWords(m)) {
                w = Arg(r);
            }
            return CScreenElement_PostMessage(reinterpret_cast<ui::CScreenElement*>(base + kThis), nullptr, m);
        });
}

// Wrong implementations (one per harness check).
std::uint32_t __fastcall WrongSetTextId(CButton* self, void* edx, std::uint32_t id) {
    CStaticText_SetTextId(reinterpret_cast<ui::CStaticText*>(self), edx, id + 1);
    return 0;
}
std::uint32_t __fastcall WrongInvoke(ui::CImageButton* self, void* edx, std::uint32_t a, std::uint32_t b) {
    return CFunctor2_Invoke(reinterpret_cast<const ui::CFunctor*>(self), edx, b, a);  // arguments swapped
}
std::uint32_t __fastcall WrongClear(ui::CImageButton* self, void* edx) {
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), off::kListViewColumnCount) -= 1;  // one column left
    return CListView_Clear(reinterpret_cast<ui::CListView*>(self), edx);
}
ui::CScreenElement* __fastcall WrongGetCell(ui::CImageButton* self, void* edx, std::uint32_t line, std::uint32_t column) {
    return CListView_GetCell(reinterpret_cast<ui::CListView*>(self), edx, column, line);
}
std::int32_t __fastcall WrongReleaseDC(CButton* self, void* edx, framework::CSurface* surface, std::uint32_t dc) {
    const std::int32_t hr = surface->surface->ReleaseDC(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(dc)));  // no retry
    (void)self;
    (void)edx;
    return (surface)->CheckResult(hr, texts::kDDReleaseDC);
}

}  // namespace

S3RE_TEST(UiDialogSetters_MatchOriginal) {
    CompareAll(ctx, Members{}, 400);
}

S3RE_TEST(UiDialogSetters_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.setTextId = test::AnyFunction(&WrongSetTextId); break;
        case 1: wrong.invoke = test::AnyFunction(&WrongInvoke); break;
        case 2: wrong.clear = test::AnyFunction(&WrongClear); break;
        case 3: wrong.getCell = test::AnyFunction(&WrongGetCell); break;
        default: wrong.releaseDC = test::AnyFunction(&WrongReleaseDC); break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
