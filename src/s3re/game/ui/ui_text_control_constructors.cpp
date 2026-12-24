// Constructors of CStaticSurface, CEditControl, CTextView, CListBox and
// CDropdown and ~CStaticSurface (Dirk\control.cpp, wip/control-r11). All
// thiscall, EAX = this. Layouts in re/ui_classes.md. All real C++ classes:
// the compiler builds and unwinds their bases and members, in the original's
// order (its states and actions: each frame handler's FuncInfo).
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
//   CScreenElement::GetLineHeight(5); text rect top +0x3f4 = top + 4, bottom +0x3fc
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
//   as CScreenElement::GetLineHeight computes it, inlined (the control surface's DC,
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

#include "game/ui/dropdown_methods.h"
#include "game/ui/list_box_methods.h"
#include "game/ui/text_view_methods.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/wstring.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/text_by_id.h"
#include "game/ui/ui_dialog_gdi.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <ddraw.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
void __fastcall DirectX_CSimpleSurface_SetDirectDraw(s3re::game::framework::CSimpleSurface* self, void*, s3re::game::framework::CDirectDraw* owner);  // 0x5bf2b0
}  // namespace s3re::game
namespace s3re::game::framework {
struct CSurface;
}  // namespace s3re::game::framework
namespace s3re::game::ui {
struct CScreenElement;
}  // namespace s3re::game::ui

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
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
// ui/screen_element.cpp
framework::CSurface* __cdecl Dialog_Surface();
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void*);
// ui/ui_control_constructors.cpp
// ui/ui_group_members.cpp
// ui/ui_text_control_constructors.cpp
// ui/ui_text_view_layout.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*
using msvc6::String;

constexpr std::uintptr_t kNarrowToWide = 0x0060b840;           // fastcall (ECX = wide string out, EDX = text)
S3RE_CODE_CONSTANT std::uintptr_t kSetDirectDraw = S3RE_CODE(0x005bf2b0, DirectX_CSimpleSurface_SetDirectDraw);          // DirectX::CSimpleSurface::SetDirectDraw (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory (ours)

constexpr LONG kSideButtonWidth = 12;             // the scroll bars' and the arrow's width
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// 32-bit wrapping arithmetic on coordinates (as the original's registers).
LONG Plus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
LONG Minus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

// Where a text view or list box has its scroll bar and a dropdown its arrow.
Place ScrollBarPlace(const RECT& rect) {
    return {{Minus(rect.right, kSideButtonWidth), rect.top, rect.right, rect.bottom}};
}

// The dialog surface's DirectDraw object (its owner at +0x0c, read through
// the folded getter 0x601270 the original calls).
framework::CDirectDraw* __fastcall CSimpleSurface_GetOwner(const framework::CSimpleSurface* self, void*) {
    return self->owner;
}
S3RE_FOLDED(0x00601270, Lobby_MemoryBlock_Size, CSimpleSurface_GetOwner);

framework::CDirectDraw* DialogDirectDraw() {
    return S3RE_CALL(0x00601270, CSimpleSurface_GetOwner)(S3RE_CALL(ui::gdi::kDialogSurface, Dialog_Surface)(), nullptr);
}

// The control surface's DirectDraw object as the game drawer (dynamic_cast).
framework::CGameDrawer* GameDrawer() {
    return msvc6::DynamicCast<framework::CGameDrawer>(DialogDirectDraw(), type_descriptor::kCDirectDraw, type_descriptor::kCGameDrawer);
}

// CStaticSurface's.
constexpr std::uint32_t kOffscreenSurfaceBytes = sizeof(framework::COffscreenSurface);  // 0x50
constexpr std::uint32_t kLineLpSurface = 0x844;
constexpr std::uint32_t kBltColorFill = 0x400;  // DDBLT_COLORFILL
constexpr std::uint32_t kBltFxBytes = sizeof(DDBLTFX);  // 100

// CEditControl's.
constexpr std::uint32_t kNone = 0xffffffffu;

// CTextView's.
constexpr std::uint32_t kWrappedFormat = 0x2810;   // DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kSingleLineFormat = 0x810;  // DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kTextViewLineFont = 5;     // GetLineHeight's argument
constexpr LONG kTextInset = 4;

// CListBox's.
constexpr std::int32_t kNoSelection = -1;
constexpr std::uint32_t kFixedRangeFlag = 1;
constexpr std::uint32_t kNoScrollBarFlag = 2;
constexpr std::uint32_t kDisabledFlag = 4;
constexpr std::uint32_t kListBoxFont = 2;          // Dialog::Font(2), iFontTypeListBox
constexpr std::uint32_t kLineSelectFont = 0x933;
constexpr std::uint32_t kLineTextMetrics = 0x934;

// CDropdown's.
constexpr LONG kFieldArrowGap = 14;
constexpr std::uint32_t kArrowImage = 0x20009;
constexpr LONG kListLeftInset = 4;
constexpr LONG kListTopGap = 2;
constexpr LONG kListRightInset = 10;
constexpr LONG kListHeight = 40;
constexpr std::uint32_t kListFlags = kNoScrollBarFlag;

}  // namespace

ui::CStaticSurface::CStaticSurface(const RECT* place) : CStaticControl(place), surface(nullptr) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticSurface);
    if (void* const block = msvc6::GameOperatorNew(kOffscreenSurfaceBytes); block != nullptr) {
        framework::COffscreenSurface* made = nullptr;
        framework::UndoOnUnwind([&] { made = static_cast<framework::COffscreenSurface*>(block)->Construct(); },
                                [&] { msvc6::GameOperatorDelete(block); });
        surface = made;
    }
    if (surface == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpSurface, texts::kDialogFile, kLineLpSurface);
    }
    framework::CDirectDraw* const directDraw = DialogDirectDraw();
    S3RE_CALL(kSetDirectDraw, DirectX_CSimpleSurface_SetDirectDraw)(surface, nullptr, directDraw);
    surface->Create(static_cast<std::uint32_t>(Minus(place->right, place->left)),
                    static_cast<std::uint32_t>(Minus(place->bottom, place->top)));
    framework::COffscreenSurface* const added = surface;
    GameDrawer()->AddSurface(added);
    // Only dwSize and dwFillColor of the DDBLTFX are written (the rest
    // is the original's stack; ours zero).
    std::uint8_t fx[kBltFxBytes] = {};
    const std::uint32_t size = kBltFxBytes;
    std::memcpy(fx, &size, 4);
    surface->DDBlt(0, 0, 0, kBltColorFill, fx);
}

// Purpose: Builds a static control that shows an off-screen surface of its
// own size (probably a map preview in the menus), cleared to colour 0 and
// registered with the game drawer (so it is restored with the others).
s3re::game::ui::CStaticSurface* __fastcall CStaticSurface_Construct(ui::CStaticSurface* control, void*, const RECT* rect) {
    return ::new (control) ui::CStaticSurface(rect);
}

ui::CStaticSurface::~CStaticSurface() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticSurface);
    delete surface;
    framework::COffscreenSurface* const stale = surface;  // read before the cast, as compiled
    GameDrawer()->RemoveSurface(stale);
    surface = nullptr;
}

// Purpose: Destroys a surface control: frees its off-screen surface and
// takes it off the game drawer's list.
void __fastcall CStaticSurface_Destroy(ui::CStaticSurface* control, void*) {
    control->CStaticSurface::~CStaticSurface();
}

// The cursor stands behind the start text; no length limit.
ui::CEditControl::CEditControl(RECT place, const String* startText)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCEditControl), &place), CControl(place) {
    S3RE_PART_FUNCTION(CEditControl_ConstructPart, 32);
    S3RE_ORIGINAL_VTABLE(this, kCEditControl);
    S3RE_ORIGINAL_VTABLE(Element(), kCEditControl_element);
    change_functor = nullptr;
    reject_functor = nullptr;
    unk40 = kNone;
    cursor_keys = 1;
    ascii_only = 0;
    any_character = 0;
    password = 0;
    clear_on_delete = 0;
    S3RE_CALL(kNarrowToWide, NarrowToWideString)(&text, startText);
    first_visible = 0;
    cursor = startText->len;
    max_length = kNone;
}

extern "C" ui::CEditControl* __fastcall CEditControl_ConstructPart(ui::CEditControl* self, S3RE_PART_EDX(void* edx) RECT place,
                                                                   const String* startText,
                                                                   std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a one-line text field (the player name and chat inputs):
// a wide-character copy of the start text, the cursor behind it, no
// length limit.
s3re::game::ui::CEditControl* __fastcall CEditControl_Construct(ui::CEditControl* control, void*, RECT rect, String text,
                                                 std::uint32_t mostDerived) {
    framework::UndoOnUnwind([&] { CEditControl_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, &text, mostDerived); },
                            [&] { text.Destroy(); });  // state 0
    // The argument's inlined destructor, in state 3 (a throwing operator
    // delete frees it once more through _Tidy_free; the control stays built).
    framework::UndoOnUnwind(
        [&] {
            msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
            msvc6::detail::TidyFreeReturningEax(&text);
        },
        [&] { text.TidyFree(); });
    return control;
}

ui::CTextView::CTextView(const RECT* place, std::uint32_t flags)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCTextView_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCTextView))),
      CGroupControl(*place),
      scroll_listener(nullptr),
      background_colour(0),
      scroll_bar(ScrollBarPlace(*place), 0),
      scroll_callback(this, S3RE_CALL(0x00421260, CTextView_OnScrollBarMoved)),
      first_line(0),
      visible_lines(0),
      line_count(0),
      line_height(0),
      max_lines(kNone),
      word_wrap(static_cast<std::uint8_t>(~flags & 1)) {
    S3RE_PART_FUNCTION(CTextView_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCTextView_group);
    S3RE_ORIGINAL_VTABLE(this, kCTextView);
    S3RE_ORIGINAL_VTABLE(Element(), kCTextView_element);
    EmptyString(text, kCompleteObjectAllocator);
    framework::UndoOnUnwind(
        [&] {
            format = word_wrap != 0 ? kWrappedFormat : kSingleLineFormat;
            scroll_bar.scroll_functor = &scroll_callback;
            line_height = GetLineHeight(kTextViewLineFont);
            client.top = Plus(place->top, kTextInset);
            client.bottom = Minus(place->bottom, kTextInset);
            visible_lines = Minus(Minus(client.bottom, client.top), 1) / line_height;
            scroll_bar.SetRange(first_line, line_count, visible_lines);
            UpdateLayout();
            scroll_bar.Element()->SetFlag1F(1);
        },
        [&] { text.Destroy(); });
}

extern "C" ui::CTextView* __fastcall CTextView_ConstructPart(ui::CTextView* self, S3RE_PART_EDX(void* edx) const RECT* place,
                                                             std::uint32_t flags,
                                                             std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a multi-line text display with a scroll bar (the lobby
// chat, mission texts), empty; word wrap unless flags bit 0 is set.
s3re::game::ui::CTextView* __fastcall CTextView_Construct(ui::CTextView* control, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return WithAllocatorByte(control, mostDerived,
                                 [&] { CTextView_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, flags, mostDerived); });
    });
}

ui::CListBox::CListBox(RECT place, std::uint32_t flags)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCListBox_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCListBox))),
      CGroupControl(place),
      listener(nullptr),
      scroll_listener(nullptr),
      background_colour(0),
      scroll_bar(ScrollBarPlace(place), 0),
      scroll_callback(this, S3RE_CALL(0x0041f6b0, CListBox_OnScrollBarMoved)),
      fixed_range(static_cast<std::uint8_t>(flags & kFixedRangeFlag)),
      scroll_bar_allowed(static_cast<std::uint8_t>((flags & kNoScrollBarFlag) == 0)),
      line_height(0),
      text_height(0),
      range(0),
      first_visible(0),
      visible(0),
      selection(kNoSelection),
      max_items(kNone) {
    S3RE_PART_FUNCTION(CListBox_ConstructPart, 32);
    using namespace ui::gdi;  // NOLINT
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCListBox_group);
    S3RE_ORIGINAL_VTABLE(this, kCListBox);
    S3RE_ORIGINAL_VTABLE(Element(), kCListBox_element);
    disabled = static_cast<std::uint8_t>((flags & kDisabledFlag) != 0);
    scroll_bar.scroll_functor = &scroll_callback;
    scroll_bar.Element()->SetFlag1F(1);

    // CScreenElement::GetLineHeight's code, inlined.
    HDC dc = nullptr;
    SurfaceGetDC(S3RE_CALL(kDialogSurface, Dialog_Surface)(), &dc);
    if (g_importSelectObject.get()(dc, Font(kListBoxFont)) == nullptr) {
        ThrowVerify(texts::kSelectListBoxFont, kLineSelectFont, 0);
    }
    TEXTMETRICA metrics;
    if (g_importGetTextMetricsA.get()(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineTextMetrics, 0);
    }
    text_height = static_cast<std::uint32_t>(metrics.tmDescent + metrics.tmAscent);
    line_height = static_cast<std::uint32_t>(metrics.tmExternalLeading) + text_height;
    SurfaceReleaseDC(S3RE_CALL(kDialogSurface, Dialog_Surface)(), dc);

    text_rect.bottom = Minus(place.bottom, kTextInset);
    text_rect.top = Plus(place.top, kTextInset);
    visible = Minus(Minus(text_rect.bottom, text_rect.top), 1) / static_cast<std::int32_t>(line_height);
    scroll_bar.SetRange(first_visible, range, visible);
    UpdateLayout();
}

extern "C" ui::CListBox* __fastcall CListBox_ConstructPart(ui::CListBox* self, S3RE_PART_EDX(void* edx) RECT place,
                                                           std::uint32_t flags,
                                                           std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a list box (selectable lines of text with a scroll bar),
// empty; its line height is the list box font's.
s3re::game::ui::CListBox* __fastcall CListBox_Construct(ui::CListBox* control, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CListBox_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, flags, mostDerived);
    });
}

CDropdown::CDropdown(const RECT* place)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCDropdown_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCDropdown))),
      CGroupControl(*place),
      listener(nullptr),
      edit(RECT{place->left, place->top, Minus(place->right, kFieldArrowGap), place->bottom}, &kNoCaption),
      arrow(ScrollBarPlace(*place), 0, kArrowImage, 0, 1, kNoFrame),
      list(RECT{Minus(place->left, kListLeftInset), Plus(place->bottom, kListTopGap),
                Minus(place->right, kListRightInset), Plus(place->bottom, kListHeight)},
           kListFlags),
      arrow_callback(this, S3RE_CALL(0x00422590, CDropdown_OnArrowClicked)),
      list_callback(this, S3RE_CALL(0x00422670, CDropdown_OnListSelect)),
      open(0),
      list_height(0) {
    S3RE_PART_FUNCTION(CDropdown_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCDropdown_group);
    S3RE_ORIGINAL_VTABLE(this, kCDropdown);
    S3RE_ORIGINAL_VTABLE(Element(), kCDropdown_element);
    only_inside = 0;
    flag1f = 1;
    edit.SetEnabled(0);
    edit.Element()->SetFlag1F(1);
    list.listener = &list_callback;
    list.Element()->SetFlag1F(0);
    arrow.click_functor = &arrow_callback;
    CScreenGroup::AddChild(edit.Element());
    CScreenGroup::AddChild(arrow.Element());
}

extern "C" CDropdown* __fastcall CDropdown_ConstructPart(CDropdown* self, S3RE_PART_EDX(void* edx) const RECT* place,
                                                         std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a drop-down list (a read-only field, an arrow button and
// a list box that opens below the field), empty.
s3re::game::CDropdown* __fastcall CDropdown_Construct(CDropdown* control, void*, const RECT* rect,
                                              std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CDropdown_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, mostDerived);
    });
}

using StaticSurfaceConstructFn = decltype(&CStaticSurface_Construct);
S3RE_HOOK(0x0041dd60, CStaticSurface_Construct, StaticSurfaceConstructFn, Original_CStaticSurface_Construct,
          CStaticSurface_Construct);
S3RE_HOOK(0x0041dea0, CStaticSurface_Destroy, decltype(&CStaticSurface_Destroy), Original_CStaticSurface_Destroy,
          CStaticSurface_Destroy);
using EditConstructFn = decltype(&CEditControl_Construct);
S3RE_HOOK(0x00418820, CEditControl_Construct, EditConstructFn, Original_CEditControl_Construct,
          CEditControl_Construct);
using TextViewConstructFn = decltype(&CTextView_Construct);
S3RE_HOOK(0x00420510, CTextView_Construct, TextViewConstructFn, Original_CTextView_Construct, CTextView_Construct);
using ListBoxConstructFn = decltype(&CListBox_Construct);
S3RE_HOOK(0x0041ea20, CListBox_Construct, ListBoxConstructFn, Original_CListBox_Construct, CListBox_Construct);
using DropdownConstructFn = decltype(&CDropdown_Construct);
S3RE_HOOK(0x00421c90, CDropdown_Construct, DropdownConstructFn, Original_CDropdown_Construct, CDropdown_Construct);

}  // namespace s3re::game
