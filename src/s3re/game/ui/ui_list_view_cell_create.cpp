#include "game/call.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

// dialog.cpp lines of the out-of-memory checks.

constexpr std::uint32_t kNone = 0xffffffffu;  // the constructors' "no image / colour" arguments
constexpr std::uint32_t kTextButtonStyle = 0x20001;

// The tail of the edit field and the image button (shared in the original):
// both are controls that tell the list view of a click.
ui::CScreenElement* FinishControl(ui::CListView* self, ui::CControl* control, ui::SenderCallback*& listener,
                                  std::uint32_t column) {
    listener = &self->cell_callback;
    control->SetTooltipTextId(ColumnAt(self, column).tooltip_text);
    return control == nullptr ? nullptr : control->Element();
}

}  // namespace

// Creates the control of one list view cell (by its column's type), places it and adds it to its line.
void ui::CListView::CreateCell(std::uint32_t line, std::uint32_t column) {
    const PixelRect& client = this->client;
    PixelRect rect;
    if (column == 0) {
        rect.left = client.left;
    } else {
        const ListColumn& previous = ColumnAt(this, column - 1);
        rect.left = ColumnAt(this, column - 1).width + previous.x;
    }
    rect.right = ColumnAt(this, column).width + rect.left;
    if (line == 0) {
        rect.top = client.top;
    } else {
        const ListLine& previous = LineAt(this, line - 1);
        rect.top = LineAt(this, line - 1).height + previous.y;
    }
    rect.bottom = LineAt(this, line).height + rect.top;

    ui::CScreenElement* cell = nullptr;
    switch (ColumnAt(this, column).type) {
    case kStaticTextColumn: {
        const std::string caption;
        cell = new ui::CStaticText(rect, caption, ColumnAt(this, column).image);
        break;
    }
    case kStaticImageColumn:
        cell = new ui::CStaticImage(rect, kNone);
        cell->MakeTransparent();
        break;
    case kEditColumn: {
        const std::string text = texts::kEmpty.c_str();
        auto* const edit = new ui::CEditControl(rect, text);
        edit->SetEnabled(true);
        cell = FinishControl(this, edit, edit->change_functor, column);
        break;
    }
    case kImageButtonColumn: {
        auto* const button = new ui::CImageButton(rect, ColumnAt(this, column).image, kNone, 0, 1, kNone);
        cell = FinishControl(this, button, button->click_functor, column);
        break;
    }
    case kTextImageButtonColumn: {
        const std::string caption;
        auto* const button = new ui::CTextButton(rect, caption, ColumnAt(this, column).image, kTextButtonStyle);
        cell = FinishControl(this, button, button->click_functor, column);
        break;
    }
    case kStaticFrameColumn:
        cell = new ui::CStaticFrame(rect, kNone, kNone);
        cell->MakeTransparent();
        break;
    case kUpDownColumn: {
        auto* const upDown = new CUpDown(rect, 0, 0);
        upDown->listener = &cell_callback;
        upDown->SetTooltipTextId(ColumnAt(this, column).tooltip_text);
        cell = upDown->Element();
        cell->MakeTransparent();
        break;
    }
    case kProgressColumn:
        cell = (new ui::CProgressBar(rect))->Element();
        cell->MakeTransparent();
        break;
    case kColorIndexedFrameColumn:
        cell = new ui::CStaticColorIndexedFrame(rect, kNone, kNone, 0u);
        cell->MakeTransparent();
        break;
    default: break;  // (no such type)
    }

    CellSlot(this, CellKey(line, column)).reset(cell);
    LineAt(this, line).cells->AddChild(cell);
}

S3RE_METHOD(0x00425ca0, ui::CListView::CreateCell);

}  // namespace s3re::game
