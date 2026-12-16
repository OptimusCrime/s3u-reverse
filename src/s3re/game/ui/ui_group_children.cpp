// Adding and removing the children of a CScreenGroup, its modal push, and
// CScreenElement::PostCommand (Dirk\dialog.cpp, wip/dialog-r9). All
// thiscall; layouts in re/ui_classes.md and game/ui/screen_element_layout.h.
// The group members get the group itself (its vtable at +0, vbptr +4 to the
// CScreenElement part); the children vector at +0xc is a Watcom pointer
// vector (watcom/ptr_vector.h) whose insert and remove are inlined. The
// library's empty error hook 0x59f200 is left out.
//
// CScreenGroup::AddChild (0x00416f10; group slot 0): (child) ret 4: the
//   inlined insertAt(length, child): the index = length, 0 if negative; a
//   full vector (length == capacity) grows by its step (+0x18; step 0 or
//   PtrVector::resize 0x429a00 failing: nothing inserted), length clamped
//   to the new capacity (unsigned). At the end: data[index] = child
//   (unless the slot's address is null); otherwise the last pointer is
//   copied one up (null-checked), data[k + 1] = data[k] for k = length - 2
//   down to index (data re-read), data[index] = child; length and filled
//   grow by one. Then the child's SetParent (slot 1) with the group, and
//   the group's element part's Invalidate (slot 7). EAX = Invalidate's.
// CScreenGroup::RemoveChild (0x00416fe0; group slot 1): (child) ret 4: the
//   focused child (+0x28) gets KillFocus (slot 4) and the element part
//   SetFocus(0) (slot 3). With a non-empty vector: its slot 3 (find) with
//   (&child, 1, &index; index 0 before); found: the pointers after it
//   move one down (length re-read), length and filled shrink by one. Then
//   the child's SetParent(0), the element part's Invalidate. EAX =
//   Invalidate's.
// CScreenGroup::PushModal (0x00417920): (child) ret 4: the focus (+0x28)
//   and the captured child (+0x30) pushed on their lists (+0x4c, +0x34:
//   WCPtrListBase::base_new_link 0x463b50(&value), then WCIsvList::insert
//   0x60b430(link); no link: nothing). With a non-empty vector and the
//   child found in it (slot 3 with (&child, 0, &index)): a false pushed on
//   the bool list (+0x64; WCValSList<bool>::NewLink 0x4298d0(&value),
//   insert). Otherwise the group's AddChild (group slot 0) and a true.
//   Then the child's SetFocus (slot 3) with the focus (+0x28) of
//   dynamic_cast<CScreenGroup*>(child) (__RTDynamicCast, no null check)
//   and captured = child. EAX = child.
// CScreenElement::PostCommand (0x00416140): (a, b) ret 8: the element's
//   PostMessage (slot 31) with a command message (type 0x40) whose dwords
//   3 and 4 are a and b; bytes 1..11 are left uninitialized (the
//   original's stack). EAX = PostMessage's.

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*, std::uint32_t node);

namespace {

constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPtrListNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);   // WCPtrListBase::base_new_link (ours)
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;    // WCIsvList::insert (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBoolListNewLink = S3RE_CODE(0x004298d0, WCValSList_bool_NewLink);  // WCValSList<bool>::NewLink (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;      // __RTDynamicCast (CRT)

constexpr std::uint32_t kVectorFindSlot = 0x0c;  // the children vector's slot 3: find(&value, occurrence, &index)

namespace off {
constexpr std::int32_t kChildren = 0x0c;
constexpr std::int32_t kFocus = 0x28;
constexpr std::int32_t kCaptured = 0x30;
constexpr std::int32_t kSavedCaptured = 0x34;
constexpr std::int32_t kSavedFocus = 0x4c;
constexpr std::int32_t kSavedAdded = 0x64;
}  // namespace off

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: Watcom containers inside the group, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename Fn>
Fn Slot(std::uintptr_t object, std::uint32_t slot) {
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(object);
    return reinterpret_cast<Fn>(vtable[slot / 4]);
}

std::uintptr_t ElementPart(std::uintptr_t group) {
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(group + 4);
    return group + 4 + vbtable[1];
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

std::uint32_t FindChild(std::uintptr_t group, std::uint32_t* child, std::uint32_t occurrence, std::int32_t* index) {
    const std::uintptr_t children = group + off::kChildren;
    return Slot<Thiscall3>(children, kVectorFindSlot)(children, nullptr, AddressOf(child), occurrence,
                                                      AddressOf(index));
}

// A new link for `value` pushed on the list at `list` (none: nothing).
void Push(std::uintptr_t list, std::uintptr_t newLink, std::uint32_t valueAddress) {
    const std::uint32_t link = reinterpret_cast<Thiscall1>(newLink)(list, nullptr, valueAddress);
    if (link != 0) {
        S3RE_CALL(kIsvListInsert, WCIsvList_Insert)(reinterpret_cast<void*>(list), nullptr, link);
    }
}

struct Message {  // 20 bytes, passed by value
    std::uint8_t type;
    std::uint8_t unk01[11];
    std::uint32_t a;  // 0x0c
    std::uint32_t b;  // 0x10
};
static_assert(sizeof(Message) == 20);

}  // namespace

using ChildFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, ui::CScreenElement* child);
using PostCommandFn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, std::uint32_t a, std::uint32_t b);

// Purpose: Adds a child element (control, dialog) to a UI group at the end
// of its children and redraws the group.
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, ui::CScreenElement* child) {
    auto& children = Field<watcom::VectorBase>(reinterpret_cast<std::uintptr_t>(self), off::kChildren);
    auto index = static_cast<std::int32_t>(children.length);
    if (index < 0) {
        index = 0;
    }
    bool room = true;
    if (children.length == children.capacity) {
        room = false;
        if (children.grow != 0) {
            const std::uint32_t capacity = children.capacity + children.grow;
            if (reinterpret_cast<watcom::PtrVector*>(&children)->Resize(capacity) != 0) {
                if (children.length > capacity) {
                    children.length = capacity;
                }
                room = true;
            }
        }
    }
    if (room) {
        const auto at = static_cast<std::uint32_t>(index);
        if (at == children.length) {
            const std::uint32_t slot = children.data + 4 * at;
            if (slot != 0) {
                *reinterpret_cast<ui::CScreenElement**>(slot) = child;
            }
        } else {
            const std::uint32_t end = children.data + 4 * children.length;
            if (end != 0) {
                reinterpret_cast<std::uint32_t*>(end)[0] = reinterpret_cast<std::uint32_t*>(end)[-1];
            }
            for (std::int32_t k = static_cast<std::int32_t>(children.length) - 2; k >= index; --k) {
                auto* data = reinterpret_cast<std::uint32_t*>(children.data);
                data[k + 1] = data[k];
            }
            reinterpret_cast<ui::CScreenElement**>(children.data)[at] = child;
        }
        ++children.length;
        ++children.filled;
    }
    Slot<Thiscall1>(reinterpret_cast<std::uintptr_t>(child), ui::element_slot::kSetParent)(reinterpret_cast<std::uintptr_t>(child), nullptr, reinterpret_cast<std::uint32_t>(self));
    const std::uintptr_t element = ElementPart(reinterpret_cast<std::uintptr_t>(self));
    return Slot<Thiscall0>(element, ui::element_slot::kInvalidate)(element, nullptr);
}

// Purpose: Takes a child element out of a UI group (dropping the focus if
// it had it) and redraws the group.
std::uint32_t __fastcall CScreenGroup_RemoveChild(ui::CScreenGroup* self, void*, ui::CScreenElement* child) {
    std::uint32_t address = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(child));
    if (self->focus == address) {
        Slot<Thiscall0>(reinterpret_cast<std::uintptr_t>(child), ui::element_slot::kKillFocus)(reinterpret_cast<std::uintptr_t>(child), nullptr);
        const std::uintptr_t element = ElementPart(reinterpret_cast<std::uintptr_t>(self));
        Slot<Thiscall1>(element, ui::element_slot::kSetFocus)(element, nullptr, 0);
    }
    auto& children = Field<watcom::VectorBase>(reinterpret_cast<std::uintptr_t>(self), off::kChildren);
    std::int32_t index = 0;
    if (children.length != 0 && FindChild(reinterpret_cast<std::uintptr_t>(self), &address, 1, &index) != 0) {
        // The inlined removeAt(index).
        for (std::int32_t i = index; i < static_cast<std::int32_t>(children.length - 1); ++i) {
            auto* data = reinterpret_cast<std::uint32_t*>(children.data);
            data[i] = data[i + 1];
        }
        --children.length;
        --children.filled;
    }
    Slot<Thiscall1>(reinterpret_cast<std::uintptr_t>(child), ui::element_slot::kSetParent)(reinterpret_cast<std::uintptr_t>(child), nullptr, 0);
    const std::uintptr_t element = ElementPart(reinterpret_cast<std::uintptr_t>(self));
    return Slot<Thiscall0>(element, ui::element_slot::kInvalidate)(element, nullptr);
}

// Purpose: Makes a child (a dialog) modal: saves the focus and capture for
// PopModal, adds the child if needed, gives it the focus and the input.
std::uint32_t __fastcall CScreenGroup_PushModal(ui::CScreenGroup* self, void*, ui::CScreenElement* element) {
    std::uint32_t child = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(element));
    Push(reinterpret_cast<std::uintptr_t>(self) + off::kSavedFocus, kPtrListNewLink, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + off::kFocus));
    Push(reinterpret_cast<std::uintptr_t>(self) + off::kSavedCaptured, kPtrListNewLink, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + off::kCaptured));
    const auto& children = Field<watcom::VectorBase>(reinterpret_cast<std::uintptr_t>(self), off::kChildren);
    std::int32_t index = 0;
    std::uint8_t added;
    if (children.length != 0 && FindChild(reinterpret_cast<std::uintptr_t>(self), &child, 0, &index) != 0) {
        added = 0;
    } else {
        Slot<Thiscall1>(reinterpret_cast<std::uintptr_t>(self), ui::group_slot::kAddChild)(reinterpret_cast<std::uintptr_t>(self), nullptr, child);
        added = 1;
    }
    Push(reinterpret_cast<std::uintptr_t>(self) + off::kSavedAdded, kBoolListNewLink, AddressOf(&added));
    const std::uint32_t group = reinterpret_cast<std::uint32_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(child), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCScreenElement),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCScreenGroup), 0));
    Slot<Thiscall1>(child, ui::element_slot::kSetFocus)(child, nullptr, Field<std::uint32_t>(group, off::kFocus));
    self->captured = child;
    return child;
}

// Purpose: Sends a command notification (a type 0x40 message with two
// values) up to the screen's message queue.
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b) {
    Message message;  // bytes 1..11 uninitialized, as in the original
    message.type = ui::message_type::kCommand;
    message.a = a;
    message.b = b;
    using PostMessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, Message message);
    return Slot<PostMessageFn>(reinterpret_cast<std::uintptr_t>(self), ui::element_slot::kPostMessage)(reinterpret_cast<std::uintptr_t>(self), nullptr, message);
}

S3RE_HOOK(0x00416f10, CScreenGroup_AddChild, decltype(&CScreenGroup_AddChild), Original_CScreenGroup_AddChild, CScreenGroup_AddChild);
S3RE_HOOK(0x00416fe0, CScreenGroup_RemoveChild, decltype(&CScreenGroup_RemoveChild), Original_CScreenGroup_RemoveChild, CScreenGroup_RemoveChild);
S3RE_HOOK(0x00417920, CScreenGroup_PushModal, decltype(&CScreenGroup_PushModal), Original_CScreenGroup_PushModal, CScreenGroup_PushModal);
S3RE_HOOK(0x00416140, CScreenElement_PostCommand, decltype(&CScreenElement_PostCommand), Original_CScreenElement_PostCommand,
          CScreenElement_PostCommand);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h). The group at kThis (fake vtable),
// its element part behind the vbptr, the children vector with the fake
// vtable whose find slot is a custom stub (it records the value behind its
// first argument, not the stack around it, and writes the index), the
// child an object with the fake vtable; dynamic_cast returns a group in
// the buffer. PostCommand: the message's bytes 1..11 are left out.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kChildData = 0x2000;   // the children's pointers
constexpr std::size_t kChild = 0x2400;       // the child (fake vtable)
constexpr std::size_t kCastGroup = 0x2600;   // what dynamic_cast returns
constexpr std::size_t kVectorTable = 0x3a00;  // the vector's vtable (slot 3: FindStub)
constexpr std::uint32_t kFindId = 0xc000000cu;
constexpr std::uint32_t kNewBoolLinkId = static_cast<std::uint32_t>(kBoolListNewLink);

std::uint32_t Hash(const kit::Call& call) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    return hash ^ call.self ^ (hash >> 13);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    const std::uint32_t hash = Hash(call);
    if (call.callee == kDynamicCast) {
        return static_cast<std::uint32_t>(kit::Current().base + kCastGroup);
    }
    if (call.callee == kPtrVectorResize || call.callee == kFindId) {
        return hash % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kPtrListNewLink || call.callee == kNewBoolLinkId) {
        return hash % 4 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + 0x2c00 + 4 * (hash % 8));
    }
    return hash;
}

// The vector's find(&value, occurrence, &index): records the value; found
// (by the effect): the index somewhere in 0..5.
std::uint32_t __fastcall FindStub(std::uint32_t self, void*, const std::uint32_t* value, std::uint32_t occurrence,
                                  std::int32_t* index) {
    const std::uint32_t args[3] = {*value, occurrence, static_cast<std::uint32_t>(*index)};
    const std::uint32_t found = kit::Record(kFindId, self, args, 3, false);
    if (found != 0) {
        *index = static_cast<std::int32_t>(((*value * 2654435761u) >> 7) % 6);
    }
    return found;
}

// NewLink(const bool&): the bool's value recorded (not the stack around it).
std::uint32_t __fastcall BoolLinkStub(std::uint32_t self, void*, const std::uint8_t* value) {
    const std::uint32_t args[1] = {*value};
    return kit::Record(kNewBoolLinkId, self, args, 1, false);
}

void GroupSetup(test::Rng& r, std::uint8_t* b) {
    kit::FakeObject(b, kThis);
    kit::VbPtr(b, kThis + 4, 0x300, 0);
    kit::FakeObject(b, kChild);
    const std::size_t v = kThis + off::kChildren;
    kit::Put(b, kVectorTable + kVectorFindSlot, AddressOf(reinterpret_cast<const void*>(&FindStub)));
    kit::Link(b, v, kVectorTable);
    kit::Link(b, v + 8, kChildData);
    kit::Put(b, v + 0x14, r.Chance(1, 4) ? 0 : r.Chance(1, 10) ? static_cast<std::uint32_t>(-r.Range(1, 3)) : r.Below(9));
    if (r.Chance(1, 3)) {  // a full vector
        std::memcpy(b + v + 0x0c, b + v + 0x14, 4);
    } else {
        kit::Put(b, v + 0x0c, r.Below(12));
    }
    kit::Put(b, v + 0x18, r.Chance(1, 4) ? 0 : r.Below(4));
    if (r.Chance(1, 2)) {
        kit::Link(b, kThis + off::kFocus, kChild);
    }
}

std::uint32_t Child(std::uintptr_t base) {
    return kit::At(base, kChild);
}

constexpr std::uint32_t kPostMessageId = 0xc000007cu;

// PostMessage(message by value): records the type and the two values, not
// the uninitialized bytes 1..11.
std::uint32_t __fastcall PostMessageStub(std::uint32_t self, void*, Message message) {
    const std::uint32_t args[3] = {message.type, message.a, message.b};
    return kit::Record(kPostMessageId, self, args, 3, false);
}

void ComparePostCommand(test::Context& ctx, PostCommandFn ours, int cases) {
    static std::uint8_t buffer[kit::kBytes], afterOriginal[kit::kBytes];
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        const std::uint32_t a = ctx.rng().Next32();
        const std::uint32_t b = ctx.rng().Next32();
        auto prepare = [&] {
            test::Rng fill(seed);
            fill.Fill(buffer, kit::kBytes);
            kit::Put(buffer, kVectorTable + ui::element_slot::kPostMessage,
                     AddressOf(reinterpret_cast<const void*>(&PostMessageStub)));
            kit::Link(buffer, kThis, kVectorTable);
        };
        prepare();
        const kit::Run x = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) {
            return Original_CScreenElement_PostCommand(reinterpret_cast<ui::CScreenElement*>(base + kThis), nullptr, a, b);
        });
        std::memcpy(afterOriginal, buffer, kit::kBytes);
        prepare();
        const kit::Run y = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) {
            return ours(test::AnyPointer(base + kThis), nullptr, a, b);
        });
        if (!S3RE_EXPECT_EQ(x.eax, y.eax) || !S3RE_EXPECT(x.calls == y.calls) ||
            !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kit::kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  PostCommand case %d", i);
            return;
        }
    }
}

struct Members {
    ChildFn addChild = &CScreenGroup_AddChild;
    ChildFn removeChild = &CScreenGroup_RemoveChild;
    ChildFn pushModal = &CScreenGroup_PushModal;
    PostCommandFn postCommand = &CScreenElement_PostCommand;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kPtrVectorResize, 1>()
        .This<kPtrListNewLink, 1>()
        .This<kIsvListInsert, 1>()
        .Cdecl<kDynamicCast, 5>();
    test::PatchJump(kBoolListNewLink, reinterpret_cast<const void*>(&BoolLinkStub));
    const ChildFn originals[3] = {Original_CScreenGroup_AddChild, Original_CScreenGroup_RemoveChild,
                                  Original_CScreenGroup_PushModal};
    const ChildFn mine[3] = {ours.addChild, ours.removeChild, ours.pushModal};
    const char* names[3] = {"AddChild", "RemoveChild", "PushModal"};
    for (int k = 0; k < 3; ++k) {
        kit::Compare(
            ctx, names[k], cases, GroupSetup,
            [&](std::uintptr_t base, test::Rng&) { return originals[k](test::AnyPointer(base + kThis), nullptr, test::AnyPointer(Child(base))); },
            [&](std::uintptr_t base, test::Rng&) { return mine[k](test::AnyPointer(base + kThis), nullptr, test::AnyPointer(Child(base))); }, 0xffffffffu,
            &Effect);
    }
    test::UnpatchJump(kBoolListNewLink);
    ComparePostCommand(ctx, ours.postCommand, cases);
}

std::uint32_t __fastcall WrongAddChild(ui::CScreenGroup* group, void* edx, ui::CScreenElement* child) {
    const auto self = reinterpret_cast<std::uintptr_t>(group);
    auto& children = Field<watcom::VectorBase>(self, off::kChildren);
    const std::uint32_t grow = children.grow;
    children.grow = 0;  // never grows
    const std::uint32_t result = CScreenGroup_AddChild(test::AnyPointer(self), edx, child);
    children.grow = grow;
    return result;
}
std::uint32_t __fastcall WrongRemoveChild(ui::CScreenGroup* group, void* edx, ui::CScreenElement* child) {
    const auto self = reinterpret_cast<std::uintptr_t>(group);
    Field<std::uint32_t>(self, off::kFocus) ^= 1;  // the focus check misses
    const std::uint32_t result = CScreenGroup_RemoveChild(test::AnyPointer(self), edx, child);
    Field<std::uint32_t>(self, off::kFocus) ^= 1;
    return result;
}
std::uint32_t __fastcall WrongPushModal(ui::CScreenGroup* self, void* edx, ui::CScreenElement* child) {
    CScreenGroup_PushModal(self, edx, child);
    return 0;  // EAX not the child
}
std::uint32_t __fastcall WrongPostCommand(ui::CScreenElement* self, void* edx, std::uint32_t a, std::uint32_t b) {
    return CScreenElement_PostCommand(self, edx, b, a);  // values swapped
}

}  // namespace

S3RE_TEST(UiGroupChildren_MatchOriginal) {
    CompareAll(ctx, Members{}, 800);
}

S3RE_TEST(UiGroupChildren_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.addChild = test::AnyFunction(&WrongAddChild);
        } else if (k == 1) {
            wrong.removeChild = test::AnyFunction(&WrongRemoveChild);
        } else if (k == 2) {
            wrong.pushModal = test::AnyFunction(&WrongPushModal);
        } else {
            wrong.postCommand = &WrongPostCommand;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
