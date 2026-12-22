// CScreenGroup's construction (Dirk\dialog.cpp; layouts in re/ui_classes.md
// and screen_element_layout.h). Its members: ui_group_members.cpp,
// ui_group_children.cpp.
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
//
// CScreenGroup::CScreenGroup (0x00416c70): (const RECT*, most derived) ret
//   8: most derived: vbptr = 0x655bac and CScreenElement(rect) on +0x80.
//   "Only inside" (+8) = 1; the children vector (+0xc: WCBareVectorBase
//   (capacity 10) 0x428e70, length 0, +0x24 = 5, vtable 0x655b9c); focus,
//   +0x2c, captured = 0; the three modal stacks (+0x34, +0x4c, +0x64:
//   their list bases 0x41b080 / 0x428bd0 / 0x428bf0, +0x10/+0x14 = 0,
//   vtables 0x655b8c, 0x655b8c, 0x655b7c); vtables 0x655b70 / 0x655aec,
//   vtordisp vbtable[1] - 0x7c; SetRect(rect); then the vector's +4 = 110.
//   EAX = this.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: the
// children vector (0x427e40) and the three stacks (0x427ea0, 0x427ea0,
// 0x427f10) as they are built (FuncInfo 0x66c990).

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
VectorBase* __fastcall BareVectorConstructor_428e70(VectorBase* self, void*, std::uint32_t capacity);
std::uint32_t __fastcall VectorDestructor_427e40(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uint32_t kGroupChildCapacity = 10;
constexpr std::uint32_t kChildrenGrow = 5;
constexpr std::uint32_t kGroupVectorUnk04 = 110;  // set last (meaning unknown)
constexpr std::uintptr_t kChildVectorDestroy = 0x00427e40;    // ~WCValOrderedVector<CScreenElement*> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementStackDestroy = S3RE_CODE(0x00427ea0, SListDestructor_427ea0);   // ~WCStack<CScreenElement*> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBoolStackDestroy = S3RE_CODE(0x00427f10, SListDestructor_427f10);      // ~WCStack<bool> (ours)
constexpr std::uintptr_t kChildVectorBase = 0x00428e70;       // WCBareVectorBase<CScreenElement*>(capacity) (ours)

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

// One of the group's stacks, then the parts after it; destroyed again when
// one of those throws (EH states 2..4).
template <typename Stack, typename Rest>
void ConstructStack(msvc6::ObjectBytes<Stack>& member, std::uintptr_t destroy, Rest rest) {
    Stack* const stack = ::new (member.get()) Stack();
    framework::UndoOnUnwind(rest, [&] {
        reinterpret_cast<Thiscall0>(destroy)(reinterpret_cast<std::uintptr_t>(stack), nullptr);
    });
}

// The group's stacks, then its vtables and rect.
void ConstructStacksAndPlace(ui::CScreenGroup* group, const RECT* rect) {
    ConstructStack(group->saved_captured, kElementStackDestroy, [&] {
        ConstructStack(group->saved_focus, kElementStackDestroy, [&] {
            ConstructStack(group->saved_added, kBoolStackDestroy, [&] {
                StoreVtables(group, vtables::kCScreenGroup, vtables::kCScreenGroup_element);
                group->Element()->SetRect(rect);
            });
        });
    });
}

// Everything after the virtual base: the children vector (destroyed again
// when a later part throws, EH state 1), the stacks, vtables and rect.
void ConstructGroupParts(ui::CScreenGroup* group, const RECT* rect) {
    group->only_inside = 1;
    S3RE_CALL(kChildVectorBase, watcom::BareVectorConstructor_428e70)(
        static_cast<watcom::VectorBase *>(&group->children), nullptr,
        kGroupChildCapacity);
    group->children.length = 0;
    group->children.grow = kChildrenGrow;
    group->children.vtable = vtables::kWCValOrderedVector_CScreenElementP;
    group->focus = 0;
    group->unk2c = 0;
    group->captured = nullptr;
    framework::UndoOnUnwind(
        [&] { ConstructStacksAndPlace(group, rect); },
        [&] {
            S3RE_CALL(kChildVectorDestroy, watcom::VectorDestructor_427e40)(
                static_cast<watcom::VectorBase *>(&group->children), nullptr);
        });
}

}  // namespace

// Purpose: Builds a group of UI elements (dialogs, list rows): no children
// yet, room for ten, placed at `rect`.
s3re::game::ui::CScreenGroup* __fastcall CScreenGroup_Construct(ui::CScreenGroup* group, void*, const RECT* rect,
                                                 std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        PlaceElement(group, vbtables::kCScreenGroup)->ConstructRect(rect);
    }
    framework::UndoOnUnwind([&] { ConstructGroupParts(group, rect); },
                            [&] { DestroyBuiltElement(group, mostDerived); });  // state 0
    group->children.unk04 = kGroupVectorUnk04;
    return group;
}

using GroupConstructFn = decltype(&CScreenGroup_Construct);
S3RE_HOOK(0x00416c70, CScreenGroup_Construct, GroupConstructFn, Original_CScreenGroup_Construct,
          CScreenGroup_Construct);

}  // namespace s3re::game
