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
#include <type_traits>

namespace s3re::msvc6 {
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_421f30(s3re::game::ui::CEditControl* self, void*);
std::uint32_t __fastcall CompleteDestructor_439520(s3re::game::ui::CTextButton* self, void*);
std::uint32_t __fastcall CompleteDestructor_4416e0(s3re::game::ui::CTextView* self, void*);
std::uint32_t __fastcall CompleteDestructor_476ef0(s3re::game::CButton* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CButton_Destroy(ui::ElementThis<CButton>* self, void*);          // ui/controls.cpp
void __fastcall CControl_Destroy(ui::ElementThis<ui::CControl>* self, void*);                  // ui/controls.cpp
void __fastcall CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self, void*);     // ui/ui_group_members.cpp
void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void*);    // ui/ui_control_destructors.cpp
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void*);      // ui/ui_control_destructors.cpp
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void*);          // ui/ui_control_destructors.cpp
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void*);        // ui/ui_control_destructors.cpp
void __fastcall CListBox_Destroy(ui::ElementThis<ui::CListBox>* self, void*);                       // ui/ui_list_destructors.cpp
void __fastcall CListView_Destroy(ui::ElementThis<ui::CListView>* self, void*);                      // ui/ui_list_destructors.cpp
void __fastcall CEditControl_Destroy(ui::ElementThis<ui::CEditControl>* self, void*);                   // ui/ui_list_destructors.cpp
void __fastcall CTextButton_Destroy(ui::ElementThis<ui::CTextButton>* self, void*);                    // ui/ui_list_destructors.cpp
void __fastcall CDropdown_Destroy(ui::ElementThis<CDropdown>* self, void*);                      // ui/ui_list_destructors.cpp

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
    S3RE_CALL(0x00439520, msvc6::CompleteDestructor_439520)(&button, nullptr);
}
inline void DestroyComplete(WithElement<CButton>& button) {
    S3RE_CALL(0x00476ef0, msvc6::CompleteDestructor_476ef0)(&button, nullptr);
}
inline void DestroyComplete(WithElement<CTextView>& view) {
    S3RE_CALL(0x004416e0, msvc6::CompleteDestructor_4416e0)(&view, nullptr);
}
inline void DestroyComplete(WithElement<CEditControl>& edit) {
    S3RE_CALL(0x00421f30, msvc6::CompleteDestructor_421f30)(&edit, nullptr);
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
void DestroyGroupControl(Dialog* dialog) {
    S3RE_CALL(0x0041e210, CGroupControl_Destroy)(ElementPlace<CGroupControl>(dialog), nullptr);
}
template <typename Dialog>
void DestroyGroupAndControl(Dialog* dialog) {
    CScreenGroup* const group = dialog == nullptr ? nullptr : static_cast<CScreenGroup*>(dialog);
    S3RE_CALL(0x00416da0, CScreenGroup_Destroy)(ElementPlace(group), nullptr);
    S3RE_CALL(0x004180a0, CControl_Destroy)(ElementPlace<CControl>(dialog), nullptr);
}

// Deletes an object the dialog owns through its deleting destructor, if it
// has one.
template <typename Control>
void DeleteControl(Control* control) {
    if (control != nullptr) {
        control->Element()->Virtual().DeletingDestructor(1);
    }
}
// The same for an object whose own vtable starts with it: its class's
// deleting destructor, slot 0. A real C++ virtual class (Dirk::CMapFile)
// with `delete`, which calls slot 0 with flags 1 as the original; one not
// yet converted through slot 0 of its view (CStaticText: ElementVirtuals).
template <typename Object>
void DeleteOwned(Object* object) {
    if constexpr (std::is_polymorphic_v<Object>) {
        delete object;
    } else if (object != nullptr) {
        object->Virtual().DeletingDestructor(1);
    }
}

}  // namespace ui
}  // namespace s3re::game
