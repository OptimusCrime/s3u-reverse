// Constructors of CStaticSurface, CEditControl, CTextView, CListBox and
// CDropdown and ~CStaticSurface (Dirk\dialog.cpp, wip/dialog-r11). All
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
//   ("lpSurface", line 0x844). Its DirectDraw = the dialog surface's (+0xc,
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
//   as Dialog::GetLineHeight computes it, inlined (the dialog surface's DC,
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

#include "game/call.h"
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
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_draw.cpp
std::uint32_t __fastcall DirectX_COffscreenSurface_Create(void* self, void*, std::uint32_t width, std::uint32_t height);
void* __fastcall DirectX_COffscreenSurface_Construct(void* self, void*);
// framework/wide_strings.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/directx_surface.cpp
std::uint32_t __fastcall DirectX_CSurface_DDBlt(void* self, void*, const RECT* dst, void* src, const RECT* srcRect,
                                                std::uint32_t flags, void* fx);
// net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Size(void* self, void*);
// ui/controls.cpp
std::uintptr_t __fastcall CControl_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t mostDerived);
std::uintptr_t __fastcall CGroupControl_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t mostDerived);
std::uintptr_t __fastcall CImageButton_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Surface();
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CVScrollBar_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t,
                                                std::uint32_t mostDerived);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CListBox_UpdateLayout(std::uintptr_t self, void*);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
std::uintptr_t __fastcall CListBox_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);
// ui/ui_text_view_layout.cpp
std::uint32_t __fastcall CTextView_UpdateLayout(std::uintptr_t self, void*);

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*
using msvc6::String;

constexpr std::uintptr_t kElementConstruct = 0x00415610;       // CScreenElement::CScreenElement() (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementConstructRect = S3RE_CODE(0x00415660, CScreenElement_ConstructRect);   // CScreenElement::CScreenElement(rect) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);         // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kControlConstruct = 0x00417fe0;       // CControl::CControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kControlDestroy = S3RE_CODE(0x004180a0, CControl_Destroy);         // CControl::~CControl (ours)
constexpr std::uintptr_t kGroupControlConstruct = 0x0041a5a0;  // CGroupControl::CGroupControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupControlDestroy = S3RE_CODE(0x0041e210, CGroupControl_Destroy);    // CGroupControl::~CGroupControl (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticControlConstruct = S3RE_CODE(0x0041c3c0, CStaticControl_Construct);  // CStaticControl::CStaticControl (ours)
constexpr std::uintptr_t kImageButtonConstruct = 0x0041abe0;   // CImageButton::CImageButton (ours)
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);     // CImageButton::vbase_destructor (ours)
constexpr std::uintptr_t kScrollBarConstruct = 0x0041df70;     // CVScrollBar::CVScrollBar (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarDestroy = S3RE_CODE(0x0041eff0, CompleteDestructor_41eff0);       // CVScrollBar::vbase_destructor (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarSetRange = S3RE_CODE(0x0041e380, CVScrollBar_SetRange);      // CVScrollBar::SetRange (ours)
constexpr std::uintptr_t kEditConstruct = 0x00418820;          // CEditControl::CEditControl
S3RE_CODE_CONSTANT std::uintptr_t kEditDestroy = S3RE_CODE(0x00421f30, CompleteDestructor_421f30);            // CEditControl::vbase_destructor (ours)
constexpr std::uintptr_t kListBoxConstruct = 0x0041ea20;       // CListBox::CListBox
S3RE_CODE_CONSTANT std::uintptr_t kListBoxDestroy = S3RE_CODE(0x00421fa0, CompleteDestructor_421fa0);         // CListBox::vbase_destructor (ours)
constexpr std::uintptr_t kListBoxUpdateLayout = 0x0041f550;    // CListBox::UpdateLayout (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxOnScroll = S3RE_CODE(0x0041f6b0, CListBox_OnScrollBarMoved);        // CListBox::OnScrollBarMoved (a missed start)
S3RE_CODE_CONSTANT std::uintptr_t kItemsConstruct = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);         // WCBareVectorBase<String>(capacity) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kItemsDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);           // ~WCValOrderedVector<String> (ours)
constexpr std::uintptr_t kTextViewUpdateLayout = 0x00420d90;   // CTextView::UpdateLayout (ours)
S3RE_CODE_CONSTANT std::uintptr_t kTextViewOnScroll = S3RE_CODE(0x00421260, CTextView_OnScrollBarMoved);       // CTextView::OnScrollBarMoved (a missed start)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownOnArrow = S3RE_CODE(0x00422590, CDropdown_OnArrowClicked);        // CDropdown::OnArrowClicked (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownOnList = S3RE_CODE(0x00422670, CDropdown_OnListSelect);         // CDropdown::OnListSelect (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineHeight = S3RE_CODE(0x004168d0, Dialog_GetLineHeight);             // Dialog::GetLineHeight (ours)
constexpr std::uintptr_t kNarrowToWide = 0x0060b840;           // fastcall (ECX = wide string out, EDX = text)
constexpr std::uintptr_t kStringFromText = 0x00401a10;         // std::string(const char*, n) (ours)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;         // std::string::_Tidy_free (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);          // std::string::~string (ours)
constexpr std::uintptr_t kOffscreenConstruct = 0x005bfab0;     // DirectX::COffscreenSurface::COffscreenSurface (ours)
constexpr std::uintptr_t kOffscreenCreate = 0x005bfaf0;        // DirectX::COffscreenSurface::Create (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSetDirectDraw = S3RE_CODE(0x005bf2b0, DirectX_CSimpleSurface_SetDirectDraw);          // DirectX::CSimpleSurface::SetDirectDraw (ours)
constexpr std::uintptr_t kSurfaceDirectDraw = 0x00601270;      // the folded getter of +0xc (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerAddSurface = S3RE_CODE(0x005b7000, DirectX_CGameDrawer_AddSurface);       // DirectX::CGameDrawer::AddSurface (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerRemoveSurface = S3RE_CODE(0x005b70c0, DirectX_CGameDrawer_RemoveSurface);    // DirectX::CGameDrawer::RemoveSurface (ours)
constexpr std::uintptr_t kSurfaceBlt = 0x005bf0c0;             // DirectX::CSurface::DDBlt (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory (ours)

constexpr std::int32_t kGroupPart = 0x38;         // the CScreenGroup base
constexpr std::int32_t kGroupPartVbPtr = 0x3c;
constexpr std::int32_t kGroupControlBytes = 0xb8;  // ~CGroupControl's `this`: the CGroupControl part's end
constexpr std::uint32_t kSetFlag1FSlot = 0x18;
constexpr std::uint32_t kSetEnabledSlot = 0x00;
constexpr LONG kSideButtonWidth = 12;             // the scroll bars' and the arrow's width
constexpr std::int32_t kButtonListener = 0x38;
constexpr std::int32_t kScrollBarFunctor = 0xb4;  // in a CVScrollBar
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
    S3RE_CALL(kElementConstruct, CScreenElement_Construct)(reinterpret_cast<void*>(self + element), nullptr);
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

// A callback object {vtable, owner, member function pointer (3 dwords)}.
void SetCallback(std::uintptr_t at, std::uint32_t vtable, std::uintptr_t owner, std::uintptr_t method) {
    Field<std::uint32_t>(at, 4) = static_cast<std::uint32_t>(owner);
    Field<std::uint32_t>(at, 0) = vtable;
    Field<std::uint32_t>(at, 8) = static_cast<std::uint32_t>(method);
    Field<std::uint32_t>(at, 0xc) = 0;
    Field<std::uint32_t>(at, 0x10) = 0;
}

// The scroll bar of a text view or list box: at {right - 12, top, right, bottom}.
void BuildScrollBar(std::uintptr_t at, const RECT& rect) {
    const RECT bar{Minus(rect.right, kSideButtonWidth), rect.top, rect.right, rect.bottom};
    S3RE_CALL(kScrollBarConstruct, CVScrollBar_Construct)(at, nullptr, reinterpret_cast<const RECT*>(U(&bar)), 0, 1);
}

// The dialog surface's DirectDraw object as the game drawer (dynamic_cast).
std::uint32_t GameDrawer() {
    const std::uint32_t surface = S3RE_CALL(ui::gdi::kDialogSurface, Dialog_Surface)();
    const std::uint32_t directDraw =
        S3RE_CALL(kSurfaceDirectDraw, Lobby_MemoryBlock_Size)(reinterpret_cast<void*>(surface), nullptr);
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
constexpr std::size_t kBltFxFillColor = 0x50;   // DDBLTFX::dwFillColor
constexpr std::uint32_t kDeleteFlag = 1;        // the scalar deleting destructor's "free the memory"

// CEditControl's.
constexpr std::int32_t kEditElement = 0x70;
constexpr std::int32_t kEditControlPart = 0x3c;  // ~CControl's `this`
constexpr std::int32_t kEditChangeFunctor = 0x38;
constexpr std::int32_t kEditRejectFunctor = 0x3c;
constexpr std::int32_t kEditUnk40 = 0x40;
constexpr std::int32_t kEditUnk44 = 0x44;  // byte, 1; +0x45..+0x48 bytes, 0 (filter flags)
constexpr std::int32_t kEditText = 0x4c;   // the wide string
constexpr std::int32_t kEditFirstVisible = 0x5c;
constexpr std::int32_t kEditCursor = 0x60;
constexpr std::int32_t kEditMaxLength = 0x68;
constexpr std::uint32_t kNone = 0xffffffffu;

// CTextView's.
constexpr std::int32_t kTextViewElement = 0x434;
constexpr std::int32_t kViewScrollBar = 0xc0;    // the scroll bar (CTextView and CListBox)
constexpr std::int32_t kViewScrollVbPtr = 0xc4;
constexpr std::int32_t kViewScrollCallback = 0x3d8;
constexpr std::int32_t kTextViewTop = 0x3f4;
constexpr std::int32_t kTextViewBottom = 0x3fc;
constexpr std::int32_t kTextViewFirstLine = 0x400;
constexpr std::int32_t kTextViewVisibleRows = 0x404;
constexpr std::int32_t kTextViewLineCount = 0x408;
constexpr std::int32_t kTextViewLineHeight = 0x40c;
constexpr std::int32_t kTextViewText = 0x410;      // std::string
constexpr std::int32_t kTextViewLines = 0x414;     // three dwords
constexpr std::int32_t kTextViewMaxLines = 0x420;
constexpr std::int32_t kTextViewWordWrap = 0x424;  // byte
constexpr std::int32_t kTextViewFormat = 0x428;    // DrawText format
constexpr std::uint32_t kWrappedFormat = 0x2810;   // DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kSingleLineFormat = 0x810;  // DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kTextViewLineFont = 5;     // GetLineHeight's argument
constexpr LONG kTextInset = 4;

// CListBox's.
constexpr std::int32_t kListBoxElement = 0x444;
constexpr std::int32_t kListBoxListeners[3] = {0xb4, 0xb8, 0xbc};
constexpr std::int32_t kListBoxFixedRange = 0x3f0;   // byte, flags bit 0
constexpr std::int32_t kListBoxScrollAllowed = 0x3f1;  // byte, !(flags bit 1)
constexpr std::int32_t kListBoxLineHeight = 0x3f4;
constexpr std::int32_t kListBoxTextHeight = 0x3f8;
constexpr std::int32_t kListBoxTextTop = 0x400;
constexpr std::int32_t kListBoxTextBottom = 0x408;
constexpr std::int32_t kListBoxRange = 0x40c;
constexpr std::int32_t kListBoxPosition = 0x410;
constexpr std::int32_t kListBoxPage = 0x414;
constexpr std::int32_t kListBoxSelection = 0x418;
constexpr std::int32_t kListBoxMaxItems = 0x41c;
constexpr std::int32_t kListBoxItems = 0x420;      // WCValOrderedVector<String>
constexpr std::int32_t kControlDisabled = 0x0c;    // CControl's byte
constexpr std::uint32_t kItemsCapacity = 10;
constexpr std::uint32_t kItemsGrowStep = 5;
constexpr std::int32_t kVectorStep = 0x18;
constexpr std::uint32_t kFixedRangeFlag = 1;
constexpr std::uint32_t kNoScrollBarFlag = 2;
constexpr std::uint32_t kDisabledFlag = 4;
constexpr std::uint32_t kListBoxFont = 2;          // Dialog::Font(2), iFontTypeListBox
constexpr std::uint32_t kLineSelectFont = 0x933;
constexpr std::uint32_t kLineTextMetrics = 0x934;

// CDropdown's.
constexpr std::int32_t kDropdownElement = 0x66c;
constexpr std::int32_t kDropdownListener = 0xb4;
constexpr std::int32_t kDropdownField = 0xb8;       // CEditControl
constexpr std::int32_t kDropdownFieldVbPtr = 0xbc;
constexpr std::int32_t kDropdownArrow = 0x148;      // CImageButton
constexpr std::int32_t kDropdownArrowVbPtr = 0x14c;
constexpr std::int32_t kDropdownList = 0x1c8;       // CListBox
constexpr std::int32_t kDropdownListVbPtr = 0x1cc;
constexpr std::int32_t kDropdownArrowCallback = 0x630;
constexpr std::int32_t kDropdownListCallback = 0x648;
constexpr std::int32_t kDropdownOpen = 0x660;       // byte
constexpr std::int32_t kDropdownListHeight = 0x664;
constexpr std::int32_t kGroupUnk08 = 0x40;          // byte of the group part (+0x38 + 8)
constexpr std::int32_t kElementFlag1F = 0x1f;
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
                ? reinterpret_cast<std::uint32_t>(S3RE_CALL(kOffscreenConstruct, DirectX_COffscreenSurface_Construct)(
                      reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(block)), nullptr))
                : 0;
        state = kSurfaceBase;
        Field<std::uint32_t>(self, kStaticSurface) = surface;
        if (surface == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpSurface, texts::kDialogFile, kLineLpSurface);
        }
        const std::uint32_t dialogSurface = S3RE_CALL(ui::gdi::kDialogSurface, Dialog_Surface)();
        const std::uint32_t directDraw =
            S3RE_CALL(kSurfaceDirectDraw, Lobby_MemoryBlock_Size)(reinterpret_cast<void*>(dialogSurface), nullptr);
        CallAt(kSetDirectDraw)(Field<std::uint32_t>(self, kStaticSurface), nullptr, directDraw);
        S3RE_CALL(kOffscreenCreate, DirectX_COffscreenSurface_Create)(
            reinterpret_cast<void*>(Field<std::uint32_t>(self, kStaticSurface)), nullptr,
            static_cast<std::uint32_t>(Minus(rect->right, rect->left)),
            static_cast<std::uint32_t>(Minus(rect->bottom, rect->top)));
        const std::uint32_t added = Field<std::uint32_t>(self, kStaticSurface);
        CallAt(kDrawerAddSurface)(GameDrawer(), nullptr, added);
        // Only dwSize and dwFillColor of the DDBLTFX are written (the rest
        // is the original's stack; ours zero).
        std::uint8_t fx[kBltFxBytes] = {};
        const std::uint32_t size = kBltFxBytes;
        std::memcpy(fx, &size, 4);
        S3RE_CALL_AS(kSurfaceBlt, DirectX_CSurface_DDBlt, BltFn)(Field<std::uint32_t>(self, kStaticSurface), nullptr, 0,
                                                                 0, 0, kBltColorFill, fx);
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
    return S3RE_CALL(kElementDestroy, CScreenElement_Destroy)(reinterpret_cast<void*>(self), nullptr);
}

// Purpose: Builds a one-line text field (the player name and chat inputs):
// a wide-character copy of the start text, the cursor behind it, no
// length limit.
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, String text,
                                                 std::uint32_t mostDerived) {
    volatile int state = kEditTextArgument;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field<std::uint32_t>(self, off::kElementVbPtr) = vbtables::kCEditControl;
            CallAt(kElementConstructRect)(self + kEditElement, nullptr, U(&rect));
            builtBase = true;
            state = kEditBase;
        }
        S3RE_CALL(kControlConstruct, CControl_Construct)(self, nullptr, rect, 0);
        state = kEditControl;
        Field<std::uint32_t>(self, kEditChangeFunctor) = 0;
        Field<std::uint32_t>(self, kEditRejectFunctor) = 0;
        Field<std::uint32_t>(self, kEditUnk40) = kNone;
        Field<std::uint8_t>(self, kEditUnk44) = 1;
        for (std::int32_t at = kEditUnk44 + 1; at <= kEditUnk44 + 4; ++at) {
            Field<std::uint8_t>(self, at) = 0;
        }
        S3RE_CALL(kNarrowToWide, NarrowToWideString)(reinterpret_cast<msvc6::WString*>(self + kEditText), &text);
        state = kEditWideText;
        Field<std::uint32_t>(self, kEditFirstVisible) = 0;
        Field<std::uint32_t>(self, kEditCursor) = text.len;
        Field<std::uint32_t>(self, kEditMaxLength) = kNone;
        Field<std::uint32_t>(self, 0) = vtables::kCEditControl;
        StoreElementVtable(self, vtables::kCEditControl_element, kEditElement);
        // The argument's inlined destructor, still in state 3 (a throwing
        // operator delete frees it once more through _Tidy_free).
        msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
        msvc6::detail::TidyFreeReturningEax(&text);
    } __finally {
        if (AbnormalTermination()) {
            if (state == kEditWideText) {
                S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(U(&text)), nullptr);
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
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCTextView, vbtables::kCTextView_group, kTextViewElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        Field<std::uint32_t>(self, off::kSelectListener) = 0;
        Field<std::uint32_t>(self, off::kActivateListener) = 0;
        state = kViewGroup;
        BuildScrollBar(self + kViewScrollBar, *rect);
        SetCallback(self + kViewScrollCallback, vtables::kCTextViewScrollFunctor, self, kTextViewOnScroll);
        for (const std::int32_t at : {kTextViewFirstLine, kTextViewVisibleRows, kTextViewLineCount,
                                      kTextViewLineHeight}) {
            Field<std::uint32_t>(self, at) = 0;
        }
        // The empty text: its allocator byte is "most derived"'s low byte
        // (the compiler reused that argument's stack slot).
        Field<std::uint8_t>(self, kTextViewText) = static_cast<std::uint8_t>(mostDerived);
        for (std::int32_t at = kTextViewText + 4; at < kTextViewMaxLines; at += 4) {
            Field<std::uint32_t>(self, at) = 0;
        }
        Field<std::uint32_t>(self, kTextViewMaxLines) = kNone;
        Field<std::uint8_t>(self, kTextViewWordWrap) = static_cast<std::uint8_t>(~flags & 1);
        StoreVtables(self, vtables::kCTextView, vtables::kCTextView_group, vtables::kCTextView_element,
                     kTextViewElement);
        state = kViewText;
        Field<std::uint32_t>(self, kTextViewFormat) =
            Field<std::uint8_t>(self, kTextViewWordWrap) != 0 ? kWrappedFormat : kSingleLineFormat;
        Field<std::uint32_t>(self, kViewScrollBar + kScrollBarFunctor) =
            static_cast<std::uint32_t>(self + kViewScrollCallback);
        const auto lineHeight =
            static_cast<std::int32_t>(CallAt(kLineHeight)(ElementOf(self), nullptr, kTextViewLineFont));
        Field<std::int32_t>(self, kTextViewLineHeight) = lineHeight;
        const LONG top = Plus(rect->top, kTextInset);
        Field<LONG>(self, kTextViewTop) = top;
        const LONG bottom = Minus(rect->bottom, kTextInset);
        Field<LONG>(self, kTextViewBottom) = bottom;
        const std::int32_t visible = Minus(Minus(bottom, top), 1) / lineHeight;
        Field<std::int32_t>(self, kTextViewVisibleRows) = visible;
        CallAt<Thiscall3>(kScrollBarSetRange)(self + kViewScrollBar, nullptr,
                                              Field<std::uint32_t>(self, kTextViewFirstLine),
                                              Field<std::uint32_t>(self, kTextViewLineCount),
                                              static_cast<std::uint32_t>(visible));
        S3RE_CALL(kTextViewUpdateLayout, CTextView_UpdateLayout)(self, nullptr);
        CallSlot(VirtualBase(self, kViewScrollVbPtr), kSetFlag1FSlot, 1);
    } __finally {
        if (AbnormalTermination()) {
            if (state >= kViewText) {
                Destroy(kStringDestroy, self + kTextViewText);
                Destroy(kScrollBarDestroy, self + kViewScrollBar);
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
    using namespace ui::gdi;  // NOLINT
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCListBox, vbtables::kCListBox_group, kListBoxElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, rect, 0);
        state = kListGroup;
        for (const std::int32_t at : kListBoxListeners) {
            Field<std::uint32_t>(self, at) = 0;
        }
        BuildScrollBar(self + kViewScrollBar, rect);
        SetCallback(self + kViewScrollCallback, vtables::kCListBoxScrollFunctor, self, kListBoxOnScroll);
        state = kListScrollBar;
        for (const std::int32_t at : {kListBoxLineHeight, kListBoxTextHeight, kListBoxRange, kListBoxPosition,
                                      kListBoxPage}) {
            Field<std::uint32_t>(self, at) = 0;
        }
        Field<std::uint8_t>(self, kListBoxFixedRange) = static_cast<std::uint8_t>(flags & kFixedRangeFlag);
        Field<std::uint8_t>(self, kListBoxScrollAllowed) = static_cast<std::uint8_t>(~(flags >> 1) & 1);
        Field<std::uint32_t>(self, kListBoxSelection) = kNone;
        Field<std::uint32_t>(self, kListBoxMaxItems) = kNone;
        const std::uintptr_t items = self + kListBoxItems;
        CallAt(kItemsConstruct)(items, nullptr, kItemsCapacity);
        Field<std::uint32_t>(items, off::kVectorLength) = 0;
        Field<std::uint32_t>(items, kVectorStep) = kItemsGrowStep;
        Field<std::uint32_t>(items, 0) = vtables::kWCValOrderedVector_String;
        StoreVtables(self, vtables::kCListBox, vtables::kCListBox_group, vtables::kCListBox_element,
                     kListBoxElement);
        state = kListItems;
        Field<std::uint8_t>(self, kControlDisabled) = static_cast<std::uint8_t>((flags & kDisabledFlag) != 0);
        Field<std::uint32_t>(self, kViewScrollBar + kScrollBarFunctor) =
            static_cast<std::uint32_t>(self + kViewScrollCallback);
        CallSlot(VirtualBase(self, kViewScrollVbPtr), kSetFlag1FSlot, 1);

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
        Field<std::int32_t>(self, kListBoxTextHeight) = textHeight;
        const std::int32_t lineHeight = metrics.tmExternalLeading + textHeight;
        Field<std::int32_t>(self, kListBoxLineHeight) = lineHeight;
        SurfaceReleaseDC(reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()), dc);

        const LONG bottom = Minus(rect.bottom, kTextInset);
        Field<LONG>(self, kListBoxTextBottom) = bottom;
        const LONG top = Plus(rect.top, kTextInset);
        Field<LONG>(self, kListBoxTextTop) = top;
        const std::int32_t page = Minus(Minus(bottom, top), 1) / Field<std::int32_t>(self, kListBoxLineHeight);
        Field<std::int32_t>(self, kListBoxPage) = page;
        CallAt<Thiscall3>(kScrollBarSetRange)(self + kViewScrollBar, nullptr,
                                              Field<std::uint32_t>(self, kListBoxPosition),
                                              Field<std::uint32_t>(self, kListBoxRange),
                                              static_cast<std::uint32_t>(page));
        S3RE_CALL(kListBoxUpdateLayout, CListBox_UpdateLayout)(self, nullptr);
    } __finally {
        if (AbnormalTermination()) {
            const int reached = state;
            if (reached >= kListItems) {
                Destroy(kItemsDestroy, self + kListBoxItems);
            }
            if (reached >= kListScrollBar) {
                Destroy(kScrollBarDestroy, self + kViewScrollBar);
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
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            BuildVirtualBase(self, vbtables::kCDropdown, vbtables::kCDropdown_group, kDropdownElement);
            builtBase = true;
            state = 0;
        }
        S3RE_CALL(kGroupControlConstruct, CGroupControl_Construct)(self, nullptr, *rect, 0);
        Field<std::uint32_t>(self, kDropdownListener) = 0;
        const RECT field{rect->left, rect->top, Minus(rect->right, kFieldArrowGap), rect->bottom};
        state = kDropGroup;
        String text;  // string("", npos), handed to the field (which destroys it)
        S3RE_CALL(kStringFromText, msvc6::String_FromChars)(reinterpret_cast<msvc6::String*>(U(&text)), nullptr,
                                                            reinterpret_cast<const char*>(U(texts::kEmpty.c_str())),
                                                            msvc6::detail::Npos());
        S3RE_CALL(kEditConstruct, CEditControl_Construct)(self + kDropdownField, nullptr, field, text, 1);
        state = kDropField;
        const RECT arrow{Minus(rect->right, kSideButtonWidth), rect->top, rect->right, rect->bottom};
        S3RE_CALL(kImageButtonConstruct, CImageButton_Construct)(self + kDropdownArrow, nullptr, &arrow, 0, kArrowImage,
                                                                 0, 1, kNoFrame, 1);
        state = kDropArrow;
        const RECT list{Minus(rect->left, kListLeftInset), Plus(rect->bottom, kListTopGap),
                        Minus(rect->right, kListRightInset), Plus(rect->bottom, kListHeight)};
        S3RE_CALL(kListBoxConstruct, CListBox_Construct)(self + kDropdownList, nullptr, list, kListFlags, 1);
        SetCallback(self + kDropdownArrowCallback, vtables::kCDropdownArrowFunctor, self, kDropdownOnArrow);
        state = kDropList;
        SetCallback(self + kDropdownListCallback, vtables::kCDropdownListFunctor, self, kDropdownOnList);
        Field<std::uint8_t>(self, kDropdownOpen) = 0;
        Field<std::uint32_t>(self, kDropdownListHeight) = 0;
        StoreVtables(self, vtables::kCDropdown, vtables::kCDropdown_group, vtables::kCDropdown_element,
                     kDropdownElement);
        Field<std::uint8_t>(self, kGroupUnk08) = 0;
        Field<std::uint8_t>(ElementOf(self), kElementFlag1F) = 1;
        CallSlot(self + kDropdownField, kSetEnabledSlot, 0);
        CallSlot(VirtualBase(self, kDropdownFieldVbPtr), kSetFlag1FSlot, 1);
        Field<std::uint32_t>(self, kDropdownList + kListBoxListeners[0]) =
            static_cast<std::uint32_t>(self + kDropdownListCallback);
        CallSlot(VirtualBase(self, kDropdownListVbPtr), kSetFlag1FSlot, 0);
        Field<std::uint32_t>(self, kDropdownArrow + kButtonListener) =
            static_cast<std::uint32_t>(self + kDropdownArrowCallback);
        AddChild(self, VirtualBase(self, kDropdownFieldVbPtr));
        AddChild(self, VirtualBase(self, kDropdownArrowVbPtr));
    } __finally {
        if (AbnormalTermination()) {
            const int reached = state;
            if (reached >= kDropList) {
                Destroy(kListBoxDestroy, self + kDropdownList);
            }
            if (reached >= kDropArrow) {
                Destroy(kImageButtonDestroy, self + kDropdownArrow);
            }
            if (reached >= kDropField) {
                Destroy(kEditDestroy, self + kDropdownField);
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
