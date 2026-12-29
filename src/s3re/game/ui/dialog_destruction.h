#pragma once

// The destruction of the controls that are members of a dialog. The
// compiler inlined the destructors to different depths, and the functions
// called are part of what the tests compare, so there is a function for
// each form; they all destroy the member completely.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {
// msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
void CButton_Destroy(ui::ElementThis<CButton>* self, void*);          // ui/button.cpp
void CControl_Destroy(ui::ElementThis<ui::CControl>* self, void*);                  // ui/control.cpp
void CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self, void*);     // ui/ui_group_members.cpp
void CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void*);    // ui/ui_control_destructors.cpp
void CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void*);      // ui/ui_control_destructors.cpp
void CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void*);          // ui/ui_control_destructors.cpp
void CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void*);        // ui/ui_control_destructors.cpp
void CListBox_Destroy(ui::ElementThis<ui::CListBox>* self, void*);                       // ui/ui_list_destructors.cpp
void CListView_Destroy(ui::ElementThis<ui::CListView>* self, void*);                      // ui/ui_list_destructors.cpp
void CEditControl_Destroy(ui::ElementThis<ui::CEditControl>* self, void*);                   // ui/ui_list_destructors.cpp
void CTextButton_Destroy(ui::ElementThis<ui::CTextButton>* self, void*);                    // ui/ui_list_destructors.cpp
void CDropdown_Destroy(ui::ElementThis<CDropdown>* self, void*);                      // ui/ui_list_destructors.cpp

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

// A member with its own class's destructor called.
#define S3RE_DESTROY_CONTROL(Control, address)                                        \
    inline void DestroyControl(WithElement<Control>& control) {                       \
        Control##_Destroy(ElementPlace<Control>(&control), nullptr); \
        CompleteElement(control).Destroy();                                           \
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

}  // namespace ui
}  // namespace s3re::game
