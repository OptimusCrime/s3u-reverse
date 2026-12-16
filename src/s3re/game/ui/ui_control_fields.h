#pragma once

// The fields of the controls whose members other files call by our name
// (S3RE_CALL, game/call.h; standalone stage 3): CButton, CVScrollBar,
// CDropdown (ui_button_scroll.cpp), CUpDown (ui_updown.cpp), CListView's
// CColumn, CScreen's message queue and the static images
// (ui_control_members.cpp). Each struct is anchored where the member's
// `this` points; the offsets in the comments are from there. The members
// themselves are declared at the end.

#include "game/ui/screen_element_layout.h"
#include "game/class_types.h"
#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
struct CScreenElement;
}

namespace s3re::game {

#pragma pack(push, 1)

// CButton: a control that can be clicked.
struct CButton : ui::CControl {
    ui::CFunctor* click_functor;    // 0x38 the listener notified on a click
    ui::CFunctor* press_functor;    // 0x3c called when the button is pressed
    ui::CFunctor* state_functor;    // 0x40 called when the pressed state ends
    std::uint32_t command_id;       // 0x44 posted as a type-0x40 message
    std::uint8_t toggle;            // 0x48 a toggle button
    std::uint8_t pressed;           // 0x49
    std::uint8_t checked;           // 0x4a
    std::uint8_t pad4b;

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Click();
    std::uintptr_t Construct(RECT rect, std::uint32_t toggle, std::uint32_t mostDerived);
    std::uint32_t Destroy();
    std::uint8_t IsChecked();
    std::uint32_t IsPressed() const;
    std::uint32_t KillFocus();
    std::uint32_t OnLButtonDown(s3re::game::ui::Message message);
    std::uint32_t OnLButtonUp(s3re::game::ui::Message arg2);
    std::uint32_t OnMouseLeave(s3re::game::ui::Message message);
    std::uint32_t SetChecked(std::uint32_t checked);
    // </generated methods>
};
static_assert(offsetof(CButton, press_functor) == 0x3c);
static_assert(offsetof(CButton, command_id) == 0x44);
static_assert(offsetof(CButton, pressed) == 0x49);
static_assert(sizeof(CButton) == 0x4c);

struct ListColumn {  // CListView::CColumn
    std::uint32_t index;          // 0x00
    std::uint32_t type;           // 0x04 cell type
    std::int32_t width;           // 0x08
    std::uint32_t image;          // 0x0c the cells' font or image
    std::uint32_t tooltip_text;   // 0x10 text id
    std::int32_t x;               // 0x14
    ui::CFunctor* click_listener; // 0x18
    s3re::game::ui::CScreenElement* header;         // 0x1c the header CStaticText (owned)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ListColumn* Assign(s3re::game::ListColumn* other);
    std::uintptr_t ConstructDefault();
    s3re::game::ListColumn* CopyConstruct(s3re::game::ListColumn* other);
    std::uint32_t Destroy();
    std::uint32_t Equal(const s3re::game::ListColumn* other) const;
    std::uint32_t SetPosition(std::uint32_t x, std::uint32_t y, std::uint32_t height);
    std::uint32_t SetTooltipTextId(std::uint32_t textId);
    // </generated methods>
};
static_assert(sizeof(ListColumn) == 0x20);

struct ListLine {  // CListView::CLine
    std::uint32_t index;        // 0x00
    std::int32_t height;        // 0x04
    std::int32_t y;             // 0x08
    std::uint8_t hidden;        // 0x0c not shown and cannot be selected
    std::uint8_t pad0d[3];
    ui::CScreenGroup* cells;    // 0x10 the group holding the line's cells (owned)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ListLine* Assign(s3re::game::ListLine* other);
    std::uintptr_t ConstructDefault();
    s3re::game::ListLine* CopyConstruct(s3re::game::ListLine* other);
    std::uint32_t Destroy();
    // </generated methods>
};
static_assert(sizeof(ListLine) == 0x14);

struct ScreenQueue {  // CScreen, from the object's start
    std::uint8_t unk00[0x84];
    std::uint32_t message_count;  // 0x84
};

#pragma pack(pop)

// ui/ui_button_scroll.cpp
std::uint32_t __fastcall CButton_IsPressed(const CButton* self, void*);
std::uint32_t __fastcall CButton_Click(CButton* self, void*);
std::uint32_t __fastcall CButton_SetChecked(CButton* self, void*, std::uint32_t checked);
// ui/ui_control_members.cpp
ListColumn* __fastcall CColumn_CopyConstruct(ListColumn* self, void*, ListColumn* other);
ListColumn* __fastcall CColumn_Assign(ListColumn* self, void*, ListColumn* other);
std::uint32_t __fastcall CColumn_Equal(const ListColumn* self, void*, const ListColumn* other);
std::uint32_t __fastcall CColumn_SetPosition(ListColumn* self, void*, std::uint32_t x, std::uint32_t y,
                                             std::uint32_t height);
std::uint32_t __fastcall CScreen_HasQueuedMessages(const ScreenQueue* self, void*);
}  // namespace s3re::game

#include "game/ui/list_column_methods.h"
#include "game/ui/list_line_methods.h"
#include "game/ui/button_methods.h"
