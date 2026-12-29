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
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// watcom/slist_destructors.cpp
std::uint32_t SListDestructor_427ea0(IsvSList* self);
std::uint32_t SListDestructor_427f10(IsvSList* self);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::int32_t kGroupExceptions = 110;  // which errors of the children vector would throw; set last

}  // namespace

// Builds a group: no children yet, room for ten, placed at `place`. Each
// part is destroyed again when a later one throws (EH states 1..4).
ui::CScreenGroup::CScreenGroup(const PixelRect* place)
    : CScreenElement(place) {
    only_inside = 1;
    focus = nullptr;
    unk2c = 0;
    captured = nullptr;
    SetRect(place);
    children.exceptions = kGroupExceptions;
}


S3RE_METHOD(0x00416c70, ui::CScreenGroup::CScreenGroup);

}  // namespace s3re::game
