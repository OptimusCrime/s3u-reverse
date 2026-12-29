// The dialog globals' set-up (Dirk\dialog.cpp, wip/dialog-r11; the globals
// in re/ui_classes.md "Dialog globals", the teardown in
// ui_dialog_globals.cpp).
//
// Dialog::Init (0x00416190): thiscall (`this` unused), (surface, graphics
//   data) ret 8. g_dialogGraphicsData = graphics data, g_dialogSurface =
//   surface. IDirectDrawSurface::GetSurfaceDesc (COM slot 0x58, a
//   DDSURFACEDESC of 0x6c bytes zeroed but dwSize) checked with
//   "CSurface::DDGetSurfaceDesc" (once more on DDERR_SURFACELOST); its pixel
//   format (+0x48, 8 dwords) -> g_dialogPixelFormat. The surface's DC (the
//   GetDC retry loop), GetDeviceCaps(LOGPIXELSY) (result unused), ReleaseDC
//   (checked, once more on DDERR_SURFACELOST). The default font =
//   GetStockObject(DEFAULT_GUI_FONT) (VERIFY "hDefaultFont != NULL", line
//   0x1e0; the message's allocator byte is an uninitialized stack byte, ours
//   0, see ui_dialog_gdi.h). A LOGFONTA, zeroed: face name = a strcpy of
//   GameConfig::FontName 0x413070 (the temporary's inlined destructor calls
//   erase 0x407b10 and _Tidy(true) 0x402170; unwind: _Tidy_free), height =
//   GameConfig::FontSize 0x4131a0, charset SHIFTJIS_CHARSET when
//   GameConfig::Dword28 0x4120a0 (the language, probably) is 7, else
//   DEFAULT_CHARSET. Four fonts by CreateFontIndirectA: normal; bold
//   (weight 700); bold at FontSize * 18 / 15; bold at FontSize * 24 / 15
//   (32-bit products, signed division). A font that fails is logged ("DLG:
//   Font creation failed. Using default font") and replaced by the default
//   font; one that works is appended to g_dialogFontHandles (the first three
//   through PtrVector::insertAt 0x428d10(length, &font), the fourth through
//   the same insert inlined, see AppendInlined). The font table
//   g_dialogFonts: all 14 the normal font, then [3] and [6] the bold one,
//   [7] and [11] the larger, [9] the largest. The colour table: all 14
//   0x00dcff, then [7], [9], [12] 0x1a5cf9, [8], [11], [13] 0, [10]
//   0x410c01. The pen = CreatePen(kPenSolid, 2, 0x00dcff) -> g_dialogPen and
//   EAX.

#include "game/call.h"
#include "system/drawing.h"
#include "system/fonts.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/game_config_fields.cpp
// framework/game_config_members.cpp
// graphics/directx_surface.cpp

namespace {

using namespace ui::gdi;  // NOLINT: Surface, SurfaceGetDC, SurfaceReleaseDC, ThrowVerify, ComMethod
using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kFontName = 0x00413070;      // GameConfig::FontName (ours)
constexpr std::uintptr_t kFontSize = 0x004131a0;      // GameConfig::FontSize (ours)
constexpr std::uintptr_t kLanguage = 0x004120a0;      // GameConfig::Dword28 (ours)
constexpr std::uintptr_t kVectorInsertAt = 0x00428d10;  // watcom::PtrVector::insertAt (ours)
constexpr std::uintptr_t kVectorResize = 0x00429a00;    // watcom::PtrVector::resize (ours)
constexpr std::uintptr_t kVectorErrorHook = 0x0059f200;  // the containers' error hook (`ret`)

constexpr std::size_t kDescPixelFormat = 0x48;       // DDSURFACEDESC::ddpfPixelFormat
constexpr int kLogPixelsY = 90;                      // GetDeviceCaps(LOGPIXELSY)
constexpr std::int32_t kPenSolid = 0;                // CreatePen(PS_SOLID)
constexpr int kDefaultGuiFont = 17;                  // GetStockObject(DEFAULT_GUI_FONT)
constexpr std::uint32_t kLineDefaultFont = 0x1e0;
constexpr std::uint32_t kJapanese = 7;               // GameConfig::Dword28 for SHIFTJIS_CHARSET
constexpr std::uint8_t kShiftJisCharset = 0x80;
constexpr std::uint8_t kDefaultCharset = 1;
constexpr std::int32_t kBold = 700;
constexpr std::int32_t kLargeScale = 18;    // the third font: FontSize * 18 / 15
constexpr std::int32_t kLargestScale = 24;  // the fourth: FontSize * 24 / 15
constexpr std::int32_t kScaleBase = 15;
constexpr std::size_t kFontSlots = 14;
constexpr std::size_t kBoldSlots[2] = {6, 3};     // stored in this order
constexpr std::size_t kLargeSlots[2] = {7, 11};
constexpr std::size_t kLargestSlot = 9;
constexpr std::uint32_t kDefaultColour = 0x00dcff;  // raw-ok: a colour (0x00bbggrr)
constexpr std::uint32_t kHighlight = 0x1a5cf9;      // raw-ok: a colour
constexpr std::uint32_t kColour10 = 0x410c01;       // raw-ok: a colour
constexpr std::size_t kColourSlots = 14;
constexpr int kPenWidth = 2;

game::GameConfig* Config() { return &g_config.get(); }

using FontVector = watcom::PointerVector<void>;
FontVector* Fonts() { return &g_dialogFontHandles; }

void ErrorHook(VectorBase* fonts) { watcom::ErrorHook(fonts); }

// The inlined WCValOrderedVector::insertAt(length, font) of the fourth font
// (0x4165f3..0x4166d4): the index check (a negative length: error hook,
// index 0), growing when full (error hook; no grow step or a failed
// resize: nothing inserted), then the element written or the tail moved
// up, length and filled counted up. The original re-reads the fields after
// every call and in the shifting loop; so does this.
void AppendInlined(FontVector* fonts, void* font) {
    std::uint32_t length = fonts->length;
    std::int32_t index = static_cast<std::int32_t>(length);
    // (index > length can't happen: they are equal.)
    if (index < 0) {
        ErrorHook(fonts);
        length = fonts->length;
        index = 0;
    }
    if (length == fonts->capacity) {
        ErrorHook(fonts);
        const std::uint32_t grow = fonts->grow;
        if (grow == 0) {
            return;
        }
        const std::uint32_t capacity = fonts->capacity + grow;
        if (fonts->Resize(capacity) == 0) {
            return;
        }
        length = fonts->length;
        if (length > capacity) {
            length = capacity;
            fonts->length = length;
        }
    }
    if (static_cast<std::uint32_t>(index) == length) {
        void** slot = fonts->Elements() + index;
        if (slot == nullptr) {
            fonts->length = length + 1;
            fonts->filled += 1;
            return;
        }
        *slot = font;
    } else {
        void** data = fonts->Elements();
        void** end = data + length;
        if (end != nullptr) {
            *end = end[-1];
            data = fonts->Elements();
            length = fonts->length;
        }
        for (auto k = static_cast<std::int32_t>(length - 2); k >= index; --k) {
            data[k + 1] = data[k];
            data = fonts->Elements();
        }
        data[index] = font;
    }
    fonts->length = fonts->length + 1;
    fonts->filled += 1;
}

// A font, or the default font after a log line when it fails; `append` puts
// a created font into the font vector.
template <typename Append>
void* CreateFont(const FontDescription* font, void* defaultFont, Append append) {
    void* const handle = NewFontLike(font);
    if (handle == nullptr) {
        GameDebugLog(texts::kDlgFontFailed);
        return defaultFont;
    }
    append(handle);
    return handle;
}

void AppendCalled(void* font) {
    FontVector* fonts = Fonts();
    fonts->InsertAt(fonts->length, &font);
}

std::int32_t Scaled(std::uint32_t size, std::int32_t scale) {
    return static_cast<std::int32_t>(size * static_cast<std::uint32_t>(scale)) / kScaleBase;
}

}  // namespace

// Purpose: Sets up the dialog system's drawing resources when the UI
// starts: the surface the dialogs draw on (and its pixel format), the four
// dialog fonts, the colour table and the frame pen.
void* __fastcall Dialog_Init(ui::CScreenElement*, void*, s3re::game::framework::CSurface* surface, gfx::CGraphicsData* graphicsData) {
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
        ThrowVerify(texts::kDefaultFontNotNull, kLineDefaultFont, 0);
    }

    // The face name is a strcpy of any length, as the original's (which
    // would run past the LOGFONTA on its stack too); ours has room after it.
    struct {
        FontDescription font;
        char overflow[256];
    } logFont{};
    FontDescription& font = logFont.font;
    String name;
    String* copy =
        Config()->FontName(&name);
    S3RE_TRY {
        const char* text = copy->ptr != nullptr ? copy->ptr : g_stringNullBuffer.get();
        std::memcpy(font.face, text, msvc6::detail::Length(text) + 1);
        name.Erase(0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            name.TidyFree();
        }
    } S3RE_END;
    name.Tidy(1);

    font.height = static_cast<std::int32_t>(
        Config()->FontSize());
    font.char_set =
        Config()->Dword28() == kJapanese
            ? kShiftJisCharset
            : kDefaultCharset;
    void* const normal = CreateFont(&font, defaultFont, &AppendCalled);
    for (std::size_t i = 0; i < kFontSlots; ++i) {
        g_dialogFonts[i] = normal;
    }
    font.weight = kBold;
    void* const bold = CreateFont(&font, defaultFont, &AppendCalled);
    g_dialogFonts[kBoldSlots[0]] = bold;
    g_dialogFonts[kBoldSlots[1]] = bold;
    font.height = Scaled(Config()->FontSize(), kLargeScale);
    void* const large = CreateFont(&font, defaultFont, &AppendCalled);
    g_dialogFonts[kLargeSlots[0]] = large;
    g_dialogFonts[kLargeSlots[1]] = large;
    font.height = Scaled(Config()->FontSize(), kLargestScale);
    void* const largest =
        CreateFont(&font, defaultFont, [](void* handle) { AppendInlined(Fonts(), handle); });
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

using InitFn = decltype(&Dialog_Init);
S3RE_HOOK(0x00416190, Dialog_Init, InitFn, Original_Dialog_Init, Dialog_Init);

}  // namespace s3re::game
