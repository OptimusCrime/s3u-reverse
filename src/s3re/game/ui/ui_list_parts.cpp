// The constructors of CListView's columns and lines (Dirk\dialog.cpp,
// wip/dialog-r9). Both thiscall, EAX = this. Layouts in re/ui_classes.md.
//
// CListView::CColumn::CColumn (0x004274c0): (a, text, c, width, e) ret 0x14:
//   +0 = a, +4 = c, +8 = width, +0xc = e, +0x10..+0x1c = 0; then the
//   header: operator new(0x44) and CStaticText::CStaticText 0x41c3e0(&{0,
//   0, 10, 10}, text, font 0x25) (a null block gives 0), stored at +0x1c;
//   null: Win32::ThrowOutOfMemory 0x610960("lpHeading", dialog.cpp, 0x102d).
//   Then the header's slot 6 (SetFlag1F) with 1. If the constructor throws,
//   the block is freed (the compiler's unwind action; ours a __finally).
// CListView::CLine::CLine (0x004276d0): (a, b, flag) ret 0xc: +0 = a, +4 =
//   b, +8 = 0, the byte +0xc = flag, +0x10 = 0; then the line's group:
//   operator new(0xa0) and CScreenGroup::CScreenGroup 0x416c70(&{0, 0, 0,
//   0}, 1) at +0x10; null: ThrowOutOfMemory("lpGroup", dialog.cpp,
//   0x1079); then the group's element part (vbptr +4) slot 6 with 1.

#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::game {

namespace {

constexpr std::uint32_t kHeaderFont = 0x25;
constexpr std::int32_t kHeaderSize = 10;  // the header's initial rect {0, 0, 10, 10}

}  // namespace

// Purpose: Constructs a list view column and its header text.
ListColumn::ListColumn(std::uint32_t index, const msvc6::String* text, std::uint32_t type, std::uint32_t width,
                       std::uint32_t image)
    : index(index), type(type), width(static_cast<std::int32_t>(width)), image(image) {
    const PixelRect rect{0, 0, kHeaderSize, kHeaderSize};
    header = new ui::CStaticText(&rect, text, kHeaderFont);
    header->SetFlag1F(1);
}

// Purpose: Constructs a list view line and the group holding its cells.
ListLine::ListLine(std::uint32_t index, std::uint32_t height, std::uint32_t isHidden)
    : index(index), height(static_cast<std::int32_t>(height)), hidden(static_cast<std::uint8_t>(isHidden)) {
    const PixelRect rect{0, 0, 0, 0};
    cells = new ui::CScreenGroup(&rect);
    cells->Element()->SetFlag1F(1);
}

ListColumn::ListColumn(ListColumn&& other) noexcept { *this = std::move(other); }
ListColumn& ListColumn::operator=(ListColumn&& other) noexcept {
    if (this != &other) {
        index = other.index;
        type = other.type;
        width = other.width;
        image = other.image;
        tooltip_text = other.tooltip_text;
        x = other.x;
        click_listener = other.click_listener;
        header = std::exchange(other.header, nullptr);
    }
    return *this;
}
ListColumn::~ListColumn() { delete header; }

ListLine::ListLine(ListLine&& other) noexcept { *this = std::move(other); }
ListLine& ListLine::operator=(ListLine&& other) noexcept {
    if (this != &other) {
        index = other.index;
        height = other.height;
        y = other.y;
        hidden = other.hidden;
        cells = std::exchange(other.cells, nullptr);
    }
    return *this;
}
ListLine::~ListLine() {
    if (cells != nullptr) {
        delete cells->Element();
    }
}

S3RE_METHOD(0x004274a0, ListColumn::ListColumn);
S3RE_METHOD(0x004274c0, ListColumn::ListColumn);
S3RE_METHOD(0x004275a0, ListColumn::ListColumn);
S3RE_METHOD(0x00427600, ListColumn::operator=);
S3RE_METHOD(0x004275e0, ListColumn::~ListColumn);
S3RE_METHOD(0x004276b0, ListLine::ListLine);
S3RE_METHOD(0x004276d0, ListLine::ListLine);
S3RE_METHOD(0x004277a0, ListLine::ListLine);
S3RE_METHOD(0x00427800, ListLine::operator=);
S3RE_METHOD(0x004277d0, ListLine::~ListLine);

}  // namespace s3re::game
