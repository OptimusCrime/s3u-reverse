// CScreenGroup's construction (Dirk\dialog.cpp; layouts in re/ui_classes.md
// and screen_element_layout.h). Its members: ui_group_members.cpp,
// ui_group_children.cpp.
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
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
// watcom/slist_destructors.cpp
std::uint32_t __fastcall SListDestructor_427ea0(IsvSList* self, void*);
std::uint32_t __fastcall SListDestructor_427f10(IsvSList* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::int32_t kGroupExceptions = 110;  // which errors of the children vector would throw; set last

// The stacks' destructors: ~WCStack<CScreenElement*>, ~WCStack<bool>.
void DestroyElementStack(watcom::IsvSList* stack) { S3RE_CALL(0x00427ea0, watcom::SListDestructor_427ea0)(stack, nullptr); }
void DestroyBoolStack(watcom::IsvSList* stack) { S3RE_CALL(0x00427f10, watcom::SListDestructor_427f10)(stack, nullptr); }

// One of the group's stacks, then the parts after it; destroyed again when
// one of those throws (EH states 2..4).
template <typename Stack, typename Rest>
void ConstructStack(msvc6::ObjectBytes<Stack>& member, void (*destroy)(watcom::IsvSList*), Rest rest) {
    Stack* const stack = ::new (member.get()) Stack();
    framework::UndoOnUnwind(rest, [&] {
        destroy(stack);
    });
}

}  // namespace

// Builds a group: no children yet, room for ten, placed at `place`. Each
// part is destroyed again when a later one throws (EH states 1..4).
ui::CScreenGroup::CScreenGroup(const RECT* place)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCScreenGroup), place) {
    S3RE_PART_FUNCTION(CScreenGroup_ConstructPart, 16);
    only_inside = 1;
    ::new (children.get()) ui::ChildVector();
    focus = nullptr;
    unk2c = 0;
    captured = nullptr;
    const auto placeGroup = [&] {
        S3RE_ORIGINAL_VTABLE(this, kCScreenGroup);
        S3RE_ORIGINAL_VTABLE(Element(), kCScreenGroup_element);
        SetRect(place);
    };
    framework::UndoOnUnwind(
        [&] {
            ConstructStack(saved_captured, &DestroyElementStack, [&] {
                ConstructStack(saved_focus, &DestroyElementStack, [&] {
                    ConstructStack(saved_added, &DestroyBoolStack, placeGroup);
                });
            });
        },
        [&] {
            watcom::DestroyInPlace(children.get());
        });
    children->exceptions = kGroupExceptions;
}

extern "C" ui::CScreenGroup* __fastcall CScreenGroup_ConstructPart(ui::CScreenGroup* self, S3RE_PART_EDX(void* edx) const RECT* place,
                                                                   std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a group of UI elements (dialogs, list rows): no children
// yet, room for ten, placed at `rect`.
s3re::game::ui::CScreenGroup* __fastcall CScreenGroup_Construct(ui::CScreenGroup* group, void*, const RECT* rect,
                                                 std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(group, mostDerived, KeptWords::kAll, [&] {
        return CScreenGroup_ConstructPart(group, S3RE_PART_EDX(nullptr) rect, mostDerived);
    });
}

using GroupConstructFn = decltype(&CScreenGroup_Construct);
S3RE_HOOK(0x00416c70, CScreenGroup_Construct, GroupConstructFn, Original_CScreenGroup_Construct,
          CScreenGroup_Construct);

}  // namespace s3re::game
