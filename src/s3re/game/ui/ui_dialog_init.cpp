#include "game/ui/ui_dialog_init.h"
#include "game/call.h"
#include "system/drawing.h"
#include "system/fonts.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/ui_dialog_gdi.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::gdi;  // NOLINT: Surface, SurfaceGetDC, SurfaceReleaseDC, ThrowVerify, ComMethod

constexpr int kLogPixelsY = 90;        // GetDeviceCaps(LOGPIXELSY)
constexpr std::int32_t kPenSolid = 0;  // CreatePen(PS_SOLID)
constexpr int kDefaultGuiFont = 17;    // GetStockObject(DEFAULT_GUI_FONT)
constexpr std::uint32_t kLineDefaultFont = 0x1e0;
constexpr std::uint32_t kJapanese = 7;  // GameConfig::Dword28 for SHIFTJIS_CHARSET
constexpr std::uint8_t kShiftJisCharset = 0x80;
constexpr std::uint8_t kDefaultCharset = 1;
constexpr std::int32_t kBold = 700;
constexpr std::int32_t kLargeScale = 18;    // the third font: FontSize * 18 / 15
constexpr std::int32_t kLargestScale = 24;  // the fourth: FontSize * 24 / 15
constexpr std::int32_t kScaleBase = 15;
constexpr std::size_t kFontSlots = 14;
constexpr std::size_t kBoldSlots[2] = {6, 3};  // stored in this order
constexpr std::size_t kLargeSlots[2] = {7, 11};
constexpr std::size_t kLargestSlot = 9;
constexpr std::uint32_t kDefaultColour = 0x00dcff;  // raw-ok: a colour (0x00bbggrr)
constexpr std::uint32_t kHighlight = 0x1a5cf9;      // raw-ok: a colour
constexpr std::uint32_t kColour10 = 0x410c01;       // raw-ok: a colour
constexpr std::size_t kColourSlots = 14;
constexpr int kPenWidth = 2;

game::GameConfig* Config() { return &g_config.get(); }

// A font, or the default font after a log line when it fails; `append` puts
// a created font into the font vector.
template <typename Append>
void* CreateFont(const FontDescription* font, void* defaultFont, Append append) {
    void* const handle = NewFontLike(font);
    if (handle == nullptr) {
        DebugLog(texts::kDlgFontFailed);
        return defaultFont;
    }
    append(handle);
    return handle;
}

void AppendFont(void* font) { g_dialogFontHandles.push_back(font); }

std::int32_t Scaled(std::uint32_t size, std::int32_t scale) {
    return static_cast<std::int32_t>(size * static_cast<std::uint32_t>(scale)) / kScaleBase;
}

}  // namespace

std::vector<void*> g_dialogFontHandles;

// Sets up the dialog system's drawing resources when the UI starts: the surface the dialogs draw on (and its pixel
// format), the four dialog fonts, the colour table and the frame pen.
void* Dialog_Init(ui::CScreenElement*, s3re::game::framework::CSurface* surface, gfx::CGraphicsData* graphicsData) {
    g_dialogGraphicsData = graphicsData;
    g_dialogSurface = surface;
    auto* dialogSurface = surface;

    ddraw::SurfaceDesc desc{};
    desc.size = sizeof(desc);
    ddraw::GetSurfaceDescChecked(dialogSurface, &desc);
    std::memcpy(&g_dialogPixelFormat, &desc.pixel_format, sizeof(desc.pixel_format));

    DeviceContext dc = nullptr;
    SurfaceGetDC(dialogSurface, &dc);
    DeviceProperty(dc, kLogPixelsY);
    SurfaceReleaseDC(dialogSurface, dc);

    void* const defaultFont = SystemDrawingObject(kDefaultGuiFont);
    if (defaultFont == nullptr) {
        ThrowVerify(texts::kDefaultFontNotNull, kLineDefaultFont);
    }

    // The face name is copied with any length, as the original does, so there is room after the record.
    struct {
        FontDescription font;
        char overflow[256];
    } logFont{};
    FontDescription& font = logFont.font;
    std::strcpy(font.face, Config()->FontName().c_str());

    font.height = static_cast<std::int32_t>(Config()->FontSize());
    font.char_set = Config()->Dword28() == kJapanese ? kShiftJisCharset : kDefaultCharset;
    void* const normal = CreateFont(&font, defaultFont, &AppendFont);
    for (std::size_t i = 0; i < kFontSlots; ++i) {
        g_dialogFonts[i] = normal;
    }
    font.weight = kBold;
    void* const bold = CreateFont(&font, defaultFont, &AppendFont);
    g_dialogFonts[kBoldSlots[0]] = bold;
    g_dialogFonts[kBoldSlots[1]] = bold;
    font.height = Scaled(Config()->FontSize(), kLargeScale);
    void* const large = CreateFont(&font, defaultFont, &AppendFont);
    g_dialogFonts[kLargeSlots[0]] = large;
    g_dialogFonts[kLargeSlots[1]] = large;
    font.height = Scaled(Config()->FontSize(), kLargestScale);
    void* const largest = CreateFont(&font, defaultFont, AppendFont);
    g_dialogFonts[kLargestSlot] = largest;

    for (std::size_t i = 0; i < kColourSlots; ++i) {
        g_dialogColors[i] = kDefaultColour;
    }
    g_dialogColors[7] = kHighlight;
    g_dialogColors[9] = kHighlight;
    g_dialogColors[8] = 0;
    g_dialogColors[11] = 0;
    g_dialogColors[10] = kColour10;
    g_dialogColors[12] = kHighlight;
    g_dialogColors[13] = 0;
    void* const pen = NewPen(kPenSolid, kPenWidth, kDefaultColour);
    g_dialogPen = pen;
    return pen;
}

S3RE_FUNCTION(0x00416190, Dialog_Init);

}  // namespace s3re::game
