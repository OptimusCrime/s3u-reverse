// Filling the list controls: a list box's items, a dropdown's items and
// selection, a progress bar's value (Dirk\dialog.cpp, wip/dialog-r12). All
// thiscall; layouts in re/ui_classes.md. The item vector is a
// WCValOrderedVector<String> (16-byte MSVC 6 strings).
//
// CListBox::SetItems (0x0041f0f0): (const string vector&) ret 4: selection
//   (+0x418) = -1; unless the vector is the list's own (+0x420), the
//   vector's operator= inlined: resize(0) 0x40a580 (when it succeeds, a
//   length above 0 becomes 0), base_copy 0x40a380, the grow step (+0x18)
//   copied, length = the source's when the data pointer is set, else 0.
//   Then, with a maximum item count (+0x41c, -1: none), while the count
//   (+0x434, the vector's length) is above it (unsigned; the maximum
//   re-read): removeAt 0x429750 of index 0 (the inlined clamp gives length
//   - 1 when that is negative; an empty vector cannot exceed it). Unless
//   the fixed-range flag (+0x3f0) is set, the scroll range (+0x40c) = the
//   count; the scroll bar (+0xc0) SetRange 0x41e380(0, range, page
//   +0x414); UpdateLayout 0x41f550. EAX = UpdateLayout's.
// CListBox::AddItem (0x0041f250): (const string&, bool scrollTo) ret 8:
//   insertAt 0x4148a0(count, item); the new item's index is the old count.
//   Above the maximum (as above, tested once): the first item removed with
//   removeAt inlined (index 0, clamped as above; each later item assigned
//   one down (assign(x, 0, npos) 0x401d60; length, data and npos re-read),
//   the last destroyed (~string 0x401b60), length and filled count - 1;
//   an empty vector only calls the library's error hook) and the index one
//   less. The range as above; SetRange(position +0x410, range, page). When
//   asked and the index is outside [position, position + page) (signed;
//   the sum wraps): ScrollTo 0x420d60(max(0, index - min(page, 2))) (the
//   sign of the wrapped difference decides). UpdateLayout; EAX = its.
// CDropdown::SetSelection (0x00422120): (index) ret 4: the list box
//   (+0x1c8) SetSelection 0x41f3b0(index, 1); its selection (0x41f3a0) and
//   items (0x41f240); the edit field (+0xb8) SetText 0x418b40 with that
//   item (the vector's operator[] check inlined, "bare" variant with the
//   string vector's resize 0x40a580; list_view_access.h). EAX = SetText's.
// CDropdown::SetItems (0x004221d0): (const string vector&) ret 4: the list
//   box SetItems; +0x27c = this + 0x648 and +0x180 = this + 0x630 (the
//   drop list's rectangles, probably restored). With items: the list height
//   (+0x664) = Dialog::GetLineHeight 0x4168d0(element, 2) * count, the edit
//   field's text = item 0 (operator[] inlined as above, except that a
//   failed resize gives index 0 at once, as the bare variant does), the
//   list box SetSelection(0, 1); EAX = its. Without: the edit text = an
//   empty string (string("") 0x7a7868 built as CUpDown::UpdateText builds
//   its argument: _Tidy(false), a temporary, a copy, assigned), its
//   destructor (inlined, as 0x401b60), then the height = line height * 3;
//   EAX = GetLineHeight's.
// CProgressBar::SetProgress (0x00423160): (maximum, value) ret 8: +0x100 =
//   value, +0x104 = maximum, sprintf(buffer[1024], "%i", value) and the
//   label (+0xb4) CStaticText::SetText 0x41c810 with it by value (built as
//   CUpDown::UpdateText does, ui_updown.cpp). EAX = SetText's.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_list_selection.cpp
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using namespace ui::list_view;  // NOLINT: Field, Slot, CallAt, InlineIndex, the vector offsets
using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);  // WCValVector<String>::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorCopy = S3RE_CODE(0x0040a380, StringVector_BaseCopy);    // WCBareVectorBase<String>::base_copy (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorRemoveAt = S3RE_CODE(0x00429750, StringVector_RemoveAt);  // WCValOrderedVector<String>::removeAt (ours)
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;  // WCValOrderedVector<String>::insertAt (ours)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;    // std::string::assign(x, pos, n) (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;         // std::string::~string (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarSetRange = S3RE_CODE(0x0041e380, CVScrollBar_SetRange);     // CVScrollBar::SetRange (ours)
constexpr std::uintptr_t kListBoxUpdateLayout = 0x0041f550;   // CListBox::UpdateLayout (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxScrollTo = S3RE_CODE(0x00420d60, CTextView_ScrollTo);       // CTextView::ScrollTo (ours), folded with the list box's
constexpr std::uintptr_t kListBoxSetSelection = 0x0041f3b0;   // CListBox::SetSelection (ours)
constexpr std::uintptr_t kListBoxGetSelection = 0x0041f3a0;   // CListBox::GetSelection (ours)
constexpr std::uintptr_t kListBoxGetItems = 0x0041f240;       // CListBox::GetItems (ours)
S3RE_CODE_CONSTANT std::uintptr_t kListBoxSetItems = S3RE_CODE(0x0041f0f0, CListBox_SetItems);       // CListBox::SetItems (ours, below)
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);           // CEditControl::SetText (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGetLineHeight = S3RE_CODE(0x004168d0, Dialog_GetLineHeight);         // Dialog::GetLineHeight (ours)
constexpr std::uintptr_t kStaticTextSetText = 0x0041c810;     // CStaticText::SetText (ours; string by value)
constexpr std::uintptr_t kSprintf = 0x0061f27e;               // the CRT's sprintf

constexpr std::uint32_t kStringBytes = 16;
constexpr std::uint32_t kNoMaximum = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::int32_t kScrollMargin = 2;     // lines kept visible above an item scrolled to
constexpr std::uint32_t kLineHeightFont = 2;  // Dialog::GetLineHeight's font of the dropdown
constexpr std::uint32_t kEmptyListLines = 3;  // the drop list's height without items
constexpr std::size_t kTextBufferSize = 1024;

namespace list_box {
constexpr std::int32_t kScrollBar = 0xc0;
constexpr std::int32_t kFixedRange = 0x3f0;  // byte
constexpr std::int32_t kRange = 0x40c;
constexpr std::int32_t kPosition = 0x410;
constexpr std::int32_t kPage = 0x414;
constexpr std::int32_t kSelection = 0x418;
constexpr std::int32_t kMaxItems = 0x41c;
constexpr std::int32_t kItems = 0x420;      // WCValOrderedVector<String>
constexpr std::int32_t kItemCount = 0x434;  // its length
}  // namespace list_box

namespace vector_off {
constexpr std::int32_t kGrowStep = 0x18;
}  // namespace vector_off

namespace dropdown {
constexpr std::int32_t kEdit = 0xb8;
constexpr std::int32_t kListRectA = 0x180;  // pointer to kListRectAValue
constexpr std::int32_t kListRectB = 0x27c;  // pointer to kListRectBValue
constexpr std::int32_t kListBox = 0x1c8;
constexpr std::int32_t kListRectAValue = 0x630;
constexpr std::int32_t kListRectBValue = 0x648;
constexpr std::int32_t kListHeight = 0x664;
}  // namespace dropdown

namespace progress {
constexpr std::int32_t kLabel = 0xb4;
constexpr std::int32_t kValue = 0x100;
constexpr std::int32_t kMaximum = 0x104;
}  // namespace progress

using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);

std::uint32_t ItemCount(std::uintptr_t self) { return Field<std::uint32_t>(self, list_box::kItemCount); }

// removeAt's index 0 through the inlined clamp: length - 1 when that is
// negative (a length of 2^31 + 1 or more), else 0.
std::uint32_t FirstIndex(std::uint32_t length) {
    const auto last = static_cast<std::int32_t>(length - 1);
    return last < 0 ? static_cast<std::uint32_t>(last) : 0u;
}

// Unless the range is fixed, the range follows the item count; then the
// scroll bar's SetRange.
void UpdateRange(std::uintptr_t self, std::uint32_t position) {
    if (Field<std::uint8_t>(self, list_box::kFixedRange) == 0) {
        Field<std::uint32_t>(self, list_box::kRange) = ItemCount(self);
    }
    CallAt<Thiscall3>(kScrollBarSetRange)(self + list_box::kScrollBar, nullptr, position,
                                          Field<std::uint32_t>(self, list_box::kRange),
                                          Field<std::uint32_t>(self, list_box::kPage));
}

std::uint32_t UpdateLayout(std::uintptr_t self) {
    return reinterpret_cast<ui::CListBox*>(self)->UpdateLayout();
}

// The string vector's operator= (WCValOrderedVector<String>, inlined).
void AssignItems(std::uintptr_t vector, std::uintptr_t source) {
    if (CallAt(kStringVectorResize)(vector, nullptr, 0) != 0 && Field<std::uint32_t>(vector, off::kVectorLength) > 0) {
        Field<std::uint32_t>(vector, off::kVectorLength) = 0;
    }
    CallAt(kStringVectorCopy)(vector, nullptr, static_cast<std::uint32_t>(source));
    Field<std::uint32_t>(vector, vector_off::kGrowStep) = Field<std::uint32_t>(source, vector_off::kGrowStep);
    Field<std::uint32_t>(vector, off::kVectorLength) =
        Field<std::uint32_t>(vector, off::kVectorData) != 0 ? Field<std::uint32_t>(source, off::kVectorLength) : 0;
}

// removeAt(0), inlined in AddItem (0x41f290..0x41f304).
void RemoveFirstItem(std::uintptr_t vector) {
    auto& length = Field<std::uint32_t>(vector, off::kVectorLength);
    if (length == 0) {
        return;  // the library's error hook only
    }
    const auto first = static_cast<std::int32_t>(FirstIndex(length));
    for (std::int32_t i = first; i < static_cast<std::int32_t>(length - 1); ++i) {
        const std::uint32_t data = Field<std::uint32_t>(vector, off::kVectorData);
        const std::uint32_t at = data + static_cast<std::uint32_t>(i) * kStringBytes;
        (reinterpret_cast<msvc6::String*>(at))
            ->AssignSubstr(reinterpret_cast<const msvc6::String*>(at + kStringBytes), 0, msvc6::detail::Npos());
    }
    auto* last = reinterpret_cast<msvc6::String*>(Field<std::uint32_t>(vector, off::kVectorData) + (length - 1) * kStringBytes);
    reinterpret_cast<msvc6::String*>(last)->Destroy();
    --length;
    --Field<std::uint32_t>(vector, off::kVectorFilled);
}

// The string argument the original builds from a C string (as
// CUpDown::UpdateText): the result's _Tidy(false), string(text), a copy of
// it, the result assigned from the copy, the temporaries destroyed.
void BuildString(String* result, const char* text) {
    msvc6::String_Tidy(result, nullptr, 0);
    String temporary{};
    msvc6::String_AssignChars(&temporary, nullptr, text, msvc6::detail::Length(text));
    String copy{};
    msvc6::String_Tidy(&copy, nullptr, 0);
    msvc6::String_AssignSubstr(&copy, nullptr, &temporary, 0, 0xffffffffu);
    msvc6::String_AssignSubstr(result, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_TidyFree(&copy, nullptr);
    msvc6::String_TidyFree(&temporary, nullptr);
}

std::uintptr_t ItemAt(std::uintptr_t vector, std::uint32_t index) {
    return Field<std::uint32_t>(vector, off::kVectorData) + index * kStringBytes;
}

}  // namespace

using SetItemsFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t items);
using AddItemFn = std::uint32_t(__fastcall*)(ui::CListBox* self, void* edx, std::uintptr_t item, std::uint32_t scrollTo);
using Set1Fn = std::uint32_t(__fastcall*)(CDropdown* self, void* edx, std::uint32_t a);
using Set2Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

// Purpose: Replaces a list box's items (map lists, player lists), dropping
// the oldest beyond its maximum; clears the selection.
std::uint32_t __fastcall CListBox_SetItems(ui::CListBox* self, void*, std::uintptr_t items) {
    const std::uintptr_t vector = reinterpret_cast<std::uintptr_t>(self) + list_box::kItems;
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kSelection) = kNoSelection;
    if (vector != items) {
        AssignItems(vector, items);
    }
    if (Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kMaxItems) != kNoMaximum) {
        while (ItemCount(reinterpret_cast<std::uintptr_t>(self)) > Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kMaxItems)) {
            const std::uint32_t length = Field<std::uint32_t>(vector, off::kVectorLength);
            if (length != 0) {
                CallAt(kStringVectorRemoveAt)(vector, nullptr, FirstIndex(length));
            }
        }
    }
    UpdateRange(reinterpret_cast<std::uintptr_t>(self), 0);
    return UpdateLayout(reinterpret_cast<std::uintptr_t>(self));
}

// Purpose: Appends an item to a list box (chat lines, messages), dropping
// the oldest beyond its maximum, and optionally scrolls it into view.
std::uint32_t __fastcall CListBox_AddItem(ui::CListBox* self, void*, std::uintptr_t item, std::uint32_t scrollTo) {
    const std::uintptr_t vector = reinterpret_cast<std::uintptr_t>(self) + list_box::kItems;
    std::int32_t index = static_cast<std::int32_t>(ItemCount(reinterpret_cast<std::uintptr_t>(self)));
    S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
        reinterpret_cast<watcom::PtrVector*>(vector), nullptr, static_cast<std::uint32_t>(index),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uint32_t>(item)));
    const std::uint32_t maximum = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kMaxItems);
    if (maximum != kNoMaximum && ItemCount(reinterpret_cast<std::uintptr_t>(self)) > maximum) {
        RemoveFirstItem(vector);
        --index;
    }
    UpdateRange(reinterpret_cast<std::uintptr_t>(self), Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPosition));
    if (static_cast<std::uint8_t>(scrollTo) != 0) {
        const std::int32_t position = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPosition);
        const std::int32_t page = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPage);
        const auto end = static_cast<std::int32_t>(static_cast<std::uint32_t>(position) + static_cast<std::uint32_t>(page));
        if (index < position || index >= end) {
            const std::int32_t margin = page > kScrollMargin ? kScrollMargin : page;
            const auto target =
                static_cast<std::int32_t>(static_cast<std::uint32_t>(index) - static_cast<std::uint32_t>(margin));
            CallAt(kListBoxScrollTo)(reinterpret_cast<std::uintptr_t>(self), nullptr, target < 0 ? 0u : static_cast<std::uint32_t>(target));
        }
    }
    return UpdateLayout(reinterpret_cast<std::uintptr_t>(self));
}

// Purpose: Selects an entry of a dropdown (map size, race, ...) and shows it
// in its field.
std::uint32_t __fastcall CDropdown_SetSelection(CDropdown* self, void*, std::uint32_t index) {
    auto* list = reinterpret_cast<ui::CListBox*>(reinterpret_cast<std::uintptr_t>(self) + dropdown::kListBox);
    list->SetSelection(index, 1);
    const std::uint32_t selection = list->GetSelection();
    const std::uintptr_t items = list->GetItems();
    const std::uint32_t i = InlineIndex(items, static_cast<std::int32_t>(selection), kStringVectorResize, Resize::kBare);
    return CallAt(kEditSetText)(reinterpret_cast<std::uintptr_t>(self) + dropdown::kEdit, nullptr, static_cast<std::uint32_t>(ItemAt(items, i)));
}

// Purpose: Fills a dropdown's list and shows its first entry (or nothing).
std::uint32_t __fastcall CDropdown_SetItems(CDropdown* self, void*, std::uintptr_t items) {
    const std::uintptr_t list = reinterpret_cast<std::uintptr_t>(self) + dropdown::kListBox;
    CallAt(kListBoxSetItems)(list, nullptr, static_cast<std::uint32_t>(items));
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), dropdown::kListRectB) = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + dropdown::kListRectBValue);
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), dropdown::kListRectA) = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + dropdown::kListRectAValue);
    const std::uint32_t count = Field<std::uint32_t>(items, off::kVectorLength);
    const std::uintptr_t element = VirtualBase(reinterpret_cast<std::uintptr_t>(self), off::kElementVbPtr);
    if (count != 0) {
        const std::uint32_t height = CallAt(kGetLineHeight)(element, nullptr, kLineHeightFont);
        Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), dropdown::kListHeight) = height * count;
        const std::uint32_t first = InlineIndex(items, 0, kStringVectorResize, Resize::kBare);
        CallAt(kEditSetText)(reinterpret_cast<std::uintptr_t>(self) + dropdown::kEdit, nullptr, static_cast<std::uint32_t>(ItemAt(items, first)));
        return reinterpret_cast<ui::CListBox*>(list)->SetSelection(0, 1);
    }
    String empty{};
    // Its allocator byte is the low byte of the argument (the compiler let
    // the empty allocator share the argument's stack slot).
    empty.allocator = static_cast<std::uint8_t>(items);
    BuildString(&empty, texts::kEmpty.c_str());
    CallAt(kEditSetText)(reinterpret_cast<std::uintptr_t>(self) + dropdown::kEdit, nullptr, Address(&empty));
    reinterpret_cast<msvc6::String*>(Address(&empty))->Destroy();
    const std::uint32_t height = CallAt(kGetLineHeight)(VirtualBase(reinterpret_cast<std::uintptr_t>(self), off::kElementVbPtr), nullptr, kLineHeightFont);
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), dropdown::kListHeight) = height * kEmptyListLines;
    return height;
}

// Purpose: Shows a progress bar's value (and its number); the bar fills
// value / maximum.
std::uint32_t __fastcall CProgressBar_SetProgress(std::uintptr_t self, void*, std::uint32_t maximum,
                                                  std::uint32_t value) {
    Field<std::uint32_t>(self, progress::kValue) = value;
    Field<std::uint32_t>(self, progress::kMaximum) = maximum;
    char buffer[kTextBufferSize];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kIntFormat.c_str(), value);
    String argument{};
    BuildString(&argument, buffer);
    return S3RE_CALL(kStaticTextSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + progress::kLabel), nullptr,
                                                              argument);
}

S3RE_HOOK(0x0041f0f0, CListBox_SetItems, decltype(&CListBox_SetItems), Original_CListBox_SetItems, CListBox_SetItems);
S3RE_HOOK(0x0041f250, CListBox_AddItem, decltype(&CListBox_AddItem), Original_CListBox_AddItem, CListBox_AddItem);
S3RE_HOOK(0x00422120, CDropdown_SetSelection, decltype(&CDropdown_SetSelection), Original_CDropdown_SetSelection, CDropdown_SetSelection);
S3RE_HOOK(0x004221d0, CDropdown_SetItems, decltype(&CDropdown_SetItems), Original_CDropdown_SetItems, CDropdown_SetItems);
S3RE_HOOK(0x00423160, CProgressBar_SetProgress, Set2Fn, Original_CProgressBar_SetProgress, CProgressBar_SetProgress);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis; the list box's items
// vector (or the dropdown's argument vector at kItems) with the fake vtable,
// data in the buffer, small or empty lengths, sometimes huge (negative
// indices) or a maximum below the count. All callees are recording stubs;
// removeAt / insertAt shorten / lengthen the vector they get, resize
// succeeds or fails by the call's hash, GetItems returns kItems. SetText of
// the progress label is replaced by a recorder of the string's contents.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kItems = 0x2000;      // a string vector (fake vtable)
constexpr std::size_t kItemData = 0x2100;   // its 16-byte strings
constexpr std::size_t kElementAt = 0x3000;  // the element behind the vbptr at +4

std::uintptr_t FromRecorded(std::uint32_t self) {
    return kit::Current().base + (self - 0xbe000000u);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = call.callee * 2654435761u ^ call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    if (call.callee == kStringVectorRemoveAt) {
        auto& length = Field<std::uint32_t>(FromRecorded(call.self), off::kVectorLength);
        if (length >= 0x80000000u) {
            length = (hash >> 7) % 4;  // a huge vector: shrunk at once
        } else {
            length = (hash >> 7) % 4 == 0 && length > 3 ? length - 2 : length - 1;
        }
        return hash & 1;
    }
    if (call.callee == kStringVectorInsertAt) {
        ++Field<std::uint32_t>(FromRecorded(call.self), off::kVectorLength);
        return hash & 1;
    }
    if (call.callee == kStringVectorResize) {
        return (hash >> 5) % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kListBoxGetItems) {
        return static_cast<std::uint32_t>(kit::Current().base + kItems);
    }
    if (call.callee == kListBoxGetSelection) {
        static const std::uint32_t kSelections[] = {0, 1, 2, 5, 0xffffffffu, 0x80000000u};
        return kSelections[(hash >> 9) % 6];
    }
    (void)raw;
    return hash ^ (hash >> 11);
}

std::uint32_t Count(test::Rng& r) {
    if (r.Chance(1, 12)) {
        return 0x80000000u + r.Below(3);  // negative indices
    }
    return r.Chance(1, 4) ? 0 : r.Below(7);
}

void StringVector(test::Rng& r, std::uint8_t* b, std::size_t at) {
    kit::FakeObject(b, at);
    kit::Link(b, at + off::kVectorData, kItemData);
    kit::Put(b, at + off::kVectorCapacity, r.Chance(1, 2) ? 0 : r.Below(8));
    kit::Put(b, at + off::kVectorLength, Count(r));
    if (r.Chance(1, 8)) {
        kit::Put(b, at + off::kVectorData, 0);
    }
}

void ListBox(test::Rng& r, std::uint8_t* b) {
    StringVector(r, b, kThis + list_box::kItems);
    StringVector(r, b, kItems);
    static const std::uint32_t kMaxima[] = {kNoMaximum, kNoMaximum, 0, 1, 2, 4};
    kit::Put(b, kThis + list_box::kMaxItems, r.Chance(1, 8) ? r.Next32() : kMaxima[r.Below(6)]);
    b[kThis + list_box::kFixedRange] = static_cast<std::uint8_t>(r.Chance(1, 2) ? 0 : r.Next32());
    static const std::int32_t kSmall[] = {0, 1, 2, 3, 5, 0x7fffffff, -2};
    kit::Put(b, kThis + list_box::kPosition, static_cast<std::uint32_t>(kSmall[r.Below(7)]));
    kit::Put(b, kThis + list_box::kPage, static_cast<std::uint32_t>(kSmall[r.Below(7)]));
}

void Dropdown(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kThis + 4, static_cast<std::int32_t>(kElementAt - kThis - 4), 0);
    StringVector(r, b, kItems);
}

std::uint32_t SetTextRecorder(std::uint32_t self, const String& text) {
    std::uint32_t values[4] = {text.len, text.res, 0xffff, 0};
    if (text.ptr != nullptr) {
        values[2] = static_cast<std::uint8_t>(text.ptr[-1]);
        std::memcpy(&values[3], text.ptr, text.len < 4 ? text.len : 4);
    }
    return kit::Record(kStaticTextSetText, self, values, 4, false);
}

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String text) {
    const std::uint32_t eax = SetTextRecorder(self, text);
    msvc6::String_Destroy(&text, nullptr);
    return eax;
}

// The edit field's SetText: the string's allocator byte and fields (the
// padding after the byte is stack garbage in the original's local).
std::uint32_t __fastcall EditSetTextStub(std::uint32_t self, void*, const String* text) {
    if (Address(text) < 0x10000) {  // an item of a vector without data; noqa-style: an address range
        const std::uint32_t pointer[1] = {Address(text)};
        return kit::Record(kEditSetText, self, pointer, 1, false);
    }
    const std::uint32_t values[5] = {kit::Normalize(Address(text)), text->allocator, kit::Normalize(Address(text->ptr)),
                                     text->len, text->res};
    return kit::Record(kEditSetText, self, values, 5, false);
}

struct Members {
    SetItemsFn setItems = reinterpret_cast<SetItemsFn>(&CListBox_SetItems);
    AddItemFn addItem = &CListBox_AddItem;
    Set1Fn select = &CDropdown_SetSelection;
    SetItemsFn dropdownItems = reinterpret_cast<SetItemsFn>(&CDropdown_SetItems);
    Set2Fn progress = &CProgressBar_SetProgress;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    {
        kit::Stubs stubs;
        stubs.This<kStringVectorResize, 1>()
            .This<kStringVectorCopy, 1>()
            .This<kStringVectorRemoveAt, 1>()
            .This<kStringVectorInsertAt, 2>()
            .This<kStringAssignSubstr, 3>()
            .This<kStringDestroy, 0>()
            .This<kScrollBarSetRange, 3>()
            .This<kListBoxUpdateLayout, 0>()
            .This<kListBoxScrollTo, 1>();
        kit::Compare(
            ctx, "ListBoxSetItems", cases, ListBox,
            [](std::uintptr_t base, test::Rng& r) {
                const std::size_t from = r.Chance(1, 6) ? kThis + list_box::kItems : kItems;
                return Original_CListBox_SetItems(reinterpret_cast<ui::CListBox*>(base + kThis), nullptr, base + from);
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::size_t from = r.Chance(1, 6) ? kThis + list_box::kItems : kItems;
                return ours.setItems(base + kThis, nullptr, base + from);
            },
            0xffffffffu, &Effect);
        kit::Compare(
            ctx, "ListBoxAddItem", cases, ListBox,
            [](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t scroll = r.Chance(1, 3) ? 0 : r.Next32() | 1;
                return Original_CListBox_AddItem(reinterpret_cast<ui::CListBox*>(base + kThis), nullptr, base + 0x2800, scroll);
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t scroll = r.Chance(1, 3) ? 0 : r.Next32() | 1;
                return ours.addItem(reinterpret_cast<ui::CListBox*>(base + kThis), nullptr, base + 0x2800, scroll);
            },
            0xffffffffu, &Effect);
    }
    {
        kit::Stubs stubs;
        stubs.This<kListBoxSetSelection, 2>()
            .This<kListBoxGetSelection, 0>()
            .This<kListBoxGetItems, 0>()
            .This<kStringVectorResize, 1>()
            .This<kListBoxSetItems, 1>()
            .This<kGetLineHeight, 1>();
        test::ScopedJump editSetText(kEditSetText, reinterpret_cast<const void*>(&EditSetTextStub));
        kit::Compare(
            ctx, "DropdownSetSelection", cases, Dropdown,
            [](std::uintptr_t base, test::Rng& r) {
                return Original_CDropdown_SetSelection(reinterpret_cast<CDropdown*>(base + kThis), nullptr, r.Next32());
            },
            [&](std::uintptr_t base, test::Rng& r) { return ours.select(reinterpret_cast<CDropdown*>(base + kThis), nullptr, r.Next32()); },
            0xffffffffu, &Effect);
        // The empty string argument of SetText lives on the stack: its
        // fields are recorded, not its address.
        kit::Compare(
            ctx, "DropdownSetItems", cases, Dropdown,
            [](std::uintptr_t base, test::Rng&) { return Original_CDropdown_SetItems(reinterpret_cast<CDropdown*>(base + kThis), nullptr, base + kItems); },
            [&](std::uintptr_t base, test::Rng&) { return ours.dropdownItems(base + kThis, nullptr, base + kItems); },
            0xffffffffu, &Effect);
    }
    {
        test::ScopedJump setText(kStaticTextSetText, reinterpret_cast<const void*>(&SetTextStub));
        kit::Compare(
            ctx, "ProgressSetProgress", cases, [](test::Rng&, std::uint8_t*) {},
            [](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t maximum = r.Next32();
                const std::uint32_t value = r.Chance(1, 2) ? r.Below(200) : r.Next32();
                return Original_CProgressBar_SetProgress(base + kThis, nullptr, maximum, value);
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t maximum = r.Next32();
                const std::uint32_t value = r.Chance(1, 2) ? r.Below(200) : r.Next32();
                return ours.progress(base + kThis, nullptr, maximum, value);
            },
            0xffffffffu, &Effect);
    }
}

// Wrong versions: the selection kept; no scroll margin; selection 1; the
// empty list two lines high; value and maximum swapped.
std::uint32_t __fastcall WrongSetItems(std::uintptr_t self, void* edx, std::uintptr_t items) {
    const std::uint32_t selection = Field<std::uint32_t>(self, list_box::kSelection);
    const std::uint32_t eax = CListBox_SetItems(reinterpret_cast<ui::CListBox*>(self), edx, items);
    Field<std::uint32_t>(self, list_box::kSelection) = selection;
    return eax;
}
std::uint32_t __fastcall WrongAddItem(ui::CListBox* self, void* edx, std::uintptr_t item, std::uint32_t scrollTo) {
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPage) ^= 1;
    const std::uint32_t eax = CListBox_AddItem(self, edx, item, scrollTo);
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPage) ^= 1;
    return eax;
}
std::uint32_t __fastcall WrongSelect(CDropdown* self, void* edx, std::uint32_t index) {
    return CDropdown_SetSelection(reinterpret_cast<CDropdown*>(self), edx, index + 1);
}
std::uint32_t __fastcall WrongDropdownItems(std::uintptr_t self, void* edx, std::uintptr_t items) {
    const std::uint32_t eax = CDropdown_SetItems(reinterpret_cast<CDropdown*>(self), edx, items);
    Field<std::uint32_t>(self, dropdown::kListHeight) += 1;
    return eax;
}
std::uint32_t __fastcall WrongProgress(std::uintptr_t self, void* edx, std::uint32_t maximum, std::uint32_t value) {
    return CProgressBar_SetProgress(self, edx, value, maximum);
}

}  // namespace

S3RE_TEST(UiListItems_MatchOriginal) { CompareAll(ctx, Members{}, 1500); }

S3RE_TEST(UiListItems_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.setItems = &WrongSetItems; break;
        case 1: wrong.addItem = &WrongAddItem; break;
        case 2: wrong.select = &WrongSelect; break;
        case 3: wrong.dropdownItems = &WrongDropdownItems; break;
        default: wrong.progress = &WrongProgress; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
