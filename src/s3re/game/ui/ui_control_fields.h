#pragma once

// The fields of the controls whose members other files call by our name
// (standalone stage 3): CButton, CVScrollBar,
// CDropdown (ui_button_scroll.cpp), CUpDown (ui_updown.cpp), CListView's
// CColumn, CScreen's message queue and the static images
// (ui_control_members.cpp). Each struct is anchored where the member's
// `this` points; the offsets in the comments are from there. The members
// themselves are declared at the end.

#include "game/ui/screen_element_layout.h"
#include "game/class_types.h"
#include "watcom/value_vector.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
struct CScreenElement;
}

namespace s3re::game {

// CButton (vtables 0x655f00, the element's 0x655e7c): a control that can be
// clicked.
struct CButton : ui::CControl {
    CButton(PixelRect place, std::uint32_t isToggle);  // 0x41a830
    virtual ~CButton() noexcept(false);                // 0x41a900
    std::uint32_t KillFocus() override;                // slot 4: 0x41aa40
    // A plain button draws nothing (a shared empty function), not even
    // CControl's background.
    std::uint32_t Draw(framework::CSurface* /*surface*/, const PixelRect* /*a*/, const PixelRect* /*b*/) override {
        return 0;
    }  // slot 10: 0x41abd0
    std::uint32_t OnLButtonDown(ui::Message message) override;  // slot 12: 0x41aaa0
    std::uint32_t OnLButtonUp(ui::Message message) override;    // slot 13: 0x41ab10
    std::uint32_t OnMouseLeave(ui::Message message) override;   // slot 24: 0x41ab70

    ui::SenderCallback* click_functor;  // 0x38 the listener notified on a click
    ui::SenderCallback* press_functor;  // 0x3c called when the button is pressed
    ui::SenderCallback* state_functor;  // 0x40 called when the pressed state ends
    std::uint32_t command_id;           // 0x44 posted as a type-0x40 message
    std::uint8_t toggle;                // 0x48 a toggle button
    std::uint8_t pressed;               // 0x49
    std::uint8_t checked;               // 0x4a
    std::uint8_t pad4b;

    void Click();
    std::uint8_t IsChecked();
    std::uint32_t IsPressed() const;
    void SetChecked(std::uint32_t checked);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CButton, press_functor) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(CButton, command_id) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(CButton, pressed) == 0x49);
static_assert(sizeof(void*) != 4 || sizeof(CButton) == 0x70);

struct ListColumn {  // CListView::CColumn
    static constexpr std::uint32_t kNoIndex = 0xffffffffu;

    ListColumn() = default;  // 0x4274a0
    ListColumn(std::uint32_t index, const msvc6::String* text, std::uint32_t type, std::uint32_t width,
               std::uint32_t image);  // 0x4274c0: with its header text
    // It takes the header over (0x4275a0, 0x427600). The assignment doesn't delete its own.
    ListColumn(ListColumn&& other) noexcept;
    ListColumn& operator=(ListColumn&& other) noexcept;
    ~ListColumn();  // 0x4275e0
    bool operator==(const ListColumn& other) const { return index == other.index; }

    std::uint32_t index = kNoIndex;                    // 0x00
    std::uint32_t type = 0;                            // 0x04 cell type
    std::int32_t width = 0;                            // 0x08
    std::uint32_t image = 0;                           // 0x0c the cells' font or image
    std::uint32_t tooltip_text = 0;                    // 0x10 text id
    std::int32_t x = 0;                                // 0x14
    ui::CellCallback* click_listener = nullptr;        // 0x18
    s3re::game::ui::CScreenElement* header = nullptr;  // 0x1c the header CStaticText (owned)

    void SetPosition(std::uint32_t x, std::uint32_t y, std::uint32_t height);
    void SetTooltipTextId(std::uint32_t textId);
};
static_assert(sizeof(void*) != 4 || sizeof(ListColumn) == 0x20);

struct ListLine {  // CListView::CLine
    static constexpr std::uint32_t kNoIndex = 0xffffffffu;

    ListLine() = default;                                                         // 0x4276b0
    ListLine(std::uint32_t index, std::uint32_t height, std::uint32_t isHidden);  // 0x4276d0: with an empty group
    // It takes the group over (0x4277a0, 0x427800). The assignment doesn't delete its own.
    ListLine(ListLine&& other) noexcept;
    ListLine& operator=(ListLine&& other) noexcept;
    ~ListLine();  // 0x4277d0
    bool operator==(const ListLine& other) const { return index == other.index; }

    std::uint32_t index = kNoIndex;     // 0x00
    std::int32_t height = 0;            // 0x04
    std::int32_t y = 0;                 // 0x08
    std::uint8_t hidden = 0;            // 0x0c not shown and cannot be selected
    ui::CScreenGroup* cells = nullptr;  // 0x10 the group holding the line's cells (owned)
};
static_assert(sizeof(void*) != 4 || sizeof(ListLine) == 0x14);

using ColumnVector = watcom::WCValOrderedVector<ListColumn>;
using LineVector = watcom::WCValOrderedVector<ListLine>;

}  // namespace s3re::game

#include "game/ui/button_methods.h"
