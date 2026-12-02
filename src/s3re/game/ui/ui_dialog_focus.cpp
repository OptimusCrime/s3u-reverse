// Enabling a group of controls and the dialog's Tab / Enter / Escape keys
// (Dirk\dialog.cpp, wip/dialog-r12). Layouts in re/ui_classes.md.
//
// Both walk a CScreenGroup's children (WCValOrderedVector<CScreenElement*>,
// +0x44 of the group: data +8, capacity +0xc, filled +0x10, length +0x14)
// through two inlined variants of its checked operator[] (the library's
// error hook calls of the empty 0x59f200 are left out):
// - "called resize": as list_view_access.h's bare variant, with the pointer
//   vector's resize 0x429a00;
// - "inlined resize": the same, except that an empty vector without
//   capacity is resized inline: n = filled clamped to at most 1 (signed),
//   operator new(4) (null: index 0 at once, no slot call), the first n
//   pointers copied, operator delete(old data), filled = n, data = the
//   block, capacity = 1, a length above 1 clamped to 1 (dead: the vector is
//   empty here); then the vector's slot 1 with 0, length 1, index 0.
//
// CGroupControl::SetEnabled (0x0041a680; vtable 0x655e64 slot 0): thiscall
//   (bool, as a dword) ret 4: CControl::SetEnabled 0x418810, then for each
//   child (index i < length, re-read, unsigned): when dynamic_cast<CControl*>
//   (__RTDynamicCast 0x61f9f0 from CScreenElement 0x6976a0 to CControl
//   0x697cb8) of child [i] ("called resize") is not null, the cast is made
//   again on child [i] ("inlined resize") and that control's slot 0
//   (SetEnabled) gets the dword. EAX: left over, the callers are virtual
//   calls that ignore it.
// CDialog::OnKeyDown (0x00427940; slot 17 through CDialog::vf17_subc4_thunk;
//   this = the dialog + 0xc4): (message by value, 5 dwords) ret 14h; the key
//   is the byte at +4. Escape (0x1b) clicks the cancel button (this - 8,
//   CButton::Click 0x41a9b0) and Enter (0x0d) the default button (this -
//   0xc) when there is one; AL = 1. Tab (9): with children (length this -
//   0x6c), the focused child's index: when there is a focused child (this -
//   0x64) the vector's slot 3 (find: &focus pointer, 1, &index) gives it
//   (0 from it: -1), otherwise -1. Then from that start, forwards (the
//   message's byte +1 bit 0 clear) or backwards, index = (index + 1) or
//   (length + index - 1), modulo the length (unsigned; the length re-read
//   each step); reaching the last index with a start of -1 makes the start
//   0. Each child [index] ("called resize") is asked by its slot 5 (accepts
//   the focus, AL); the first that does gets the focus (slot 3 with 0) on
//   child [index] ("inlined resize") unless it is the start; back at the
//   start without one, nothing. AL = 1 for Tab, Enter and Escape, 0 for any
//   other key (upper bytes left over: mask 0xff).

#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, Slot, Thiscall0/1, InlineIndex, DynamicCast

constexpr std::uintptr_t kControlSetEnabled = 0x00418810;  // CControl::SetEnabled (ours)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;    // watcom::PtrVector::resize (ours)
constexpr std::uintptr_t kButtonClick = 0x0041a9b0;        // CButton::Click (ours)

constexpr std::int32_t kGroupChildren = 0x44;  // CScreenGroup's child vector
constexpr std::uint32_t kSetEnabledSlot = 0x00;
constexpr std::uint32_t kFindSlot = 0x0c;         // the vector's slot 3: find(&value, occurrence, &index)
constexpr std::uint32_t kSetFocusSlot = 0x0c;     // the element's slot 3
constexpr std::uint32_t kAcceptsFocusSlot = 0x14;  // the element's slot 5

constexpr std::uint8_t kKeyTab = 9;
constexpr std::uint8_t kKeyEnter = 0x0d;
constexpr std::uint8_t kKeyEscape = 0x1b;

namespace dialog {  // relative to the dialog's slot-17 `this` (dialog + 0xc4)
constexpr std::int32_t kChildren = -0x80;
constexpr std::int32_t kFocus = -0x64;
constexpr std::int32_t kDefaultButton = -0x0c;
constexpr std::int32_t kCancelButton = -0x08;
}  // namespace dialog

std::uint32_t ChildAt(std::uintptr_t vector, std::uint32_t index) {
    return Field<const std::uint32_t*>(vector, off::kVectorData)[index];
}

// The "called resize" variant (see the header).
std::uint32_t CalledResizeIndex(std::uintptr_t vector, std::uint32_t index) {
    return InlineIndex(vector, static_cast<std::int32_t>(index), kPtrVectorResize, Resize::kBare);
}

// The "inlined resize" variant (see the header).
std::uint32_t InlinedResizeIndex(std::uintptr_t vector, std::uint32_t index) {
    auto& length = Field<std::uint32_t>(vector, off::kVectorLength);
    const std::uint32_t count = length;
    const auto i = static_cast<std::int32_t>(index);
    const auto last = static_cast<std::int32_t>(count - 1);
    if (i >= 0 && i <= last) {
        return index;
    }
    if (count != 0) {
        return i < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (Field<std::uint32_t>(vector, off::kVectorCapacity) == 0) {
        std::int32_t kept = Field<std::int32_t>(vector, off::kVectorFilled);
        if (kept >= 1) {
            kept = 1;
        }
        auto* block = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(4));
        if (block == nullptr) {
            return 0;
        }
        auto*& data = Field<std::uint32_t*>(vector, off::kVectorData);
        for (std::int32_t k = 0; k < kept; ++k) {
            block[k] = data[k];
        }
        msvc6::GameOperatorDelete(data);
        Field<std::int32_t>(vector, off::kVectorFilled) = kept;
        data = block;
        Field<std::uint32_t>(vector, off::kVectorCapacity) = 1;
        if (length > 1) {
            length = 1;
        }
    }
    Slot<Thiscall1>(vector, kVectorLengthChanged)(vector, nullptr, 0);
    length = 1;
    return 0;
}

std::uint32_t AsControl(std::uint32_t element) {
    return DynamicCast(element, type_descriptor::kCControl);
}

}  // namespace

// Purpose: Enables or disables a control group (a list, a dropdown) together
// with every control in it.
void __fastcall CGroupControl_SetEnabled(std::uintptr_t self, void*, std::uint32_t enabled) {
    CallAt(kControlSetEnabled)(self, nullptr, enabled);
    const std::uintptr_t children = self + kGroupChildren;
    for (std::uint32_t i = 0; i < Field<std::uint32_t>(children, off::kVectorLength); ++i) {
        if (AsControl(ChildAt(children, CalledResizeIndex(children, i))) == 0) {
            continue;
        }
        const std::uintptr_t control = AsControl(ChildAt(children, InlinedResizeIndex(children, i)));
        Slot<Thiscall1>(control, kSetEnabledSlot)(control, nullptr, enabled);
    }
}

#pragma pack(push, 1)
struct DialogKeyMessage {
    std::uint8_t type;     // 0x00
    std::uint8_t flags;    // 0x01 bit 0: backwards (probably Shift)
    std::uint8_t pad02[2];
    std::uint8_t key;      // 0x04 the virtual key
    std::uint8_t pad05[3];
    std::uint32_t rest[3];
};
#pragma pack(pop)
static_assert(sizeof(DialogKeyMessage) == 0x14);

namespace {

// Tab: the focus to the next (or previous) child that takes it
// (0x427989..0x427b74).
void MoveFocus(std::uintptr_t self, bool backwards) {
    const std::uintptr_t children = self + dialog::kChildren;
    auto& length = Field<std::uint32_t>(children, off::kVectorLength);
    if (length == 0) {
        return;
    }
    std::uint32_t& focus = Field<std::uint32_t>(self, dialog::kFocus);
    std::uint32_t start = 0xffffffffu;
    if (focus != 0 && length > 0) {
        std::uint32_t found = 0;
        using FindFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t* value,
                                                  std::uint32_t occurrence, std::uint32_t* index);
        if (Slot<FindFn>(children, kFindSlot)(children, nullptr, &focus, 1, &found) != 0) {
            start = found;
        }
    }
    std::uint32_t index = start;
    for (;;) {
        const std::uint32_t count = length;
        index = (backwards ? count + index - 1 : index + 1) % count;
        if (index == count - 1 && start == 0xffffffffu) {
            start = 0;
        }
        const std::uintptr_t child = ChildAt(children, CalledResizeIndex(children, index));
        if (static_cast<std::uint8_t>(Slot<Thiscall0>(child, kAcceptsFocusSlot)(child, nullptr)) != 0) {
            break;
        }
        if (index == start) {
            return;
        }
    }
    if (index == start) {
        return;
    }
    const std::uintptr_t next = ChildAt(children, InlinedResizeIndex(children, index));
    Slot<Thiscall1>(next, kSetFocusSlot)(next, nullptr, 0);
}

void ClickIfSet(std::uintptr_t self, std::int32_t button) {
    const std::uintptr_t control = Field<std::uint32_t>(self, button);
    if (control != 0) {
        CallAt<Thiscall0>(kButtonClick)(control, nullptr);
    }
}

}  // namespace

// Purpose: A dialog's keys: Tab moves the focus between its controls (Shift
// probably backwards), Enter presses the default button, Escape the cancel
// button.
std::uint32_t __fastcall CDialog_OnKeyDown(std::uintptr_t self, void*, DialogKeyMessage message) {
    switch (message.key) {
    case kKeyTab:
        MoveFocus(self, (message.flags & 1) != 0);
        return 1;
    case kKeyEnter:
        ClickIfSet(self, dialog::kDefaultButton);
        return 1;
    case kKeyEscape:
        ClickIfSet(self, dialog::kCancelButton);
        return 1;
    default:
        return 0;
    }
}

using SetEnabledFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t enabled);
using DialogKeyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, DialogKeyMessage message);

S3RE_HOOK(0x0041a680, CGroupControl_SetEnabled, SetEnabledFn, Original_CGroupControl_SetEnabled,
          CGroupControl_SetEnabled);
S3RE_HOOK(0x00427940, CDialog_OnKeyDown, DialogKeyFn, Original_CDialog_OnKeyDown, CDialog_OnKeyDown);

// Tests (game/ui/member_test_kit.h): `this` at kThis, the child vector
// (fake vtable: its slot 1 and 3 are recording stubs; slot 3's index output
// is written by the effect) with 0..4 children among fake objects at
// kObjects (their slot 5 answers by the call's hash); sometimes an empty
// vector without capacity, so that both index variants resize. The
// dynamic cast is a stub that returns its argument for objects at even
// slots and 0 otherwise; operator new returns a block of the buffer or 0,
// operator delete, the resize 0x429a00, CControl::SetEnabled and
// CButton::Click are recording stubs.
namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kData = 0x0200;     // the vector's pointers
constexpr std::size_t kObjects = 0x0300;  // fake objects, 0x10 apart
constexpr std::size_t kBlock = 0x0500;    // operator new's block
constexpr std::size_t kVectorVtable = 0x0600;  // 3-argument slots, slot 1 with one argument
constexpr std::uint32_t kDynamicCastId = static_cast<std::uint32_t>(kDynamicCast);

std::uint32_t FocusHash(const kit::Call& call) {
    std::uint32_t hash = call.callee * 2654435761u ^ call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    return hash ^ (hash >> 13);
}

std::size_t DialogField(std::int32_t offset) {
    return static_cast<std::size_t>(static_cast<std::ptrdiff_t>(kThis) + offset);
}

// A callee that empties the vector (length 0, sometimes no capacity).
void EmptyVector(std::uint32_t vector, std::uint32_t hash) {
    *reinterpret_cast<std::uint32_t*>(vector + 0x14) = 0;
    if ((hash >> 12) % 2 == 0) {
        *reinterpret_cast<std::uint32_t*>(vector + 0xc) = 0;
    }
}

std::uint32_t FocusEffect(const kit::Call& call, const std::uint32_t* raw) {
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    const std::uint32_t hash = FocusHash(call);
    if (call.callee == kDynamicCastId) {
        const std::uint32_t object = raw[0] - base - kObjects;
        const std::uint32_t result = object < 0x200 && (object / 0x10) % 2 == 0 ? raw[0] : 0;
        if (result != 0 && (hash >> 8) % 3 == 0) {
            EmptyVector(base + kThis + kGroupChildren, hash);  // the second index check resizes
        }
        return result;
    }
    if (call.callee == msvc6::kOperatorNew) {
        return hash % 4 == 0 ? 0 : base + kBlock;
    }
    if (call.callee == kit::kVirtualId + kFindSlot && call.count == 1) {
        return hash;  // an element's slot 3 (SetFocus)
    }
    if (call.callee == kit::kVirtual3Id + kFindSlot) {
        // An index in range (the original loops for ever on one past the length).
        const std::uint32_t length = *reinterpret_cast<const std::uint32_t*>(base + (call.self - 0xbe000000u) + 0x14);
        *reinterpret_cast<std::uint32_t*>(raw[2]) = (hash >> 4) % length;
        return hash % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kit::kVirtualId + kAcceptsFocusSlot) {
        if (hash % 3 != 0) {
            return 0x100;  // AL counts, not the upper bytes
        }
        if ((hash >> 8) % 3 == 0) {
            EmptyVector(base + DialogField(dialog::kChildren), hash);  // the second index check resizes
        }
        return 1;
    }
    if (call.callee == kPtrVectorResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    return hash;
}

// The vector at `at`: data, capacity, filled, length; its vtable the fake
// 3-argument one except slot 1 (1 argument).
void PutVector(test::Rng& r, std::uint8_t* b, std::size_t at) {
    std::memcpy(b + kVectorVtable, b + kit::kVtable3, 0x100);
    std::memcpy(b + kVectorVtable + 4, b + kit::kVtable + 4, 4);
    kit::Link(b, at, kVectorVtable);
    const std::uint32_t length = r.Chance(1, 5) ? 0 : 1 + r.Below(4);
    kit::Link(b, at + 8, kData);
    kit::Put(b, at + 0xc, length == 0 && r.Chance(2, 3) ? 0 : 4);
    kit::Put(b, at + 0x10, r.Chance(1, 4) ? r.Next32() : r.Below(3));
    kit::Put(b, at + 0x14, length);
    for (std::uint32_t k = 0; k < 4; ++k) {
        kit::Link(b, kData + 4 * k, kObjects + 0x10 * r.Below(8));
    }
    for (std::uint32_t k = 0; k < 8; ++k) {
        kit::FakeObject(b, kObjects + 0x10 * k);
    }
    // Index 0 after an emptied vector (the old data or the new block) is a
    // control: the original's second cast is not null-checked.
    kit::Link(b, kData, kObjects + 0x20 * r.Below(4));
    kit::Link(b, kBlock, kObjects + 0x20 * r.Below(4));
}

void SetEnabledSetUp(test::Rng& r, std::uint8_t* b) { PutVector(r, b, kThis + kGroupChildren); }

void KeySetUp(test::Rng& r, std::uint8_t* b) {
    PutVector(r, b, DialogField(dialog::kChildren));
    const std::size_t pick = kObjects + 0x10 * r.Below(8);
    kit::Link(b, DialogField(dialog::kFocus), pick);
    if (r.Chance(1, 4)) {
        kit::Put(b, DialogField(dialog::kFocus), 0);
    }
    kit::Put(b, DialogField(dialog::kDefaultButton), r.Chance(1, 3) ? 0 : r.Next32());
    kit::Put(b, DialogField(dialog::kCancelButton), r.Chance(1, 3) ? 0 : r.Next32());
}

struct FocusFns {
    SetEnabledFn setEnabled = &CGroupControl_SetEnabled;
    DialogKeyFn onKeyDown = &CDialog_OnKeyDown;
};

void CompareFocus(test::Context& ctx, const FocusFns& ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>()
        .Cdecl<kDynamicCastId, 5>()
        .This<kPtrVectorResize, 1>()
        .This<kControlSetEnabled, 1>()
        .This<kButtonClick, 0>();
    auto enable = [](SetEnabledFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            fn(base + kThis, nullptr, r.Chance(1, 2) ? r.Below(2) : r.Next32());
            return 0u;
        };
    };
    kit::Compare(ctx, "CGroupControl::SetEnabled", cases, &SetEnabledSetUp,
                 enable(Original_CGroupControl_SetEnabled), enable(ours.setEnabled), 0, &FocusEffect);
    auto key = [](DialogKeyFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            static const std::uint8_t kKeys[] = {kKeyTab, kKeyTab, kKeyTab, kKeyEnter, kKeyEscape, 0x20, 0x89};
            DialogKeyMessage message{};
            std::uint32_t words[5];
            for (std::uint32_t& w : words) {
                w = r.Next32();
            }
            std::memcpy(&message, words, sizeof(message));
            message.key = kKeys[r.Below(7)];
            return fn(base + kThis, nullptr, message) & 0xffu;  // AL (before the kit normalizes pointers)
        };
    };
    kit::Compare(ctx, "CDialog::OnKeyDown", cases, &KeySetUp, key(Original_CDialog_OnKeyDown), key(ours.onKeyDown),
                 0xff, &FocusEffect);
}

// Wrong: the controls are enabled before the group itself.
void __fastcall WrongGroupSetEnabled(std::uintptr_t self, void*, std::uint32_t enabled) {
    const std::uintptr_t children = self + kGroupChildren;
    for (std::uint32_t i = 0; i < Field<std::uint32_t>(children, off::kVectorLength); ++i) {
        if (AsControl(ChildAt(children, CalledResizeIndex(children, i))) != 0) {
            const std::uintptr_t control = AsControl(ChildAt(children, InlinedResizeIndex(children, i)));
            Slot<Thiscall1>(control, kSetEnabledSlot)(control, nullptr, enabled);
        }
    }
    CallAt(kControlSetEnabled)(self, nullptr, enabled);
}

// Wrong: Tab ignores the direction flag.
std::uint32_t __fastcall WrongDialogOnKeyDown(std::uintptr_t self, void* edx, DialogKeyMessage message) {
    message.flags = 0;
    return CDialog_OnKeyDown(self, edx, message);
}

}  // namespace

S3RE_TEST(UiDialogFocus_MatchOriginal) { CompareFocus(ctx, FocusFns{}, 3000); }

S3RE_TEST(UiDialogFocus_ComparisonDetectsWrongImplementation) {
    FocusFns wrong;
    wrong.setEnabled = &WrongGroupSetEnabled;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFocus(probe, wrong, 300);
    FocusFns wrong2;
    wrong2.onKeyDown = &WrongDialogOnKeyDown;
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareFocus(probe2, wrong2, 300);
    if (probe.failures() == 0 || probe2.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong SetEnabled / OnKeyDown not caught");
    }
}

}  // namespace s3re::game
