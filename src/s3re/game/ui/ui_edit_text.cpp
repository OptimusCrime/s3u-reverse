// The edit control's keyboard handling (Dirk\dialog.cpp, wip/dialog-r10).
// The text is a std::wstring (msvc6/wstring.h). VERIFY checks and DC
// helpers: ui_dialog_gdi.h.
//
// CEditControl::OnKeyDown (0x00418fe0; vtable slot 17, message type 1; this
//   = the element part, the control's fields before it, the control at
//   this - 0x70): (message by value: type byte, key byte at +4) ret 14h.
//   By the key (signed byte): VK_END (0x23) and VK_HOME (0x24) put the
//   cursor (this - 0x10) at the end (text length) / start, VK_LEFT (0x25)
//   one back (not below 0), VK_RIGHT (0x27) one on (not past the end,
//   unsigned), all four only when cursor keys are on (byte this - 0x2c).
//   VK_DELETE (0x2e), unless disabled (byte this - 0x64): with the "clear on
//   delete" byte (this - 0x28) the cursor goes to 0 and the text becomes
//   L"" (0x7a8248: assign(s, wcslen) inlined: _Grow(n, true), the copy loop
//   0x418fb0, _Eos); otherwise, with the cursor before the end, the
//   character at the cursor is removed (tail = substr(cursor + 1), head =
//   substr(0, cursor), text = head + tail; the temporaries' destructors
//   inlined; their allocator byte is the message's type byte, the head lies
//   in the message's stack slot). After a change the change functor (this -
//   0x38, if any) slot 0 with the element. Every handled key (and a delete
//   that removes nothing) ends with ScrollToCursor 0x419630 (this - 0x70)
//   and the element's Invalidate: AL = 1 over Invalidate's EAX. Other keys:
//   AL = 0 over (key - 0x23).
// CEditControl::OnChar (0x00419280; slot 19, message type 3; this as in
//   OnKeyDown): (message by value; the character is the dword at +6, of
//   which the CRT reads the low word) ret 14h. Disabled: nothing but the
//   refresh below (AL = 0). A printable character (iswctype 0x61fe44 with
//   0x157, and not with _CONTROL 0x20): with the "ASCII only" byte (this -
//   0x2b) a non-ASCII one (iswascii 0x61fe38) is rejected; without the "any
//   character" byte (this - 0x2a) a non-ASCII one is rejected unless
//   MB_CUR_MAX (0x7a5808) is 1; a rejected one goes to CEditControl::
//   NotifyRejectedChar 0x41a570 (this - 0x70), AL = 0. Accepted (AL = 1):
//   below the maximum length (this - 8, unsigned) it is inserted at the
//   cursor (head + character + tail; temporaries destroyed with _Tidy(true);
//   their allocator byte 1) and the cursor moves on. Backspace (the byte at
//   +4 is 8) with the cursor after the start (signed): the character before
//   it is removed (temporaries destroyed inline; allocator bytes 0) and the
//   cursor moves back (AL = 1); at the start nothing (AL = 0, no functor).
//   After an accepted character (inserted or not) or a removal: the change
//   functor. Then ScrollToCursor and Invalidate; AL over Invalidate's EAX.
//   Any other character: AL = 0 over the last iswctype's result, nothing
//   else.
// CEditControl::ScrollToCursor (0x00419630; this = the control): the dialog
//   surface's DC (DirectX::CSurface::DDGetDC 0x419ae0 until it returns 0),
//   Dialog font 1 (VERIFY line 0x528; that message's allocator byte is 1),
//   then the first visible character (+0x5c): after the cursor (+0x60,
//   signed) it goes to max(cursor - 3, 0); with an empty text (+0x54) to 0.
//   Otherwise, repeatedly: the visible part (substr(first) of the text
//   +0x4c, narrowed by WideToNarrowString 0x60b6a0 and copied), how many of
//   its characters fit the element's width (GetTextExtentExPointA, line
//   0x539; 0 for an empty part); while |cursor - first| (signed) is more
//   than that, first moves 3 towards the cursor (not past it, not below 0).
//   The temporaries are destroyed as in the original (the wide one inline);
//   should the VERIFY throw, the live ones are destroyed while unwinding
//   (as the original's unwind actions probably do: its unwind table was not
//   decoded). Then ReleaseDC (inlined, on a
//   second Dialog::Surface()). EAX = CheckResult's.
// CEditControl::Draw (0x00419b80; slot 10; this as in OnKeyDown): (surface,
//   const RECT* area, b) ret 0Ch: the visible text = substr(first visible)
//   of the text (allocator byte: the low byte of `area`), as a narrow string
//   (allocator: the low byte of `surface`): WideToNarrowString, or for a
//   password field (byte this - 0x29) as many '*' (assign(n, '*'), through a
//   temporary). CControl::Draw 0x4187d0 (this - 0x34) with the arguments;
//   GetClippedDC(surface, *area) of the element (vbptr this - 0x6c); Dialog
//   font 1 (VERIFY 0x56b), colour 1 (0x56c), TRANSPARENT (0x56f), DrawTextA
//   of the narrow text in `area` with DT_VCENTER | DT_SINGLELINE. With the
//   focus (the element's byte +0x1c): the width of the first cursor - first
//   characters (a substr of them; GetTextExtentPoint32A with that count,
//   0x577), the dialog pen (Dialog::Pen 0x416c50, "hPen != NULL" 0x57a;
//   SelectObject 0x57b), the cursor line from (left + cx + 2, top) to
//   (left + cx + 2, bottom) (MoveToEx 0x57e, LineTo 0x581; that message is
//   string("", allocator 0xff)). All other messages' allocator byte is the
//   low byte of `area`. Then CScreenElement::ReleaseDC, ~string of the
//   narrow text, _Tidy(true) of the wide one (EAX = its leftover EAX). The
//   two texts are destroyed while unwinding should a VERIFY throw.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/ui_dialog_gdi.h"
#include "msvc6/string.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/wstring.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AssignRepeat(String* self, void*, std::uint32_t n, std::uint32_t c);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
// msvc6/wstring.cpp
WString* __cdecl WString_Concat(WString* result, const WString* left, const WString* right);
WString* __fastcall WString_AssignRepeat(WString* self, void*, std::uint32_t n, std::uint32_t ch);
WString* __fastcall WString_AssignSubstr(WString* self, void*, const WString* x, std::uint32_t pos, std::uint32_t n);
bool __fastcall WString_Grow(WString* self, void*, std::uint32_t n, std::uint32_t trim);
void __fastcall WString_Tidy(WString* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall UI_CopyWords_418fb0(std::uint16_t* to, const std::uint16_t* from, std::uint32_t count);
std::uint32_t __fastcall std_wstring_Eos(void* self, void*, std::uint32_t n);
// framework/wide_strings.cpp
msvc6::String* __fastcall WideToNarrowString(msvc6::String* result, const msvc6::WString* source);
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Pen();
std::uint32_t __cdecl Dialog_Surface();
// ui/ui_control_members.cpp
std::uint32_t __fastcall CControl_Draw(std::uintptr_t self, void*, std::uint32_t surface, std::uint32_t a,
                                       std::uint32_t b);
// ui/ui_dialog_setters.cpp
std::int32_t __fastcall DirectX_CSurface_DDGetDC(std::uintptr_t self, void*, std::uint32_t dcOut);
std::uint32_t __fastcall CEditControl_NotifyRejectedChar(std::uintptr_t self, void*);
// ui/ui_edit_text.cpp
std::int32_t __fastcall CEditControl_ScrollToCursor(std::uintptr_t self, void*);

namespace {

using msvc6::WString;

constexpr std::uintptr_t kScrollToCursor = 0x00419630;  // CEditControl::ScrollToCursor
constexpr std::uintptr_t kWideTidy = 0x004286d0;        // std::wstring::_Tidy (ours)
constexpr std::uintptr_t kWideAssignSubstr = 0x00428400;  // std::wstring::assign(x, pos, n) (ours)
constexpr std::uintptr_t kWideConcat = 0x00429600;      // operator+(wstring, wstring) (ours)
constexpr std::uintptr_t kWideGrow = 0x004288a0;        // std::wstring::_Grow (ours)
constexpr std::uintptr_t kWideEos = 0x00428880;         // std::wstring::_Eos (ours)
constexpr std::uintptr_t kCopyWords = 0x00418fb0;       // UI_CopyWords (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;  // the game's operator delete
constexpr std::uintptr_t kWideAssignRepeat = 0x00428610;  // std::wstring::assign(n, c) (ours)
constexpr std::uintptr_t kIswctype = 0x0061fe44;        // the CRT's iswctype
constexpr std::uintptr_t kIswascii = 0x0061fe38;        // the CRT's iswascii
constexpr std::uintptr_t kNotifyRejected = 0x0041a570;  // CEditControl::NotifyRejectedChar (ours)

using OperatorDeleteFn = void(__cdecl*)(void* block);
using FunctorFn = void(__fastcall*)(std::uint32_t self, void* edx, std::uintptr_t element);
using InvalidateFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

// The edit control's fields, relative to its element part's `this`.
namespace ed {
constexpr std::int32_t kControl = -0x70;     // the control (ScrollToCursor's this)
constexpr std::int32_t kVbPtr = -0x6c;
constexpr std::int32_t kDisabled = -0x64;    // byte (CControl::disabled)
constexpr std::int32_t kOnChange = -0x38;    // functor, 0 = none
constexpr std::int32_t kCursorKeys = -0x2c;  // byte: the cursor keys move the cursor
constexpr std::int32_t kClearOnDelete = -0x28;  // byte: Delete clears the whole text
constexpr std::int32_t kText = -0x24;        // std::wstring
constexpr std::int32_t kCursor = -0x10;
constexpr std::int32_t kAsciiOnly = -0x2b;     // byte: only ASCII characters
constexpr std::int32_t kAnyCharacter = -0x2a;  // byte: non-ASCII characters too
constexpr std::int32_t kMaxLength = -0x8;
}  // namespace ed

constexpr std::uint32_t kPrintable = 0x157;  // iswctype: _UPPER | _LOWER | _DIGIT | _PUNCT | _BLANK | _ALPHA
constexpr std::uint32_t kControlClass = 0x20;  // iswctype: _CONTROL
constexpr std::uint8_t kBackspace = 8;
constexpr std::int32_t kSingleByteLocale = 1;  // MB_CUR_MAX

using CtypeFn = std::int32_t(__cdecl*)(std::uint32_t c, std::uint32_t mask);
using IsAsciiFn = std::int32_t(__cdecl*)(std::uint32_t c);

constexpr std::int32_t kKeyEnd = 0x23;
constexpr std::int32_t kKeyHome = 0x24;
constexpr std::int32_t kKeyLeft = 0x25;
constexpr std::int32_t kKeyRight = 0x27;
constexpr std::int32_t kKeyDelete = 0x2e;

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: fields before a virtual base, see the header
    return *reinterpret_cast<T*>(self + offset);
}

std::uintptr_t Element(std::uintptr_t self) {
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self + ed::kVbPtr);
    return self + ed::kVbPtr + vbtable[1];
}

// A temporary wstring's destructor as inlined: release the buffer (count
// byte before it: 0 or 0xff frees the block, otherwise one reference less),
// then zero the fields.
void DestroyInline(WString* s) {
    if (s->ptr != nullptr) {
        auto* count = reinterpret_cast<std::uint8_t*>(s->ptr) - 1;
        if (*count != 0 && *count != 0xff) {
            --*count;
        } else {
            S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete,
                         OperatorDeleteFn)(reinterpret_cast<std::uint8_t*>(s->ptr) - 2);
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// 0x419065..0x419099: the text = L"" (assign(s, wcslen(s)) inlined).
void ClearText(WString* text) {
    const std::uint16_t* empty = g_setupWideText.get();
    std::uint32_t n = 0;
    while (empty[n] != 0) {  // (wcslen 0x61fe1b)
        ++n;
    }
    if (S3RE_CALL(kWideGrow, msvc6::WString_Grow)(text, nullptr, n, 1)) {
        S3RE_CALL(kCopyWords, UI_CopyWords_418fb0)(text->ptr, empty, n);
        S3RE_CALL(kWideEos, std_wstring_Eos)(text, nullptr, n);
    }
}

// 0x4190e5..0x419202: removes the character at the cursor (head + tail).
// `head` is the message's stack slot in the original.
void RemoveAtCursor(WString* text, std::uint32_t cursor, std::uint8_t allocator, WString* head) {
    WString tail;
    tail.allocator = allocator;
    S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(&tail, nullptr, 0);
    S3RE_CALL(kWideAssignSubstr, msvc6::WString_AssignSubstr)(&tail, nullptr, text, cursor + 1, 0xffffffffu);
    head->allocator = allocator;
    S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(head, nullptr, 0);
    S3RE_CALL(kWideAssignSubstr, msvc6::WString_AssignSubstr)(head, nullptr, text, 0, cursor);
    WString joined;
    WString* sum = S3RE_CALL(kWideConcat, msvc6::WString_Concat)(&joined, head, &tail);
    S3RE_CALL(kWideAssignSubstr, msvc6::WString_AssignSubstr)(text, nullptr, sum, 0, g_wstringNpos.get());
    DestroyInline(&joined);
    DestroyInline(head);
    DestroyInline(&tail);
}

void Tidy(WString* s, bool built) { S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(s, nullptr, built ? 1 : 0); }

void AssignSubstr(WString* s, const WString* x, std::uint32_t pos, std::uint32_t n) {
    S3RE_CALL(kWideAssignSubstr, msvc6::WString_AssignSubstr)(s, nullptr, x, pos, n);
}

WString* Concat(WString* result, const WString* left, const WString* right) {
    return S3RE_CALL(kWideConcat, msvc6::WString_Concat)(result, left, right);
}

// 0x41933f..0x419475: inserts `c` at the cursor.
void InsertAtCursor(WString* text, std::uint32_t& cursor, std::uint32_t c) {
    constexpr std::uint8_t kAllocator = 1;  // the "handled" byte's stack slot
    WString tail;
    tail.allocator = kAllocator;
    Tidy(&tail, false);
    AssignSubstr(&tail, text, cursor, 0xffffffffu);
    WString character;
    character.allocator = kAllocator;
    Tidy(&character, false);
    S3RE_CALL(kWideAssignRepeat, msvc6::WString_AssignRepeat)(&character, nullptr, 1, c);
    WString head;
    head.allocator = kAllocator;
    Tidy(&head, false);
    AssignSubstr(&head, text, 0, cursor);
    WString withCharacter;
    WString* first = Concat(&withCharacter, &head, &character);
    WString joined;
    WString* sum = Concat(&joined, first, &tail);
    AssignSubstr(text, sum, 0, g_wstringNpos.get());
    Tidy(&joined, true);
    Tidy(&withCharacter, true);
    Tidy(&head, true);
    Tidy(&character, true);
    Tidy(&tail, true);
    ++cursor;
}

// 0x41949b..0x4195c7: removes the character before the cursor.
void RemoveBeforeCursor(WString* text, std::uint32_t& cursor) {
    constexpr std::uint8_t kAllocator = 0;  // the "handled" byte's stack slot
    WString tail;
    tail.allocator = kAllocator;
    Tidy(&tail, false);
    AssignSubstr(&tail, text, cursor, 0xffffffffu);
    WString head;
    head.allocator = kAllocator;
    Tidy(&head, false);
    AssignSubstr(&head, text, 0, cursor - 1);
    WString joined;
    WString* sum = Concat(&joined, &head, &tail);
    AssignSubstr(text, sum, 0, g_wstringNpos.get());
    DestroyInline(&joined);
    DestroyInline(&head);
    DestroyInline(&tail);
    cursor = cursor - 1;
}

void NotifyChange(std::uintptr_t self) {
    if (const std::uint32_t functor = Field<std::uint32_t>(self, ed::kOnChange); functor != 0) {
        const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(functor);
        reinterpret_cast<FunctorFn>(vtable[0])(functor, nullptr, Element(self));
    }
}

// ScrollToCursor and Invalidate; Invalidate's EAX.
std::uint32_t Refresh(std::uintptr_t self) {
    S3RE_CALL(kScrollToCursor, CEditControl_ScrollToCursor)(self + ed::kControl, nullptr);
    const std::uintptr_t element = Element(self);
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(element);
    return reinterpret_cast<InvalidateFn>(vtable[ui::element_slot::kInvalidate / 4])(element, nullptr);
}

constexpr std::uintptr_t kSurfaceDDGetDC = 0x00419ae0;  // DirectX::CSurface::DDGetDC (ours)
constexpr std::uintptr_t kWideToNarrow = 0x0060b6a0;    // WideToNarrowString (ours; ECX = result, EDX = wide)
constexpr std::uintptr_t kStringTidy = 0x00402170;      // std::string::_Tidy (ours)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(x, pos, n) (ours)
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase(pos, n) (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string (ours)


// ScrollToCursor's fields (from the control's start).
namespace sc {
constexpr std::int32_t kVbPtr = 0x04;
constexpr std::int32_t kText = 0x4c;  // std::wstring; its length at +0x54
constexpr std::int32_t kFirstVisible = 0x5c;
constexpr std::int32_t kCursor = 0x60;
}  // namespace sc

constexpr std::uintptr_t kControlDraw = 0x004187d0;     // CControl::Draw (ours)
constexpr std::uintptr_t kDialogPen = 0x00416c50;       // Dialog::Pen (ours)
constexpr std::uintptr_t kStringAssignRepeat = 0x0041f430;  // std::string::assign(n, c) (ours)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;    // string(x, pos, n, const allocator&) (ours)

using WideTidyResultFn = std::uint32_t(__fastcall*)(WString* self, void* edx, std::uint32_t built);

// CEditControl::Draw's fields (from the element part's `this`).
namespace edd {
constexpr std::int32_t kControl = -0x34;  // CControl::Draw's this
constexpr std::int32_t kPassword = -0x29;  // byte: shown as '*'
constexpr std::int32_t kFirstVisible = -0x14;
}  // namespace edd

constexpr std::uint32_t kLineDrawFont = 0x56b;
constexpr std::uint32_t kLineDrawColour = 0x56c;
constexpr std::uint32_t kLineDrawBkMode = 0x56f;
constexpr std::uint32_t kLineCursorExtent = 0x577;
constexpr std::uint32_t kLinePen = 0x57a;
constexpr std::uint32_t kLineSelectPen = 0x57b;
constexpr std::uint32_t kLineMoveTo = 0x57e;
constexpr std::uint32_t kLineLineTo = 0x581;
constexpr std::uint8_t kLineToAllocator = 0xff;  // string("", -1): the allocator byte of -1
constexpr std::uint32_t kPasswordChar = '*';
constexpr std::uint32_t kEditFormat = 0x24;      // DT_VCENTER | DT_SINGLELINE
constexpr std::int32_t kCursorGap = 2;           // the cursor line is this far right of the text before it

void DestroyWide(WString* s) { S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(s, nullptr, 1); }

constexpr std::uint32_t kEditFont = 1;
constexpr std::uint32_t kLineEditFont = 0x528;
constexpr std::uint32_t kLineExtent = 0x539;
constexpr std::int32_t kScrollStep = 3;  // characters per step

// Destroys a live temporary if a VERIFY throws through ScrollToCursor (the
// original's unwind actions); disarmed once the temporary is destroyed.
template <typename T>
struct UnwindDestroy {
    T* object;
    void (*destroy)(T*);
    bool armed = true;
    ~UnwindDestroy() {
        if (armed) {
            destroy(object);
        }
    }
};

void DestroyNarrow(msvc6::String* s) { S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(s, nullptr); }

// How many characters of text[first..] fit the width (0x4197c8..0x41998d).
std::int32_t FittingChars(HDC dc, std::uintptr_t control, std::int32_t width, std::uint32_t first,
                          WString* visible, msvc6::String* draw) {
    S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(visible, nullptr, 0);
    AssignSubstr(visible, &Field<WString>(control, sc::kText), first, 0xffffffffu);
    msvc6::String narrow;
    msvc6::String* narrowed = S3RE_CALL(kWideToNarrow, WideToNarrowString)(&narrow, visible);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(draw, nullptr, 0);
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(draw, nullptr, narrowed, 0, 0xffffffffu);
    S3RE_CALL(kStringErase, msvc6::String_Erase)(&narrow, nullptr, 0, g_stringNpos.get());
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&narrow, nullptr, 1);
    if (draw->len == 0) {
        return 0;
    }
    std::int32_t fit = 0;
    SIZE size;
    if (g_importGetTextExtentExPointA.get()(dc, ui::gdi::Chars(*draw), static_cast<std::int32_t>(draw->len), width,
                                            &fit, nullptr, &size) == 0) {
        ui::gdi::ThrowVerify(texts::kGetTextExtentExPoint, kLineExtent, 0);
    }
    return fit;
}

}  // namespace

// Purpose: Scrolls the edit control's text so that the cursor is visible,
// in steps of three characters.
std::int32_t __fastcall CEditControl_ScrollToCursor(std::uintptr_t self, void*) {
    using namespace ui::gdi;
    HDC dc = nullptr;
    Surface* surface = reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)());
    while (S3RE_CALL(kSurfaceDDGetDC, DirectX_CSurface_DDGetDC)(reinterpret_cast<std::uintptr_t>(surface), nullptr,
                                                                reinterpret_cast<std::uint32_t>(&dc)) != 0) {
    }
    if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(Font(kEditFont))) == nullptr) {
        ThrowVerify(texts::kSelectEditFont, kLineEditFont, 1);
    }
    auto& first = Field<std::int32_t>(self, sc::kFirstVisible);
    const auto cursor = [self] { return Field<std::int32_t>(self, sc::kCursor); };
    if (first > cursor()) {
        const std::int32_t back = cursor() - kScrollStep;
        first = back < 0 ? 0 : back;
    }
    if (Field<WString>(self, sc::kText).len == 0) {
        first = 0;
    } else {
        // The element rect's width (the element less 4: the vbtable offset is
        // added to `this`, not to the vbptr).
        const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self + sc::kVbPtr);
        const std::uintptr_t elementLess4 = self + vbtable[1];
        bool again = true;
        while (again) {
            WString visible;
            visible.allocator = 0;
            UnwindDestroy<WString> visibleGuard{&visible, &DestroyInline};
            msvc6::String draw;
            draw.allocator = 0;
            UnwindDestroy<msvc6::String> drawGuard{&draw, &DestroyNarrow};
            const std::int32_t width = Field<std::int32_t>(elementLess4, 0x14) - Field<std::int32_t>(elementLess4, 0xc);
            const std::int32_t fit = FittingChars(dc, self, width, static_cast<std::uint32_t>(first), &visible, &draw);
            const std::int32_t at = cursor();
            std::int32_t distance = at - first;
            distance = distance < 0 ? -distance : distance;
            if (distance <= fit) {
                again = false;
            } else if (at > first) {
                first = at < first + kScrollStep ? at : first + kScrollStep;
            } else {
                const std::int32_t back = first - kScrollStep;
                first = back < 0 ? 0 : back;
            }
            S3RE_CALL(kStringErase, msvc6::String_Erase)(&draw, nullptr, 0, g_stringNpos.get());
            S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&draw, nullptr, 1);
            drawGuard.armed = false;
            DestroyInline(&visible);
            visibleGuard.armed = false;
        }
    }
    return SurfaceReleaseDC(reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()), dc);
}

// Purpose: Draws an edit control: its frame, the visible part of its text
// (as '*' for a password), and the cursor line while it has the focus.
std::uint32_t __fastcall CEditControl_Draw(std::uintptr_t self, void*, std::uint32_t surface, const RECT* area,
                                           std::uint32_t b) {
    using namespace ui::gdi;
    const auto areaByte = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(area));
    WString visible;
    visible.allocator = areaByte;
    S3RE_CALL(kWideTidy, msvc6::WString_Tidy)(&visible, nullptr, 0);
    UnwindDestroy<WString> visibleGuard{&visible, &DestroyWide};
    AssignSubstr(&visible, &Field<WString>(self, ed::kText), Field<std::uint32_t>(self, edd::kFirstVisible),
                 0xffffffffu);
    msvc6::String shown;
    shown.allocator = static_cast<std::uint8_t>(surface);
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&shown, nullptr, 0);
    UnwindDestroy<msvc6::String> shownGuard{&shown, &DestroyNarrow};
    msvc6::String source;
    if (Field<std::uint8_t>(self, edd::kPassword) == 0) {
        msvc6::String* narrowed = S3RE_CALL(kWideToNarrow, WideToNarrowString)(&source, &visible);
        S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(&shown, nullptr, narrowed, 0, g_stringNpos.get());
    } else {
        source.allocator = areaByte;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&source, nullptr, 0);
        S3RE_CALL(kStringAssignRepeat, msvc6::String_AssignRepeat)(&source, nullptr, visible.len, kPasswordChar);
        S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(&shown, nullptr, &source, 0, g_stringNpos.get());
    }
    S3RE_CALL(kStringErase, msvc6::String_Erase)(&source, nullptr, 0, g_stringNpos.get());
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&source, nullptr, 1);

    S3RE_CALL(kControlDraw, CControl_Draw)(self + edd::kControl, nullptr, surface,
                                           reinterpret_cast<std::uint32_t>(area), b);
    const std::uintptr_t element = Element(self);
    const HDC dc = GetClippedDC(element, surface, *area);
    if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(Font(kEditFont))) == nullptr) {
        ThrowVerify(texts::kSelectEditFont, kLineDrawFont, areaByte);
    }
    if (g_importSetTextColor.get()(dc, Color(kEditFont)) == kClrInvalid) {
        ThrowVerify(texts::kEditTextColor, kLineDrawColour, areaByte);
    }
    if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineDrawBkMode, areaByte);
    }
    g_importDrawTextA.get()(dc, Chars(shown), static_cast<std::int32_t>(shown.len), const_cast<RECT*>(area),
                            kEditFormat);

    if (reinterpret_cast<const ui::CScreenElement*>(element)->has_focus != 0) {
        const std::uint32_t before = Field<std::uint32_t>(self, ed::kCursor) - Field<std::uint32_t>(self, edd::kFirstVisible);
        msvc6::String head;
        S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr)(&head, nullptr, &shown, 0, before, &areaByte);
        SIZE extent;
        const std::uint32_t count = Field<std::uint32_t>(self, ed::kCursor) - Field<std::uint32_t>(self, edd::kFirstVisible);
        const int measured =
            g_importGetTextExtentPoint32A.get()(dc, Chars(head), static_cast<std::int32_t>(count), &extent);
        S3RE_CALL(kStringErase, msvc6::String_Erase)(&head, nullptr, 0, g_stringNpos.get());
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(&head, nullptr, 1);
        if (measured == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineCursorExtent, areaByte);
        }
        const std::uint32_t pen = S3RE_CALL(kDialogPen, Dialog_Pen)();
        if (pen == 0) {
            ThrowVerify(texts::kPenNotNull, kLinePen, areaByte);
        }
        if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(pen)) == nullptr) {
            ThrowVerify(texts::kSelectPen, kLineSelectPen, areaByte);
        }
        const auto x = static_cast<std::int32_t>(static_cast<std::uint32_t>(area->left) +
                                                 static_cast<std::uint32_t>(extent.cx) + kCursorGap);
        if (g_importMoveToEx.get()(dc, x, area->top, nullptr) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineMoveTo, areaByte);
        }
        if (g_importLineTo.get()(dc, x, area->bottom) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineLineTo, kLineToAllocator);
        }
    }
    ElementReleaseDC(element, surface, dc);
    DestroyNarrow(&shown);
    shownGuard.armed = false;
    visibleGuard.armed = false;
    return S3RE_CALL_AS(kWideTidy, msvc6::WString_Tidy, WideTidyResultFn)(&visible, nullptr, 1);
}

#pragma pack(push, 1)
struct KeyMessage {
    std::uint8_t type;  // 0x00
    std::uint8_t pad01[3];
    std::int8_t key;    // 0x04 the virtual key
    std::uint8_t pad05[3];
    std::uint32_t rest[3];
};
#pragma pack(pop)
static_assert(sizeof(KeyMessage) == 0x14);

// Purpose: Moves the edit control's cursor with End/Home/Left/Right and
// deletes the character under it (or the whole text) with Delete.
std::uint32_t __fastcall CEditControl_OnKeyDown(std::uintptr_t self, void*, KeyMessage message) {
    const std::int32_t key = message.key;
    auto& cursor = Field<std::uint32_t>(self, ed::kCursor);
    auto* text = &Field<WString>(self, ed::kText);
    const bool cursorKeys = Field<std::uint8_t>(self, ed::kCursorKeys) != 0;
    switch (key) {
    case kKeyEnd:
        if (cursorKeys) {
            cursor = text->len;
        }
        break;
    case kKeyHome:
        if (cursorKeys) {
            cursor = 0;
        }
        break;
    case kKeyLeft:
        if (cursorKeys) {
            const auto back = static_cast<std::int32_t>(cursor - 1);
            cursor = back < 0 ? 0 : static_cast<std::uint32_t>(back);
        }
        break;
    case kKeyRight:
        if (cursorKeys) {
            cursor = cursor + 1 < text->len ? cursor + 1 : text->len;
        }
        break;
    case kKeyDelete:
        if (Field<std::uint8_t>(self, ed::kDisabled) != 0) {
            break;
        }
        if (Field<std::uint8_t>(self, ed::kClearOnDelete) != 0) {
            cursor = 0;
            ClearText(text);
        } else if (cursor < text->len) {
            RemoveAtCursor(text, cursor, message.type, reinterpret_cast<WString*>(&message));
        } else {
            break;
        }
        NotifyChange(self);
        break;
    default:
        return static_cast<std::uint32_t>(key - kKeyEnd) & 0xffffff00u;
    }
    return (Refresh(self) & 0xffffff00u) | 1;
}

// Purpose: Types a character into the edit control at the cursor (if the
// control accepts it and there is room), or removes the one before the
// cursor on Backspace.
std::uint32_t __fastcall CEditControl_OnChar(std::uintptr_t self, void*, KeyMessage message) {
    std::uint8_t handled = 0;
    if (Field<std::uint8_t>(self, ed::kDisabled) == 0) {
        std::uint32_t c;
        std::memcpy(&c, reinterpret_cast<const std::uint8_t*>(&message) + 6, sizeof(c));
        auto& cursor = Field<std::uint32_t>(self, ed::kCursor);
        auto* text = &Field<WString>(self, ed::kText);
        const auto iswctype = reinterpret_cast<CtypeFn>(kIswctype);
        const auto iswascii = reinterpret_cast<IsAsciiFn>(kIswascii);
        std::int32_t last = iswctype(c, kPrintable);
        const bool printable = last != 0 && (last = iswctype(c, kControlClass)) == 0;
        if (printable) {
            bool accepted = true;
            if (Field<std::uint8_t>(self, ed::kAsciiOnly) != 0) {
                accepted = iswascii(c) != 0;
            } else if (Field<std::uint8_t>(self, ed::kAnyCharacter) == 0 && iswascii(c) == 0 &&
                       g_mbCurMax.get() != kSingleByteLocale) {
                accepted = false;
            }
            if (!accepted) {
                S3RE_CALL(kNotifyRejected, CEditControl_NotifyRejectedChar)(self + ed::kControl, nullptr);
            } else {
                handled = 1;
                if (text->len < Field<std::uint32_t>(self, ed::kMaxLength)) {
                    InsertAtCursor(text, cursor, c);
                }
                NotifyChange(self);
            }
        } else {
            if (static_cast<std::uint8_t>(message.key) != kBackspace) {
                return static_cast<std::uint32_t>(last) & 0xffffff00u;
            }
            if (static_cast<std::int32_t>(cursor) > 0) {
                RemoveBeforeCursor(text, cursor);
                handled = 1;
                NotifyChange(self);
            }
        }
    }
    return (Refresh(self) & 0xffffff00u) | handled;
}

using OnKeyDownFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, KeyMessage message);

using EditDrawFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface, const RECT* area,
                                              std::uint32_t b);
S3RE_HOOK(0x00419b80, CEditControl_Draw, EditDrawFn, Original_CEditControl_Draw, CEditControl_Draw);
using ScrollToCursorHookFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00419630, CEditControl_ScrollToCursor, ScrollToCursorHookFn, Original_CEditControl_ScrollToCursor,
          CEditControl_ScrollToCursor);
S3RE_HOOK(0x00419280, CEditControl_OnChar, OnKeyDownFn, Original_CEditControl_OnChar, CEditControl_OnChar);
S3RE_HOOK(0x00418fe0, CEditControl_OnKeyDown, OnKeyDownFn, Original_CEditControl_OnKeyDown,
          CEditControl_OnKeyDown);

}  // namespace s3re::game
