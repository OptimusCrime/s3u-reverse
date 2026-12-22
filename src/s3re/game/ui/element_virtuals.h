#pragma once

// The virtual functions of the UI classes, as the compiler calls them: the
// slots of the vtables in order (re/ui_classes.md "Virtual slots"). Our
// structs keep their vtable pointer as a field, so a virtual call goes
// through one of these views: element->Virtual().Invalidate().

#include "game/class_types.h"
#include "game/ui/ui_message.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game::ui {

struct CScreenElement;

// CScreenGroup's own vtable (0x655b70).
struct GroupVirtuals {
    virtual std::uint32_t AddChild(CScreenElement* child) = 0;     // +0x00
    virtual std::uint32_t RemoveChild(CScreenElement* child) = 0;  // +0x04
};

// CControl's own vtable (0x655d28).
struct ControlVirtuals {
    virtual std::uint32_t SetEnabled(std::uint32_t enabled) = 0;  // +0x00
};

}  // namespace s3re::game::ui
