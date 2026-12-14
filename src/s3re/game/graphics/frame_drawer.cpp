// CDrawer::DrawFrame (0x004b26c0, Volker\DrawBuilding.cpp; was
// Render_sub_4b26c0): the in-game frame. thiscall (const DrawDataView*
// data, fullRedraw) ret 8; called by CDrawThread::Draw 0x42c710 (which
// ignores EAX). Fields: drawer_layout.h (CDrawer), draw_data_layout.h.
//
// In order:
//   1. CDrawThread::SignalFrameDone (0x42c810) on +0x5f6d0; drawer +0x204 =
//      data +0x50. fullRedraw: data +0x3c / +0x40 / +0x44 = 1 and the drawn
//      view position = 10,000,000 (everything is drawn again).
//      CDrawer::ChangeDisplayMode(data) (0x4c7490): true -> return at once.
//   2. Build marks: the cells [3 + r/2 + k][2 + r] (r = 0..rows - 10, k =
//      0..columns - 9, one less in display mode 2) with light * 4 <= 0x48
//      get terrain 0x1c when bit 2 of byte +0x09 (seen_object bit 10) is
//      set, else 0x1c becomes 0x10.
//   3. CLandscapeSurface::RenderTerrain (0x54cbd0) and BlitVisibleArea
//      (0x54c9d0) on +0x5f6cc; the draw surface +0x5f6c8 locked
//      (CSurface::Lock 0x5bf050 (no rect, the descriptor +0x80 zeroed with
//      dwSize 0x6c, flags 0)); +0xec = +0xa4 (its pixels). From here a
//      catch (...) unlocks and rethrows (ours: __finally).
//   4. The sound volume (CSoundData::SetVolume 0x5ff9f0 on a change, kept
//      in +0x5f6b4), CDrawer::RenderMessageTexts (0x4d82b0).
//   5. The side panel caption (text id +0x274 unless -1): ClearTextRect of
//      the panel rect (+0x5f654), then with +0x284 == 0 the text
//      (CGraphicsData::TextAddress 0x5faaa0 (id, -1)) through the
//      original's inlined std::string copies into CTextSurface::DrawText
//      (0x4a8090; font 0, flags 9), the string erased and destroyed; else
//      DrawTextF (0x4a87d0; font 0, flags 0) with it as the format and the
//      three values +0x288. (Not blitted here.)
//   6. The mouse cursor (+0x26c; SetMouseCursor 0x42cb60 on a change from
//      +0xf0).
//   7. The minimap (g_minimapWidth square, data +0x4c, drawn as a rhombus:
//      row r shifted right by (width - 1 - r) / 2, at (g_minimapLeft,
//      g_minimapTop)): all of it when data +0x3c is 1 (and +0xf4 = 1) or
//      once more after that frame (+0xf4 = 0); otherwise the 64 slices
//      whose g_minimapSliceDirty counter is set (slice i: every 8th pixel
//      from a bit-shuffled start), each counter going 1, 2, 0.
//   8. The draw queues reset, g_hitAreaDrawCount = 0, CDrawer::DrawPanel
//      (0x4b4d00), the ambient sound sources cleared.
//   9. The cells: rows 0..+0x34, columns firstColumn..firstColumn + +0x30
//      (unsigned), 16 pixels apart, rows 9 apart (every other row 8 pixels
//      right and one column further): ambient sources by the terrain's high
//      nibble (left/right by the 40-pixel screen slice), objects 0xf8..0xfd
//      as kind 16; the wave sprite 0x1001a on every fourth water cell; then
//      for lit cells (light * 4 > 0x48) the landscape object (0xfe for a
//      bare cell with direction bit 6 and terrain >= 0x10), the cell object
//      (animation >= 0x8000, CDrawer::QueueCellObject 0x4d5a50), the
//      building (1..0x7fff, QueueBuilding 0x4a9960) and the settler (not on
//      the border cells, QueueSettler 0x4c85a0); for dark cells what the
//      fog remembers (seen_object: 0x1800 a landscape object; 0x1000 a cell
//      object, 0x800 a building, written into the cell first).
//  10. The extra sprites (+0xc690c, +0xc771c of them): queued with or
//      without a colour layer when their param is above 0x48; their sound.
//  11. The queues drawn row by row: shadows (GfxDword::DrawShadow
//      0x5fcdc0), sprites (DrawSprite 0x5fadb0) each after its colour
//      layer (DrawColorIndexed 0x5fc5f0), clipped to the view.
//  12. The minimap's rows below the side panel, the frame sprites 0x40001
//      and 0x40003 (by display mode), the minimap's view rect: the old one
//      (+0x5f6a4..) painted back from the minimap, the new one (scaled by
//      width * 256 / map size) drawn white; the selection rectangle
//      (g_dragSelecting: corners 0x7dfb9c/0x7dfb98 and 0x7dfd38/0x7dfd3c).
//  13. The label (text id +0x270 kept in +0x208, at +0x27c/+0x280 into the
//      rect +0x5f674 clamped to the display) when +0x278 is set.
//  14. g_hitAreaReadHalf toggled, g_hitAreaReadCount = the drawn count; the
//      ambient counts summed, PlayAmbientSounds (0x4c7730); the play time
//      (g_gameTick * 64 / 1000 seconds as "HH:MM:SS") when
//      g_victoryProtectActive; the game outcome text (0x80113, 0x80115 or
//      0x8015c from g_gfxData) when g_gameOutcome is not -1 (with data
//      +0x4fe and +0x4ff set: g_revealMap = 1).
//  15. BlitMessageTexts (0x4d8400), the draw surface unlocked (through
//      CheckResult, again on DDERR_SURFACELOST), DoFlip (0x42cd70).
//   EAX: DoFlip's (ChangeDisplayMode's on the early return).
//
// Known differences: the catch (...) runs as a __finally (during the
// unwinding, as the original's); the original's unwind actions for the
// caption's string temporaries are left out (as in msvc6/string.h).

#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/text_surface.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Types of the declarations below.
struct DrawDataSounds;
}  // namespace s3re::game

namespace s3re::game::framework {
// Types of the declarations below.
struct CLandscapeSurface;
}  // namespace s3re::game::framework

namespace s3re::game::gfx {
// Types of the declarations below.
struct ClipRect;
struct SurfaceDesc;
}  // namespace s3re::game::gfx

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void* __cdecl Crt_memmove(void* to, const void* from, std::uint32_t n);  // msvc6/crt_strings.cpp
void __cdecl Std_Xlen();  // msvc6/std_xthrow.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CGraphicsData_AnimationPointer(void* self, void*, std::uint32_t out, std::uint32_t id);  // framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);  // graphics/graphics_helpers.cpp
void __fastcall CDrawer_ClearTextRect(CDrawer* self, void*, std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);  // graphics/text_panels.cpp
std::uint32_t __fastcall CDrawer_ChangeDisplayMode(CDrawer* self, void*, const DisplayOptions* options);  // graphics/drawer_display_mode.cpp
void __fastcall CDrawer_BlitTextRect(CDrawer* self, void*, std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);  // graphics/text_panels.cpp
std::uint32_t __fastcall CDrawer_QueueSprite(CDrawer* self, void*, std::int32_t row, std::uint32_t x, std::uint32_t y, std::uint32_t sprite, std::uint32_t param);  // graphics/drawer_queues.cpp
void __fastcall CDrawer_QueueLandscapeObject(CDrawer* self, void*, const DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y, std::uint32_t object);  // graphics/drawer_landscape.cpp
std::uint32_t __fastcall CGraphicsData_PalettePointer(void* self, void*, std::uint32_t id, std::uint32_t brightness);  // graphics/gfx_images.cpp
std::uint32_t __fastcall CGraphicsData_ColorIndexedAnimationPointer(void* self, void*, std::uint32_t out, std::uint32_t id);  // graphics/gfx_images.cpp
std::uint32_t __fastcall GfxDword_ListImage(void* self, void*, std::uint32_t out, std::uint32_t index);  // graphics/gfx_images.cpp
std::uint32_t __fastcall CDrawer_QueueColourLayer(CDrawer* self, void*, std::int32_t row, std::uint32_t x, std::uint32_t y, std::uint32_t sprite, std::uint32_t param);  // graphics/drawer_queues.cpp
std::uint32_t __fastcall CDrawer_QueueSpriteWithColour(CDrawer* self, void*, std::int32_t row, std::uint32_t x, std::uint32_t y, std::uint32_t sprite, std::uint32_t param, std::uint32_t colourLayer);  // graphics/drawer_queues.cpp
std::uint32_t __fastcall CSoundData_IsEnabled(const void* self, void*);  // sound/sound_data.cpp
void* __fastcall CSoundData_GetEffect(void* self, void*, std::uint32_t id, std::uint32_t variant);  // sound/sound_effects.cpp
std::int32_t __fastcall DirectX_CSoundEffect_Play(void* self, void*, std::int32_t volume, std::int32_t pan, std::uint32_t flags);  // framework/directx_sound_effect.cpp
void* __fastcall Point16_Construct(void* self, void*, std::uint32_t x, std::uint32_t y);  // graphics/graphics_helpers.cpp
void __fastcall GfxDword_DrawShadow(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos, const gfx::ClipRect* clip, std::int32_t shift, std::uint32_t fraction);  // graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawColorIndexed(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos, const gfx::ClipRect* clip, std::uint32_t palette);  // graphics/gfx_draw.cpp
std::uint32_t __fastcall GfxDword_IsValid(void* self, void*);  // graphics/gfx_images.cpp
void __fastcall GfxDword_DrawSprite(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos, const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);  // graphics/gfx_draw.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void __fastcall CSoundData_SetVolume(void* self, void*, std::int32_t volume);  // sound/sound_data.cpp
void __fastcall CDrawer_RenderMessageTexts(CDrawer* self, void*, const DrawDataView* data);  // graphics/text_panels.cpp
std::uint32_t __fastcall CDrawer_SetMouseCursor(CDrawer* self, void*, std::int32_t id);  // graphics/drawer_surfaces.cpp
void __fastcall CDrawer_DrawPanel(CDrawer* self, void*, DrawDataView* data);  // graphics/panel_drawer.cpp
std::uint32_t __fastcall CDrawer_PlayAmbientSounds(CDrawer* self, void*, const DrawDataSounds* data);  // graphics/screen_layout.cpp
void __fastcall CDrawer_BlitMessageTexts(CDrawer* self, void*, const DrawDataView* data);  // graphics/text_panels.cpp
std::uint32_t __fastcall CDrawThread_SignalFrameDone(void* self, void*);  // graphics/draw_thread.cpp
void __fastcall CLandscapeSurface_RenderTerrain(framework::CLandscapeSurface* self, void*, const DrawDataView* data);  // graphics/landscape_render.cpp
std::uint32_t __fastcall CLandscapeSurface_BlitVisibleArea(void* self, void*);  // graphics/landscape_blit.cpp
std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void*);  // graphics/drawer_flip.cpp
void __fastcall CDrawer_QueueCellObject(CDrawer* self, void*, const std::uint8_t* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y);  // graphics/drawer_objects.cpp
void __fastcall CDrawer_QueueBuilding(CDrawer* self, void*, const DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y);  // graphics/drawer_buildings.cpp
void __fastcall CDrawer_QueueSettler(CDrawer* self, void*, const DrawDataView* data, std::uint32_t column, std::uint32_t row, std::int32_t x, std::int32_t y);  // graphics/drawer_settlers.cpp

namespace {

constexpr std::uintptr_t kSignalFrameDone = 0x0042c810;
constexpr std::uintptr_t kChangeDisplayMode = 0x004c7490;
constexpr std::uintptr_t kRenderTerrain = 0x0054cbd0;
constexpr std::uintptr_t kBlitVisibleArea = 0x0054c9d0;
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::uintptr_t kSetVolume = 0x005ff9f0;
constexpr std::uintptr_t kRenderMessageTexts = 0x004d82b0;
constexpr std::uintptr_t kBlitMessageTexts = 0x004d8400;
constexpr std::uintptr_t kClearTextRect = 0x004d65e0;
constexpr std::uintptr_t kBlitTextRect = 0x004d6740;
constexpr std::uintptr_t kTextAddress = 0x005faaa0;
constexpr std::uintptr_t kDrawText = 0x004a8090;
constexpr std::uintptr_t kDrawTextF = 0x004a87d0;
constexpr std::uintptr_t kSetMouseCursor = 0x0042cb60;
constexpr std::uintptr_t kDrawPanel = 0x004b4d00;
constexpr std::uintptr_t kAnimationPointer = 0x005faaf0;
constexpr std::uintptr_t kColorIndexedAnimationPointer = 0x005fab50;
constexpr std::uintptr_t kPalettePointer = 0x005fac10;
constexpr std::uintptr_t kListImage = 0x005fc5a0;
constexpr std::uintptr_t kQueueSprite = 0x004d7e10;
constexpr std::uintptr_t kQueueColourLayer = 0x004d8170;
constexpr std::uintptr_t kQueueSpriteWithColour = 0x004d8050;
constexpr std::uintptr_t kQueueLandscapeObject = 0x004d3050;
constexpr std::uintptr_t kQueueCellObject = 0x004d5a50;
constexpr std::uintptr_t kQueueBuilding = 0x004a9960;
constexpr std::uintptr_t kQueueSettler = 0x004c85a0;
constexpr std::uintptr_t kSoundIsEnabled = 0x005ff4d0;
constexpr std::uintptr_t kSoundGetEffect = 0x005ff4f0;
constexpr std::uintptr_t kSoundEffectPlay = 0x005c2fc0;
constexpr std::uintptr_t kPoint16 = 0x005fdab0;
constexpr std::uintptr_t kDrawShadow = 0x005fcdc0;
constexpr std::uintptr_t kDrawColorIndexed = 0x005fc5f0;
constexpr std::uintptr_t kDrawSprite = 0x005fadb0;
constexpr std::uintptr_t kIsValid = 0x005f6460;
constexpr std::uintptr_t kPlayAmbientSounds = 0x004c7730;
constexpr std::uintptr_t kDoFlip = 0x0042cd70;
constexpr std::uintptr_t kMemmove = 0x0061e860;
constexpr std::uintptr_t kXlen = 0x0061e4fa;

using Fn0 = std::uint32_t(__fastcall*)(void* self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                       std::uint32_t d);
using Fn5 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                       std::uint32_t d, std::uint32_t e);
using Fn6 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                       std::uint32_t d, std::uint32_t e, std::uint32_t f);
using UnlockFn = std::int32_t(__stdcall*)(void* surface, void* rect);
using ThrowFn = void(__cdecl*)();

template <typename T>
std::uint32_t U(T* p) {
    return reinterpret_cast<std::uint32_t>(p);
}
template <typename T>
std::uint32_t U(const T* p) {
    return reinterpret_cast<std::uint32_t>(p);
}
template <typename T>
T* P(std::uint32_t v) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(v));
}

constexpr std::int32_t kFullRedrawPosition = 10000000;
constexpr std::uint8_t kMarkedTerrain = 0x1c;
constexpr std::uint8_t kPlainTerrain = 0x10;
constexpr std::uint8_t kMarkBit = 4;
constexpr std::int32_t kDarkLight = 0x48;  // light * 4 at most this: dark (under the fog)
constexpr std::uint32_t kNoText = 0xffffffffu;
constexpr std::int32_t kCaptionFont = 0;
constexpr std::uint32_t kCaptionFlags = 9;
constexpr std::int32_t kLabelFont = 1;
constexpr std::uint32_t kLabelFlags = 9;
constexpr std::uint32_t kWaveAnimation = 0x1001a;
constexpr std::uint32_t kFrameTop = 0x40001;     // raw-ok: an animation id (group 4, index 1)
constexpr std::uint32_t kFrameBottom = 0x40003;  // raw-ok: an animation id (group 4, index 3)
constexpr std::uint32_t kFrameBrightness = 0xff;
constexpr std::uint32_t kWhole = 0x10000;  // fraction 1.0
constexpr std::uint16_t kWhite = 0xffff;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoColour = 0xff;
constexpr std::uint32_t kPaletteGroup = 0x10000;
constexpr std::int32_t kSoundKindObjects = 16;  // ambient kind of objects 0xf8..0xfd
constexpr std::int32_t kAmbientSlices = 16;    // 40-pixel screen slices
constexpr std::int32_t kSliceWidth = 40;
constexpr std::uint32_t kOutcomeTexts[3] = {0x80113, 0x80115, 0x8015c};

// --- small accessors ----------------------------------------------------------

std::uint32_t Graphics(const CDrawer* self) {
    return U(self->graphics);
}

// An animation's frame image (inlined in the original): frame 0 when out of range.
std::uint32_t FrameOf(std::uint32_t animation, std::int32_t frame) {
    const auto* bytes = P<const std::uint8_t>(animation);
    std::uint32_t offset;
    if (frame >= 0 && frame < static_cast<std::int32_t>(bytes[7])) {
        std::memcpy(&offset, bytes + 8 + 4 * frame, 4);
    } else {
        std::memcpy(&offset, bytes + 8, 4);
    }
    return offset + animation;
}

std::uint32_t Animation(const CDrawer* self, std::uint32_t id) {
    std::uint32_t slot = 0;
    return *P<const std::uint32_t>(S3RE_CALL(kAnimationPointer, CGraphicsData_AnimationPointer)(self->graphics, nullptr, U(&slot), id));
}

std::uint32_t TextAddress(std::uint32_t graphics, std::uint32_t id) {
    return S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(P<void>(graphics), nullptr, id, kAnyVariant);
}

void ClearTextRect(CDrawer* self, const TextRect& r) {
    S3RE_CALL(kClearTextRect, CDrawer_ClearTextRect)(self, nullptr, static_cast<std::uint32_t>(r.left),
                                          static_cast<std::uint32_t>(r.top),
                                          static_cast<std::uint32_t>(r.right - r.left),
                                          static_cast<std::uint32_t>(r.bottom - r.top));
}
void BlitTextRect(CDrawer* self, const TextRect& r) {
    S3RE_CALL(kBlitTextRect, CDrawer_BlitTextRect)(self, nullptr, static_cast<std::uint32_t>(r.left),
                                         static_cast<std::uint32_t>(r.top),
                                         static_cast<std::uint32_t>(r.right - r.left),
                                         static_cast<std::uint32_t>(r.bottom - r.top));
}

std::uint16_t* Pixels(const CDrawer* self) {
    return self->pixels_ec;
}
std::int32_t HalfPitch(const CDrawer* self) {
    return self->pitch / 2;
}

// --- 2. build marks ---------------------------------------------------------

void MarkBuildSites(DrawDataView* data) {
    std::int32_t columns = data->visible_columns - 9;
    if (g_displayMode == 2) {
        --columns;
    }
    const std::uint32_t lastRow = static_cast<std::uint32_t>(data->visible_rows - 10);
    std::uint32_t r = 0;
    do {
        DrawCell* cell = &data->cells[3 + r / 2][2 + r];
        for (std::int32_t k = columns + 1; k != 0; --k, cell += kDrawCellRows) {
            if (static_cast<std::int32_t>((cell->direction & 0x3f) << 2) <= kDarkLight) {
                if ((cell->seen_object >> 8) & kMarkBit) {  // byte +0x09, bit 2
                    cell->terrain = kMarkedTerrain;
                } else if (cell->terrain == kMarkedTerrain) {
                    cell->terrain = kPlainTerrain;
                }
            }
        }
        ++r;
    } while (r <= lastRow);
}

// --- 5. the caption ------------------------------------------------------------

// The original's inlined `s.erase(0, npos)` on the drawn caption string.
void EraseAll(msvc6::String* s) {
    std::uint32_t erase = g_stringNpos;
    char* ptr = s->ptr;
    if (ptr != nullptr && static_cast<std::uint8_t>(ptr[-1]) != 0 && static_cast<std::uint8_t>(ptr[-1]) != 0xff) {
        // _Split: a shared buffer is copied first.
        msvc6::String_Tidy(s, nullptr, 1);
        const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(ptr));
        if (msvc6::String_Grow(s, nullptr, length, 1)) {
            std::memcpy(s->ptr, ptr, length);
            msvc6::String_Eos(s, nullptr, length);
        }
        erase = g_stringNpos;
        ptr = s->ptr;
    }
    if (s->len < erase) {
        erase = s->len;
    }
    if (erase == 0) {
        return;
    }
    S3RE_CALL(kMemmove, msvc6::Crt_memmove)(ptr, ptr + erase, s->len - erase);
    const std::uint32_t length = s->len - erase;
    if (msvc6::String_MaxSize(s, nullptr) < length) {
        S3RE_CALL_AS(kXlen, msvc6::Std_Xlen, ThrowFn)();
    }
    ptr = s->ptr;
    if (ptr != nullptr && static_cast<std::uint8_t>(ptr[-1]) != 0 && static_cast<std::uint8_t>(ptr[-1]) != 0xff) {
        if (length == 0) {
            --ptr[-1];
            msvc6::String_Tidy(s, nullptr, 0);
            return;
        }
    } else {
        if (length == 0) {
            if (ptr != nullptr) {
                msvc6::String_Eos(s, nullptr, 0);
            }
            return;
        }
        if (s->res >= length) {
            s->len = length;
            s->ptr[length] = 0;
            return;
        }
    }
    msvc6::String_Copy(s, nullptr, length);
    s->len = length;
    s->ptr[length] = 0;
}

// The original's inlined string destructor.
void ReleaseString(msvc6::String* s) {
    char* const ptr = s->ptr;
    if (ptr != nullptr) {
        const std::uint8_t count = static_cast<std::uint8_t>(ptr[-1]);
        if (count == 0 || count == 0xff) {
            msvc6::GameOperatorDelete(ptr - 1);
        } else {
            ptr[-1] = static_cast<char>(count - 1);
        }
    }
}

void DrawCaption(CDrawer* self, const DrawDataView* data, std::uint8_t allocator) {
    const TextRect rect{self->panel_left, self->panel_top, self->panel_right, self->panel_bottom};
    ClearTextRect(self, rect);
    TextRect result;
    if (data->caption_format != 0) {
        const std::uint32_t format = TextAddress(Graphics(self), static_cast<std::uint32_t>(data->caption_text));
        S3RE_CALL(kDrawTextF, CTextSurface_DrawTextF)(self->text_surface, &result, kCaptionFont, &rect, 0,
                                                  P<const char>(format), data->caption_args[0],
                                                  data->caption_args[1], data->caption_args[2]);
        return;
    }
    const char* const text = P<const char>(TextAddress(Graphics(self), static_cast<std::uint32_t>(data->caption_text)));
    msvc6::String caption{};
    caption.allocator = allocator;
    if (text != nullptr) {
        msvc6::String first{};
        first.allocator = allocator;
        msvc6::String_AssignChars(&first, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        msvc6::String second{};
        second.allocator = allocator;
        msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xffffffffu);
        msvc6::String_AssignSubstr(&caption, nullptr, &second, 0, g_stringNpos);
        ReleaseString(&second);
        ReleaseString(&first);
    }
    S3RE_CALL_AS(kDrawText, CTextSurface_DrawText, Fn5)(self->text_surface, nullptr, U(&result), kCaptionFont, U(&rect), kCaptionFlags,
                                     U(&caption));
    EraseAll(&caption);
    ReleaseString(&caption);
}

// --- 7. the minimap -------------------------------------------------------------

std::uint32_t MinimapIndex(const CDrawer* self, std::int32_t row, std::int32_t column) {
    // Row r of the rhombus starts (width - 1 - r) / 2 pixels to the right.
    return static_cast<std::uint32_t>(HalfPitch(self) * (row + g_minimapTop) + g_minimapLeft +
                                      (g_minimapWidth - 1 - row) / 2 + column);
}

void CopyWholeMinimap(CDrawer* self, const DrawDataView* data) {
    const std::uint16_t* const minimap = data->minimap;
    for (std::int32_t row = 0; row < g_minimapWidth; ++row) {
        for (std::int32_t column = 0; column < g_minimapWidth; ++column) {
            Pixels(self)[MinimapIndex(self, row, column)] = minimap[g_minimapWidth * row + column];
        }
    }
}

void CopyDirtyMinimapSlices(CDrawer* self, const DrawDataView* data) {
    const std::uint16_t* const minimap = data->minimap;
    const auto width = static_cast<std::uint32_t>(g_minimapWidth.get());
    for (std::uint32_t slice = 0; slice < 64; ++slice) {
        if (g_minimapSliceDirty[slice] == 0) {
            continue;
        }
        // The slice's start: its bits shuffled into a row (bits 3..5) and column (0..2) of an 8 x 8 cell.
        const std::uint32_t start = (((((slice & 1) * 8 + (slice & 4)) * 2 + (slice & 2)) * 2 + ((slice >> 1) & 8)) +
                                     ((slice >> 5) & 1) + ((slice >> 2) & 2));
        for (std::uint32_t row = (start >> 3) & 7; row < width; row += 8) {
            for (std::uint32_t column = start & 7; column < width; column += 8) {
                const std::uint32_t at = static_cast<std::uint32_t>(HalfPitch(self)) *
                                             static_cast<std::uint32_t>(g_minimapTop + static_cast<std::int32_t>(row)) +
                                         static_cast<std::uint32_t>(g_minimapLeft) +
                                         ((width - row - 1) >> 1) + column;
                Pixels(self)[at] = minimap[width * row + column];
            }
        }
        if (++g_minimapSliceDirty[slice] == 3) {
            g_minimapSliceDirty[slice] = 0;
        }
    }
}

void DrawMinimap(CDrawer* self, const DrawDataView* data) {
    if (data->redraw_minimap == 1) {
        self->minimap_copied = 1;
    } else if (self->minimap_copied == 1) {
        self->minimap_copied = 0;  // once more after a full copy
    } else {
        CopyDirtyMinimapSlices(self, data);
        return;
    }
    CopyWholeMinimap(self, data);
}

// --- 8. queues ------------------------------------------------------------------

void ResetQueues(CDrawer* self) {
    for (std::uint32_t i = 0; i < kDrawRows; ++i) {
        self->shadows.tails[i] = i;
        self->shadows.counts[i] = 0;
        self->sprites.tails[i] = i;
        self->sprites.counts[i] = 0;
        self->colour_layers.tails[i] = i + 1;
        self->colour_layers.counts[i] = 0;
    }
    self->shadows.used = kDrawRows;
    self->sprites.used = kDrawRows;
    self->colour_layers.used = kDrawRows + 1;
}

// --- 9. the cells -----------------------------------------------------------------

struct CellPass {
    CDrawer* self;
    DrawDataView* data;
    std::uint32_t firstColumn, lastColumn, rows;
};

void CountAmbientSources(CDrawer* self, const DrawCell& cell, std::int32_t slice, std::int32_t y) {
    const std::int32_t lifted = y - cell.lift;
    if (lifted >= 0 && lifted <= 600) {
        const std::int32_t left = slice > 7 ? 15 - slice : 8;
        const std::int32_t right = slice < 8 ? slice : 8;
        self->ambient_left[cell.terrain >> 4] += left;
        self->ambient_right[cell.terrain >> 4] += right;
    }
    const std::uint8_t object = cell.object;
    if (object >= 0xf8 && object <= 0xfd) {  // noqa-style: object ids
        const std::int32_t left = slice > 7 ? 15 - slice : 8;
        const std::int32_t right = slice < 8 ? slice : 8;
        self->ambient_left[kSoundKindObjects] += ((object - 0xf7) * left) / 6;
        self->ambient_right[kSoundKindObjects] += ((object - 0xf7) * right) / 6;
        self->ambient_count[kSoundKindObjects] =
            self->ambient_left[kSoundKindObjects] + self->ambient_right[kSoundKindObjects];
    }
}

// The wave on every fourth cell of open water (the cell and its neighbours 3 away are water, no object).
void QueueWave(const CellPass& p, const DrawCell& cell, std::uint32_t column, std::uint32_t row, std::int32_t x,
               std::int32_t y, std::uint32_t light) {
    const DrawDataView* const d = p.data;
    if (column > p.lastColumn - 3 || row > p.rows - 3 || cell.terrain >= 0x10 ||  // noqa-style: terrain classes
        d->cells[column + 3][row + 3].terrain >= 0x10 || d->cells[column + 3][row].terrain >= 0x10 ||  // noqa-style: terrain classes
        d->cells[column][row + 3].terrain >= 0x10 || cell.object != 0 ||  // noqa-style: terrain classes
        ((static_cast<std::uint32_t>(d->origin_column) + column) & 3) != 0 ||
        ((row + static_cast<std::uint32_t>(d->origin_row)) & 3) != 0) {
        return;
    }
    const std::uint32_t frame = ((d->clock >> 3) + static_cast<std::uint32_t>(d->origin_row) +
                                 static_cast<std::uint32_t>(d->origin_column) + column + row) &
                                31;
    const std::uint32_t image = FrameOf(Animation(p.self, kWaveAnimation), static_cast<std::int32_t>(frame));
    S3RE_CALL(kQueueSprite, CDrawer_QueueSprite)(p.self, nullptr, 1, static_cast<std::uint32_t>(x),
                                        static_cast<std::uint32_t>(y - cell.lift), image, light);
}

void QueueCellContents(const CellPass& p, DrawCell& cell, std::uint32_t column, std::uint32_t row, std::int32_t x,
                       std::int32_t y, std::int32_t light) {
    const auto args = [&](std::uintptr_t fn) {
        reinterpret_cast<Fn5>(fn)(p.self, nullptr, U(p.data), column, row, static_cast<std::uint32_t>(x),
                                  static_cast<std::uint32_t>(y));
    };
    if (light > kDarkLight) {
        std::uint32_t object = cell.object;
        if (object == 0 && (cell.direction & 0x40) && (cell.terrain & 0xf0)) {
            object = 0xfe;
        }
        S3RE_CALL_AS(kQueueLandscapeObject, CDrawer_QueueLandscapeObject, Fn6)(p.self, nullptr, U(p.data), column, row,
                                                     static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                                                     object);
        if (cell.animation != 0 && cell.animation >= 0x8000) {  // noqa-style: a flag bit
            args(CallAddress(S3RE_CALL(kQueueCellObject, CDrawer_QueueCellObject)));
        }
        if (cell.animation != 0 && cell.animation < 0x8000) {  // noqa-style: a flag bit
            args(CallAddress(S3RE_CALL(kQueueBuilding, CDrawer_QueueBuilding)));
        }
        if (cell.settler != 0 && light > kDarkLight && column != p.firstColumn && row != 0 &&
            column != p.lastColumn && row != p.rows) {
            args(CallAddress(S3RE_CALL(kQueueSettler, CDrawer_QueueSettler)));
        }
        return;
    }
    // Under the fog: what was seen there.
    const std::uint16_t seen = cell.seen_object;
    const std::uint16_t kind = seen & 0xf800;
    if (kind == 0x1800) {  // noqa-style: masked kind bits
        S3RE_CALL_AS(kQueueLandscapeObject, CDrawer_QueueLandscapeObject, Fn6)(p.self, nullptr, U(p.data), column, row,
                                                     static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                                                     seen & 0xff);
        return;
    }
    S3RE_CALL_AS(kQueueLandscapeObject, CDrawer_QueueLandscapeObject, Fn6)(p.self, nullptr, U(p.data), column, row, static_cast<std::uint32_t>(x),
                                                 static_cast<std::uint32_t>(y), 0);
    if (kind == 0x1000) {  // noqa-style: masked kind bits
        cell.animation = static_cast<std::uint16_t>(((seen & 0x3f) << 7) + ((seen >> 6) & 0xf));
        args(CallAddress(S3RE_CALL(kQueueCellObject, CDrawer_QueueCellObject)));
    } else if (kind == 0x800) {  // noqa-style: masked kind bits
        cell.animation = 0xffff;
        cell.building_type = static_cast<std::uint8_t>(seen & 0x3f);
        cell.unk12 = 0;
        cell.building_flags &= 0xfd;
        cell.unk0c = static_cast<std::uint8_t>(static_cast<std::uint8_t>(seen) >> 6);
        cell.building_progress = static_cast<std::uint8_t>(((seen >> 8) & 3) * 60);
        args(CallAddress(S3RE_CALL(kQueueBuilding, CDrawer_QueueBuilding)));
    }
}

void QueueCells(CDrawer* self, DrawDataView* data) {
    std::int32_t rowX = g_sidebarWidth - ((data->view_x - data->grid_x) & 15) - 32;
    std::int32_t y = -18 - data->scroll_add_y;
    const auto columns = static_cast<std::uint32_t>(data->visible_columns);
    const auto rows = static_cast<std::uint32_t>(data->visible_rows);
    std::uint32_t firstColumn = 0;
    for (std::uint32_t row = 0; row <= rows; ++row) {
        std::int32_t x = rowX;
        const std::uint32_t lastColumn = columns + firstColumn;
        const CellPass pass{self, data, firstColumn, lastColumn, rows};
        for (std::uint32_t column = firstColumn; column <= lastColumn; ++column, x += 16) {
            DrawCell& cell = data->cells[column][row];
            const std::int32_t slice = x / kSliceWidth;
            if (slice >= 0 && slice < kAmbientSlices) {
                CountAmbientSources(self, cell, slice, y);
            }
            const std::int32_t light = (cell.direction & 0x3f) << 2;
            QueueWave(pass, cell, column, row, x, y, static_cast<std::uint32_t>(light));
            QueueCellContents(pass, cell, column, row, x, y, light);
        }
        y += 9;
        if ((row & 1) == 1) {
            ++firstColumn;
            rowX += 8;
        } else {
            rowX -= 8;
        }
    }
}

// --- 10. extra sprites ------------------------------------------------------------

void QueueExtraSprites(CDrawer* self, const DrawDataView* data) {
    for (std::uint32_t i = 0; i < data->extra_count; ++i) {
        const DrawExtraSprite& e = data->extras[i];
        if (e.param > kDarkLight && e.animation != 0xffffffffu) {
            const std::uint32_t queueRow = static_cast<std::uint32_t>((e.row - data->origin_row) * 2);
            const auto x = static_cast<std::uint32_t>(e.x - data->view_x + g_sidebarWidth);
            const auto y = static_cast<std::uint32_t>(e.y - data->view_y);
            if (e.colour != kNoColour) {
                const std::uint32_t palette = S3RE_CALL(kPalettePointer, CGraphicsData_PalettePointer)(
                    self->graphics, nullptr, e.colour + kPaletteGroup, static_cast<std::uint32_t>(e.param));
                std::uint32_t slot = 0;
                std::uint32_t list = *P<const std::uint32_t>(S3RE_CALL(kColorIndexedAnimationPointer, CGraphicsData_ColorIndexedAnimationPointer)(
                    self->graphics, nullptr, U(&slot), e.animation));
                std::uint32_t imageSlot = 0;
                const std::uint32_t layer = *P<const std::uint32_t>(
                    S3RE_CALL(kListImage, GfxDword_ListImage)(&list, nullptr, U(&imageSlot), static_cast<std::uint32_t>(e.frame)));
                const std::uint32_t record =
                    S3RE_CALL(kQueueColourLayer, CDrawer_QueueColourLayer)(self, nullptr, queueRow, x, y, layer, palette);
                S3RE_CALL(kQueueSpriteWithColour, CDrawer_QueueSpriteWithColour)(self, nullptr, queueRow, x, y, 0,
                                                              static_cast<std::uint32_t>(e.param), record);
            } else {
                const std::uint32_t image = FrameOf(Animation(self, e.animation), e.frame);
                S3RE_CALL(kQueueSpriteWithColour, CDrawer_QueueSpriteWithColour)(self, nullptr, queueRow, x, y, image,
                                                              static_cast<std::uint32_t>(e.param), 0);
            }
        }
        if (e.sound != 0xffffffffu && static_cast<std::uint8_t>(S3RE_CALL_AS(kSoundIsEnabled, CSoundData_IsEnabled, Fn0)(self->sound,
                                                                                                        nullptr)) != 0) {
            void* const effect =
                P<void>(S3RE_CALL_AS(kSoundGetEffect, CSoundData_GetEffect, Fn2)(self->sound, nullptr, e.sound, kAnyVariant));
            S3RE_CALL(kSoundEffectPlay, DirectX_CSoundEffect_Play)(effect, nullptr, 0, 0, 0);
        }
    }
}

// --- 11. drawing the queues -------------------------------------------------------

std::uint32_t Point(std::uint32_t* storage, std::int32_t x, std::int32_t y) {
    return S3RE_CALL_AS(kPoint16, Point16_Construct, Fn2)(storage, nullptr, static_cast<std::uint16_t>(x),
                                           static_cast<std::uint16_t>(y));
}


struct Clip {
    std::int32_t left, top, right, bottom;
};

void DrawQueues(CDrawer* self, const DrawDataView* data, const Clip& clip) {
    void* const desc = &self->surface_descriptor;
    const auto shift = static_cast<std::uint32_t>((data->view_y + data->view_x) & 1);
    for (std::uint32_t row = 0; row < kDrawRows; ++row) {
        std::uint32_t at = row;
        for (std::int32_t n = self->shadows.counts[row]; n != 0; --n) {
            const ShadowRecord& r = self->shadows.records[at];
            std::uint32_t image = r.sprite;
            std::uint32_t point = 0;
            const std::uint32_t pos = Point(&point, r.x, r.y);
            S3RE_CALL_AS(kDrawShadow, GfxDword_DrawShadow, Fn5)(&image, nullptr, U(desc), pos, U(&clip), shift, r.fraction);
            at = r.next;
        }
    }
    for (std::uint32_t row = 0; row < kDrawRows; ++row) {
        std::uint32_t at = row;
        for (std::int32_t n = self->sprites.counts[row]; n != 0; --n) {
            const SpriteRecord& r = self->sprites.records[at];
            if (r.colour_layer != 0) {
                const ColourRecord& c = self->colour_layers.records[r.colour_layer];
                std::uint32_t layer = c.sprite;
                std::uint32_t point = 0;
                const std::uint32_t pos = Point(&point, c.x, c.y);
                S3RE_CALL_AS(kDrawColorIndexed, GfxDword_DrawColorIndexed, Fn4)(&layer, nullptr, U(desc), pos, U(&clip), c.param);
            }
            std::uint32_t image = r.sprite;
            if (static_cast<std::uint8_t>(S3RE_CALL(kIsValid, GfxDword_IsValid)(&image, nullptr)) != 0) {
                std::uint32_t point = 0;
                const std::uint32_t pos = Point(&point, r.x, r.y);
                S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, Fn5)(&image, nullptr, U(desc), pos, U(&clip), r.param, r.fraction);
            }
            at = r.next;
        }
    }
}

// --- 12. minimap rows, frame, view rect, selection ----------------------------

// The minimap's rows from the side panel's edge on (drawn over the frame).
void DrawMinimapBesidePanel(CDrawer* self, const DrawDataView* data) {
    for (std::int32_t row = 0; row < 3 * g_minimapWidth + 2 * (g_minimapLeft - g_sidebarWidth); ++row) {
        const std::int32_t shift = (g_minimapWidth - row - 1) / 2;
        std::int32_t column = g_sidebarWidth - g_minimapLeft - shift;
        std::uint16_t* out =
            Pixels(self) + ((row + g_minimapTop) * HalfPitch(self) + column + g_minimapLeft + shift);
        const std::uint16_t* in = data->minimap + (row * g_minimapWidth + column);
        for (; column < g_minimapWidth; ++column) {
            *out++ = *in++;
        }
    }
}

void DrawFrameSprite(CDrawer* self, std::uint32_t id, std::int32_t y, const Clip& display) {
    std::uint32_t image = FrameOf(Animation(self, id), g_displayMode - 1);
    std::uint32_t point = 0;
    const std::uint32_t pos = Point(&point, g_sidebarWidth, y);
    S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, Fn5)(&image, nullptr, U(&self->surface_descriptor), pos, U(&display),
                                       kFrameBrightness, kWhole);
}

bool InMinimap(std::int32_t column, std::int32_t row) {
    return column >= 0 && column < g_minimapWidth && row >= 0 && row < g_minimapWidth;
}

// Paints the previous view rect (its four edges) back from the minimap.
void RestoreMinimapViewRect(CDrawer* self, const DrawDataView* data) {
    const std::int32_t* const old = &self->unk05f694[4];  // x, y, width, height
    if (old[2] == 0 || old[3] == 0) {
        return;
    }
    const std::uint16_t* const minimap = data->minimap;
    const std::int32_t baseX = (g_minimapWidth - 1 - old[1]) / 2 + g_minimapLeft + old[0];
    const std::int32_t baseY = old[1] + g_minimapTop;
    for (std::int32_t i = 0; i < old[2]; ++i) {
        std::int32_t column = i + old[0];
        std::int32_t row = old[1];
        if (InMinimap(column, row)) {
            Pixels(self)[HalfPitch(self) * baseY + baseX + i] = minimap[row * g_minimapWidth + column];
        }
        const std::int32_t w = g_minimapWidth;
        column = ((w - 1 - old[1]) / 2 - (w - old[3] - old[1]) / 2) + i + old[0];
        row = old[1] - 1 + old[3];
        if (InMinimap(column, row)) {
            Pixels(self)[HalfPitch(self) * (baseY - 1 + old[3]) + baseX + i] = minimap[row * g_minimapWidth + column];
        }
    }
    for (std::int32_t i = 0; i < old[3]; ++i) {
        const std::int32_t w = g_minimapWidth;
        std::int32_t column = ((w - 1 - old[1]) / 2 - (w - i - old[1] - 1) / 2) + old[0];
        const std::int32_t row = i + old[1];
        if (InMinimap(column, row)) {
            Pixels(self)[HalfPitch(self) * (baseY + i) + baseX] = minimap[row * g_minimapWidth + column];
        }
        const std::int32_t w2 = g_minimapWidth;
        column = ((w2 - 1 - old[1]) / 2 - (w2 - i - old[1] - 1) / 2) + old[2] - 1 + old[0];
        if (InMinimap(column, row)) {
            Pixels(self)[HalfPitch(self) * (baseY + i) + baseX + old[2] - 1] = minimap[row * g_minimapWidth + column];
        }
    }
}

// Draws the view's rect into the minimap (white) and keeps it for the next frame.
void DrawMinimapViewRect(CDrawer* self, const DrawDataView* data) {
    const std::uint32_t scale = (static_cast<std::uint32_t>(g_minimapWidth.get()) << 8) / data->map_size;
    const std::int32_t x = static_cast<std::int32_t>(static_cast<std::uint32_t>(data->origin_column + 11) * scale) / 256;
    const std::int32_t y = static_cast<std::int32_t>(static_cast<std::uint32_t>(data->origin_row + 16) * scale) / 256;
    const std::int32_t width = static_cast<std::int32_t>(static_cast<std::uint32_t>(data->visible_columns) * scale) / 256;
    const std::int32_t height =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(data->visible_rows - 40) * scale) / 256;
    const std::int32_t baseX = (g_minimapWidth - 1 - y) / 2 + x + g_minimapLeft;
    const std::int32_t baseY = y + g_minimapTop;
    for (std::int32_t i = 0; i < width; ++i) {
        if (InMinimap(i + x, y)) {
            Pixels(self)[HalfPitch(self) * baseY + baseX + i] = kWhite;
        }
        const std::int32_t w = g_minimapWidth;
        const std::int32_t column = ((w - 1 - y) / 2 - (w - y - height) / 2) + x + i;
        if (InMinimap(column, height - 1 + y)) {
            Pixels(self)[(height - 1 + baseY) * HalfPitch(self) + baseX + i] = kWhite;
        }
    }
    for (std::int32_t i = 0; i < height; ++i) {
        const std::int32_t w = g_minimapWidth;
        std::int32_t column = ((w - 1 - y) / 2 - (w - i - y - 1) / 2) + x;
        if (InMinimap(column, y + i)) {
            Pixels(self)[(baseY + i) * HalfPitch(self) + baseX] = kWhite;
        }
        const std::int32_t w2 = g_minimapWidth;
        column = ((w2 - 1 - y) / 2 - (w2 - i - y - 1) / 2) + width - 1 + x;
        if (InMinimap(column, y + i)) {
            Pixels(self)[(baseY + i) * HalfPitch(self) + width + baseX - 1] = kWhite;
        }
    }
    std::int32_t* const rect = self->unk05f694;
    rect[4] = rect[0];
    rect[5] = rect[1];
    rect[6] = rect[2];
    rect[7] = rect[3];
    rect[0] = x;
    rect[1] = y;
    rect[2] = width;
    rect[3] = height;
}

// The rubber band of a drag selection (white).
void DrawSelectionRect(CDrawer* self) {
    if (g_dragSelecting == 0) {
        return;
    }
    std::int32_t left = g_dragStartX;
    std::int32_t right = g_lastMouseX;
    if (left > right) {
        const std::int32_t t = left;
        left = right;
        right = t;
    }
    std::int32_t top = g_dragStartY;
    std::int32_t bottom = g_lastMouseY;
    if (top > bottom) {
        const std::int32_t t = top;
        top = bottom;
        bottom = t;
    }
    if (left < g_sidebarWidth) {
        left = g_sidebarWidth;
    }
    if (right < g_sidebarWidth) {
        right = g_sidebarWidth;
    }
    for (std::int32_t x = left; x <= right; ++x) {
        Pixels(self)[HalfPitch(self) * top + x] = kWhite;
        Pixels(self)[HalfPitch(self) * bottom + x] = kWhite;
    }
    if (bottom - top >= 2) {
        for (std::int32_t y = top + 1; y <= bottom - 1; ++y) {
            Pixels(self)[HalfPitch(self) * y + left] = kWhite;
            Pixels(self)[HalfPitch(self) * y + right] = kWhite;
        }
    }
}

// --- 13. the label --------------------------------------------------------------

void DrawLabel(CDrawer* self, const DrawDataView* data) {
    if (data->label_text != -1) {
        self->number_label_top = data->label_y;
        self->number_label_bottom = data->label_y;
        self->number_label_left = data->label_x;
        self->number_label_right = data->label_x;
        if (self->number_label_top < 15) {
            self->number_label_top = 0;
            self->number_label_bottom = 15;
        } else {
            self->number_label_top -= 15;
        }
        if (self->number_label_left < 90) {
            self->number_label_left = 0;
            self->number_label_right = 90;
        } else {
            self->number_label_left -= 90;
        }
        self->number_label_bottom += 5;
        if (self->number_label_bottom >= g_displayHeight) {
            self->number_label_bottom = g_displayHeight - 1;
        }
        self->number_label_right += 90;
        if (self->number_label_right >= g_displayWidth) {
            self->number_label_right = g_displayWidth - 1;
        }
        self->label_text = data->label_text;
    }
    if (data->label_shown == 0) {
        return;
    }
    const TextRect* const rect = reinterpret_cast<const TextRect*>(&self->number_label_left);
    ClearTextRect(self, *rect);
    const std::uint32_t text = TextAddress(Graphics(self), static_cast<std::uint32_t>(self->label_text));
    TextRect result;
    S3RE_CALL(kDrawTextF, CTextSurface_DrawTextF)(self->text_surface, &result, kLabelFont, rect, kLabelFlags,
                                              P<const char>(text));
    BlitTextRect(self, *reinterpret_cast<const TextRect*>(&self->number_label_left));
}

// --- 14. play time and outcome ------------------------------------------------------

// Two digits of a clock field (the original's: tens '0' below 10).
void Digits(char* out, std::uint32_t value) {
    const std::int32_t v = static_cast<std::int32_t>(value & 0xffff);
    out[1] = static_cast<char>(v % 10 + '0');
    out[0] = static_cast<std::uint16_t>(value) < 10 ? '0' : static_cast<char>(v / 10 + '0');
}

void DrawPlayTime(CDrawer* self) {
    const std::uint32_t seconds = (g_gameTick << 6) / 1000;
    const std::uint32_t second = seconds % 60;
    std::uint32_t minutes = seconds / 60;
    std::uint32_t hours = 0;
    if (static_cast<std::uint16_t>(minutes) > 59) {
        const auto m = static_cast<std::int32_t>(minutes & 0xffff);
        hours = static_cast<std::uint32_t>(m / 60);
        minutes = static_cast<std::uint32_t>(m % 60);
    }
    char text[9];
    Digits(text, hours);
    text[2] = ':';
    Digits(text + 3, minutes);
    text[5] = ':';
    Digits(text + 6, second);
    text[8] = 0;
    const TextRect rect{g_displayWidth - 80, g_displayHeight - 20, g_displayWidth, g_displayHeight};
    ClearTextRect(self, rect);
    TextRect result;
    S3RE_CALL(kDrawTextF, CTextSurface_DrawTextF)(self->text_surface, &result, kLabelFont, &rect, kLabelFlags, text);
    BlitTextRect(self, rect);
}

void DrawOutcome(CDrawer* self, const DrawDataView* data) {
    const std::int32_t outcome = g_gameOutcome;
    const TextRect rect{g_displayWidth - g_layout730f20, 20, g_displayWidth, 47};
    ClearTextRect(self, rect);
    if (outcome >= 0 && outcome <= 2) {
        const std::uint32_t text = TextAddress(U(g_gfxData.get()), kOutcomeTexts[outcome]);
        TextRect result;
        S3RE_CALL(kDrawTextF, CTextSurface_DrawTextF)(self->text_surface, &result, kCaptionFont, &rect, kCaptionFlags,
                                                  P<const char>(text));
    }
    if (data->unk4fe != 0 && data->unk4ff != 0) {
        g_revealMap = 1;
    }
    BlitTextRect(self, rect);
}

// --- 15. unlock ------------------------------------------------------------------

void UnlockDrawSurface(CDrawer* self) {
    void* const surface = self->draw_surface;
    void* const iface = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(surface) + 8);
    const auto unlock = reinterpret_cast<UnlockFn>((*static_cast<void***>(iface))[0x80 / 4]);
    constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
    if (static_cast<std::int32_t>(S3RE_CALL_AS(kCheckResult, DirectX_CSurface_CheckResult, Fn2)(
            surface, nullptr, static_cast<std::uint32_t>(unlock(iface, self->pixels_a4)),
            texts::kDDUnlock.address())) == kSurfaceLost) {
        void* const again = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(surface) + 8);
        const auto unlock2 = reinterpret_cast<UnlockFn>((*static_cast<void***>(again))[0x80 / 4]);
        S3RE_CALL_AS(kCheckResult, DirectX_CSurface_CheckResult, Fn2)(surface, nullptr, static_cast<std::uint32_t>(unlock2(again, self->pixels_a4)),
                                            texts::kDDUnlock.address());
    }
}

// --- the locked part -----------------------------------------------------------------

// 0x4b27fd..0x4b4234 (inside the original's try block).
void DrawLocked(CDrawer* self, DrawDataView* data, std::uint8_t allocator) {
    self->pixels_ec = self->pixels_a4;
    if (static_cast<std::int32_t>(data->sound_volume) != self->unk05f6b4) {
        S3RE_CALL(kSetVolume, CSoundData_SetVolume)(self->sound, nullptr, data->sound_volume);
        self->unk05f6b4 = static_cast<std::int32_t>(data->sound_volume);
    }
    S3RE_CALL_AS(kRenderMessageTexts, CDrawer_RenderMessageTexts, Fn1)(self, nullptr, U(data));
    if (data->caption_text != -1) {
        DrawCaption(self, data, allocator);
    }
    if (data->cursor != self->unk0f0) {
        self->unk0f0 = data->cursor;
        S3RE_CALL(kSetMouseCursor, CDrawer_SetMouseCursor)(self, nullptr, static_cast<std::uint32_t>(data->cursor));
    }
    DrawMinimap(self, data);
    g_hitAreaDrawCount = 0;
    ResetQueues(self);
    S3RE_CALL_AS(kDrawPanel, CDrawer_DrawPanel, Fn1)(self, nullptr, U(data));
    const Clip view{g_sidebarWidth, g_layout7dfd58, static_cast<std::int32_t>(g_screenWidth.get()) + g_sidebarWidth,
                    static_cast<std::int32_t>(g_screenHeight.get()) + g_layout7dfd58};
    for (std::size_t i = 0; i < kAmbientKinds; ++i) {
        self->ambient_left[i] = 0;
        self->ambient_right[i] = 0;
    }
    self->ambient_count[kSoundKindObjects] = 0;
    QueueCells(self, data);
    QueueExtraSprites(self, data);
    DrawQueues(self, data, view);
    DrawMinimapBesidePanel(self, data);
    const Clip display{0, 0, g_displayWidth, g_displayHeight};
    DrawFrameSprite(self, kFrameTop, 0, display);
    DrawFrameSprite(self, kFrameBottom, g_minimapBottom, display);
    RestoreMinimapViewRect(self, data);
    DrawMinimapViewRect(self, data);
    DrawSelectionRect(self);
    DrawLabel(self, data);
    g_hitAreaReadHalf = 1 - g_hitAreaReadHalf;
    g_hitAreaReadCount = g_hitAreaDrawCount;
    for (std::int32_t i = 0; i < kSoundKindObjects; ++i) {
        self->ambient_count[i] = self->ambient_right[i] + self->ambient_left[i];
    }
    S3RE_CALL_AS(kPlayAmbientSounds, CDrawer_PlayAmbientSounds, Fn1)(self, nullptr, U(data));
    if (g_victoryProtectActive != 0) {
        DrawPlayTime(self);
    }
    if (g_gameOutcome != -1) {
        DrawOutcome(self, data);
    }
    S3RE_CALL_AS(kBlitMessageTexts, CDrawer_BlitMessageTexts, Fn1)(self, nullptr, U(data));
}

void DrawLockedUnlockingOnException(CDrawer* self, DrawDataView* data, std::uint8_t allocator) {
    __try {
        DrawLocked(self, data, allocator);
    } __finally {
        if (AbnormalTermination()) {
            UnlockDrawSurface(self);
        }
    }
}

}  // namespace

std::uint32_t __fastcall CDrawer_DrawFrame(CDrawer* self, void* edx, DrawDataView* data, std::uint32_t fullRedraw);
using DrawFrameFn = decltype(&CDrawer_DrawFrame);

S3RE_HOOK(0x004b26c0, CDrawer_DrawFrame, DrawFrameFn, Original_CDrawer_DrawFrame, CDrawer_DrawFrame);

// Purpose: draws one in-game frame: the terrain, the minimap, the side
// panel, every object, building and settler of the visible cells, texts,
// the play time, and shows it.
std::uint32_t __fastcall CDrawer_DrawFrame(CDrawer* self, void* /*edx*/, DrawDataView* data, std::uint32_t fullRedraw) {
    S3RE_CALL(kSignalFrameDone, CDrawThread_SignalFrameDone)(self->draw_thread, nullptr);
    self->race_table = data->race_table;
    if (fullRedraw != 0) {
        data->redraw_minimap = 1;
        data->redraw_panel = 1;
        data->unk044 = 1;
        data->drawn_view_x = kFullRedrawPosition;
        data->drawn_view_y = kFullRedrawPosition;
    }
    const std::uint32_t changed = S3RE_CALL(kChangeDisplayMode, CDrawer_ChangeDisplayMode)(
        self, nullptr, reinterpret_cast<const DisplayOptions*>(data));
    if (static_cast<std::uint8_t>(changed) != 0) {
        return changed;
    }
    MarkBuildSites(data);
    S3RE_CALL_AS(kRenderTerrain, CLandscapeSurface_RenderTerrain, Fn1)(self->surface_5f6cc, nullptr, U(data));
    S3RE_CALL(kBlitVisibleArea, CLandscapeSurface_BlitVisibleArea)(self->surface_5f6cc, nullptr);
    std::memset(&self->surface_descriptor, 0, 0x6c);
    const std::uint32_t descriptorSize = 0x6c;
    std::memcpy(&self->surface_descriptor, &descriptorSize, 4);
    S3RE_CALL_AS(kSurfaceLock, DirectX_CSurface_Lock, Fn3)(self->draw_surface, nullptr, 0, U(&self->surface_descriptor), 0);
    // The original's string temporaries take their allocator byte from the high byte of `data`.
    DrawLockedUnlockingOnException(self, data, static_cast<std::uint8_t>(U(data) >> 24));
    UnlockDrawSurface(self);
    return S3RE_CALL(kDoFlip, CDrawer_DoFlip)(self, nullptr);
}

}  // namespace s3re::game
