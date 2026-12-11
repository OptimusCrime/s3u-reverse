#pragma once

// Constant tables and constants in S3.EXE's data (.rdata, and .data values
// the code never writes). One typed declaration per table, the only place
// its address appears (game/global_access.h); re/globals.csv records them.
// The original reads them at their addresses, so our replacements do too
// (the values are not copied into our code).
//
// Where the original indexes a table past what looks like its end (no range
// checks), the declared bound is not a limit: indexing works by the same
// address arithmetic. A bound of [] means the size is not known.

#include "game/global_access.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

// Per notification type (g_notificationKinds).
struct NotificationKind {
    std::int32_t list;     // 0x00 1..4 (0 for unused types)
    std::int32_t level;    // 0x04 shown if level >= 9 - setting
    std::int32_t icon;     // 0x08 graphics id (0x800c1...), probably the icon
    std::int32_t repeat;   // 0x0c repeat-timer start value
    std::uint32_t radius;  // 0x10 0 = no repeat timer
};
static_assert(sizeof(NotificationKind) == 20);

// The wanted amounts of the shipyard's inputs while it builds a ship
// (g_shipyardInputs); the original reads the low byte of each.
struct ShipyardInputs {
    std::int32_t first;   // +0x0 Building byte 0x1a
    std::int32_t second;  // +0x4 Building byte 0x1b
    std::int32_t third;   // +0x8 Building byte 0x1c
    std::int32_t unkc;
};
static_assert(sizeof(ShipyardInputs) == 0x10);

// A place on a ship (g_ferrySeats, g_cargoPlaces): pixel offset and the
// drawing order it is matched by.
struct ShipPlace {
    std::int32_t dx;
    std::int32_t dy;
    std::uint32_t order;
};
static_assert(sizeof(ShipPlace) == 12);

// Pixel offset of a soldier's place in a tower (g_towerSlotOffsets).
struct TowerSlotOffset {
    std::int32_t x;
    std::int32_t y;
    std::int32_t unk8;
};
static_assert(sizeof(TowerSlotOffset) == 12);

// DirectX::DSErrorText (0x5c1c10): the DirectSound result codes and their
// names ("DS_OK", "DSERR_ALLOCATED", ...), 16 pairs.
struct DSErrorName {
    std::uint32_t code;  // 0x00 HRESULT
    const char* text;    // 0x04
};
static_assert(sizeof(DSErrorName) == 8);
inline constexpr GameGlobal<const DSErrorName[16]> g_dsErrorNames{0x7a0b80};

// CDrawer::SetMouseCursor (0x42cb60): per mouse cursor id (0..8) the
// resource id posted to the game window (message 0x802) when Windows draws
// the cursor. A cursor that is not listed reads the dword after the table.
struct CursorResource {
    std::int32_t cursor;     // 0x00 the cursor id
    std::uint32_t resource;  // 0x04 0x73, 0x70, 0x71, 0x8d, 0x89, 0x8a, 0x8b, 0x8c, 0x88
};
static_assert(sizeof(CursorResource) == 8);
constexpr std::size_t kCursorResourceCount = 9;
inline constexpr GameGlobal<const CursorResource[kCursorResourceCount]> g_cursorResources{0x656a58};
// Menus::priv::CDrawer::SetCursor (0x4986b0): the menus' copy of the same
// table (same contents; the dword after it is 0x70001).
inline constexpr GameGlobal<const CursorResource[kCursorResourceCount]> g_menuCursorResources{0x6577ac};

#pragma pack(pop)

// ------------------------------------------------------------ map and movement
// Pathing cost per terrain type (signed).
inline constexpr GameGlobal<const std::int8_t[256]> g_terrainCost{0x65857c};
// x and y steps of the six directions.
inline constexpr GameGlobal<const std::int32_t[6]> g_directionDx{0x65867c};
inline constexpr GameGlobal<const std::int32_t[6]> g_directionDy{0x658694};
// Per direction four values used to split a turn into two axes
// (pathing.cpp, AngleSetup), and the two axes.
inline constexpr GameGlobal<const std::int32_t[6][4]> g_pathSplitTable{0x6586ac};
inline constexpr GameGlobal<const std::int32_t[6][4]> g_pathAxisTable{0x65870c};
// Walking time added per terrain type.
inline constexpr GameGlobal<const std::uint8_t[256]> g_terrainSpeed{0x658c1c};

// ------------------------------------------------------------ settler types
// Per settler type (0x30 types): its class (0 = civilian; 9 and 1 are
// builders and diggers, 3 carriers...), the pathing turn cost, the start
// health and the walking speed (the original reads its low byte).
inline constexpr GameGlobal<const std::int32_t[0x30]> g_settlerTypeClass{0x658f64};
inline constexpr GameGlobal<const std::int32_t[0x30]> g_settlerTypeTurnCost{0x659024};
inline constexpr GameGlobal<const std::int32_t[0x30]> g_settlerTypeStartHealth{0x6590e4};
inline constexpr GameGlobal<const std::int32_t[0x30]> g_settlerTypeSpeed{0x6591a4};
// Animation ids per (kind * 4 + race).
inline constexpr GameGlobal<const std::uint32_t[]> g_settlerAnimations{0x6a8060};

// ------------------------------------------------------------ races
// Per race the eight spells it can cast.
inline constexpr GameGlobal<const std::uint32_t[][8]> g_raceSpells{0x658d64};
// Per spell (the numbers of g_raceSpells) the value a player's spell_mana
// slot starts with (CGameData::InitAfterMapLoad 0x4fd020; probably the
// spell's mana cost): 15, 10, 20, 4, 12, ...
inline constexpr GameGlobal<const std::uint32_t[]> g_spellInitialMana{0x658e64};
// Per spell (the numbers of g_raceSpells) the range in tiles around the
// priest (ExecuteCommands 0x15: TileDistance - 2 must be below it).
inline constexpr GameGlobal<const std::uint32_t[]> g_spellCastRange{0x658de4};
// Per race the number of settlers a ship carries.
inline constexpr GameGlobal<const std::int32_t[4]> g_raceShipCapacity{0x659644};
// Per race the length of the shooting animation (the original reads the
// low word).
inline constexpr GameGlobal<const std::int32_t[4]> g_raceShotTime{0x659dc0};
// Per race (28, 32, 36, 17): ExecuteCommands' MoveUnits stores its low word
// in path_cache[5] of a catapult sent to attack (mode 5, after the 0xfffd
// marker in path_cache[4]); meaning to be named.
inline constexpr GameGlobal<const std::int32_t[4]> g_raceAttackValue659db0{0x659db0};

// ------------------------------------------------------------ buildings
// Building layouts: per (race * 57 + type) 2400 bytes of uint32 lists
// (footprint, land, levelling tiles...), each ended by a marker.
inline constexpr GameGlobal<const std::uint32_t[][600]> g_buildingLayouts{0x6aa170};
// Per building type its three input goods.
inline constexpr GameGlobal<const std::int32_t[][3]> g_buildingInputGoods{0x6a6824};
// Per ((race * 57 + type) * 3 + input) the pile offset (dx, dy).
inline constexpr GameGlobal<const std::int32_t[][2]> g_buildingInputOffsets{0x6a6ad0};
// Per race six pile offsets (dx, dy) of the storehouses 0x22 and 0x21.
inline constexpr GameGlobal<const std::int32_t[4][6][2]> g_storePileOffsets22{0x6594a4};
inline constexpr GameGlobal<const std::int32_t[4][6][2]> g_storePileOffsets21{0x659564};
// Offset (dx, dy) from the building to the centre of its seven extra tiles,
// for the types 0x1f, 0x2f, 0x30 and 0x32.
inline constexpr GameGlobal<const std::int32_t[4][2]> g_extraTilesCentre{0x659624};
// Hit points of the military buildings 0xf, 0x10, 0x12.
inline constexpr GameGlobal<const std::int32_t[3]> g_militaryHitPoints{0x659664};
// Shipyard inputs per ship (state & 0xf): [ship][0] for the states
// 0x30..0x33, [ship][1] for 0x40..0x43.
inline constexpr GameGlobal<const ShipyardInputs[4][2]> g_shipyardInputs{0x659670};
// Per tower slot index the pixel offset of the soldier.
inline constexpr GameGlobal<const TowerSlotOffset[]> g_towerSlotOffsets{0x659738};
// The goods type of each line of the trade menu (ExecuteCommands 0x12,
// kinds 8..11: the orders of a harbour or marketplace; 34 entries).
inline constexpr GameGlobal<const std::int32_t[]> g_tradeMenuGoods{0x659414};
// The building type whose goods a consumer type wants (UpdateEconomy).
inline constexpr GameGlobal<const std::uint32_t[]> g_consumerBuildingType{0x659264};
// Single constants in .data: the output good of building type 0xb (11),
// mana per offering (1), the residence capacity unit (10) and the smith's
// full input amount (8).
inline constexpr GameGlobal<const std::int32_t> g_goodType0B{0x730ef0};
inline constexpr GameGlobal<const std::uint32_t> g_manaPerOffering{0x730ef4};
inline constexpr GameGlobal<const std::int8_t> g_residenceUnit{0x730f00};
inline constexpr GameGlobal<const std::uint32_t> g_smithInputFull{0x730f04};

// The axis scales of the statistics chart (CGameData::BuildStatisticsChart
// 0x4ff550): 14 entries of five 16.16 values (times 100: the top of the
// axis and four grid lines, 100/20/40/60/80 .. 10000/2000/../8000). The
// first that fits the chart is chosen; past the last one the function reads
// the 20 bytes after the table (the CGameData vtable's RTTI pointer and
// first slots), as the original does.
inline constexpr GameGlobal<const std::int32_t[14][5]> g_chartAxisScales{0x658afc};
// UpdateSettlers: two int32 tables of four values each (0x46, 0x46, 0x46,
// 0x46 and 0x54, 0x54, 0x60, 0x54 in the image), read per race; meaning
// still to be named (settler_jobs_food.cpp).
inline constexpr GameGlobal<const std::int32_t[8]> g_table658adc{0x658adc};
// UpdateSettlers: per race (3, 4, 2, 3 in the image), compared in the ship
// jobs (settler_jobs_special.cpp); meaning still to be named.
inline constexpr GameGlobal<const std::int32_t[4]> g_table659654{0x659654};
// int32 per index (20 in every entry of the image); ExecuteCommands
// (0x5389f4) and campaign mission 51 of CheckGameEnd (entry 0) pass entry + 1
// as the second value of the second effect record (AddTimer);
// meaning still to be named.
inline constexpr GameGlobal<const std::int32_t[]> g_table658ee4{0x658ee4};

// ------------------------------------------------------------ effects and spells
// Per variant 0..3 the x and y offsets of MapEffects_Spawn_544dc0.
inline constexpr GameGlobal<const std::uint32_t[4]> g_spawnOffsetsX{0x65a19c};
inline constexpr GameGlobal<const std::uint32_t[4]> g_spawnOffsetsY{0x65a1ac};
// Flight-time factors of projectiles (sqrt(distance) * factor).
inline constexpr GameGlobal<const double> g_flightFactor05{0x65a1c0};
inline constexpr GameGlobal<const double> g_flightFactor2{0x65a1c8};
inline constexpr GameGlobal<const double> g_flightFactor0{0x65a1d0};
// Per spell 0..31 the number of ring offsets (world+0x110a588) its area
// covers (200, 200, 200, 200, 500, 0, 127, ...; TreeCurse 1000), and at 32
// that of the burning tree's terrain transform (7). Read again every loop
// step by the original (the array is not const in its source).
inline constexpr GameGlobal<const std::int32_t[]> g_spellRingCounts{0x65a1d8};
// Per transform kind 0..32 the side of TransformTerrainAround's grid (32
// for spells 0..3 and the burning tree).
inline constexpr GameGlobal<const std::int32_t[]> g_spellGridSides{0x65a25c};
// Per spell (0..31) the most objects (settlers, goods) it affects
// ("iEventMaxObjects" in the DebugLog texts).
inline constexpr GameGlobal<const std::int32_t[32]> g_spellMaxObjects{0x65a2e0};
// Per soldier spell (SpellMarkSoldiers 0x549f40, index 0..5 for spells 10,
// 12, 17, 16, 24, 25) the ticks until its settler flag is taken back
// (375, 375, 375, 375, 188, 375).
inline constexpr GameGlobal<const std::int32_t[6]> g_soldierSpellTicks{0x65a364};
// SpellGodlyGoods (0x5499b0): per race 8 goods (race * 8 + k), their
// cumulative chances out of 65536 and their largest amounts.
inline constexpr GameGlobal<const std::int32_t[32]> g_godlyGoods{0x65a37c};
inline constexpr GameGlobal<const std::int32_t[32]> g_godlyGoodsChance{0x65a3fc};
inline constexpr GameGlobal<const std::int32_t[32]> g_godlyGoodsMaxAmount{0x65a47c};
// SpellConvertGoods (0x549bd0): per race the good taken (iron, fish, stone,
// gold) and the good dropped instead (gold, meat, iron, stone).
inline constexpr GameGlobal<const std::int32_t[4]> g_convertGoodsFrom{0x65a4fc};
inline constexpr GameGlobal<const std::int32_t[4]> g_convertGoodsTo{0x65a50c};
// Per notification type.
inline constexpr GameGlobal<const NotificationKind[]> g_notificationKinds{0x659dd0};

// ------------------------------------------------------------ computer players
// Default per-candidate value (AI_RecordBestCandidate).
inline constexpr GameGlobal<const std::uint16_t[]> g_aiCandidateDefaults{0x7329d0};
// The agent kinds a computer player makes, in order (0..10, ends at 0xffff;
// CComputerPlayer::Init 0x550a30).
inline constexpr GameGlobal<const std::uint16_t[]> g_aiAgentKinds{0x7312b0};
// Per building type: the minimum distance a computer player keeps between
// two buildings of that type (0 = none; woodcutter 4, mines 8, fields 24;
// HOUSE_GROUND_REQUEST_NOTE::CheckSite 0x5760d0).
inline constexpr GameGlobal<const std::uint16_t[]> g_aiSameTypeDistance{0x731a88};
// Per building type (58 words, 0 for type 0 and past the last): the cap
// and the step by which CComputerPlayer::RaiseBuildPriorities (0x551b10)
// raises a non-zero build priority (AiPlayerData::best[type].score).
inline constexpr GameGlobal<const std::uint16_t[58]> g_aiBuildPriorityCaps{0x7328e8};
inline constexpr GameGlobal<const std::uint16_t[58]> g_aiBuildPrioritySteps{0x73295c};
// The T_ECONOMY_AGENT's population stages (EconomyAgent::population):
// stage s while population < stages[s + 1] (0, 40, 100, 500, 2000).
inline constexpr GameGlobal<const std::uint16_t[5]> g_aiPopulationStages{0x65a85c};
// Per population stage 0..3 the weapon shares (Area::settings_extra, sword /
// bow / spear, G) the economy agent moves an area towards
// (T_ECONOMY_AGENT::AdjustSoldierShares 0x56a840): {10,35,30} {25,30,25}
// {35,25,20} {45,20,15}.
inline constexpr GameGlobal<const std::uint8_t[4][3]> g_aiWeaponShares{0x65a87c};
// Carriers wanted at the start of each population stage (0, 20, 50, 200,
// 500; the residences condition 0x568890); the static initializers derive
// g_aiResidenceSlopes from them and the stages.
inline constexpr GameGlobal<const std::uint16_t[5]> g_aiWantedCarriers{0x65a868};
// Buildings wanted at the start of each population stage (0x5696d0 gold
// mines 0, 2, 3, 5, 7; 0x5691b0 weaponsmiths 0, 1, 2, 3, 4); the static
// initializers derive the per-stage slopes (g_aiWantedGoldMineSlopes,
// g_aiWantedWeaponsmithSlopes) from them and the stages.
inline constexpr GameGlobal<const std::uint8_t[5]> g_aiWantedGoldMines{0x65a8c8};
inline constexpr GameGlobal<const std::uint8_t[5]> g_aiWantedWeaponsmiths{0x65a8d2};
// Per race (0..3) and population stage, what the woodcutter and
// stonecutter conditions (0x567e00, 0x568420) want at the start of the
// stage: wood in stock (logs + boards), woodcutters, stones in stock,
// stonecutters. The stonecutters' table is the one at 0x65a8c8
// (g_aiWantedGoldMines is its Roman row, g_aiWantedWeaponsmiths its Asian
// row; those conditions use just that row). Index race * 5 + stage, not
// range-checked.
inline constexpr GameGlobal<const std::uint8_t[4][5]> g_aiWantedWoodStock{0x65a88c};
inline constexpr GameGlobal<const std::uint8_t[4][5]> g_aiWantedWoodcutters{0x65a8a0};
inline constexpr GameGlobal<const std::uint8_t[4][5]> g_aiWantedStoneStock{0x65a8b4};
// The default slope of those conditions for a race above 3 (0.0f).
inline constexpr GameGlobal<const float> g_aiDefaultSlope{0x65a57c};

// The animation ids of the draw data's cell objects (CDrawer::QueueCellObject
// 0x4d5a50; also read by 0x4d1690 / 0x4d1945): 8 per object type, 4 shadow
// animations and then 4 sprite animations, each chosen by Render::Entry204
// of the owner (probably the race). Indexed with 32-bit arithmetic.
inline constexpr GameGlobal<const std::uint32_t[8]> g_cellObjectAnimations{0x6a36b8};

// Landscape objects of the draw cells (CDrawer::QueueLandscapeObject
// 0x4d3050): {sprite, shadow} animation ids of the trees (objects
// 0x44..0x51; the original indexes 0x6a33f0 + object * 8) and of the eight
// tree kinds of objects 0x80..0xe7 (index object & 7; the eighth pair is 0).
inline constexpr GameGlobal<const std::uint32_t[14][2]> g_treeAnimations{0x6a3610};
inline constexpr GameGlobal<const std::uint32_t[8][2]> g_growingTreeAnimations{0x6a3680};
// Sprite animation ids of objects 0xf7..0xfd (the original indexes
// 0x6a3218 + object * 4).
inline constexpr GameGlobal<const std::uint32_t[7]> g_objectF7Animations{0x6a35f4};
// Animation ids per slot and race (4 per slot: the settler GFX groups 13,
// 23, 33, 43 of the four races), chosen by Render::Entry204 of the owner.
// Slots 12..14: a marker's shadow / colour layer / sprite (object 0xff),
// 15..17 the same for 0xfe; other slots: the selection sprites of
// QueueLandscapeObject, settlers (0x4c85a0), buildings (0x4a9960).
inline constexpr GameGlobal<const std::uint32_t[][4]> g_raceAnimations{0x6a3b38};

// Ships (CDrawer::QueueSettler 0x4c85a0): the places of a ferry's
// passengers (per race, ship direction, seat from the last of
// g_raceShipCapacity's seats; `order` 1..10 the ones behind the hull,
// 0x81.. the ones in front) and of a trade ship's cargo piles (per race and
// direction, 4 places, g_table659654 of them used).
inline constexpr GameGlobal<const ShipPlace[]> g_ferrySeats{0x6a0a5c};
inline constexpr GameGlobal<const ShipPlace[]> g_cargoPlaces{0x6a05dc};
// The g_raceAnimations slot of a ferry passenger per settler type (0: not
// drawn; +1 colour layer, +2 sprite).
inline constexpr GameGlobal<const std::uint32_t[48]> g_ferryPassengerSlots{0x6a051c};
// The animation of a trade ship's cargo pile per good and race
// ([good][race]; the rows are 8 dwords, the second half unused here).
inline constexpr GameGlobal<const std::uint32_t[][8]> g_cargoAnimations{0x6a36c8};

// Buildings of the draw cells (CDrawer::QueueBuilding 0x4a9960):
// the worker animation's position {dx, dy} per race + type * 4;
inline constexpr GameGlobal<const std::int32_t[][2]> g_buildingWorkOffsets{0x6a159c};
// the extra workers {dx, dy, frame} per race, 36 entries (types 0xf from 0,
// 0x10 from 12, 0x12 from 24);
inline constexpr GameGlobal<const std::int32_t[4][36][3]> g_buildingWorkerSprites{0x6596f0};
// smoke puff positions {dx, dy} per race of types 0xf (3), 0x10 (6), 0x12 (10);
inline constexpr GameGlobal<const std::int32_t[4][3][2]> g_smokePositionsSmall{0x658834};
inline constexpr GameGlobal<const std::int32_t[4][6][2]> g_smokePositionsMedium{0x658894};
inline constexpr GameGlobal<const std::int32_t[4][10][2]> g_smokePositionsLarge{0x658954};
// sequence animation positions {dx, dy} per race of types 0x17 (5) and 0x31 (3);
inline constexpr GameGlobal<const std::int32_t[4][5][2]> g_buildingSequencePositions17{0x6a1cbc};
inline constexpr GameGlobal<const std::int32_t[4][3][2]> g_buildingSequencePositions31{0x6a1d5c};
// the extra sprite's position {dx, dy, ...} (24 bytes) per type + race * 57.
inline constexpr GameGlobal<const std::int32_t[][6]> g_buildingExtraSpritePositions{0x6a1dbc};

// ------------------------------------------------------------ library data
// std::string::npos of S3.EXE's statically linked library (read at run
// time, like the original).
inline constexpr GameGlobal<const volatile std::uint32_t> g_stringNpos{0x655390};
// The shared empty buffer of S3.EXE's std::string (a zero byte).
inline constexpr GameGlobal<char[1]> g_stringNullBuffer{0x6553a0};
// Lobby::CLMMessageBlock's resend delays (ms) by the number of resends so
// far (0x6017c0; 750, 1500, 3000, 5000, 5000).
// Lobby::priv::CPlayerProtocol's idle steps (ms since the last block
// received; Update 0x6049c0 moves to the next on reaching one, and the
// last (0) times the connection out): 750, 2000, 5000, 15000, 30000,
// 60000, 0.
inline constexpr GameGlobal<const std::int32_t[7]> g_protocolIdleSteps{0x65d47c};
inline constexpr GameGlobal<const std::int32_t[5]> g_messageResendDelays{0x65d498};
// The same for std::wstring (16-bit characters): the shared empty buffer
// (a zero word; its "count byte" 0x655dc7 is read and can be incremented
// by assign) and npos.
inline constexpr GameGlobal<std::uint16_t[1]> g_wstringNullBuffer{0x655dc8};
// The message texts' rects in cells (CDrawer::RenderMessageTexts 0x4d82b0):
// left, top, right, bottom; tops and bottoms count from the display's
// bottom edge. The header {50, -10, 195, -5}; the first line {50, -21, 195,
// -15}, each further line 6 cells higher.
inline constexpr GameGlobal<const std::int32_t[4]> g_messageHeaderCells{0x658ab8};
inline constexpr GameGlobal<const std::int32_t[4]> g_messageLineCells{0x658ac8};
inline constexpr GameGlobal<const volatile std::uint32_t> g_wstringNpos{0x655dcc};
// The wait times (ms) of Win32::GetTimeout 0x60df50 and DirectX::GetTimeout
// 0x5b8c10: per kind {normal, with -debug} (INFINITE = 0xffffffff).
inline constexpr GameGlobal<const std::uint32_t[2][2]> g_win32Timeouts{0x7a42b4};
inline constexpr GameGlobal<const std::uint32_t[2][2]> g_directXTimeouts{0x79e6f0};
// GUID_NULL (16 zero bytes).
inline constexpr GameGlobal<const std::uint32_t[4]> g_guidNull{0x65c0b8};
// The 16-bit span functions by brightness (SelectBrightnessSpans 0x5fb4c0):
// 32 shade spans (index brightness >> 3; level i scales a pixel by about
// (i + 1) / 32, level 0 writes black) and 8 masked "dissolve" spans (index
// brightness >> 5). Addresses of the functions in S3.EXE.
inline constexpr GameGlobal<const std::uint32_t[32]> g_shadeSpans{0x7a2bd8};
inline constexpr GameGlobal<const std::uint32_t[8]> g_maskedSpans{0x7a2c58};
// The dither masks of the masked spans: 8 rows of 16 bytes (non-zero = draw),
// row maskStart + row for the dissolving top rows of a sprite (gfx_rle.cpp).
inline constexpr GameGlobal<const std::uint8_t[8][16]> g_ditherMasks{0x7a2b58};

// The GFX group names CGraphicsData::Open (0x5f6fd0) builds its file names
// from ("61", "60", "48", ... "01", "00": the 45 groups that exist, from the
// highest down, 4 bytes apart; re/graphics_formats.md).
inline constexpr std::size_t kGfxGroupNameCount = 45;
inline constexpr GameGlobal<const char[kGfxGroupNameCount][4]> g_gfxGroupNames{0x7a2dbc};

// CSoundData::Open (0x5fe760): the primary buffer's WAVEFORMATEX per sound
// format (Open's last argument 1, 2, 4 -> entry 0, 1, 2; 0x18 bytes apart):
// PCM stereo 16-bit at 22050, 22050 and 11025 Hz.
inline constexpr GameGlobal<const std::uint8_t[3][0x18]> g_primaryFormats{0x7a2fb8};

// ---- wip/ddraw-render: COM identifiers DirectX::CDirectDraw uses
// (GUIDs in .rdata, 16 bytes each).
inline constexpr GameGlobal<const std::uint8_t[16]> g_clsidDirectDraw{0x65a908};       // CLSID_DirectDraw
// ddraw-r13: the DirectPlay GUIDs of CDirectPlay::DPConnect / DPLConnect (framework/directx_play.cpp).
inline constexpr GameGlobal<const std::uint8_t[16]> g_iidDirectPlay4A{0x65b4c8};       // IID_IDirectPlay4A
inline constexpr GameGlobal<const std::uint8_t[16]> g_clsidDirectPlay{0x65b4d8};       // CLSID_DirectPlay
inline constexpr GameGlobal<const std::uint8_t[16]> g_iidDirectPlayLobby3A{0x65b568};  // IID_IDirectPlayLobby3A
inline constexpr GameGlobal<const std::uint8_t[16]> g_clsidDirectPlayLobby{0x65b598};  // CLSID_DirectPlayLobby
inline constexpr GameGlobal<const std::uint8_t[16]> g_iidDirectDraw2{0x65a938};        // IID_IDirectDraw2
inline constexpr GameGlobal<const std::uint8_t[16]> g_iidDirectDrawSurface3{0x65a978};  // IID_IDirectDrawSurface3
// wip/console-r9: GUID_SysMouse (GameConfig::DetectDirectX creates the DirectInput mouse with it).
inline constexpr GameGlobal<const std::uint8_t[16]> g_guidSysMouse{0x65b388};
// ---- wip/settings-load (session 58)
// A 16-bit text Dirk::CPlayer::SetType 0x49f360 and AttachNetPlayer
// 0x49f190 reset the setup's 16-bit string +0x28 to (zero in the image;
// written elsewhere: 0x419065, 0x48d7a0 and the lobby).
inline constexpr GameGlobal<const std::uint16_t[1]> g_setupWideText{0x7a8248};
// wip/ui-gdi batch: the serial number check digit (GameConfig::SerialCheckDigit
// 0x411fd0, a Verhoeff-like scheme over 12 positions). The tables are read
// as one dword array each; the original indexes the position table with the
// digit's character code ('0' = 48), so it reads past it into the tables
// after it (deliberately reproduced).
inline constexpr GameGlobal<const std::int32_t> g_serialMultiply{0x65545c};    // 8 x 10 (a dihedral group table)
inline constexpr GameGlobal<const std::int32_t> g_serialPermute{0x655554};     // 12 x 10, indexed (pos % 12) * 10 + char
inline constexpr GameGlobal<const std::int32_t> g_serialInverse{0x6555ec};     // 10
inline constexpr GameGlobal<const std::int32_t> g_serialFinal{0x6557f4};       // indexed (pos % 12) * 10 + value
// The three blacklisted serial numbers GameConfig::IsValidSerial 0x411d10
// rejects (pointers to texts; their contents are not quoted here).
inline constexpr GameGlobal<const char* const[3]> g_serialBlacklist{0x697108};

// wip/images-r4 batch: libpng 1.0.2 / zlib 1.1.3 constants (src/s3re/thirdparty/).
inline constexpr GameGlobal<const std::uint32_t[256]> g_zlibCrcTable{0x65c1c4};  // zlib's crc_table (crc32 0x5aa130)
inline constexpr GameGlobal<const char[16]> g_pngHexDigits{0x65c1b4};           // "0123456789ABCDEF" (png_format_buffer)
inline constexpr GameGlobal<const std::uint8_t[8]> g_pngSignature{0x7335e0};     // 89 50 4e 47 0d 0a 1a 0a (png_sig_cmp)
inline constexpr GameGlobal<const std::uint8_t[256]> g_pngOneBppSwap{0x733884};  // png_do_packswap: bit order reversed
inline constexpr GameGlobal<const std::uint32_t[9]> g_pngGammaShift{0x733b84};  // png_gamma_shift 0x10..0xff0 (png_build_gamma_table)
inline constexpr GameGlobal<const std::uint8_t[256]> g_pngTwoBppSwap{0x733984};  // 2-bit pixels reversed
inline constexpr GameGlobal<const std::uint8_t[256]> g_pngFourBppSwap{0x733a84}; // nibbles swapped
inline constexpr GameGlobal<const std::uint32_t> g_zlibFixedBl{0x7348e0};         // 9 (inffixed.h fixed_bl)
inline constexpr GameGlobal<const std::uint32_t> g_zlibFixedBd{0x7348e4};         // 5 (fixed_bd)
inline constexpr GameGlobal<const std::uint8_t[0x1000]> g_zlibFixedTl{0x7348e8};  // fixed_tl: 512 inflate_huft
inline constexpr GameGlobal<const std::uint8_t[0x100]> g_zlibFixedTd{0x7358e8};   // fixed_td: 32 inflate_huft
// png-r6 batch: zlib 1.1.3's inflate tables (thirdparty/zlib_inflate.cpp).
inline constexpr GameGlobal<const std::uint32_t[17]> g_zlibInflateMask{0x735ad8};  // infutil.c inflate_mask: (1 << n) - 1
inline constexpr GameGlobal<const std::uint32_t[19]> g_zlibBorder{0x65c614};       // infblock.c border: order of the bit length codes
inline constexpr GameGlobal<const std::uint32_t[31]> g_zlibCplens{0x65c690};       // inftrees.c cplens: length bases
inline constexpr GameGlobal<const std::uint32_t[31]> g_zlibCplext{0x65c70c};       // cplext: length extra bits (112 = invalid)
inline constexpr GameGlobal<const std::uint32_t[30]> g_zlibCpdist{0x65c788};       // cpdist: distance bases
inline constexpr GameGlobal<const std::uint32_t[30]> g_zlibCpdext{0x65c800};       // cpdext: distance extra bits
// png-r6 batch: libpng 1.0.2's interlace tables and chunk names (thirdparty/png_rutil_rows.cpp).
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassStart{0x733670};   // png_pass_start: first column of each pass
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassInc{0x73368c};     // png_pass_inc: column step
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassYstart{0x7336a8};  // png_pass_ystart: first row
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassYinc{0x7336c4};    // png_pass_yinc: row step
inline constexpr GameGlobal<const std::uint8_t[5]> g_pngIdat{0x7335f0};        // png_IDAT: "IDAT"
inline constexpr GameGlobal<const float> g_pngGammaScale{0x65c5c8};       // 1e-5f (png_handle_gAMA)
// libs-r7 batch: the chunk names as png_read_info / png_read_end compare them (a dword each,
// 8 bytes apart; png_IDAT is g_pngIdat above), the interlace masks of png_read_row.
inline constexpr GameGlobal<const std::uint32_t> g_pngIhdrName{0x7335e8};  // "IHDR"
inline constexpr GameGlobal<const std::uint32_t> g_pngIendName{0x7335f8};  // "IEND"
inline constexpr GameGlobal<const std::uint32_t> g_pngPlteName{0x733600};  // "PLTE"
inline constexpr GameGlobal<const std::uint32_t> g_pngBkgdName{0x733608};  // "bKGD"
inline constexpr GameGlobal<const std::uint32_t> g_pngChrmName{0x733610};  // "cHRM"
inline constexpr GameGlobal<const std::uint32_t> g_pngGamaName{0x733618};  // "gAMA"
inline constexpr GameGlobal<const std::uint32_t> g_pngHistName{0x733620};  // "hIST"
inline constexpr GameGlobal<const std::uint32_t> g_pngOffsName{0x733628};  // "oFFs"
inline constexpr GameGlobal<const std::uint32_t> g_pngPcalName{0x733630};  // "pCAL"
inline constexpr GameGlobal<const std::uint32_t> g_pngPhysName{0x733638};  // "pHYs"
inline constexpr GameGlobal<const std::uint32_t> g_pngSbitName{0x733640};  // "sBIT"
inline constexpr GameGlobal<const std::uint32_t> g_pngSrgbName{0x733648};  // "sRGB"
inline constexpr GameGlobal<const std::uint32_t> g_pngTextName{0x733650};  // "tEXt"
inline constexpr GameGlobal<const std::uint32_t> g_pngTimeName{0x733658};  // "tIME"
inline constexpr GameGlobal<const std::uint32_t> g_pngTrnsName{0x733660};  // "tRNS"
inline constexpr GameGlobal<const std::uint32_t> g_pngZtxtName{0x733668};  // "zTXt"
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassMask{0x7336e0};     // png_pass_mask: the pixels a pass fills
inline constexpr GameGlobal<const std::int32_t[7]> g_pngPassDspMask{0x7336fc};  // png_pass_dsp_mask: for the "rectangle" display
// wip/logic-r4: the CD music (CLogicThread::PlayNextMusicTrack 0x53f5f0).
// Four playlists per CD version (one per race; the Amazons' CD has four
// tracks per list, the others three), and the playlist lengths
// [version][list]. Indexed as the original does (playlist * stride +
// track, no range checks), so declared as single dwords.
inline constexpr GameGlobal<const std::int32_t> g_musicTracksOriginal{0x730ac0};  // [4][3]
inline constexpr GameGlobal<const std::int32_t> g_musicTracksAmazons{0x730af0};   // [4][4] (the mission CD)
inline constexpr GameGlobal<const std::int32_t> g_musicTracksGold1{0x730b30};     // [4][3]
inline constexpr GameGlobal<const std::int32_t> g_musicTracksGold2{0x730b60};     // [4][3]
inline constexpr GameGlobal<const std::int32_t> g_musicListLengths{0x730b90};     // [4][4]: ORG, AMZ, Gold 1, Gold 2

// The side panel (CDrawer::DrawPanel 0x4b4d00, panel_drawer*.cpp).
// The GUI images of the 6 x 6 goods grid (statistics and trade pages), by
// grid slot - 1; -1 = an empty slot. The panel also reads the dword before
// it for slot 0 (0x6a5714, the last entry of another table).
inline constexpr GameGlobal<const std::uint32_t[36]> g_goodsGridImages{0x6a5718};
// The grid slot (1..36) of each good, by good - 1 (the original reads
// 0x658a93 + good, signed bytes).
inline constexpr GameGlobal<const std::int8_t[]> g_goodsGridSlot{0x658a94};
// A GUI image per good number (0 for none, -1 for no picture).
inline constexpr GameGlobal<const std::uint32_t[]> g_goodImages{0x6a331c};
// The positions {column, row} (cells, read as 16 bits) of 30 goods on the
// statistics page of the goods' distribution (menu 2, page 4).
inline constexpr GameGlobal<const std::int32_t[30][2]> g_goodsMapPositions{0x6a33b4};
// Per race nine more GUI images of goods (the building menu's inputs):
// [race][0..8] for the goods 5, 8, 15, 32, 30, 31, 35, 33, 34.
inline constexpr GameGlobal<const std::uint32_t[4][9]> g_raceGoodImages{0x6a34a4};
// Per kind and race a GUI image of settlers and soldiers (12 kinds).
inline constexpr GameGlobal<const std::uint32_t[12][4]> g_raceSettlerImages{0x6a3534};
// Per race the animation of the soldiers' ranks (menu 5).
inline constexpr GameGlobal<const std::uint32_t[4]> g_raceRankAnimations{0x6a5448};
// The text id of each building type's name.
inline constexpr GameGlobal<const std::uint32_t[]> g_buildingNameTexts{0x6a00a8};
// Per building type up to four goods its panel shows (0 = none; probably
// the goods it takes in).
inline constexpr GameGlobal<const std::int32_t[][4]> g_buildingPanelGoods{0x6a018c};

// wip/logic-r8: the tutorial's steps (CLogicThread::AdvanceTutorialStep
// 0x53f950): {step, next step, message kind (253 / 254), text id}; the
// search for the current step has no end marker.
struct TutorialStep {
    std::int32_t step;
    std::int32_t next;
    std::int32_t kind;
    std::uint32_t text;
};
static_assert(sizeof(TutorialStep) == 16);
inline constexpr GameGlobal<const TutorialStep[]> g_tutorialSteps{0x72faf0};

// wip/events-r8 batch: CLogicThread::ProcessEvents (logic/events/).
// --- events-r8 frame ---
// (end of the part)
//
// --- events-r8 part A (build menu, settler menus) ---
// The goods of the settler menu's history chart grid (page 4), indexed by
// world chart_selection (1 + cell; index 0 is 0); signed bytes. The
// grid's seventh column/row indexes read on past the 34 goods. Passed as
// the "type" of GoodAllowedForRace 0x4ffd60 (so its types are
// goods). ProcessEvents 0x52e155.
inline constexpr GameGlobal<const std::int8_t[]> g_chartGoods{0x65a117};
// (end of the part)
//
// --- events-r8 part B (statistics) ---
// (end of the part)
//
// --- events-r8 part C (building info) ---
// The goods of the storehouse's goods choice (menu 4 page 18), 6 x 6 cells
// row by row (ProcessEvents 0x5308e6; the same goods as g_tradeMenuGoods).
inline constexpr GameGlobal<const std::int8_t[]> g_goodsChoiceGrid{0x65a118};
// (end of the part)
//
// --- events-r8 part D (message menus, players, soldiers) ---
// (end of the part)
//
// --- events-r8 end ---

// wip/drawer-r9: DirectX::CDirectInputException::ErrorCodeToString
// (0x5b98e0): the DirectInput result codes and their names ("DI_OK",
// "DIERR_INPUTLOST", ...), 42 pairs (0x79e788..0x79e8d8); the first match
// counts (several names share a code).
inline constexpr GameGlobal<const DSErrorName[42]> g_diErrorNames{0x79e788};
// DirectX::CDirectPlayException::ErrorCodeToString (0x5c0430): the DirectPlay
// result codes and names ("DP_OK", "DPERR_*"), 46 pairs (0x7a03b0..0x7a0520).
inline constexpr GameGlobal<const DSErrorName[46]> g_dpErrorNames{0x7a03b0};
// DirectX::CDirectDrawException::ErrorCodeToString (0x5be800): the
// DirectDraw result codes and names ("DD_OK", "DDERR_*"), 96 pairs
// (0x79f498..0x79f798).
inline constexpr GameGlobal<const DSErrorName[96]> g_ddErrorNames{0x79f498};
// DirectX::CDIMouse::Initialize (0x5ba230): DirectInput's GUID_SysMouse and
// the mouse data format c_dfDIMouse (a DIDATAFORMAT, 24 bytes; dwSize 0x18
// first), both statically linked from dinput.lib.
// (GUID_SysMouse: g_guidSysMouse above.)
inline constexpr GameGlobal<const std::uint32_t[6]> g_mouseDataFormat{0x62ef60};
// Its seven DIOBJECTDATAFORMATs (GUID pointer, offset, type, flags: X, Y,
// Z axes, four buttons), right before it in S3.EXE's code section (dinput.lib
// data); the host keeps both when it fills the code with int 3.
inline constexpr GameGlobal<const std::uint32_t[7][4]> g_mouseObjectFormats{0x62eef0};
// --- logic-r9 ---
// CLogicThread::PrepareDrawData (0x51f110). The goods of the side panel
// in its order (36 signed bytes; the last two 0): menus 2 and 3 show the
// player's goods, the area's settings and GoodAllowedForRace per
// entry; entry chart_selection - 1 is the chart's good.
inline constexpr GameGlobal<const std::int8_t[]> g_panelGoods{0x658d1c};
// Per good its position in g_panelGoods + 1 (signed bytes; starts at
// g_panelGoods' last entry): the storehouse's chosen good (menu 4, 18).
inline constexpr GameGlobal<const std::int8_t[]> g_panelGoodsPosition{0x658d3f};
// Per building type a graphics id (0x80000 + n, probably its icon):
// menu 2 page 3 shows the six chosen consumers' (g_consumerBuildingType).
inline constexpr GameGlobal<const std::uint32_t[]> g_buildingTypeIcon{0x659330};
// (end of logic-r9)

// libs-r12: the printf engine's __lookuptable (msvc6/crt_output.cpp): for
// ' '..'x' the character class in the low nibble; the entry at
// class * 8 + state has the next state in the high nibble.
inline constexpr GameGlobal<const std::uint8_t[89]> g_outputLookupTable{0x65df18};
// r18-part5: CTCPConnectionShortcut's address elements (dplay.h GUIDs).
inline constexpr GameGlobal<const std::uint32_t[4]> g_dpaidServiceProvider{0x65b5f8};  // DPAID_ServiceProvider
inline constexpr GameGlobal<const std::uint32_t[4]> g_dpaidINet{0x65b658};             // DPAID_INet
inline constexpr GameGlobal<const std::uint32_t[4]> g_dpspGuidTcpip{0x65b4f8};         // DPSPGUID_TCPIP
// r18-part4: CCampaignEndDialog's constructor (0x476d60): the full-screen
// picture per campaign (indexed by its argument / 8; -1: none).
inline constexpr GameGlobal<const std::uint32_t[8]> g_campaignEndPictures{0x657a30};
// The text ids of the random-map dialog's third combo (CMapSelectDialog +0x17c0:
// 0x90090..0x90093; read by the constructor 0x47fea0).
// r20-part4: CCampaignDialog's constructor (0x478b90): per campaign mission
// (0..71) the text id of its briefing (the upper text view; 0x70000 + n)
// and of its second text (the lower text view; 0x70048 + n; 71 entries, the
// 72nd read is g_campaignEndPictures[0]), and the briefing audio file
// ("S3\Mis_V\R\srgs01.wav", ...; "" for missions 24..47).
inline constexpr GameGlobal<const std::uint32_t[72]> g_missionBriefingTexts{0x6577f4};
inline constexpr GameGlobal<const std::uint32_t[71]> g_missionSecondTexts{0x657914};
inline constexpr GameGlobal<const char* const[72]> g_missionBriefingAudio{0x69d8c8};
// b3-part8: CCampaignDialog::OnStartMission (0x479a30): per campaign mission
// (0..71) its map file ("S3\Mis_M\R\r1.map" ... "S3Qota\Mis_M\G\g12.map"),
// appended to GameConfig::PathString of the mission's CD.
inline constexpr GameGlobal<const char* const[72]> g_missionMapNames{0x69d7a8};
// r20-part4: the campaign videos of CDrawThread::OnGameEnded 0x496190: after
// every second mission of the first group (mission m + 1 even: entry m / 2
// - 1; "02_03_01.dat" ...), and of the Amazons campaign (entries 1..6 after
// the missions 51, 56, 60, 63, 68, 72; "1.dat" ...; entry 0 "0.dat" unused).
inline constexpr GameGlobal<const char* const[12]> g_campaignVideos{0x69d9e8};
inline constexpr GameGlobal<const char* const[7]> g_amazonsCampaignVideos{0x69da18};
// r19-part3: the known maps of the map checksum check 0x45dff0 (Dirk\mainwindow.cpp):
// {name pattern ("Multi\*" or a map file), checksum, kind (0: a folder
// pattern with '*', 1: one map)}, 78 entries.
struct KnownMapEntry {
    const char* name;
    std::uint32_t checksum;
    std::uint32_t kind;
};
static_assert(sizeof(KnownMapEntry) == 12, "12-byte entries");
inline constexpr std::size_t kKnownMapCount = (0x69af50 - 0x69aba8) / 12;
inline constexpr GameGlobal<const KnownMapEntry[kKnownMapCount]> g_knownMaps{0x69aba8};
// The text ids of the random map symmetries (0x90090..0x90093), indexed by
// GameSettings::RandomMapSymmetry (CGameLaunchDialog::OnIdle 0x48e180).
inline constexpr GameGlobal<const std::uint32_t[4]> g_randomMapSymmetryTexts{0x657a58};

// wip/host-crt: constant tables of the MSVC 6 C runtime (msvc6/host_crt_*.cpp).
// _dosmaperr 0x6254ba: Win32 error -> errno, 45 entries.
struct CrtOsErrorEntry {
    std::uint32_t osError;
    std::int32_t errnoValue;
};
static_assert(sizeof(CrtOsErrorEntry) == 8);
inline constexpr GameGlobal<const CrtOsErrorEntry[45]> g_crtOsErrors{0x7a5e08};
// _NMSG_WRITE 0x62a103: the runtime error texts ("R6025\r\n- pure virtual
// function call\r\n", ...), 18 entries.
struct CrtRuntimeErrorText {
    std::int32_t code;
    const char* text;
};
static_assert(sizeof(CrtRuntimeErrorText) == 8);
inline constexpr GameGlobal<const CrtRuntimeErrorText[18]> g_crtRuntimeErrorTexts{0x7a6b70};
// _setmbcp 0x625ed2: the code pages with built-in multi-byte ranges (932,
// 936, 949, 950, 1361): __mbulinfo, then four zero-terminated lists of
// [first, last] ranges whose bytes get g_crtMbRangeFlags[list].
struct CrtMbCodePage {
    std::uint32_t codePage;
    std::uint32_t ulInfo[3];
    std::uint8_t ranges[4][8];
};
static_assert(sizeof(CrtMbCodePage) == 0x30);
inline constexpr GameGlobal<const CrtMbCodePage[5]> g_crtMbCodePages{0x7a6248};
inline constexpr GameGlobal<const std::uint8_t[4]> g_crtMbRangeFlags{0x7a6240};
// _ctype: the C locale's character classes (entry 0 for EOF); _pctype and
// _pwctype point at entry 1 in the C locale.
inline constexpr GameGlobal<const std::uint16_t[257]> g_crtCtypeC{0x7a5f88};
// _XcptActTab: the exception-to-signal table every thread's data points at
// (_initptd 0x622927 stores its address at +0x50).
inline constexpr GameGlobal<const std::uint8_t[0x78]> g_crtExceptionActions{0x7a6ae8};
// asctime 0x61f455: "SunMonTueWedThuFriSat" and "JanFeb...Dec".
inline constexpr GameGlobal<const char[21]> g_crtDayAbbreviations{0x65dfb0};
inline constexpr GameGlobal<const char[36]> g_crtMonthAbbreviations{0x65dfc8};
}  // namespace s3re::game
