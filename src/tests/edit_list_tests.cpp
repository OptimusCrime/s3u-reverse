// The menus' edit field and list box with a font whose letters are all 10 pixels wide (ui/ui_edit_text.cpp,
// ui_edit_setters.cpp, ui_list_items.cpp, ui_list_selection.cpp): what of a text or a list shows.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_message.h"
#include "portable/system/drawing_parts.h"
#include "tests/own_surface.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>

namespace s3re::game {
namespace {

constexpr int kLetterWidth = 10;
constexpr int kLetterHeight = 12;
constexpr int kLineSpace = 2;
constexpr int kLineHeight = kLetterHeight + kLineSpace;

class FixedWidths : public platform::Font {
public:
    FixedWidths() { glyph_.advance = kLetterWidth; }
    std::string Name() const override { return "Fixed"; }
    const platform::FontMetrics& Metrics() const override { return metrics_; }
    const platform::Glyph& Shape(unsigned char /*character*/, bool /*smooth*/) override { return glyph_; }
    int PairSpace(unsigned char /*first*/, unsigned char /*second*/) const override { return 0; }

private:
    platform::Glyph glyph_;
    platform::FontMetrics metrics_{kLetterHeight, kLetterHeight - 3, 3, kLineSpace, kLetterWidth,
                                   kLetterWidth,  kLetterHeight - 1, 1, 0};
};

class Controls : public testing::Test {
protected:
    Controls() {
        GivePixels(&surface_, 64, 64);
        g_dialogSurface = &surface_;
        font_.shapes = std::make_unique<FixedWidths>();
        for (void*& font : g_dialogFonts.get()) {
            font = reinterpret_cast<void*>(font_.handle);
        }
    }
    ~Controls() noexcept override {
        g_dialogSurface = nullptr;
        for (void*& font : g_dialogFonts.get()) {
            font = nullptr;
        }
    }

private:
    framework::CSurface surface_;
    portable::drawing::Font font_;
};

// --- The edit field: five letters fit.

constexpr std::uint8_t kBackspace = 8;
constexpr std::uint8_t kEnd = 0x23;
constexpr std::uint8_t kHome = 0x24;
constexpr std::uint8_t kLeft = 0x25;
constexpr std::uint8_t kRight = 0x27;
constexpr std::uint8_t kDelete = 0x2e;

class EditField : public Controls {
protected:
    ~EditField() noexcept override {}

    void Press(std::uint8_t key, int times = 1) {
        ui::Message message{};
        message.type = ui::message_type::kKeyDown;
        message.key = key;
        for (int i = 0; i < times; ++i) {
            edit_.OnKeyDown(message);
        }
    }
    bool Type(char16_t letter) {
        ui::Message message{};
        message.type = ui::message_type::kChar;
        message.key = static_cast<std::uint8_t>(letter);
        message.unk05[1] = static_cast<std::uint8_t>(letter);
        message.unk05[2] = static_cast<std::uint8_t>(letter >> 8);
        return edit_.OnChar(message);
    }
    // The letters that show.
    std::u16string Shown() const { return edit_.text.substr(static_cast<std::size_t>(edit_.first_visible), 5); }

    ui::CEditControl edit_{{100, 100, 100 + 5 * kLetterWidth, 120}, ""};
};

TEST_F(EditField, ALongTextScrollsInStepsOfThreeUntilTheCursorShows) {
    edit_.SetTextW(u"abcde");
    EXPECT_EQ(Shown(), u"abcde");
    edit_.SetTextW(u"abcdef");
    EXPECT_EQ(Shown(), u"def");
    edit_.SetTextW(u"abcdefghij");
    EXPECT_EQ(Shown(), u"ghij");
}

TEST_F(EditField, TheKeysMoveTheCursorAndTheTextFollows) {
    edit_.SetTextW(u"abcdefghij");
    Press(kHome);
    EXPECT_EQ(edit_.cursor, 0u);
    EXPECT_EQ(Shown(), u"abcde");
    Press(kLeft);
    EXPECT_EQ(edit_.cursor, 0u);
    Press(kRight, 5);
    EXPECT_EQ(Shown(), u"abcde");  // the cursor behind the last letter that fits
    Press(kRight);
    EXPECT_EQ(Shown(), u"defgh");
    Press(kEnd);
    EXPECT_EQ(edit_.cursor, 10u);
    EXPECT_EQ(Shown(), u"ghij");
    Press(kRight);
    EXPECT_EQ(edit_.cursor, 10u);
    Press(kLeft, 4);
    EXPECT_EQ(Shown(), u"ghij");
    Press(kLeft);  // in front of the first letter shown: three more than that
    EXPECT_EQ(edit_.cursor, 5u);
    EXPECT_EQ(Shown(), u"cdefg");
}

TEST_F(EditField, LettersGoInAndOutAtTheCursor) {
    for (const char16_t letter : {u'a', u'c', u'd'}) {
        EXPECT_TRUE(Type(letter));
    }
    Press(kLeft, 2);
    Type(u'b');
    EXPECT_EQ(edit_.text, u"abcd");
    EXPECT_EQ(edit_.cursor, 2u);
    Press(kDelete);
    EXPECT_EQ(edit_.text, u"abd");
    EXPECT_TRUE(Type(kBackspace));
    EXPECT_EQ(edit_.text, u"ad");
    EXPECT_EQ(edit_.cursor, 1u);
    Press(kHome);
    EXPECT_FALSE(Type(kBackspace));
    Press(kEnd);
    Press(kDelete);
    EXPECT_EQ(edit_.text, u"ad");
}

TEST_F(EditField, AFullFieldTakesNoMoreAndASetTextKeepsItsEnd) {
    edit_.SetMaxLength(4);
    edit_.SetTextW(u"abcdef");
    EXPECT_EQ(edit_.text, u"cdef");
    EXPECT_TRUE(Type(u'x'));
    EXPECT_EQ(edit_.text, u"cdef");
    edit_.SetMaxLength(2);
    EXPECT_EQ(edit_.text, u"ef");
}

TEST_F(EditField, ADisabledFieldCannotBeChanged) {
    edit_.SetTextW(u"abc");
    edit_.SetEnabled(false);
    EXPECT_FALSE(Type(u'x'));
    Press(kHome);
    Press(kDelete);
    EXPECT_EQ(edit_.text, u"abc");
}

TEST_F(EditField, AnAsciiFieldRefusesOtherLetters) {
    edit_.ascii_only = 1;
    EXPECT_FALSE(Type(0xe4));  // a with dots
    EXPECT_TRUE(Type(u'a'));
    EXPECT_EQ(edit_.text, u"a");
}

// --- The list: four lines fit between the 4 pixels left free above and below.

class List : public Controls {
protected:
    static constexpr std::int32_t kTop = 100;
    static constexpr std::int32_t kInset = 4;

    ~List() noexcept override {}

    void Fill(int count) {
        ui::CListBox::ItemVector items;
        for (int i = 0; i < count; ++i) {
            items.Append(std::to_string(i));
        }
        list_.SetItems(items);
    }
    bool HasScrollBar() { return list_.children.Contains(list_.scroll_bar.Element()); }
    void Click(int line) {
        ui::Message message{};
        message.type = ui::message_type::kLButtonDown;
        message.x = 120;
        message.y = static_cast<std::uint16_t>(kTop + kInset + line * kLineHeight + 1);
        list_.OnLButtonDown(message);
    }

    ui::CListBox list_{{100, kTop, 200, kTop + 2 * kInset + 4 * kLineHeight + 1}, 0};
};

TEST_F(List, TheScrollBarShowsWhenTheItemsDoNotFit) {
    EXPECT_EQ(list_.visible, 4);
    Fill(4);
    EXPECT_FALSE(HasScrollBar());
    Fill(5);
    EXPECT_TRUE(HasScrollBar());
    list_.Clear();
    EXPECT_FALSE(HasScrollBar());
    EXPECT_EQ(list_.GetSelection(), 0xffffffffu);
}

TEST_F(List, ASelectionOutOfSightIsScrolledToWithTwoLinesAboveIt) {
    Fill(20);
    list_.SetSelection(3, 1);
    EXPECT_EQ(list_.first_visible, 0);
    list_.SetSelection(4, 1);
    EXPECT_EQ(list_.first_visible, 2);
    list_.SetSelection(1, 1);
    EXPECT_EQ(list_.first_visible, 0);
    list_.SetSelection(12, 0);
    EXPECT_EQ(list_.first_visible, 0);  // not asked for
    list_.SelectString("10", 1);
    EXPECT_EQ(list_.GetSelection(), 10u);
    EXPECT_EQ(list_.first_visible, 8);
    list_.SelectString("not there", 1);
    EXPECT_EQ(list_.GetSelection(), 0xffffffffu);
    EXPECT_EQ(list_.first_visible, 8);
}

TEST_F(List, AClickSelectsTheLineUnderIt) {
    Fill(20);
    list_.SetSelection(10, 1);  // (the first line shown is 8)
    Click(0);
    EXPECT_EQ(list_.GetSelection(), 8u);
    Click(3);
    EXPECT_EQ(list_.GetSelection(), 11u);
    Fill(2);
    Click(1);
    EXPECT_EQ(list_.GetSelection(), 1u);
    Click(2);  // below the last item
    EXPECT_EQ(list_.GetSelection(), 0xffffffffu);
}

TEST_F(List, AFullListDropsItsOldestItems) {
    list_.max_items = 6;
    Fill(8);
    ASSERT_EQ(list_.items.size(), 6u);
    EXPECT_EQ(list_.items[0], "2");
    list_.AddItem("8", 1);
    ASSERT_EQ(list_.items.size(), 6u);
    EXPECT_EQ(list_.items[0], "3");
    EXPECT_EQ(list_.items[5], "8");
    EXPECT_GE(list_.first_visible + list_.visible, 6);  // the new one shows
}

}  // namespace
}  // namespace s3re::game
