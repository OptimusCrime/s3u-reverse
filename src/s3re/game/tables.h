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

#include "game/graphics/span_types.h"
#include "game/global_access.h"

#include <cstddef>
#include <cstdint>

// The SDK's GUID and DIDATAFORMAT (complete in game/framework/direct_input.h;
// the struct tags of <guiddef.h> and <dinput.h>).
struct _GUID;
struct _DIDATAFORMAT;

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
S3RE_CONSTANT(g_dsErrorNames, 0x7a0b80, const DSErrorName[16]);

// CDrawer::SetMouseCursor (0x42cb60): per mouse cursor id (0..8) the
// resource id posted to the game window (message 0x802) when Windows draws
// the cursor. A cursor that is not listed reads the dword after the table.
struct CursorResource {
    std::int32_t cursor;     // 0x00 the cursor id
    std::uint32_t resource;  // 0x04 0x73, 0x70, 0x71, 0x8d, 0x89, 0x8a, 0x8b, 0x8c, 0x88
};
static_assert(sizeof(CursorResource) == 8);
constexpr std::size_t kCursorResourceCount = 9;
S3RE_CONSTANT(g_cursorResources, 0x656a58, const CursorResource[kCursorResourceCount]);
// Menus::priv::CDrawer::SetCursor (0x4986b0): the menus' copy of the same
// table (same contents; the dword after it is 0x70001).
S3RE_CONSTANT(g_menuCursorResources, 0x6577ac, const CursorResource[kCursorResourceCount]);

#pragma pack(pop)

// ------------------------------------------------------------ map and movement
// Pathing cost per terrain type (signed).
S3RE_CONSTANT(g_terrainCost, 0x65857c, const std::int8_t[256]);
// x and y steps of the six directions.
S3RE_CONSTANT(g_directionDx, 0x65867c, const std::int32_t[6]);
S3RE_CONSTANT(g_directionDy, 0x658694, const std::int32_t[6]);
// Per direction four values used to split a turn into two axes
// (pathing.cpp, AngleSetup), and the two axes.
S3RE_CONSTANT(g_pathSplitTable, 0x6586ac, const std::int32_t[6][4]);
S3RE_CONSTANT(g_pathAxisTable, 0x65870c, const std::int32_t[6][4]);
// Walking time added per terrain type.
S3RE_CONSTANT(g_terrainSpeed, 0x658c1c, const std::uint8_t[256]);

// ------------------------------------------------------------ settler types
// Per settler type (0x30 types): its class (0 = civilian; 9 and 1 are
// builders and diggers, 3 carriers...), the pathing turn cost, the start
// health and the walking speed (the original reads its low byte).
S3RE_CONSTANT(g_settlerTypeClass, 0x658f64, const std::int32_t[0x30]);
S3RE_CONSTANT(g_settlerTypeTurnCost, 0x659024, const std::int32_t[0x30]);
S3RE_CONSTANT(g_settlerTypeStartHealth, 0x6590e4, const std::int32_t[0x30]);
S3RE_CONSTANT(g_settlerTypeSpeed, 0x6591a4, const std::int32_t[0x30]);
// Animation ids per (kind * 4 + race).
S3RE_CONSTANT(g_settlerAnimations, 0x6a8060, const std::uint32_t[]);

// ------------------------------------------------------------ races
// Per race the eight spells it can cast.
S3RE_CONSTANT(g_raceSpells, 0x658d64, const std::uint32_t[][8]);
// Per spell (the numbers of g_raceSpells) the value a player's spell_mana
// slot starts with (CGameData::InitAfterMapLoad 0x4fd020; probably the
// spell's mana cost): 15, 10, 20, 4, 12, ...
S3RE_CONSTANT(g_spellInitialMana, 0x658e64, const std::uint32_t[]);
// Per spell (the numbers of g_raceSpells) the range in tiles around the
// priest (ExecuteCommands 0x15: TileDistance - 2 must be below it).
S3RE_CONSTANT(g_spellCastRange, 0x658de4, const std::uint32_t[]);
// Per race the number of settlers a ship carries.
S3RE_CONSTANT(g_raceShipCapacity, 0x659644, const std::int32_t[4]);
// Per race the length of the shooting animation (the original reads the
// low word).
S3RE_CONSTANT(g_raceShotTime, 0x659dc0, const std::int32_t[4]);
// Per race (28, 32, 36, 17): ExecuteCommands' MoveUnits stores its low word
// in path_cache[5] of a catapult sent to attack (mode 5, after the 0xfffd
// marker in path_cache[4]); meaning to be named.
S3RE_CONSTANT(g_raceAttackValue659db0, 0x659db0, const std::int32_t[4]);

// ------------------------------------------------------------ buildings
// Building layouts: per (race * 57 + type) 2400 bytes of uint32 lists
// (footprint, land, levelling tiles...), each ended by a marker.
S3RE_CONSTANT(g_buildingLayouts, 0x6aa170, const std::uint32_t[][600]);
// Per building type its three input goods.
S3RE_CONSTANT(g_buildingInputGoods, 0x6a6824, const std::int32_t[][3]);
// Per ((race * 57 + type) * 3 + input) the pile offset (dx, dy).
S3RE_CONSTANT(g_buildingInputOffsets, 0x6a6ad0, const std::int32_t[][2]);
// Per race six pile offsets (dx, dy) of the storehouses 0x22 and 0x21.
S3RE_CONSTANT(g_storePileOffsets22, 0x6594a4, const std::int32_t[4][6][2]);
S3RE_CONSTANT(g_storePileOffsets21, 0x659564, const std::int32_t[4][6][2]);
// Offset (dx, dy) from the building to the centre of its seven extra tiles,
// for the types 0x1f, 0x2f, 0x30 and 0x32.
S3RE_CONSTANT(g_extraTilesCentre, 0x659624, const std::int32_t[4][2]);
// Hit points of the military buildings 0xf, 0x10, 0x12.
S3RE_CONSTANT(g_militaryHitPoints, 0x659664, const std::int32_t[3]);
// Shipyard inputs per ship (state & 0xf): [ship][0] for the states
// 0x30..0x33, [ship][1] for 0x40..0x43.
S3RE_CONSTANT(g_shipyardInputs, 0x659670, const ShipyardInputs[4][2]);
// Per tower slot index the pixel offset of the soldier.
S3RE_CONSTANT(g_towerSlotOffsets, 0x659738, const TowerSlotOffset[]);
// The goods type of each line of the trade menu (ExecuteCommands 0x12,
// kinds 8..11: the orders of a harbour or marketplace; 34 entries).
S3RE_CONSTANT(g_tradeMenuGoods, 0x659414, const std::int32_t[]);
// The building type whose goods a consumer type wants (UpdateEconomy).
S3RE_CONSTANT(g_consumerBuildingType, 0x659264, const std::uint32_t[]);
// Single constants in .data: the output good of building type 0xb (11),
// mana per offering (1), the residence capacity unit (10) and the smith's
// full input amount (8).
S3RE_CONSTANT(g_goodType0B, 0x730ef0, const std::int32_t);
S3RE_CONSTANT(g_manaPerOffering, 0x730ef4, const std::uint32_t);
S3RE_CONSTANT(g_residenceUnit, 0x730f00, const std::int8_t);
S3RE_CONSTANT(g_smithInputFull, 0x730f04, const std::uint32_t);

// The axis scales of the statistics chart (CGameData::BuildStatisticsChart
// 0x4ff550): 14 entries of five 16.16 values (times 100: the top of the
// axis and four grid lines, 100/20/40/60/80 .. 10000/2000/../8000). The
// first that fits the chart is chosen; past the last one the function reads
// the 20 bytes after the table (the CGameData vtable's RTTI pointer and
// first slots), as the original does.
S3RE_CONSTANT(g_chartAxisScales, 0x658afc, const std::int32_t[14][5]);
// UpdateSettlers: two int32 tables of four values each (0x46, 0x46, 0x46,
// 0x46 and 0x54, 0x54, 0x60, 0x54 in the image), read per race; meaning
// still to be named (settler_jobs_food.cpp).
S3RE_CONSTANT(g_table658adc, 0x658adc, const std::int32_t[8]);
// UpdateSettlers: per race (3, 4, 2, 3 in the image), compared in the ship
// jobs (settler_jobs_special.cpp); meaning still to be named.
S3RE_CONSTANT(g_table659654, 0x659654, const std::int32_t[4]);
// int32 per index (20 in every entry of the image); ExecuteCommands
// (0x5389f4) and campaign mission 51 of CheckGameEnd (entry 0) pass entry + 1
// as the second value of the second effect record (AddTimer);
// meaning still to be named.
S3RE_CONSTANT(g_table658ee4, 0x658ee4, const std::int32_t[]);

// ------------------------------------------------------------ effects and spells
// Per variant 0..3 the x and y offsets of MapEffects_Spawn_544dc0.
S3RE_CONSTANT(g_spawnOffsetsX, 0x65a19c, const std::uint32_t[4]);
S3RE_CONSTANT(g_spawnOffsetsY, 0x65a1ac, const std::uint32_t[4]);
// Flight-time factors of projectiles (sqrt(distance) * factor).
S3RE_CONSTANT(g_flightFactor05, 0x65a1c0, const double);
S3RE_CONSTANT(g_flightFactor2, 0x65a1c8, const double);
S3RE_CONSTANT(g_flightFactor0, 0x65a1d0, const double);
// Per spell 0..31 the number of ring offsets (world+0x110a588) its area
// covers (200, 200, 200, 200, 500, 0, 127, ...; TreeCurse 1000), and at 32
// that of the burning tree's terrain transform (7). Read again every loop
// step by the original (the array is not const in its source).
S3RE_CONSTANT(g_spellRingCounts, 0x65a1d8, const std::int32_t[]);
// Per transform kind 0..32 the side of TransformTerrainAround's grid (32
// for spells 0..3 and the burning tree).
S3RE_CONSTANT(g_spellGridSides, 0x65a25c, const std::int32_t[]);
// Per spell (0..31) the most objects (settlers, goods) it affects
// ("iEventMaxObjects" in the DebugLog texts).
S3RE_CONSTANT(g_spellMaxObjects, 0x65a2e0, const std::int32_t[32]);
// Per soldier spell (SpellMarkSoldiers 0x549f40, index 0..5 for spells 10,
// 12, 17, 16, 24, 25) the ticks until its settler flag is taken back
// (375, 375, 375, 375, 188, 375).
S3RE_CONSTANT(g_soldierSpellTicks, 0x65a364, const std::int32_t[6]);
// SpellGodlyGoods (0x5499b0): per race 8 goods (race * 8 + k), their
// cumulative chances out of 65536 and their largest amounts.
S3RE_CONSTANT(g_godlyGoods, 0x65a37c, const std::int32_t[32]);
S3RE_CONSTANT(g_godlyGoodsChance, 0x65a3fc, const std::int32_t[32]);
S3RE_CONSTANT(g_godlyGoodsMaxAmount, 0x65a47c, const std::int32_t[32]);
// SpellConvertGoods (0x549bd0): per race the good taken (iron, fish, stone,
// gold) and the good dropped instead (gold, meat, iron, stone).
S3RE_CONSTANT(g_convertGoodsFrom, 0x65a4fc, const std::int32_t[4]);
S3RE_CONSTANT(g_convertGoodsTo, 0x65a50c, const std::int32_t[4]);
// Per notification type.
S3RE_CONSTANT(g_notificationKinds, 0x659dd0, const NotificationKind[]);

// ------------------------------------------------------------ computer players
// Default per-candidate value (AI_RecordBestCandidate).
S3RE_CONSTANT(g_aiCandidateDefaults, 0x7329d0, const std::uint16_t[]);
// The agent kinds a computer player makes, in order (0..10, ends at 0xffff;
// CComputerPlayer::Init 0x550a30).
S3RE_CONSTANT(g_aiAgentKinds, 0x7312b0, const std::uint16_t[]);
// Per building type: the minimum distance a computer player keeps between
// two buildings of that type (0 = none; woodcutter 4, mines 8, fields 24;
// HOUSE_GROUND_REQUEST_NOTE::CheckSite 0x5760d0).
S3RE_CONSTANT(g_aiSameTypeDistance, 0x731a88, const std::uint16_t[]);
// Per building type (58 words, 0 for type 0 and past the last): the cap
// and the step by which CComputerPlayer::RaiseBuildPriorities (0x551b10)
// raises a non-zero build priority (AiPlayerData::best[type].score).
S3RE_CONSTANT(g_aiBuildPriorityCaps, 0x7328e8, const std::uint16_t[58]);
S3RE_CONSTANT(g_aiBuildPrioritySteps, 0x73295c, const std::uint16_t[58]);
// The T_ECONOMY_AGENT's population stages (EconomyAgent::population):
// stage s while population < stages[s + 1] (0, 40, 100, 500, 2000).
S3RE_CONSTANT(g_aiPopulationStages, 0x65a85c, const std::uint16_t[5]);
// Per population stage 0..3 the weapon shares (Area::settings_extra, sword /
// bow / spear, G) the economy agent moves an area towards
// (T_ECONOMY_AGENT::AdjustSoldierShares 0x56a840): {10,35,30} {25,30,25}
// {35,25,20} {45,20,15}.
S3RE_CONSTANT(g_aiWeaponShares, 0x65a87c, const std::uint8_t[4][3]);
// Carriers wanted at the start of each population stage (0, 20, 50, 200,
// 500; the residences condition 0x568890); the static initializers derive
// g_aiResidenceSlopes from them and the stages.
S3RE_CONSTANT(g_aiWantedCarriers, 0x65a868, const std::uint16_t[5]);
// Buildings wanted at the start of each population stage (0x5696d0 gold
// mines 0, 2, 3, 5, 7; 0x5691b0 weaponsmiths 0, 1, 2, 3, 4); the static
// initializers derive the per-stage slopes (g_aiWantedGoldMineSlopes,
// g_aiWantedWeaponsmithSlopes) from them and the stages.
// (They are the Roman and the Asian row of the stonecutters' table below.)
S3RE_CONSTANT(g_aiWantedStonecutters, 0x65a8c8, const std::uint8_t[4][5]);
S3RE_GLOBAL_PART(g_aiWantedGoldMines, 0x65a8c8, g_aiWantedStonecutters, const std::uint8_t[5]);
S3RE_GLOBAL_PART(g_aiWantedWeaponsmiths, 0x65a8d2, g_aiWantedStonecutters, const std::uint8_t[5]);
// Per race (0..3) and population stage, what the woodcutter and
// stonecutter conditions (0x567e00, 0x568420) want at the start of the
// stage: wood in stock (logs + boards), woodcutters, stones in stock,
// stonecutters. The stonecutters' table is the one at 0x65a8c8
// (g_aiWantedGoldMines is its Roman row, g_aiWantedWeaponsmiths its Asian
// row; those conditions use just that row). Index race * 5 + stage, not
// range-checked.
S3RE_CONSTANT(g_aiWantedWoodStock, 0x65a88c, const std::uint8_t[4][5]);
S3RE_CONSTANT(g_aiWantedWoodcutters, 0x65a8a0, const std::uint8_t[4][5]);
S3RE_CONSTANT(g_aiWantedStoneStock, 0x65a8b4, const std::uint8_t[4][5]);
// The default slope of those conditions for a race above 3 (0.0f).
S3RE_CONSTANT(g_aiDefaultSlope, 0x65a57c, const float);

// The animation ids of the draw data's cell objects (CDrawer::QueueCellObject
// 0x4d5a50; also read by 0x4d1690 / 0x4d1945): 8 per object type, 4 shadow
// animations and then 4 sprite animations, each chosen by Render::Entry204
// of the owner (probably the race). Indexed with 32-bit arithmetic.
// (g_cargoAnimations is its rows from the third on.)
S3RE_CONSTANT(g_cellObjectAnimations, 0x6a36b8, const std::uint32_t[]);

// Landscape objects of the draw cells (CDrawer::QueueLandscapeObject
// 0x4d3050): {sprite, shadow} animation ids of the trees (objects
// 0x44..0x51; the original indexes 0x6a33f0 + object * 8) and of the eight
// tree kinds of objects 0x80..0xe7 (index object & 7; the eighth pair is 0).
S3RE_CONSTANT(g_treeAnimations, 0x6a3610, const std::uint32_t[14][2]);
S3RE_CONSTANT(g_growingTreeAnimations, 0x6a3680, const std::uint32_t[8][2]);
// Sprite animation ids of objects 0xf7..0xfd (the original indexes
// 0x6a3218 + object * 4).
S3RE_CONSTANT(g_objectF7Animations, 0x6a35f4, const std::uint32_t[7]);
// Animation ids per slot and race (4 per slot: the settler GFX groups 13,
// 23, 33, 43 of the four races), chosen by Render::Entry204 of the owner.
// Slots 12..14: a marker's shadow / colour layer / sprite (object 0xff),
// 15..17 the same for 0xfe; other slots: the selection sprites of
// QueueLandscapeObject, settlers (0x4c85a0), buildings (0x4a9960).
S3RE_CONSTANT(g_raceAnimations, 0x6a3b38, const std::uint32_t[][4]);

// Ships (CDrawer::QueueSettler 0x4c85a0): the places of a ferry's
// passengers (per race, ship direction, seat from the last of
// g_raceShipCapacity's seats; `order` 1..10 the ones behind the hull,
// 0x81.. the ones in front) and of a trade ship's cargo piles (per race and
// direction, 4 places, g_table659654 of them used).
S3RE_CONSTANT(g_ferrySeats, 0x6a0a5c, const ShipPlace[]);
S3RE_CONSTANT(g_cargoPlaces, 0x6a05dc, const ShipPlace[]);
// The g_raceAnimations slot of a ferry passenger per settler type (0: not
// drawn; +1 colour layer, +2 sprite).
S3RE_CONSTANT(g_ferryPassengerSlots, 0x6a051c, const std::uint32_t[48]);
// The animation of a trade ship's cargo pile per good and race
// ([good][race]; the rows are 8 dwords, the second half unused here).
S3RE_GLOBAL_PART(g_cargoAnimations, 0x6a36c8, g_cellObjectAnimations, const std::uint32_t[][8]);

// Buildings of the draw cells (CDrawer::QueueBuilding 0x4a9960):
// the worker animation's position {dx, dy} per race + type * 4;
S3RE_CONSTANT(g_buildingWorkOffsets, 0x6a159c, const std::int32_t[][2]);
// the extra workers {dx, dy, frame} per race, 36 entries (types 0xf from 0,
// 0x10 from 12, 0x12 from 24);
S3RE_CONSTANT(g_buildingWorkerSprites, 0x6596f0, const std::int32_t[4][36][3]);
// smoke puff positions {dx, dy} per race of types 0xf (3), 0x10 (6), 0x12 (10);
S3RE_CONSTANT(g_smokePositionsSmall, 0x658834, const std::int32_t[4][3][2]);
S3RE_CONSTANT(g_smokePositionsMedium, 0x658894, const std::int32_t[4][6][2]);
S3RE_CONSTANT(g_smokePositionsLarge, 0x658954, const std::int32_t[4][10][2]);
// sequence animation positions {dx, dy} per race of types 0x17 (5) and 0x31 (3);
S3RE_CONSTANT(g_buildingSequencePositions17, 0x6a1cbc, const std::int32_t[4][5][2]);
S3RE_CONSTANT(g_buildingSequencePositions31, 0x6a1d5c, const std::int32_t[4][3][2]);
// the extra sprite's position {dx, dy, ...} (24 bytes) per type + race * 57.
S3RE_CONSTANT(g_buildingExtraSpritePositions, 0x6a1dbc, const std::int32_t[][6]);

// ------------------------------------------------------------ library data
// std::string::npos of S3.EXE's statically linked library (read at run
// time, like the original).
S3RE_CONSTANT(g_stringNpos, 0x655390, const volatile std::uint32_t);
// The shared empty buffer of S3.EXE's std::string (a zero byte).
S3RE_CONSTANT(g_stringNullBuffer, 0x6553a0, char[1]);
// Lobby::CLMMessageBlock's resend delays (ms) by the number of resends so
// far (0x6017c0; 750, 1500, 3000, 5000, 5000).
// Lobby::priv::CPlayerProtocol's idle steps (ms since the last block
// received; Update 0x6049c0 moves to the next on reaching one, and the
// last (0) times the connection out): 750, 2000, 5000, 15000, 30000,
// 60000, 0.
S3RE_CONSTANT(g_protocolIdleSteps, 0x65d47c, const std::int32_t[7]);
S3RE_CONSTANT(g_messageResendDelays, 0x65d498, const std::int32_t[5]);
// The same for std::wstring (16-bit characters): the shared empty buffer
// (a zero word; its "count byte" 0x655dc7 is read and can be incremented
// by assign) and npos.
S3RE_CONSTANT(g_wstringNullBuffer, 0x655dc8, std::uint16_t[1]);
// The message texts' rects in cells (CDrawer::RenderMessageTexts 0x4d82b0):
// left, top, right, bottom; tops and bottoms count from the display's
// bottom edge. The header {50, -10, 195, -5}; the first line {50, -21, 195,
// -15}, each further line 6 cells higher.
S3RE_CONSTANT(g_messageHeaderCells, 0x658ab8, const std::int32_t[4]);
S3RE_CONSTANT(g_messageLineCells, 0x658ac8, const std::int32_t[4]);
S3RE_CONSTANT(g_wstringNpos, 0x655dcc, const volatile std::uint32_t);
// The wait times (ms) of Win32::GetTimeout 0x60df50 and DirectX::GetTimeout
// 0x5b8c10: per kind {normal, with -debug} (INFINITE = 0xffffffff).
S3RE_CONSTANT(g_win32Timeouts, 0x7a42b4, const std::uint32_t[2][2]);
S3RE_CONSTANT(g_directXTimeouts, 0x79e6f0, const std::uint32_t[2][2]);
// GUID_NULL (16 zero bytes).
S3RE_CONSTANT(g_guidNull, 0x65c0b8, const std::uint32_t[4]);
// The 16-bit span functions by brightness (SelectBrightnessSpans 0x5fb4c0):
// 32 shade spans (index brightness >> 3; level i scales a pixel by about
// (i + 1) / 32, level 0 writes black) and 8 masked "dissolve" spans (index
// brightness >> 5). Addresses of the functions in S3.EXE.
S3RE_CONSTANT(g_shadeSpans, 0x7a2bd8, const ShadeSpanFn[32]);
S3RE_CONSTANT(g_maskedSpans, 0x7a2c58, const MaskedSpanFn[8]);
// The dither masks of the masked spans: 8 rows of 16 bytes (non-zero = draw),
// row maskStart + row for the dissolving top rows of a sprite (gfx_rle.cpp).
S3RE_CONSTANT(g_ditherMasks, 0x7a2b58, const std::uint8_t[8][16]);

// The GFX group names CGraphicsData::Open (0x5f6fd0) builds its file names
// from ("61", "60", "48", ... "01", "00": the 45 groups that exist, from the
// highest down, 4 bytes apart; re/graphics_formats.md).
inline constexpr std::size_t kGfxGroupNameCount = 45;
S3RE_CONSTANT(g_gfxGroupNames, 0x7a2dbc, const char[kGfxGroupNameCount][4]);

// CSoundData::Open (0x5fe760): the primary buffer's WAVEFORMATEX per sound
// format (Open's last argument 1, 2, 4 -> entry 0, 1, 2; 0x18 bytes apart):
// PCM stereo 16-bit at 22050, 22050 and 11025 Hz.
S3RE_CONSTANT(g_primaryFormats, 0x7a2fb8, const std::uint8_t[3][0x18]);

// ---- wip/ddraw-render: COM identifiers DirectX::CDirectDraw uses
// (GUIDs in .rdata, 16 bytes each).
S3RE_CONSTANT(g_clsidDirectDraw, 0x65a908, const std::uint8_t[16]);       // CLSID_DirectDraw
// ddraw-r13: the DirectPlay GUIDs of CDirectPlay::DPConnect / DPLConnect (framework/directx_play.cpp).
S3RE_CONSTANT(g_iidDirectPlay4A, 0x65b4c8, const std::uint8_t[16]);       // IID_IDirectPlay4A
S3RE_CONSTANT(g_clsidDirectPlay, 0x65b4d8, const std::uint8_t[16]);       // CLSID_DirectPlay
S3RE_CONSTANT(g_iidDirectPlayLobby3A, 0x65b568, const std::uint8_t[16]);  // IID_IDirectPlayLobby3A
S3RE_CONSTANT(g_clsidDirectPlayLobby, 0x65b598, const std::uint8_t[16]);  // CLSID_DirectPlayLobby
S3RE_CONSTANT(g_iidDirectDraw2, 0x65a938, const std::uint8_t[16]);        // IID_IDirectDraw2
S3RE_CONSTANT(g_iidDirectDrawSurface3, 0x65a978, const std::uint8_t[16]);  // IID_IDirectDrawSurface3
// wip/console-r9: GUID_SysMouse (GameConfig::DetectDirectX creates the DirectInput mouse with it).
S3RE_CONSTANT(g_guidSysMouse, 0x65b388, const ::_GUID);
// ---- wip/settings-load (session 58)
// wip/ui-gdi batch: the serial number check digit (GameConfig::SerialCheckDigit
// 0x411fd0, a Verhoeff-like scheme over 12 positions). The tables are read
// as one dword array each; the original indexes the position table with the
// digit's character code ('0' = 48), so it reads past it into the tables
// after it (deliberately reproduced).
S3RE_CONSTANT(g_serialTables, 0x65545c, const std::int32_t[]);
S3RE_GLOBAL_PART(g_serialMultiply, 0x65545c, g_serialTables, const std::int32_t);    // 8 x 10 (a dihedral group table)
S3RE_GLOBAL_PART(g_serialPermute, 0x655554, g_serialTables, const std::int32_t);     // 12 x 10, indexed (pos % 12) * 10 + char
S3RE_GLOBAL_PART(g_serialInverse, 0x6555ec, g_serialTables, const std::int32_t);     // 10
S3RE_GLOBAL_PART(g_serialFinal, 0x6557f4, g_serialTables, const std::int32_t);       // indexed (pos % 12) * 10 + value
// The three blacklisted serial numbers GameConfig::IsValidSerial 0x411d10
// rejects (pointers to texts; their contents are not quoted here).
S3RE_CONSTANT(g_serialBlacklist, 0x697108, const char* const[3]);

// wip/images-r4 batch: libpng 1.0.2 / zlib 1.1.3 constants (src/s3re/thirdparty/).
S3RE_CONSTANT(g_zlibCrcTable, 0x65c1c4, const std::uint32_t[256]);  // zlib's crc_table (crc32 0x5aa130)
S3RE_CONSTANT(g_pngHexDigits, 0x65c1b4, const char[16]);           // "0123456789ABCDEF" (png_format_buffer)
S3RE_CONSTANT(g_pngSignature, 0x7335e0, const std::uint8_t[8]);     // 89 50 4e 47 0d 0a 1a 0a (png_sig_cmp)
S3RE_CONSTANT(g_pngOneBppSwap, 0x733884, const std::uint8_t[256]);  // png_do_packswap: bit order reversed
S3RE_CONSTANT(g_pngGammaShift, 0x733b84, const std::uint32_t[8]);  // png_gamma_shift 0x10..0xff0 (png_build_gamma_table; index 8 reads what follows)
S3RE_CONSTANT(g_pngTwoBppSwap, 0x733984, const std::uint8_t[256]);  // 2-bit pixels reversed
S3RE_CONSTANT(g_pngFourBppSwap, 0x733a84, const std::uint8_t[256]); // nibbles swapped
S3RE_CONSTANT(g_zlibFixedBl, 0x7348e0, const std::uint32_t);         // 9 (inffixed.h fixed_bl)
S3RE_CONSTANT(g_zlibFixedBd, 0x7348e4, const std::uint32_t);         // 5 (fixed_bd)
S3RE_CONSTANT(g_zlibFixedTl, 0x7348e8, const std::uint8_t[0x1000]);  // fixed_tl: 512 inflate_huft
S3RE_CONSTANT(g_zlibFixedTd, 0x7358e8, const std::uint8_t[0x100]);   // fixed_td: 32 inflate_huft
// png-r6 batch: zlib 1.1.3's inflate tables (thirdparty/zlib_inflate.cpp).
S3RE_CONSTANT(g_zlibInflateMask, 0x735ad8, const std::uint32_t[17]);  // infutil.c inflate_mask: (1 << n) - 1
S3RE_CONSTANT(g_zlibBorder, 0x65c614, const std::uint32_t[19]);       // infblock.c border: order of the bit length codes
S3RE_CONSTANT(g_zlibCplens, 0x65c690, const std::uint32_t[31]);       // inftrees.c cplens: length bases
S3RE_CONSTANT(g_zlibCplext, 0x65c70c, const std::uint32_t[31]);       // cplext: length extra bits (112 = invalid)
S3RE_CONSTANT(g_zlibCpdist, 0x65c788, const std::uint32_t[30]);       // cpdist: distance bases
S3RE_CONSTANT(g_zlibCpdext, 0x65c800, const std::uint32_t[30]);       // cpdext: distance extra bits
// png-r6 batch: libpng 1.0.2's interlace tables and chunk names (thirdparty/png_rutil_rows.cpp).
S3RE_CONSTANT(g_pngPassStart, 0x733670, const std::int32_t[7]);   // png_pass_start: first column of each pass
S3RE_CONSTANT(g_pngPassInc, 0x73368c, const std::int32_t[7]);     // png_pass_inc: column step
S3RE_CONSTANT(g_pngPassYstart, 0x7336a8, const std::int32_t[7]);  // png_pass_ystart: first row
S3RE_CONSTANT(g_pngPassYinc, 0x7336c4, const std::int32_t[7]);    // png_pass_yinc: row step
S3RE_CONSTANT(g_pngIdat, 0x7335f0, const std::uint8_t[5]);        // png_IDAT: "IDAT"
S3RE_CONSTANT(g_pngGammaScale, 0x65c5c8, const float);       // 1e-5f (png_handle_gAMA)
// libs-r7 batch: the chunk names as png_read_info / png_read_end compare them (a dword each,
// 8 bytes apart; png_IDAT is g_pngIdat above), the interlace masks of png_read_row.
S3RE_CONSTANT(g_pngIhdrName, 0x7335e8, const std::uint32_t);  // "IHDR"
S3RE_CONSTANT(g_pngIendName, 0x7335f8, const std::uint32_t);  // "IEND"
S3RE_CONSTANT(g_pngPlteName, 0x733600, const std::uint32_t);  // "PLTE"
S3RE_CONSTANT(g_pngBkgdName, 0x733608, const std::uint32_t);  // "bKGD"
S3RE_CONSTANT(g_pngChrmName, 0x733610, const std::uint32_t);  // "cHRM"
S3RE_CONSTANT(g_pngGamaName, 0x733618, const std::uint32_t);  // "gAMA"
S3RE_CONSTANT(g_pngHistName, 0x733620, const std::uint32_t);  // "hIST"
S3RE_CONSTANT(g_pngOffsName, 0x733628, const std::uint32_t);  // "oFFs"
S3RE_CONSTANT(g_pngPcalName, 0x733630, const std::uint32_t);  // "pCAL"
S3RE_CONSTANT(g_pngPhysName, 0x733638, const std::uint32_t);  // "pHYs"
S3RE_CONSTANT(g_pngSbitName, 0x733640, const std::uint32_t);  // "sBIT"
S3RE_CONSTANT(g_pngSrgbName, 0x733648, const std::uint32_t);  // "sRGB"
S3RE_CONSTANT(g_pngTextName, 0x733650, const std::uint32_t);  // "tEXt"
S3RE_CONSTANT(g_pngTimeName, 0x733658, const std::uint32_t);  // "tIME"
S3RE_CONSTANT(g_pngTrnsName, 0x733660, const std::uint32_t);  // "tRNS"
S3RE_CONSTANT(g_pngZtxtName, 0x733668, const std::uint32_t);  // "zTXt"
S3RE_CONSTANT(g_pngPassMask, 0x7336e0, const std::int32_t[7]);     // png_pass_mask: the pixels a pass fills
S3RE_CONSTANT(g_pngPassDspMask, 0x7336fc, const std::int32_t[7]);  // png_pass_dsp_mask: for the "rectangle" display
// wip/logic-r4: the CD music (CLogicThread::PlayNextMusicTrack 0x53f5f0).
// Four playlists per CD version (one per race; the Amazons' CD has four
// tracks per list, the others three), and the playlist lengths
// [version][list]. Indexed as the original does (playlist * stride +
// track, no range checks), so declared as single dwords.
S3RE_CONSTANT(g_musicTracksOriginal, 0x730ac0, const std::int32_t);  // [4][3]
S3RE_CONSTANT(g_musicTracksAmazons, 0x730af0, const std::int32_t);   // [4][4] (the mission CD)
S3RE_CONSTANT(g_musicTracksGold1, 0x730b30, const std::int32_t);     // [4][3]
S3RE_CONSTANT(g_musicTracksGold2, 0x730b60, const std::int32_t);     // [4][3]
S3RE_CONSTANT(g_musicListLengths, 0x730b90, const std::int32_t);     // [4][4]: ORG, AMZ, Gold 1, Gold 2

// The side panel (CDrawer::DrawPanel 0x4b4d00, panel_drawer*.cpp).
// The GUI images of the 6 x 6 goods grid (statistics and trade pages), by
// grid slot - 1; -1 = an empty slot. The panel also reads the dword before
// it for slot 0 (0x6a5714, the last entry of another table).
S3RE_CONSTANT(g_goodsGridImages, 0x6a5718, const std::uint32_t[36]);
// The grid slot (1..36) of each good, by good - 1 (the original reads
// 0x658a93 + good, signed bytes).
S3RE_CONSTANT(g_goodsGridSlot, 0x658a94, const std::int8_t[]);
// A GUI image per good number (0 for none, -1 for no picture).
S3RE_CONSTANT(g_goodImages, 0x6a331c, const std::uint32_t[]);
// The positions {column, row} (cells, read as 16 bits) of 30 goods on the
// statistics page of the goods' distribution (menu 2, page 4).
S3RE_CONSTANT(g_goodsMapPositions, 0x6a33b4, const std::int32_t[30][2]);
// Per race nine more GUI images of goods (the building menu's inputs):
// [race][0..8] for the goods 5, 8, 15, 32, 30, 31, 35, 33, 34.
S3RE_CONSTANT(g_raceGoodImages, 0x6a34a4, const std::uint32_t[4][9]);
// Per kind and race a GUI image of settlers and soldiers (12 kinds).
S3RE_CONSTANT(g_raceSettlerImages, 0x6a3534, const std::uint32_t[12][4]);
// Per race the animation of the soldiers' ranks (menu 5).
S3RE_CONSTANT(g_raceRankAnimations, 0x6a5448, const std::uint32_t[4]);
// The text id of each building type's name.
S3RE_CONSTANT(g_buildingNameTexts, 0x6a00a8, const std::uint32_t[]);
// Per building type up to four goods its panel shows (0 = none; probably
// the goods it takes in).
S3RE_CONSTANT(g_buildingPanelGoods, 0x6a018c, const std::int32_t[][4]);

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
S3RE_CONSTANT(g_tutorialSteps, 0x72faf0, const TutorialStep[]);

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
S3RE_CONSTANT(g_chartGoods, 0x65a117, const std::int8_t[]);
// (end of the part)
//
// --- events-r8 part B (statistics) ---
// (end of the part)
//
// --- events-r8 part C (building info) ---
// The goods of the storehouse's goods choice (menu 4 page 18), 6 x 6 cells
// row by row (ProcessEvents 0x5308e6; the same goods as g_tradeMenuGoods).
S3RE_CONSTANT(g_goodsChoiceGrid, 0x65a118, const std::int8_t[]);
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
S3RE_CONSTANT(g_diErrorNames, 0x79e788, const DSErrorName[42]);
// DirectX::CDirectPlayException::ErrorCodeToString (0x5c0430): the DirectPlay
// result codes and names ("DP_OK", "DPERR_*"), 46 pairs (0x7a03b0..0x7a0520).
S3RE_CONSTANT(g_dpErrorNames, 0x7a03b0, const DSErrorName[46]);
// DirectX::CDirectDrawException::ErrorCodeToString (0x5be800): the
// DirectDraw result codes and names ("DD_OK", "DDERR_*"), 96 pairs
// (0x79f498..0x79f798).
S3RE_CONSTANT(g_ddErrorNames, 0x79f498, const DSErrorName[96]);
// DirectX::CDIMouse::Initialize (0x5ba230): DirectInput's GUID_SysMouse and
// the mouse data format c_dfDIMouse (a DIDATAFORMAT, 24 bytes; dwSize 0x18
// first), both statically linked from dinput.lib.
// (GUID_SysMouse: g_guidSysMouse above.)
S3RE_CONSTANT(g_mouseDataFormat, 0x62ef60, const ::_DIDATAFORMAT);
// Its seven DIOBJECTDATAFORMATs (GUID pointer, offset, type, flags: X, Y,
// Z axes, four buttons), right before it in S3.EXE's code section (dinput.lib
// data); the host keeps both when it fills the code with int 3.
S3RE_CONSTANT(g_mouseObjectFormats, 0x62eef0, const std::uint32_t[7][4]);
// --- logic-r9 ---
// CLogicThread::PrepareDrawData (0x51f110). The goods of the side panel
// in its order (36 signed bytes; the last two 0): menus 2 and 3 show the
// player's goods, the area's settings and GoodAllowedForRace per
// entry; entry chart_selection - 1 is the chart's good.
S3RE_CONSTANT(g_panelGoods, 0x658d1c, const std::int8_t[]);
// Per good its position in g_panelGoods + 1 (signed bytes; starts at
// g_panelGoods' last entry): the storehouse's chosen good (menu 4, 18).
S3RE_CONSTANT(g_panelGoodsPosition, 0x658d3f, const std::int8_t[]);
// Per building type a graphics id (0x80000 + n, probably its icon):
// menu 2 page 3 shows the six chosen consumers' (g_consumerBuildingType).
S3RE_CONSTANT(g_buildingTypeIcon, 0x659330, const std::uint32_t[]);
// (end of logic-r9)

// libs-r12: the printf engine's __lookuptable (msvc6/crt_output.cpp): for
// ' '..'x' the character class in the low nibble; the entry at
// class * 8 + state has the next state in the high nibble.
S3RE_CONSTANT(g_outputLookupTable, 0x65df18, const std::uint8_t[89]);
// r18-part5: CTCPConnectionShortcut's address elements (dplay.h GUIDs).
S3RE_CONSTANT(g_dpaidServiceProvider, 0x65b5f8, const std::uint32_t[4]);  // DPAID_ServiceProvider
S3RE_CONSTANT(g_dpaidINet, 0x65b658, const std::uint32_t[4]);             // DPAID_INet
S3RE_CONSTANT(g_dpspGuidTcpip, 0x65b4f8, const std::uint32_t[4]);         // DPSPGUID_TCPIP
S3RE_CONSTANT(g_dpspGuidSerial, 0x65b508, const std::uint32_t[4]);  // DPSPGUID_SERIAL
S3RE_CONSTANT(g_dpspGuidModem, 0x65b518, const std::uint32_t[4]);   // DPSPGUID_MODEM
// r18-part4: CCampaignEndDialog's constructor (0x476d60): the full-screen
// picture per campaign (indexed by its argument / 8; -1: none).
S3RE_CONSTANT(g_campaignEndPictures, 0x657a30, const std::uint32_t[8]);
// The text ids of the random-map dialog's third combo (CMapSelectDialog +0x17c0:
// 0x90090..0x90093; read by the constructor 0x47fea0).
// r20-part4: CCampaignDialog's constructor (0x478b90): per campaign mission
// (0..71) the text id of its briefing (the upper text view; 0x70000 + n)
// and of its second text (the lower text view; 0x70048 + n; 71 entries, the
// 72nd read is g_campaignEndPictures[0]), and the briefing audio file
// ("S3\Mis_V\R\srgs01.wav", ...; "" for missions 24..47).
S3RE_CONSTANT(g_missionBriefingTexts, 0x6577f4, const std::uint32_t[72]);
S3RE_CONSTANT(g_missionSecondTexts, 0x657914, const std::uint32_t[71]);
S3RE_CONSTANT(g_missionBriefingAudio, 0x69d8c8, const char* const[72]);
// b3-part8: CCampaignDialog::OnStartMission (0x479a30): per campaign mission
// (0..71) its map file ("S3\Mis_M\R\r1.map" ... "S3Qota\Mis_M\G\g12.map"),
// appended to GameConfig::PathString of the mission's CD.
S3RE_CONSTANT(g_missionMapNames, 0x69d7a8, const char* const[72]);
// r20-part4: the campaign videos of CDrawThread::OnGameEnded 0x496190: after
// every second mission of the first group (mission m + 1 even: entry m / 2
// - 1; "02_03_01.dat" ...), and of the Amazons campaign (entries 1..6 after
// the missions 51, 56, 60, 63, 68, 72; "1.dat" ...; entry 0 "0.dat" unused).
S3RE_CONSTANT(g_campaignVideos, 0x69d9e8, const char* const[12]);
S3RE_CONSTANT(g_amazonsCampaignVideos, 0x69da18, const char* const[7]);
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
S3RE_CONSTANT(g_knownMaps, 0x69aba8, const KnownMapEntry[kKnownMapCount]);
// The text ids of the random map symmetries (0x90090..0x90093), indexed by
// GameSettings::RandomMapSymmetry (CGameLaunchDialog::OnIdle 0x48e180).
S3RE_CONSTANT(g_randomMapSymmetryTexts, 0x657a58, const std::uint32_t[4]);

// wip/host-crt: constant tables of the MSVC 6 C runtime (msvc6/host_crt_*.cpp).
// _dosmaperr 0x6254ba: Win32 error -> errno, 45 entries.
struct CrtOsErrorEntry {
    std::uint32_t osError;
    std::int32_t errnoValue;
};
static_assert(sizeof(CrtOsErrorEntry) == 8);
S3RE_CONSTANT(g_crtOsErrors, 0x7a5e08, const CrtOsErrorEntry[45]);
// _NMSG_WRITE 0x62a103: the runtime error texts ("R6025\r\n- pure virtual
// function call\r\n", ...), 18 entries.
struct CrtRuntimeErrorText {
    std::int32_t code;
    const char* text;
};
static_assert(sizeof(CrtRuntimeErrorText) == 8);
S3RE_CONSTANT(g_crtRuntimeErrorTexts, 0x7a6b70, const CrtRuntimeErrorText[18]);
// _setmbcp 0x625ed2: the code pages with built-in multi-byte ranges (932,
// 936, 949, 950, 1361): __mbulinfo, then four zero-terminated lists of
// [first, last] ranges whose bytes get g_crtMbRangeFlags[list].
struct CrtMbCodePage {
    std::uint32_t codePage;
    std::uint32_t ulInfo[3];
    std::uint8_t ranges[4][8];
};
static_assert(sizeof(CrtMbCodePage) == 0x30);
S3RE_CONSTANT(g_crtMbCodePages, 0x7a6248, const CrtMbCodePage[5]);
S3RE_CONSTANT(g_crtMbRangeFlags, 0x7a6240, const std::uint8_t[4]);
// _ctype: the C locale's character classes (entry 0 for EOF); _pctype and
// _pwctype point at entry 1 in the C locale.
S3RE_CONSTANT(g_crtCtypeC, 0x7a5f88, const std::uint16_t[257]);
// _XcptActTab: the exception-to-signal table every thread's data points at
// (_initptd 0x622927 stores its address at +0x50).
S3RE_CONSTANT(g_crtExceptionActions, 0x7a6ae8, const std::uint8_t[0x78]);
// asctime 0x61f455: "SunMonTueWedThuFriSat" and "JanFeb...Dec".
S3RE_CONSTANT(g_crtDayAbbreviations, 0x65dfb0, const char[21]);
S3RE_CONSTANT(g_crtMonthAbbreviations, 0x65dfc8, const char[36]);
}  // namespace s3re::game
