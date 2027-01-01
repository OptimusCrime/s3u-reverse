// Constructors of CDialog, CProgressBar, CUpDown, CListView and CVScrollBar.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*

constexpr std::int32_t kSideButtonWidth = 12;  // the up-down buttons' and the scroll bar's width
constexpr std::int32_t kProgressInset = 2;

// Wraps around on overflow, as the original.
std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t Minus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

// The middle between top and bottom, rounded toward 0 (cdq; sub; sar).
std::int32_t Middle(const PixelRect& rect) { return Plus(rect.top, rect.bottom) / 2; }

// CProgressBar's.
constexpr std::uint32_t kProgressFont = 0x24;
constexpr std::uint32_t kBarColour = 0xe67800;   // raw-ok: a colour (0x00bbggrr), not an offset
constexpr std::uint32_t kBackColour = 0xc82828;  // raw-ok: a colour

// CUpDown's.
constexpr std::uint32_t kUpDownFont = 0x26;
constexpr std::uint32_t kUpImage = 0x2000a;
constexpr std::uint32_t kDownImage = 0x2000b;
constexpr std::uint32_t kNoFrame = 0xffffffffu;

// CListView's.
constexpr std::uint32_t kNoLineHeight = 0xffffffffu;
constexpr std::uint32_t kTextLineHeight = 1;    // GetLineHeight's font for the lines
constexpr std::uint32_t kHeaderLineHeight = 5;  // and for the headers
constexpr std::uint32_t kNoHighlightFlag = 1;   // flags bit 0
constexpr std::uint32_t kHeadersFlag = 4;       // flags bit 2

// CVScrollBar's.
constexpr std::uint32_t kScrollUpImage = 0x20006;
constexpr std::uint32_t kScrollDownImage = 0x20005;
constexpr std::uint32_t kScrollImage3 = 0x20007;  // probably the thumb's parts
constexpr std::uint32_t kScrollImage4 = 0x20008;
constexpr std::uint32_t kScrollUnk2ecValue = 0x1111;  // as CScreenElement's background fill
constexpr std::uint32_t kNoBackground = 0xffffffffu;

}  // namespace

// Builds a control (the base of the menu dialogs) with an optional background image and no default or cancel button.
ui::CDialog::CDialog(PixelRect place, gfx::GfxDword image)
    : CGroupControl(place), background{image}, default_button(nullptr), cancel_button(nullptr) {}

ui::CProgressBar::CProgressBar(const PixelRect* place)
    : CGroupControl(*place),
      text(Place{{Plus(place->left, kProgressInset), Plus(place->top, kProgressInset),
                  Minus(place->right, kProgressInset), Minus(place->bottom, kProgressInset)}},
           &kNoCaption, kProgressFont),
      bar_colour(kBarColour),
      back_colour(kBackColour),
      value(0),
      maximum(0) {
    CScreenGroup::SetFlag1F(1);
    text.SetFlag1F(1);
    CScreenGroup::AddChild(&text);
}

// Builds a number spinner (a text and up / down buttons) with its range; the value starts at the minimum.
CUpDown::CUpDown(const PixelRect* place, std::uint32_t minimum, std::uint32_t maximum)
    : CGroupControl(*place),
      listener(nullptr),
      text(Place{{place->left, place->top, Minus(place->right, kSideButtonWidth), place->bottom}}, &kNoCaption,
           kUpDownFont),
      up(Place{{Minus(place->right, kSideButtonWidth), place->top, place->right, Middle(*place)}}, 0, kUpImage, 0, 1,
         kNoFrame),
      down(Place{{Minus(place->right, kSideButtonWidth), Middle(*place), place->right, place->bottom}}, 0, kDownImage,
           0, 1, kNoFrame),
      min(static_cast<std::int32_t>(minimum)),
      max(static_cast<std::int32_t>(maximum)),
      value(static_cast<std::int32_t>(minimum)),
      button_callback(this, ui::On<&CUpDown::OnButtonClicked>) {
    up.click_functor = &button_callback;
    down.click_functor = &button_callback;
    CScreenGroup::AddChild(&text);
    CScreenGroup::AddChild(up.Element());
    CScreenGroup::AddChild(down.Element());
    UpdateText();
}

// Builds a list view (a table of typed cells with a header row and a scroll bar); no columns or lines yet.
ui::CListView::CListView(const PixelRect* place, std::uint32_t flags, std::uint32_t lineHeight)
    : CGroupControl(*place),
      selection_listener(nullptr),
      activate_listener(nullptr),
      scroll_listener(nullptr),
      cell_listener(nullptr),
      background_colour(0),
      header_height(0),
      default_line_height(lineHeight),
      top_line(0),
      selection(kNoLine),
      scroll_bar(Place{{Minus(place->right, kSideButtonWidth), place->top, place->right, place->bottom}}, 0),
      scroll_callback(this, ui::On<&ui::CListView::OnScrollBarMoved>),
      cell_callback(this, ui::On<&ui::CListView::OnCellClicked>),
      scroll_bar_shown(0),
      no_highlight(static_cast<std::uint8_t>(flags & kNoHighlightFlag)),
      headers_shown(static_cast<std::uint8_t>((flags & kHeadersFlag) != 0)),
      header_group(Place{*place}) {
    if (default_line_height == kNoLineHeight) {
        default_line_height = GetLineHeight(kTextLineHeight);
    }
    if (headers_shown != 0) {
        const std::uint32_t header = GetLineHeight(kHeaderLineHeight);
        header_height = header;
        const PixelRect placed{Minus(place->right, kSideButtonWidth),
                               Plus(place->top, static_cast<std::int32_t>(header)), place->right, place->bottom};
        scroll_bar.Element()->SetRect(&placed);
    }
    CScreenGroup::AddChild(header_group.Element());
    scroll_bar.Element()->SetFlag1F(1);
    scroll_bar.scroll_functor = &scroll_callback;
    LayoutLines();
}

// Builds a vertical scroll bar (up and down buttons, a thumb, the track between them); no range yet.
CVScrollBar::CVScrollBar(const PixelRect* place, std::uint32_t /*unused*/)
    : CGroupControl(*place),
      scroll_functor(nullptr),
      buttons{
          {ui::CImageButton(Place{{place->left, place->top, place->right, Plus(place->top, kSideButtonWidth)}}, 0,
                            kScrollUpImage, 0, 1, kNoFrame)},
          {ui::CImageButton(Place{{place->left, Minus(place->bottom, kSideButtonWidth), place->right, place->bottom}},
                            0, kScrollDownImage, 0, 1, kNoFrame)},
          {ui::CImageButton(Place{{place->left, place->bottom, place->right, place->bottom}}, 0, kScrollImage3, 0, 1,
                            kNoFrame)},
          {ui::CImageButton(Place{{place->left, place->bottom, place->right, place->bottom}}, 0, kScrollImage4, 0, 1,
                            kNoFrame)}},
      button_callback(this, ui::On<&CVScrollBar::OnButtonClicked>),
      track{place->left, Plus(place->top, kSideButtonWidth), place->right, Minus(place->bottom, kSideButtonWidth)},
      range(0),
      position(0),
      page(1),
      unk2ec(kScrollUnk2ecValue) {
    background = kNoBackground;
    buttons[0].button.click_functor = &button_callback;
    buttons[1].button.click_functor = &button_callback;
    CScreenGroup::AddChild(buttons[0].button.Element());
    CScreenGroup::AddChild(buttons[1].button.Element());
}

S3RE_METHOD(0x00427850, ui::CDialog::CDialog);
S3RE_METHOD(0x00422ef0, ui::CProgressBar::CProgressBar);
S3RE_METHOD(0x00422830, CUpDown::CUpDown);
S3RE_METHOD(0x0041df70, CVScrollBar::CVScrollBar);
S3RE_METHOD(0x00423540, ui::CListView::CListView);

}  // namespace s3re::game
