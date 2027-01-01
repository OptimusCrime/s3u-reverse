// The menus' elements without drawing them (ui/screen_element.cpp, ui_group_children.cpp, ui_dialog_focus.cpp,
// ui_button_scroll.cpp): who gets a message, the focus, buttons and the scroll bar.

#include "game/graphics/gfx_records.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/ui_message.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>

namespace s3re::game {
namespace {

namespace type = ui::message_type;
using ui::Message;

constexpr std::uint8_t kTab = 9;
constexpr std::uint8_t kEnter = 13;
constexpr std::uint8_t kEscape = 27;

Message Key(std::uint8_t key, bool shift = false) {
    Message message{};
    message.type = type::kKeyDown;
    message.flags = shift ? 1 : 0;
    message.key = key;
    return message;
}
Message Mouse(std::uint8_t what, std::uint16_t x, std::uint16_t y) {
    Message message{};
    message.type = what;
    message.x = x;
    message.y = y;
    return message;
}

// A screen with a dialog at (100, 100) to (300, 200): three buttons side by side, a label between the first two.
class Dialogs : public testing::Test {
protected:
    Dialogs() {
        first.command_id = 1;
        second.command_id = 2;
        third.command_id = 3;
        for (ui::CScreenElement* const child :
             std::initializer_list<ui::CScreenElement*>{first.Element(), &label, second.Element(), third.Element()}) {
            dialog.AddChild(child);
        }
        screen.AddChild(dialog.Element());
    }
    ~Dialogs() noexcept override = default;  // (the elements' own destructors may throw)

    // The command that waits for the screen; 0: none.
    std::uint32_t Command() {
        if (screen.messages.empty()) {
            return 0;
        }
        const Message message = screen.messages.front();
        screen.messages.pop_front();
        return message.type == type::kCommand ? message.command : 0xffffffff;
    }

    // (the elements leave their parent when they go: the children first)
    ui::CScreen screen;
    ui::CDialog dialog{{100, 100, 300, 200}, {}};
    ui::CStaticControl label{{150, 110, 160, 130}};
    CButton first{{110, 110, 140, 130}, 0};
    CButton second{{170, 110, 200, 130}, 0};
    CButton third{{210, 110, 240, 130}, 1};
};

TEST_F(Dialogs, TabGoesRoundTheControls) {
    screen.OnMessage(Key(kTab));
    EXPECT_EQ(first.Element(), dialog.focus);
    screen.OnMessage(Key(kTab));
    EXPECT_EQ(second.Element(), dialog.focus);  // not the label
    EXPECT_EQ(1, second.Element()->has_focus);
    EXPECT_EQ(0, first.Element()->has_focus);
    screen.OnMessage(Key(kTab));
    screen.OnMessage(Key(kTab));
    EXPECT_EQ(first.Element(), dialog.focus);
    screen.OnMessage(Key(kTab, true));
    EXPECT_EQ(third.Element(), dialog.focus);
}

TEST_F(Dialogs, EnterAndEscapePressTheirButtons) {
    screen.OnMessage(Key(kEnter));
    EXPECT_EQ(0u, Command());
    dialog.SetDefaultButton(&first);
    dialog.SetCancelButton(&second);
    screen.OnMessage(Key(kEnter));
    EXPECT_EQ(1u, Command());
    screen.OnMessage(Key(kEscape));
    EXPECT_EQ(2u, Command());
    EXPECT_EQ(0u, Command());
}

TEST_F(Dialogs, AClickIsPressingAndReleasing) {
    screen.OnMessage(Mouse(type::kLButtonDown, 170, 110));
    EXPECT_TRUE(second.IsPressed());
    EXPECT_EQ(0u, Command());
    screen.OnMessage(Mouse(type::kLButtonUp, 199, 129));
    EXPECT_FALSE(second.IsPressed());
    EXPECT_EQ(2u, Command());
    screen.OnMessage(Mouse(type::kLButtonUp, 199, 129));  // not pressed there
    EXPECT_EQ(0u, Command());
}

TEST_F(Dialogs, LeavingAButtonTakesThePressBack) {
    screen.OnMessage(Mouse(type::kMouseMove, 180, 120));
    screen.OnMessage(Mouse(type::kLButtonDown, 180, 120));
    screen.OnMessage(Mouse(type::kMouseMove, 200, 120));  // the right edge is outside
    EXPECT_FALSE(second.IsPressed());
    screen.OnMessage(Mouse(type::kMouseMove, 180, 120));
    screen.OnMessage(Mouse(type::kLButtonUp, 180, 120));
    EXPECT_EQ(0u, Command());
}

TEST_F(Dialogs, ADisabledButtonStaysAsItIs) {
    dialog.SetEnabled(false);  // with all controls in it
    screen.OnMessage(Mouse(type::kLButtonDown, 180, 120));
    EXPECT_FALSE(second.IsPressed());
    dialog.SetEnabled(true);
    screen.OnMessage(Mouse(type::kLButtonDown, 180, 120));
    EXPECT_TRUE(second.IsPressed());
}

TEST_F(Dialogs, ASwitchKeepsItsState) {
    third.SetChecked(true);
    EXPECT_TRUE(third.IsChecked());
    EXPECT_EQ(3u, Command());
    third.SetChecked(true);  // no change, no command
    EXPECT_EQ(0u, Command());
    third.Click();
    EXPECT_FALSE(third.IsChecked());
    first.SetChecked(true);  // no switch
    EXPECT_FALSE(first.IsChecked());
}

TEST_F(Dialogs, AModalDialogTakesEverything) {
    screen.OnMessage(Key(kTab));
    {
        ui::CDialog question({400, 100, 500, 200}, {});
        CButton yes({410, 110, 440, 130}, 0);
        yes.command_id = 9;
        question.AddChild(yes.Element());
        screen.PushModal(question.Element());
        screen.OnMessage(Mouse(type::kLButtonDown, 180, 120));
        EXPECT_FALSE(second.IsPressed());
        screen.OnMessage(Mouse(type::kLButtonDown, 410, 110));
        screen.OnMessage(Mouse(type::kLButtonUp, 410, 110));
        EXPECT_EQ(9u, Command());
        screen.PopModal(question.Element());
        EXPECT_EQ(1u, screen.children.size());
    }
    screen.OnMessage(Mouse(type::kLButtonDown, 180, 120));
    EXPECT_TRUE(second.IsPressed());
}

TEST_F(Dialogs, ChildrenMoveWithTheirDialog) {
    dialog.MoveBy(5, -10);
    EXPECT_EQ(175, second.rect.left);
    EXPECT_EQ(120, second.rect.bottom);
    EXPECT_TRUE(dialog.ContainsPoint(304, 189));
    EXPECT_FALSE(dialog.ContainsPoint(305, 189));
}

// --- the scroll bar

class ScrollBar : public testing::Test {
protected:
    // A list of 100 lines of which 10 are seen.
    ScrollBar() { bar.SetRange(0, 100, 10); }
    ~ScrollBar() noexcept override = default;  // (the elements' own destructors may throw)

    std::uint32_t ClickAt(std::int32_t y) {
        bar.OnLButtonDown(
            Mouse(type::kLButtonDown, static_cast<std::uint16_t>(bar.track.left), static_cast<std::uint16_t>(y)));
        return bar.GetPosition();
    }

    CVScrollBar bar{{20, 100, 40, 400}};
};

TEST_F(ScrollBar, StaysInItsRange) {
    bar.ScrollBy(-1);
    EXPECT_EQ(0u, bar.GetPosition());
    bar.ScrollBy(85);
    EXPECT_EQ(85u, bar.GetPosition());
    bar.ScrollBy(85);
    EXPECT_EQ(90u, bar.GetPosition());  // the last ten
    bar.ScrollBy(-100);
    EXPECT_EQ(0u, bar.GetPosition());
}

TEST_F(ScrollBar, AShortListDoesntScroll) {
    bar.SetRange(0, 5, 10);
    bar.ScrollBy(1);
    EXPECT_EQ(0u, bar.GetPosition());
}

TEST_F(ScrollBar, AClickPutsThePageAroundIt) {
    const std::int32_t height = bar.track.bottom - bar.track.top;
    EXPECT_EQ(45u, ClickAt(bar.track.top + height / 2));
    EXPECT_EQ(0u, ClickAt(bar.track.top));
    EXPECT_EQ(90u, ClickAt(bar.track.bottom - 1));
    EXPECT_EQ(90u, ClickAt(bar.track.bottom));  // the button below
}

}  // namespace
}  // namespace s3re::game
