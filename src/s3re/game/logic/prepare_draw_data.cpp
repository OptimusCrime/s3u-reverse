// CLogicThread::PrepareDrawData (0x0051f110; Volker\LogicDraw.cpp): (bool
//   force) thiscall, ret 4. Fills the logic thread's draw-data buffer
//   (+0x3d0, DrawData, 0xc7720 bytes; graphics/draw_data_layout.h) from the
//   world and hands it to the draw thread (PublishDrawData 0x51f0e0, whose
//   EAX it returns). CLogicThread::Step calls it between the update phases
//   while g_stepCountdown is 0. Without `force` (only its low byte counts) it
//   works only when TakeDrawRequest 0x51f0b0 finds the draw thread's request
//   (else EAX = TakeDrawRequest's 0). In order:
//
//    1. (0x51f12e) GameConfig dword +0x74 through its getter 0x412300 (the
//       getter shared with GameSettings::StartGoods): used as a bit mask by
//       the light of the cells (5.) and, a quirk, as the position of the
//       area search in menu 4 page 18 when the first map offset is farther
//       than 5 (the compiler gave those two uninitialized locals its stack
//       slot).
//    2. (0x51f159) First use: new DrawData (null: Win32::ThrowOutOfMemory
//       "lpCurrentDrawData", LogicDraw.cpp line 127).
//    3. (0x51f1b4) In the save menu (selection mode 7, menu 2) the 16
//       caption strings of the save slots (+0x250) are copied to the draw
//       data (+0xc65c0) with std::string::assign(x, 0, npos). The original
//       inlines that member; ours calls the out-of-line one (0x401d60),
//       which makes the same heap calls (re/logic_thread.md). Its
//       self-assignment branch can't run (different objects).
//    4. (0x51f4e1) The scalar fields: the camera (the world's drawn camera
//       becomes the current one), the redraw flags (taken from the world and
//       cleared), the UI state of the world (+0x2d284..+0x2d2a8), the
//       notification blink bits (recomputed every 32 command attempts), the
//       caption and the label of the thread (caption text and tooltip are
//       then -1), the chat line and the 20 message lines (their redraw flags
//       cleared), the map effects in view (MapEffects::CollectVisible
//       0x544390, at most 100), the view geometry, the players' teams.
//    5. (0x51fb30..0x521fe1) The side panel's values for the menu shown
//       (draw +0x60) into CLogicThread +0x88 (panel_values, count +0x218):
//       menu 7 objectives on/off, 6 the players and their chat state,
//       5 the selected settler group, 1 the build menu's building counts,
//       4 the selected building, 2 and 3 the area in view (goods, settings,
//       settlers, soldiers), 11 the new game objectives; the menus with
//       numbers 2, 3, 4, 5, 11 (and 1 while the build costs are shown) are
//       redrawn whenever the tick passes a multiple of 32.
//    6. (0x521fe3) The statistics chart (CGameData::BuildStatisticsChart
//       0x4ff550) while it is requested (draw +0x44 or the last time's).
//    7. (0x5220a6) The panel values are copied to the draw data (+0xa4; the
//       last time's count when none were computed), then the world's UI
//       feedback list (+0x1539484, its count cleared).
//    8. (0x522151) The cells: (visible rows + 1) x (visible columns + 1),
//       every second row shifted by one column. A cell outside the map gets
//       fixed values; inside, the tile's bytes, the building-site marker of
//       selection mode 1 (CGameData::CheckBuildingSite 0x4d99e0 on one tile
//       in eight per call, +16 where no neighbour within 90 offsets has a
//       better mark), the selected tile, the light (the fog of war fading
//       over 56 steps), the settler standing there (a ferry's passengers, a
//       trade ship's cargo) and the building (piles, garrison, progress)
//       or pile there. A garrison of more than 6 + 4 soldiers is logged
//       ("Wunsch, bestellt %u..." with the building's wanted bytes) and its
//       types overflow into the next cells' bytes, as in the original.
//    9. (0x52306f) The minimap and race-table pointers, world +0x2d301 + 1,
//       the ticks since the last fill (+0x5c, -1 when none), g_lastDrawnTick.
//
// The panel values per menu and page are listed at the helpers below.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall GoodAllowedForRace(std::uint32_t race, std::uint32_t good);  // world/player_queries.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

using PrepareDrawDataFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::uint32_t force);

namespace prepare_draw_data {

using layout::Building;
using layout::Player;
using layout::Settler;
using layout::Tile;
using B = BuildingType;
using S = SettlerType;

// Callees (all verified replacements; called through their S3.EXE
// addresses).
S3RE_CODE_CONSTANT std::uintptr_t kConfigDword74 = S3RE_CODE(0x00412300, GameSettings_StartGoods);        // GameConfig getter of +0x74 (thiscall)
S3RE_CODE_CONSTANT std::uintptr_t kTakeDrawRequest = S3RE_CODE(0x0051f0b0, CLogicThread_TakeDrawRequest);      // CLogicThread, () -> non-zero: requested
S3RE_CODE_CONSTANT std::uintptr_t kDrawDataConstruct = S3RE_CODE(0x00523480, DrawData_Construct);    // DrawData::DrawData, () -> this
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (fastcall what, file; line)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);   // std::string::assign(x, pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kWStringAssignCopy = S3RE_CODE(0x00523a40, WString_AssignCopy);    // std::wstring::assign_copy(x)
S3RE_CODE_CONSTANT std::uintptr_t kMessageLineAssign = S3RE_CODE(0x00523330, MessageLine_Assign);    // MessageLine::Assign(x)
S3RE_CODE_CONSTANT std::uintptr_t kCollectVisible = S3RE_CODE(0x00544390, MapEffects_CollectVisible);       // MapEffects::CollectVisible (8 arguments)
constexpr std::uintptr_t kTypeAllowedForRace = 0x004ffd60;   // GoodAllowedForRace(race, good), stdcall -> AL
S3RE_CODE_CONSTANT std::uintptr_t kCountClass0 = S3RE_CODE(0x0050e750, CGameData_CountAreaSettlersOfClass0);          // CGameData::CountAreaSettlersOfClass0(area)
S3RE_CODE_CONSTANT std::uintptr_t kCountOfType = S3RE_CODE(0x0050e820, CGameData_CountAreaSettlersOfType);          // CGameData::CountAreaSettlersOfType(area, type)
S3RE_CODE_CONSTANT std::uintptr_t kCountListNear = S3RE_CODE(0x0050e8f0, CGameData_CountListSettlersNear);        // CGameData::CountListSettlersNear(first, distance, x, y, region)
S3RE_CODE_CONSTANT std::uintptr_t kBuildStatisticsChart = S3RE_CODE(0x004ff550, CGameData_BuildStatisticsChart); // CGameData::BuildStatisticsChart(player, good)
S3RE_CODE_CONSTANT std::uintptr_t kCheckBuildingSite = S3RE_CODE(0x004d99e0, CGameData_CheckBuildingSite);    // CGameData::CheckBuildingSite(x, y, mode, player, 0) -> AL
S3RE_CODE_CONSTANT std::uintptr_t kSettlerStartHealth = S3RE_CODE(0x00510470, CGameData_SettlerStartHealth);   // CGameData::SettlerStartHealth(settler) -> AL
S3RE_CODE_CONSTANT std::uintptr_t kPublishDrawData = S3RE_CODE(0x0051f0e0, CLogicThread_PublishDrawData);      // CLogicThread::PublishDrawData()

constexpr std::uint32_t kDrawDataBytes = sizeof(DrawDataView);  // 0xc7720
constexpr std::uint32_t kDrawDataCheckLine = 127;    // ThrowOutOfMemory's line (0x51f1a3 push 7Fh)
constexpr std::uint32_t kEffectsInView = 100;        // CollectVisible's limit
constexpr std::uint32_t kPanelGoods = 36;            // entries of g_panelGoods the menus use
constexpr std::uint32_t kMapOffsetsNearSite = 90;    // offsets 1..90 checked around a site marker
constexpr std::uint32_t kSiteGrid = 31;              // the site cache's 31 x 31 heights around a site
constexpr std::int32_t kSiteGridHalf = 15;
constexpr std::uint16_t kAreaWater = 0x8000;         // tile areas from 0x8000 are water bodies
constexpr std::uint8_t kNoPlayer = 0xff;
constexpr std::uint32_t kSelectionBuildSite = 1;     // world ui_selection_mode 1: a building is being placed

// The side panel's menus (draw +0x60 = world ui_selection_mode).
constexpr std::int32_t kMenuBuild = 1;
constexpr std::int32_t kMenuGoods = 2;
constexpr std::int32_t kMenuSettlers = 3;
constexpr std::int32_t kMenuBuilding = 4;
constexpr std::int32_t kMenuGroup = 5;
constexpr std::int32_t kMenuPlayers = 6;
constexpr std::int32_t kMenuOptions = 7;
constexpr std::int32_t kMenuObjectives = 11;
constexpr std::int32_t kSaveMenuPage = 2;            // menu 7, special 2: the save slots

constexpr std::uint32_t kHalfRedrawTicks = 0x1f;     // the panel is redrawn when the tick passes a multiple of 32
constexpr std::uint32_t kLightSteps = 56;            // the fog-of-war fade cycles over 56 steps (world fog_cycle)
constexpr std::uint8_t kCellRedraw = 0x80;           // DrawCell::direction bit 7 (and Tile::draw_flags bit 7)

// Cells outside the map (0x522f60).
constexpr std::uint8_t kOutsideTerrain = 7;
constexpr std::uint8_t kOutsideShading = 31;

#pragma pack(push, 1)
// The draw data's 20 message lines are the logic thread's MessageLine layout.
static_assert(sizeof(DrawMessageLine) == sizeof(MessageLine));
#pragma pack(pop)

// ---------------------------------------------------------------- helpers

template <S3RE_CODE_PARAM Address, typename... Args>
std::uint32_t CallOn(const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(Address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename T>
std::uint32_t U(const T* pointer) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

// 32-bit wrapping arithmetic on signed values (the original's adds).
inline std::int32_t Add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
inline std::int32_t Sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}
inline std::int32_t Mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

// The tile at (x, y) as the original addresses it (TileOffset arithmetic;
// x and y need not be on the map).
inline Tile& TileAt(CGameData* world, std::int32_t x, std::int32_t y) {
    return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)));
}

inline Player& LocalPlayer(CGameData* world) {
    return world->players[world->local_player];
}

inline std::uint8_t PileAmount(CGameData* world, std::uint16_t pile) {
    return world->piles[pile].amount;
}

// g_panelGoods[i] as the original reads it (a signed byte).
inline std::int32_t PanelGood(std::int32_t i) {
    return g_panelGoods[i];
}

// GoodAllowedForRace for the local player's race (its low byte) and
// panel good i: 1 or 0 (`neg al; sbb; neg`).
inline std::int32_t AllowedForLocalRace(CGameData* world, std::int32_t i) {
    const std::int32_t good = PanelGood(i);
    const std::uint8_t race = static_cast<std::uint8_t>(LocalPlayer(world).race);
    const std::uint32_t allowed = S3RE_CALL(kTypeAllowedForRace, GoodAllowedForRace)(race, good);
    return (allowed & 0xff) != 0 ? 1 : 0;
}

inline bool IsSwordsman(S type) {
    return type == S::Swordsman1 || type == S::Swordsman2 || type == S::Swordsman3;
}
inline bool IsBowman(S type) {
    return type == S::Bowman1 || type == S::Bowman2 || type == S::Bowman3;
}
inline bool IsPikeman(S type) {
    return type == S::Pikeman1 || type == S::Pikeman2 || type == S::Pikeman3;
}

// What one call works with: the objects, GameConfig +0x74 and the view.
struct Frame {
    CLogicThread* thread;
    CGameData* world;
    DrawDataView* draw;
    std::uint32_t config74;
    std::int32_t view_x;          // the world's camera (read at 0x51f1c0)
    std::int32_t view_y;
    std::int32_t visible_columns;
    std::int32_t visible_rows;
    std::int32_t origin_column;
    std::int32_t origin_row;
    std::int32_t* values() const { return thread->panel_values; }
};

// ---------------------------------------------------------------- 2./3.

// 0x51f159..0x51f1af: the buffer, allocated on first use.
DrawDataView* DrawBuffer(CLogicThread* self) {
    if (self->draw_data == nullptr) {
        void* block = msvc6::GameOperatorNew(kDrawDataBytes);
        void* data = nullptr;
        if (block != nullptr) {
            data = reinterpret_cast<void*>(static_cast<std::uintptr_t>(CallOn<kDrawDataConstruct>(block)));
        }
        self->draw_data = data;
        if (data == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpCurrentDrawData.c_str(), texts::kLogicDrawFile.c_str(),
                                                    kDrawDataCheckLine);
        }
    }
    return static_cast<DrawDataView*>(self->draw_data);
}

// 0x51f1ea..0x51f4cf: the save slots' caption lines (two per slot).
void CopySaveSlotCaptions(CLogicThread* self, DrawDataView* draw) {
    for (std::uint32_t slot = 0; slot < 8; ++slot) {
        for (std::uint32_t line = 0; line < 2; ++line) {
            const auto* caption = reinterpret_cast<const msvc6::String*>(self->save_slot_captions[slot][line]);
            CallOn<kStringAssignSubstr>(&draw->panel_captions[slot][line], U(caption), 0, g_stringNpos.get());
        }
    }
}

// ---------------------------------------------------------------- 4.

// 0x51f4e1..0x51f8bc: the camera, the redraw flags, the world's UI state,
// the blinking notification buttons, the caption and the label.
void CopyScalars(const Frame& f) {
    CLogicThread* self = f.thread;
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    draw->sound_volume = static_cast<std::uint32_t>(self->volume);
    draw->logic_start_state = g_logicStartState;
    draw->drawn_view_x = world->camera_drawn_x;
    draw->drawn_view_y = world->camera_drawn_y;
    world->camera_drawn_x = f.view_x;
    world->camera_drawn_y = f.view_y;
    draw->view_x = f.view_x;
    draw->view_y = f.view_y;
    draw->world_redraw = world->redraw;
    draw->redraw_minimap = world->minimap_ready;
    world->minimap_ready = 0;
    draw->redraw_panel = world->refresh_ui;
    world->refresh_ui = 0;
    draw->unk044 = world->draw_flag_2d280;
    world->draw_flag_2d280 = 0;
    world->redraw = 1;
    draw->clock = static_cast<std::uint32_t>(world->command_attempts);
    draw->unk060 = world->ui_selection_mode;
    draw->unk064 = world->ui_selection_param1;
    draw->unk068 = world->ui_selection_param2;
    draw->unk06c = world->ui_2d290[0];
    draw->unk070 = world->ui_2d290[1];
    draw->unk074 = static_cast<std::uint32_t>(world->ui_special_menu);
    draw->unk078 = world->ui_2d29c;
    draw->unk07c = world->ui_2d2a0;
    draw->unk080 = world->ui_2d2a4[0];
    draw->unk084 = world->ui_2d2a4[1];
    draw->unk094 = LocalPlayer(world).race;
    draw->local_mission_state = LocalPlayer(world).mission_state;
    draw->local_player = world->local_player;
    draw->cursor = static_cast<std::int32_t>(self->group_selection_changed);
    draw->panel_buttons_drawn = static_cast<std::uint32_t>(world->notification_blink);
    draw->unk090 = world->notification_icon;
    // 0x51f772: one bit per notification list with an entry, while bit 5 of
    // the command attempts is set (blinking).
    world->notification_blink = 0;
    if ((world->command_attempts & 0x20) != 0) {
        for (std::int32_t list = 0; list < 4; ++list) {
            if (world->notifications[list][0].type != 0) {
                world->notification_blink += 1 << list;
            }
        }
    }
    draw->panel_buttons = static_cast<std::uint32_t>(world->notification_blink);
    draw->caption_text = self->caption_text;
    self->caption_text = -1;
    draw->label_shown = static_cast<std::int32_t>(self->pending_ui_refresh);
    draw->label_text = static_cast<std::int32_t>(self->tooltip);
    draw->label_x = self->hover_x;
    draw->label_y = self->hover_y;
    self->tooltip = 0xffffffffu;
    draw->caption_format = self->caption_format;
    for (std::int32_t i = 0; i < 3; ++i) {
        draw->caption_args[i] = self->caption_args[i];
    }
}

// 0x51f879..0x51f93e: the chat line (with the "chat goes to another team"
// mark) and the message lines.
void CopyTexts(const Frame& f) {
    CLogicThread* self = f.thread;
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    CallOn<kWStringAssignCopy>(&draw->message_header.text, U(self->chat_text));
    draw->message_header.shown = self->chat_dirty;
    self->chat_dirty = 0;
    draw->message_header.unk10 = 0;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        const Player& player = world->players[p];
        if (player.chat_recipient != 0 && player.active != 0 && player.team != LocalPlayer(world).team) {
            draw->message_header.unk10 = 1;
        }
    }
    for (std::uint32_t line = 0; line < kDrawMessageLines; ++line) {
        CallOn<kMessageLineAssign>(&draw->messages[line], U(&self->messages[line]));
        self->messages[line].dirty = 0;
    }
}

// 0x51f940..0x51f98a: the map effects in view.
void CollectEffects(const Frame& f) {
    CGameData* world = f.world;
    const std::int32_t bottom = Add(f.view_y, static_cast<std::int32_t>(g_screenHeight.get()));
    const std::int32_t right = Add(f.view_x, static_cast<std::int32_t>(g_screenWidth.get()));
    f.draw->extra_count = CallOn<kCollectVisible>(&world->map_effects, U(world), g_gameTick.get(), f.view_x, f.view_y,
                                                  right, bottom, U(f.draw->extras), kEffectsInView);
}

// 0x51f990..0x51fad2: the part of the map in view. Rows are 9 pixels
// apart (two per 18), columns 16; every second row is shifted by half a
// column. All divisions truncate toward zero (signed).
void ComputeView(Frame& f) {
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    const std::int32_t rows = Add(Add(static_cast<std::int32_t>(g_screenHeight.get()), 255) / 9, 11);
    const std::int32_t columns = Add(Add(static_cast<std::int32_t>(g_screenWidth.get()), 23) / 16, 10);
    const std::int32_t originRow = Sub(Mul(Add(f.view_y, 1600) / 18, 2), 200);
    const std::int32_t mapSize = static_cast<std::int32_t>(world->map_size);
    const std::int32_t half = Sub(mapSize, originRow) / 2;
    const std::int32_t originColumn = Sub(Sub(f.view_x, 208) / 16, half);
    draw->grid_x = Mul(Add(Sub(Add(Mul(originColumn, 2), 26), originRow), mapSize), 8);
    draw->grid_y = Add(Mul(originRow, 9), 200);
    draw->scroll_add_x = f.view_x & 15;
    draw->scroll_add_y = Sub(Sub(f.view_y, Mul(originRow, 9)), 200);
    draw->unk054 = f.thread->unk068;
    draw->unk058 = f.thread->unk06c;
    draw->map_size = world->map_size;
    draw->visible_columns = columns;
    draw->visible_rows = rows;
    draw->origin_column = originColumn;
    draw->origin_row = originRow;
    f.visible_columns = columns;
    f.visible_rows = rows;
    f.origin_column = originColumn;
    f.origin_row = originRow;
}

// 0x51fad2..0x51fb85: the teams, two world bytes, and the panel's redraw
// when the tick passed a multiple of 32.
void CopyTeamsAndPanelRedraw(const Frame& f) {
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        draw->player_team[p] = world->players[p].team;
    }
    draw->unk4fe = world->objectives_enabled;
    draw->unk4ff = world->counters_disabled;
    const std::uint32_t last = g_lastDrawnTick;
    if (((last ^ g_gameTick.get()) & ~kHalfRedrawTicks) != 0) {
        const std::int32_t menu = draw->unk060;
        if (menu == kMenuGoods || menu == kMenuSettlers || menu == kMenuBuilding || menu == kMenuGroup ||
            menu == kMenuObjectives) {
            draw->redraw_panel = 1;
        } else if (menu == kMenuBuild && g_showBuildCosts != 0) {
            draw->redraw_panel = 1;
        }
    }
}

// ---------------------------------------------------------------- 5. the panel values

// Menu 7, page 0 (0x51fb98): v[0] = new game objectives on.
void OptionsMenuValues(const Frame& f) {
    f.thread->panel_value_count = 1;
    f.values()[0] = f.world->objectives_enabled != 0 ? 1 : 0;
}

// Menu 6 (0x51fbcf..0x51fcf1): per player p v[3p..3p+2] = active, team,
// chat recipient; v[60] = 0 when the chat goes to every player, 1 to the
// own team only, 2 otherwise.
void PlayersMenuValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    bool everybody = true;
    bool otherTeam = false;
    bool wholeTeam = true;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        const Player& player = world->players[p];
        v[3 * p] = player.active;
        v[3 * p + 1] = player.team;
        v[3 * p + 2] = player.chat_recipient;
        if (player.active == 0) {
            continue;
        }
        if (player.chat_recipient == 0) {
            everybody = false;
        }
        if (player.chat_recipient == 1 && player.team != LocalPlayer(world).team) {
            otherTeam = true;
        }
        if (player.chat_recipient == 0 && player.team == LocalPlayer(world).team) {
            wholeTeam = false;
        }
    }
    v[60] = everybody ? 0 : (!otherTeam && wholeTeam) ? 1 : 2;
    f.thread->panel_value_count = 61;
}

// Menu 5 (the settler group, 0x51fd06..0x52005b), by the world's special
// menu: 1 (the mage's spells): v[0] = mana, v[1..8] the spells' mana, v[9]
// = the group is one mage of the local player; 0, 2..7: the group's
// settlers per type (swordsmen 1..3, bowmen 1..3, pikemen 1..3 in v[0..8]
// level by level: 5, 32, 35, 8, 30, 33, 15, 31, 34), v[9] geologists,
// v[10] pioneers, v[11] thieves, v[12] mages, v[13] catapults, v[14..19]
// the first six catapults' slot byte, v[20] the soldiers' strength in
// percent.
void GroupMenuValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    const std::int32_t special = world->ui_special_menu;
    const SettlerGroups& groups = g_settlerGroups;
    if (special == 1) {
        v[0] = LocalPlayer(world).mana;
        for (std::int32_t i = 0; i < 8; ++i) {
            v[1 + i] = LocalPlayer(world).spell_mana[i];
        }
        bool oneMage = false;
        const std::int32_t group = g_currentSettlerGroup;
        if (groups.counts[group] == 1) {
            const Settler& settler = world->settlers[groups.lists[group][0]];
            if (settler.owner == static_cast<std::uint32_t>(world->local_player) && TypeOf(settler) == S::Mage) {
                oneMage = true;
            }
        }
        f.thread->panel_value_count = 10;
        v[9] = oneMage ? 1 : 0;
        return;
    }
    if (special != 0 && (special < 2 || special > 7)) {
        return;
    }
    // Swordsmen, bowmen and pikemen per level, then the others.
    std::int32_t counts[14] = {};
    std::int32_t catapultSlots[6] = {};
    std::uint32_t catapults = 0;
    const std::int32_t group = g_currentSettlerGroup;
    const std::uint32_t members = groups.counts[group];
    for (std::uint32_t k = 0; k < members; ++k) {
        const Settler& settler = world->settlers[groups.lists[group][k]];
        switch (TypeOf(settler)) {
        case S::Swordsman1: ++counts[0]; break;
        case S::Swordsman2: ++counts[1]; break;
        case S::Swordsman3: ++counts[2]; break;
        case S::Bowman1: ++counts[3]; break;
        case S::Bowman2: ++counts[4]; break;
        case S::Bowman3: ++counts[5]; break;
        case S::Pikeman1: ++counts[6]; break;
        case S::Pikeman2: ++counts[7]; break;
        case S::Pikeman3: ++counts[8]; break;
        case S::Geologist: ++counts[9]; break;
        case S::Pioneer: ++counts[10]; break;
        case S::Thief: ++counts[11]; break;
        case S::Mage: ++counts[12]; break;
        case S::Catapult:
            if (catapults < 6) {
                catapultSlots[catapults] = settler.slot;
            }
            ++catapults;
            break;
        default: break;
        }
    }
    for (std::int32_t i = 0; i < 13; ++i) {
        v[i] = counts[i];
    }
    v[13] = static_cast<std::int32_t>(catapults);
    for (std::int32_t i = 0; i < 6; ++i) {
        v[14 + i] = catapultSlots[i];
    }
    f.thread->panel_value_count = 21;
    v[20] = static_cast<std::int32_t>(LocalPlayer(world).soldier_strength * 100 >> 8);
}

// Menu 1 (the build menu while its costs are shown and it is redrawn,
// 0x52008e..0x5203db): the building types of the page (12 slots, by page
// draw +0x64 and race draw +0x94; 0 = none); v[j] = the local player's
// finished buildings of slot j's type, v[12 + j] its sites.
void BuildMenuValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    f.thread->panel_value_count = 24;
    for (std::uint32_t i = 0; i < f.thread->panel_value_count; ++i) {
        v[i] = 0;
    }
    std::int32_t types[12] = {};
    const std::int32_t page = f.draw->unk064;
    const std::int32_t race = f.draw->unk094;
    auto set = [&types](std::initializer_list<B> list) {
        std::int32_t j = 0;
        for (B type : list) {
            types[j++] = Value(type);
        }
    };
    switch (page) {
    case 1:
        set({B::Woodcutter, B::Sawmill, B::Stonecutter, B::Forester, B::IronMine, B::IronSmelter, B::GoldMine,
             B::GoldSmelter, B::CoalMine, B::Toolsmith});
        if (race == 0) {
            types[10] = Value(B::CharcoalBurner);
        } else if (race == 1) {
            types[10] = Value(B::GemMine);
        } else if (race == 2) {
            types[10] = Value(B::SulfurMine);
            types[11] = Value(B::PowderMaker);
        } else if (race == 3) {
            types[10] = Value(B::AmazonSulfurMine);
            types[11] = Value(B::GemMine);
        }
        break;
    case 2:
        set({B::Fishery, B::Farm, B::PigFarm, B::Mill, B::Slaughterhouse, B::Bakery, B::Waterworks,
             B::DonkeyFarm});
        if (race == 0) {
            types[8] = Value(B::Vineyard);
        } else if (race == 1) {
            types[8] = Value(B::Brewery);
        } else if (race == 2) {
            types[8] = Value(B::Distillery);
            types[9] = Value(B::RiceFarm);
        } else if (race == 3) {
            types[8] = Value(B::Apiary);
            types[9] = Value(B::Meadery);
        }
        break;
    case 3:
        set({B::SmallTower, B::LargeTower, B::Castle, B::LookoutTower, B::Weaponsmith});
        types[6] = Value(B::Barracks);
        types[7] = Value(B::Shipyard);
        types[8] = Value(B::Hospital);
        if (race == 0) {
            types[5] = Value(B::CatapultWorkshop);
        } else if (race == 1) {
            types[5] = Value(B::BallistaWorkshop);
        } else if (race == 2) {
            types[5] = Value(B::CannonWorkshop);
        } else if (race == 3) {
            types[5] = Value(B::LargeGong);
        }
        break;
    case 4:
        set({B::SmallResidence, B::MediumResidence, B::LargeResidence, B::Storehouse, B::Marketplace,
             B::Harbour});
        if (race == 0) {
            types[6] = Value(B::SmallTemple);
            types[7] = Value(B::LargeTemple);
        } else if (race == 1) {
            types[6] = Value(B::Sphinx);
            types[7] = Value(B::Pyramid);
        } else if (race == 2) {
            types[6] = Value(B::SmallPagoda);
            types[7] = Value(B::LargePagoda);
        } else if (race == 3) {
            types[6] = Value(B::AmazonSmallTemple);
            types[7] = Value(B::AmazonLargeTemple);
            types[8] = Value(B::Laboratory);
        }
        break;
    default: break;
    }
    // 0x520369: every building record 0..3999.
    for (const Building& building : world->buildings) {
        if (building.owner != static_cast<std::uint32_t>(world->local_player)) {
            continue;
        }
        for (std::int32_t j = 0; j < 12; ++j) {
            if (types[j] != 0 && building.art == static_cast<std::uint32_t>(types[j])) {
                if (building.buildup != 0) {
                    ++v[12 + j];
                } else {
                    ++v[j];
                }
            }
        }
    }
}

// Goods still wanted: `wanted` minus the pile's amount, 0 when it has them.
std::int32_t Missing(CGameData* world, std::uint16_t pile, std::uint8_t wanted) {
    const std::uint8_t amount = PileAmount(world, pile);
    return amount >= wanted ? 0 : wanted - amount;
}

// Menu 4, special 14..16 (0x52040b): v[0..3] type, owner, race, buildup;
// v[4..6] the goods still wanted for the workshop's three inputs; v[7] its
// state byte (+0x1f).
void WorkshopValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    f.thread->panel_value_count = 8;
    const Building& b = world->buildings[g_selectedBuilding];
    v[0] = b.art;
    v[1] = b.owner;
    v[2] = b.race;
    v[3] = b.buildup;
    for (std::int32_t i = 0; i < 3; ++i) {
        v[4 + i] = Missing(world, b.piles[i], b.workshop.wanted[i]);
    }
    v[7] = b.workshop.state;
}

// Menu 4, special 4..13 (0x5205be): v[0] type, v[2] the trade's mode,
// v[3..38] the goods ordered.
void TradeValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    const Building& b = world->buildings[g_selectedBuilding];
    v[0] = b.art;
    const layout::Trade& trade = world->trades[b.trade];
    v[2] = trade.mode;
    for (std::uint32_t i = 0; i < layout::kGoodsTypes; ++i) {
        v[3 + i] = trade.ordered[i];
    }
    f.thread->panel_value_count = 39;
}

// Menu 4, special 18 (the storehouse's goods choice, 0x52063e; only while
// redrawn): v[0] = 1, v[1] race, v[2] the chosen good's panel position
// (pile ring word; 0xff: none), v[3..38] the panel goods allowed for the
// race; with no choice also v[39..74] the area's settings5 per panel good.
void StorehouseValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    if (f.draw->redraw_panel == 0) {
        return;
    }
    v[0] = 1;
    const Building& b = world->buildings[g_selectedBuilding];
    v[1] = b.race;
    const std::uint32_t chosen = b.pile_ring;
    v[2] = static_cast<std::int32_t>(chosen);
    if (chosen != 0xff) {
        v[2] = g_panelGoodsPosition[chosen];
    }
    // 0x5206a8: the nearest tile with an area (offsets up to distance 5).
    std::int32_t x;
    std::int32_t y;
    if (world->offsets[0].distance > 5) {
        // Quirk: x and y are uninitialized locals sharing the stack slot of
        // GameConfig +0x74.
        x = static_cast<std::int32_t>(f.config74);
        y = static_cast<std::int32_t>(f.config74);
    } else {
        for (std::uint32_t k = 0;; ++k) {
            y = Add(world->offsets[k].dy, b.y);
            x = Add(world->offsets[k].dx, b.x);
            const std::uint32_t mapSize = world->map_size;
            if (static_cast<std::uint32_t>(x) < mapSize && static_cast<std::uint32_t>(y) < mapSize &&
                TileAt(world, x, y).area != 0) {
                break;
            }
            if (world->offsets[k + 1].distance > 5) {
                break;
            }
        }
    }
    const std::uint32_t area = TileAt(world, x, y).area;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(kPanelGoods); ++i) {
        v[3 + i] = AllowedForLocalRace(world, i);
    }
    f.thread->panel_value_count = 39;
    if (v[2] == 0xff) {
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(kPanelGoods); ++i) {
            v[39 + i] = world->areas[area].settings5[PanelGood(i)];
        }
        f.thread->panel_value_count += 36;
    }
}

// Menu 4, a construction site of the local player (0x5208da): v[4], v[5]
// boards and stones still missing (wanted minus delivered, signed), v[6],
// v[7] -1; while redrawn v[9] = the levelling done in percent: 100 minus
// the height differences left between the site cache's 31 x 31 target
// heights and the tiles (only their low 16 bits count) per earth unit
// (input_amount[2]; 0 without).
void SiteValues(const Frame& f, std::int32_t selected) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    const Building& b = world->buildings[selected];
    if (b.owner != static_cast<std::uint32_t>(world->local_player)) {
        return;
    }
    v[4] = b.site.boards_missing - PileAmount(world, b.piles[0]);
    v[5] = b.site.stones_missing - PileAmount(world, b.piles[1]);
    v[6] = -1;
    v[7] = -1;
    if (f.draw->redraw_panel == 0) {
        return;
    }
    const layout::PlayerSiteCache* cache =
        &world->site_cache[0][0] + (b.levelling_slot + Mul(world->local_player, 30));
    const bool valid = cache->valid != 0;
    std::uint16_t difference = 0;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(kSiteGrid); ++i) {
        for (std::int32_t j = 0; j < static_cast<std::int32_t>(kSiteGrid); ++j) {
            if (!valid) {
                continue;
            }
            const std::uint16_t target = cache->grid[i * kSiteGrid + j];
            const std::uint16_t height =
                TileAt(world, b.x + i - kSiteGridHalf, b.y + j - kSiteGridHalf).height;
            if (target == 0) {
                continue;
            }
            difference = static_cast<std::uint16_t>(height > target ? difference + (height - target)
                                                                    : difference + (target - height));
        }
    }
    const std::uint16_t earth = b.input_amount[2];
    v[9] = earth != 0 ? 100 - static_cast<std::int32_t>(difference) * 100 / static_cast<std::int32_t>(earth) : 0;
}

// Menu 4, a mine (0x520c03): v[10] = the share of the last 32 digs that
// found something (bits of work_x / work_y) in percent of the digs.
void MineValues(const Frame& f, const Building& b) {
    std::int32_t* v = f.values();
    std::uint32_t found = 0;
    const std::uint8_t digs = b.production.digs;
    if (b.worker != 0 && digs != 0) {
        for (std::uint32_t bit = 0; bit < 16; ++bit) {
            if ((b.work_x & (1u << bit)) != 0) {
                ++found;
            }
            if ((b.work_y & (1u << bit)) != 0) {
                ++found;
            }
        }
        v[10] = static_cast<std::int32_t>(found * 100 / digs);
    } else {
        v[10] = 0;
    }
    f.thread->panel_value_count = 11;
}

// Menu 4, a military building (0x520c88): v[10..12] the local soldiers
// near it per kind (CountListSettlersNear on the owner's idle lists of the
// three levels, within 80 tiles, in the region of its door), v[13..18] the
// garrison's swordsmen and pikemen and v[19..22] its bowmen (types), the
// free places 0xff while soldiers are coming, 0xfe while wanted, else 0.
void MilitaryValues(const Frame& f, std::int32_t selected) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    const Building& b = world->buildings[selected];
    const std::uint8_t region = TileAt(world, b.door_x, b.door_y).walk_region;
    auto near = [&](S type) {
        const std::uint16_t first = world->players[b.owner].settler_lists[Value(type)];
        return static_cast<std::int32_t>(CallOn<kCountListNear>(world, first, 80, b.x, b.y, region));
    };
    std::int32_t swords = near(S::Swordsman1);
    swords += near(S::Swordsman2);
    swords += near(S::Swordsman3);
    std::int32_t bows = near(S::Bowman1);
    bows += near(S::Bowman2);
    bows += near(S::Bowman3);
    std::int32_t pikes = near(S::Pikeman1);
    pikes += near(S::Pikeman2);
    pikes += near(S::Pikeman3);
    v[10] = swords;
    v[11] = bows;
    v[12] = pikes;
    // 0x520fa6: the garrison (settlers linked by next).
    std::uint32_t others = 0;
    std::uint32_t bowmen = 0;
    for (std::uint16_t s = b.garrison; s != 0; s = world->settlers[s].next) {
        const S type = TypeOf(world->settlers[s]);
        if (IsBowman(type)) {
            v[19 + bowmen++] = Value(type);
        } else {
            v[13 + others++] = Value(type);
        }
    }
    const std::uint32_t listed = others;
    for (std::uint32_t i = others; i < 6; ++i) {
        const std::uint32_t coming = b.military.class1_coming + b.military.class3_coming;
        if (coming > i - listed) {
            v[13 + i] = 0xff;
        } else {
            v[13 + i] = i < static_cast<std::uint32_t>(b.military.class3_wanted + b.military.class1_wanted) ? 0xfe : 0;
        }
    }
    for (std::uint32_t i = bowmen; i < 4; ++i) {
        if (b.military.class2_coming > i - bowmen) {
            v[19 + i] = 0xff;
        } else {
            v[19 + i] = i < b.military.class2_wanted ? 0xfe : 0;
        }
    }
    f.thread->panel_value_count += 13;
}

// Menu 4 (the selected building, 0x5203ed..0x521123), by the world's
// special menu.
void BuildingMenuValues(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    const std::uint32_t special = static_cast<std::uint32_t>(world->ui_special_menu);
    if (special >= 14 && special <= 16) {
        WorkshopValues(f);
        return;
    }
    if (special >= 4 && special <= 13) {
        TradeValues(f);
        return;
    }
    if (special == 18) {
        StorehouseValues(f);
        return;
    }
    // 0x5207e6: the building's own page. v[0..3] type, owner, race,
    // buildup; v[8] request flags.
    const std::int32_t selected = g_selectedBuilding;
    if (selected == 0 || world->buildings[selected].owner == kNoPlayer) {
        f.thread->panel_value_count = 1;
        v[0] = 0;
        return;
    }
    f.thread->panel_value_count = 10;
    const Building& b = world->buildings[selected];
    v[0] = b.art;
    v[1] = b.owner;
    v[2] = b.race;
    v[3] = b.buildup;
    v[8] = b.request_flags;
    if (b.buildup != 0) {
        SiteValues(f, selected);
        return;
    }
    // A finished building: v[4..7] the amounts of its piles and pile ring.
    v[4] = PileAmount(world, b.piles[0]);
    v[5] = PileAmount(world, b.piles[1]);
    v[6] = PileAmount(world, b.piles[2]);
    v[7] = PileAmount(world, b.pile_ring);
    switch (TypeOf(b)) {
    case B::SmallTower:
    case B::LargeTower:
    case B::Castle: MilitaryValues(f, selected); break;
    case B::CoalMine:
    case B::IronMine:
    case B::GoldMine:
    case B::SulfurMine:
    case B::GemMine:
    case B::AmazonSulfurMine: MineValues(f, b); break;
    default: break;
    }
}

// Menus 2 and 3 (while redrawn, 0x52114b..0x521285): the local player's
// area nearest to the centre of the view (offsets up to distance 8; only
// with the centre at least 8 tiles from the map's edges). v[0] = 1 and
// v[1], v[2] = its number >> 8 and & 0xff when found, else v[0] = 0.
// Returns the area (0: none).
std::uint32_t AreaInView(const Frame& f) {
    CGameData* world = f.world;
    CLogicThread* self = f.thread;
    const std::int32_t centreY = Add(f.visible_rows / 2, f.origin_row);
    const std::int32_t centreX = Add(Add(f.visible_rows / 4, f.origin_column), f.visible_columns / 2);
    const std::int32_t limit = Add(static_cast<std::int32_t>(world->map_size), -8);
    self->panel_value_count = 1;
    self->area_in_view = 0;
    if (centreX < 8 || centreX >= limit || centreY < 8 || centreY >= limit) {
        return 0;
    }
    std::uint32_t found = 0;
    bool done = false;
    for (std::uint32_t k = 0; world->offsets[k].distance <= 8 && !done; ++k) {
        const std::int32_t x = Add(world->offsets[k].dx, centreX);
        const std::int32_t y = Add(centreY, world->offsets[k].dy);
        const std::uint16_t area = TileAt(world, x, y).area;
        if (area != 0 && area < kAreaWater && world->areas[area].player == static_cast<std::uint32_t>(world->local_player)) {
            done = true;
            found = area;
            self->area_in_view = 1;
            self->area_low = area & 0xff;
            self->area_high = area >> 8;
        }
    }
    return found;
}

// The settings bytes of menu 2 page 2, in the panel's order (goods 13, 12,
// 15, 14, 16, 32, 17, 18, 19, 20).
constexpr std::uint8_t kSettingsGoods[10] = {13, 12, 15, 14, 16, 32, 17, 18, 19, 20};

// Menu 2 (goods), by its page (draw +0x6c):
//  1: v[0..35] the local player's goods in panel order, v[36..71] allowed;
//  2: v[3..12] / v[13..22] the area's settings1 / settings2 bytes of
//     kSettingsGoods;
//  3 (an area): v[3] world ui_2d2a4[2]; for the six consumers chosen in
//     ui_2d2a4[3..8]: v[4 + k] the area's condition_enabled byte (-1 for
//     none), v[10 + k] the consumer building's icon;
//  4: v[3..38] / v[39..74] the area's settings4 / settings5.
void GoodsMenuValues(const Frame& f, std::uint32_t area) {
    CGameData* world = f.world;
    CLogicThread* self = f.thread;
    std::int32_t* v = f.values();
    const layout::Area& a = world->areas[area];
    const std::int32_t page = f.draw->unk06c;
    if (page == 1) {
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(kPanelGoods); ++i) {
            v[i] = LocalPlayer(world).goods[PanelGood(i)];
        }
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(kPanelGoods); ++i) {
            v[36 + i] = AllowedForLocalRace(world, i);
        }
        self->panel_value_count = 72;
    }
    if (f.draw->unk06c == 2) {
        for (std::int32_t k = 0; k < 10; ++k) {
            v[3 + k] = a.settings1[kSettingsGoods[k]];
        }
        for (std::int32_t k = 0; k < 10; ++k) {
            v[13 + k] = a.settings2[kSettingsGoods[k]];
        }
        self->panel_value_count = 23;
    }
    if (f.draw->unk06c == 3 && self->area_in_view != 0) {
        v[3] = world->ui_2d2a4[2];
        for (std::int32_t k = 0; k < 6; ++k) {
            const std::int32_t consumer = world->ui_2d2a4[3 + k];
            if (consumer != 0) {
                v[4 + k] = a.condition_enabled[consumer];
                v[10 + k] = static_cast<std::int32_t>(g_buildingTypeIcon[g_consumerBuildingType[consumer]]);
            } else {
                v[4 + k] = -1;
            }
        }
        self->panel_value_count = 16;
    }
    if (f.draw->unk06c == 4) {
        for (std::uint32_t i = 0; i < layout::kGoodsTypes; ++i) {
            v[3 + i] = a.settings4[i];
            v[39 + i] = a.settings5[i];
        }
        self->panel_value_count = 75;
    }
}

// Menu 3 page 1 (0x5216ff): the local player's settlers 1..settler
// high-water by kind: v[3] all, v[4] civilians, v[5] soldiers, v[6]
// carriers, v[7] diggers, v[8] builders, v[9] the other workers, v[10]
// swordsmen, v[11] bowmen, v[12] pikemen, v[13] mages, v[14] geologists,
// v[15] thieves, v[16] pioneers, v[17] the population limit, v[18]
// donkeys.
void SettlerCensus(const Frame& f) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    std::int32_t carriers = 0, diggers = 0, builders = 0, mages = 0, geologists = 0, thieves = 0, pioneers = 0,
                 donkeys = 0, swords = 0, pikes = 0, bows = 0, workers = 0;
    // (settlers 1..high-water, counted down like the original's loop)
    const std::uint32_t high = world->settler_high_water;
    for (std::uint32_t n = 0, s = 1; n < high; ++n, ++s) {
        const Settler& settler = world->settlers[s];
        if (settler.owner != static_cast<std::uint32_t>(world->local_player)) {
            continue;
        }
        const S type = TypeOf(settler);
        switch (type) {
        case S::Carrier: ++carriers; break;
        case S::Digger: ++diggers; break;
        case S::Builder: ++builders; break;
        case S::Mage: ++mages; break;
        case S::Geologist: ++geologists; break;
        case S::Thief: ++thieves; break;
        case S::Pioneer: ++pioneers; break;
        case S::Donkey: ++donkeys; break;
        default:
            if (IsSwordsman(type)) {
                ++swords;
            } else if (IsPikeman(type)) {
                ++pikes;
            } else if (IsBowman(type)) {
                ++bows;
            } else {
                switch (type) {
                case S::Woodcutter: case S::Stonecutter: case S::Sawmiller: case S::Forester: case S::Smelter:
                case S::Miner: case S::Smith: case S::Miller: case S::Baker: case S::Butcher: case S::Farmer:
                case S::Fisher: case S::Waterworker: case S::ShipyardWorker: case S::Type20: case S::Healer:
                case S::CharcoalBurner: case S::Distiller: case S::Brewer: case S::PowderMaker: case S::PigFarmer:
                case S::Winegrower: case S::RiceFarmer: case S::Beekeeper: case S::MeadMaker: case S::Alchemist:
                    ++workers;
                    break;
                default: break;
                }
            }
            break;
        }
    }
    const std::int32_t civilians = carriers + diggers + builders + mages + geologists + thieves + pioneers + workers;
    const std::int32_t soldiers = bows + pikes + swords;
    v[9] = workers;
    v[4] = civilians;
    v[5] = soldiers;
    v[3] = soldiers + civilians;
    v[6] = carriers;
    v[7] = diggers;
    v[8] = builders;
    v[10] = swords;
    v[11] = bows;
    v[12] = pikes;
    v[13] = mages;
    v[14] = geologists;
    v[15] = thieves;
    v[16] = pioneers;
    v[17] = static_cast<std::int32_t>(LocalPlayer(world).population_limit);
    v[18] = donkeys;
    f.thread->panel_value_count = 19;
}

// Menu 3 page 3 (an area, 0x5219b3): soldiers and recruits. v[3..5] the
// soldier levels of the three kinds, + 10 for each kind that can't be
// promoted now (all three without the mana for a promotion; else a kind
// above level 0 while one of the other two is at level 0); v[6..8] the
// units the area's barracks have beyond those sent for (per input), v[9]
// the carriers free for recruiting (the area's carrier list, at most its
// type-0 settlers minus the share kept by settings_extra[0] percent),
// v[10..12] the barracks' sent counts plus the area's counters_242, v[13]
// its setting_241, v[14] the soldiers' strength in percent, v[15] the mana
// for the next promotion in percent (at most 100; 0 without a cost).
void SoldierValues(const Frame& f, std::uint32_t area) {
    CGameData* world = f.world;
    std::int32_t* v = f.values();
    std::int32_t missing[3] = {};
    std::int32_t delivered[3] = {};
    std::uint32_t carriers = 0;
    for (std::uint16_t s = world->areas[area].settlers_by_type[0]; s != 0; s = world->settlers[s].next) {
        ++carriers;
    }
    const std::uint32_t class0 = CallOn<kCountClass0>(world, area);
    const std::uint32_t reserved = class0 * world->areas[area].settings_extra[0] / 100;
    const std::uint32_t available = CallOn<kCountOfType>(world, area, 0) - reserved;
    if (carriers > available) {
        carriers = available;
    }
    // 0x521a4e: the barracks of the area (by their door tile).
    const std::uint32_t high = world->building_high_water;
    for (std::uint32_t m = 0, n = 1; m < high; ++m, ++n) {
        const Building& b = world->buildings[n];
        if (TypeOf(b) != B::Barracks || b.buildup != 0 || TileAt(world, b.door_x, b.door_y).area != area) {
            continue;
        }
        for (std::int32_t k = 0; k < 3; ++k) {
            const std::uint8_t sent = b.recruiting.recruits[k];
            const std::uint8_t amount = PileAmount(world, b.piles[k]);
            if (sent < amount) {
                missing[k] += amount - sent;
            }
            delivered[k] += sent;
        }
    }
    const layout::Area& a = world->areas[area];
    for (std::int32_t k = 0; k < 3; ++k) {
        v[6 + k] = missing[k];
    }
    v[9] = static_cast<std::int32_t>(carriers);
    for (std::int32_t k = 0; k < 3; ++k) {
        v[10 + k] = a.counters_242[k] + delivered[k];
    }
    v[13] = a.setting_241;
    const Player& local = LocalPlayer(world);
    for (std::int32_t k = 0; k < 3; ++k) {
        v[3 + k] = local.soldier_levels[k];
    }
    constexpr std::int32_t kMaxedOut = 10;
    if (static_cast<std::uint32_t>(local.mana_total) < static_cast<std::uint32_t>(local.promotion_cost)) {
        for (std::int32_t k = 0; k < 3; ++k) {
            v[3 + k] += kMaxedOut;
        }
    } else {
        // 0x521cab: a kind is marked when the other two are not both
        // above level 0 (re-reading the player each time).
        const std::int32_t* levels = LocalPlayer(world).soldier_levels;
        if ((levels[0] == 0 || levels[1] == 0) && levels[2] != 0) {
            v[5] += kMaxedOut;
        }
        if ((levels[0] == 0 || levels[2] == 0) && levels[1] != 0) {
            v[4] += kMaxedOut;
        }
        if ((levels[2] == 0 || levels[1] == 0) && levels[0] != 0) {
            v[3] += kMaxedOut;
        }
    }
    v[14] = static_cast<std::int32_t>(LocalPlayer(world).soldier_strength * 100 >> 8);
    const std::uint32_t cost = static_cast<std::uint32_t>(LocalPlayer(world).promotion_cost);
    if (cost == 0xffffffffu) {
        v[15] = 0;
    } else {
        const std::uint32_t share = static_cast<std::uint32_t>(LocalPlayer(world).mana_total) * 100 / cost;
        v[15] = static_cast<std::int32_t>(share);
        if (share >= 100) {
            v[15] = 100;
        }
    }
    f.thread->panel_value_count = 16;
}

// Menu 3 (settlers), by its page (draw +0x7c): 1 the census; 2 (an area)
// v[3..5] the area's settings_extra; 3 (an area) the soldiers; 4 v[0..35]
// the panel goods allowed for the race (and the chart is requested).
void SettlersMenuValues(const Frame& f, std::uint32_t area) {
    CGameData* world = f.world;
    CLogicThread* self = f.thread;
    std::int32_t* v = f.values();
    if (f.draw->unk07c == 1) {
        SettlerCensus(f);
    }
    if (f.draw->unk07c == 2 && self->area_in_view != 0) {
        const layout::Area& a = world->areas[area];
        v[3] = a.settings_extra[0];
        v[4] = a.settings_extra[1];
        v[5] = a.settings_extra[2];
        self->panel_value_count = 6;
    }
    if (f.draw->unk07c == 3 && self->area_in_view != 0) {
        SoldierValues(f, area);
    }
    if (f.draw->unk07c == 4) {
        f.draw->unk044 = 1;
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(kPanelGoods); ++i) {
            v[i] = AllowedForLocalRace(world, i);
        }
        self->panel_value_count = 36;
    }
}

// Menu 11 (the new game objectives, while redrawn, 0x521e43): v[0..6] the
// local player's goods of the seven objectives, v[7..13] the totals of the
// local team, v[14] = 1 when the team has another player, v[15..21] the
// totals of the other players, v[22..28] the objectives' goods, v[29] /
// v[30] the sums of the running totals after each player (as the original
// adds them up).
void ObjectivesValues(const Frame& f) {
    CGameData* world = f.world;
    CLogicThread* self = f.thread;
    std::int32_t* v = f.values();
    self->panel_value_count = 31;
    for (std::uint32_t i = 0; i < self->panel_value_count; ++i) {
        v[i] = 0;
    }
    for (std::int32_t k = 0; k < 7; ++k) {
        v[22 + k] = world->objectives[k];
    }
    for (std::int32_t k = 0; k < 7; ++k) {
        v[k] = LocalPlayer(world).goods[world->objectives[k]];
    }
    std::int32_t partner = 0;
    std::int32_t teamSum = 0;
    std::int32_t othersSum = 0;
    for (std::int32_t p = 0; p < static_cast<std::int32_t>(layout::kPlayers); ++p) {
        const Player& player = world->players[p];
        if (player.active == 0) {
            continue;
        }
        const bool sameTeam = LocalPlayer(world).team == player.team;
        if (sameTeam && world->local_player != p) {
            partner = 1;
        }
        std::int32_t* totals = sameTeam ? &v[7] : &v[15];
        std::int32_t& sum = sameTeam ? teamSum : othersSum;
        for (std::int32_t k = 0; k < 7; ++k) {
            totals[k] += world->players[p].goods[world->objectives[k]];
            sum += totals[k];
        }
    }
    v[29] = teamSum;
    v[30] = othersSum;
    v[14] = partner;
}

// 5. (0x51fb8a..0x521fe1).
void ComputePanelValues(const Frame& f) {
    CLogicThread* self = f.thread;
    DrawDataView* draw = f.draw;
    self->panel_value_count = 0;
    const std::int32_t menu = draw->unk060;
    if (menu == kMenuOptions && draw->unk074 == 0) {
        OptionsMenuValues(f);
    }
    if (menu == kMenuPlayers) {
        PlayersMenuValues(f);
    }
    if (menu == kMenuGroup) {
        GroupMenuValues(f);
    }
    if (menu == kMenuBuild && g_showBuildCosts != 0 && draw->redraw_panel != 0) {
        BuildMenuValues(f);
    }
    if (menu == kMenuBuilding) {
        BuildingMenuValues(f);
    }
    if ((menu == kMenuGoods || menu == kMenuSettlers) && draw->redraw_panel != 0) {
        const std::uint32_t area = AreaInView(f);
        if (menu == kMenuGoods) {
            GoodsMenuValues(f, area);
        } else {
            SettlersMenuValues(f, area);
        }
    }
    if (menu == kMenuObjectives && draw->redraw_panel != 0) {
        ObjectivesValues(f);
    }
}

// ---------------------------------------------------------------- 6./7.

// 0x521fe3..0x5220a2: the statistics chart of the chosen good.
void UpdateChart(const Frame& f) {
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    if (draw->unk044 == 0 && f.thread->chart_shown == 0) {
        return;
    }
    draw->unk2ec = static_cast<std::uint32_t>(world->chart_selection);
    f.thread->chart_shown = static_cast<std::uint32_t>(draw->unk044);
    draw->unk044 = 0;
    if (world->chart_selection == 0) {
        return;
    }
    CallOn<kBuildStatisticsChart>(world, world->local_player, PanelGood(world->chart_selection - 1));
    for (std::size_t i = 0; i < 256; ++i) {
        draw->unk2f0[i] = world->chart[i];
    }
    draw->unk4f0 = world->chart_max;
    draw->unk4f4 = static_cast<std::uint16_t>(world->chart_axis[0]);
    for (std::size_t i = 0; i < 4; ++i) {
        draw->unk4f6[i] = static_cast<std::uint16_t>(world->chart_axis[1 + i]);
    }
}

// 0x5220a6..0x52217e: the panel values (the last count when none were
// computed this time) and the UI feedback list.
void PublishPanelValues(const Frame& f) {
    CLogicThread* self = f.thread;
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    std::int32_t* const panel = &draw->unk0a4;
    const std::uint32_t count = self->panel_value_count != 0 ? self->panel_value_count : self->published_panel_values;
    for (std::uint32_t i = 0; i < count; ++i) {
        panel[i] = self->panel_values[i];
    }
    self->published_panel_values = self->panel_value_count;
    // The count is read again per entry (entries past the ten read and
    // write on, as the original does).
    std::uint32_t* const feedback = draw->ui_feedback;
    const std::uint32_t* const source = world->ui_feedback;
    for (std::uint32_t i = 0; i < world->ui_feedback_count; ++i) {
        feedback[i] = source[i];
    }
    draw->ui_feedback_count = world->ui_feedback_count;
    world->ui_feedback_count = 0;
}

// ---------------------------------------------------------------- 8. the cells

// Byte offsets in a cell of the byte runs that can run on into the next
// cells (the original writes them without a bound).
constexpr std::int32_t kCellPassengerTypes = 0x0f;   // a ferry's passengers
constexpr std::int32_t kCellSoldierBase = 0x0c;      // garrison swordsmen/pikemen at +0x0c + 6.. (+0x12..+0x17)
constexpr std::int32_t kCellBowmanBase = 0x0d;       // garrison bowmen at +0x0d + 11.. (+0x18..+0x1b)
constexpr std::int32_t kSoldierSlotsFirst = 5;
constexpr std::int32_t kSoldierSlotsEnd = 11;
constexpr std::int32_t kBowmanSlotsFirst = 11;
constexpr std::int32_t kBowmanSlotsEnd = 15;

inline std::uint8_t* BytesOf(DrawCell& cell) {
    return reinterpret_cast<std::uint8_t*>(&cell);
}

// 0x522f60: a cell outside the map.
void FillOutsideCell(DrawCell& cell) {
    cell.lift = 0;
    cell.terrain = kOutsideTerrain;
    cell.shading = kOutsideShading;
    cell.object = 0;
    cell.owner = kNoPlayer;
    cell.direction = 0;
    cell.settler = 0;
    cell.marker = 0;
    cell.unk06 = 0;
    cell.seen_object = 0;
    cell.animation = 0;
    cell.unk2e = 0;
}

// 0x522250..0x5223b9: in selection mode 1 (a building being placed), one
// tile in eight per call (by the world's call counter) gets its site mark
// (CheckBuildingSite, in overlay_value with the search generation in
// search_mark); a mark with no better mark (17 or more) within map offsets
// 1..90 gets 16 added. Only at least 6 tiles from the map's edges.
void MarkBuildingSite(const Frame& f, std::int32_t x, std::int32_t y) {
    CGameData* world = f.world;
    if (world->ui_selection_mode != kSelectionBuildSite || world->ui_selection_param1 == 0 ||
        world->ui_selection_param2 == 0) {
        return;
    }
    const std::uint8_t counter = world->draw_call_counter;
    if ((counter & 8) != 0 || static_cast<std::uint32_t>((counter >> 2) & 1) != static_cast<std::uint32_t>(y & 1) ||
        ((static_cast<std::uint32_t>(x) ^ counter) & 3) != 0) {
        return;
    }
    const std::uint8_t mark = static_cast<std::uint8_t>(
        CallOn<kCheckBuildingSite>(world, x, y, world->ui_cursor_mode, world->local_player, 0));
    Tile& tile = TileAt(world, x, y);
    tile.overlay_value = mark;
    tile.search_mark = world->search_generation;
    const std::uint8_t placed = tile.overlay_value;
    const std::int32_t limit = Add(static_cast<std::int32_t>(world->map_size), -6);
    if (placed == 0 || x <= 5 || x >= limit || y <= 5 || y >= limit || g_configDword80 == 0) {
        return;
    }
    bool best = true;
    for (std::uint32_t k = 1; k <= kMapOffsetsNearSite; ++k) {
        const layout::MapOffset& offset = world->offsets[k];
        const Tile& near = TileAt(world, Add(offset.dx, x), Add(offset.dy, y));
        if (near.search_mark == world->search_generation && near.overlay_value >= 17) {
            best = false;
        }
    }
    if (best) {
        tile.overlay_value = static_cast<std::uint8_t>(placed + 16);
    }
}

// 0x5223f5..0x5225d6: the tile's bytes and the light. The light is the
// tile's fog level (draw_flags bits 3..5, the previous level in bits 0..2)
// times 9; while the level changes it fades from the previous one over the
// row's phase (`blend` / 256) and the cell is redrawn (bit 7) in the
// phases where the GameConfig +0x74 mask and 55 - phase have no common
// bit; else the tile's redraw bit is taken over (and cleared).
void CopyTile(const Frame& f, DrawCell& cell, Tile& tile, std::uint32_t phase, std::uint32_t blend) {
    CGameData* world = f.world;
    cell.lift = tile.height;
    cell.terrain = tile.terrain;
    cell.shading = tile.shade;
    cell.object = tile.object;
    cell.seen_object = tile.seen_object;
    cell.unk06 = tile.flags;
    cell.marker = tile.search_mark == world->search_generation ? tile.overlay_value : 0;
    cell.owner = tile.owner;
    const std::uint8_t flags = tile.draw_flags;
    const std::uint32_t level = flags & 7;
    const std::uint32_t target = (flags >> 3) & 7;
    std::uint32_t light;
    if (level == target) {
        light = level * 63 / 7 + (flags & 0xc0u);
        if ((light & kCellRedraw) != 0) {
            tile.draw_flags = static_cast<std::uint8_t>(flags & 0x7f);
        }
    } else {
        const std::uint32_t mixed = (256 - blend) * level + target * blend;
        light = (mixed * 63 / 7 >> 8) + (flags & 0x40u);
        if ((f.config74 & (55 - phase)) == 0) {
            light += kCellRedraw;
        }
    }
    cell.direction = static_cast<std::uint8_t>(light);
}

// 0x522607..0x522b1c: the settler on the cell. Every settler: its type,
// owner, animation and so on in +0x20..+0x2d. A ship being built (ferry or
// trade ship with job ShipBeingBuilt): +0x0d its saved animation + 1; a
// ferry: +0x0e its passenger count and +0x0f.. their types; a trade ship:
// its cargo amounts (nibbles of +0x17 / +0x18) and goods (saved animation
// / saved counter bytes) in +0x0e..+0x15.
void DescribeSettler(const Frame& f, DrawCell& cell, std::uint16_t number) {
    CGameData* world = f.world;
    const Settler& settler = world->settlers[number];
    const S type = TypeOf(settler);
    cell.settler_animation = settler.animation;
    cell.settler_counter = settler.counter;
    cell.settler_step_time = settler.step_time;
    cell.settler_owner = settler.owner;
    cell.settler_type = settler.art;
    cell.settler_slot = settler.slot;
    cell.settler_frame = settler.frame;
    cell.settler_health = settler.health;
    cell.settler_start_health = static_cast<std::uint8_t>(CallOn<kSettlerStartHealth>(world, number));
    cell.settler_flags = settler.flags;
    const bool ship = type == S::Ferry || type == S::TradeShip;
    if (ship && settler.job == SettlerJob::ShipBeingBuilt) {
        cell.building_type = static_cast<std::uint8_t>(settler.saved_animation + 1);
        return;
    }
    if (type == S::Ferry) {
        cell.building_type = 0;
        const std::uint8_t passengers = settler.passengers;
        cell.pile_amounts[0] = passengers;
        std::uint16_t next = settler.next;
        std::uint8_t* const types = BytesOf(cell) + kCellPassengerTypes;
        for (std::uint32_t i = 0; i < passengers; ++i) {
            types[i] = world->settlers[next].art;
            next = world->settlers[next].next;
        }
        return;
    }
    if (type == S::TradeShip) {
        cell.building_type = 0;
        cell.pile_amounts[0] = static_cast<std::uint8_t>(settler.saved_animation);
        cell.pile_amounts[1] = static_cast<std::uint8_t>(settler.cargo_amounts01 & 0x0f);
        cell.building_progress = static_cast<std::uint8_t>(settler.saved_animation >> 8);
        cell.unk11 = static_cast<std::uint8_t>(settler.cargo_amounts01 >> 4);
        cell.unk12 = static_cast<std::uint8_t>(settler.saved_counter);
        cell.unk13 = static_cast<std::uint8_t>(settler.cargo_amounts23 & 0x0f);
        cell.unk14 = static_cast<std::uint8_t>(settler.saved_counter >> 8);
        cell.unk15 = static_cast<std::uint8_t>(settler.cargo_amounts23 >> 4);
    }
}

// 0x522d1c..0x522e4d: a military building's garrison: swordsmen and
// pikemen from +0x12, bowmen from +0x18 (soldiers guarding the building
// are left out), the rest of +0x12..+0x1b cleared. More than 6 / 4 are
// logged and run on into the next bytes.
void DescribeGarrison(const Frame& f, DrawCell& cell, const Building& building) {
    CGameData* world = f.world;
    std::uint8_t* const bytes = BytesOf(cell);
    std::uint32_t others = kSoldierSlotsFirst;
    std::uint32_t bowmen = kBowmanSlotsFirst;
    std::uint16_t s = building.garrison;
    if (s != 0) {
        do {
            const Settler& soldier = world->settlers[s];
            if (soldier.job != SettlerJob::GuardBuilding) {
                const S type = TypeOf(soldier);
                if (IsBowman(type)) {
                    bytes[kCellBowmanBase + bowmen] = soldier.art;
                    ++bowmen;
                } else {
                    ++others;
                    bytes[kCellSoldierBase + others] = soldier.art;
                }
            }
            s = world->settlers[s].next;
            if (others > static_cast<std::uint32_t>(kSoldierSlotsEnd) ||
                bowmen > static_cast<std::uint32_t>(kBowmanSlotsEnd)) {
                const layout::BuildingMilitaryBytes& m = building.military;
                GameDebugLog(texts::kWishOrderedLog, std::uint32_t{m.class1_coming}, std::uint32_t{m.class1_wanted},
                             std::uint32_t{m.class2_coming}, std::uint32_t{m.class2_wanted},
                             std::uint32_t{m.class3_coming}, std::uint32_t{m.class3_wanted});
            }
        } while (s != 0);
    }
    while (others < static_cast<std::uint32_t>(kSoldierSlotsEnd)) {
        ++others;
        bytes[kCellSoldierBase + others] = 0;
    }
    while (bowmen < static_cast<std::uint32_t>(kBowmanSlotsEnd)) {
        bytes[kCellBowmanBase + bowmen] = 0;
        ++bowmen;
    }
}

// 0x522b43..0x522ecd: the building on the cell: its number (+0x0a), race,
// request flags, type, the amounts of piles 0 and 1, the pig/donkey farm's
// +0x1d byte, and when finished: a military building's health and
// garrison, else its +0x19 byte (and a workshop's +0x36); the progress
// (+0x10: buildup 0..2, else 249 * (buildup + 50 * materials used) /
// (50 * materials total + 4), at least 2).
void DescribeBuilding(const Frame& f, DrawCell& cell, std::uint16_t number) {
    CGameData* world = f.world;
    const Building& b = world->buildings[number];
    cell.animation = number;
    cell.unk0c = b.race;
    cell.building_flags = b.request_flags;
    cell.building_type = b.art;
    cell.pile_amounts[0] = PileAmount(world, b.piles[0]);
    cell.pile_amounts[1] = PileAmount(world, b.piles[1]);
    const B type = TypeOf(b);
    if (type == B::PigFarm || type == B::DonkeyFarm) {
        cell.unk11 = b.kind_bytes[4];
    }
    if (b.buildup == 0) {
        if (type == B::SmallTower || type == B::LargeTower || type == B::Castle) {
            const std::int32_t full = type == B::SmallTower ? g_militaryHitPoints[0]
                                      : type == B::LargeTower ? g_militaryHitPoints[1]
                                                              : g_militaryHitPoints[2];
            cell.health_level = static_cast<std::uint8_t>(static_cast<std::int32_t>(b.hit_points) * 255 / full);
            DescribeGarrison(f, cell, b);
        } else {
            cell.unk12 = b.kind_bytes[0];
            if (type == B::CatapultWorkshop || type == B::BallistaWorkshop || type == B::CannonWorkshop) {
                cell.unk13 = b.unk36;
            }
        }
    }
    const std::uint8_t buildup = b.buildup;
    if (buildup <= 2) {
        cell.building_progress = buildup;
        return;
    }
    const std::int32_t done = (buildup + 50 * b.site.materials_used) * 249;
    std::int32_t progress = done / (50 * b.site.materials_total + 4);
    if (static_cast<std::uint32_t>(progress) < 2) {
        progress = 2;
    }
    cell.building_progress = static_cast<std::uint8_t>(progress);
}

// 0x522ed2..0x522f5b: a pile on the cell: +0x0a = (good + 256) << 7 plus
// the amount (0 when empty); no pile: 0, and the tile's resources in +0x0c.
void DescribePile(CGameData* world, DrawCell& cell, const Tile& tile, std::uint16_t pile) {
    if (pile == 0) {
        cell.animation = 0;
        cell.unk0c = tile.resources;
        return;
    }
    const std::uint8_t amount = PileAmount(world, pile);
    if (amount == 0) {
        cell.animation = 0;
        return;
    }
    cell.animation = static_cast<std::uint16_t>(((world->piles[pile].good + 256) << 7) + amount);
}

// 0x522219..0x523020: one cell on the map.
void FillMapCell(const Frame& f, DrawCell& cell, std::int32_t column, std::int32_t row, std::int32_t x,
                 std::int32_t y, std::uint32_t phase, std::uint32_t blend) {
    CGameData* world = f.world;
    MarkBuildingSite(f, x, y);
    if (x == world->last_search_x && y == world->last_search_y) {
        f.draw->selected_column = column;
        f.draw->selected_row = row;
    }
    Tile& tile = TileAt(world, x, y);
    CopyTile(f, cell, tile, phase, blend);
    const std::uint16_t settler = tile.settler;
    cell.settler = settler;
    if (settler != 0) {
        DescribeSettler(f, cell, settler);
    }
    const std::uint16_t object = tile.object_number;
    if ((tile.flags & layout::kTileHasBuilding) != 0) {
        DescribeBuilding(f, cell, object);
    } else {
        DescribePile(world, cell, tile, object);
    }
}

// 0x52219c..0x523069: rows 0..visible_rows of the view, columns shift..
// shift + visible_columns (the shift grows by one after every odd row).
void FillCells(const Frame& f) {
    CGameData* world = f.world;
    DrawCell* const cells = &f.draw->cells[0][0];
    std::int32_t shift = 0;
    std::int32_t y = f.origin_row;
    for (std::int32_t row = 0; row <= f.visible_rows; ++row, y = Add(y, 1)) {
        // The fog fade's phase of this row (the fade runs over the map from
        // top to bottom).
        std::uint32_t phase = world->fog_cycle -
                              static_cast<std::uint32_t>(Mul(y, 16) / static_cast<std::int32_t>(world->map_size)) + 16;
        if (phase > kLightSteps) {
            phase -= kLightSteps;
        }
        const std::uint32_t blend = (phase << 8) / kLightSteps;
        const std::int32_t end = Add(f.visible_columns, shift);
        std::int32_t x = Add(shift, f.origin_column);
        for (std::int32_t column = shift; column <= end; ++column, x = Add(x, 1)) {
            DrawCell& cell = cells[Add(Mul(column, static_cast<std::int32_t>(kDrawCellRows)), row)];
            const std::int32_t last = static_cast<std::int32_t>(world->map_size) - 1;
            if (x < 0 || x > last || y < 0 || y > last) {
                FillOutsideCell(cell);
            } else {
                FillMapCell(f, cell, column, row, x, y, phase, blend);
            }
        }
        if ((row & 1) == 1) {
            ++shift;
        }
    }
}

// ---------------------------------------------------------------- 9.

// 0x52306f..0x5230e5.
std::uint32_t Finish(const Frame& f) {
    CGameData* world = f.world;
    DrawDataView* draw = f.draw;
    draw->minimap = world->minimap;
    draw->race_table = world->player_races;
    ++world->draw_call_counter;
    const std::uint32_t last = g_lastDrawnTick;
    const std::uint32_t tick = g_gameTick.get();
    draw->sound_level = last == tick ? -1 : static_cast<std::int32_t>(tick - last - 1);
    g_lastDrawnTick = static_cast<std::uint32_t>(g_gameTick.get());
    return CallOn<kPublishDrawData>(f.thread);
}

}  // namespace prepare_draw_data

// Purpose: Copies what the draw thread needs from the simulation (the
// visible map cells, the side panel's numbers, texts, effects, view
// position) into the draw-data buffer and hands it over, when the draw
// thread asked for a new frame (or when forced).
std::uint32_t __fastcall CLogicThread_PrepareDrawData(CLogicThread* self, void*, std::uint32_t force) {
    using namespace prepare_draw_data;
    const std::uint32_t config74 = CallOn<kConfigDword74>(&g_config);
    if (static_cast<std::uint8_t>(force) == 0) {
        const std::uint32_t requested = CallOn<kTakeDrawRequest>(self);
        if (requested == 0) {
            return requested;
        }
    }
    Frame f{};
    f.thread = self;
    f.config74 = config74;
    f.draw = DrawBuffer(self);
    f.world = self->world;
    CGameData* world = f.world;
    const std::int32_t mode = world->ui_selection_mode;
    f.view_x = world->camera_x;
    f.view_y = world->camera_y;
    if (mode == kMenuOptions && world->ui_special_menu == kSaveMenuPage) {
        CopySaveSlotCaptions(self, f.draw);
    }
    CopyScalars(f);
    CopyTexts(f);
    CollectEffects(f);
    ComputeView(f);
    CopyTeamsAndPanelRedraw(f);
    ComputePanelValues(f);
    UpdateChart(f);
    PublishPanelValues(f);
    f.draw->selected_column = 0x7fffffff;
    f.draw->selected_row = 0x7fffffff;
    FillCells(f);
    return Finish(f);
}

S3RE_HOOK(0x0051f110, CLogicThread_PrepareDrawData, PrepareDrawDataFn, Original_CLogicThread_PrepareDrawData,
          CLogicThread_PrepareDrawData);

}  // namespace s3re::game
