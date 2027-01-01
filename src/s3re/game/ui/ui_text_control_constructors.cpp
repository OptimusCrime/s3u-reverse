// Constructors of CStaticSurface, CEditControl, CTextView, CListBox and CDropdown.

#include "game/ui/screen_element.h"
#include "game/graphics/direct_draw.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/list_view_access.h"
#include "game/ui/text_by_id.h"
#include "game/ui/ui_dialog_gdi.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/drawing.h"
#include "system/fonts.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game::framework {
struct CSurface;
}  // namespace s3re::game::framework
namespace s3re::game::ui {
struct CScreenElement;
}  // namespace s3re::game::ui

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*

constexpr std::int32_t kSideButtonWidth = 12;  // the scroll bars' and the arrow's width
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// Wraps around on overflow, as the original.
std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t Minus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

// Where a text view or list box has its scroll bar and a dropdown its arrow.
PixelRect ScrollBarPlace(const PixelRect& rect) {
    return {Minus(rect.right, kSideButtonWidth), rect.top, rect.right, rect.bottom};
}

// The drawer that owns the dialog surface.
framework::CDirectDraw* CSimpleSurface_GetOwner(const framework::CSimpleSurface* self) { return self->owner; }

framework::CDirectDraw* DialogDirectDraw() { return CSimpleSurface_GetOwner(Dialog_Surface()); }

// The same as the game drawer.
framework::CGameDrawer* GameDrawer() { return dynamic_cast<framework::CGameDrawer*>(DialogDirectDraw()); }

// CStaticSurface's.
constexpr std::uint32_t kBltFxBytes = sizeof(ddraw::BltFx);  // 100

// CEditControl's.
constexpr std::uint32_t kNone = 0xffffffffu;

// CTextView's.
constexpr std::uint32_t kWrappedFormat = 0x2810;    // DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kSingleLineFormat = 0x810;  // DT_NOPREFIX | DT_EDITCONTROL
constexpr std::uint32_t kTextViewLineFont = 5;      // GetLineHeight's argument
constexpr std::int32_t kTextInset = 4;

// CListBox's.
constexpr std::int32_t kNoSelection = -1;
constexpr std::uint32_t kFixedRangeFlag = 1;
constexpr std::uint32_t kNoScrollBarFlag = 2;
constexpr std::uint32_t kDisabledFlag = 4;
constexpr std::uint32_t kListBoxFont = 2;  // Dialog::Font(2), iFontTypeListBox
constexpr std::uint32_t kLineSelectFont = 0x933;
constexpr std::uint32_t kLineTextMetrics = 0x934;

// CDropdown's.
constexpr std::int32_t kFieldArrowGap = 14;
constexpr std::uint32_t kArrowImage = 0x20009;
constexpr std::int32_t kListLeftInset = 4;
constexpr std::int32_t kListTopGap = 2;
constexpr std::int32_t kListRightInset = 10;
constexpr std::int32_t kListHeight = 40;
constexpr std::uint32_t kListFlags = kNoScrollBarFlag;

}  // namespace

// Builds a static control that shows an off-screen surface of its own size (probably a map preview in the menus),
// cleared to colour 0 and registered with the game drawer (so it is restored with the others).
ui::CStaticSurface::CStaticSurface(const PixelRect& place)
    : CStaticControl(place), surface(std::make_unique<framework::COffscreenSurface>()) {
    framework::CDirectDraw* const directDraw = DialogDirectDraw();
    surface->SetDirectDraw(directDraw);
    surface->Create(static_cast<std::uint32_t>(Minus(place.right, place.left)),
                    static_cast<std::uint32_t>(Minus(place.bottom, place.top)));
    GameDrawer()->AddSurface(surface.get());
    std::uint8_t fx[kBltFxBytes] = {};
    const std::uint32_t size = kBltFxBytes;
    std::memcpy(fx, &size, 4);
    surface->DDBlt(nullptr, nullptr, nullptr, ddraw::kBltColorFill, fx);
}

// Destroys a surface control: takes its off-screen surface off the game drawer's list and frees it.
ui::CStaticSurface::~CStaticSurface() noexcept(false) { GameDrawer()->RemoveSurface(surface.get()); }

// The cursor stands behind the start text; no length limit.
ui::CEditControl::CEditControl(PixelRect place, const std::string& startText) : CScreenElement(place), CControl(place) {
    change_functor = nullptr;
    reject_functor = nullptr;
    unk40 = kNone;
    cursor_keys = 1;
    ascii_only = 0;
    any_character = 0;
    password = 0;
    clear_on_delete = 0;
    text = NarrowToWideString(startText);
    first_visible = 0;
    cursor = static_cast<std::uint32_t>(startText.size());
    max_length = kNone;
}

// Builds a multi-line text display with a scroll bar (the lobby chat, mission texts), empty; word wrap unless flags bit
// 0 is set.
ui::CTextView::CTextView(const PixelRect& place, std::uint32_t flags)
    : CGroupControl(place),
      scroll_listener(nullptr),
      background_colour(0),
      scroll_bar(ScrollBarPlace(place), 0),
      scroll_callback(this, ui::On<&ui::CTextView::OnScrollBarMoved>),
      first_line(0),
      visible_lines(0),
      line_count(0),
      line_height(0),
      max_lines(kNone),
      word_wrap(static_cast<std::uint8_t>(~flags & 1)) {
    format = word_wrap != 0 ? kWrappedFormat : kSingleLineFormat;
    scroll_bar.scroll_functor = &scroll_callback;
    line_height = GetLineHeight(kTextViewLineFont);
    client.top = Plus(place.top, kTextInset);
    client.bottom = Minus(place.bottom, kTextInset);
    visible_lines = Minus(Minus(client.bottom, client.top), 1) / line_height;
    scroll_bar.SetRange(first_line, line_count, visible_lines);
    UpdateLayout();
    scroll_bar.Element()->MakeTransparent();
}

// Builds a list box (selectable lines of text with a scroll bar), empty; its line height is the list box font's.
ui::CListBox::CListBox(PixelRect place, std::uint32_t flags)
    : CGroupControl(place),
      listener(nullptr),
      scroll_listener(nullptr),
      background_colour(0),
      scroll_bar(ScrollBarPlace(place), 0),
      scroll_callback(this, ui::On<&ui::CListBox::OnScrollBarMoved>),
      fixed_range(static_cast<std::uint8_t>(flags & kFixedRangeFlag)),
      scroll_bar_allowed(static_cast<std::uint8_t>((flags & kNoScrollBarFlag) == 0)),
      line_height(0),
      text_height(0),
      range(0),
      first_visible(0),
      visible(0),
      selection(kNoSelection),
      max_items(kNone) {
    using namespace ui::gdi;  // NOLINT
    disabled = static_cast<std::uint8_t>((flags & kDisabledFlag) != 0);
    scroll_bar.scroll_functor = &scroll_callback;
    scroll_bar.Element()->MakeTransparent();

    DeviceContext dc = nullptr;
    SurfaceGetDC(Dialog_Surface(), &dc);
    if (UseForDrawing(dc, Font(kListBoxFont)) == nullptr) {
        ThrowVerify(texts::kSelectListBoxFont, kLineSelectFont);
    }
    FontMetrics metrics;
    if (MeasureFont(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineTextMetrics);
    }
    text_height = static_cast<std::uint32_t>(metrics.descent + metrics.ascent);
    line_height = static_cast<std::uint32_t>(metrics.external_leading) + text_height;
    SurfaceReleaseDC(Dialog_Surface(), dc);

    text_rect.bottom = Minus(place.bottom, kTextInset);
    text_rect.top = Plus(place.top, kTextInset);
    visible = Minus(Minus(text_rect.bottom, text_rect.top), 1) / static_cast<std::int32_t>(line_height);
    scroll_bar.SetRange(first_visible, range, visible);
    UpdateLayout();
}

// Builds a drop-down list (a read-only field, an arrow button and a list box that opens below the field), empty.
CDropdown::CDropdown(const PixelRect& place)
    : CGroupControl(place),
      listener(nullptr),
      edit(PixelRect{place.left, place.top, Minus(place.right, kFieldArrowGap), place.bottom}, kNoCaption),
      arrow(ScrollBarPlace(place), 0, kArrowImage, 0, 1, kNoFrame),
      list(PixelRect{Minus(place.left, kListLeftInset), Plus(place.bottom, kListTopGap),
                     Minus(place.right, kListRightInset), Plus(place.bottom, kListHeight)},
           kListFlags),
      arrow_callback(this, ui::On<&CDropdown::OnArrowClicked>),
      list_callback(this, ui::On<&CDropdown::OnListSelect>),
      open(0),
      list_height(0) {
    only_inside = 0;
    transparent = 1;
    edit.SetEnabled(false);
    edit.Element()->MakeTransparent();
    list.listener = &list_callback;
    list.Element()->MakeTransparent();
    arrow.click_functor = &arrow_callback;
    CScreenGroup::AddChild(edit.Element());
    CScreenGroup::AddChild(arrow.Element());
}

S3RE_METHOD(0x0041dd60, ui::CStaticSurface::CStaticSurface);
S3RE_METHOD(0x0041dea0, ui::CStaticSurface::~CStaticSurface);
S3RE_METHOD(0x00420510, ui::CTextView::CTextView);
S3RE_METHOD(0x0041ea20, ui::CListBox::CListBox);
S3RE_METHOD(0x00421c90, CDropdown::CDropdown);

}  // namespace s3re::game
