// Filling the list controls: a list box's items, a dropdown's items and selection, a progress bar's value.

#include "game/ui/ui_dialog_setters.h"
#include "game/ui/ui_static_text.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, Slot, CallAt, InlineIndex, the vector offsets

constexpr std::uint32_t kNoMaximum = 0xffffffffu;
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::int32_t kScrollMargin = 2;     // lines kept visible above an item scrolled to
constexpr std::uint32_t kLineHeightFont = 2;  // CScreenElement::GetLineHeight's font of the dropdown
constexpr std::uint32_t kEmptyListLines = 3;  // the drop list's height without items
constexpr std::size_t kTextBufferSize = 1024;

// Unless the range is fixed, the range follows the item count; then the
// scroll bar's SetRange.
void UpdateRange(ui::CListBox* self, std::uint32_t position) {
    if (self->fixed_range == 0) {
        self->range = static_cast<std::int32_t>(self->items.size());
    }
    self->scroll_bar.SetRange(static_cast<std::int32_t>(position), self->range, self->visible);
}

}  // namespace

// Replaces a list box's items (map lists, player lists), dropping the oldest beyond its maximum; clears the selection.
void ui::CListBox::SetItems(const ItemVector& items) {
    selection = static_cast<std::int32_t>(kNoSelection);
    if (&this->items != &items) {
        this->items = items;
    }
    if (max_items != kNoMaximum) {
        while (this->items.size() > max_items) {
            this->items.RemoveAt(0);
        }
    }
    UpdateRange(this, 0);
    UpdateLayout();
}

// Appends an item to a list box (chat lines, messages), dropping the oldest beyond its maximum, and optionally scrolls
// it into view.
void ui::CListBox::AddItem(const std::string* item, std::uint32_t scrollTo) {
    auto index = static_cast<std::int32_t>(items.size());
    items.Append(*item);
    const std::uint32_t maximum = max_items;
    if (maximum != kNoMaximum && items.size() > maximum) {
        items.RemoveAt(0);
        --index;
    }
    UpdateRange(this, static_cast<std::uint32_t>(first_visible));
    if (static_cast<std::uint8_t>(scrollTo) != 0) {
        const std::int32_t position = first_visible;
        const std::int32_t page = visible;
        const auto end =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(position) + static_cast<std::uint32_t>(page));
        if (index < position || index >= end) {
            const std::int32_t margin = page > kScrollMargin ? kScrollMargin : page;
            const auto target =
                static_cast<std::int32_t>(static_cast<std::uint32_t>(index) - static_cast<std::uint32_t>(margin));
            CListBox_ScrollTo(this, target < 0 ? 0u : static_cast<std::uint32_t>(target));
        }
    }
    UpdateLayout();
}

// Selects an entry of a dropdown (map size, race, ...) and shows it in its field.
void CDropdown::SetSelection(std::uint32_t index) {
    list.SetSelection(index, 1);
    edit.SetText(&list.GetItems().At(static_cast<std::int32_t>(list.GetSelection())));
}

// Fills a dropdown's list and shows its first entry (or nothing).
void CDropdown::SetItems(const ui::CListBox::ItemVector& items) {
    list.SetItems(items);
    list.listener = &list_callback;
    arrow.click_functor = &arrow_callback;
    const std::uint32_t count = items.size();
    if (count != 0) {
        const std::uint32_t height = Element()->GetLineHeight(kLineHeightFont);
        list_height = static_cast<std::int32_t>(height * count);
        edit.SetText(&items[0]);
        list.SetSelection(0, 1);
        return;
    }
    const std::string empty = texts::kEmpty.c_str();
    edit.SetText(&empty);
    const std::uint32_t height = Element()->GetLineHeight(kLineHeightFont);
    list_height = static_cast<std::int32_t>(height * kEmptyListLines);
}

// Shows a progress bar's value (and its number); the bar fills value / maximum.
void ui::CProgressBar::SetProgress(std::uint32_t maximum, std::uint32_t value) {
    this->value = value;
    this->maximum = maximum;
    char buffer[kTextBufferSize];
    msvc6::Sprintf(buffer, texts::kIntFormat.c_str(), value);
    const std::string argument = buffer;
    CStaticText_SetText(&text, argument);
}

S3RE_METHOD(0x0041f0f0, ui::CListBox::SetItems);
S3RE_METHOD(0x0041f250, ui::CListBox::AddItem);
S3RE_METHOD(0x00422120, CDropdown::SetSelection);
S3RE_METHOD(0x004221d0, CDropdown::SetItems);
S3RE_METHOD(0x00423160, ui::CProgressBar::SetProgress);

}  // namespace s3re::game
