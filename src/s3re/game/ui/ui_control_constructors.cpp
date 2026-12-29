// Constructors of CDialog, CProgressBar, CUpDown and CListView (Dirk\
// control.cpp, wip/listview-r10). All thiscall, EAX = this. The classes
// derive from CGroupControl (CControl at +0, CScreenGroup at +0x38) and
// virtually from CScreenElement; only the most derived constructor builds
// the virtual base and stores the vbtables (+4 and the group part's +0x3c).
// At the end each stores its vtables (+0, +0x38, the element's) and the
// vtordisp before the virtual base (vbtable[1] - (class size - 4)).
// Layouts in re/ui_classes.md.
//
// All are real C++ classes: the compiler builds and unwinds their bases and
// members in the original's order. The states of the string temporaries that
// make the empty captions are left out: only "string too long" could throw
// there, which these empty strings never reach.
//
// CDialog::CDialog (0x00427850): (RECT by value, background image, most
//   derived) ret 0x18: most derived: vbtables 0x6569f4 / 0x6569ec,
//   CScreenElement() 0x415610 on +0xc4 (unwind: ~CScreenElement 0x4156b0).
//   CGroupControl(rect, 0) 0x41a5a0; +0xb4 = the image, default and cancel
//   buttons (+0xb8, +0xbc) = 0; vtables 0x6569e8 / 0x6569dc / 0x656958,
//   vtordisp - 0xc0.
// CProgressBar::CProgressBar (0x00422ef0): (const RECT*, most derived) ret 8:
//   virtual base on +0x10c (vbtables 0x656804 / 0x6567fc); CGroupControl
//   (*rect, 0) (unwind: ~CGroupControl 0x41e210 on +0xb8); the caption (its
//   allocator byte the low byte of "most derived"); its number, a
//   CStaticText (0x41c3e0) on +0xb4 at the rect inset by 2 with font 0x24
//   (unwind: the caption, then ~CStaticText 0x41c580); the caption
//   destroyed; bar colour +0xf8 = 0xe67800, background +0xfc = 0xc82828,
//   value and maximum (+0x100, +0x104) = 0; vtables 0x6567f8 / 0x6567ec /
//   0x656768, vtordisp - 0x108; CScreenGroup::SetFlag1F 0x417be0(1) with
//   ECX = +0xb8 (the group part as the original computes it), the text's
//   slot 6 (SetFlag1F) with 1, the text added to the group (+0x38,
//   AddChild 0x416f10).
// CUpDown::CUpDown (0x00422830): (const RECT*, min, max, most derived) ret
//   0x10: virtual base on +0x224 (vbtables 0x65675c / 0x656754);
//   CGroupControl(*rect, 0); listener +0xb4 = 0; the caption (allocator byte
//   from "most derived"); the number, a CStaticText on +0xb8 at {left, top,
//   right - 12, bottom} with font 0x26; the up and down CImageButtons
//   (0x41abe0) on +0xfc / +0x17c at {right - 12, top, right, middle} /
//   {right - 12, middle, right, bottom} (middle = (top + bottom) / 2,
//   signed, rounded toward 0), images 0x2000a / 0x2000b, frames (0, 1, -1),
//   most derived (unwind: their virtual-base destructors 0x41e270); min
//   +0x1fc, value +0x204 = min, max +0x200; the buttons' callback (+0x208:
//   vtable 0x656750, this, CUpDown::OnButtonClicked 0x422e50, 0, 0) set as
//   both buttons' listener (+0x38); vtables 0x656748 / 0x65673c / 0x6566b8,
//   vtordisp - 0x220; the text and both buttons' elements added to the
//   group; UpdateText 0x422c20.
// CListView::CListView (0x00423540): (const RECT*, flags, line height, most
//   derived) ret 0x10: virtual base on +0x59c (vbtables 0x656900 /
//   0x6568f8); CGroupControl(*rect, 0); the listeners +0xb4..+0xc4 = 0; the
//   column vector +0xc8 (WCBareVectorBase(10) 0x429080, length 0, step 5,
//   vtable 0x6568e8; unwind 0x427fe0), the line vector +0xe4 (0x429410(10),
//   vtable 0x6568d4; unwind 0x428070), the cells +0x100 (WCSkipNonTempBase
//   (3, 8, 0) 0x60b9f0, vtable 0x6568b8; unwind 0x428120); header height 0,
//   line height +0x184, top line 0, selection -1; the scroll bar +0x198
//   (CVScrollBar(&{right - 12, top, right, bottom}, 0, 1) 0x41df70; unwind
//   0x41eff0); the scroll and cell callbacks (+0x4b0: vtable 0x6568b0, this,
//   OnScrollBarMoved 0x4271e0; +0x4c8: vtable 0x6568a8, this, OnCellClicked
//   0x427240; the member pointers' other dwords 0); scroll bar shown +0x4f0
//   = 0, no-highlight +0x4f1 = flags bit 0, headers +0x4f2 = flags bit 2; the
//   header group +0x4f4 (CScreenGroup(&*rect, 1) 0x416c70; unwind 0x423850);
//   vtables 0x6568a0 / 0x656894 / 0x656810, vtordisp - 0x598. A line height
//   of -1 becomes CScreenElement::GetLineHeight 0x4168d0(1) of the element; with
//   headers, the header height = GetLineHeight(5) and the scroll bar's
//   element SetRect 0x4156e0 to {right - 12, top + header, right, bottom}.
//   The header group's element (behind its vbptr) added to the group, the
//   scroll bar's element slot 6 with 1, the scroll bar's functor (+0x24c) =
//   the scroll callback, LayoutLines 0x4252c0.
// CVScrollBar::CVScrollBar (0x0041df70): (const RECT*, unused, most
//   derived) ret 0xc: virtual base on +0x2f4 (vbtables 0x656494 /
//   0x65648c); CGroupControl(*rect, 0); +0xb4 = 0; four CImageButtons
//   (frames 0, 1, -1, most derived): up +0xb8 {left, top, right, top + 12}
//   image 0x20006, down +0x138 {left, bottom - 12, right, bottom} 0x20005,
//   +0x1b8 and +0x238 {left, bottom, right, bottom} 0x20007 / 0x20008
//   (probably the thumb's parts; each unwinds through its virtual-base
//   destructor 0x41e270); the buttons' callback (+0x2b8: vtable 0x656488,
//   this, 0x41e410); the track rect +0x2d0 = {left, top + 12, right, bottom
//   - 12}, page +0x2e8 = 1, +0x2ec = 0x1111, range and position (+0x2e0,
//   +0x2e4) = 0; vtables 0x656480 / 0x656474 / 0x6563f0, vtordisp - 0x2f0;
//   the element's background (+4) = -1; the up and down buttons' listeners
//   (+0xf0, +0x170) = the callback, their elements added to the group.

#include "game/ui/list_view_methods.h"
#include "game/ui/scroll_bar_methods.h"
#include "game/ui/up_down_methods.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/list_view_access.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*
using msvc6::String;

constexpr std::int32_t kSideButtonWidth = 12;             // the up-down buttons' and the scroll bar's width
constexpr std::int32_t kProgressInset = 2;

// 32-bit wrapping arithmetic on coordinates (as the original's registers).
std::int32_t Plus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
std::int32_t Minus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

// The middle between top and bottom, rounded toward 0 (cdq; sub; sar).
std::int32_t Middle(const PixelRect& rect) { return Plus(rect.top, rect.bottom) / 2; }

// CProgressBar's.
constexpr std::int32_t kProgressBarColour = 0xf8;
constexpr std::uint32_t kProgressFont = 0x24;
constexpr std::uint32_t kBarColour = 0xe67800;   // raw-ok: a colour (0x00bbggrr), not an offset
constexpr std::uint32_t kBackColour = 0xc82828;  // raw-ok: a colour

// CUpDown's.
constexpr std::uint32_t kUpDownFont = 0x26;
constexpr std::uint32_t kUpImage = 0x2000a;
constexpr std::uint32_t kDownImage = 0x2000b;
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// CListView's.
constexpr std::uint32_t kCellProbabilityMask = 3;  // the cell dictionary: a node has one more level
constexpr std::uint32_t kCellLevels = 8;           // in 1 of 4 cases, 8 at most
constexpr std::uint32_t kNoLineHeight = 0xffffffffu;
constexpr std::uint32_t kTextLineHeight = 1;    // GetLineHeight's font for the lines
constexpr std::uint32_t kHeaderLineHeight = 5;  // and for the headers
constexpr std::uint32_t kNoHighlightFlag = 1;   // flags bit 0
constexpr std::uint32_t kHeadersFlag = 4;       // flags bit 2

// CVScrollBar's.
constexpr std::uint32_t kScrollUpImage = 0x20006;
constexpr std::uint32_t kScrollDownImage = 0x20005;
constexpr std::uint32_t kScrollImage3 = 0x20007;  // probably the thumb's parts
constexpr std::uint32_t kScrollImage4 = 0x20008;
constexpr std::int32_t kScrollPage = 0x2e8;
constexpr std::uint32_t kScrollUnk2ecValue = 0x1111;  // as CScreenElement's background fill
constexpr std::uint32_t kNoBackground = 0xffffffffu;

}  // namespace

ui::CDialog::CDialog(PixelRect place, gfx::GfxDword image)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCDialog))),
      CGroupControl(place),
      background{image},
      default_button(nullptr),
      cancel_button(nullptr) {
    S3RE_PART_FUNCTION(CDialog_ConstructPart, 32);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCDialog_element);
}

S3RE_CONSTRUCT_PART(ui::CDialog, CDialog_ConstructPart, PixelRect place, gfx::GfxDword image, std::uint32_t mostDerived);

// Purpose: Builds a control (the base of the menu dialogs) with an optional
// background image and no default or cancel button.
s3re::game::ui::CDialog* __fastcall CDialog_Construct(ui::CDialog* control, void*, PixelRect rect, gfx::GfxDword background,
                                            std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CDialog_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, background, mostDerived);
    });
}

// A member that throws is not there yet: the compiler destroys the members
// built before it, then the bases, as the original's unwinding does.
ui::CProgressBar::CProgressBar(const PixelRect* place)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCProgressBar_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCProgressBar))),
      CGroupControl(*place),
      text(Place{{Plus(place->left, kProgressInset), Plus(place->top, kProgressInset),
                  Minus(place->right, kProgressInset), Minus(place->bottom, kProgressInset)}},
           &kNoCaption, kProgressFont),
      bar_colour(kBarColour),
      back_colour(kBackColour),
      value(0),
      maximum(0) {
    S3RE_PART_FUNCTION(CProgressBar_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCProgressBar_group);
    S3RE_ORIGINAL_VTABLE(this, kCProgressBar);
    S3RE_ORIGINAL_VTABLE(Element(), kCProgressBar_element);
    CScreenGroup::SetFlag1F(1);
    text.SetFlag1F(1);
    CScreenGroup::AddChild(&text);
}

S3RE_CONSTRUCT_PART(ui::CProgressBar, CProgressBar_ConstructPart, const PixelRect* place, std::uint32_t mostDerived);

// Purpose: Builds a progress bar (a bar with its number as text).
s3re::game::ui::CProgressBar* __fastcall CProgressBar_Construct(ui::CProgressBar* control, void*, const PixelRect* rect,
                                                 std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CProgressBar_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, mostDerived);
    });
}

CUpDown::CUpDown(const PixelRect* place, std::uint32_t minimum, std::uint32_t maximum)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCUpDown_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCUpDown))),
      CGroupControl(*place),
      listener(nullptr),
      text(Place{{place->left, place->top, Minus(place->right, kSideButtonWidth), place->bottom}}, &kNoCaption,
           kUpDownFont),
      up(Place{{Minus(place->right, kSideButtonWidth), place->top, place->right, Middle(*place)}}, 0, kUpImage, 0, 1,
         kNoFrame),
      down(Place{{Minus(place->right, kSideButtonWidth), Middle(*place), place->right, place->bottom}}, 0, kDownImage,
           0, 1, kNoFrame),
      min(static_cast<std::int32_t>(minimum)),
      max(static_cast<std::int32_t>(maximum)),
      value(static_cast<std::int32_t>(minimum)),
      button_callback(this, S3RE_CALL(0x00422e50, CUpDown_OnButtonClicked)) {
    S3RE_PART_FUNCTION(CUpDown_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCUpDown_group);
    S3RE_ORIGINAL_VTABLE(this, kCUpDown);
    S3RE_ORIGINAL_VTABLE(Element(), kCUpDown_element);
    up.click_functor = &button_callback;
    down.click_functor = &button_callback;
    CScreenGroup::AddChild(&text);
    CScreenGroup::AddChild(up.Element());
    CScreenGroup::AddChild(down.Element());
    UpdateText();
}

S3RE_CONSTRUCT_PART(CUpDown, CUpDown_ConstructPart, const PixelRect* place, std::uint32_t minimum, std::uint32_t maximum,
                    std::uint32_t mostDerived);

// Purpose: Builds a number spinner (a text and up / down buttons) with its
// range; the value starts at the minimum.
s3re::game::CUpDown* __fastcall CUpDown_Construct(CUpDown* control, void*, const PixelRect* rect, std::uint32_t minimum,
                                            std::uint32_t maximum, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CUpDown_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, minimum, maximum, mostDerived);
    });
}

ui::CListView::CListView(const PixelRect* place, std::uint32_t flags, std::uint32_t lineHeight)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCListView_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCListView))),
      CGroupControl(*place),
      selection_listener(nullptr),
      activate_listener(nullptr),
      scroll_listener(nullptr),
      cell_listener(nullptr),
      background_colour(0),
      cells(kCellProbabilityMask, kCellLevels),
      header_height(0),
      default_line_height(lineHeight),
      top_line(0),
      selection(kNoLine),
      scroll_bar(Place{{Minus(place->right, kSideButtonWidth), place->top, place->right, place->bottom}}, 0),
      scroll_callback(this, S3RE_CALL(0x004271e0, CListView_OnScrollBarMoved)),
      cell_callback(this, S3RE_CALL(0x00427240, CListView_OnCellClicked)),
      scroll_bar_shown(0),
      no_highlight(static_cast<std::uint8_t>(flags & kNoHighlightFlag)),
      headers_shown(static_cast<std::uint8_t>((flags & kHeadersFlag) != 0)),
      header_group(Place{*place}) {
    S3RE_PART_FUNCTION(CListView_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCListView_group);
    S3RE_ORIGINAL_VTABLE(this, kCListView);
    S3RE_ORIGINAL_VTABLE(Element(), kCListView_element);
    if (default_line_height == kNoLineHeight) {
        default_line_height = GetLineHeight(kTextLineHeight);
    }
    if (headers_shown != 0) {
        const std::uint32_t header = GetLineHeight(kHeaderLineHeight);
        header_height = header;
        const PixelRect placed{Minus(place->right, kSideButtonWidth), Plus(place->top, static_cast<std::int32_t>(header)),
                               place->right, place->bottom};
        scroll_bar.Element()->SetRect(&placed);
    }
    CScreenGroup::AddChild(header_group.Element());
    scroll_bar.Element()->SetFlag1F(1);
    scroll_bar.scroll_functor = &scroll_callback;
    LayoutLines();
}

S3RE_CONSTRUCT_PART(ui::CListView, CListView_ConstructPart, const PixelRect* place, std::uint32_t flags,
                    std::uint32_t lineHeight, std::uint32_t mostDerived);

// Purpose: Builds a list view (a table of typed cells with a header row and
// a scroll bar); no columns or lines yet.
s3re::game::ui::CListView* __fastcall CListView_Construct(ui::CListView* control, void*, const PixelRect* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CListView_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, flags, lineHeight, mostDerived);
    });
}

CVScrollBar::CVScrollBar(const PixelRect* place, std::uint32_t /*unused*/)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCVScrollBar_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCVScrollBar))),
      CGroupControl(*place),
      scroll_functor(nullptr),
      buttons{
          {ui::CImageButton(Place{{place->left, place->top, place->right, Plus(place->top, kSideButtonWidth)}}, 0,
                            kScrollUpImage, 0, 1, kNoFrame)},
          {ui::CImageButton(Place{{place->left, Minus(place->bottom, kSideButtonWidth), place->right, place->bottom}},
                            0, kScrollDownImage, 0, 1, kNoFrame)},
          {ui::CImageButton(Place{{place->left, place->bottom, place->right, place->bottom}}, 0, kScrollImage3, 0, 1,
                            kNoFrame)},
          {ui::CImageButton(Place{{place->left, place->bottom, place->right, place->bottom}}, 0, kScrollImage4, 0, 1,
                            kNoFrame)}},
      button_callback(this, S3RE_CALL(0x0041e410, CVScrollBar_OnButtonClicked)),
      track{place->left, Plus(place->top, kSideButtonWidth), place->right, Minus(place->bottom, kSideButtonWidth)},
      range(0),
      position(0),
      page(1),
      unk2ec(kScrollUnk2ecValue) {
    S3RE_PART_FUNCTION(CVScrollBar_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCVScrollBar_group);
    S3RE_ORIGINAL_VTABLE(this, kCVScrollBar);
    S3RE_ORIGINAL_VTABLE(Element(), kCVScrollBar_element);
    background = kNoBackground;
    buttons[0].button.click_functor = &button_callback;
    buttons[1].button.click_functor = &button_callback;
    CScreenGroup::AddChild(buttons[0].button.Element());
    CScreenGroup::AddChild(buttons[1].button.Element());
}

S3RE_CONSTRUCT_PART(CVScrollBar, CVScrollBar_ConstructPart, const PixelRect* place, std::uint32_t unused,
                    std::uint32_t mostDerived);

// Purpose: Builds a vertical scroll bar (up and down buttons, a thumb, the
// track between them); no range yet.
s3re::game::CVScrollBar* __fastcall CVScrollBar_Construct(CVScrollBar* control, void*, const PixelRect* rect, std::uint32_t unused,
                                                std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CVScrollBar_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, unused, mostDerived);
    });
}

using DialogConstructFn = decltype(&CDialog_Construct);
S3RE_HOOK(0x00427850, CDialog_Construct, DialogConstructFn, Original_CDialog_Construct, CDialog_Construct);
using ProgressConstructFn = decltype(&CProgressBar_Construct);
S3RE_HOOK(0x00422ef0, CProgressBar_Construct, ProgressConstructFn, Original_CProgressBar_Construct,
          CProgressBar_Construct);
using UpDownConstructFn = decltype(&CUpDown_Construct);
S3RE_HOOK(0x00422830, CUpDown_Construct, UpDownConstructFn, Original_CUpDown_Construct, CUpDown_Construct);
using ScrollBarConstructFn = decltype(&CVScrollBar_Construct);
S3RE_HOOK(0x0041df70, CVScrollBar_Construct, ScrollBarConstructFn, Original_CVScrollBar_Construct,
          CVScrollBar_Construct);
using ListViewConstructFn = decltype(&CListView_Construct);
S3RE_HOOK(0x00423540, CListView_Construct, ListViewConstructFn, Original_CListView_Construct, CListView_Construct);

}  // namespace s3re::game
