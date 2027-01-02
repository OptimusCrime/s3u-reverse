#pragma once

// Controls whose members other files call: CButton, CVScrollBar, CDropdown, CUpDown, CListView's CColumn, CScreen's
// message queue and the static images.

#include "containers/vector.h"
#include "game/ui/screen_element_layout.h"
#include "game/class_types.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game::ui {
struct CScreenElement;
}

namespace s3re::game {

// A control that can be clicked.
struct CButton : ui::CControl {
    CButton(PixelRect place, int isToggle);  // 0x41a830
    ~CButton() noexcept(false) override;     // 0x41a900
    void KillFocus() override;               // 0x41aa40
    // A plain button draws nothing (a shared empty function), not even
    // CControl's background.
    void Draw(framework::CSurface* /*surface*/, const PixelRect& /*a*/, const PixelRect& /*b*/) override {}  // 0x41abd0
    bool OnLButtonDown(ui::Message message) override;                                                        // 0x41aaa0
    bool OnLButtonUp(ui::Message message) override;                                                          // 0x41ab10
    void OnMouseLeave(ui::Message message) override;                                                         // 0x41ab70

    ui::SenderCallback* click_functor;  // 0x38 the listener notified on a click
    ui::SenderCallback* press_functor;  // 0x3c called when the button is pressed
    ui::SenderCallback* state_functor;  // 0x40 called when the pressed state ends
    int command_id;                     // 0x44 posted as a type-0x40 message
    std::uint8_t toggle;                // 0x48 a toggle button
    std::uint8_t pressed;               // 0x49
    std::uint8_t checked;               // 0x4a
    std::uint8_t pad4b;

    void Click();
    bool IsChecked();
    bool IsPressed() const;
    void SetChecked(bool checked);
};

struct ListColumn {  // CListView::CColumn
    static constexpr int kNoIndex = -1;

    ListColumn() = default;  // 0x4274a0
    ListColumn(int index, const std::string& text, int type, int width,
               int image);  // 0x4274c0: with its header text
    // It takes the header over (0x4275a0, 0x427600).
    ListColumn(ListColumn&& other) noexcept;
    ListColumn& operator=(ListColumn&& other) noexcept;
    ~ListColumn();  // 0x4275e0
    bool operator==(const ListColumn& other) const { return index == other.index; }

    int index = kNoIndex;                        // 0x00
    int type = 0;                                // 0x04 cell type
    int width = 0;                               // 0x08
    int image = 0;                               // 0x0c the cells' font or image
    int tooltip_text = 0;                        // 0x10 text id
    int x = 0;                                   // 0x14
    ui::CellCallback* click_listener = nullptr;  // 0x18
    std::unique_ptr<ui::CScreenElement> header;  // 0x1c the header CStaticText

    void SetPosition(int x, int y, int height);
    void SetTooltipTextId(int textId);
};

struct ListLine {  // CListView::CLine
    static constexpr int kNoIndex = -1;

    ListLine() = default;                           // 0x4276b0
    ListLine(int index, int height, int isHidden);  // 0x4276d0: with an empty group
    // It takes the group over (0x4277a0, 0x427800).
    ListLine(ListLine&& other) noexcept;
    ListLine& operator=(ListLine&& other) noexcept;
    ~ListLine();  // 0x4277d0
    bool operator==(const ListLine& other) const { return index == other.index; }

    int index = kNoIndex;                     // 0x00
    int height = 0;                           // 0x04
    int y = 0;                                // 0x08
    std::uint8_t hidden = 0;                  // 0x0c not shown and cannot be selected
    std::unique_ptr<ui::CScreenGroup> cells;  // 0x10 the group holding the line's cells
};

using ColumnVector = containers::Vector<ListColumn>;
using LineVector = containers::Vector<ListLine>;

}  // namespace s3re::game
