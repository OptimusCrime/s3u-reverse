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

// CScreenElement's vtable (0x655a68). Handlers return AL = handled, all of
// them EAX.
struct ElementVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00
    virtual std::uint32_t SetParent(std::uint32_t parent) = 0;          // +0x04
    virtual std::uint32_t OnMessage(Message message) = 0;               // +0x08
    virtual std::uint32_t SetFocus(CScreenElement* child) = 0;          // +0x0c a group remembers the child
    virtual std::uint32_t KillFocus() = 0;                              // +0x10
    virtual std::uint32_t AcceptsFocus() = 0;                           // +0x14
    virtual std::uint32_t SetFlag1F(std::uint32_t flag) = 0;            // +0x18 probably "transparent"
    virtual std::uint32_t Invalidate() = 0;                             // +0x1c
    virtual std::uint32_t WantsMessage(const Message* message) = 0;     // +0x20
    virtual std::uint32_t DispatchMessage(Message message) = 0;         // +0x24
    virtual std::uint32_t Draw(std::uint32_t surface, const RECT* a, const RECT* b) = 0;  // +0x28
    virtual std::uint32_t FillBackground(std::uint32_t surface, const RECT* rect) = 0;    // +0x2c
    virtual std::uint32_t OnLButtonDown(Message message) = 0;           // +0x30
    virtual std::uint32_t OnLButtonUp(Message message) = 0;             // +0x34
    virtual std::uint32_t OnMessage13(Message message) = 0;             // +0x38
    virtual std::uint32_t OnMessage15(Message message) = 0;             // +0x3c
    virtual std::uint32_t OnMouseMove(Message message) = 0;             // +0x40
    virtual std::uint32_t OnKeyDown(Message message) = 0;               // +0x44
    virtual std::uint32_t OnKeyUp(Message message) = 0;                 // +0x48
    virtual std::uint32_t OnChar(Message message) = 0;                  // +0x4c
    virtual std::uint32_t OnMessage20(Message message) = 0;             // +0x50
    virtual std::uint32_t OnTimer() = 0;                                // +0x54
    virtual std::uint32_t OnCommand(Message message) = 0;               // +0x58
    virtual std::uint32_t OnMouseEnter(Message message) = 0;            // +0x5c
    virtual std::uint32_t OnMouseLeave(Message message) = 0;            // +0x60
    virtual std::uint32_t OnFocusChanged(std::uint32_t focused) = 0;    // +0x64
    virtual std::uint32_t OnParentChanged(std::uint32_t attached) = 0;  // +0x68
    virtual std::uint32_t OnShow(std::uint32_t shown) = 0;              // +0x6c
    virtual std::uint32_t OnMoved(const RECT* rect, const void* delta) = 0;    // +0x70
    virtual std::uint32_t OnResized(const RECT* rect, const void* delta) = 0;  // +0x74
    virtual std::uint32_t GetScreen() = 0;                              // +0x78
    virtual std::uint32_t Post(Message message) = 0;                    // +0x7c PostMessage (a Windows macro)
};

// CScreenGroup's own vtable (0x655b70).
struct GroupVirtuals {
    virtual std::uint32_t AddChild(CScreenElement* child) = 0;     // +0x00
    virtual std::uint32_t RemoveChild(CScreenElement* child) = 0;  // +0x04
};

// CControl's own vtable (0x655d28).
struct ControlVirtuals {
    virtual std::uint32_t SetEnabled(std::uint32_t enabled) = 0;  // +0x00
};

// What the controls notify: a functor {vtable, owner, member function}.
struct FunctorVirtuals {
    virtual std::uint32_t Invoke(CScreenElement* sender) = 0;  // +0x00
};
struct Functor2Virtuals {
    virtual std::uint32_t Invoke(CScreenElement* sender, std::uint32_t value) = 0;  // +0x00
};

inline std::uint32_t InvokeFunctor(std::uint32_t functor, CScreenElement* sender) {
    return reinterpret_cast<FunctorVirtuals*>(functor)->Invoke(sender);
}
inline std::uint32_t InvokeFunctor(std::uint32_t functor, CScreenElement* sender, std::uint32_t value) {
    return reinterpret_cast<Functor2Virtuals*>(functor)->Invoke(sender, value);
}

}  // namespace s3re::game::ui
