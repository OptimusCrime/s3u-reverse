#pragma once

// The fields of the in-game drawer (CDrawer, Dirk\Draw.cpp; 0x5f700 bytes,
// base DirectX::CGameDrawer; re/ui_classes.md) that our code uses.
//
// While a frame is drawn, the drawing code (Render_sub_4a9960, 0x4c85a0,
// 0x4d3050, ...) does not blit sprites at once: it queues them per screen
// row ("row", 0..249) into three record pools, and 0x4b26c0 draws the
// rows in order afterwards (0x4b34d3..0x4b3664): first the shadows, then
// the sprites, each sprite followed by its player-colour layer. Every row
// is a chain of records that starts at a sentinel record (shadows and
// sprites: record `row`; colour layers: record `row` + 1, so record 0 means
// "none") and whose last record is always an empty one (tails[row]): a new
// entry is written into that empty record, which then links to a fresh
// empty record (number `used`). 0x4b26c0 resets the pools before a frame
// (tails[i] = i or i + 1, counts 0, used 250 / 250 / 251).

#include "game/framework/framework_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/class_types.h"
#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

// A queued shadow (drawn with GfxDword::DrawShadow 0x5fcdc0).
struct ShadowRecord {
    std::uint32_t next;      // +0x00 next record of the row
    std::int32_t x, y;       // +0x04 screen position (read as words)
    std::uint32_t fraction;  // +0x0c visible-height fraction, 16.16 (0x10000 = all)
    gfx::GfxDword sprite;    // +0x10
};
static_assert(sizeof(void*) != 4 || sizeof(ShadowRecord) == 0x14);

// A queued sprite (GfxDword::DrawSprite 0x5fadb0).
struct SpriteRecord {
    std::uint32_t next;          // +0x00
    std::int32_t x, y;           // +0x04
    std::uint32_t param;         // +0x0c passed to DrawSprite before the fraction (meaning not named yet)
    std::uint32_t fraction;      // +0x10 visible-height fraction, 16.16
    std::uint32_t colour_layer;  // +0x14 its ColourRecord, drawn right after it (0 = none)
    gfx::GfxDword sprite;        // +0x18
};
static_assert(sizeof(void*) != 4 || sizeof(SpriteRecord) == 0x1c);

// A queued player-colour layer (GfxDword::DrawColorIndexed 0x5fc5f0).
struct ColourRecord {
    std::uint32_t next;    // +0x00
    std::int32_t x, y;     // +0x04
    const std::uint16_t* palette;  // +0x0c the player's colours (CGraphicsData::PalettePointer 0x5fac10)
    gfx::GfxDword sprite;  // +0x10
};
static_assert(sizeof(void*) != 4 || sizeof(ColourRecord) == 0x14);

constexpr std::size_t kDrawRows = 250;

template <typename Record, std::size_t Capacity>
struct DrawQueue {
    Record records[Capacity];
    std::uint32_t tails[kDrawRows];   // the empty last record of each row
    std::int32_t counts[kDrawRows];   // entries queued per row
    std::uint32_t used;               // records handed out so far (the queue is full at Capacity)
};

// Sounds of the surroundings (birds, sea, ...), per kind (17): sources
// counted while drawing, left and right of the screen centre, and in all
// (CDrawer::AmbientSoundPan / AmbientSoundVolume; 0x4c7730 plays them).
constexpr std::size_t kAmbientKinds = 17;

// A DirectX::CGameDrawer (+0x0c the game window, SetDisplayMode sends it
// 0x804; +0x7c surfacesMade: SetDisplayMode releases and recreates the
// surfaces when set).
// CDrawer::label_text, DrawDataView::label_text: no (new) text.
inline constexpr std::int32_t kNoLabelText = -1;

struct CDrawer : framework::CGameDrawer {
    CDrawer(gfx::CDrawThread* thread, const framework::CDirectDraw* directDraw, std::uint32_t lobbyFlag);  // 0x42c820
    virtual ~CDrawer() noexcept(false);                                   // 0x42ca00; slot 0: 0x42c9b0
    std::uint32_t RestoreSurfaces() override;                             // slot 4: 0x42cb30
    std::uint32_t ReleaseSurfaces(std::uint32_t keepGraphics) override;   // slot 5: 0x42caa0
    std::uint32_t SetConfiguredDisplayMode() override;                    // slot 10: 0x42ca70
    std::uint32_t CreateSurfaces(std::uint32_t keepGraphics) override;    // slot 11: 0x42ca90
    virtual std::uint32_t InitSurfaces(std::uint32_t keepGraphics);       // slot 12: 0x42e430

    std::uint8_t unk07d[0x80 - 0x7d];
    ddraw::SurfaceDesc surface_descriptor;            // +0x080 of the locked draw surface; the GfxDword draw methods
                                                      //        get it, the rest uses its pitch and surface (pixels)
    std::uint16_t* pixels_ec;                         // +0x0ec another one (debug text glyphs)
    std::int32_t unk0f0;                              // +0x0f0 set to -1 by ApplyScreenLayout 0x4c6d40; the cursor
                                                      //        last set by the frame drawer 0x4b26c0
    std::int32_t minimap_copied;                      // +0x0f4 1: the frame drawer copied the whole minimap last frame
    std::int32_t panel_redraw;                        // +0x0f8 1: the side panel is drawn again next frame
                                                      //        (CDrawer::DrawPanel 0x4b4d00)
    std::int32_t panel_buttons_redraw;                // +0x0fc 1: the buttons below the panel are drawn again
    std::uint8_t unk100[0x204 - 0x100];
    const std::int32_t* race_table;                     // +0x204 the draw data's +0x50 (Render::Entry204 0x4c7ab0)
    std::int32_t label_text;                          // +0x208 the label's text id (the frame drawer 0x4b26c0)
    DrawQueue<ShadowRecord, 4000> shadows;            // +0x00020c
    DrawQueue<SpriteRecord, 8000> sprites;            // +0x014260
    DrawQueue<ColourRecord, 4000> colour_layers;      // +0x04b534
    std::int32_t ambient_left[kAmbientKinds];         // +0x05f588
    std::int32_t ambient_right[kAmbientKinds];        // +0x05f5cc
    std::int32_t ambient_count[kAmbientKinds];        // +0x05f610
    gfx::ClipRect panel;                              // +0x05f654 the panel area (CDrawer::InitPanelFonts
                                                      //   0x4c6f60: X, Y + 24 C, X + 40 C, Y + 90 C;
                                                      //   C = g_uiCellSize, (X, Y) = the drawing origin)
    std::int32_t unk05f664;                           // +0x05f664 set to g_sidebarWidth by InitPanelFonts
    std::int32_t unk05f668;                           // +0x05f668 set to 0 by InitPanelFonts
    std::int32_t unk05f66c;                           // +0x05f66c set to g_displayWidth by InitPanelFonts
    std::int32_t unk05f670;                           // +0x05f670 set to g_displayHeight by InitPanelFonts
    gfx::ClipRect number_label;                       // +0x05f674 the rect of a settler's number label (catapult
                                                      //   stones; CDrawer::QueueSettler 0x4c85a0 sets
                                                      //   it, passes it to DrawTextF and re-reads it)
    gfx::ClipRect panel_text;                         // +0x05f684 the rect of the panel text being drawn (the
                                                      //   text helpers 0x4d6a30..0x4d78d0 set it, pass
                                                      //   it to DrawTextF and re-read it; text_panels.cpp)
    std::int32_t unk05f694[8];                        // +0x05f694 cleared by InitPanelFonts; the frame drawer's
                                                      //   minimap view rect (x, y, width, height) and at
                                                      //   [4..7] the one of the previous frame
    std::int32_t unk05f6b4;                           // +0x05f6b4 set to -1 by the constructor 0x42c820
    gfx::CGraphicsData* graphics;                     // +0x05f6b8 where the sprites come from
                                                      //           (CDrawer::QueueCellObject 0x4d5a50)
    sound::CSoundData* sound;                                      // +0x05f6bc the CSoundData of the drawing's sound effects
                                                      //           (PlayAmbientSounds 0x4c7730, CDrawer::QueueLandscapeObject 0x4d3050)
    framework::CPrimaryFlipSurface* primary_surface;  // +0x05f6c0 the surfaces CDrawer::InitSurfaces 0x42e4xx creates
    framework::CPrimarySurface* back_surface;         // +0x05f6c4  (primary = the flip surface, DoFlip 0x42cd70);
    framework::CSimpleSurface* draw_surface;          // +0x05f6c8  ReleaseSurfaces 0x42caa0 forgets all four;
                                                      //   flip mode: the back buffer (CFlipSurface::GetBackBuffer),
                                                      //   else a COffscreenSurface (InitSurfaces dynamic_casts it
                                                      //   from CSimpleSurface; re/structs.md "DirectX surfaces")
    framework::CLandscapeSurface* surface_5f6cc;                          // +0x05f6cc
    gfx::CDrawThread* draw_thread;                                // +0x05f6d0 the CDrawThread that created it (constructor 0x42c820)
    std::uint8_t lobby;                               // +0x05f6d4 the constructor's lobby flag (CDrawThread +0x70)
    std::uint8_t software_cursor;                     // +0x05f6d5 the cursor is drawn into mouse_surface (else Windows' cursor)
    std::uint8_t unk05f6d6[0x5f6d8 - 0x5f6d6];
    gfx::CMouseSurface* mouse_surface;                // +0x05f6d8 the Dirk::CMouseSurface of the software cursor
    std::int32_t cursor_id;                           // +0x05f6dc the current mouse cursor (0..8; -1 none), SetMouseCursor 0x42cb60
    CTextSurface* text_surface;                               // +0x05f6e0 the Dirk::CTextSurface the panel texts are drawn into
    std::uint8_t flipping;                            // +0x05f6e4 1: primary_surface is a flip chain (InitSurfaces 0x42e430)
    std::uint8_t unk05f6e5[0x5f6e8 - 0x5f6e5];
    std::int32_t landscape_view[4];                   // +0x05f6e8 the landscape surface's view rect (left = g_sidebarWidth,
                                                      //   top = g_layout7dfd58, + g_screenWidth / Height; InitSurfaces)
    framework::SurfaceCopyFn flip_callback;                          // +0x05f6f8 called by DoFlip 0x42cd70 on draw_surface (set by InitSurfaces:
                                                      //   SurfaceCopy_SelectFastest's routine)
    framework::SurfaceCopyFn landscape_blit;                 // +0x05f6fc the landscape surface's copy routine (SelectFastest;
                                                      //   CLandscapeSurface::SetBlitFunction), zeroed by the constructor

    // <generated methods: python tools/class_methods.py gen>
    std::int32_t AmbientSoundPan(std::uint32_t kind);
    std::int32_t AmbientSoundVolume(std::uint32_t kind, std::int32_t low, std::int32_t high, std::int32_t offset);
    void ApplyScreenLayout();
    void BlitMessageTexts(const s3re::game::DrawDataView* data);
    void BlitTextRect(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);
    std::uint32_t BuildingAnimationSlot(std::uint32_t type);
    std::uint32_t ChangeDisplayMode(const s3re::game::DrawDataView* data);
    void ClearTextRect(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height);
    void* Construct(s3re::game::gfx::CDrawThread* thread, const s3re::game::framework::CDirectDraw* directDraw, std::uint32_t lobby);
    void Destroy();
    std::uint32_t DoFlip();
    std::uint32_t DrawFrame(s3re::game::DrawDataView* data, std::uint32_t fullRedraw);
    void DrawGlyphRow(std::uint32_t column, std::uint32_t row, std::uint32_t bits);
    void DrawPanel(s3re::game::DrawDataView* data);
    void DrawStatisticsBar(std::uint32_t column, std::uint32_t row, std::uint32_t length);
    void InitPanelFonts();
    void PanelCaption(std::int32_t row, const char* text);
    std::uint32_t PanelHundredths(std::uint32_t font, std::int32_t x, std::int32_t y, std::uint32_t value);
    void PanelNumber(std::int32_t column, std::int32_t row, std::uint32_t value);
    void PanelPercent(std::int32_t column, std::int32_t row, std::uint32_t value);
    void PanelText(std::int32_t row, std::int32_t lines, std::uint32_t id);
    void PanelTextArg(std::int32_t row, std::int32_t lines, std::uint32_t id, std::uint32_t argument);
    void PanelTextAt(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id);
    void PanelTextAtArg(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id, std::uint32_t argument);
    void PanelTextAtFont1(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id);
    void PanelTextFont1(std::int32_t row, std::int32_t lines, std::uint32_t id);
    void PanelTextIndentedArg(std::int32_t row, std::int32_t lines, std::uint32_t id, std::uint32_t argument);
    void PanelTextLeftHalf(std::int32_t row, std::int32_t lines, std::uint32_t id);
    void PanelTextRightHalf(std::int32_t row, std::int32_t lines, std::uint32_t id);
    std::uint32_t PlayAmbientSounds(const s3re::game::DrawDataView* data);
    void QueueBuilding(const s3re::game::DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y);
    void QueueCellObject(const s3re::game::DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y);
    std::uint32_t QueueColourLayer(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite, const std::uint16_t* palette);
    void QueueLandscapeObject(const s3re::game::DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x, std::uint32_t y, std::uint32_t object);
    void QueueSettler(const s3re::game::DrawDataView* data, std::uint32_t column, std::uint32_t row, std::int32_t x, std::int32_t y);
    void QueueShadow(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite);
    void QueueShadowPart(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite, std::uint32_t fraction);
    void QueueSprite(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite, std::uint32_t param);
    void QueueSpritePart(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite, std::uint32_t param, std::uint32_t fraction);
    void QueueSpriteWithColour(std::int32_t row, std::uint32_t x, std::uint32_t y, s3re::game::gfx::GfxDword sprite, std::uint32_t param, std::uint32_t colourLayer);
    void RenderMessageTexts(const s3re::game::DrawDataView* data);
    std::uint32_t SetDisplayMode(std::uint32_t width, std::uint32_t height, std::uint32_t bpp, std::uint32_t refresh, std::uint32_t arg6);
    std::uint32_t SetMouseCursor(std::int32_t id);
    void ShowPeerConnectionMessages(void* surface, s3re::game::gfx::CGraphicsData* graphics);
    // </generated methods>
};

#pragma pack(pop)

static_assert(sizeof(void*) != 4 || offsetof(CDrawer, window) == 0xc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, unk0f0) == 0xf0);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, minimap_copied) == 0xf4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, race_table) == 0x204);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, label_text) == 0x208);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, surface_descriptor) == 0x80);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, panel_redraw) == 0xf8);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, panel_buttons_redraw) == 0xfc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, surface_descriptor.pitch) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, surface_descriptor.surface) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, pixels_ec) == 0xec);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, shadows) == 0x20c);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, shadows.tails) == 0x13a8c);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, shadows.counts) == 0x13e74);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, shadows.used) == 0x1425c);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, sprites) == 0x14260);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, sprites.tails) == 0x4ad60);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, sprites.counts) == 0x4b148);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, sprites.used) == 0x4b530);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, colour_layers) == 0x4b534);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, colour_layers.tails) == 0x5edb4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, colour_layers.counts) == 0x5f19c);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, colour_layers.used) == 0x5f584);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, ambient_left) == 0x5f588);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, ambient_right) == 0x5f5cc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, ambient_count) == 0x5f610);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, graphics) == 0x5f6b8);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, sound) == 0x5f6bc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, number_label) == 0x5f674);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, panel_text) == 0x5f684);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, panel) == 0x5f654);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, unk05f670) == 0x5f670);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, unk05f694) == 0x5f694);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, text_surface) == 0x5f6e0);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, primary_surface) == 0x5f6c0);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, surface_5f6cc) == 0x5f6cc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, software_cursor) == 0x5f6d5);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, mouse_surface) == 0x5f6d8);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, cursor_id) == 0x5f6dc);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, unk05f6b4) == 0x5f6b4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, draw_thread) == 0x5f6d0);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, lobby) == 0x5f6d4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, flip_callback) == 0x5f6f8);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, flipping) == 0x5f6e4);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, landscape_view) == 0x5f6e8);
static_assert(sizeof(void*) != 4 || offsetof(CDrawer, landscape_blit) == 0x5f6fc);
static_assert(sizeof(void*) != 4 || sizeof(CDrawer) == 0x5f700);

#if S3RE_WITH_TESTS
template <typename T>
CDrawer* DrawerOf(T* self) {
    return reinterpret_cast<CDrawer*>(self);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

#include "game/graphics/drawer_methods.h"
