// CLogicThread::ProcessEvents (0x00524fa0), part: menu 4, the selected
// building's panel (0x52fe70..0x532f4f); BuildingInfoClick in
// process_events.h.
//
// Purpose: the buttons of the building info menu, for the building
// g_selectedBuilding, by its page (world ui_special_menu; drawn by
// CDrawer::DrawPanel, graphics/panel_building_info.cpp):
//   0, 3  the building: a tower or castle's garrison buttons (ChangeGarrison
//         ops 1..8); otherwise the working toggle (SetBuildingWorking), a
//         site's priority (PrioritizeSite / UnprioritizeSite), the work-area
//         button (DrawWorkAreaOverlay, page 2), the barracks / smiths /
//         residences buttons (menus 3 and 2), a storehouse site's goods
//         choice (page 18), and the input goods, which open the goods
//         statistics (menu 2, page 3) of that good. The destroy button (top
//         right) opens page 1; for the last military building it also shows
//         a text first (probably a warning).
//   1     the destroy confirmation: yes (DestroyBuilding) / no.
//   4, 5  the harbour's or marketplace's trade page: the trade mode
//         (SetTradeRoute kind 2), the route buttons (pages 6..13, 17), the
//         goods grid (the chosen line, ui_2d2a4[1]) and its order buttons
//         (SetTradeRoute kinds 8..11).
//   14    a war machine workshop: stop / start one of the two machines
//         (SetWorkshopProduction).
//   15    the shipyard: stop / the two ship kinds (SetWorkshopProduction,
//         only with a slipway) / the slipway button (page 16).
//   18    the storehouse's goods choice: none or one good
//         (SetStorehouseGoods); a good also goes up in the transport order
//         of the area around the storehouse (ChangeTransportOrder op 1).
// Each button acts on a real click (Feedback first, usually) and sets its
// tooltip on the hover event; the conditions of the hover differ in places
// (kept as in the original).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/logic/events/process_events.h"

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

#include <initializer_list>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);  // graphics/graphics_helpers.cpp
}  // namespace s3re::game

namespace s3re::game::events {

namespace {

using layout::Building;
using layout::MapOffset;
using msvc6::String;
using msvc6::WString;

// The menus (world ui_selection_mode).
constexpr std::int32_t kMenuStatistics = 2;
constexpr std::int32_t kMenuSettlers = 3;
constexpr std::int32_t kMenuBuildingInfo = 4;

// The pages of menu 4 (world ui_special_menu).
constexpr std::int32_t kPageBuilding = 0;
constexpr std::int32_t kPageDestroy = 1;
constexpr std::int32_t kPageWorkArea = 2;
constexpr std::int32_t kPageBuildingToo = 3;    // drawn like page 0
constexpr std::int32_t kPageTrade = 4;
constexpr std::int32_t kPageTradeToo = 5;
constexpr std::int32_t kPageWorkshop = 14;
constexpr std::int32_t kPageShipyard = 15;
constexpr std::int32_t kPageSlipway = 16;
constexpr std::int32_t kPageHarbourRoute = 17;  // the harbour's first route button
constexpr std::int32_t kPageGoodsChoice = 18;
// The route pages of the marketplace (6, 8, 10, 12) and the harbour (7, 9,
// 11, 13): the texts 286..289 of DrawPanel.
constexpr std::int32_t kPageRoute1 = 6;

// The pages of the other menus these buttons open.
constexpr std::int32_t kStatisticsPageGoods = 3;    // menu 2 ui_2d290[0]: the goods statistics
constexpr std::int32_t kStatisticsPageTools = 2;    // menu 2 ui_2d290[0] (the smiths' button)
constexpr std::int32_t kSettlerPageSoldiers = 3;    // menu 3 ui_2d2a0 (the barracks' button)
constexpr std::int32_t kSettlerPagePopulation = 1;  // menu 3 ui_2d2a0 (the residences' button)

// world ui_2d2a4[]: [1] the chosen line of the trade grid, [2] the goods
// statistics' number (1..9), [3..8] its six entries.
constexpr std::int32_t kTradeLineField = 1;
constexpr std::int32_t kStatisticsNumberField = 2;
constexpr std::int32_t kStatisticsEntriesField = 3;
constexpr std::int32_t kStatisticsEntries = 6;

// PushUiFeedback values (probably sounds) besides kFeedbackClick.
constexpr std::uint32_t kFeedbackGarrisonSpread = 0x31;   // ChangeGarrison op 1
constexpr std::uint32_t kFeedbackMore = 0x2f;             // one soldier more, a site prioritized
constexpr std::uint32_t kFeedbackFirstClass = 0x32;       // ChangeGarrison op 5
constexpr std::uint32_t kFeedbackLess = 0x30;             // one soldier less, a site's priority off
constexpr std::uint32_t kFeedbackDestroy = 0x33;          // the destroy button and its "yes"
constexpr std::uint32_t kFeedbackWorkArea = 0x34;
constexpr std::uint32_t kFeedbackWorkingOn = 0x35;        // the building was stopped
constexpr std::uint32_t kFeedbackWorkingOff = 0x36;       // the building was working
constexpr std::uint32_t kFeedbackStorehouseGood = 0x37;

// The text shown when the last military building is to be destroyed
// (probably a warning; game text group 8).
constexpr std::uint32_t kTextLastMilitaryBuilding = Tooltip(0x152);
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kWholeString = 0xffffffff;

constexpr std::uint8_t kSizeTwoDwords = 8;     // command byte 2: the message size
constexpr std::uint8_t kSizeThreeDwords = 12;
constexpr std::uint32_t kSignal = 1;

// SetTradeRoute kinds (re/execute_commands.md).
constexpr std::uint8_t kTradeKindMode = 2;
constexpr std::uint8_t kTradeKindOrderAll = 8;   // the line's order = 100 ("-->")
constexpr std::uint8_t kTradeKindOrderNone = 9;
constexpr std::uint8_t kTradeKindOrderMore = 10;
constexpr std::uint8_t kTradeKindOrderLess = 11;
constexpr std::uint8_t kTradeModes = 3;          // Trade::mode cycles 0..2
constexpr std::int32_t kNoAmount = -1;
// SetWorkshopProduction values: 0 stops, race + these start a product.
constexpr std::uint8_t kProductionStop = 0;
constexpr std::uint8_t kProductionFirst = 0x10;   // workshop: the first machine
constexpr std::uint8_t kProductionSecond = 0x20;  // workshop: the second machine
constexpr std::uint8_t kShipFirst = 0x30;         // shipyard: the first ship kind
constexpr std::uint8_t kShipSecond = 0x40;        // shipyard: the second ship kind
constexpr std::uint8_t kNoStorehouseGood = 0xff;  // SetStorehouseGoods: none
constexpr std::uint8_t kTransportOrderRaise = 1;  // ChangeTransportOrder op
constexpr std::uint16_t kNoDock = 0xffff;         // Building::dock_direction unset
constexpr std::uint8_t kBuildupOne = 1;           // compared by the "no" button (quirk: not 0)
constexpr std::uint16_t kMaxRequests = 10;        // Player request counter (+0x24) limit of a priority
constexpr std::uint8_t kRequestWorking = 0x01;    // Building::request_flags
constexpr std::uint8_t kRequestPriority = 0x1e;   // the four request bits of a prioritized site
constexpr std::int32_t kNearestAreaDistance = 5;  // MapOffset::distance of the area search
constexpr std::int32_t kRequestCounterTotal = 2;  // Player::settler_lists[2] (+0x24)

constexpr std::int32_t kOwnerValues = 256;  // Building::owner
constexpr std::int32_t kRaces = 4;

// Callees by address.
constexpr std::uintptr_t kSprintf = 0x0061f27e;
S3RE_CODE_CONSTANT std::uintptr_t kStringFromCstr = S3RE_CODE(0x00401a10, String_FromChars);  // (text, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);
constexpr std::uintptr_t kNarrowToWide = 0x0060b840;    // (ECX = out wstring, EDX = text)
constexpr std::uintptr_t kDebugLog = 0x00428720;

bool In(std::int32_t value, std::int32_t low, std::int32_t high) {
    return value >= low && value <= high;
}

bool IsOneOf(std::uint8_t value, std::initializer_list<BuildingType> types) {
    for (BuildingType type : types) {
        if (value == static_cast<std::uint8_t>(type)) {
            return true;
        }
    }
    return false;
}

bool Is(std::uint8_t art, BuildingType type) {
    return art == static_cast<std::uint8_t>(type);
}

Building& BuildingAt(CGameData* world, std::int32_t number) {
    return *(world->buildings + number);
}

std::int32_t Selected() {
    return g_selectedBuilding;
}

bool OwnedByLocal(CGameData* world, std::int32_t number) {
    return static_cast<std::int32_t>(BuildingAt(world, number).owner) == world->local_player;
}

std::uint8_t LocalByte(CGameData* world) {
    return static_cast<std::uint8_t>(world->local_player);
}

layout::Player& LocalPlayer(CGameData* world) {
    return *(world->players + world->local_player);
}

std::uint8_t LocalRaceByte(CGameData* world) {
    return static_cast<std::uint8_t>(LocalPlayer(world).race);
}

std::uint8_t High(std::int32_t value) {
    return static_cast<std::uint8_t>(static_cast<std::uint32_t>(value) >> 8);
}

std::uint8_t Low(std::int32_t value) {
    return static_cast<std::uint8_t>(value);
}

// The command message's header ({0x21, id, size}); the payload from byte 4
// is written by the caller. Byte 3 is never written.
std::uint8_t* Command(Run& run, CommandId id, std::uint8_t size) {
    std::uint8_t* command = run.frame->command;
    command[0] = static_cast<std::uint8_t>(NetMessage::CommandRequest);
    command[1] = static_cast<std::uint8_t>(id);
    command[2] = size;
    return command;
}

// The command is pushed only while the game runs (g_gameOutcome != 0).
void Send(Run& run, std::uint32_t dwords) {
    if (g_gameOutcome != 0) {
        PushCommand(run, dwords, kSignal);
    }
}

void SetPage(Run& run, std::int32_t page) {
    run.world()->ui_special_menu = page;
    RefreshUi(run);
}

// A button of the usual pattern: acts after the feedback on a real click,
// sets its tooltip on the hover event.
bool Press(Run& run, std::uint32_t tooltip, std::uint32_t feedback = kFeedbackClick) {
    if (!run.Acting()) {
        run.thread->tooltip = tooltip;
        return false;
    }
    Feedback(run, feedback);
    return true;
}

// The destroy button (top right of most pages): columns 34.., rows 23..28,
// for a building of the local player.
bool OnDestroyButton(Run& run, std::int32_t building) {
    return run.column >= 34 && In(run.row, 23, 28) && building != 0 && OwnedByLocal(run.world(), building);
}

// ---------------------------------------------------------------- page 1

// 0x52fe9c..0x530003: the destroy confirmation.
void DestroyConfirmPage(Run& run) {
    CGameData* world = run.world();
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (In(column, 3, 16) && In(row, 87, 91) && run.Acting()) {  // 0x52fed3: yes
        Feedback(run, kFeedbackDestroy);
        const std::int32_t building = Selected();
        if (building != 0) {
            std::uint8_t* command = Command(run, CommandId::DestroyBuilding, kSizeTwoDwords);
            command[4] = High(building);
            command[5] = Low(building);
            command[6] = LocalByte(world);
            Send(run, 2);
        }
        SetPage(run, kPageBuilding);
    }
    if (In(column, 23, 36) && In(row, 87, 91) && run.Acting()) {  // 0x52ff83: no
        Feedback(run);
        const Building& building = BuildingAt(world, Selected());
        if (Is(building.art, BuildingType::Marketplace) && building.buildup != kBuildupOne) {
            SetPage(run, kPageTrade);
        } else if (Is(building.art, BuildingType::Storehouse) && building.buildup != kBuildupOne) {
            SetPage(run, kPageGoodsChoice);
        } else {
            SetPage(run, kPageBuilding);
        }
    }
}

// ---------------------------------------------------------------- pages 14, 15

// SetWorkshopProduction(player, value, building) of the selected building.
void SendProduction(Run& run, std::uint8_t value) {
    std::uint8_t* command = Command(run, CommandId::SetWorkshopProduction, kSizeTwoDwords);
    command[4] = LocalByte(run.world());
    command[5] = value;
    const std::int32_t building = Selected();
    command[6] = High(building);
    command[7] = Low(building);
    Send(run, 2);
    RefreshUi(run);
}

// The stop button (columns 1..6, rows 23..28) and the destroy button of
// pages 14 and 15 (0x53007c..0x53019c, 0x5303b9..0x5304e4).
void StopAndDestroyButtons(Run& run) {
    std::int32_t building = Selected();
    if (In(run.column, 1, 6) && In(run.row, 23, 28)) {
        if (Press(run, Tooltip(0xa1))) {
            SendProduction(run, kProductionStop);
        }
        building = Selected();
    }
    if (OnDestroyButton(run, building) && Press(run, Tooltip(0x58), kFeedbackDestroy)) {
        SetPage(run, kPageDestroy);
    }
}

// 0x530034..0x530379: a war machine workshop.
void WorkshopPage(Run& run) {
    CGameData* world = run.world();
    const std::int32_t number = Selected();
    if (number == 0) {
        return;
    }
    const Building& building = BuildingAt(world, number);
    if (!IsOneOf(building.art, {BuildingType::CatapultWorkshop, BuildingType::BallistaWorkshop,
                                BuildingType::CannonWorkshop, BuildingType::LargeGong}) ||
        building.buildup != 0) {
        return;
    }
    StopAndDestroyButtons(run);
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (!In(column, 1, 12)) {
        return;
    }
    if (In(row, 42, 53)) {  // 0x5301bf: the first machine
        if (run.Acting()) {
            Feedback(run);
            SendProduction(run, static_cast<std::uint8_t>(LocalRaceByte(world) + kProductionFirst));
        } else {
            switch (RaceOf(LocalPlayer(world))) {
            case Race::Roman: run.thread->tooltip = Tooltip(0xa2); break;
            case Race::Egyptian: run.thread->tooltip = Tooltip(0xa3); break;
            case Race::Asian: run.thread->tooltip = Tooltip(0xa4); break;
            case Race::Amazon: run.thread->tooltip = Tooltip(0x16e); break;
            default: break;
            }
        }
    }
    // 0x53029b: the second machine (none for the Amazons).
    if (In(row, 56, 67) && RaceOf(LocalPlayer(world)) != Race::Amazon && Press(run, Tooltip(0xa5))) {
        SendProduction(run, static_cast<std::uint8_t>(LocalRaceByte(world) + kProductionSecond));
    }
}

// 0x530382..0x53072d: the shipyard.
void ShipyardPage(Run& run) {
    CGameData* world = run.world();
    const std::int32_t number = Selected();
    if (number == 0) {
        return;
    }
    const Building& building = BuildingAt(world, number);
    if (!Is(building.art, BuildingType::Shipyard) || building.buildup != 0) {
        return;
    }
    StopAndDestroyButtons(run);
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (In(column, 1, 12)) {
        // 0x5304fa / 0x5305cb: the two ship kinds, only with a slipway.
        struct ShipButton {
            std::int32_t top, bottom;
            std::uint8_t kind;
            std::uint32_t tooltip;
        };
        static constexpr ShipButton kShipButtons[] = {{35, 42, kShipFirst, Tooltip(0xa7)},
                                                      {45, 53, kShipSecond, Tooltip(0xa8)}};
        for (const ShipButton& ship : kShipButtons) {
            if (!In(row, ship.top, ship.bottom)) {
                continue;
            }
            if (!run.Acting()) {
                run.thread->tooltip = ship.tooltip;
            } else if (BuildingAt(world, Selected()).dock_direction != kNoDock) {
                Feedback(run);
                SendProduction(run, static_cast<std::uint8_t>(LocalRaceByte(world) + ship.kind));
            }
        }
    }
    // 0x5306a5: the slipway button, while no ship is being built.
    if (In(column, 33, 38) && In(row, 35, 40)) {
        if (!run.Acting()) {
            run.thread->tooltip = Tooltip(0xa6);
        } else if (BuildingAt(world, Selected()).workshop.state == 0) {
            Feedback(run);
            SetPage(run, kPageSlipway);
        }
    }
}

// ---------------------------------------------------------------- page 18

// The good of a cell of the goods choice grid (6 x 6 cells of 6 x 6 panel
// cells; a column 6 reads the next row's first entry, a row 6 past the
// table: quirks of the original).
std::int32_t GoodsChoiceAt(std::int32_t column, std::int32_t row) {
    const std::int32_t index = (column - 2) / 6 + (row - 58) / 6 * 6;
    return g_goodsChoiceGrid[index];
}

// The tile of the last area search: the original keeps it in its frame
// ([F+0x15c] / [F+0x160], FrameLocals::area_search_x/y) and reads it back
// when the search doesn't run.
struct SearchTile {
    std::uint32_t x;
    std::uint32_t y;
};

// 0x530984..0x530a3a: the area of the nearest tile around the building
// (world offsets up to distance 5) that belongs to one; without one, the
// last tile searched. With offsets[0].distance > 5 (never in a real game:
// offsets[0] is the centre) the tile of the previous search.
std::uint16_t NearestArea(Run& run, CGameData* world, std::int32_t number) {
    SearchTile tile{run.frame->area_search_x, run.frame->area_search_y};
    const MapOffset* offset = world->offsets;
    if (offset->distance <= kNearestAreaDistance) {
        const Building& building = BuildingAt(world, number);
        const std::uint32_t baseX = building.x;
        const std::uint32_t baseY = building.y;
        for (;; ++offset) {
            tile.x = static_cast<std::uint32_t>(offset->dx) + baseX;
            tile.y = static_cast<std::uint32_t>(offset->dy) + baseY;
            run.frame->area_search_x = tile.x;
            run.frame->area_search_y = tile.y;
            const std::uint32_t size = world->map_size;
            if (tile.x < size && tile.y < size && world->tiles[tile.x][tile.y].area != 0) {
                break;
            }
            if (offset[1].distance > kNearestAreaDistance) {
                break;
            }
        }
    }
    // The tile number as the original computes it (it wraps for a tile off the map).
    const auto index = static_cast<std::int32_t>(tile.x * static_cast<std::uint32_t>(layout::kMapRowTiles) + tile.y);
    return (&world->tiles[0][0] + index)->area;
}

// 0x530748..0x530ace: the storehouse's goods choice.
void GoodsChoicePage(Run& run) {
    CGameData* world = run.world();
    CLogicThread* thread = run.thread;
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    const std::int32_t number = Selected();
    if (OnDestroyButton(run, number)) {  // 0x530750
        if (run.Acting()) {
            Feedback(run, kFeedbackDestroy);
            SetPage(run, kPageDestroy);
        } else if (BuildingAt(world, number).buildup == 0) {
            thread->tooltip = Tooltip(0x58);
        }
    }
    // 0x5307c8: no good.
    if (In(column, 1, 6) && In(row, 23, 28) && Press(run, Tooltip(0x173), kFeedbackStorehouseGood)) {
        const std::int32_t building = Selected();
        std::uint8_t* command = Command(run, CommandId::SetStorehouseGoods, kSizeTwoDwords);
        command[4] = High(building);
        command[5] = Low(building);
        command[6] = LocalByte(world);
        command[7] = kNoStorehouseGood;
        Send(run, 2);
        world->ui_selection_mode = kMenuBuildingInfo;
        SetPage(run, kPageGoodsChoice);
    }
    // 0x530888: a good of the grid (no tooltips).
    if (!run.Acting() || !In(column, 2, 38) || !In(row, 58, 94)) {
        return;
    }
    const std::int32_t good = GoodsChoiceAt(column, row);
    if (good == 0) {
        return;
    }
    if ((CallStd<callee::kGoodAllowedForRace>(LocalRaceByte(world), good) & 0xff) == 0) {
        return;
    }
    Feedback(run, kFeedbackStorehouseGood);
    const std::int32_t building = Selected();
    std::uint8_t* command = Command(run, CommandId::SetStorehouseGoods, kSizeTwoDwords);
    command[4] = High(building);
    command[5] = Low(building);
    command[6] = LocalByte(world);
    command[7] = static_cast<std::uint8_t>(good);
    Send(run, 2);
    const std::uint16_t area = NearestArea(run, world, Selected());
    S3RE_CALL(kDebugLog, game::Hooked_DebugLog)(texts::kStorehousePriorityLog.c_str(), world->ui_2d2a4[0], thread->area_high,
                                       thread->area_low);
    // 0x530a50: the good goes up in the area's transport order.
    command = Command(run, CommandId::ChangeTransportOrder, kSizeThreeDwords);
    command[4] = static_cast<std::uint8_t>(good);
    command[5] = kTransportOrderRaise;
    command[6] = LocalByte(world);
    command[7] = static_cast<std::uint8_t>(area >> 8);
    command[8] = static_cast<std::uint8_t>(area);
    Send(run, 3);
    world->ui_selection_mode = kMenuBuildingInfo;
    SetPage(run, kPageGoodsChoice);
}

// ---------------------------------------------------------------- pages 4, 5

// SetTradeRoute(player, kind, building, line, amount) of the selected
// building; the amount is written only when given.
void SendTradeOrder(Run& run, std::uint8_t kind, std::int32_t amount) {
    CGameData* world = run.world();
    std::uint8_t* command = Command(run, CommandId::SetTradeRoute, kSizeThreeDwords);
    command[4] = LocalByte(world);
    command[5] = kind;
    const std::int32_t building = Selected();
    command[6] = High(building);
    command[7] = Low(building);
    command[8] = static_cast<std::uint8_t>(world->ui_2d2a4[kTradeLineField]);
    if (amount != kNoAmount) {
        command[9] = static_cast<std::uint8_t>(amount);
    }
    Send(run, 3);
    RefreshUi(run);
}

// 0x530ace..0x531427: the trade page of a harbour or marketplace.
void TradePage(Run& run) {
    CGameData* world = run.world();
    std::int32_t number = Selected();
    if (number == 0) {
        return;
    }
    {
        const Building& building = BuildingAt(world, number);
        if (!IsOneOf(building.art, {BuildingType::Marketplace, BuildingType::Harbour}) || building.buildup != 0) {
            return;
        }
    }
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (column <= 5 && In(row, 22, 27)) {  // 0x530b14: the trade mode
        if (Press(run, Tooltip(0x94))) {
            std::uint8_t* command = Command(run, CommandId::SetTradeRoute, kSizeThreeDwords);
            command[4] = LocalByte(world);
            const std::int32_t building = Selected();
            command[5] = kTradeKindMode;
            command[6] = High(building);
            command[7] = Low(building);
            auto mode = static_cast<std::uint8_t>((world->trades + BuildingAt(world, building).trade)->mode + 1);
            if (mode == kTradeModes) {
                mode = 0;
            }
            command[8] = mode;
            Send(run, 3);
            RefreshUi(run);
        }
        number = Selected();
    }
    if (OnDestroyButton(run, number)) {  // 0x530bf6
        if (Press(run, Tooltip(0x58), kFeedbackDestroy)) {
            SetPage(run, kPageDestroy);
        }
        number = Selected();
    }
    // 0x530c73: the route buttons (rows 29..32).
    struct RouteButton {
        std::int32_t left, right, page;
        std::uint32_t tooltip;
    };
    static constexpr RouteButton kMarketplaceButtons[] = {
        {4, 11, kPageRoute1, Tooltip(0x96)},
        {12, 19, kPageRoute1 + 2, Tooltip(0x97)},
        {20, 27, kPageRoute1 + 4, Tooltip(0x98)},
        {28, 35, kPageRoute1 + 6, Tooltip(0x99)},
    };
    static constexpr RouteButton kHarbourButtons[] = {
        {0, 7, kPageHarbourRoute, Tooltip(0x95)},
        {8, 15, kPageRoute1 + 1, Tooltip(0x96)},
        {16, 23, kPageRoute1 + 3, Tooltip(0x97)},
        {24, 31, kPageRoute1 + 5, Tooltip(0x98)},
        {32, 39, kPageRoute1 + 7, Tooltip(0x99)},
    };
    const std::uint8_t art = BuildingAt(world, number).art;
    const RouteButton* buttons = nullptr;
    std::int32_t buttonCount = 0;
    if (Is(art, BuildingType::Marketplace)) {
        buttons = kMarketplaceButtons;
        buttonCount = 4;
    } else if (Is(art, BuildingType::Harbour)) {
        buttons = kHarbourButtons;
        buttonCount = 5;
    }
    for (std::int32_t i = 0; i < buttonCount; ++i) {
        const RouteButton& button = buttons[i];
        if (In(column, button.left, button.right) && In(row, 29, 32) && Press(run, button.tooltip)) {
            SetPage(run, button.page);
        }
    }
    // 0x530f33: the goods grid, 6 x 6 lines of g_tradeMenuGoods.
    for (std::int32_t gridRow = 0; gridRow < 6; ++gridRow) {
        const std::int32_t bottom = 39 + 9 * gridRow;
        for (std::int32_t gridColumn = 0; gridColumn < 6; ++gridColumn) {
            const std::int32_t right = 7 + 6 * gridColumn;
            const std::int32_t line = gridRow * 6 + gridColumn;
            if (In(column, right - 5, right) && In(row, bottom - 5, bottom) && g_tradeMenuGoods[line] != -1 &&
                Press(run, Tooltip(0xa0))) {
                world->ui_2d2a4[kTradeLineField] = line;
                RefreshUi(run);
            }
        }
    }
    // 0x530fee: the order buttons of the chosen line (rows 88..93).
    struct OrderButton {
        std::int32_t left, right;
        std::uint8_t kind;
        std::int32_t amount;
        std::uint32_t tooltip;
    };
    static constexpr OrderButton kOrderButtons[] = {
        {1, 6, kTradeKindOrderAll, kNoAmount, Tooltip(0x9b)},
        {7, 12, kTradeKindOrderNone, kNoAmount, Tooltip(0x9a)},
        {15, 20, kTradeKindOrderMore, 8, Tooltip(0x9c)},
        {21, 26, kTradeKindOrderMore, 1, Tooltip(0x9d)},
        {27, 32, kTradeKindOrderLess, 1, Tooltip(0x9e)},
        {33, 38, kTradeKindOrderLess, 8, Tooltip(0x9f)},
    };
    for (const OrderButton& button : kOrderButtons) {
        if (In(column, button.left, button.right) && In(row, 88, 93) && Press(run, button.tooltip)) {
            SendTradeOrder(run, button.kind, button.amount);
        }
    }
}

// ---------------------------------------------------------------- pages 0, 3

// 0x531b1c: the text before the last military building's destroy page.
void ShowLastMilitaryBuildingText(Run& run) {
    char* buffer = run.frame->text;
    using TextFn = const char*(__fastcall*)(void* gfx, void* edx, std::uint32_t id, std::uint32_t variant);
    const char* format = S3RE_CALL_AS(callee::kTextAddress, CGraphicsData_TextAddress, TextFn)(
        g_gfxData.get(), nullptr, kTextLastMilitaryBuilding, kCurrentLanguage);
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, format);
    String text;
    CallOn<kStringFromCstr>(&text, U(buffer), kWholeString);
    WString wide;
    S3RE_CALL(kNarrowToWide, game::NarrowToWideString)(&wide, &text);
    ShowWideMessage(run, wide);
    CallOn<kStringDestroy>(&text);
}

// 0x531466..0x531bff: a finished tower or castle: the garrison buttons
// (ChangeGarrison ops 1..8) and the destroy button.
void GarrisonButtons(Run& run) {
    CGameData* world = run.world();
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    struct GarrisonButton {
        std::int32_t left, top;
        std::uint32_t feedback;
        std::uint8_t op;
        std::uint32_t tooltip;
    };
    static constexpr GarrisonButton kButtons[] = {
        {2, 74, kFeedbackGarrisonSpread, 1, Tooltip(0x71)},
        {12, 74, kFeedbackMore, 2, Tooltip(0x73)},
        {22, 74, kFeedbackMore, 3, Tooltip(0x75)},
        {32, 74, kFeedbackMore, 4, Tooltip(0x77)},
        {2, 86, kFeedbackFirstClass, 5, Tooltip(0x72)},
        {12, 86, kFeedbackLess, 6, Tooltip(0x74)},
        {22, 86, kFeedbackLess, 7, Tooltip(0x76)},
        {32, 86, kFeedbackLess, 8, Tooltip(0x78)},
    };
    constexpr std::int32_t kButtonSize = 5;  // 6 x 6 cells
    for (const GarrisonButton& button : kButtons) {
        if (!In(column, button.left, button.left + kButtonSize) || !In(row, button.top, button.top + kButtonSize)) {
            continue;
        }
        if (!run.Acting()) {
            if (OwnedByLocal(world, Selected())) {
                run.thread->tooltip = button.tooltip;
            }
            continue;
        }
        Feedback(run, button.feedback);
        const std::int32_t building = Selected();
        std::uint8_t* command = Command(run, CommandId::ChangeGarrison, kSizeTwoDwords);
        command[4] = High(building);
        command[5] = Low(building);
        command[6] = LocalByte(world);
        command[7] = button.op;
        Send(run, 2);
        RefreshUi(run);
    }
    if (!OnDestroyButton(run, Selected())) {  // 0x531ac3
        return;
    }
    if (!run.Acting()) {
        run.thread->tooltip = Tooltip(0x58);
        return;
    }
    // Per player; an owner >= 20 of a building with a (past the records)
    // active player is counted past the 20 entries (in the original into
    // the frame's chat line buffer [F+0x320]), so there is room for all.
    std::int32_t counts[kOwnerValues];
    CallThread<callee::kCountMilitaryBuildings>(run.thread, U(counts));
    if (counts[world->local_player] == 1) {
        ShowLastMilitaryBuildingText(run);
    }
    Feedback(run, kFeedbackDestroy);
    SetPage(run, kPageDestroy);
}

// The types with a working toggle (0x531c72).
bool HasWorkingToggle(std::uint8_t art) {
    using T = BuildingType;
    return IsOneOf(art, {T::Woodcutter, T::Stonecutter, T::Sawmill, T::Forester, T::CoalMine, T::GoldMine,
                         T::IronMine, T::GoldSmelter, T::IronSmelter, T::Toolsmith, T::Weaponsmith, T::Vineyard,
                         T::Mill, T::Bakery, T::Slaughterhouse, T::Distillery, T::PigFarm, T::Farm, T::Fishery,
                         T::SulfurMine, T::Waterworks, T::CatapultWorkshop, T::RiceFarm, T::GemMine, T::Brewery,
                         T::CharcoalBurner, T::PowderMaker, T::BallistaWorkshop, T::CannonWorkshop,
                         T::DonkeyFarm, T::Barracks, T::LargeGong, T::Apiary, T::Meadery, T::Laboratory,
                         T::AmazonSulfurMine});
}

// The types with a work area (0x5320ac).
bool HasWorkArea(std::uint8_t art) {
    using T = BuildingType;
    return IsOneOf(art, {T::Woodcutter, T::Waterworks, T::Vineyard, T::Fishery, T::RiceFarm, T::Farm,
                         T::Forester, T::Stonecutter, T::Apiary});
}

// 0x531c04..0x531fca: the working toggle and a site's priority (columns
// 1..6 / 8..13, rows 23..28), for a site or a building with a toggle.
void WorkingButtons(Run& run) {
    CGameData* world = run.world();
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    const bool onToggle = In(column, 1, 6) && In(row, 23, 28);
    const bool onPriority = In(column, 8, 13) && In(row, 23, 28);
    const std::int32_t number = Selected();
    const Building& selected = BuildingAt(world, number);
    const std::uint8_t buildup = selected.buildup;
    if (!(onToggle || onPriority) || number == 0 || !OwnedByLocal(world, number)) {
        return;
    }
    if (buildup == 0 && !HasWorkingToggle(selected.art)) {
        return;
    }
    if (onToggle) {  // 0x531d20: working on / off
        if (run.Acting()) {
            Feedback(run, (selected.request_flags & kRequestWorking) != 0 ? kFeedbackWorkingOff : kFeedbackWorkingOn);
            const std::int32_t building = Selected();
            std::uint8_t* command = Command(run, CommandId::SetBuildingWorking, kSizeTwoDwords);
            command[4] = High(building);
            command[5] = Low(building);
            command[6] = static_cast<std::uint8_t>(~BuildingAt(world, building).request_flags & kRequestWorking);
            command[7] = LocalByte(world);
            Send(run, 2);
            RefreshUi(run);
        } else {
            const bool working = (selected.request_flags & kRequestWorking) != 0;
            if (buildup == 0) {
                run.thread->tooltip = working ? Tooltip(0x55) : Tooltip(0x56);
            } else {
                run.thread->tooltip = working ? Tooltip(0x53) : Tooltip(0x54);
            }
        }
    }
    if (onPriority) {  // 0x531e28: a site's priority
        const Building& building = BuildingAt(world, Selected());
        if (!run.Acting()) {
            if (building.buildup != 0 && (building.request_flags & kRequestWorking) != 0) {
                run.thread->tooltip = Tooltip(0x63);
            }
            return;
        }
        if (building.buildup == 0) {
            return;
        }
        const std::uint8_t flags = building.request_flags;
        CommandId id;
        if ((flags & kRequestPriority) == 0) {
            if (LocalPlayer(world).settler_lists[kRequestCounterTotal] >= kMaxRequests ||
                (flags & kRequestWorking) == 0) {
                return;
            }
            Feedback(run, kFeedbackMore);
            id = CommandId::PrioritizeSite;
        } else {
            Feedback(run, kFeedbackLess);
            id = CommandId::UnprioritizeSite;
        }
        const std::int32_t site = Selected();
        std::uint8_t* command = Command(run, id, kSizeTwoDwords);
        command[4] = High(site);
        command[5] = Low(site);
        command[6] = BuildingAt(world, site).owner;
        Send(run, 2);
        RefreshUi(run);
    }
}

// 0x532059..0x532294: the work area button and the buttons of special
// buildings (columns 17..22, rows 23..28).
void SpecialButtons(Run& run) {
    CGameData* world = run.world();
    if (!In(run.column, 17, 22) || !In(run.row, 23, 28)) {
        return;
    }
    const std::int32_t number = Selected();
    if (number != 0 && OwnedByLocal(world, number) && HasWorkArea(BuildingAt(world, number).art) &&
        Press(run, Tooltip(0x59), kFeedbackWorkArea)) {
        CallThread<callee::kDrawWorkAreaOverlay>(run.thread, Selected());
        SetPage(run, kPageWorkArea);
    }
    const Building& building = BuildingAt(world, Selected());
    const std::uint8_t art = building.art;
    using T = BuildingType;
    if (building.buildup != 0) {
        if (Is(art, T::Storehouse) && Press(run, Tooltip(0x175))) {  // 0x53223c
            world->ui_selection_mode = kMenuBuildingInfo;
            SetPage(run, kPageGoodsChoice);
        }
        return;
    }
    if (Is(art, T::Barracks)) {  // 0x53214c: the soldiers' page
        if (Press(run, Tooltip(0x5c))) {
            world->ui_selection_mode = kMenuSettlers;
            world->ui_2d2a0 = kSettlerPageSoldiers;
            RefreshUi(run);
        }
    } else if (IsOneOf(art, {T::Toolsmith, T::Weaponsmith})) {  // 0x532204: the tools' page
        if (Press(run, Tooltip(0x52))) {
            world->ui_selection_mode = kMenuStatistics;
            world->ui_2d290[0] = kStatisticsPageTools;
            RefreshUi(run);
        }
    } else if (IsOneOf(art, {T::SmallResidence, T::MediumResidence, T::LargeResidence})) {  // 0x5321b6
        if (Press(run, Tooltip(0x5a))) {
            world->ui_selection_mode = kMenuSettlers;
            world->ui_2d2a0 = kSettlerPagePopulation;
            RefreshUi(run);
        }
    }
}

// The goods statistics of an input good (menu 2, page 3): its number
// (ui_2d2a4[2]) and six entries per race (ui_2d2a4[3..8]; probably the
// lines shown).
struct GoodsStatistics {
    std::int32_t number;
    std::int32_t entries[kRaces][kStatisticsEntries];
};
// clang-format off
constexpr GoodsStatistics kCoalStatistics = {1, {{1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 5, 6}, {1, 2, 3, 4, 0, 0}}};
constexpr GoodsStatistics kIronStatistics = {2, {{7, 8, 9, 10, 0, 0}, {7, 8, 9, 11, 0, 0}, {7, 8, 9, 12, 0, 0}, {7, 8, 9, 47, 0, 0}}};
constexpr GoodsStatistics kBoardStatistics = {3, {{13, 14, 15, 43, 0, 0}, {13, 14, 44, 0, 0, 0}, {13, 14, 45, 0, 0, 0}, {13, 14, 46, 0, 0, 0}}};
constexpr GoodsStatistics kMaterialStatistics = {4, {{16, 17, 0, 0, 0, 0}, {18, 19, 0, 0, 0, 0}, {20, 21, 0, 0, 0, 0}, {48, 49, 0, 0, 0, 0}}};
constexpr GoodsStatistics kGrainStatistics = {5, {{22, 23, 24, 0, 0, 0}, {22, 23, 24, 25, 0, 0}, {22, 23, 24, 0, 0, 0}, {22, 23, 24, 0, 0, 0}}};
constexpr GoodsStatistics kWaterStatistics = {6, {{26, 27, 28, 0, 0, 0}, {26, 27, 28, 29, 0, 0}, {26, 27, 28, 0, 0, 0}, {26, 27, 28, 50, 0, 0}}};
constexpr GoodsStatistics kBreadStatistics = {7, {{30, 31, 32, 0, 0, 0}, {30, 31, 32, 33, 0, 0}, {30, 31, 32, 34, 0, 0}, {30, 31, 32, 34, 33, 0}}};
constexpr GoodsStatistics kMeatStatistics = {8, {{35, 36, 37, 0, 0, 0}, {35, 36, 37, 38, 0, 0}, {35, 36, 37, 0, 0, 0}, {35, 36, 37, 38, 0, 0}}};
constexpr GoodsStatistics kFishStatistics = {9, {{39, 40, 41, 0, 0, 0}, {39, 40, 41, 42, 0, 0}, {39, 40, 41, 0, 0, 0}, {39, 40, 41, 42, 0, 0}}};
// clang-format on

// The building material of each race's statistics number 4 (0x532806).
constexpr Good kRaceMaterial[kRaces] = {Good::Stone, Good::Log, Good::Rice, Good::Honey};

// 0x5323a3..0x532f44: opens the goods statistics.
void OpenGoodsStatistics(Run& run, const GoodsStatistics& statistics) {
    CGameData* world = run.world();
    world->ui_selection_mode = kMenuStatistics;
    world->ui_2d290[0] = kStatisticsPageGoods;
    world->ui_2d2a4[kStatisticsNumberField] = statistics.number;
    Feedback(run);
    const std::int32_t race = LocalPlayer(world).race;
    if (race >= 0 && race < kRaces) {
        for (std::int32_t i = 0; i < kStatisticsEntries; ++i) {
            world->ui_2d2a4[kStatisticsEntriesField + i] = statistics.entries[race][i];
        }
    }
    RefreshUi(run);
    CallThread<callee::kClearSelection>(run.thread);
}

// 0x532294..0x532f49: a click on one of the four input goods (rows
// 82..87, the cells -3..+2 of its column); the last one hit counts.
void InputGoods(Run& run) {
    CGameData* world = run.world();
    const auto column = static_cast<std::uint32_t>(run.column);
    std::int32_t clicked = 0;
    for (std::int32_t i = 0; i < 4; ++i) {
        const std::int32_t good = g_panelInputGoods[i];
        if (good == 0) {
            continue;
        }
        const std::int32_t center = g_panelInputColumns[i];
        // Compared unsigned, as the original does.
        if (column >= static_cast<std::uint32_t>(center - 3) && column <= static_cast<std::uint32_t>(center + 2) &&
            In(run.row, 82, 87) && Selected() != 0 && run.Acting()) {
            clicked = good;
        }
    }
    if (clicked == 0) {
        return;
    }
    const std::int32_t race = LocalPlayer(world).race;
    if (clicked == static_cast<std::int32_t>(Good::Coal)) {
        OpenGoodsStatistics(run, kCoalStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Iron)) {
        OpenGoodsStatistics(run, kIronStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Board)) {
        OpenGoodsStatistics(run, kBoardStatistics);
    } else if (race >= 0 && race < kRaces && clicked == static_cast<std::int32_t>(kRaceMaterial[race])) {
        OpenGoodsStatistics(run, kMaterialStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Grain)) {
        OpenGoodsStatistics(run, kGrainStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Water)) {
        OpenGoodsStatistics(run, kWaterStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Bread)) {
        OpenGoodsStatistics(run, kBreadStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Meat)) {
        OpenGoodsStatistics(run, kMeatStatistics);
    } else if (clicked == static_cast<std::int32_t>(Good::Fish)) {
        OpenGoodsStatistics(run, kFishStatistics);
    }
}

// 0x53142c..0x532f49: pages 0 and 3, the building itself.
void BuildingPage(Run& run) {
    CGameData* world = run.world();
    const Building& building = BuildingAt(world, Selected());
    if (building.buildup == 0 &&
        IsOneOf(building.art, {BuildingType::SmallTower, BuildingType::LargeTower, BuildingType::Castle})) {
        GarrisonButtons(run);
        return;
    }
    WorkingButtons(run);
    // 0x531fca: the destroy button.
    const std::int32_t number = Selected();
    if (OnDestroyButton(run, number)) {
        if (run.Acting()) {
            Feedback(run, kFeedbackDestroy);
            SetPage(run, kPageDestroy);
        } else {
            run.thread->tooltip = BuildingAt(world, number).buildup == 0 ? Tooltip(0x58) : Tooltip(0x57);
        }
    }
    SpecialButtons(run);
    InputGoods(run);
}

}  // namespace

void BuildingInfoClick(Run& run) {
    CGameData* world = run.world();
    if (world->ui_selection_mode != kMenuBuildingInfo) {
        return;
    }
    switch (world->ui_special_menu) {
    case kPageBuilding:
    case kPageBuildingToo: BuildingPage(run); break;
    case kPageDestroy: DestroyConfirmPage(run); break;
    case kPageTrade:
    case kPageTradeToo: TradePage(run); break;
    case kPageWorkshop: WorkshopPage(run); break;
    case kPageShipyard: ShipyardPage(run); break;
    case kPageGoodsChoice: GoodsChoicePage(run); break;
    default: break;  // 2, 6..13, 16, 17: no buttons
    }
}

}  // namespace s3re::game::events
