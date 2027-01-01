// The constructors of the list view's columns and lines.

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kHeaderFont = 0x25;
constexpr std::int32_t kHeaderSize = 10;  // the header's initial rect {0, 0, 10, 10}

}  // namespace

// Constructs a list view column and its header text.
ListColumn::ListColumn(std::uint32_t index, const std::string& text, std::uint32_t type, std::uint32_t width,
                       std::uint32_t image)
    : index(index), type(type), width(static_cast<std::int32_t>(width)), image(image) {
    const PixelRect rect{0, 0, kHeaderSize, kHeaderSize};
    header = std::make_unique<ui::CStaticText>(rect, text, kHeaderFont);
    header->MakeTransparent();
}

// Constructs a list view line and the group holding its cells.
ListLine::ListLine(std::uint32_t index, std::uint32_t height, std::uint32_t isHidden)
    : index(index), height(static_cast<std::int32_t>(height)), hidden(static_cast<std::uint8_t>(isHidden)) {
    const PixelRect rect{0, 0, 0, 0};
    cells = std::make_unique<ui::CScreenGroup>(rect);
    cells->Element()->MakeTransparent();
}

ListColumn::ListColumn(ListColumn&& other) noexcept = default;
ListColumn& ListColumn::operator=(ListColumn&& other) noexcept = default;
ListColumn::~ListColumn() = default;

ListLine::ListLine(ListLine&& other) noexcept = default;
ListLine& ListLine::operator=(ListLine&& other) noexcept = default;
ListLine::~ListLine() = default;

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
