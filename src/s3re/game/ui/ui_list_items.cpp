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
//   (+0x664) = CScreenElement::GetLineHeight 0x4168d0(element, 2) * count, the edit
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
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::watcom {
struct PtrVector;
struct VectorBase;
void __fastcall StringVector_BaseCopy(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x40a380
std::uint32_t __fastcall StringVector_RemoveAt(s3re::watcom::PtrVector* self, void*, std::int32_t index);  // 0x429750
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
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
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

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
S3RE_CODE_CONSTANT std::uintptr_t kGetLineHeight = S3RE_CODE(0x004168d0, CScreenElement_GetLineHeight);         // CScreenElement::GetLineHeight (ours)
constexpr std::uintptr_t kStaticTextSetText = 0x0041c810;     // CStaticText::SetText (ours; string by value)

constexpr std::uint32_t kNoMaximum = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::int32_t kScrollMargin = 2;     // lines kept visible above an item scrolled to
constexpr std::uint32_t kLineHeightFont = 2;  // CScreenElement::GetLineHeight's font of the dropdown
constexpr std::uint32_t kEmptyListLines = 3;  // the drop list's height without items
constexpr std::size_t kTextBufferSize = 1024;


// The items with their growth step.
watcom::VectorBase& ItemsOf(ui::CListBox* list) { return reinterpret_cast<watcom::VectorBase&>(list->items); }

String* ItemAt(const watcom::VectorBase& items, std::uint32_t index) {
    return reinterpret_cast<String*>(items.data) + index;
}

// removeAt's index 0 through the inlined clamp: length - 1 when that is
// negative (a length of 2^31 + 1 or more), else 0.
std::uint32_t FirstIndex(std::uint32_t length) {
    const auto last = static_cast<std::int32_t>(length - 1);
    return last < 0 ? static_cast<std::uint32_t>(last) : 0u;
}

// Unless the range is fixed, the range follows the item count; then the
// scroll bar's SetRange.
void UpdateRange(ui::CListBox* self, std::uint32_t position) {
    if (self->fixed_range == 0) {
        self->range = static_cast<std::int32_t>(self->items.length);
    }
    CallAt<Thiscall3>(kScrollBarSetRange)(reinterpret_cast<std::uintptr_t>(&self->scroll_bar), nullptr, position,
                                          static_cast<std::uint32_t>(self->range),
                                          static_cast<std::uint32_t>(self->visible));
}

// The string vector's operator= (WCValOrderedVector<String>, inlined).
void AssignItems(watcom::VectorBase& vector, const watcom::VectorBase& source) {
    const auto at = reinterpret_cast<std::uintptr_t>(&vector);
    if (CallAt(kStringVectorResize)(at, nullptr, 0) != 0 && vector.length > 0) {
        vector.length = 0;
    }
    CallAt(kStringVectorCopy)(at, nullptr, Address(&source));
    vector.grow = source.grow;
    vector.length = vector.data != 0 ? source.length : 0;
}

// removeAt(0), inlined in AddItem (0x41f290..0x41f304).
void RemoveFirstItem(watcom::VectorBase& items) {
    if (items.length == 0) {
        return;  // the library's error hook only
    }
    const auto first = static_cast<std::int32_t>(FirstIndex(items.length));
    for (std::int32_t i = first; i < static_cast<std::int32_t>(items.length - 1); ++i) {
        String* const item = ItemAt(items, static_cast<std::uint32_t>(i));
        item->AssignSubstr(item + 1, 0, msvc6::detail::Npos());
    }
    ItemAt(items, items.length - 1)->Destroy();
    --items.length;
    --items.filled;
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

}  // namespace

using SetItemsFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t items);
using AddItemFn = std::uint32_t(__fastcall*)(ui::CListBox* self, void* edx, std::uintptr_t item, std::uint32_t scrollTo);
using Set1Fn = std::uint32_t(__fastcall*)(CDropdown* self, void* edx, std::uint32_t a);
using Set2Fn = std::uint32_t(__fastcall*)(s3re::game::ui::CProgressBar* self, void* edx, std::uint32_t a, std::uint32_t b);

// Purpose: Replaces a list box's items (map lists, player lists), dropping
// the oldest beyond its maximum; clears the selection.
void __fastcall CListBox_SetItems(ui::CListBox* self, void*, const s3re::watcom::VectorBase* items) {
    watcom::VectorBase& own = ItemsOf(self);
    self->selection = static_cast<std::int32_t>(kNoSelection);
    if (&own != items) {
        AssignItems(own, *items);
    }
    if (self->max_items != kNoMaximum) {
        while (own.length > self->max_items) {
            if (own.length != 0) {
                CallAt(kStringVectorRemoveAt)(reinterpret_cast<std::uintptr_t>(&own), nullptr, FirstIndex(own.length));
            }
        }
    }
    UpdateRange(self, 0);
    self->UpdateLayout();
}

// Purpose: Appends an item to a list box (chat lines, messages), dropping
// the oldest beyond its maximum, and optionally scrolls it into view.
void __fastcall CListBox_AddItem(ui::CListBox* self, void*, const s3re::msvc6::String* item, std::uint32_t scrollTo) {
    auto index = static_cast<std::int32_t>(self->items.length);
    S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
        &self->items, nullptr, static_cast<std::uint32_t>(index), item);
    const std::uint32_t maximum = self->max_items;
    if (maximum != kNoMaximum && self->items.length > maximum) {
        RemoveFirstItem(ItemsOf(self));
        --index;
    }
    UpdateRange(self, static_cast<std::uint32_t>(self->first_visible));
    if (static_cast<std::uint8_t>(scrollTo) != 0) {
        const std::int32_t position = self->first_visible;
        const std::int32_t page = self->visible;
        const auto end = static_cast<std::int32_t>(static_cast<std::uint32_t>(position) + static_cast<std::uint32_t>(page));
        if (index < position || index >= end) {
            const std::int32_t margin = page > kScrollMargin ? kScrollMargin : page;
            const auto target =
                static_cast<std::int32_t>(static_cast<std::uint32_t>(index) - static_cast<std::uint32_t>(margin));
            CallAt(kListBoxScrollTo)(reinterpret_cast<std::uintptr_t>(self), nullptr,
                                     target < 0 ? 0u : static_cast<std::uint32_t>(target));
        }
    }
    self->UpdateLayout();
}

// Purpose: Selects an entry of a dropdown (map size, race, ...) and shows it
// in its field.
void __fastcall CDropdown_SetSelection(CDropdown* self, void*, std::uint32_t index) {
    self->list.SetSelection(index, 1);
    const std::uint32_t selection = self->list.GetSelection();
    auto& items = *reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(self->list.GetItems()));
    const std::uint32_t i = InlineIndex(items, static_cast<std::int32_t>(selection), kStringVectorResize, Resize::kBare);
    self->edit.SetText(ItemAt(items, i));
}

// Purpose: Fills a dropdown's list and shows its first entry (or nothing).
void __fastcall CDropdown_SetItems(CDropdown* self, void*, std::uintptr_t items) {
    self->list.SetItems(reinterpret_cast<const s3re::watcom::VectorBase*>(items));
    self->list.listener = &self->list_callback;
    self->arrow.click_functor = &self->arrow_callback;
    auto& entries = *reinterpret_cast<watcom::VectorBase*>(items);
    const std::uint32_t count = entries.length;
    if (count != 0) {
        const std::uint32_t height =
            self->Element()->GetLineHeight(kLineHeightFont);
        self->list_height = static_cast<std::int32_t>(height * count);
        const std::uint32_t first = InlineIndex(entries, 0, kStringVectorResize, Resize::kBare);
        self->edit.SetText(ItemAt(entries, first));
        self->list.SetSelection(0, 1);
        return;
    }
    String empty{};
    // Its allocator byte is the low byte of the argument (the compiler let
    // the empty allocator share the argument's stack slot).
    empty.allocator = static_cast<std::uint8_t>(items);
    BuildString(&empty, texts::kEmpty.c_str());
    self->edit.SetText(&empty);
    empty.Destroy();
    const std::uint32_t height =
        self->Element()->GetLineHeight(kLineHeightFont);
    self->list_height = static_cast<std::int32_t>(height * kEmptyListLines);
}

// Purpose: Shows a progress bar's value (and its number); the bar fills
// value / maximum.
void __fastcall CProgressBar_SetProgress(ui::CProgressBar* bar, void*, std::uint32_t maximum,
                                                  std::uint32_t value) {
    bar->value = value;
    bar->maximum = maximum;
    char buffer[kTextBufferSize];
    msvc6::Sprintf(buffer, texts::kIntFormat.c_str(), value);
    String argument{};
    BuildString(&argument, buffer);
    S3RE_CALL(kStaticTextSetText, CStaticText_SetText)(&bar->text, nullptr, argument);
}

S3RE_HOOK(0x0041f0f0, CListBox_SetItems,decltype(&CListBox_SetItems), Original_CListBox_SetItems, CListBox_SetItems);
S3RE_HOOK(0x0041f250, CListBox_AddItem,decltype(&CListBox_AddItem), Original_CListBox_AddItem, CListBox_AddItem);
S3RE_HOOK(0x00422120, CDropdown_SetSelection,decltype(&CDropdown_SetSelection), Original_CDropdown_SetSelection, CDropdown_SetSelection);
S3RE_HOOK(0x004221d0, CDropdown_SetItems,decltype(&CDropdown_SetItems), Original_CDropdown_SetItems, CDropdown_SetItems);
S3RE_HOOK(0x00423160, CProgressBar_SetProgress, decltype(&CProgressBar_SetProgress), Original_CProgressBar_SetProgress, CProgressBar_SetProgress);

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

namespace list_box {
constexpr std::int32_t kFixedRange = 0x3f0;  // byte
constexpr std::int32_t kPosition = 0x410;
constexpr std::int32_t kPage = 0x414;
constexpr std::int32_t kSelection = 0x418;
constexpr std::int32_t kMaxItems = 0x41c;
constexpr std::int32_t kItems = 0x420;      // WCValOrderedVector<String>
}  // namespace list_box

namespace vector_off {
}  // namespace vector_off

namespace dropdown {
constexpr std::int32_t kListHeight = 0x664;
}  // namespace dropdown

namespace progress {
}  // namespace progress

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
    SetItemsFn setItems = static_cast<SetItemsFn>(test::AnyFunction(&CListBox_SetItems));
    AddItemFn addItem = test::AnyFunction(&CListBox_AddItem);
    Set1Fn select = test::AnyFunction(&CDropdown_SetSelection);
    SetItemsFn dropdownItems = static_cast<SetItemsFn>(test::AnyFunction(&CDropdown_SetItems));
    Set2Fn progress = test::AnyFunction(&CProgressBar_SetProgress);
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
                return Original_CListBox_SetItems(reinterpret_cast<ui::CListBox*>(base + kThis), nullptr, reinterpret_cast<const s3re::watcom::VectorBase*>(base + from));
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
                return Original_CListBox_AddItem(reinterpret_cast<ui::CListBox*>(base + kThis), nullptr, reinterpret_cast<const s3re::msvc6::String*>(base + 0x2800), scroll);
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
                return Original_CProgressBar_SetProgress(reinterpret_cast<s3re::game::ui::CProgressBar*>(base + kThis), nullptr, maximum, value);
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t maximum = r.Next32();
                const std::uint32_t value = r.Chance(1, 2) ? r.Below(200) : r.Next32();
                return ours.progress(reinterpret_cast<s3re::game::ui::CProgressBar*>(base + kThis), nullptr, maximum, value);
            },
            0xffffffffu, &Effect);
    }
}

// Wrong versions: the selection kept; no scroll margin; selection 1; the
// empty list two lines high; value and maximum swapped.
std::uint32_t __fastcall WrongSetItems(std::uintptr_t self, void* edx, const s3re::watcom::VectorBase* items) {
    const std::uint32_t selection = Field<std::uint32_t>(self, list_box::kSelection);
    CListBox_SetItems(reinterpret_cast<ui::CListBox*>(self), edx, items);
    const std::uint32_t eax = 0;
    Field<std::uint32_t>(self, list_box::kSelection) = selection;
    return eax;
}
std::uint32_t __fastcall WrongAddItem(ui::CListBox* self, void* edx, const s3re::msvc6::String* item, std::uint32_t scrollTo) {
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPage) ^= 1;
    const std::uint32_t eax = (CListBox_AddItem(self, edx, item, scrollTo), 0u);
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), list_box::kPage) ^= 1;
    return eax;
}
std::uint32_t __fastcall WrongSelect(CDropdown* self, void* edx, std::uint32_t index) {
    return (CDropdown_SetSelection(reinterpret_cast<CDropdown*>(self), edx, index + 1), 0u);
}
std::uint32_t __fastcall WrongDropdownItems(std::uintptr_t self, void* edx, std::uintptr_t items) {
    CDropdown_SetItems(reinterpret_cast<CDropdown*>(self), edx, items);
    const std::uint32_t eax = 0;
    Field<std::uint32_t>(self, dropdown::kListHeight) += 1;
    return eax;
}
std::uint32_t __fastcall WrongProgress(ui::CProgressBar* self, void* edx, std::uint32_t maximum, std::uint32_t value) {
    CProgressBar_SetProgress(self, edx, value, maximum);
    return 0;
}

}  // namespace

S3RE_TEST(UiListItems_MatchOriginal) { CompareAll(ctx, Members{}, 1500); }

S3RE_TEST(UiListItems_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.setItems = test::AnyFunction(&WrongSetItems); break;
        case 1: wrong.addItem = test::AnyFunction(&WrongAddItem); break;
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
