#pragma once

// Internal to the side panel drawer CDrawer::DrawPanel (panel_*.cpp): its drawing state and the primitives every menu
// uses. panel_drawer.cpp has the overview.
//
// Positions are in "cells" of g_uiCellSize pixels from the drawing origin (g_drawOriginX / Y). A Point16 cuts them to
// 16 bits.

#include "game/graphics/gfx_records.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/tables.h"
#include "tooling/wrapped.h"

#include <cstdint>
#include <string>

namespace s3re::game::panel {

// A GUI image id (CGraphicsData::GuiImagePointerAt 0x5faca0): GFX file
// (group) in the high word, image in the low word.
constexpr int Img(int file, int index) { return file << 16 | index; }
// The GUI files of the four races (Romans 14, Egyptians 24, Asians 34,
// Amazons 44; probably).
constexpr int RaceGui(int race) { return 14 + 10 * race; }
constexpr int kPanelGui = 3;  // the panel's own GUI file

// A game text id (CGraphicsData::TextAddress 0x5faaa0, group 8).
constexpr int Txt(int index) { return 8 << 16 | index; }

constexpr int kFullBrightness = 255;
constexpr int kDimmed = 100;           // greyed out (not available)
constexpr int kHalfDimmed = 128;       // 0x80: nothing of this kind
constexpr int kWholeSprite = 0x10000;  // DrawSprite's fraction: all of it (16.16)
constexpr int kNoImage = -1;           // an empty slot of an image table

using Rect = gfx::ClipRect;
static_assert(sizeof(Rect) == 16);

// The image of a slot (1..36) of the goods grid; slot 0 reads the entry before the table (0x6a5714), as the original
// does.
inline int GoodsGridImage(int slot) {
    const std::uint32_t* images = g_goodsGridImages.get();
    return images[slot - 1];
}
// The grid slot of a good number (the original reads 0x658a93 + good).
inline int GoodsSlot(int good) {
    const std::int8_t* slots = g_goodsGridSlot.get();
    return slots[good - 1];
}

class PanelDrawer {
public:
    PanelDrawer(CDrawer* self, DrawDataView* data);

    // --- the parts (one per menu; panel_drawer*.cpp) ---
    void DrawFrame();         // panel_drawer.cpp
    void DrawStatistics();    // menu 2 (panel_statistics.cpp)
    void DrawSettlerMenus();  // menu 3 (panel_settlers.cpp)
    void DrawBuildMenu();     // menu 1 (panel_build_menu.cpp)
    void DrawSoldiers();      // menu 5 (panel_soldiers.cpp)
    void DrawPlayers();       // menu 6 (panel_drawer.cpp)
    void DrawMenu7();         // menu 7 (panel_drawer.cpp)
    void DrawMessageMenus();  // menus 8, 9, 10, 12 (panel_drawer.cpp)
    void DrawBuildingInfo();  // menu 4 (panel_building_info.cpp)
    void DrawMenu11();        // menu 11 (panel_drawer.cpp)
    void DrawButtonRow();     // panel_drawer.cpp

    // --- parts of the menus ---
    void DrawShares();  // panel_statistics.cpp
    void DrawGoodsMap();
    void DrawHistoryChart();  // panel_settlers.cpp
    void DottedLine(int width, int middle, int gap, bool shown, int y);
    int RaceSettlerImage(int kind) const;
    void DrawSoldierCounts();                          // panel_soldiers.cpp
    void DrawBuildingPicture(int type, int x, int y);  // panel_building_info.cpp
    void BuildingName();
    void DrawBuildingPage(int type);
    void DrawStockPanel(int owner);
    void DrawInputGoods();
    static void SpreadInputColumns(const int* goods, int* columns);
    void DrawTradePage();
    void DrawShipPage(int type, bool page14);
    void DrawGoodsChoicePage();

    // --- positions ---
    int Cell() const { return g_uiCellSize; }
    int X(int cells) const { return g_drawOriginX + cells * Cell(); }
    int Y(int cells) const { return g_drawOriginY + cells * Cell(); }

    // --- primitives (calls of the original functions, in the original's order) ---
    // GuiImagePointerAt(id, display mode - 1), Point16(x, y), DrawGuiImage
    // with the screen as the clip.
    void Gui(int id, int x, int y, int brightness = kFullBrightness);
    // An animation's image for the display mode (image mode - 1 if the list has it, else 0).
    void SpriteForMode(int animation, int x, int y, const Rect* clip);
    // AnimationPointer(animation) into list_; the out-of-line
    // GfxDword::ListImageChecked 0x4b19c0 (index) into sprite_.
    void SelectSprite(int animation, int index);
    // Selects an image of the animation, image 0 when out of range.
    void SelectSpriteInline(int animation, int index);
    // DrawSprite of sprite_ at (x, y).
    void DrawSprite(int x, int y, const Rect* clip, int brightness);

    // CDrawer helpers (text_panels.cpp, value_bar.cpp, ...), by address.
    void ClearPanelText();  // ClearTextRect of the panel area +0x5f654
    void PanelText(int row, int lines, int id);
    void PanelTextFont1(int row, int lines, int id);
    void PanelTextArg(int row, int lines, int id, int arg);
    void PanelTextIndentedArg(int row, int lines, int id, int arg);
    void PanelTextLeftHalf(int row, int lines, int id);
    void PanelTextRightHalf(int row, int lines, int id);
    void PanelTextAt(int row, int column, int lines, int id);
    void PanelTextAtFont1(int row, int column, int lines, int id);
    void PanelTextAtArg(int row, int column, int lines, int id, int arg);
    void PanelNumber(int column, int row, int value);
    void PanelPercent(int column, int row, int value);
    int PanelHundredths(int font, int x, int y, int value);
    void PanelCaption(int row, const char* text);
    void PanelString(int row, int lines, const std::string& text);
    void DrawStatisticsBar(int column, int row, int value);
    void DrawValueBar(int left, int top, int right, int bottom, int value, int limit);
    void PutPixel(int x, int y, std::uint32_t colour);
    void ClearTextRect(int x, int y, int width, int height);
    void BlitTextRect(int x, int y, int width, int height);
    // Dirk::CTextSurface::DrawTextF(font 1, rect, centred, format, value);
    // with the blit of the rect (BlitTextRect) after it, or only "%u".
    void DrawTextFormat(const Rect& rect, const char* format, int value);
    void TextInRect(const Rect& rect, const char* format, int value);
    void NumberInRect(const Rect& rect, int value);
    int RaceOfPlayer(int player);         // Render::Entry204 0x4c7ab0
    int BuildingAnimationSlot(int type);  // 0x4b1a00

    // Draw-data values of the panel (meaning per menu).
    int Value(int offset) const;
    int Race() const { return data_->build_race; }
    // The drawer's panel area +0x5f654 (the clip of some sprites).
    const Rect* PanelArea() const { return &self_->panel; }

    CDrawer* self_;
    DrawDataView* data_;
    Rect screen_;             // (0, 0, display width, display height): the clip of the GUI images
    Rect textRect_;           // the rect of the number texts, first the panel area +0x5f654
    gfx::GfxDword list_{};    // the image list of the last animation
    gfx::GfxDword sprite_{};  // the image DrawSprite draws
    std::string name_;        // the player name of menu 6
};

}  // namespace s3re::game::panel
