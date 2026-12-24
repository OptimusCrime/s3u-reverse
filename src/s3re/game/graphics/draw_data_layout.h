#pragma once

// The draw-data buffer (DrawData, 0xc7720 bytes, filled by
// CLogicThread::PrepareDrawData 0x51f110; constructor in
// logic/draw_data.cpp) as the drawing code reads it: the fields the
// drawer functions use, and the 130 x 130 grid of 48-byte cells at +0x500
// (the visible part of the map, [column][row]). Only the fields our code
// reads are named; meanings without evidence are left as unkXXX with how
// they are used.

#include "game/logic/message_line.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

// One visible map cell (48 bytes).
struct DrawCell {
    std::uint8_t lift;            // +0x00 drawn this many pixels higher (the terrain height)
    std::uint8_t shading;         // +0x01 the terrain's brightness factor (times the light, +0x05 low 6 bits;
                                  //       the landscape renderer 0x54cbd0)
    std::uint8_t terrain;         // +0x02 the terrain type (picks the landscape texture, 0x54cbd0; 0x50 and
                                  //       2..7 are waters for QueueLandscapeObject)
    std::uint8_t object;          // +0x03 the landscape object (tile byte 7)
    std::uint8_t owner;           // +0x04 player (0xff: none)
    std::uint8_t direction;       // +0x05 low 6 bits: the light (the sprites' parameter / 4; times +0x01 the
                                  //       terrain's shade in 0x54cbd0); bit 7: the cell changed (its
                                  //       triangles are drawn again)
    std::uint8_t unk06;
    std::uint8_t marker;          // +0x07 1..0x20: a marker drawn on the cell (QueueLandscapeObject's tail)
    std::uint16_t seen_object;    // +0x08 (0xf800 bits 0x1800: an object seen under the fog, low byte)
    std::uint16_t pile_or_building;  // +0x0a a pile: low 7 bits the frame + 1 (0 = nothing), bits 7..14 the object
                                     //       type; a building's cell: its number (compared with g_selectedBuilding)
    std::uint8_t race_or_resources;  // +0x0c a building's race 0..3; else the tile's resources (the low nibble picks
                                     //       QueueLandscapeObject's water animation)
    std::uint8_t building_type;   // +0x0d a building's type 1..0x38 (re/structs.md; the frame drawer 0x4b26c0
                                  //       sets it from a building seen under the fog); a ship under
                                  //       construction: its progress + 1 (0: finished)
#pragma warning(push)
#pragma warning(disable : 4201)  // nameless struct in a union
    union {
        struct {  // a building's cell
            std::uint8_t pile_amounts[2];  // +0x0e the amounts of its piles 0 and 1 (the first is also the frame of
                                           //       the extra sprite of the types 0x2a, 0x2c, 0x2e, 0x36)
            std::uint8_t building_progress;  // +0x10 construction: 0 finished, 1 nothing drawn, 2.. the visible
                                             //       part (a fog-seen building: bits 8..9 times 60)
            std::uint8_t sequences;        // +0x11 number of sequence animations (types 0x17, 0x31)
            std::uint8_t workers[6];       // +0x12 worker animations on (types 0x10 / 0x12 read 3 / 6 flags; the
                                           //       first is cleared for a fog-seen building), +0x13 also the stock
                                           //       of the types 0x1f, 0x2f, 0x30 (the building's +0x36); military:
                                           //       the types of the swordsmen and pikemen
            std::uint8_t bowmen[4];        // +0x18 military: the types of the bowmen
        };
        std::uint8_t cargo[14];  // +0x0e a ship's cell: a ferry's passenger count, then their types; a trade
                                 //       ship: 4 x (good, units) (PrepareDrawData 0x522b23 / 0x522875)
    };
#pragma warning(pop)
    std::uint8_t health_level;    // +0x1c military: hit points * 255 / the full hit points (PrepareDrawData 0x522cbf);
                                  //       the smoke is 255 - this
    std::uint8_t building_flags;  // +0x1d building flags (bit 1 cleared for a fog-seen building; it hides the
                                  //       sprite of type 0x11)
    std::uint16_t settler;        // +0x1e not 0: a settler stands on the cell (CDrawer::QueueSettler)
    // +0x20..+0x2d: that settler's fields (PrepareDrawData 0x522637).
    std::uint32_t settler_animation;  // +0x20 Settler +0x08: 0..5 walking/standing in a direction, else a sequence
                                      //       id; a catapult 0x8000..0x8005: shooting in a direction
    std::uint8_t settler_slot;        // +0x24 Settler +0x15: the carried good; the catapult's stones; the tower
                                      //       place (settler_flags 0x40)
    std::uint8_t settler_frame;       // +0x25 Settler +0x16: walking: the step 1..12 (catapult 1..36), 0 standing
    std::uint16_t settler_counter;    // +0x26 Settler +0x0c: the todo count (the frame of a sequence)
    std::uint8_t settler_step_time;   // +0x28 Settler +0x19: walking: steps of the whole move (divisor)
    std::uint8_t settler_owner;       // +0x29
    std::uint8_t settler_type;        // +0x2a
    std::uint8_t settler_health;      // +0x2b
    std::uint8_t settler_flags;       // +0x2c Settler +0x14: status markers 1, 2, 4, 8, 0x10, 0x80; 0x40 in a tower
    std::uint8_t settler_start_health;  // +0x2d CGameData::SettlerStartHealth 0x510470
    std::uint16_t unk2e;              // +0x2e set to 0 only for cells outside the map
};
static_assert(offsetof(DrawCell, pile_or_building) == 0x0a);
static_assert(offsetof(DrawCell, pile_amounts) == 0x0e);
static_assert(offsetof(DrawCell, cargo) == 0x0e);
static_assert(offsetof(DrawCell, bowmen) == 0x18);
static_assert(offsetof(DrawCell, health_level) == 0x1c);
static_assert(offsetof(DrawCell, settler_animation) == 0x20);
static_assert(offsetof(DrawCell, settler_start_health) == 0x2d);
static_assert(offsetof(DrawCell, settler) == 0x1e);
static_assert(sizeof(DrawCell) == 0x30);

constexpr std::uint32_t kDrawCellRows = 130;

// One row of the side panel's list of players.
struct DrawPlayerRow {
    std::int32_t shown;   // +0x00 0: no row; 1: the name without parentheses
    std::int32_t icon;    // +0x04 the icon's image / 2
    std::int32_t ticked;  // +0x08 1: ticked
};
static_assert(sizeof(DrawPlayerRow) == 12);

// The message texts of the draw data (filled by PrepareDrawData 0x51f110
// from the logic thread; drawn by CDrawer::RenderMessageTexts 0x4d82b0).
struct DrawMessageHeader {
    msvc6::WString text;          // +0x00 the text (16-bit characters)
    std::uint32_t unk10;          // +0x10 set by PrepareDrawData
    std::uint8_t shown;           // +0x14 drawn when set
    std::uint8_t unk15[3];
};
static_assert(sizeof(void*) != 4 || sizeof(DrawMessageHeader) == 0x18);

constexpr std::size_t kDrawMessageLines = 20;

// One extra sprite of the draw data (+0xc690c, drawn by the frame drawer
// 0x4b26c0 after the cells; probably flying objects and effects). The logic
// makes it from a map effect (constructors LogicRecord24 0x5437b0 and
// 0x5437e0, MapEffect::MakeDrawRecord 0x544100).
struct DrawExtraSprite {
    std::int32_t x, y;            // +0x00 map pixel position (minus the view position)
    std::int32_t unk08;
    std::int32_t row;             // +0x0c the draw queue row (minus origin_row, doubled)
    std::uint32_t animation;      // +0x10 animation id (-1: none)
    std::int32_t frame;           // +0x14
    std::uint32_t colour;         // +0x18 0xff: no colour layer; else the palette (+ 0x10000)
    std::int32_t param;           // +0x1c drawn when above 0x48 (the light, as the cells' param)
    std::uint32_t sound;          // +0x20 a sound effect id (-1: none)
};
static_assert(sizeof(DrawExtraSprite) == 0x24);
constexpr std::size_t kDrawExtraSprites = 100;

struct DrawDataView {
    std::uint32_t sound_volume;   // +0x000 the sound volume (the frame drawer calls CSoundData::SetVolume on a change)
    std::int32_t view_x;          // +0x004 the view's position (the landscape renderer 0x54cbd0 redraws what
    std::int32_t view_y;          // +0x008  changed since drawn_view_x/y)
    std::int32_t drawn_view_x;    // +0x00c the position of the last drawn frame (the frame drawer 0x4b26c0
    std::int32_t drawn_view_y;    // +0x010  sets 10,000,000 to have everything drawn)
    std::int32_t grid_x;          // +0x014 pixel offset of the cell grid in the landscape surface
    std::int32_t grid_y;          // +0x018 (rows wrap at the surface height - 40)
    std::int32_t scroll_add_x;    // +0x01c added to grid_x / grid_y for the surface's scroll position
    std::int32_t scroll_add_y;    // +0x020
    std::int32_t origin_column;   // +0x024 map column of cell column 0
    std::int32_t origin_row;      // +0x028 map row of cell row 0
    std::uint32_t map_size;       // +0x02c the map's width in cells (the minimap's view rect is scaled by it)
    std::int32_t visible_columns; // +0x030 the renderer draws 2 * this - 18 triangles per row (- 19 in display mode 2)
    std::int32_t visible_rows;    // +0x034 and this - 10 rows
    std::int32_t world_redraw;    // +0x038 the world's redraw flag (+0x2d264) before PrepareDrawData sets it to 1
    std::int32_t redraw_minimap;  // +0x03c 1: the whole minimap is copied (also the next frame)
    std::int32_t redraw_panel;    // +0x040 1: the side panel is drawn this frame (CDrawer::DrawPanel 0x4b4d00
                                  //        then also draws it in the next frame)
    std::int32_t unk044;          // +0x044 set to 1 with +0x3c/+0x40 on a full redraw
    std::uint32_t clock;          // +0x048 the animation clock (cycling animations are phased by it)
    const std::uint16_t* minimap; // +0x04c the minimap pixels (g_minimapWidth squared)
    const std::int32_t* race_table;  // +0x050 copied to drawer +0x204 (Render::Entry204's table)
    std::int32_t unk054;          // +0x054 CLogicThread +0x68 (PrepareDrawData)
    std::int32_t unk058;          // +0x058 CLogicThread +0x6c
    std::int32_t sound_level;     // +0x05c -1: no settler sounds; else a settler's work sound plays when its
                                  //        high byte is <= this (CDrawer::QueueSettler 0x4c85a0)
    std::int32_t unk060;          // +0x060 a UI mode (1 and 4 draw markers in QueueLandscapeObject); the
                                  //        side panel's menu 1..12 (DrawPanel)
    std::int32_t unk064;          // +0x064 in mode 1: a group 1..4 of the selection sprites (the build
                                  //        menu's page)
    std::int32_t unk068;          // +0x068 in mode 1: an item of that group
    std::int32_t unk06c;          // +0x06c in menu 2: its page 1..4 (DrawPanel)
    std::int32_t unk070;          // +0x070 the world's +0x2d294
    std::uint32_t unk074;         // +0x074 in mode 4: 2..13 draw the marker; in menus 4, 5 and 7 the
                                  //        page (DrawPanel)
    std::int32_t unk078;          // +0x078 in menu 5, page 1: 0 draws the bars (DrawPanel)
    std::int32_t unk07c;          // +0x07c in menu 3: its page 1..4 (DrawPanel)
    std::int32_t unk080;          // +0x080 in menu 2 page 4: the marked slot (DrawPanel)
    std::int32_t unk084;          // +0x084 in menu 4 pages 4/5: the marked slot (DrawPanel)
#pragma warning(push)
#pragma warning(disable : 4201)  // nameless struct in a union
    union {
        // The side panel's values from +0x088 (DrawPanel), indexed by
        // (offset - 0x88) / 4; what each holds depends on the menu.
        std::int32_t panel_values[(0x264 - 0x88) / 4];
        struct {
            std::uint32_t panel_buttons;  // +0x088 bits 0..3: the four buttons below the panel are pressed
            std::uint32_t panel_buttons_drawn;  // +0x08c the buttons as last drawn (DrawPanel sets -1 when
                                                //        it draws the panel, so they are drawn again)
            std::int32_t unk090;          // +0x090 in menu 8: a text id (DrawPanel)
            std::int32_t unk094;          // +0x094 a variant 0..3 of some selection sprites (probably the race)
            std::int32_t local_player;    // +0x098 the player whose settlers get hit areas (CDrawer::QueueSettler)
            std::int32_t local_mission_state;  // +0x09c the local player's mission_state (Player +0x134)
            std::uint32_t logic_start_state;   // +0x0a0 g_logicStartState
            // +0x0a4..: the logic thread's panel values (CLogicThread +0x88, PrepareDrawData 0x5220a6).
            std::int32_t unk0a4;          // +0x0a4 in mode 4: one of 11 values draws the marker
            std::uint8_t unk0a8[0x238 - 0xa8];
            std::uint32_t ui_feedback[10];  // +0x238 the world's ui_feedback (+0x1539484), copied by PrepareDrawData
            std::uint32_t ui_feedback_count;  // +0x260
        };
        struct {
            std::uint8_t unk088_players[0xa4 - 0x88];
            DrawPlayerRow player_rows[20];  // +0x0a4 in the players' menu (DrawPanel)
        };
    };
#pragma warning(pop)
    std::int32_t selected_column; // +0x264 the cell (column, row) the selection sprites are drawn at
    std::int32_t selected_row;    // +0x268
    std::int32_t cursor;          // +0x26c the mouse cursor (CDrawer::SetMouseCursor on a change)
    std::int32_t label_text;      // +0x270 a text id for the label (-1: keep the last one)
    std::int32_t caption_text;    // +0x274 the side panel caption's text id (-1: none)
    std::int32_t label_shown;     // +0x278 the label is drawn
    std::int32_t label_x;         // +0x27c the label's position (screen pixels)
    std::int32_t label_y;         // +0x280
    std::int32_t caption_format;  // +0x284 0: the caption is plain text, else a format with the three values
    std::int32_t caption_args[3]; // +0x288
    std::int32_t player_team[20]; // +0x294 per player: a thief of another team is drawn as a carrier
                                  //        (CDrawer::QueueSettler; indexed by any owner byte)
    std::uint8_t unk2e4[0x2ec - 0x2e4];
    std::uint32_t unk2ec;         // +0x2ec in menu 3 page 4: the chosen good 1..36 (DrawPanel)
    std::uint16_t unk2f0[(0x4f0 - 0x2f0) / 2];  // +0x2f0 in menu 3 page 4: the history of the chosen good (DrawPanel)
    std::uint32_t unk4f0;         // +0x4f0 in menu 3 page 4: the history's scale (DrawPanel)
    std::uint16_t unk4f4;         // +0x4f4
    std::uint16_t unk4f6[4];      // +0x4f6 in menu 3 page 4: four marks of the history's scale (DrawPanel)
    std::uint8_t unk4fe;          // +0x4fe
    std::uint8_t unk4ff;          // +0x4ff in menu 11: a flag (DrawPanel)
    DrawCell cells[kDrawCellRows][kDrawCellRows];  // +0x500 [column][row]
    msvc6::String panel_captions[8][2];   // +0xc65c0 in menu 7 page 2: eight pairs of lines (DrawPanel)
    DrawMessageHeader message_header;     // +0xc66c0 the line above the messages
    MessageLine messages[kDrawMessageLines];  // +0xc66d8 (CDrawer::RenderMessageTexts 0x4d82b0)
    std::uint8_t unkc6908[0xc690c - 0xc6908];
    DrawExtraSprite extras[kDrawExtraSprites];    // +0xc690c
    std::uint32_t extra_count;                    // +0xc771c
};
static_assert(offsetof(DrawDataView, view_x) == 0x04);
static_assert(offsetof(DrawDataView, scroll_add_y) == 0x20);
static_assert(offsetof(DrawDataView, origin_column) == 0x24);
static_assert(offsetof(DrawDataView, visible_columns) == 0x30);
static_assert(offsetof(DrawDataView, visible_rows) == 0x34);
static_assert(offsetof(DrawDataView, clock) == 0x48);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, sound_level) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk060) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, local_player) == 0x98);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, player_team) == 0x294);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk074) == 0x74);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk094) == 0x94);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk0a4) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, player_rows) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, selected_column) == 0x264);
static_assert(offsetof(DrawDataView, redraw_panel) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk06c) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk084) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, panel_values) == 0x88);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, panel_buttons_drawn) == 0x8c);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk2ec) == 0x2ec);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk4f0) == 0x4f0);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk4f6) == 0x4f6);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk4ff) == 0x4ff);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, cells) == 0x500);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, panel_captions) == 0xc65c0);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, message_header) == 0xc66c0);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, messages) == 0xc66d8);
static_assert(offsetof(DrawDataView, map_size) == 0x2c);
static_assert(offsetof(DrawDataView, redraw_minimap) == 0x3c);
static_assert(offsetof(DrawDataView, minimap) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, cursor) == 0x26c);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, caption_args) == 0x288);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, player_team) == 0x294);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, extras) == 0xc690c);
static_assert(offsetof(DrawDataView, world_redraw) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk058) == 0x58);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, unk070) == 0x70);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, logic_start_state) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, ui_feedback) == 0x238);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, ui_feedback_count) == 0x260);
static_assert(sizeof(void*) != 4 || offsetof(DrawDataView, extra_count) == 0xc771c);
static_assert(sizeof(void*) != 4 || sizeof(DrawDataView) == 0xc7720);

#pragma pack(pop)

}  // namespace s3re::game
