#pragma once

// The fields of the controls whose members other files call by our name
// (S3RE_CALL, game/call.h; standalone stage 3): CButton, CVScrollBar,
// CDropdown (ui_button_scroll.cpp), CUpDown (ui_updown.cpp), CListView's
// CColumn, CScreen's message queue and the static images
// (ui_control_members.cpp). Each struct is anchored where the member's
// `this` points; the offsets in the comments are from there. The members
// themselves are declared at the end.

#include "game/class_types.h"
#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

// CButton's own fields (from the object's start; its CControl part first).
struct ButtonFields {
    std::uint32_t vtable;           // 0x00
    std::uint32_t vbptr;            // 0x04
    std::uint32_t unk08;
    std::uint8_t disabled;          // 0x0c (CControl)
    std::uint8_t control0d[0x38 - 0x0d];
    std::uint32_t click_functor;    // 0x38 the listener notified on a click
    std::uint32_t press_functor;    // 0x3c called when the button is pressed
    std::uint32_t state_functor;    // 0x40 called when the pressed state ends
    std::uint32_t command_id;       // 0x44 posted as a type-0x40 message
    std::uint8_t toggle;            // 0x48 a toggle button
    std::uint8_t pressed;           // 0x49
    std::uint8_t checked;           // 0x4a
    std::uint8_t pad4b;

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Click();
    std::uintptr_t Construct(RECT rect, std::uint32_t toggle, std::uint32_t mostDerived);
    std::uint8_t IsChecked();
    std::uint32_t IsPressed() const;
    std::uint32_t KillFocus();
    std::uint32_t SetChecked(std::uint32_t checked);
    // </generated methods>
};
static_assert(offsetof(ButtonFields, disabled) == 0x0c);
static_assert(offsetof(ButtonFields, press_functor) == 0x3c);
static_assert(offsetof(ButtonFields, command_id) == 0x44);
static_assert(offsetof(ButtonFields, pressed) == 0x49);
static_assert(sizeof(ButtonFields) == 0x4c);

struct ScrollBarFields {
    std::uint32_t vtable;           // 0x00
    std::uint32_t vbptr;            // 0x04
    std::uint8_t unk08[0xb4 - 0x08];
    std::uint32_t scroll_functor;   // 0xb4 slot 0 gets (element, position)
    std::uint8_t unkb8[0x2e0 - 0xb8];
    std::int32_t range;             // 0x2e0
    std::int32_t position;          // 0x2e4
    std::int32_t page;              // 0x2e8 the visible part
};
static_assert(offsetof(ScrollBarFields, scroll_functor) == 0xb4);
static_assert(offsetof(ScrollBarFields, range) == 0x2e0);
static_assert(offsetof(ScrollBarFields, page) == 0x2e8);

struct CDropdown {
    std::uint32_t vtable;           // 0x000
    std::uint32_t vbptr;            // 0x004
    std::uint8_t unk008[0x38 - 0x08];
    std::uint32_t group_vtable;     // 0x038 the CScreenGroup part (AddChild, RemoveChild)
    std::uint8_t unk03c[0x1c8 - 0x3c];
    std::uint32_t list;             // 0x1c8 the drop list (a CListBox)
    std::uint32_t list_vbptr;       // 0x1cc
    std::uint8_t unk1d0[0x660 - 0x1d0];
    std::uint8_t open;              // 0x660 the list is shown
    std::uint8_t pad661[3];
    std::int32_t list_height;       // 0x664

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(const RECT* rect, std::uint32_t mostDerived);
    std::uint32_t OnArrowClicked(std::uint32_t arg2);
    std::uint32_t OnListSelect(std::uint32_t list, std::uint32_t index);
    std::uint32_t SetEnabled(std::uint32_t enabled);
    std::uint32_t SetItems(std::uintptr_t items);
    std::uint32_t SetSelection(std::uint32_t index);
    // </generated methods>
};
static_assert(offsetof(CDropdown, group_vtable) == 0x38);
static_assert(offsetof(CDropdown, list_vbptr) == 0x1cc);
static_assert(offsetof(CDropdown, open) == 0x660);
static_assert(offsetof(CDropdown, list_height) == 0x664);

struct CUpDown {
    std::uint32_t vtable;                // 0x000
    const std::int32_t* vbptr;           // 0x004 vbtable: [1] = offset of the CScreenElement part from +4
    std::uint8_t unk008[0xb4 - 0x08];    // the rest of the CGroupControl part
    std::uint32_t listener;              // 0x0b4 value-changed callback object (slot 0 gets the element)
    std::uint8_t text[0x44];             // 0x0b8 CStaticText showing the value
    std::uint32_t upButtonVtable;        // 0x0fc CImageButton "up" (image 0x2000a)
    const std::int32_t* upButtonVbptr;   // 0x100
    std::uint8_t unk104[0x17c - 0x104];
    std::uint32_t downButtonVtable;      // 0x17c CImageButton "down" (image 0x2000b)
    const std::int32_t* downButtonVbptr; // 0x180
    std::uint8_t unk184[0x1fc - 0x184];
    std::int32_t min;                    // 0x1fc
    std::int32_t max;                    // 0x200
    std::int32_t value;                  // 0x204

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(const RECT* rect, std::uint32_t minimum, std::uint32_t maximum, std::uint32_t mostDerived);
    std::int32_t GetValue();
    std::uint32_t OnButtonClicked(std::uintptr_t button);
    std::uint32_t OnResized(const RECT* rect, std::uint32_t arg3);
    std::uint32_t SetRange(std::int32_t min, std::int32_t max);
    std::uint32_t SetValue(std::int32_t value);
    std::uint32_t UpdateText();
    // </generated methods>
};
static_assert(offsetof(CUpDown, listener) == 0xb4);
static_assert(offsetof(CUpDown, text) == 0xb8);
static_assert(offsetof(CUpDown, upButtonVbptr) == 0x100);
static_assert(offsetof(CUpDown, downButtonVbptr) == 0x180);
static_assert(offsetof(CUpDown, min) == 0x1fc);
static_assert(offsetof(CUpDown, value) == 0x204);

struct ListColumn {  // CListView::CColumn
    std::uint32_t index;          // 0x00
    std::uint32_t type;           // 0x04 cell type
    std::uint32_t width;          // 0x08
    std::uint32_t unk0c;
    std::uint32_t tooltip_text;   // 0x10 text id
    std::uint32_t x;              // 0x14
    std::uint32_t click_listener; // 0x18
    std::uint32_t header;         // 0x1c the header CStaticText (owned)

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

struct ScreenQueue {  // CScreen, from the object's start
    std::uint8_t unk00[0x84];
    std::uint32_t message_count;  // 0x84
};

struct StaticFrameFields {  // CStaticImage / CStaticFrame / CStaticColorIndexedFrame
    std::uint8_t control[0x20];   // CStaticControl
    std::uint32_t value20;        // image / file
    std::uint32_t value24;        // frame
    std::uint32_t value28;
};

#pragma pack(pop)

// ui/ui_button_scroll.cpp
std::uint32_t __fastcall CButton_IsPressed(const ButtonFields* self, void*);
std::uint32_t __fastcall CButton_Click(ButtonFields* self, void*);
std::uint32_t __fastcall CButton_SetChecked(ButtonFields* self, void*, std::uint32_t checked);
std::uint32_t __fastcall CVScrollBar_SetPosition(ScrollBarFields* self, void*, std::int32_t position);
std::uint32_t __fastcall CVScrollBar_SetRange(ScrollBarFields* self, void*, std::int32_t position, std::int32_t range,
                                              std::int32_t page);
std::uint32_t __fastcall CDropdown_OnArrowClicked(CDropdown* self, void*, std::uint32_t);
// ui/ui_updown.cpp
std::uint32_t __fastcall CUpDown_SetValue(CUpDown* self, void* edx, std::int32_t value);
std::uint32_t __fastcall CUpDown_SetRange(CUpDown* self, void* edx, std::int32_t min, std::int32_t max);
std::uint32_t __fastcall CUpDown_UpdateText(CUpDown* self, void* edx);
// ui/ui_control_members.cpp
ListColumn* __fastcall CColumn_CopyConstruct(ListColumn* self, void*, ListColumn* other);
ListColumn* __fastcall CColumn_Assign(ListColumn* self, void*, ListColumn* other);
std::uint32_t __fastcall CColumn_Equal(const ListColumn* self, void*, const ListColumn* other);
std::uint32_t __fastcall CColumn_SetPosition(ListColumn* self, void*, std::uint32_t x, std::uint32_t y,
                                             std::uint32_t height);
std::uint32_t __fastcall CScreen_HasQueuedMessages(const ScreenQueue* self, void*);
StaticFrameFields* __fastcall CStaticImage_Construct(StaticFrameFields* self, void*, std::uint32_t rect,
                                                     std::uint32_t image);

}  // namespace s3re::game

#include "game/ui/list_column_methods.h"
#include "game/ui/up_down_methods.h"
#include "game/ui/button_methods.h"
#include "game/ui/dropdown_methods.h"
