// Constructors of CDialog, CProgressBar, CUpDown and CListView (Dirk\
// dialog.cpp, wip/listview-r10). All thiscall, EAX = this. The classes
// derive from CGroupControl (CControl at +0, CScreenGroup at +0x38) and
// virtually from CScreenElement; only the most derived constructor builds
// the virtual base and stores the vbtables (+4 and the group part's +0x3c).
// At the end each stores its vtables (+0, +0x38, the element's) and the
// vtordisp before the virtual base (vbtable[1] - (class size - 4)).
// Layouts in re/ui_classes.md.
//
// Unwinding: the original's frames record what is built so far (a state
// number and a "virtual base built" flag); when a callee throws, the
// compiler's unwind actions destroy those parts in reverse. Ours keep the
// same state in a volatile local and undo the same parts in a __finally
// (no C++ exception handling of our own). The states of the string
// temporaries that make the empty captions are left out: only "string too
// long" could throw there, which these empty strings never reach; a
// throwing constructor while the caption is alive destroys it, as in the
// original.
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
//   of -1 becomes Dialog::GetLineHeight 0x4168d0(1) of the element; with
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

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_captions.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct SkipNonTempBase;
// watcom/skiplist_base.cpp
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void*, std::uint32_t probability,
                                                        std::uint32_t levels, std::uint32_t allocatorArg);
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/controls.cpp
std::uintptr_t __fastcall CGroupControl_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t mostDerived);
std::uintptr_t __fastcall CImageButton_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
std::uintptr_t __fastcall CScreenGroup_Construct(std::uintptr_t self, void*, const RECT* rect,
                                                 std::uint32_t mostDerived);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CVScrollBar_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t,
                                                std::uint32_t mostDerived);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_LayoutLines(std::uintptr_t self, void*);
// ui/ui_static_text.cpp
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*
using msvc6::String;

constexpr std::uintptr_t kElementConstruct = 0x00415610;       // CScreenElement::CScreenElement() (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);         // CScreenElement::~CScreenElement (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);         // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kGroupControlConstruct = 0x0041a5a0;  // CGroupControl::CGroupControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupControlDestroy = S3RE_CODE(0x0041e210, CGroupControl_Destroy);    // CGroupControl::~CGroupControl (ours)
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;    // CStaticText::CStaticText (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);      // CStaticText::~CStaticText (ours)
constexpr std::uintptr_t kImageButtonConstruct = 0x0041abe0;   // CImageButton::CImageButton (ours)
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);     // CImageButton::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupSetFlag1F = S3RE_CODE(0x00417be0, CScreenGroup_SetFlag1F);         // CScreenGroup::SetFlag1F (ours)
S3RE_CODE_CONSTANT std::uintptr_t kUpDownUpdateText = S3RE_CODE(0x00422c20, CUpDown_UpdateText);       // CUpDown::UpdateText (ours)
S3RE_CODE_CONSTANT std::uintptr_t kUpDownOnButton = S3RE_CODE(0x00422e50, CUpDown_OnButtonClicked);         // CUpDown::OnButtonClicked (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineHeight = S3RE_CODE(0x004168d0, Dialog_GetLineHeight);             // Dialog::GetLineHeight
S3RE_CODE_CONSTANT std::uintptr_t kColumnVectorConstruct = S3RE_CODE(0x00429080, BareVectorConstructor_429080);  // WCBareVectorBase<CColumn>(capacity) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineVectorConstruct = S3RE_CODE(0x00429410, BareVectorConstructor_429410);    // WCBareVectorBase<CLine>(capacity) (ours)
constexpr std::uintptr_t kSkipListConstruct = 0x0060b9f0;      // WCSkipNonTempBase::WCSkipNonTempBase (ours)
S3RE_CODE_CONSTANT std::uintptr_t kColumnVectorDestroy = S3RE_CODE(0x00427fe0, ElementVectorDestructor_427fe0);    // ~WCValOrderedVector<CColumn> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineVectorDestroy = S3RE_CODE(0x00428070, ElementVectorDestructor_428070);      // ~WCValOrderedVector<CLine> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kCellsDestroy = S3RE_CODE(0x00428120, SkipListDestructor_428120);           // ~WCValSkipListDict<int, CScreenElement*> (ours)
constexpr std::uintptr_t kScrollBarConstruct = 0x0041df70;     // CVScrollBar::CVScrollBar
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarDestroy = S3RE_CODE(0x0041eff0, CompleteDestructor_41eff0);       // CVScrollBar::vbase_destructor (ours)
constexpr std::uintptr_t kScreenGroupConstruct = 0x00416c70;   // CScreenGroup::CScreenGroup (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScreenGroupDestroy = S3RE_CODE(0x00423850, CompleteDestructor_423850);     // CScreenGroup::vbase_destructor (ours)
constexpr std::uintptr_t kLayoutLines = 0x004252c0;            // CListView::LayoutLines (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListViewOnScroll = S3RE_CODE(0x004271e0, CListView_OnScrollBarMoved);       // CListView::OnScrollBarMoved
S3RE_CODE_CONSTANT std::uintptr_t kListViewOnCell = S3RE_CODE(0x00427240, CListView_OnCellClicked);         // CListView::OnCellClicked (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarOnButton = S3RE_CODE(0x0041e410, CVScrollBar_OnButtonClicked);      // the scroll bar's button callback (a missed start)

constexpr std::int32_t kGroupPart = 0x38;         // the CScreenGroup base
constexpr std::int32_t kGroupPartVbPtr = 0x3c;
constexpr std::int32_t kGroupControlBytes = 0xb8;  // ~CGroupControl's `this`: the CGroupControl part's end
constexpr std::uint32_t kSetFlag1FSlot = 0x18;
constexpr LONG kSideButtonWidth = 12;             // the up-down buttons' and the scroll bar's width
constexpr LONG kProgressInset = 2;

using GroupControlConstructFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect,
                                                           std::uint32_t mostDerived);

std::uint32_t U(const void* p) { return Address(p); }

// 32-bit wrapping arithmetic on coordinates (as the original's registers).
LONG Plus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
LONG Minus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

void BuildVirtualBase(std::uintptr_t self, std::uint32_t vbtable, std::uint32_t groupVbtable, std::int32_t element) {
    Field<std::uint32_t>(self, off::kElementVbPtr) = vbtable;
    Field<std::uint32_t>(self, kGroupPartVbPtr) = groupVbtable;
    S3RE_CALL(kElementConstruct, CScreenElement_Construct)(reinterpret_cast<void*>(self + element), nullptr);
}

void StoreVtables(std::uintptr_t self, std::uint32_t own, std::uint32_t group, std::uint32_t element,
                  std::int32_t classBytes) {
    Field<std::uint32_t>(self, 0) = own;
    Field<std::uint32_t>(self, kGroupPart) = group;
    Field<std::uint32_t>(ElementOf(self), 0) = element;
    const std::int32_t displacement = (*reinterpret_cast<const std::int32_t* const*>(self + off::kElementVbPtr))[1];
    Field<std::int32_t>(self, displacement) = displacement - (classBytes - 4);
}

void Destroy(std::uintptr_t destructor, std::uintptr_t object) { CallAt<Thiscall0>(destructor)(object, nullptr); }

// The vbase and CGroupControl unwind steps every control shares (states 0, 1).
void UnwindBase(std::uintptr_t self, int state, bool builtBase, std::int32_t element) {
    if (state >= 1) {
        Destroy(kGroupControlDestroy, self + kGroupControlBytes);
    }
    if (state >= 0 && builtBase) {
        Destroy(kElementDestroy, self + element);
    }
}

void AddChild(std::uintptr_t self, std::uintptr_t child) {
    CallAt(kGroupAddChild)(self + kGroupPart, nullptr, static_cast<std::uint32_t>(child));
}

void SetFlag1F(std::uintptr_t element) { Slot<Thiscall1>(element, kSetFlag1FSlot)(element, nullptr, 1); }

// A callback object {vtable, owner, member function pointer (3 dwords)}.
void SetCallback(std::uintptr_t at, std::uint32_t vtable, std::uintptr_t owner, std::uintptr_t method) {
    Field<std::uint32_t>(at, 4) = static_cast<std::uint32_t>(owner);
    Field<std::uint32_t>(at, 0) = vtable;
    Field<std::uint32_t>(at, 8) = static_cast<std::uint32_t>(method);
    Field<std::uint32_t>(at, 0xc) = 0;
    Field<std::uint32_t>(at, 0x10) = 0;
}

// CDialog's sizes and fields.
constexpr std::int32_t kDialogElement = 0xc4;
constexpr std::int32_t kDialogBackground = 0xb4;
constexpr std::int32_t kDialogDefaultButton = 0xb8;
constexpr std::int32_t kDialogCancelButton = 0xbc;

// CProgressBar's.
constexpr std::int32_t kProgressElement = 0x10c;
constexpr std::int32_t kProgressText = 0xb4;
constexpr std::int32_t kProgressBarColour = 0xf8;
constexpr std::int32_t kProgressBackColour = 0xfc;
constexpr std::int32_t kProgressValue = 0x100;
constexpr std::int32_t kProgressMaximum = 0x104;
constexpr std::uint32_t kProgressFont = 0x24;
constexpr std::uint32_t kBarColour = 0xe67800;   // raw-ok: a colour (0x00bbggrr), not an offset
constexpr std::uint32_t kBackColour = 0xc82828;  // raw-ok: a colour

// CUpDown's.
constexpr std::int32_t kUpDownElement = 0x224;
constexpr std::int32_t kUpDownListener = 0xb4;
constexpr std::int32_t kUpDownText = 0xb8;
constexpr std::int32_t kUpDownUp = 0xfc;
constexpr std::int32_t kUpDownDown = 0x17c;
constexpr std::int32_t kUpDownMin = 0x1fc;
constexpr std::int32_t kUpDownMax = 0x200;
constexpr std::int32_t kUpDownValue = 0x204;
constexpr std::int32_t kUpDownCallback = 0x208;
constexpr std::int32_t kButtonListener = 0x38;
constexpr std::uint32_t kUpDownFont = 0x26;
constexpr std::uint32_t kUpImage = 0x2000a;
constexpr std::uint32_t kDownImage = 0x2000b;
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// CListView's.
constexpr std::int32_t kListViewElement = 0x59c;
constexpr std::int32_t kScrollBar = 0x198;
constexpr std::int32_t kScrollBarVbPtr = 0x19c;
constexpr std::int32_t kScrollBarFunctor = 0x198 + 0xb4;
constexpr std::int32_t kScrollCallback = 0x4b0;
constexpr std::int32_t kCellCallback = 0x4c8;
constexpr std::int32_t kScrollBarShown = 0x4f0;
constexpr std::int32_t kHeaderGroup = 0x4f4;
constexpr std::int32_t kHeaderGroupVbPtr = 0x4f8;
constexpr std::int32_t kListenerEnd = 0xc8;  // the listeners +0xb4..+0xc4
constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowStep = 5;
constexpr std::int32_t kVectorStep = 0x18;
constexpr std::uint32_t kSkipListLevels = 3;  // WCSkipNonTempBase(3, 8, 0): probably levels, a size, a flag
constexpr std::uint32_t kSkipListSize = 8;
constexpr std::uint32_t kNoLineHeight = 0xffffffffu;
constexpr std::uint32_t kTextLineHeight = 1;    // GetLineHeight's font for the lines
constexpr std::uint32_t kHeaderLineHeight = 5;  // and for the headers
constexpr std::uint32_t kNoHighlightFlag = 1;   // flags bit 0
constexpr std::uint32_t kHeadersFlag = 4;       // flags bit 2

// CVScrollBar's.
constexpr std::int32_t kScrollElement = 0x2f4;
constexpr std::int32_t kScrollListener = 0xb4;
constexpr std::int32_t kScrollButtons[4] = {0xb8, 0x138, 0x1b8, 0x238};
constexpr std::uint32_t kScrollImages[4] = {0x20006, 0x20005, 0x20007, 0x20008};
constexpr std::int32_t kScrollCallbackAt = 0x2b8;
constexpr std::int32_t kScrollTrack = 0x2d0;
constexpr std::int32_t kScrollRange = 0x2e0;
constexpr std::int32_t kScrollPosition = 0x2e4;
constexpr std::int32_t kScrollPage = 0x2e8;
constexpr std::int32_t kScrollUnk2ec = 0x2ec;
constexpr std::uint32_t kScrollUnk2ecValue = 0x1111;  // as CScreenElement's background fill
constexpr std::uint32_t kNoBackground = 0xffffffffu;

// The unwind states (as the original numbers them).
enum ProgressState { kProgressBase = 1, kProgressCaptionAlive = 5, kProgressTextBuilt = 7 };
enum UpDownState { kUpDownBase = 1, kUpDownCaptionAlive = 5, kUpDownTextBuilt = 7, kUpDownUpBuilt = 9,
                   kUpDownDownBuilt = 10 };
enum ListViewState { kListBase = 1, kListColumns = 2, kListLines = 3, kListCells = 4, kListScrollBar = 5,
                     kListHeaderGroup = 6 };

}  // namespace

// Purpose: Builds a dialog (the base of the menu dialogs) with an optional
// background image and no default or cancel button.
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCDialog, vbtables::kCDialog_group, kDialogElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, rect, 0);
    } __finally {
        if (AbnormalTermination()) {
            UnwindBase(self, state, builtBase, kDialogElement);
        }
    }
    Field<std::uint32_t>(self, kDialogBackground) = background;
    Field<std::uint32_t>(self, kDialogDefaultButton) = 0;
    Field<std::uint32_t>(self, kDialogCancelButton) = 0;
    StoreVtables(self, vtables::kCDialog, vtables::kCDialog_group, vtables::kCDialog_element, kDialogElement);
    return self;
}

// Purpose: Builds a progress bar (a bar with its number as text).
std::uintptr_t __fastcall CProgressBar_Construct(std::uintptr_t self, void*, const RECT* rect,
                                                 std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    String caption{};
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCProgressBar, vbtables::kCProgressBar_group, kProgressElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        state = kProgressBase;
        ui::MakeCaption(&caption, mostDerived);
        const RECT inner{Plus(rect->left, kProgressInset), Plus(rect->top, kProgressInset),
                         Minus(rect->right, kProgressInset), Minus(rect->bottom, kProgressInset)};
        state = kProgressCaptionAlive;
        S3RE_CALL(kStaticTextConstruct, CStaticText_Construct)(
            reinterpret_cast<void*>(self + kProgressText), nullptr, reinterpret_cast<const RECT*>(U(&inner)),
            reinterpret_cast<const msvc6::String*>(U(&caption)), kProgressFont);
        ui::DestroyCaption(&caption);
        state = kProgressTextBuilt;
    } __finally {
        if (AbnormalTermination()) {
            if (state == kProgressTextBuilt) {
                Destroy(kStaticTextDestroy, self + kProgressText);
            } else if (state == kProgressCaptionAlive) {
                ui::DestroyCaption(&caption);
            }
            UnwindBase(self, state, builtBase, kProgressElement);
        }
    }
    Field<std::uint32_t>(self, kProgressBarColour) = kBarColour;
    Field<std::uint32_t>(self, kProgressBackColour) = kBackColour;
    Field<std::uint32_t>(self, kProgressValue) = 0;
    Field<std::uint32_t>(self, kProgressMaximum) = 0;
    StoreVtables(self, vtables::kCProgressBar, vtables::kCProgressBar_group, vtables::kCProgressBar_element,
                 kProgressElement);
    __try {
        CallAt(kGroupSetFlag1F)(self + kGroupControlBytes, nullptr, 1);
        SetFlag1F(self + kProgressText);
        AddChild(self, self + kProgressText);
    } __finally {
        if (AbnormalTermination()) {
            Destroy(kStaticTextDestroy, self + kProgressText);
            UnwindBase(self, kProgressBase, builtBase, kProgressElement);
        }
    }
    return self;
}

// Purpose: Builds a number spinner (a text and up / down buttons) with its
// range; the value starts at the minimum.
std::uintptr_t __fastcall CUpDown_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t minimum,
                                            std::uint32_t maximum, std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    String caption{};
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCUpDown, vbtables::kCUpDown_group, kUpDownElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        state = kUpDownBase;
        Field<std::uint32_t>(self, kUpDownListener) = 0;
        ui::MakeCaption(&caption, mostDerived);
        const RECT text{rect->left, rect->top, Minus(rect->right, kSideButtonWidth), rect->bottom};
        state = kUpDownCaptionAlive;
        S3RE_CALL(kStaticTextConstruct, CStaticText_Construct)(
            reinterpret_cast<void*>(self + kUpDownText), nullptr, reinterpret_cast<const RECT*>(U(&text)),
            reinterpret_cast<const msvc6::String*>(U(&caption)), kUpDownFont);
        ui::DestroyCaption(&caption);
        state = kUpDownTextBuilt;
        using ButtonConstructFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                             std::uint32_t toggle, std::uint32_t file,
                                                             std::uint32_t normal, std::uint32_t pressed,
                                                             std::uint32_t hover, std::uint32_t mostDerived);
        const LONG middle = Plus(rect->top, rect->bottom) / 2;  // cdq; sub; sar: rounded toward 0
        const RECT up{Minus(rect->right, kSideButtonWidth), rect->top, rect->right, middle};
        S3RE_CALL(kImageButtonConstruct, CImageButton_Construct)(self + kUpDownUp, nullptr, &up, 0, kUpImage, 0, 1,
                                                                 kNoFrame, 1);
        state = kUpDownUpBuilt;
        const LONG downTop = Plus(rect->bottom, rect->top) / 2;
        const RECT down{Minus(rect->right, kSideButtonWidth), downTop, rect->right, rect->bottom};
        S3RE_CALL(kImageButtonConstruct, CImageButton_Construct)(self + kUpDownDown, nullptr, &down, 0, kDownImage, 0,
                                                                 1, kNoFrame, 1);
        Field<std::uint32_t>(self, kUpDownMin) = minimum;
        Field<std::uint32_t>(self, kUpDownValue) = minimum;
        Field<std::uint32_t>(self, kUpDownMax) = maximum;
        SetCallback(self + kUpDownCallback, vtables::kCUpDownButtonFunctor, self, kUpDownOnButton);
        state = kUpDownDownBuilt;
        StoreVtables(self, vtables::kCUpDown, vtables::kCUpDown_group, vtables::kCUpDown_element, kUpDownElement);
        Field<std::uint32_t>(self, kUpDownUp + kButtonListener) = static_cast<std::uint32_t>(self + kUpDownCallback);
        Field<std::uint32_t>(self, kUpDownDown + kButtonListener) =
            static_cast<std::uint32_t>(self + kUpDownCallback);
        AddChild(self, self + kUpDownText);
        AddChild(self, VirtualBase(self + kUpDownUp, off::kElementVbPtr));
        AddChild(self, VirtualBase(self + kUpDownDown, off::kElementVbPtr));
        CallAt<Thiscall0>(kUpDownUpdateText)(self, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            if (state >= kUpDownDownBuilt) {
                Destroy(kImageButtonDestroy, self + kUpDownDown);
            }
            if (state >= kUpDownUpBuilt) {
                Destroy(kImageButtonDestroy, self + kUpDownUp);
            }
            if (state >= kUpDownTextBuilt) {
                Destroy(kStaticTextDestroy, self + kUpDownText);
            } else if (state == kUpDownCaptionAlive) {
                ui::DestroyCaption(&caption);
            }
            UnwindBase(self, state > kUpDownBase ? kUpDownBase : state, builtBase, kUpDownElement);
        }
    }
    return self;
}

// Purpose: Builds a list view (a table of typed cells with a header row and
// a scroll bar); no columns or lines yet.
std::uintptr_t __fastcall CListView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCListView, vbtables::kCListView_group, kListViewElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        state = kListBase;
        for (std::int32_t at = off::kSelectListener; at < kListenerEnd; at += 4) {
            Field<std::uint32_t>(self, at) = 0;
        }
        const std::uintptr_t columns = self + off::kColumns;
        CallAt(kColumnVectorConstruct)(columns, nullptr, kInitialCapacity);
        Field<std::uint32_t>(columns, off::kVectorLength) = 0;
        Field<std::uint32_t>(columns, kVectorStep) = kGrowStep;
        Field<std::uint32_t>(columns, 0) = vtables::kListViewColumns;
        state = kListColumns;
        const std::uintptr_t lines = self + off::kLines;
        CallAt(kLineVectorConstruct)(lines, nullptr, kInitialCapacity);
        Field<std::uint32_t>(lines, off::kVectorLength) = 0;
        Field<std::uint32_t>(lines, kVectorStep) = kGrowStep;
        Field<std::uint32_t>(lines, 0) = vtables::kListViewLines;
        state = kListLines;
        S3RE_CALL(kSkipListConstruct, watcom::WCSkipNonTempBase_Construct)(
            reinterpret_cast<watcom::SkipNonTempBase*>(self + off::kCells), nullptr, kSkipListLevels, kSkipListSize, 0);
        Field<std::uint32_t>(self, off::kCells) = vtables::kListViewCells;
        Field<std::uint32_t>(self, off::kHeaderHeight) = 0;
        Field<std::uint32_t>(self, off::kDefaultLineHeight) = lineHeight;
        Field<std::uint32_t>(self, off::kTopLine) = 0;
        Field<std::uint32_t>(self, off::kSelection) = kNoLine;
        const RECT bar{Minus(rect->right, kSideButtonWidth), rect->top, rect->right, rect->bottom};
        state = kListCells;
        S3RE_CALL(kScrollBarConstruct, CVScrollBar_Construct)(self + kScrollBar, nullptr,
                                                              reinterpret_cast<const RECT*>(U(&bar)), 0, 1);
        state = kListScrollBar;
        SetCallback(self + kScrollCallback, vtables::kListViewScrollFunctor, self, kListViewOnScroll);
        SetCallback(self + kCellCallback, vtables::kListViewCellFunctor, self, kListViewOnCell);
        Field<std::uint8_t>(self, kScrollBarShown) = 0;
        Field<std::uint8_t>(self, off::kNoHighlight) = static_cast<std::uint8_t>(flags & kNoHighlightFlag);
        Field<std::uint8_t>(self, off::kHeadersShown) = static_cast<std::uint8_t>((flags & kHeadersFlag) != 0);
        const RECT group = *rect;
        S3RE_CALL(kScreenGroupConstruct, CScreenGroup_Construct)(self + kHeaderGroup, nullptr,
                                                                 reinterpret_cast<const RECT*>(U(&group)), 1);
        state = kListHeaderGroup;
        StoreVtables(self, vtables::kCListView, vtables::kCListView_group, vtables::kCListView_element,
                     kListViewElement);
        if (Field<std::uint32_t>(self, off::kDefaultLineHeight) == kNoLineHeight) {
            Field<std::uint32_t>(self, off::kDefaultLineHeight) =
                CallAt(kLineHeight)(ElementOf(self), nullptr, kTextLineHeight);
        }
        if (Field<std::uint8_t>(self, off::kHeadersShown) != 0) {
            const std::uint32_t header = CallAt(kLineHeight)(ElementOf(self), nullptr, kHeaderLineHeight);
            Field<std::uint32_t>(self, off::kHeaderHeight) = header;
            const RECT placed{Minus(rect->right, kSideButtonWidth), Plus(rect->top, static_cast<LONG>(header)),
                              rect->right, rect->bottom};
            CallAt(kElementSetRect)(VirtualBase(self, kScrollBarVbPtr), nullptr, U(&placed));
        }
        AddChild(self, VirtualBase(self, kHeaderGroupVbPtr));
        SetFlag1F(VirtualBase(self, kScrollBarVbPtr));
        Field<std::uint32_t>(self, kScrollBarFunctor) = static_cast<std::uint32_t>(self + kScrollCallback);
        S3RE_CALL(kLayoutLines, CListView_LayoutLines)(self, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            const int reached = state;
            if (reached >= kListHeaderGroup) {
                Destroy(kScreenGroupDestroy, self + kHeaderGroup);
            }
            if (reached >= kListScrollBar) {
                Destroy(kScrollBarDestroy, self + kScrollBar);
            }
            if (reached >= kListCells) {
                Destroy(kCellsDestroy, self + off::kCells);
            }
            if (reached >= kListLines) {
                Destroy(kLineVectorDestroy, self + off::kLines);
            }
            if (reached >= kListColumns) {
                Destroy(kColumnVectorDestroy, self + off::kColumns);
            }
            UnwindBase(self, reached > kListBase ? kListBase : reached, builtBase, kListViewElement);
        }
    }
    return self;
}

// Purpose: Builds a vertical scroll bar (up and down buttons, a thumb, the
// track between them); no range yet.
std::uintptr_t __fastcall CVScrollBar_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t /*unused*/,
                                                std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCVScrollBar, vbtables::kCVScrollBar_group, kScrollElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        Field<std::uint32_t>(self, kScrollListener) = 0;
        using ButtonConstructFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                             std::uint32_t toggle, std::uint32_t file,
                                                             std::uint32_t normal, std::uint32_t pressed,
                                                             std::uint32_t hover, std::uint32_t mostDerived);
        const RECT places[4] = {
            {rect->left, rect->top, rect->right, Plus(rect->top, kSideButtonWidth)},
            {rect->left, Minus(rect->bottom, kSideButtonWidth), rect->right, rect->bottom},
            {rect->left, rect->bottom, rect->right, rect->bottom},
            {rect->left, rect->bottom, rect->right, rect->bottom},
        };
        for (int k = 0; k < 4; ++k) {
            state = 1 + k;  // the buttons built so far + 1
            S3RE_CALL(kImageButtonConstruct, CImageButton_Construct)(self + kScrollButtons[k], nullptr, &places[k], 0,
                                                                     kScrollImages[k], 0, 1, kNoFrame, 1);
        }
        state = 5;
    } __finally {
        if (AbnormalTermination()) {
            for (int k = state - 2; k >= 0; --k) {
                Destroy(kImageButtonDestroy, self + kScrollButtons[k]);
            }
            UnwindBase(self, state > 1 ? 1 : state, builtBase, kScrollElement);
        }
    }
    SetCallback(self + kScrollCallbackAt, vtables::kCVScrollBarButtonFunctor, self, kScrollBarOnButton);
    Field<std::uint32_t>(self, kScrollPage) = 1;
    Field<RECT>(self, kScrollTrack) = RECT{rect->left, Plus(rect->top, kSideButtonWidth), rect->right,
                                          Minus(rect->bottom, kSideButtonWidth)};
    Field<std::uint32_t>(self, kScrollUnk2ec) = kScrollUnk2ecValue;
    Field<std::uint32_t>(self, kScrollRange) = 0;
    Field<std::uint32_t>(self, kScrollPosition) = 0;
    StoreVtables(self, vtables::kCVScrollBar, vtables::kCVScrollBar_group, vtables::kCVScrollBar_element,
                 kScrollElement);
    Field<std::uint32_t>(ElementOf(self), 4) = kNoBackground;
    const auto callback = static_cast<std::uint32_t>(self + kScrollCallbackAt);
    Field<std::uint32_t>(self, kScrollButtons[0] + kButtonListener) = callback;
    Field<std::uint32_t>(self, kScrollButtons[1] + kButtonListener) = callback;
    __try {
        AddChild(self, VirtualBase(self + kScrollButtons[0], off::kElementVbPtr));
        AddChild(self, VirtualBase(self + kScrollButtons[1], off::kElementVbPtr));
    } __finally {
        if (AbnormalTermination()) {
            for (int k = 3; k >= 0; --k) {
                Destroy(kImageButtonDestroy, self + kScrollButtons[k]);
            }
            UnwindBase(self, 1, builtBase, kScrollElement);
        }
    }
    return self;
}

using DialogConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect,
                                                      std::uint32_t background, std::uint32_t mostDerived);
using ProgressConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                        std::uint32_t mostDerived);
using UpDownConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                      std::uint32_t minimum, std::uint32_t maximum,
                                                      std::uint32_t mostDerived);
using ListViewConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                        std::uint32_t flags, std::uint32_t lineHeight,
                                                        std::uint32_t mostDerived);

S3RE_HOOK(0x00427850, CDialog_Construct, DialogConstructFn, Original_CDialog_Construct, CDialog_Construct);
S3RE_HOOK(0x00422ef0, CProgressBar_Construct, ProgressConstructFn, Original_CProgressBar_Construct,
          CProgressBar_Construct);
S3RE_HOOK(0x00422830, CUpDown_Construct, UpDownConstructFn, Original_CUpDown_Construct, CUpDown_Construct);
using ScrollBarConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                         std::uint32_t unused, std::uint32_t mostDerived);
S3RE_HOOK(0x0041df70, CVScrollBar_Construct, ScrollBarConstructFn, Original_CVScrollBar_Construct,
          CVScrollBar_Construct);
S3RE_HOOK(0x00423540, CListView_Construct, ListViewConstructFn, Original_CListView_Construct, CListView_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis (random bytes);
// every callee a recording stub. The base and member constructors make
// their part look built where later code reads it (the element's vbtable
// pointer is the class's own: its entry [1] is the real displacement in
// S3.EXE's vbtables). One case in three makes the n-th recorded call throw
// a game exception (Win32::ThrowOutOfMemory 0x610960, real): the unwind
// actions are compared through the destructor stubs' calls.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kRect = 0x0100;  // the rect argument
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

struct ThrowPlan {
    int calls = 0;
    int throwAt = -1;
};
ThrowPlan g_plan;
int g_caught = 0;  // cases whose run threw (and unwound)

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_plan.calls++ == g_plan.throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpCell.c_str(), texts::kDialogFile.c_str(), 1);
    }
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    return (hash ^ (hash >> 9)) & 0xffff;
}

// Calls fn and catches a game exception (deleting the thrown object).
template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        ++g_caught;
        return 0xdead;
    }
    return 0;
}

// The callees of all four (the element's and the parts' pointers set up
// in the buffer, see Setup).
void Stub(kit::Stubs& stubs) {
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kElementSetRect, 1>()
        .This<kGroupControlDestroy, 0>()
        .This<kStaticTextDestroy, 0>()
        .This<kImageButtonConstruct, 7>()
        .This<kImageButtonDestroy, 0>()
        .This<kGroupAddChild, 1>()
        .This<kGroupSetFlag1F, 1>()
        .This<kUpDownUpdateText, 0>()
        .This<kLineHeight, 1>()
        .This<kColumnVectorConstruct, 1>()
        .This<kLineVectorConstruct, 1>()
        .This<kSkipListConstruct, 3>()
        .This<kColumnVectorDestroy, 0>()
        .This<kLineVectorDestroy, 0>()
        .This<kCellsDestroy, 0>()
        .This<kScrollBarConstruct, 3>()
        .This<kScrollBarDestroy, 0>()
        .This<kScreenGroupConstruct, 2>()
        .This<kScreenGroupDestroy, 0>()
        .This<kLayoutLines, 0>();
}

std::uint32_t __fastcall GroupControlStub(std::uint32_t self, void*, RECT rect, std::uint32_t mostDerived) {
    const std::uint32_t values[5] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     mostDerived};
    return kit::Record(kGroupControlConstruct, self, values, 5, false);
}

// The parts later code reads through: the vbptr at +4 (the class's real
// vbtable, or none when not most derived: then a vbtable in the buffer),
// the virtual base's vtable, the members' vbptrs (+0x19c, +0x4f8,
// +0x100, +0x180) and their elements.
void Setup(test::Rng& r, std::uint8_t* b, std::uint32_t vbtable, std::int32_t element) {
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, kRect + 4 * k, static_cast<std::uint32_t>(r.Range(-50, 700)));
    }
    kit::Put(b, kThis + off::kElementVbPtr, vbtable);
    kit::FakeObject(b, kThis + static_cast<std::size_t>(element));
    for (const std::size_t vbptr : {0x19c, 0x4f8, 0x100, 0x180}) {
        kit::VbPtr(b, kThis + vbptr, 0x40, 3);
    }
    kit::FakeObject(b, kThis + 0xb4);  // CProgressBar's text
}

// CStaticText's constructor: the caption recorded by its allocator byte,
// length and buffer presence (its three padding bytes are stack leftovers
// in the original), the rect by contents.
std::uint32_t __fastcall StaticTextStub(std::uint32_t self, void*, const RECT* rect, const String* caption,
                                        std::uint32_t font) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect->left), static_cast<std::uint32_t>(rect->top),
                                     static_cast<std::uint32_t>(rect->right), static_cast<std::uint32_t>(rect->bottom),
                                     caption->allocator, caption->len, caption->ptr != nullptr ? 1u : 0u, font};
    return kit::Record(kStaticTextConstruct, self, values, 8, false);
}

struct Members {
    DialogConstructFn dialog = &CDialog_Construct;
    ProgressConstructFn progress = &CProgressBar_Construct;
    UpDownConstructFn upDown = &CUpDown_Construct;
    ListViewConstructFn listView = &CListView_Construct;
    ScrollBarConstructFn scrollBar = &CVScrollBar_Construct;
};

template <typename Run>
std::uint32_t Planned(test::Rng& r, int calls, Run run) {
    g_plan = ThrowPlan{};
    g_plan.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(static_cast<std::uint32_t>(calls))) : -1;
    return Catching(run);
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    Stub(stubs);
    test::ScopedJump groupControl(kGroupControlConstruct, reinterpret_cast<const void*>(&GroupControlStub));
    test::ScopedJump staticText(kStaticTextConstruct, reinterpret_cast<const void*>(&StaticTextStub));
    // The vbtables' entry [1] (S3.EXE's) puts each element where the class has it.
    kit::Compare(
        ctx, "CDialog", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCDialog, kDialogElement); },
        [&](std::uintptr_t base, test::Rng& r) {
            const RECT rect{r.Range(-9, 9), r.Range(-9, 9), r.Range(0, 99), r.Range(0, 99)};
            const std::uint32_t background = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 4, [&] { Original_CDialog_Construct(base + kThis, nullptr, rect, background, most); });
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const RECT rect{r.Range(-9, 9), r.Range(-9, 9), r.Range(0, 99), r.Range(0, 99)};
            const std::uint32_t background = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 4, [&] { ours.dialog(base + kThis, nullptr, rect, background, most); });
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "CProgressBar", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCProgressBar, kProgressElement); },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 8, [&] {
                Original_CProgressBar_Construct(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect),
                                                most);
            });
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 8, [&] {
                ours.progress(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), most);
            });
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "CUpDown", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCUpDown, kUpDownElement); },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t lo = r.Next32(), hi = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 10, [&] {
                Original_CUpDown_Construct(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), lo, hi,
                                           most);
            });
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t lo = r.Next32(), hi = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 10, [&] {
                ours.upDown(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), lo, hi, most);
            });
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "CListView", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCListView, kListViewElement); },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t flags = r.Next32(), height = r.Chance(1, 3) ? kNoLineHeight : r.Below(30);
            const std::uint32_t most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 12, [&] {
                Original_CListView_Construct(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), flags,
                                             height, most);
            });
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t flags = r.Next32(), height = r.Chance(1, 3) ? kNoLineHeight : r.Below(30);
            const std::uint32_t most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 12, [&] {
                ours.listView(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), flags, height, most);
            });
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "CVScrollBar", cases,
        [](test::Rng& r, std::uint8_t* b) {
            Setup(r, b, vbtables::kCVScrollBar, kScrollElement);
            kit::VbPtr(b, kThis + 0xbc, 0x40, 4);
            kit::VbPtr(b, kThis + 0x13c, 0x40, 5);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t unused = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 9, [&] {
                Original_CVScrollBar_Construct(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect),
                                               unused, most);
            });
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t unused = r.Next32(), most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return Planned(r, 9, [&] {
                ours.scrollBar(base + kThis, nullptr, reinterpret_cast<const RECT*>(base + kRect), unused, most);
            });
        },
        0xffffffffu, &Effect);
}

// Without the unwinding: a throwing CGroupControl leaves the virtual base.
std::uintptr_t __fastcall WrongDialog(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                      std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        BuildVirtualBase(self, vbtables::kCDialog, vbtables::kCDialog_group, kDialogElement);
    }
    CallAt<GroupControlConstructFn>(kGroupControlConstruct)(self, nullptr, rect, 0);
    Field<std::uint32_t>(self, kDialogBackground) = background;
    Field<std::uint32_t>(self, kDialogDefaultButton) = 0;
    Field<std::uint32_t>(self, kDialogCancelButton) = 0;
    StoreVtables(self, vtables::kCDialog, vtables::kCDialog_group, vtables::kCDialog_element, kDialogElement);
    return self;
}
std::uintptr_t __fastcall WrongProgress(std::uintptr_t self, void* edx, const RECT* rect, std::uint32_t mostDerived) {
    const std::uintptr_t result = CProgressBar_Construct(self, edx, rect, mostDerived);
    Field<std::uint32_t>(self, kProgressBarColour) ^= 1;
    return result;
}
std::uintptr_t __fastcall WrongUpDown(std::uintptr_t self, void* edx, const RECT* rect, std::uint32_t minimum,
                                      std::uint32_t maximum, std::uint32_t mostDerived) {
    return CUpDown_Construct(self, edx, rect, maximum, minimum, mostDerived);  // range swapped
}
// Unwinds one step too little: forgets the header group.
std::uintptr_t __fastcall WrongListView(std::uintptr_t self, void* edx, const RECT* rect, std::uint32_t flags,
                                        std::uint32_t lineHeight, std::uint32_t mostDerived) {
    return CListView_Construct(self, edx, rect, flags ^ kHeadersFlag, lineHeight, mostDerived);
}

std::uintptr_t __fastcall WrongScrollBar(std::uintptr_t self, void* edx, const RECT* rect, std::uint32_t unused,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result = CVScrollBar_Construct(self, edx, rect, unused, mostDerived);
    Field<std::uint32_t>(self, kScrollPage) = 2;
    return result;
}

}  // namespace

S3RE_TEST(UiControlConstructors_MatchOriginal) {
    g_caught = 0;
    CompareAll(ctx, Members{}, 500);
    // About a third of the cases throw somewhere: the unwinding is compared.
    S3RE_EXPECT(g_caught > 500);
}

S3RE_TEST(UiControlConstructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        if (k == 4) {
            wrong.scrollBar = &WrongScrollBar;
        } else if (k == 0) {
            wrong.dialog = &WrongDialog;
        } else if (k == 1) {
            wrong.progress = &WrongProgress;
        } else if (k == 2) {
            wrong.upDown = &WrongUpDown;
        } else {
            wrong.listView = &WrongListView;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong constructor %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
