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
//   0x410c01. The pen = CreatePen(PS_SOLID, 2, 0x00dcff) -> g_dialogPen and
//   EAX.

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/ui_dialog_gdi.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Dword28(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_FontSize(const GameConfig* self, void*);
// framework/game_config_members.cpp
msvc6::String* __fastcall GameConfig_FontName(const GameConfig* self, void*, msvc6::String* out);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);

namespace {

using namespace ui::gdi;  // NOLINT: Surface, SurfaceGetDC, SurfaceReleaseDC, ThrowVerify, ComMethod
using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kFontName = 0x00413070;      // GameConfig::FontName (ours)
constexpr std::uintptr_t kFontSize = 0x004131a0;      // GameConfig::FontSize (ours)
constexpr std::uintptr_t kLanguage = 0x004120a0;      // GameConfig::Dword28 (ours)
constexpr std::uintptr_t kStringErase = 0x00407b10;   // std::string::erase (ours)
constexpr std::uintptr_t kStringTidy = 0x00402170;    // std::string::_Tidy (ours)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;  // std::string::_Tidy_free (ours)
constexpr std::uintptr_t kVectorInsertAt = 0x00428d10;  // watcom::PtrVector::insertAt (ours)
constexpr std::uintptr_t kVectorResize = 0x00429a00;    // watcom::PtrVector::resize (ours)
constexpr std::uintptr_t kVectorErrorHook = 0x0059f200;  // the containers' error hook (`ret`)

constexpr std::uint32_t kGetSurfaceDescSlot = 0x58;  // IDirectDrawSurface::GetSurfaceDesc
constexpr std::uint32_t kDescBytes = 0x6c;           // sizeof(DDSURFACEDESC)
constexpr std::size_t kDescPixelFormat = 0x48;       // DDSURFACEDESC::ddpfPixelFormat
constexpr int kLogPixelsY = 90;                      // GetDeviceCaps(LOGPIXELSY)
constexpr int kDefaultGuiFont = 17;                  // GetStockObject(DEFAULT_GUI_FONT)
constexpr std::uint32_t kLineDefaultFont = 0x1e0;
constexpr std::uint32_t kJapanese = 7;               // GameConfig::Dword28 for SHIFTJIS_CHARSET
constexpr std::uint8_t kShiftJisCharset = 0x80;
constexpr std::uint8_t kDefaultCharset = 1;
constexpr LONG kBold = 700;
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

using GetSurfaceDescFn = std::int32_t(__stdcall*)(std::uint32_t self, void* desc);
using Thiscall0 = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uintptr_t Config() { return reinterpret_cast<std::uintptr_t>(&g_config.get()); }

VectorBase* Fonts() { return reinterpret_cast<VectorBase*>(&g_dialogFontHandles); }

std::uint32_t* FontData(const VectorBase* fonts) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(fonts->data));
}

void ErrorHook(VectorBase* fonts) { S3RE_CALL_AS(kVectorErrorHook, NoOp, Thiscall0)(fonts, nullptr); }

// GetSurfaceDesc, checked, once more on DDERR_SURFACELOST.
void GetSurfaceDesc(Surface* surface, std::uint8_t* desc) {
    for (int attempt = 0; attempt < 2; ++attempt) {
        const std::int32_t hr =
            ComMethod<GetSurfaceDescFn>(surface->interface_, kGetSurfaceDescSlot)(surface->interface_, desc);
        if (S3RE_CALL(kSurfaceCheckResult, DirectX_CSurface_CheckResult)(surface, nullptr, hr,
                                                                         texts::kDDGetSurfaceDesc) != kSurfaceLost) {
            return;
        }
    }
}

// The inlined WCValOrderedVector::insertAt(length, font) of the fourth font
// (0x4165f3..0x4166d4): the index check (a negative length: error hook,
// index 0), growing when full (error hook; no grow step or a failed
// resize: nothing inserted), then the element written or the tail moved
// up, length and filled counted up. The original re-reads the fields after
// every call and in the shifting loop; so does this.
void AppendInlined(VectorBase* fonts, std::uint32_t font) {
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
        if (S3RE_CALL(kVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(fonts), nullptr,
                                                               capacity) == 0) {
            return;
        }
        length = fonts->length;
        if (length > capacity) {
            length = capacity;
            fonts->length = length;
        }
    }
    if (static_cast<std::uint32_t>(index) == length) {
        std::uint32_t* slot = FontData(fonts) + index;
        if (slot == nullptr) {
            fonts->length = length + 1;
            fonts->filled += 1;
            return;
        }
        *slot = font;
    } else {
        std::uint32_t* data = FontData(fonts);
        std::uint32_t* end = data + length;
        if (end != nullptr) {
            *end = end[-1];
            data = FontData(fonts);
            length = fonts->length;
        }
        for (auto k = static_cast<std::int32_t>(length - 2); k >= index; --k) {
            data[k + 1] = data[k];
            data = FontData(fonts);
        }
        data[index] = font;
    }
    fonts->length = fonts->length + 1;
    fonts->filled += 1;
}

// A font, or the default font after a log line when it fails; `append` puts
// a created font into the font vector.
template <typename Append>
std::uint32_t CreateFont(const LOGFONTA* font, std::uint32_t defaultFont, Append append) {
    auto handle = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(g_importCreateFontIndirectA.get()(font)));
    if (handle == 0) {
        GameDebugLog(texts::kDlgFontFailed);
        return defaultFont;
    }
    append(handle);
    return handle;
}

void AppendCalled(std::uint32_t font) {
    VectorBase* fonts = Fonts();
    S3RE_CALL(kVectorInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(fonts), nullptr,
                                                           fonts->length, reinterpret_cast<std::uintptr_t>(&font));
}

std::int32_t Scaled(std::uint32_t size, std::int32_t scale) {
    return static_cast<std::int32_t>(size * static_cast<std::uint32_t>(scale)) / kScaleBase;
}

}  // namespace

// Purpose: Sets up the dialog system's drawing resources when the UI
// starts: the surface the dialogs draw on (and its pixel format), the four
// dialog fonts, the colour table and the frame pen.
std::uint32_t __fastcall Dialog_Init(void*, void*, std::uint32_t surface, std::uint32_t graphicsData) {
    g_dialogGraphicsData = graphicsData;
    g_dialogSurface = surface;
    auto* dialogSurface = reinterpret_cast<Surface*>(static_cast<std::uintptr_t>(surface));

    std::uint8_t desc[kDescBytes] = {};
    const std::uint32_t descSize = kDescBytes;
    std::memcpy(desc, &descSize, 4);
    GetSurfaceDesc(dialogSurface, desc);
    std::memcpy(&g_dialogPixelFormat, desc + kDescPixelFormat, sizeof(std::uint32_t[8]));

    HDC dc = nullptr;
    SurfaceGetDC(dialogSurface, &dc);
    g_importGetDeviceCaps.get()(dc, kLogPixelsY);
    SurfaceReleaseDC(dialogSurface, dc);

    const auto defaultFont =
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_importGetStockObject.get()(kDefaultGuiFont)));
    if (defaultFont == 0) {
        ThrowVerify(texts::kDefaultFontNotNull, kLineDefaultFont, 0);
    }

    // The face name is a strcpy of any length, as the original's (which
    // would run past the LOGFONTA on its stack too); ours has room after it.
    struct {
        LOGFONTA font;
        char overflow[256];
    } logFont{};
    LOGFONTA& font = logFont.font;
    String name;
    String* copy =
        S3RE_CALL(kFontName, GameConfig_FontName)(reinterpret_cast<const game::GameConfig*>(Config()), nullptr, &name);
    __try {
        const char* text = copy->ptr != nullptr ? copy->ptr : g_stringNullBuffer.get();
        std::memcpy(font.lfFaceName, text, msvc6::detail::Length(text) + 1);
        S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(&name), nullptr, 0,
                                                     msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&name), nullptr);
        }
    }
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&name), nullptr, 1);

    font.lfHeight = static_cast<LONG>(
        S3RE_CALL(kFontSize, GameConfig_FontSize)(reinterpret_cast<const game::GameConfig*>(Config()), nullptr));
    font.lfCharSet = S3RE_CALL(kLanguage, GameConfig_Dword28)(reinterpret_cast<const game::GameConfig*>(Config()),
                                                              nullptr) == kJapanese
                         ? kShiftJisCharset
                         : kDefaultCharset;
    const std::uint32_t normal = CreateFont(&font, defaultFont, &AppendCalled);
    for (std::size_t i = 0; i < kFontSlots; ++i) {
        g_dialogFonts[i] = normal;
    }
    font.lfWeight = kBold;
    const std::uint32_t bold = CreateFont(&font, defaultFont, &AppendCalled);
    g_dialogFonts[kBoldSlots[0]] = bold;
    g_dialogFonts[kBoldSlots[1]] = bold;
    font.lfHeight =
        Scaled(S3RE_CALL(kFontSize, GameConfig_FontSize)(reinterpret_cast<const game::GameConfig*>(Config()), nullptr),
               kLargeScale);
    const std::uint32_t large = CreateFont(&font, defaultFont, &AppendCalled);
    g_dialogFonts[kLargeSlots[0]] = large;
    g_dialogFonts[kLargeSlots[1]] = large;
    font.lfHeight =
        Scaled(S3RE_CALL(kFontSize, GameConfig_FontSize)(reinterpret_cast<const game::GameConfig*>(Config()), nullptr),
               kLargestScale);
    const std::uint32_t largest =
        CreateFont(&font, defaultFont, [](std::uint32_t handle) { AppendInlined(Fonts(), handle); });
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
    const auto pen = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(g_importCreatePen.get()(PS_SOLID, kPenWidth, kDefaultColour)));
    g_dialogPen = pen;
    return pen;
}

using InitFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t surface, std::uint32_t graphicsData);

S3RE_HOOK(0x00416190, Dialog_Init, InitFn, Original_Dialog_Init, Dialog_Init);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original and ours from the same starting state of the dialog
// globals (0x7a8020..0x7a8243, saved and restored around the test; the font
// vector's block in the kit's buffer) and the same scripted results: the
// GDI imports test::FakeGdi (with failures), the surface's GetSurfaceDesc /
// GetDC / ReleaseDC COM stubs, the kit's recording stubs for CheckResult,
// GameConfig's getters (FontName writes a string whose buffer is in the
// buffer), insertAt (the font by value: its address is a stack slot),
// resize, the error hook, DebugLog, ThrowWin32Error and operator delete.
// Compared: EAX, the calls, the buffer and the globals.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::uintptr_t kGlobalsStart = 0x007a8020;  // raw-ok: the dialog globals' range, snapshotted by the test
constexpr std::size_t kGlobalsBytes = 0x224;
constexpr std::size_t kSurfaceAt = 0x3000;
constexpr std::size_t kIfaceAt = 0x3040;
constexpr std::size_t kIfaceTableAt = 0x3080;
constexpr std::size_t kFontBlock = 0x2000;
constexpr std::size_t kNameChars = 0x1000;
constexpr std::uint32_t kGetDCId = 0xc1000044u;
constexpr std::uint32_t kReleaseDCId = 0xc1000068u;
constexpr std::uint32_t kGetSurfaceDescId = 0xc1000058u;
constexpr std::uint32_t kGdiLogId = 0x6d1fffffu;
constexpr std::uint32_t kDebugLogAddress = 0x00428720;
constexpr std::uint32_t kThrowWin32Error = 0x00610de0;

test::Rng* g_script = nullptr;

std::uint8_t* Globals() { return reinterpret_cast<std::uint8_t*>(kGlobalsStart); }

std::int32_t __stdcall GetSurfaceDescStub(std::uint32_t self, std::uint8_t* desc) {
    const std::uint32_t args[1] = {self};
    kit::Record(kGetSurfaceDescId, 0, args, 1, false);
    for (std::size_t k = 0; k < 8; ++k) {
        const std::uint32_t word = g_script->Next32();
        std::memcpy(desc + kDescPixelFormat + 4 * k, &word, 4);
    }
    static const std::int32_t kResults[] = {0, 0, kSurfaceLost, static_cast<std::int32_t>(0x88760005)};
    return kResults[g_script->Below(4)];
}

std::int32_t __stdcall GetDCStub(std::uint32_t self, HDC* dc) {
    const std::uint32_t args[1] = {self};
    kit::Record(kGetDCId, 0, args, 1, false);
    *dc = reinterpret_cast<HDC>(static_cast<std::uintptr_t>(0xdc000000u + g_script->Below(0x10000)));
    static const std::int32_t kResults[] = {0, 0, 0, kWasStillDrawing, kSurfaceLost,
                                            static_cast<std::int32_t>(0x88760005)};
    return kResults[g_script->Below(6)];
}

std::int32_t __stdcall ReleaseDCStub(std::uint32_t self, HDC dc) {
    const std::uint32_t args[2] = {self, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(dc))};
    kit::Record(kReleaseDCId, 0, args, 2, false);
    return g_script->Chance(1, 2) ? 0 : kSurfaceLost;
}

void __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t,
                          const String*) {
    const std::uint32_t args[3] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                   static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line};
    kit::Record(kThrowWin32Error, 0, args, 3, false);
}

// GameConfig::FontName: a font name in the buffer (count byte 0), or none.
String* __fastcall FontNameStub(std::uintptr_t config, void*, String* out) {
    const std::uint32_t args[1] = {static_cast<std::uint32_t>(config)};
    kit::Record(static_cast<std::uint32_t>(kFontName), 0, args, 1, false);
    static const char* const kNames[] = {"Arial", "", "MS UI Gothic", "Times New Roman Bold Italic Font!"};
    const std::uint32_t pick = g_script->Below(5);
    *out = String{};
    out->allocator = static_cast<std::uint8_t>(g_script->Next32());
    if (pick < 4) {
        char* chars = reinterpret_cast<char*>(kit::Current().base + kNameChars);
        chars[0] = 0;
        const auto length = static_cast<std::uint32_t>(std::strlen(kNames[pick]));
        std::memcpy(chars + 1, kNames[pick], length + 1);
        out->ptr = chars + 1;
        out->len = length;
        out->res = length;
    }
    return out;
}

std::uint32_t __fastcall InsertAtStub(VectorBase* self, void*, std::uint32_t index, const std::uint32_t* value) {
    const std::uint32_t args[2] = {index, *value};
    return kit::Record(static_cast<std::uint32_t>(kVectorInsertAt), static_cast<std::uint32_t>(
                                                                        reinterpret_cast<std::uintptr_t>(self)),
                       args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t pick = g_script->Next32();
    switch (call.callee) {
    case kSurfaceCheckResult:
        return pick % 4 == 0 ? static_cast<std::uint32_t>(kSurfaceLost) : pick % 4 == 1 ? raw[0] : 0;
    case kFontSize:
        return pick % 8 == 0 ? pick : 8 + pick % 20;
    case kLanguage:
        return pick % 3 == 0 ? kJapanese : pick % 10;
    case kVectorResize:
        return pick % 3 == 0 ? 0 : 1;
    default:
        return pick & 0xffff;
    }
}

void SetUp(test::Rng& r, std::uint8_t* buffer) {
    kit::Link(buffer, kSurfaceAt + 8, kIfaceAt);
    kit::Link(buffer, kIfaceAt, kIfaceTableAt);
    kit::Put(buffer, kIfaceTableAt + kGetSurfaceDescSlot, reinterpret_cast<std::uint32_t>(&GetSurfaceDescStub));
    kit::Put(buffer, kIfaceTableAt + kGetDCSlot, reinterpret_cast<std::uint32_t>(&GetDCStub));
    kit::Put(buffer, kIfaceTableAt + kReleaseDCSlot, reinterpret_cast<std::uint32_t>(&ReleaseDCStub));
    r.Fill(Globals(), kGlobalsBytes);
    VectorBase* fonts = Fonts();
    fonts->data = r.Chance(1, 10) ? 0 : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer) + kFontBlock);
    fonts->capacity = r.Below(8);
    fonts->length = r.Chance(1, 12) ? 0xffffffffu : r.Chance(1, 3) ? fonts->capacity : r.Below(fonts->capacity + 1);
    fonts->filled = static_cast<std::int32_t>(r.Below(8));
    fonts->grow = r.Chance(1, 3) ? 0 : r.Chance(1, 4) ? 0xfffffff0u | r.Below(16) : 5;
    if (r.Chance(1, 10)) {  // length -1 == capacity: the tail moves up after the growth (see AppendInlined)
        fonts->capacity = fonts->length = 0xffffffffu;
        fonts->grow = 2 + r.Below(7);
    }
    if (fonts->data == 0) {  // a vector without a block is empty (the inlined insert would write to address 4 * index)
        fonts->capacity = 0;
        fonts->length = 0;
    }
}

using InitFnType = decltype(&Dialog_Init);

struct Result {
    kit::Run run;
    std::uint8_t globals[kGlobalsBytes];
};

void CompareInit(test::Context& ctx, InitFnType ours, int cases) {
    static std::uint8_t buffer[kit::kBytes], afterOriginal[kit::kBytes];
    std::uint8_t saved[kGlobalsBytes];
    std::memcpy(saved, Globals(), kGlobalsBytes);
    kit::Stubs stubs;
    stubs.This<static_cast<std::uint32_t>(kSurfaceCheckResult), 2>()
        .This<static_cast<std::uint32_t>(kFontSize), 0>()
        .This<static_cast<std::uint32_t>(kLanguage), 0>()
        .This<static_cast<std::uint32_t>(kVectorResize), 1>()
        .This<static_cast<std::uint32_t>(kVectorErrorHook), 0>()
        .Cdecl<kDebugLogAddress, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump fontName(kFontName, reinterpret_cast<const void*>(&FontNameStub));
    test::ScopedJump insertAt(kVectorInsertAt, reinterpret_cast<const void*>(&InsertAtStub));
    test::ScopedJump thrower(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowStub));
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        auto run = [&](InitFnType fn, Result& out) {
            test::Rng fill(seed);
            fill.Fill(buffer, kit::kBytes);
            SetUp(fill, buffer);
            test::Rng script(seed ^ 0x5c41f7);
            g_script = &script;
            test::FakeGdi gdi(seed ^ 0x51d, true);
            gdi.EnableDialogCalls();
            gdi.Install();
            out.run = kit::RunOn(buffer, &Effect, [&](std::uintptr_t base) {
                return fn(nullptr, nullptr, static_cast<std::uint32_t>(base + kSurfaceAt), script.Next32());
            });
            gdi.Uninstall();
            for (std::uint32_t word : gdi.log()) {
                kit::Call call{};
                call.callee = kGdiLogId;
                call.args[0] = word;
                out.run.calls.push_back(call);
            }
            g_script = nullptr;
            std::memcpy(out.globals, Globals(), kGlobalsBytes);
        };
        static Result a, b;
        run(Original_Dialog_Init, a);
        std::memcpy(afterOriginal, buffer, kit::kBytes);
        run(ours, b);
        if (!S3RE_EXPECT_EQ(a.run.eax, b.run.eax) || !S3RE_EXPECT_EQ(a.run.calls.size(), b.run.calls.size()) ||
            !S3RE_EXPECT(a.run.calls == b.run.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kit::kBytes) ||
            !S3RE_EXPECT_MEM_EQ(a.globals, b.globals, kGlobalsBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  Dialog::Init case %d", i);
            break;
        }
    }
    std::memcpy(Globals(), saved, kGlobalsBytes);
}

// The largest font into the table's slot 10 instead of 9.
std::uint32_t __fastcall WrongInit(void* self, void* edx, std::uint32_t surface, std::uint32_t graphicsData) {
    const std::uint32_t pen = Dialog_Init(self, edx, surface, graphicsData);
    g_dialogFonts[10] = g_dialogFonts[9];
    return pen;
}

}  // namespace

S3RE_TEST(UiDialogInit_MatchOriginal) {
    CompareInit(ctx, &Dialog_Init, 2000);
}

S3RE_TEST(UiDialogInit_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareInit(probe, &WrongInit, 100);
    if (probe.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong Dialog::Init not caught");
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
