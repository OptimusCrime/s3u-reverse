#pragma once

// The destruction of the controls that are members of a dialog. The
// compiler inlined the destructors to different depths, and the functions
// called are part of what the tests compare, so there is a function for
// each form; they all destroy the member completely.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_vtables.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_421f30(std::uintptr_t self, void*);
std::uint32_t __fastcall CompleteDestructor_439520(std::uintptr_t self, void*);
std::uint32_t __fastcall CompleteDestructor_4416e0(std::uintptr_t self, void*);
std::uint32_t __fastcall CompleteDestructor_476ef0(std::uintptr_t self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CButton_Destroy(std::uintptr_t self, void*);          // ui/controls.cpp
void __fastcall CControl_Destroy(std::uintptr_t self, void*);                  // ui/controls.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);     // ui/ui_group_members.cpp
std::uint32_t __fastcall CGroupControl_Destroy(std::uintptr_t self, void*);    // ui/ui_control_destructors.cpp
std::uint32_t __fastcall CVScrollBar_Destroy(std::uintptr_t self, void*);      // ui/ui_control_destructors.cpp
std::uint32_t __fastcall CUpDown_Destroy(std::uintptr_t self, void*);          // ui/ui_control_destructors.cpp
std::uint32_t __fastcall CTextView_Destroy(std::uintptr_t self, void*);        // ui/ui_control_destructors.cpp
std::uint32_t __fastcall CListBox_Destroy(std::uintptr_t self, void*);                       // ui/ui_list_destructors.cpp
std::uint32_t __fastcall CListView_Destroy(std::uintptr_t self, void*);                      // ui/ui_list_destructors.cpp
std::uint32_t __fastcall CEditControl_Destroy(std::uintptr_t self, void*);                   // ui/ui_list_destructors.cpp
std::uint32_t __fastcall CTextButton_Destroy(std::uintptr_t self, void*);                    // ui/ui_list_destructors.cpp
std::uint32_t __fastcall CDropdown_Destroy(std::uintptr_t self, void*);                      // ui/ui_list_destructors.cpp

namespace ui {

inline void EraseString(msvc6::String& s) {
    s.Erase(0, msvc6::detail::Npos());
    s.Tidy(1);
}

// A CStaticText: its text's destructor called, or inlined as erase and
// _Tidy; then the element's.
inline void DestroyText(CStaticText& label) {
    label.text.Destroy();
    label.CScreenElement::Destroy();
}
inline void EraseText(CStaticText& label) {
    EraseString(label.text);
    label.CScreenElement::Destroy();
}

// A button with ~CButton called for its CButton part.
template <typename Button>
void DestroyButton(WithElement<Button>& button) {
    S3RE_CALL(0x0041a900, CButton_Destroy)(ElementPlace<CButton>(&button), nullptr);
    button.own_element.Destroy();
}
inline void DestroyTextButton(WithElement<CTextButton>& button) {
    button.text.Destroy();
    DestroyButton(button);
}
inline void EraseTextButton(WithElement<CTextButton>& button) {
    EraseString(button.text);
    DestroyButton(button);
}

// A member with its own class's destructor called.
#define S3RE_DESTROY_CONTROL(Control, address)                                        \
    inline void DestroyControl(WithElement<Control>& control) {                       \
        S3RE_CALL(address, Control##_Destroy)(ElementPlace<Control>(&control), nullptr); \
        control.own_element.Destroy();                                                \
    }
S3RE_DESTROY_CONTROL(CScreenGroup, 0x00416da0)
S3RE_DESTROY_CONTROL(CListBox, 0x00421fc0)
S3RE_DESTROY_CONTROL(CListView, 0x00423870)
S3RE_DESTROY_CONTROL(CEditControl, 0x00421f50)
S3RE_DESTROY_CONTROL(CTextButton, 0x0042ab70)
S3RE_DESTROY_CONTROL(CTextView, 0x0042a380)
S3RE_DESTROY_CONTROL(CDropdown, 0x0042b380)
S3RE_DESTROY_CONTROL(CUpDown, 0x0042b100)
S3RE_DESTROY_CONTROL(CVScrollBar, 0x0041f010)
#undef S3RE_DESTROY_CONTROL

// A member destroyed by one call: its control and its element.
inline void DestroyComplete(WithElement<CTextButton>& button) {
    S3RE_CALL(0x00439520, msvc6::CompleteDestructor_439520)(reinterpret_cast<std::uintptr_t>(&button), nullptr);
}
inline void DestroyComplete(WithElement<CButton>& button) {
    S3RE_CALL(0x00476ef0, msvc6::CompleteDestructor_476ef0)(reinterpret_cast<std::uintptr_t>(&button), nullptr);
}
inline void DestroyComplete(WithElement<CTextView>& view) {
    S3RE_CALL(0x004416e0, msvc6::CompleteDestructor_4416e0)(reinterpret_cast<std::uintptr_t>(&view), nullptr);
}
inline void DestroyComplete(WithElement<CEditControl>& edit) {
    S3RE_CALL(0x00421f30, msvc6::CompleteDestructor_421f30)(reinterpret_cast<std::uintptr_t>(&edit), nullptr);
}

// ~CTextView inlined: its text, its scroll bar, its CGroupControl part.
inline void EraseTextView(WithElement<CTextView>& view) {
    EraseString(view.text);
    DestroyControl(view.scroll_bar);
    S3RE_CALL(0x0041e210, CGroupControl_Destroy)(ElementPlace<CGroupControl>(&view), nullptr);
    view.own_element.Destroy();
}

// A dialog's own CGroupControl part: ~CGroupControl called, or inlined as
// its two parts'. The compiler checks the dialog for null before it takes
// the CScreenGroup part's address.
template <typename Dialog>
std::uint32_t DestroyGroupControl(Dialog* dialog) {
    return S3RE_CALL(0x0041e210, CGroupControl_Destroy)(ElementPlace<CGroupControl>(dialog), nullptr);
}
template <typename Dialog>
std::uint32_t DestroyGroupAndControl(Dialog* dialog) {
    CScreenGroup* const group = dialog == nullptr ? nullptr : static_cast<CScreenGroup*>(dialog);
    S3RE_CALL(0x00416da0, CScreenGroup_Destroy)(ElementPlace(group), nullptr);
    using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*);
    return S3RE_CALL_AS(0x004180a0, CControl_Destroy, DestroyFn)(ElementPlace<CControl>(dialog), nullptr);
}

// Deletes an object the dialog owns through its deleting destructor, if it
// has one.
template <typename Control>
void DeleteControl(Control* control) {
    if (control != nullptr) {
        control->Element()->Virtual().DeletingDestructor(1);
    }
}
// The same for an object whose own vtable starts with it.
struct OwnedVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;
};
template <typename Object>
void DeleteOwned(Object* object) {
    if (object != nullptr) {
        reinterpret_cast<OwnedVirtuals*>(object)->DeletingDestructor(1);
    }
}
inline void DeleteOwned(std::uint32_t object) {
    DeleteOwned(reinterpret_cast<OwnedVirtuals*>(static_cast<std::uintptr_t>(object)));
}

}  // namespace ui
}  // namespace s3re::game
