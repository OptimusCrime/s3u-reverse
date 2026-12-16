// Constructors of CStaticSurface, CEditControl, CTextView, CListBox and
// CDropdown and ~CStaticSurface (Dirk\control.cpp, wip/control-r11). All
// thiscall, EAX = this. Layouts in re/ui_classes.md; the unwinding is done
// as in ui_control_constructors.cpp: the original's state number (and its
// "virtual base built" flag) in a volatile local, the parts built so far
// undone in a __finally in the original's order (the states and actions
// come from each frame handler's FuncInfo: `mov eax, FuncInfo` before the
// jump to __CxxFrameHandler).
//
// CStaticSurface::CStaticSurface (0x0041dd60): (const RECT*) ret 4:
//   CStaticControl(rect) 0x41c3c0 (unwind: ~CScreenElement 0x4156b0 through
//   its jmp thunk 0x41d9b0); the surface +0x20 = 0, vtable 0x65636c; a
//   DirectX::COffscreenSurface (operator new(0x50), constructor 0x5bfab0;
//   unwind while it runs: operator delete); null -> Win32::ThrowOutOfMemory
//   ("lpSurface", line 0x844). Its DirectDraw = the control surface's (+0xc,
//   read by the folded getter 0x601270), Create(width, height of the rect)
//   0x5bfaf0, added to the game drawer (dynamic_cast<CGameDrawer*> of that
//   CDirectDraw, AddSurface 0x5b7000), cleared by DDBlt 0x5bf0c0 (no rects,
//   DDBLT_COLORFILL, a DDBLTFX of which only dwSize = 100 and dwFillColor =
//   0 are written: the rest is the original's stack).
// CStaticSurface::~CStaticSurface (0x0041dea0): vtable 0x65636c; the surface
//   deleted through its slot 0 (scalar deleting destructor, 1) when set; the
//   (now stale) pointer removed from the game drawer (RemoveSurface
//   0x5b70c0, the same dynamic_cast); +0x20 = 0; ~CScreenElement (its EAX).
// CEditControl::CEditControl (0x00418820): (RECT by value, std::string text
//   by value, most derived) ret 0x24: the text belongs to the callee (unwind
//   state 0: ~string 0x401b60). Most derived: vbptr +4 = 0x655dc0,
//   CScreenElement(&rect) 0x415660 on +0x70. CControl(rect, 0) 0x417fe0
//   (unwind: ~CControl 0x4180a0 on +0x3c). Change and rejected-character
//   functors (+0x38, +0x3c) = 0, +0x40 = -1, +0x44 = 1, +0x45..+0x48 = 0;
//   the wide text +0x4c = NarrowToWideString(text) 0x60b840 (after it the
//   unwind state is 3, whose only action is _Tidy_free 0x401d20 on the
//   argument: the members are not unwound any more, as compiled); first
//   visible char +0x5c = 0, cursor +0x60 = the narrow text's length, max
//   length +0x68 = -1; vtables 0x655dbc / 0x655d38, vtordisp - 0x6c; the
//   argument's inlined destructor (erase, _Tidy(true)).
// CTextView::CTextView (0x00420510): (const RECT*, flags, most derived) ret
//   0xc: virtual base on +0x434 (vbtables 0x6565f4 / 0x6565ec);
//   CGroupControl(*rect, 0); listeners +0xb4, +0xb8 = 0; the scroll bar
//   +0xc0 = CVScrollBar(&{right - 12, top, right, bottom}, 0, 1); the scroll
//   callback +0x3d8 (vtable 0x6565e8, this, OnScrollBarMoved 0x421260);
//   first line, visible rows, line count, line height (+0x400..+0x40c) = 0;
//   the text +0x410 (an empty std::string whose allocator byte is the low
//   byte of "most derived": the compiler reused that stack slot), the line
//   vector +0x414..+0x41c = 0, max lines +0x420 = -1, word wrap +0x424 =
//   !(flags & 1); vtables 0x6565e0 / 0x6565d4 / 0x656550, vtordisp - 0x430;
//   the DrawText format +0x428 = 0x2810 with word wrap, else 0x810; the
//   scroll bar's functor (+0x174) = the callback; line height =
//   Dialog::GetLineHeight(5); text rect top +0x3f4 = top + 4, bottom +0x3fc
//   = bottom - 4; visible rows = (bottom - top - 9) / line height (signed);
//   the scroll bar's SetRange(first, count, visible) 0x41e380, UpdateLayout
//   0x420d90, the scroll bar's element slot 6 (SetFlag1F) with 1. Unwind:
//   the text (~string), the scroll bar (0x41eff0), the CGroupControl part,
//   the virtual base (the compiler skips the state "scroll bar built" and
//   goes on to "text built" at once; nothing throws in between).
// CListBox::CListBox (0x0041ea20): (RECT by value, flags, most derived) ret
//   0x18: virtual base on +0x444 (vbtables 0x656544 / 0x65653c);
//   CGroupControl(rect, 0); listeners +0xb4..+0xbc = 0; the scroll bar +0xc0
//   (as CTextView's); the scroll callback +0x3d8 (vtable 0x656538, this,
//   OnScrollBarMoved 0x41f6b0); line height and text height +0x3f4 / +0x3f8,
//   range, position, page +0x40c..+0x414 = 0; fixed range +0x3f0 = flags bit
//   0, scroll bar allowed +0x3f1 = !(flags bit 1); selection +0x418 and max
//   items +0x41c = -1; the items +0x420 (WCValOrderedVector<String>:
//   WCBareVectorBase(10) 0x428c10, length 0, step 5, vtable 0x655440;
//   unwind 0x409d50); vtables 0x656530 / 0x656524 / 0x6564a0, vtordisp -
//   0x440; CControl's disabled byte +0xc = flags bit 2; the scroll bar's
//   functor = the callback, its element slot 6 with 1. Then the line height
//   as Dialog::GetLineHeight computes it, inlined (the control surface's DC,
//   SelectObject of Dialog::Font(2) VERIFY line 0x933, GetTextMetricsA
//   0x934): +0x3f8 = ascent + descent, +0x3f4 = that + external leading;
//   ReleaseDC; text rect top +0x400 = top + 4, bottom +0x408 = bottom - 4,
//   page +0x414 = (bottom - top - 9) / line height (signed); SetRange
//   (position, range, page); UpdateLayout 0x41f550. The VERIFY messages'
//   allocator byte is an uninitialized stack byte (ours 0, as
//   ui_dialog_gdi.h's ThrowVerify).
// CDropdown::CDropdown (0x00421c90): (const RECT*, most derived) ret 8:
//   virtual base on +0x66c (vbtables 0x6566ac / 0x6566a4);
//   CGroupControl(*rect, 0); listener +0xb4 = 0; the field +0xb8 =
//   CEditControl({left, top, right - 14, bottom}, string("", npos) 0x401a10,
//   1) (unwind 0x421f30); the arrow +0x148 = CImageButton(&{right - 12, top,
//   right, bottom}, 0, 0x20009, 0, 1, -1, 1) (unwind 0x41e270); the drop
//   list +0x1c8 = CListBox({left - 4, bottom + 2, right - 10, bottom + 40},
//   2, 1) (unwind 0x421fa0); the arrow and list callbacks (+0x630: vtable
//   0x6566a0, this, OnArrowClicked 0x422590; +0x648: vtable 0x656698, this,
//   OnListSelect 0x422670); list open +0x660 = 0, list height +0x664 = 0;
//   vtables 0x656690 / 0x656684 / 0x656600, vtordisp - 0x668; the group
//   part's byte +0x40 = 0, the element's flag +0x1f = 1; the field's slot 0
//   (SetEnabled) with 0, its element's slot 6 with 1; the list's listener
//   (+0x27c) = the list callback, its element's slot 6 with 0; the arrow's
//   listener (+0x180) = the arrow callback; the field's and the arrow's
//   elements added to the group.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/wstring.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_captions.h"
#include "game/ui/ui_dialog_gdi.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_draw.cpp
// framework/wide_strings.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/directx_surface.cpp
// net/lobby_memory_block.cpp
// ui/controls.cpp
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Surface();
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CVScrollBar_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t,
                                                std::uint32_t mostDerived);
// ui/ui_group_members.cpp
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
std::uintptr_t __fastcall CListBox_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);
// ui/ui_text_view_layout.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kElementConstructRect = S3RE_CODE(0x00415660, CScreenElement_ConstructRect);   // CScreenElement::CScreenElement(rect) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);         // CScreenElement::~CScreenElement (ours)
S3RE_CODE_CONSTANT std::uintptr_t kControlDestroy = S3RE_CODE(0x004180a0, CControl_Destroy);         // CControl::~CControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupControlDestroy = S3RE_CODE(0x0041e210, CGroupControl_Destroy);    // CGroupControl::~CGroupControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticControlConstruct = S3RE_CODE(0x0041c3c0, CStaticControl_Construct);  // CStaticControl::CStaticControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);     // CImageButton::vbase_destructor (ours)
constexpr std::uintptr_t kScrollBarConstruct = 0x0041df70;     // CVScrollBar::CVScrollBar (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarDestroy = S3RE_CODE(0x0041eff0, CompleteDestructor_41eff0);       // CVScrollBar::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarSetRange = S3RE_CODE(0x0041e380, CVScrollBar_SetRange);      // CVScrollBar::SetRange (ours)
constexpr std::uintptr_t kEditConstruct = 0x00418820;          // CEditControl::CEditControl
S3RE_CODE_CONSTANT std::uintptr_t kEditDestroy = S3RE_CODE(0x00421f30, CompleteDestructor_421f30);            // CEditControl::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxDestroy = S3RE_CODE(0x00421fa0, CompleteDestructor_421fa0);         // CListBox::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxOnScroll = S3RE_CODE(0x0041f6b0, CListBox_OnScrollBarMoved);        // CListBox::OnScrollBarMoved (a missed start)
S3RE_CODE_CONSTANT std::uintptr_t kItemsConstruct = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);         // WCBareVectorBase<String>(capacity) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kItemsDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);           // ~WCValOrderedVector<String> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTextViewOnScroll = S3RE_CODE(0x00421260, CTextView_OnScrollBarMoved);       // CTextView::OnScrollBarMoved (a missed start)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownOnArrow = S3RE_CODE(0x00422590, CDropdown_OnArrowClicked);        // CDropdown::OnArrowClicked (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownOnList = S3RE_CODE(0x00422670, CDropdown_OnListSelect);         // CDropdown::OnListSelect (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineHeight = S3RE_CODE(0x004168d0, Dialog_GetLineHeight);             // Dialog::GetLineHeight (ours)
constexpr std::uintptr_t kNarrowToWide = 0x0060b840;           // fastcall (ECX = wide string out, EDX = text)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);          // std::string::~string (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSetDirectDraw = S3RE_CODE(0x005bf2b0, DirectX_CSimpleSurface_SetDirectDraw);          // DirectX::CSimpleSurface::SetDirectDraw (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerAddSurface = S3RE_CODE(0x005b7000, DirectX_CGameDrawer_AddSurface);       // DirectX::CGameDrawer::AddSurface (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerRemoveSurface = S3RE_CODE(0x005b70c0, DirectX_CGameDrawer_RemoveSurface);    // DirectX::CGameDrawer::RemoveSurface (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory (ours)

constexpr std::int32_t kGroupPart = 0x38;         // the CScreenGroup base
constexpr std::int32_t kGroupPartVbPtr = 0x3c;
constexpr std::int32_t kGroupControlBytes = 0xb8;  // ~CGroupControl's `this`: the CGroupControl part's end
constexpr LONG kSideButtonWidth = 12;             // the scroll bars' and the arrow's width
constexpr std::uint32_t kNoFrame = 0xffffffffu;

using EditConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect, String text,
                                                    std::uint32_t mostDerived);
using ListBoxConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect,
                                                       std::uint32_t flags, std::uint32_t mostDerived);
using BltFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t dstRect, std::uint32_t source,
                                         std::uint32_t sourceRect, std::uint32_t flags, const void* fx);

std::uint32_t U(const void* p) { return Address(p); }

// 32-bit wrapping arithmetic on coordinates (as the original's registers).
LONG Plus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
LONG Minus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

void Destroy(std::uintptr_t destructor, std::uintptr_t object) { CallAt<Thiscall0>(destructor)(object, nullptr); }

// The vbptr at +4 (and the group part's at +0x3c), then the virtual base.
void BuildVirtualBase(std::uintptr_t self, std::uint32_t vbtable, std::uint32_t groupVbtable, std::int32_t element) {
    Field<std::uint32_t>(self, off::kElementVbPtr) = vbtable;
    Field<std::uint32_t>(self, kGroupPartVbPtr) = groupVbtable;
    reinterpret_cast<ui::CScreenElement*>(self + element)->Construct();
}

// The element's vtable and the vtordisp before it (vbtable[1] - (class size - 4)).
void StoreElementVtable(std::uintptr_t self, std::uint32_t element, std::int32_t classBytes) {
    Field<std::uint32_t>(ElementOf(self), 0) = element;
    const std::int32_t displacement = (*reinterpret_cast<const std::int32_t* const*>(self + off::kElementVbPtr))[1];
    Field<std::int32_t>(self, displacement) = displacement - (classBytes - 4);
}

void StoreVtables(std::uintptr_t self, std::uint32_t own, std::uint32_t group, std::uint32_t element,
                  std::int32_t classBytes) {
    Field<std::uint32_t>(self, 0) = own;
    Field<std::uint32_t>(self, kGroupPart) = group;
    StoreElementVtable(self, element, classBytes);
}

// The vbase and CGroupControl unwind steps (states 0 and 1).
void UnwindGroupControl(std::uintptr_t self, int state, bool builtBase, std::int32_t element) {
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

void CallSlot(std::uintptr_t object, std::uint32_t slot, std::uint32_t value) {
    Slot<Thiscall1>(object, slot)(object, nullptr, value);
}

// The scroll bar of a text view or list box: at {right - 12, top, right, bottom}.
void BuildScrollBar(std::uintptr_t at, const RECT& rect) {
    const RECT bar{Minus(rect.right, kSideButtonWidth), rect.top, rect.right, rect.bottom};
    S3RE_CALL(kScrollBarConstruct, CVScrollBar_Construct)(at, nullptr, reinterpret_cast<const RECT*>(U(&bar)), 0, 1);
}

// The control surface's DirectDraw object as the game drawer (dynamic_cast).
std::uint32_t GameDrawer() {
    auto* surface = reinterpret_cast<framework::CMemoryBlock*>(S3RE_CALL(ui::gdi::kDialogSurface, Dialog_Surface)());
    const std::uint32_t directDraw =
        (surface)->Size();
    return reinterpret_cast<std::uint32_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(directDraw), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCDirectDraw),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCGameDrawer), 0));
}

// CStaticSurface's.
constexpr std::int32_t kStaticSurface = 0x20;  // DirectX::COffscreenSurface*
constexpr std::uint32_t kOffscreenSurfaceBytes = 0x50;
constexpr std::uint32_t kLineLpSurface = 0x844;
constexpr std::uint32_t kBltColorFill = 0x400;  // DDBLT_COLORFILL
constexpr std::uint32_t kBltFxBytes = 100;      // sizeof(DDBLTFX)
constexpr std::uint32_t kDeleteFlag = 1;        // the scalar deleting destructor's "free the memory"

// CEditControl's.
constexpr std::int32_t kEditElement = 0x70;
constexpr std::int32_t kEditControlPart = 0x3c;  // ~CControl's `this`
constexpr std::uint32_t kNone = 0xffffffffu;

// CTextView's.
constexpr std::int32_t kTextViewElement = 0x434;
constexpr std::uint32_t kWrappedFormat = 0x2810;   // DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kSingleLineFormat = 0x810;  // DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kTextViewLineFont = 5;     // GetLineHeight's argument
constexpr LONG kTextInset = 4;

// CListBox's.
constexpr std::int32_t kListBoxElement = 0x444;
constexpr std::uint32_t kItemsCapacity = 10;
constexpr std::uint32_t kItemsGrowStep = 5;
constexpr std::uint32_t kFixedRangeFlag = 1;
constexpr std::uint32_t kNoScrollBarFlag = 2;
constexpr std::uint32_t kDisabledFlag = 4;
constexpr std::uint32_t kListBoxFont = 2;          // Dialog::Font(2), iFontTypeListBox
constexpr std::uint32_t kLineSelectFont = 0x933;
constexpr std::uint32_t kLineTextMetrics = 0x934;

// CDropdown's.
constexpr std::int32_t kDropdownElement = 0x66c;
constexpr LONG kFieldArrowGap = 14;
constexpr std::uint32_t kArrowImage = 0x20009;
constexpr LONG kListLeftInset = 4;
constexpr LONG kListTopGap = 2;
constexpr LONG kListRightInset = 10;
constexpr LONG kListHeight = 40;
constexpr std::uint32_t kListFlags = kNoScrollBarFlag;

// The unwind states (as the original numbers them).
enum StaticSurfaceState { kSurfaceBase = 0, kSurfaceAllocated = 1 };
enum EditState { kEditTextArgument = 0, kEditBase = 1, kEditControl = 2, kEditWideText = 3 };
enum TextViewState { kViewGroup = 1, kViewText = 3 };
enum ListBoxState { kListGroup = 1, kListScrollBar = 2, kListItems = 3 };
enum DropdownState { kDropGroup = 1, kDropField = 2, kDropArrow = 3, kDropList = 4 };

}  // namespace

// Purpose: Builds a static control that shows an off-screen surface of its
// own size (probably a map preview in the menus), cleared to colour 0 and
// registered with the game drawer (so it is restored with the others).
std::uintptr_t __fastcall CStaticSurface_Construct(std::uintptr_t self, void*, const RECT* rect) {
    CallAt(kStaticControlConstruct)(self, nullptr, U(rect));
    volatile int state = kSurfaceBase;
    void* volatile block = nullptr;
    __try {
        Field<std::uint32_t>(self, kStaticSurface) = 0;
        Field<std::uint32_t>(self, 0) = vtables::kCStaticSurface;
        block = msvc6::GameOperatorNew(kOffscreenSurfaceBytes);
        state = kSurfaceAllocated;
        const std::uint32_t surface =
            block != nullptr
                ? reinterpret_cast<std::uint32_t>(reinterpret_cast<framework::COffscreenSurface*>(block)->Construct())
                : 0;
        state = kSurfaceBase;
        Field<std::uint32_t>(self, kStaticSurface) = surface;
        if (surface == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpSurface, texts::kDialogFile, kLineLpSurface);
        }
        auto* dialogSurface = reinterpret_cast<framework::CMemoryBlock*>(S3RE_CALL(ui::gdi::kDialogSurface, Dialog_Surface)());
        const std::uint32_t directDraw =
            (dialogSurface)->Size();
        CallAt(kSetDirectDraw)(Field<std::uint32_t>(self, kStaticSurface), nullptr, directDraw);
        (reinterpret_cast<framework::COffscreenSurface*>(Field<std::uint32_t>(self, kStaticSurface)))
            ->Create(static_cast<std::uint32_t>(Minus(rect->right, rect->left)),
                     static_cast<std::uint32_t>(Minus(rect->bottom, rect->top)));
        const std::uint32_t added = Field<std::uint32_t>(self, kStaticSurface);
        CallAt(kDrawerAddSurface)(GameDrawer(), nullptr, added);
        // Only dwSize and dwFillColor of the DDBLTFX are written (the rest
        // is the original's stack; ours zero).
        std::uint8_t fx[kBltFxBytes] = {};
        const std::uint32_t size = kBltFxBytes;
        std::memcpy(fx, &size, 4);
        reinterpret_cast<framework::CSurface*>(Field<std::uint32_t>(self, kStaticSurface))
            ->DDBlt(0, 0, 0, kBltColorFill, fx);
    } __finally {
        if (AbnormalTermination()) {
            if (state == kSurfaceAllocated) {
                msvc6::GameOperatorDelete(block);
            }
            Destroy(kElementDestroy, self);
        }
    }
    return self;
}

// Purpose: Destroys a surface control: frees its off-screen surface and
// takes it off the game drawer's list.
std::uint32_t __fastcall CStaticSurface_Destroy(std::uintptr_t self, void*) {
    Field<std::uint32_t>(self, 0) = vtables::kCStaticSurface;
    __try {
        const std::uint32_t surface = Field<std::uint32_t>(self, kStaticSurface);
        if (surface != 0) {
            CallSlot(surface, 0, kDeleteFlag);
        }
        const std::uint32_t stale = Field<std::uint32_t>(self, kStaticSurface);  // read before the cast, as compiled
        CallAt(kDrawerRemoveSurface)(GameDrawer(), nullptr, stale);
        Field<std::uint32_t>(self, kStaticSurface) = 0;
    } __finally {
        if (AbnormalTermination()) {
            Destroy(kElementDestroy, self);
        }
    }
    return reinterpret_cast<ui::CScreenElement*>(self)->Destroy();
}

// Purpose: Builds a one-line text field (the player name and chat inputs):
// a wide-character copy of the start text, the cursor behind it, no
// length limit.
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, String text,
                                                 std::uint32_t mostDerived) {
    auto* const control = reinterpret_cast<ui::CEditControl*>(self);
    volatile int state = kEditTextArgument;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            control->vbptr = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtables::kCEditControl));
            CallAt(kElementConstructRect)(self + kEditElement, nullptr, U(&rect));
            builtBase = true;
            state = kEditBase;
        }
        reinterpret_cast<ui::CControl*>(self)->Construct(rect, 0);
        state = kEditControl;
        control->change_functor = nullptr;
        control->reject_functor = nullptr;
        *reinterpret_cast<std::uint32_t*>(&control->flags[0]) = kNone;
        control->flags[4] = 1;
        for (int flag = 5; flag <= 8; ++flag) {
            control->flags[flag] = 0;
        }
        S3RE_CALL(kNarrowToWide, NarrowToWideString)(&control->text, &text);
        state = kEditWideText;
        control->first_visible = 0;
        control->cursor = text.len;
        control->max_length = kNone;
        control->vtable = vtables::kCEditControl;
        StoreElementVtable(self, vtables::kCEditControl_element, kEditElement);
        // The argument's inlined destructor, still in state 3 (a throwing
        // operator delete frees it once more through _Tidy_free).
        msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
        msvc6::detail::TidyFreeReturningEax(&text);
    } __finally {
        if (AbnormalTermination()) {
            if (state == kEditWideText) {
                (reinterpret_cast<msvc6::String*>(U(&text)))->TidyFree();
            } else {
                if (state >= kEditControl) {
                    Destroy(kControlDestroy, self + kEditControlPart);
                }
                if (state >= kEditBase && builtBase) {
                    Destroy(kElementDestroy, self + kEditElement);
                }
                Destroy(kStringDestroy, U(&text));
            }
        }
    }
    return self;
}

// Purpose: Builds a multi-line text display with a scroll bar (the lobby
// chat, mission texts), empty; word wrap unless flags bit 0 is set.
std::uintptr_t __fastcall CTextView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t mostDerived) {
    auto* const control = reinterpret_cast<ui::CTextView*>(self);
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCTextView, vbtables::kCTextView_group, kTextViewElement);
            builtBase = true;
            state = 0;
        }
        reinterpret_cast<ui::CGroupControl*>(self)->Construct(*rect, 0);
        control->scroll_listener = nullptr;
        control->activate_listener = nullptr;
        state = kViewGroup;
        BuildScrollBar(Address(&control->scroll_bar), *rect);
        control->scroll_callback.Bind(vtables::kCTextViewScrollFunctor, control,
                                      static_cast<std::uint32_t>(kTextViewOnScroll));
        control->first_line = 0;
        control->visible_lines = 0;
        control->line_count = 0;
        control->line_height = 0;
        // The empty text: its allocator byte is "most derived"'s low byte
        // (the compiler reused that argument's stack slot).
        control->text.allocator = static_cast<std::uint8_t>(mostDerived);
        control->text.ptr = nullptr;
        control->text.len = 0;
        control->text.res = 0;
        control->max_lines = kNone;
        control->word_wrap = static_cast<std::uint8_t>(~flags & 1);
        StoreVtables(self, vtables::kCTextView, vtables::kCTextView_group, vtables::kCTextView_element,
                     kTextViewElement);
        state = kViewText;
        control->format =
            control->word_wrap != 0 ? kWrappedFormat : kSingleLineFormat;
        control->scroll_bar.scroll_functor = &control->scroll_callback;
        const auto lineHeight =
            static_cast<std::int32_t>(CallAt(kLineHeight)(ElementOf(self), nullptr, kTextViewLineFont));
        control->line_height = lineHeight;
        const LONG top = Plus(rect->top, kTextInset);
        control->client.top = top;
        const LONG bottom = Minus(rect->bottom, kTextInset);
        control->client.bottom = bottom;
        const std::int32_t visible = Minus(Minus(bottom, top), 1) / lineHeight;
        control->visible_lines = visible;
        CallAt<Thiscall3>(kScrollBarSetRange)(
            Address(&control->scroll_bar), nullptr, static_cast<std::uint32_t>(control->first_line),
            static_cast<std::uint32_t>(control->line_count), static_cast<std::uint32_t>(visible));
        control->UpdateLayout();
        control->scroll_bar.Element()->Virtual().SetFlag1F(1);
    } __finally {
        if (AbnormalTermination()) {
            if (state >= kViewText) {
                Destroy(kStringDestroy, Address(&control->text));
                Destroy(kScrollBarDestroy, Address(&control->scroll_bar));
            }
            UnwindGroupControl(self, state > kViewGroup ? kViewGroup : state, builtBase, kTextViewElement);
        }
    }
    return self;
}

// Purpose: Builds a list box (selectable lines of text with a scroll bar),
// empty; its line height is the list box font's.
std::uintptr_t __fastcall CListBox_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived) {
    auto* const control = reinterpret_cast<ui::CListBox*>(self);
    using namespace ui::gdi;  // NOLINT
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCListBox, vbtables::kCListBox_group, kListBoxElement);
            builtBase = true;
            state = 0;
        }
        reinterpret_cast<ui::CGroupControl*>(self)->Construct(rect, 0);
        state = kListGroup;
        control->listener = nullptr;
        control->activate_listener = nullptr;
        control->scroll_listener = nullptr;
        BuildScrollBar(Address(&control->scroll_bar), rect);
        control->scroll_callback.Bind(vtables::kCListBoxScrollFunctor, control,
                                      static_cast<std::uint32_t>(kListBoxOnScroll));
        state = kListScrollBar;
        control->line_height = 0;
        control->text_height = 0;
        control->range = 0;
        control->first_visible = 0;
        control->visible = 0;
        control->fixed_range = static_cast<std::uint8_t>(flags & kFixedRangeFlag);
        control->scroll_bar_allowed = static_cast<std::uint8_t>(~(flags >> 1) & 1);
        control->selection = kNone;
        control->max_items = kNone;
            CallAt(kItemsConstruct)(Address(&control->items), nullptr, kItemsCapacity);
        control->items.length = 0;
        control->items_grow = kItemsGrowStep;
        control->items.vtable = vtables::kWCValOrderedVector_String;
        StoreVtables(self, vtables::kCListBox, vtables::kCListBox_group, vtables::kCListBox_element,
                     kListBoxElement);
        state = kListItems;
        control->disabled = static_cast<std::uint8_t>((flags & kDisabledFlag) != 0);
        control->scroll_bar.scroll_functor = &control->scroll_callback;
        control->scroll_bar.Element()->Virtual().SetFlag1F(1);

        // Dialog::GetLineHeight's code, inlined.
        HDC dc = nullptr;
        SurfaceGetDC(reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()), &dc);
        if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(Font(kListBoxFont))) == nullptr) {
            ThrowVerify(texts::kSelectListBoxFont, kLineSelectFont, 0);
        }
        TEXTMETRICA metrics;
        if (g_importGetTextMetricsA.get()(dc, &metrics) == 0) {
            ThrowVerify(texts::kGetTextMetrics, kLineTextMetrics, 0);
        }
        const std::int32_t textHeight = metrics.tmDescent + metrics.tmAscent;
        control->text_height = textHeight;
        const std::int32_t lineHeight = metrics.tmExternalLeading + textHeight;
        control->line_height = lineHeight;
        SurfaceReleaseDC(reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()), dc);

        const LONG bottom = Minus(rect.bottom, kTextInset);
        control->text_rect.bottom = bottom;
        const LONG top = Plus(rect.top, kTextInset);
        control->text_rect.top = top;
        const std::int32_t page = Minus(Minus(bottom, top), 1) / static_cast<std::int32_t>(control->line_height);
        control->visible = page;
        CallAt<Thiscall3>(kScrollBarSetRange)(
            Address(&control->scroll_bar), nullptr, static_cast<std::uint32_t>(control->first_visible),
            static_cast<std::uint32_t>(control->range), static_cast<std::uint32_t>(page));
        control->UpdateLayout();
    } __finally {
        if (AbnormalTermination()) {
            const int reached = state;
            if (reached >= kListItems) {
                Destroy(kItemsDestroy, Address(&control->items));
            }
            if (reached >= kListScrollBar) {
                Destroy(kScrollBarDestroy, Address(&control->scroll_bar));
            }
            UnwindGroupControl(self, reached > kListGroup ? kListGroup : reached, builtBase, kListBoxElement);
        }
    }
    return self;
}

// Purpose: Builds a drop-down list (a read-only field, an arrow button and
// a list box that opens below the field), empty.
std::uintptr_t __fastcall CDropdown_Construct(std::uintptr_t self, void*, const RECT* rect,
                                              std::uint32_t mostDerived) {
    auto* const control = reinterpret_cast<CDropdown*>(self);
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCDropdown, vbtables::kCDropdown_group, kDropdownElement);
            builtBase = true;
            state = 0;
        }
        reinterpret_cast<ui::CGroupControl*>(self)->Construct(*rect, 0);
        control->listener = nullptr;
        const RECT field{rect->left, rect->top, Minus(rect->right, kFieldArrowGap), rect->bottom};
        state = kDropGroup;
        String text;  // string("", npos), handed to the field (which destroys it)
        (reinterpret_cast<msvc6::String*>(U(&text)))
            ->FromChars(reinterpret_cast<const char*>(U(texts::kEmpty.c_str())), msvc6::detail::Npos());
        S3RE_CALL(kEditConstruct, CEditControl_Construct)(Address(&control->edit), nullptr, field, text, 1);
        state = kDropField;
        const RECT arrow{Minus(rect->right, kSideButtonWidth), rect->top, rect->right, rect->bottom};
        control->arrow
                .Construct(&arrow, 0, kArrowImage, 0, 1, kNoFrame, 1);
        state = kDropArrow;
        const RECT list{Minus(rect->left, kListLeftInset), Plus(rect->bottom, kListTopGap),
                        Minus(rect->right, kListRightInset), Plus(rect->bottom, kListHeight)};
        control->list.Construct(list, kListFlags, 1);
        control->arrow_callback.Bind(vtables::kCDropdownArrowFunctor, control,
                                     static_cast<std::uint32_t>(kDropdownOnArrow));
        state = kDropList;
        control->list_callback.Bind(vtables::kCDropdownListFunctor, control,
                                    static_cast<std::uint32_t>(kDropdownOnList));
        control->open = 0;
        control->list_height = 0;
        StoreVtables(self, vtables::kCDropdown, vtables::kCDropdown_group, vtables::kCDropdown_element,
                     kDropdownElement);
        control->only_inside = 0;
        control->Element()->flag1f = 1;
        control->edit.ControlVirtual().SetEnabled(0);
        control->edit.Element()->Virtual().SetFlag1F(1);
        control->list.listener = &control->list_callback;
        control->list.Element()->Virtual().SetFlag1F(0);
        control->arrow.click_functor = &control->arrow_callback;
        AddChild(self, Address(control->edit.Element()));
        AddChild(self, Address(control->arrow.Element()));
    } __finally {
        if (AbnormalTermination()) {
            const int reached = state;
            if (reached >= kDropList) {
                Destroy(kListBoxDestroy, Address(&control->list));
            }
            if (reached >= kDropArrow) {
                Destroy(kImageButtonDestroy, Address(&control->arrow));
            }
            if (reached >= kDropField) {
                Destroy(kEditDestroy, Address(&control->edit));
            }
            UnwindGroupControl(self, reached > kDropGroup ? kDropGroup : reached, builtBase, kDropdownElement);
        }
    }
    return self;
}

using StaticSurfaceConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect);
using StaticSurfaceDestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using TextViewConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                        std::uint32_t flags, std::uint32_t mostDerived);
using DropdownConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, const RECT* rect,
                                                        std::uint32_t mostDerived);

S3RE_HOOK(0x0041dd60, CStaticSurface_Construct, StaticSurfaceConstructFn, Original_CStaticSurface_Construct,
          CStaticSurface_Construct);
S3RE_HOOK(0x0041dea0, CStaticSurface_Destroy, StaticSurfaceDestroyFn, Original_CStaticSurface_Destroy,
          CStaticSurface_Destroy);
S3RE_HOOK(0x00418820, CEditControl_Construct, EditConstructFn, Original_CEditControl_Construct,
          CEditControl_Construct);
S3RE_HOOK(0x00420510, CTextView_Construct, TextViewConstructFn, Original_CTextView_Construct, CTextView_Construct);
S3RE_HOOK(0x0041ea20, CListBox_Construct, ListBoxConstructFn, Original_CListBox_Construct, CListBox_Construct);
S3RE_HOOK(0x00421c90, CDropdown_Construct, DropdownConstructFn, Original_CDropdown_Construct, CDropdown_Construct);

}  // namespace s3re::game
