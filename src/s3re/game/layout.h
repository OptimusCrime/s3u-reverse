// Layout of the world object (CGameData, the RTTI class name) and its records.
//
// Typed access to the original game's memory: our replacements read and
// write world fields through these structs (world->tiles[x][y].owner,
// world->settlers[n].job, ...) instead of raw offsets. Field names follow
// re/structs.md; "unkXXXX" means the meaning is unknown (XXXX = offset),
// names ending in a question mark in the comments are guesses. Every size
// and offset is checked by a static_assert against the evidence in
// re/world_layout.md, so a wrong edit fails to compile. New field knowledge
// goes here (and into re/structs.md / re/world_layout.md), never into raw
// offsets in .cpp files.
//
// Layout rules:
// - All structs are packed (1-byte alignment) and contain only fixed-width
//   integers (or enums of game/enums/ with a fixed underlying type), so the
//   layout does not depend on the compiler. The DLL is
//   32-bit, like S3.EXE: pointers and pointer arithmetic wrap at 2^32
//   exactly like the original's address arithmetic (see TileAtOffset).
// - The vtable pointer of CGameData is a uint32_t (a 32-bit pointer in
//   S3.EXE).
// - Record arrays include record 0 (never used: numbers start at 1).
// - Tile records start at world+0x67444 (settled, re/structs.md "Tile"):
//   tile (x, y) is tiles[x][y], a step in x is 0x4800 bytes, in y 0x18.

#pragma once

#include "game/raw.h"
#include "game/class_types.h"
#include "game/framework/object.h"
#include <cstddef>
#include <cstdint>

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/piles.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"

namespace s3re::game {

// Record types and constants live in the nested namespace `layout`, so they
// don't clash with local helpers; converted files bring in the names they
// use (`using layout::Tile;`). The world itself is s3re::game::CGameData
// (below), which derives from layout::CGameDataFields.
namespace layout {

constexpr std::size_t kGoodsTypes = 36;
constexpr std::size_t kSettlerTypes = 48;
constexpr std::size_t kPlayers = 20;
constexpr std::size_t kMapRowTiles = 0x300;

// ---------------------------------------------------------------- Tile
struct Tile {
    std::uint16_t settler;        // 0x00 settler standing here (0 = none)
    std::uint16_t object_number;  // 0x02 building if flags & kTileHasBuilding, else pile
    std::uint8_t height;          // 0x04
    std::uint8_t shade;           // 0x05 computed from heights (0x519670)
    std::uint8_t terrain;         // 0x06 "worldart"
    std::uint8_t object;          // 0x07 tree / stone / other landscape object
    std::uint8_t owner;           // 0x08 player, 0xff = nobody
    std::uint8_t draw_flags;      // 0x09 0x40 border, 0x80 redraw (UI); bits 3..5 fog level, 0..2 the previous one (0x519010)
    std::uint8_t flags;           // 0x0a see kTile* below
    std::uint8_t search_mark;     // 0x0b search generation (UI/scratch)
    std::uint8_t overlay_value;   // 0x0c overlay drawing value (UI)
    std::uint8_t sight;           // 0x0d local team's sight (0 = unseen), set around its units, cleared in eighths (fog_of_war.cpp)
    std::uint16_t seen_object;    // 0x0e what the local team last saw here (object, building or pile; 0x51d5f0)
    std::uint8_t walk_region;     // 0x10 id from the 256-id table
    std::uint8_t resources;       // 0x11 high nibble kind, low nibble amount
    std::uint8_t traffic;         // 0x12 foot traffic (paths)
    std::uint8_t unused13;        // 0x13 never accessed
    std::uint16_t area;           // 0x14 economy area, 0x8000 + n = water body n
    std::uint16_t wide_region;    // 0x16 id from the 8192-id table (pathfinder?)
};
static_assert(sizeof(Tile) == 0x18);
static_assert(offsetof(Tile, owner) == 0x08);
static_assert(offsetof(Tile, flags) == 0x0a);
static_assert(offsetof(Tile, search_mark) == 0x0b);
static_assert(offsetof(Tile, walk_region) == 0x10);
static_assert(offsetof(Tile, area) == 0x14);
static_assert(offsetof(Tile, wide_region) == 0x16);

constexpr std::uint8_t kTileBlocked = 0x01;
constexpr std::uint8_t kTileFlag02 = 0x02;
constexpr std::uint8_t kTileBuildingFootprint = 0x08;
constexpr std::uint8_t kTileFloodMark = 0x10;
constexpr std::uint8_t kTileHasBuilding = 0x20;
constexpr std::uint8_t kTileOwned = 0x40;
constexpr std::uint8_t kTileFlag80 = 0x80;
constexpr std::uint8_t kTileDrawBorder = 0x40;  // draw_flags
constexpr std::uint8_t kTileDrawRedraw = 0x80;  // draw_flags
constexpr std::uint16_t kTileAreaWater = 0x8000;

// ---------------------------------------------------------------- Area
struct Area {  // "Econ" (economy sector)
    std::uint8_t player;                         // 0x000 0xff = free
    std::uint8_t pad001[3];
    std::uint32_t tile_count;                    // 0x004
    std::uint16_t pile_list;                     // 0x008
    std::uint16_t piles_by_goods[kGoodsTypes];   // 0x00a
    std::uint16_t requests_by_goods[kGoodsTypes];  // 0x052
    std::uint16_t buildings_a[kGoodsTypes];      // 0x09a
    std::uint16_t buildings_b[kGoodsTypes];      // 0x0e2
    std::uint16_t settlers_by_type[kSettlerTypes];  // 0x12a
    std::uint8_t settings1[kGoodsTypes];         // 0x18a
    std::uint8_t settings2[kGoodsTypes];         // 0x1ae
    std::uint8_t settings3[kGoodsTypes];         // 0x1d2
    std::uint8_t settings4[kGoodsTypes];         // 0x1f6
    std::uint8_t settings5[kGoodsTypes];         // 0x21a
    std::uint8_t settings_extra[3];              // 0x23e
    std::uint8_t setting_241;                    // 0x241
    std::uint8_t counters_242[3];                // 0x242 summed on merge
    std::uint8_t condition_enabled[51];          // 0x245
    std::uint16_t counters_278[51];              // 0x278
    std::uint8_t pad2de[2];
};
static_assert(sizeof(Area) == 0x2e0);
static_assert(offsetof(Area, piles_by_goods) == 0x0a);
static_assert(offsetof(Area, requests_by_goods) == 0x52);
static_assert(offsetof(Area, buildings_a) == 0x9a);
static_assert(offsetof(Area, buildings_b) == 0xe2);
static_assert(offsetof(Area, settlers_by_type) == 0x12a);
static_assert(offsetof(Area, settings1) == 0x18a);
static_assert(offsetof(Area, settings3) == 0x1d2);
static_assert(offsetof(Area, settings5) == 0x21a);
static_assert(offsetof(Area, condition_enabled) == 0x245);
static_assert(offsetof(Area, counters_278) == 0x278);

// ---------------------------------------------------------------- Pile
struct Pile {
    Good good;              // 0x0 Nothing = free record, Empty = building pile without goods
    std::uint8_t amount;    // 0x1
    std::uint8_t leaving;   // 0x2 (building piles: high nibble = units coming)
    std::uint8_t coming;    // 0x3
    PileKind art;           // 0x4 what the pile belongs to
    std::uint8_t unused5;   // 0x5
    std::uint16_t x;        // 0x6
    std::uint16_t y;        // 0x8
    std::uint16_t prev;     // 0xa
    std::uint16_t next;     // 0xc
};
static_assert(sizeof(Pile) == 0x0e);

// ---------------------------------------------------------------- Settler
// Several bytes mean different things per settler type or job; the unions
// name each use (re/structs.md "Settler").
struct Settler {
    std::uint8_t owner;            // 0x00 0xff = free
    SettlerType art;               // 0x01
    RaceByte race;                 // 0x02
    std::uint8_t health;           // 0x03
    std::uint16_t x;               // 0x04
    std::uint16_t y;               // 0x06
    union {                        // 0x08
        std::uint32_t direction;   //   walking: facing direction 0..5 (random at creation; Pathing reads it while < 6)
        std::uint32_t animation;   //   working: animation id, group << 16 | index (SetSettlerAnimation 0x50e2c0)
    };
    std::uint16_t counter;         // 0x0c frames left of the animation / ticks to the next step
    SettlerJob job;                // 0x0e (uint16)
    std::uint16_t next;            // 0x10
    std::uint16_t prev;            // 0x12
    std::uint8_t flags;            // 0x14 0x40 = in a building slot
    union {                        // 0x15
        std::uint8_t slot;         //   low 3 bits: slot in its building (LeaveBuildingSlot)
        std::uint8_t ammunition;   //   shooting unit (war machine): shots left, up to 6 (WalkSettler)
        std::uint8_t passengers;   //   ship: settlers on board (WalkSettler boarding, UpdateEnvironment)
    };
    std::uint8_t frame;            // 0x16 animation frame while walking (WalkSettler: + step_time per step, modulo 12 or 36)
    union {                        // 0x17 job data
        std::uint8_t second_unit;  //   carrier (jobs 0x133/0x134): 1 = takes a second unit (SendNearestSettlerToPile)
        std::uint8_t food;         //   miner: meals left (MinerJobFood, MinerJobEnter sets 10)
        std::uint8_t cargo_amounts01;  // ship 0x2b: units of cargo goods 0 / 1 (low / high nibble; goods in saved_animation)
    };
    union {                        // 0x18 job data
        std::uint8_t tool_type;    //   carrier fetching a tool (job 0x68/0x69): the type it becomes (1 digger, 2 builder, ...)
        std::uint8_t cargo_amounts23;  // ship 0x2b: units of cargo goods 2 / 3 (goods in saved_counter)
    };
    std::uint8_t step_time;        // 0x19 ticks per step (terrain + type speed, WalkSettler); 0 while waiting
    union {                        // 0x1a
        Good good;                 //   goods type carried / fetched
        std::uint8_t countdown;    //   shipyard worker (job 323): work steps left; healer: turns to rest between patients
        std::uint8_t walk_state;   //   jobs 0x35/0xb0 (WalkSettler): 1 board a ship, 2 shoot from the post, 3..5 type 0x17
    };
    std::uint8_t unused1b;         // 0x1b never accessed
    std::uint32_t saved_animation; // 0x1c restored by RestoreSettlerAnimation; ship 0x2b: cargo goods 0 / 1 in its low bytes
    std::uint16_t saved_counter;   // 0x20 (frames - 1); ship cargo goods 2 / 3; seven-tile units: the next part settler
    std::uint16_t building;        // 0x22
    std::uint16_t target_x;        // 0x24
    std::uint16_t target_y;        // 0x26
    std::uint16_t waypoint_x;      // 0x28 end of the current straight leg (Pathing::PlanLine)
    std::uint16_t waypoint_y;      // 0x2a
    std::uint8_t path_mode;        // 0x2c see kPath* below; 1 with a new target
    std::uint8_t path_steps;       // 0x2d steps left along an obstacle's edge
    std::uint8_t path_direction;   // 0x2e direction 0..5 of the edge walk / blocked step
    std::uint8_t unused2f;         // 0x2f never accessed
    std::uint16_t path_cache[6];   // 0x30 0xffff = empty
    std::uint8_t ship_walk;        // 0x3c ships: low 3 bits last direction, high 5 a count of disagreeing path searches; 0xff: type 0x2b walks like a settler
    std::uint8_t unused3d[3];      // 0x3d
};
static_assert(sizeof(Settler) == 0x40);
static_assert(offsetof(Settler, animation) == 0x08);
static_assert(offsetof(Settler, job) == 0x0e);
static_assert(offsetof(Settler, slot) == 0x15);
static_assert(offsetof(Settler, passengers) == 0x15);
static_assert(offsetof(Settler, frame) == 0x16);
static_assert(offsetof(Settler, food) == 0x17);
static_assert(offsetof(Settler, tool_type) == 0x18);
static_assert(offsetof(Settler, step_time) == 0x19);
static_assert(offsetof(Settler, walk_state) == 0x1a);
static_assert(offsetof(Settler, saved_animation) == 0x1c);
static_assert(offsetof(Settler, building) == 0x22);
static_assert(offsetof(Settler, path_cache) == 0x30);
static_assert(offsetof(Settler, path_mode) == 0x2c);
static_assert(offsetof(Settler, ship_walk) == 0x3c);

// Settler::flags bits. UpdateSoldier (soldier.cpp) reads 0x01..0x20; the
// soldier spells (SpellMarkSoldiers 0x549f40) set 0x01 (spell 10, on
// enemies), 0x02 (12), 0x04 (17), 0x08 (16), 0x10 (25) and 0x80 (24, on
// enemies) for a while.
constexpr std::uint8_t kSettlerHalfDamage = 0x01;     // outside own land: damage halved
constexpr std::uint8_t kSettlerDoubleDamage = 0x02;   // outside own land: damage doubled
constexpr std::uint8_t kSettlerStrongHit = 0x04;      // melee: the stronger hit (and a shorter animation)
constexpr std::uint8_t kSettlerThreeQuarters = 0x08;  // damage * 3/4
constexpr std::uint8_t kSettlerSpotted = 0x10;        // a thief-like target (class 10..19) seen once; spell 25
constexpr std::uint8_t kSettlerNoFight = 0x20;        // doesn't attack or approach; cleared when hit
constexpr std::uint8_t kSettlerSpell24 = 0x80;        // set by spell 24, meaning unknown

// Settler::path_mode: what Pathing::FindPath (0x4a1ee0) does next.
constexpr std::uint8_t kPathPlanLine = 0x01;     // plan a straight leg to the target (0x4a3ab0)
constexpr std::uint8_t kPathWalkLine = 0x02;     // walk towards the waypoint (0x4a22f0)
constexpr std::uint8_t kPathStepOut = 0x04;      // blocked: look for a way around (0x4a2e20)
constexpr std::uint8_t kPathFollowEdge = 0x08;   // walk along the obstacle's edge (0x4a3170)
constexpr std::uint8_t kPathEdgeLeft = 0x10;     // edge walk turns the other way
constexpr std::uint8_t kPathWaiting = 0x20;      // path_direction holds a blocked step

// ---------------------------------------------------------------- Building
// Bytes +0x19..+0x20 mean different things per kind of building; each view
// names one kind's bytes (unnamed bit-fields: bytes that kind is not known
// to use). Set up by AddBuildingSite 0x4dd280 (site) and BuildingDone
// 0x4dbc50, used by UpdateEconomy's handlers (update_economy.cpp); per-kind
// table in re/structs.md "Building".
struct BuildingSiteBytes {         // construction site (buildup != 0)
    std::uint8_t boards_missing;   // 0x19 boards (goods 1) not delivered yet; requested until pile 1 holds this many
    std::uint8_t stones_missing;   // 0x1a stones (goods 2), pile 2
    std::uint8_t diggers;          // 0x1b diggers wanted: min(8, (earth + 16) / 32 + 2)
    std::uint8_t builders;         // 0x1c builders wanted: layout header word [0]
    std::uint8_t diggers_at_work;   // 0x1d diggers at their spots (ResetSettlerToIdle subtracts a leaving builder here too)
    std::uint8_t builders_at_work;  // 0x1e builders at theirs; cleared by BuildingDone
    std::uint8_t materials_total;  // 0x1f boards + stones of the layout
    std::uint8_t materials_used;   // 0x20 materials built in (SeenObjectAt: progress against materials_total)
};
struct BuildingProductionBytes {   // worker buildings (e.g. the mines 7, 8, 9, 0x1d, 0x25, 0x38)
    std::uint8_t worker_inside;    // 0x19 MinerJobEnter adds 1 when the worker goes in; cleared with the worker by ResetSettlerToIdle
    std::uint8_t digs;             // 0x1a mines: digs so far, up to 32 (MinerJobDig; cleared by MinerJobEnter)
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
};
struct BuildingMilitaryBytes {     // towers and castle 0x0f, 0x10, 0x12; classes = settler class table S3.EXE 0x658f64
    std::uint8_t class1_coming;    // 0x19 soldiers of class 1 on their way
    std::uint8_t class1_wanted;    // 0x1a
    std::uint8_t class2_coming;    // 0x1b
    std::uint8_t class2_wanted;    // 0x1c
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t class3_coming;    // 0x1f
    std::uint8_t class3_wanted;    // 0x20
};
struct BuildingWorkshopBytes {     // workshops: catapult 0x1f, ballista 0x2f, cannon 0x30, large gong 0x32; shipyard 0x20
    std::uint8_t : 8;
    std::uint8_t wanted[3];        // 0x1a input amount wanted per slot (from the state; shipyard: tables 0x659670/0x659680)
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t state;            // 0x1f high nibble: production state (0x20; shipyard 0x30 / 0x40: ship type 0x2b / 0x2c)
    std::uint8_t extra_tiles;      // 0x20 0xff: tiles not taken yet; 0xfe (kExtraDone) once TakeBuildingExtraTiles took them; then the sum of wanted
};
struct BuildingTradeBytes {        // trade buildings 0x21, 0x22
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t goods_cursor;     // 0x1b next goods type offered for a free ring pile
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t call_countdown;   // 0x20 0x21: visits until it calls a settler to the door again (6)
};
struct BuildingTempleBytes {       // temples 0x29, 0x2b, 0x2d, 0x37 and altars 0x2a, 0x2c, 0x2e, 0x36 (probably)
    std::uint8_t points;           // 0x19 temple: +1 per 250 visits; two make a settler of type 0x24
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t countdown;        // 0x1c visits to the next point (temple, 250) / offering (altar, 30)
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
};
struct BuildingResidenceBytes {    // residences 0x1a, 0x1b, 0x1c
    std::uint8_t births;           // 0x19 settlers still to come out (BuildingDone: 1, 3 or 10 units)
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
};
struct BuildingRecruitBytes {      // 0x13 (probably the barracks): carriers turning into recruits
    std::uint8_t recruits[3];      // 0x19 per input slot: carriers sent (settler saved_counter = slot + 1), -1 when one is reset
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
    std::uint8_t : 8;
};
static_assert(sizeof(BuildingSiteBytes) == 8 && sizeof(BuildingProductionBytes) == 8);
static_assert(sizeof(BuildingMilitaryBytes) == 8 && sizeof(BuildingWorkshopBytes) == 8);
static_assert(sizeof(BuildingTradeBytes) == 8 && sizeof(BuildingTempleBytes) == 8);
static_assert(sizeof(BuildingResidenceBytes) == 8 && sizeof(BuildingRecruitBytes) == 8);
static_assert(offsetof(BuildingMilitaryBytes, class3_coming) == 6);
static_assert(offsetof(BuildingWorkshopBytes, state) == 6);
static_assert(offsetof(BuildingTradeBytes, call_countdown) == 7);
static_assert(offsetof(BuildingTempleBytes, countdown) == 3);

struct Building {
    std::uint8_t owner;            // 0x00 0xff = free
    std::uint8_t unused01;         // 0x01 never accessed
    std::uint16_t x;               // 0x02 position (tile A)
    std::uint16_t y;               // 0x04
    BuildingType art;              // 0x06
    RaceByte race;                 // 0x07 the owner's race (layout tables, animations)
    union {                        // 0x08
        std::uint16_t worker;      //   the worker (0 = none; UpdateEconomy requests one)
        std::uint16_t garrison;    //   military: first soldier of the garrison chain (settlers linked by next)
    };
    std::uint16_t door_x;          // 0x0a tile B (gives the area)
    std::uint16_t door_y;          // 0x0c
    std::uint16_t pile_ring;       // 0x0e
    std::uint16_t piles[3];        // 0x10
    std::uint8_t digger_slots;     // 0x16 site: one bit per digger requested
    std::uint8_t builder_slots;    // 0x17 site: one bit per builder requested
    std::uint8_t request_flags;    // 0x18
    union {                        // 0x19..0x20 per kind, see above
        std::uint8_t kind_bytes[8];  // all eight (copies, tests)
        BuildingSiteBytes site;
        BuildingProductionBytes production;
        BuildingMilitaryBytes military;
        BuildingWorkshopBytes workshop;
        BuildingTradeBytes trading;
        BuildingTempleBytes temple;
        BuildingResidenceBytes residence;
        BuildingRecruitBytes recruiting;
    };
    std::uint8_t buildup;          // 0x21 non-zero while under construction
    union {                        // 0x22
        std::uint16_t levelling_slot;  // site: its levelling job (site_cache) slot
        std::uint16_t guard;           // military: the soldier BuildingDone / a capture creates
        std::uint16_t dock_direction;  // shipyard 0x20 and 0x21: direction 0..5 of the slipway / landing, 0xffff = none
    };
    std::uint16_t input_amount[3]; // 0x24 "word 24"
    std::uint16_t input_next[3];   // 0x2a "word 2A"
    std::uint16_t work_x;          // 0x30
    std::uint16_t work_y;          // 0x32
    std::uint16_t trade;           // 0x34 Trade record number
    std::uint8_t ammunition;       // 0x36 war machine workshop: shots in stock (+6 per order, no new order above 24)
    std::uint8_t unused37;         // 0x37 never accessed
    std::uint16_t hit_points;      // 0x38 100 when done (military: S3.EXE 0x659664, healed by UpdateEconomy); lowered by hits (UpdateEnvironment)
};
static_assert(sizeof(Building) == 0x3a);
static_assert(offsetof(Building, worker) == 0x08);
static_assert(offsetof(Building, digger_slots) == 0x16);
static_assert(offsetof(Building, request_flags) == 0x18);
static_assert(offsetof(Building, kind_bytes) == 0x19);
static_assert(offsetof(Building, site) == 0x19);
static_assert(offsetof(Building, workshop) == 0x19);
static_assert(offsetof(Building, buildup) == 0x21);
static_assert(offsetof(Building, guard) == 0x22);
static_assert(offsetof(Building, input_amount) == 0x24);
static_assert(offsetof(Building, input_next) == 0x2a);
static_assert(offsetof(Building, trade) == 0x34);
static_assert(offsetof(Building, hit_points) == 0x38);

// ---------------------------------------------------------------- Player
struct Player {
    std::int32_t active;             // 0x000 0 = not playing
    Race race;                       // 0x004
    std::int32_t flags;              // 0x008 bit 0: a big temple was destroyed, no more temple mana (BuildingDone, ExecuteCommands; savegame version 0x89+; was unk008)
    std::int32_t team;               // 0x00c team / alliance: fog of war, enemies and the presence maps compare it
    std::int32_t start_x;            // 0x010
    std::int32_t start_y;            // 0x014
    std::int32_t town_placed;        // 0x018 1 once PlaceTown gave the player its start town (AddPlayerTowns skips it; FindPlayerByField0C wants 0; was unk018)
    std::int32_t net_slot;           // 0x01c -1 in the constructor; the network id (ExecuteCommands 0xfe/0xff set it; the chat sends to bit net_slot)
    // 0x020: idle-settler list heads per type; entries 0..4 double as the
    // building request counters (use the accessors below for those).
    std::uint16_t settler_lists[kSettlerTypes];  // 0x020
    std::uint32_t soldier_strength;  // 0x080 recomputed every step by UpdateEnvironment from goods 10 (and 28 for race 1) in the areas; read by UpdateSoldier's damage (0x50f235), so probably the soldiers' fighting strength
    std::int32_t site_stamp;         // 0x084 0xffff at start, -1 per new building site (restarts at 0xffff below 60001); stored in the site's work_y
    std::int32_t chat_recipient;     // 0x088 1 = the chat line goes to this player (ProcessEvents F5/F6 and the players menu; player_info.cpp)
    std::int32_t mana;               // 0x08c
    std::int32_t mana_total;         // 0x090 added to with mana (temples, offerings); promotions (command 0x18) are paid from it; read by commands and the UI
    std::int32_t spell_mana[8];      // 0x094
    std::int32_t promotion_cost;     // 0x0b4 mana cost of the next soldier promotion (SetPromotionCost 0x508450; paid from mana_total by command 0x18)
    std::int32_t soldier_levels[3];  // 0x0b8 soldier level 0..2 per kind (swords, bows, pikes; command 0x18 raises them, new soldiers take them)
    // 0x0c4..0x0d4: recomputed by RecountPlayerPopulation (0x5104c0) in
    // UpdateEconomy; meanings partly guesses (re/structs.md).
    std::uint32_t population;        // 0x0c4 civilians (settler class 0 or 10..29)
    std::uint32_t population_limit;  // 0x0c8 limit_base + 10/30/100 per finished residence 0x1a/0x1b/0x1c
    std::uint32_t population_limit_base;  // 0x0cc +1 per civilian created by 0x50cb20 (probably)
    std::uint32_t carriers;          // 0x0d0 settlers of type 0
    std::uint32_t surplus_carriers;  // 0x0d4 carriers beyond the limit's share (0 if within)
    std::uint32_t surplus_carriers_marked;  // 0x0d8 carriers with flag 0x80 (UpdateSettlers job 1)
    std::uint16_t goods[kGoodsTypes];  // 0x0dc
    std::uint8_t map_revealed;       // 0x124 1 while spell 31 (SpellRevealMap) shows the map; Step ends it after 15 s
    std::uint8_t pad125[3];
    std::int32_t map_revealed_tick;  // 0x128 game tick of that spell
    std::int32_t soldiers_lost;      // 0x12c +1 per dying settler of class 1..9 (UpdateSettlers job 0x36, 0x4eef33); campaign mission 52 is won when players 1..3 together lost 350 (CheckGameEnd 0x511c50)
    std::int32_t civilians_lost;     // 0x130 +1 per dying settler of another class
    std::int32_t mission_state;      // 0x134 low 12 bits counted up by the spell handler 0x54a370; CheckGameEnd: mission 67 sets bit 0x1000 (local player) and needs bits 0..11 >= 10; mission 68 keeps a game tick in player 0's
    std::uint8_t unused138[0x10];    // 0x138
};
static_assert(sizeof(Player) == 0x148);
static_assert(offsetof(Player, settler_lists) == 0x20);
static_assert(offsetof(Player, mana) == 0x8c);
static_assert(offsetof(Player, spell_mana) == 0x94);
static_assert(offsetof(Player, population) == 0xc4);
static_assert(offsetof(Player, surplus_carriers_marked) == 0xd8);
static_assert(offsetof(Player, goods) == 0xdc);
static_assert(offsetof(Player, team) == 0x0c);
static_assert(offsetof(Player, site_stamp) == 0x84);
static_assert(offsetof(Player, mana_total) == 0x90);
static_assert(offsetof(Player, promotion_cost) == 0xb4);
static_assert(offsetof(Player, soldier_levels) == 0xb8);
static_assert(offsetof(Player, map_revealed) == 0x124);
static_assert(offsetof(Player, map_revealed_tick) == 0x128);
// Building request counters: settler_lists[0..4] = +0x20, +0x22, +0x24
// (total), +0x26, +0x28.

// ---------------------------------------------------------------- Trade
struct Trade {  // "Trad"; our "building extra"
    std::uint8_t kind;               // 0x00 0xff = free
    std::uint8_t mode;               // 0x01 1 at allocation; UpdateEconomy offers goods through slot list A (1) or B (2), 0 = off
    std::uint16_t route_x[4];        // 0x02 points 1..3 and the end (0xffff = unset)
    std::uint16_t route_y[4];        // 0x0a
    std::uint8_t ordered[kGoodsTypes];  // 0x12 units wanted per goods type (offered while coming differs)
    std::uint8_t coming[kGoodsTypes];  // 0x36 units on the way per goods type
};
static_assert(sizeof(Trade) == 0x5a);
static_assert(offsetof(Trade, route_y) == 0x0a);
static_assert(offsetof(Trade, ordered) == 0x12);
static_assert(offsetof(Trade, coming) == 0x36);

// ---------------------------------------------------------------- small records
// A timed event ("timer", the savegame label of chunk 14; was `Effect`):
// shots, spells and other delayed effects that UpdateEnvironment fires
// when the countdown runs out. Added by CGameData::AddTimer 0x4fefd0.
#pragma pack(push, 1)
struct Timer {  // table at world+0x36700
    std::uint16_t type;              // 0 = free
    std::uint16_t countdown;
    std::uint16_t params[8];
};
#pragma pack(pop)
static_assert(sizeof(Timer) == 0x14);

struct Event {  // ring at world+0x32878
    std::int32_t type, a, b, c;
};
static_assert(sizeof(Event) == 0x10);

struct PendingEvent {  // ring at world+0x2f990
    std::int32_t type, a, b;
};
static_assert(sizeof(PendingEvent) == 0x0c);

struct Notification {  // world+0x2d320, local player only
    std::int32_t type, x, y;
};
static_assert(sizeof(Notification) == 0x0c);

struct NotificationTimer {  // world+0x2e5e0
    std::int32_t countdown, x, y;
};
static_assert(sizeof(NotificationTimer) == 0x0c);

struct MapOffset {  // world+0x110a588
    std::int32_t dx, dy, distance, sector;
};
static_assert(sizeof(MapOffset) == 0x10);

// The goals of a map with victory conditions ("VictoryConditions" in the
// savegame, world+0x15394b1), checked by CLogicThread::CheckVictoryConditions
// (0x5145c0). Player numbers are colour slots outside campaigns (mapped to a
// player by CGameData::PlayerOfColour 0x4ffe00), else player numbers.
#pragma pack(push, 1)
struct VictoryPlace {  // a place the local player must own
    std::uint8_t active;             // 0x0
    std::uint16_t x;                 // 0x1
    std::uint16_t y;                 // 0x3
};
#pragma pack(pop)
static_assert(sizeof(VictoryPlace) == 5);

struct VictoryBuilding {  // a building that must be destroyed
    std::int8_t player;              // 0x0 -1 (0xff) = unused entry
    std::int8_t building_type;       // 0x1
};
static_assert(sizeof(VictoryBuilding) == 2);

#pragma pack(push, 1)
struct VictoryGoods {  // goods the local player must have lying in its areas
    std::uint16_t amount;            // 0x0 0 = unused entry
    std::int8_t good;                // 0x2
};
#pragma pack(pop)
static_assert(sizeof(VictoryGoods) == 3);

#pragma pack(push, 1)
struct VictoryConditions {
    std::uint8_t destroy_players;            // 0x00 on: the marked players must lose all military buildings
    std::uint8_t player_to_destroy[kPlayers];  // 0x01
    std::uint8_t destroy_buildings;          // 0x15 on: the listed buildings must be gone
    VictoryBuilding buildings[10];           // 0x16
    std::uint8_t hold_places;                // 0x2a on: the local player must own the places
    VictoryPlace places[5];                  // 0x2b
    std::uint8_t protect_players;            // 0x44 on: the players with a time must keep military buildings that long
    std::uint16_t protect_minutes[kPlayers];  // 0x45 0 = no condition for that player
    std::uint8_t collect_goods;              // 0x6d on: the local player must collect the goods
    VictoryGoods goods[3];                   // 0x6e
};
#pragma pack(pop)
static_assert(sizeof(VictoryConditions) == 0x77);
static_assert(offsetof(VictoryConditions, destroy_buildings) == 0x15);
static_assert(offsetof(VictoryConditions, hold_places) == 0x2a);
static_assert(offsetof(VictoryConditions, protect_players) == 0x44);
static_assert(offsetof(VictoryConditions, collect_goods) == 0x6d);

struct RevealPoint {  // world+0x14d28a8: a revealed spot (spell "EventReveal"?)
    std::uint8_t active;             // 0x00 0 = free
    std::uint8_t pad01[3];
    std::int32_t x;                  // 0x04
    std::int32_t y;                  // 0x08
    std::int32_t countdown;          // 0x0c steps left; at 0 the point goes (UpdateEnvironment)
};
static_assert(sizeof(RevealPoint) == 0x10);

struct TilePosition {  // tile rings
    std::uint16_t x, y;
};
static_assert(sizeof(TilePosition) == 4);

// A settler's claim on a goods pile (AddPileClaim 0x510770, from
// UpdateSettlers job 0x152; CountOtherPileClaims 0x510800 counts them).
struct PileClaim {  // world+0x1195dd4, 128 entries
    std::uint16_t pile;              // 0 with settler 0 = free
    std::uint16_t settler;
};
static_assert(sizeof(PileClaim) == 4);

struct PresenceBlock {  // 16 x 16 tiles
    std::uint8_t player[kPlayers];
};
static_assert(sizeof(PresenceBlock) == 0x14);

struct PlayerSiteCache {  // world+0x1196024
    std::uint8_t valid;
    std::uint8_t grid[31 * 31];
};
static_assert(sizeof(PlayerSiteCache) == 0x3c2);

// Map effects (our name; probably visual effects such as smoke or spell
// effects): the member object at world+0x14d2bc8 (Volker\LogicInit.cpp,
// constructor 0x5442c0); see map_effects.cpp.
struct MapEffect {  // constructors 0x543830 / 0x543880 (argument a<i>)
    std::uint32_t start_tick;        // 0x00 a1; 0 = free record
    std::int16_t duration;           // 0x04 a2 (ticks, signed in PositionAt)
    std::uint16_t anim_period;       // 0x06 a3 ticks per animation cycle (MakeDrawRecord: frame = first_frame + elapsed % period * frame_count / period)
    std::int32_t start_x;            // 0x08 a6 (pixels)
    std::int32_t start_y;            // 0x0c a7
    std::int32_t end_x;              // 0x10 a8 (gives the block list)
    std::int32_t end_y;              // 0x14 a9
    std::uint32_t start_tile_x;      // 0x18 a11 the tile it moves from (MapEffect::TileAt interpolates
    std::uint32_t start_tile_y;      // 0x1c a12  from the start tile to the end tile over its duration)
    std::uint32_t end_tile_x;        // 0x20 a13
    std::uint32_t end_tile_y;        // 0x24 a14
    std::int16_t arc;                // 0x28 a10 hop height (PositionAt)
    std::uint8_t pad2a[2];           // 0x2a never written (copied garbage)
    std::uint32_t graphic;           // 0x2c a15 graphics id (-1 default: none, MakeDrawRecord draws frame 0)
    std::uint16_t first_frame;       // 0x30 a16 (left alone by the default ctor)
    std::uint16_t frame_count;       // 0x32 a17
    std::uint32_t sound;             // 0x34 a20 the sound effect it plays (-1: none)
    std::uint8_t colour;             // 0x38 a18 the palette of its colour layer (0xff: no colour layer)
    std::uint8_t brightness;         // 0x39 a19 non-zero: overrides the fog brightness in the draw record
    std::uint8_t source_kind;        // 0x3a a4 what made it (0 = a building; MapEffects::RemoveMatching)
    std::uint8_t pad3b;              // 0x3b never written
    std::uint16_t source_id;         // 0x3c a5 its number (CrushBuilding removes a building's effects)
    std::uint8_t pad3e[2];           // 0x3e never written
    std::uint32_t list;              // 0x40 block list (cell) it is linked into
    std::uint32_t previous;          // 0x44 previous slot in that list
    std::uint32_t next;              // 0x48 next slot (0 = end)

    MapEffect* Construct(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                         std::uint32_t a11, std::uint32_t a12, std::uint32_t a13, std::uint32_t a14,
                         std::uint32_t a15, std::uint32_t a16, std::uint32_t a17, std::uint32_t a18,
                         std::uint32_t a19, std::uint32_t a20);
    MapEffect* DefaultConstruct();
    bool IsVisibleIn(std::int32_t tick, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
    void PositionAt(std::int32_t tick, std::int32_t* x, std::int32_t* y);
    std::uint32_t SetLinks(std::uint32_t list, std::uint32_t previous, std::uint32_t next);
    std::int32_t TileAt(std::uint32_t tick, std::int32_t* x, std::int32_t* y);

    std::uint32_t IsExpired(std::uint32_t tick);
    std::uint32_t Reset();

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(MapEffect) == 0x4c);
static_assert(offsetof(MapEffect, duration) == 0x04);
static_assert(offsetof(MapEffect, start_x) == 0x08);
static_assert(offsetof(MapEffect, end_x) == 0x10);
static_assert(offsetof(MapEffect, start_tile_x) == 0x18);
static_assert(offsetof(MapEffect, end_tile_y) == 0x24);
static_assert(offsetof(MapEffect, arc) == 0x28);
static_assert(offsetof(MapEffect, pad2a) == 0x2a);
static_assert(offsetof(MapEffect, graphic) == 0x2c);
static_assert(offsetof(MapEffect, first_frame) == 0x30);
static_assert(offsetof(MapEffect, brightness) == 0x39);
static_assert(offsetof(MapEffect, sound) == 0x34);
static_assert(offsetof(MapEffect, colour) == 0x38);
static_assert(offsetof(MapEffect, pad3b) == 0x3b);
static_assert(offsetof(MapEffect, source_kind) == 0x3a);
static_assert(offsetof(MapEffect, source_id) == 0x3c);
static_assert(offsetof(MapEffect, pad3e) == 0x3e);
static_assert(offsetof(MapEffect, list) == 0x40);
static_assert(offsetof(MapEffect, previous) == 0x44);
static_assert(offsetof(MapEffect, next) == 0x48);

struct MapEffectTable {  // records 1..4999 (0 unused)
    MapEffect records[5000];         // 0x00000
    std::uint32_t cell_heads[10000]; // 0x5cc60 list head per 256-pixel block (cell)
    std::int32_t slots_used;         // 0x668a0 highest slot handed out so far
    std::int32_t blocks_x;           // 0x668a4 blocks per row
    std::int32_t blocks_y;           // 0x668a8 blocks per column
    std::uint32_t expire_cursor;     // 0x668ac cell ExpireSome checks next (1..blocks_x * blocks_y)
    std::int32_t block_count_16;     // 0x668b0 blocks_x * blocks_y / 16
    std::int32_t width;              // 0x668b4 map width in pixels + margin
    std::int32_t height;             // 0x668b8 map height in pixels + margin

    std::int32_t CellOfPosition(std::int32_t x, std::int32_t y);
    void ExpireSome(std::uint32_t tick);
    std::uint32_t FindFreeSlot();
    std::uint32_t LinkIntoCell(std::uint32_t cell, std::uint32_t slot);
    void RemoveMatching(std::uint32_t kind, std::uint32_t id, std::uint32_t x, std::uint32_t y);
    void SetMapSize(std::int32_t a, std::int32_t b);
    void SpawnArrow(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                    std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);
    std::uint32_t SpawnProjectile(std::uint32_t a1, std::uint32_t kind, std::uint32_t b3, std::uint32_t b4,
                                  std::uint32_t b5, std::uint32_t b6, std::uint32_t b7, std::uint32_t b8,
                                  std::uint32_t b9, std::uint32_t b10);
    std::uint32_t SpawnProjectile0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                   std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8,
                                   std::uint32_t a9);
    std::uint32_t SpawnProjectile1(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                   std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8,
                                   std::uint32_t a9);
    std::uint32_t SpawnProjectile2(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                   std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8,
                                   std::uint32_t a9);
    void Spawn_544630(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                      std::uint32_t a6, std::uint32_t a7, std::uint32_t a8);
    void Spawn_5449f0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                      std::uint32_t a6, std::uint32_t a7, std::uint32_t a8);
    void Spawn_544dc0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                      std::uint32_t a6, std::uint32_t a7);
    std::uint32_t Spawn_544e70(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                               std::uint32_t a5, std::uint32_t a6, std::uint32_t a7);
    void Spawn_544f20(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    void Spawn_544f80(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    void Spawn_545070(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    void Spawn_5450d0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
    void Spawn_545120(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t arg4, std::uint32_t arg5);
    std::uint32_t Spawn_545860(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t arg4,
                               std::uint32_t arg5, std::uint32_t arg6, std::uint32_t arg7, std::uint32_t arg8,
                               std::uint32_t arg9);

    std::uint32_t Add(const MapEffect* effect);
    std::uint32_t Unlink(std::uint32_t slot);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(MapEffectTable) == 0x668bc);
static_assert(offsetof(MapEffectTable, cell_heads) == 0x5cc60);
static_assert(offsetof(MapEffectTable, slots_used) == 0x668a0);
static_assert(offsetof(MapEffectTable, blocks_x) == 0x668a4);
static_assert(offsetof(MapEffectTable, blocks_y) == 0x668a8);
static_assert(offsetof(MapEffectTable, block_count_16) == 0x668b0);
static_assert(offsetof(MapEffectTable, width) == 0x668b4);
static_assert(offsetof(MapEffectTable, height) == 0x668b8);

struct Ring1000Indices {
    std::uint32_t read, write;
};

// ---------------------------------------------------------------- CGameData
// RTTI base: Win32::CObject (re/classes.json; the constructor 0x4fc990
// calls CObject's 0x610320 first, the destructor 0x4fce80 CObject's
// 0x610330 last).
#pragma pack(push, 1)
struct CGameDataFields : framework::CObject {
    // vptr                                                 // 0x0000000 (CObject's; CGameData's vtable 0x658c18)
    std::int32_t statistics_kernel[13];                     // 0x0000004
    std::uint8_t statistics[kPlayers][kGoodsTypes][256];    // 0x0000038 ProdStatArray
    std::uint16_t chart[256];                               // 0x002d038 (UI) the smoothed statistics curve (BuildStatisticsChart)
    std::uint16_t chart_max;                                // 0x002d238 its largest value, or the first axis scale
    std::int16_t chart_axis[5];                             // 0x002d23a the chosen axis scale: top value and 4 grid lines
    std::int32_t chart_selection;                           // 0x002d244 (UI)
    std::int32_t objective_timeout;                         // 0x002d248
    std::int32_t end_warning_minutes;                       // 0x002d24c 10: Step shows "Spiel endet in %u min" this long before objective_timeout
    std::uint8_t counters_disabled;                         // 0x002d250
    std::uint8_t pad2d251[3];
    std::int32_t camera_drawn_x, camera_drawn_y;            // 0x002d254 (UI)
    std::int32_t camera_x, camera_y;                        // 0x002d25c (UI)
    std::int32_t redraw;                                    // 0x002d264 (UI)
    std::int32_t ui_2d268[3];                               // 0x002d268
    std::int32_t random_map_symmetry;                       // 0x002d274 symmetry argument of the random map generator (CGameData::GenerateRandomMap); read by the player placement 0x5074b0
    std::int32_t minimap_ready;                             // 0x002d278
    std::int32_t refresh_ui;                                // 0x002d27c
    std::int32_t draw_flag_2d280;
    std::int32_t ui_selection_mode;                         // 0x002d284
    std::int32_t ui_selection_param1, ui_selection_param2;  // 0x002d288
    std::int32_t ui_2d290[2];                               // 0x002d290..0x002d294
    std::int32_t ui_special_menu;                           // 0x002d298 special menu of a settler group (UpdateGroupMenu)
    std::int32_t ui_2d29c;                                  // 0x002d29c
    std::int32_t ui_2d2a0;                                  // 0x002d2a0
    std::int32_t ui_2d2a4[9];                               // 0x002d2a4..0x002d2c4
    std::int32_t notification_blink;                        // 0x002d2c8 (UI) bits for the draw thread, PrepareDrawData 0x51f110
    std::int32_t notification_icon;                         // 0x002d2cc icon of the notification jumped to last (GoToNotification)
    std::uint32_t map_size;                                 // 0x002d2d0
    std::int32_t local_player;                              // 0x002d2d4
    std::int32_t command_attempts;                          // 0x002d2d8 Step adds 4 before every ExecuteCommands attempt; the UI tests bit 0x20 (blinking)
    std::uint16_t random_state[3];                          // 0x002d2dc
    std::uint8_t pad2d2e2[2];
    std::int32_t last_search_x, last_search_y;              // 0x002d2e4 (volatile)
    std::int32_t unused2d2ec;
    std::int32_t ui_cursor_mode;                            // 0x002d2f0
    std::uint32_t landscape_x, landscape_y;                 // 0x002d2f4 cursor of UpdateEnvironment's landscape pass
    std::uint32_t landscape_step;                           // 0x002d2fc added to landscape_x per tile
    std::uint8_t search_generation;                         // 0x002d300
    std::uint8_t draw_call_counter;                         // 0x002d301 (volatile)
    std::uint8_t pad2d302[2];
    std::int32_t tutorial_wait;                             // 0x002d304 (saved) ticks until the tutorial goes on (StartTutorialWait 0x515af0: 100000)
    std::int32_t tutorial_step;                             // 0x002d308 (saved) the tutorial step (CLogicThread::AdvanceTutorialStep, table 0x72faf0)
    std::int32_t unused2d30c, unused2d310;
    std::int32_t jump_return_x, jump_return_y;              // 0x002d314 screen-centre tile before the first of a series of
                                                            //           notification jumps (GoToNotification; 0 = none)
    std::uint32_t jump_tick;                                // 0x002d31c game tick of the last notification jump
    Notification notifications[4][100];                     // 0x002d320
    NotificationTimer notification_timers[42][10];          // 0x002e5e0
    PendingEvent pending_events[1000];                      // 0x002f990
    Ring1000Indices pending_event_index;                    // 0x0032870
    Event events[1000];                                     // 0x0032878
    Ring1000Indices event_index;                            // 0x00366f8
    Timer timers[10000];                                    // 0x0036700 "timer" (was effects)
    std::uint32_t timer_high_water;                         // 0x0067440
    Tile tiles[kMapRowTiles][kMapRowTiles];                 // 0x0067444 [x][y]
    std::uint32_t warmap_max_player;                        // 0x0de7444 (was presence_max_player)
    PresenceBlock warmap_a[48][48];                         // 0x0de7448 "warmap" (chunk 16; was presence_a)
    PresenceBlock warmap_b[48][48];                         // 0x0df2848 (was presence_b)
    TilePosition tile_ring[10000];                          // 0x0dfdc48
    Ring1000Indices tile_ring_index;                        // 0x0e07888
    TilePosition tile_ring2[10000];                         // 0x0e07890
    Ring1000Indices tile_ring2_index;                       // 0x0e114d0
    std::uint32_t walk_region_high_water;                   // 0x0e114d8
    std::uint8_t walk_region_used[256];                     // 0x0e114dc
    std::uint32_t area_high_water;                          // 0x0e115dc
    std::uint32_t ids4096_high_water;                       // 0x0e115e0
    std::uint8_t ids4096_used[4096];                        // 0x0e115e4
    std::uint32_t wide_region_high_water;                   // 0x0e125e4
    std::uint8_t wide_region_used[8192];                    // 0x0e125e8
    Area areas[4096];                                       // 0x0e145e8
    Trade trades[1000];                                     // 0x10f45e8
    std::uint32_t trade_high_water;                         // 0x110a578
    std::uint32_t counter_110a57c;                          // 0x110a57c
    std::uint32_t fog_cycle;                                // 0x110a580 0..55 (fog_of_war.cpp)
    std::uint32_t minimap_cycle;                            // 0x110a584 0..63
    MapOffset offsets[20000];                               // 0x110a588
    PresenceBlock territory_scratch[101][101];              // 0x1158788
    std::uint16_t active_settlers[kPlayers][10][100];       // 0x118a47c "activesettlers" (chunk 12; was player_lists)
    std::int32_t active_settler_counts[kPlayers][10];       // 0x11940bc (was player_list_lengths)
    Player players[kPlayers];                               // 0x11943dc
    std::int32_t per_player_1195d7c[kPlayers];              // 0x1195d7c
    std::uint8_t objectives_enabled;                        // 0x1195dcc new game objectives ("NGO") on
    std::uint8_t objectives[7];                             // 0x1195dcd the chosen objective ids (0x4ffbc0)
    PileClaim pile_claims[128];                             // 0x1195dd4 ring, cursor g_pileClaimsCursor
    Race player_races[kPlayers];                            // 0x1195fd4
    PlayerSiteCache site_cache[kPlayers][30];               // 0x1196024 "diggertab" (chunk 10, with the next)
    std::uint8_t digger_footprints[2][31 * 31];             // 0x1222ed4 saved too (was footprint_scratch)
    std::uint16_t minimap[0xa900];                          // 0x1223656
    std::uint8_t pad1238856[2];
    std::uint32_t pile_high_water;                          // 0x1238858
    Pile piles[32000];                                      // 0x123885c
    std::uint32_t settler_high_water;                       // 0x12a5e5c
    Settler settlers[32000];                                // 0x12a5e60
    std::uint32_t building_high_water;                      // 0x1499e60
    Building buildings[4000];                               // 0x1499e64
    std::int32_t reveal_point_high_water;                   // 0x14d28a4 (signed: -1 = none)
    RevealPoint reveal_points[50];                          // 0x14d28a8
    MapEffectTable map_effects;                             // 0x14d2bc8
    std::uint32_t ui_feedback[10];                          // 0x1539484
    std::uint32_t ui_feedback_count;                        // 0x15394ac
    std::uint8_t flag15394b0;                               // 0x15394b0
    VictoryConditions victory_conditions;                   // 0x15394b1
    std::int32_t reciprocal[768];                           // 0x1539528 0x10000 / i
};
#pragma pack(pop)

}  // namespace layout

// The world object. All fields are in layout::CGameDataFields (same size and
// offsets); CGameData adds its methods, defined in game/world_methods.h
// (include game/world.h to call them). A real C++ virtual class
// (docs/virtual_classes_plan.md) whose bodies are in world/game_data_ctor.cpp
// and world/world_object.cpp. Tests, the emulator harness and copies of a
// world use raw memory of its size, never a C++ object: building one clears
// the whole world and the globals that belong to it.
struct CGameData : layout::CGameDataFields {
    CGameData();                          // 0x4fc990
    CGameData(const CGameData&) = delete;
    virtual ~CGameData() noexcept(false);  // 0x4fce80; slot 0: 0x4fce60

    void AddBuildingGoodsRequest(std::uint32_t building, std::uint32_t goods, std::uint32_t amount,
                                 std::uint32_t condition);
    void AddGoodsToPile(std::uint32_t pile);
    void AddPileClaim(std::uint32_t settler, std::uint32_t pile);
    void AddPlayerCounter(std::uint32_t player, std::uint32_t index, std::uint32_t amount);
    void AddPlayerTowns();
    void AddStatistic(std::uint32_t player, std::uint32_t category, std::uint32_t amount);
    void AddTilePileToArea(std::uint32_t x, std::uint32_t y);
    void AddTileTraffic(std::uint32_t x, std::uint32_t y);
    std::uint32_t AllocArea(std::uint32_t player);
    std::uint32_t AllocBuildingExtra(std::uint32_t value);
    std::uint32_t AreOffsetTilesClear(std::uint32_t x, std::uint32_t y, std::uint32_t count);
    std::uint32_t AssignTileToArea(std::uint32_t x, std::uint32_t y, std::uint32_t area);
    void AssignWord16RegionsAround(std::uint32_t x, std::uint32_t y);
    void BlockTile(std::uint32_t x, std::uint32_t y);
    void BlockTileAndMoveSettler(std::uint32_t x, std::uint32_t y);
    void BuildOffsetTable();
    void BuildRegionsAndAreas();
    std::uint32_t BuildStatisticsChart(std::uint32_t player, std::uint32_t category);
    std::uint32_t BuildingInputWord24(std::uint32_t building, std::uint32_t goods);
    std::uint32_t BuildingInputWord2A(std::uint32_t building, std::uint32_t goods);
    std::uint32_t BuildingPileHasGoods(std::uint32_t building, std::uint32_t slot);
    std::uint32_t CanSettlerEnterTile(std::uint32_t x, std::uint32_t y, std::uint32_t player,
                                      std::uint32_t settlerType);
    std::uint32_t CanTerrainsBorder(const TerrainGrid* arg1, std::uint32_t a, std::uint32_t b);
    void ChooseNewGameObjectives();
    void ClearBuildingFootprint(std::uint32_t number);
    void ClearDiagonalTileByteB(std::uint32_t flags);
    void ClearPlayerListLengths();
    void ClearSettlerJob(std::uint32_t settler);
    void ClearSightSlice(std::uint32_t first);
    void ClearTileOwner(std::uint32_t x, std::uint32_t y);
    CGameData* Construct();
    std::uint32_t CountAreaSettlersOfClass0(std::uint32_t area);
    std::uint32_t CountAreaSettlersOfType(std::uint32_t area, std::uint32_t type);
    std::uint32_t CountBuildings(std::uint32_t player, std::uint32_t type);
    std::uint32_t CountBuildingsWithFlag21Clear(std::uint32_t player, std::uint32_t type);
    std::uint32_t CountBuildingsWithWord8(std::uint32_t player, std::uint32_t type);
    std::uint32_t CountDownTimers();
    std::uint32_t CountListSettlersNear(std::uint32_t first, std::uint32_t maxDistance, std::uint32_t x,
                                        std::uint32_t y, std::uint32_t value);
    std::uint32_t CountOtherPileClaims(std::uint32_t settler, std::uint32_t pile);
    std::uint32_t CountSettlers(std::uint32_t player, std::uint32_t type);
    std::uint32_t CountSettlersWithJob(std::uint32_t player, std::uint32_t job);
    std::uint32_t CreatePile(std::uint32_t x, std::uint32_t y, std::uint32_t goods, std::uint32_t amount,
                             std::uint32_t kind);
    std::uint32_t CrushBuilding(std::uint32_t number);
    void DecayTraffic(std::uint32_t x, std::uint32_t y);
    std::uint32_t DecideNgoOutcome();
    CGameData* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void DestroyBuildingAt(std::uint32_t x, std::uint32_t y);
    void DispatchPileCarrier(std::uint32_t number);
    void DropGoodNear(std::uint32_t good, std::uint32_t amount, std::uint32_t x, std::uint32_t y);
    void DropInputPile(std::uint32_t number);
    void DropOutputPile(std::uint32_t number);
    void DropStoragePile(std::uint32_t number);
    void DumpTableToFile(const std::uint8_t* start, const std::uint8_t* end, std::uint32_t kind);
    void EnterBuildingSlot(std::uint32_t settler);
    void ExecuteSpell(std::uint32_t player, std::int32_t x, std::int32_t y, std::uint32_t a4, std::uint32_t spell);
    void ExpandTerrain(std::uint32_t terrain, std::uint32_t into);
    void FetchGoodsToTradeBuilding(std::uint32_t area, std::uint32_t building, std::uint32_t goods);
    std::uint32_t FindFreeId256();
    std::uint32_t FindFreeId4096();
    std::uint32_t FindFreeId8192();
    std::uint32_t FindNearbyOwnCatapult(std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    std::uint32_t FindPlayerByField0C(std::uint32_t value);
    std::uint32_t FinishInitialising();
    void FloodAssignMarkedTiles(std::uint32_t x, std::uint32_t y, std::uint32_t area, std::uint32_t player);
    void FloodFillTileByte10(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void FloodFillTileWord16(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void FloodMarkAreaTerrain5To7(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void FloodMoveArea(std::uint32_t x, std::uint32_t y, std::uint32_t newArea);
    void FloodSetByte10MarkedTiles(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void FloodSetWord16RoomyTiles(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void GenerateRandomMap(std::uint32_t seed, std::int32_t mapSize, std::uint32_t symmetry);
    std::uint32_t GoodsRequestPriority(std::uint32_t amount, std::uint32_t coming);
    std::uint32_t GrowTerrain(std::uint32_t from, std::uint32_t into, std::uint32_t percent);
    std::uint32_t HasAtMostTwoType70Neighbours(std::uint32_t x, std::uint32_t y);
    std::uint32_t HasManaForSpell(std::uint32_t player, std::uint32_t spell);
    void InitAfterMapLoad();
    void InitArea(std::uint32_t area, std::uint32_t player);
    void InitPlayerInfo();
    std::uint32_t InitReciprocals();
    void InitStatisticsKernel();
    std::uint32_t InitTileShadesAndMapEdge();
    std::uint32_t IsClearOfType70Nearby(std::uint32_t x, std::uint32_t y);
    std::uint32_t IsFreeOfCatapultsNearby(std::uint32_t x, std::uint32_t y);
    std::uint32_t IsFreeSmallTowerSite(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    std::uint32_t IsGameOutcome1(std::uint32_t arg1);
    std::uint32_t IsGoodStartPosition(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t attempts);
    std::uint32_t IsInsideMapBorder(std::uint32_t x, std::uint32_t y);
    std::uint32_t IsNeighbourhoodByte9Clear(std::uint32_t x, std::uint32_t y);
    std::uint32_t IsNeighbourhoodTerrain(std::uint32_t x, std::uint32_t y, std::uint32_t terrain);
    bool IsNgoObjectiveChosen(std::uint32_t id);
    std::uint32_t IsOtherPlayerNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t player);
    std::uint32_t IsSettlerJob01Or37(std::uint32_t job);
    std::uint32_t IsSpellTarget(std::uint32_t settler);
    std::uint32_t IsStationaryJob(std::uint32_t job);
    std::uint32_t IsTransformableTerrain(std::uint32_t kind, std::uint32_t terrain);
    std::uint32_t IsUiField298(std::uint32_t value);
    std::uint32_t IsUiSelectionMode(std::uint32_t mode);
    std::uint32_t IsUiSelectionMode4Field298Is2();
    std::uint32_t IsUiSelectionParam1(std::uint32_t value);
    std::uint32_t IsUiSelectionParam2(std::uint32_t value);
    std::uint32_t IsWalkingJob(std::uint32_t job);
    std::uint32_t JobAfter01Or37(std::uint32_t job);
    void JoinAreasAtTile(std::uint32_t x, std::uint32_t y);
    void LeaveBuildingSlot(std::uint32_t settlerId);
    void LoadMap(fileformats::CMapFile* file, const std::uint32_t* slotToPlayer);
    void LogPlayerLandResources(std::uint32_t player);
    void LosePileOnTile(std::uint32_t x, std::uint32_t y);
    void MakeFieldTile(std::uint32_t x, std::uint32_t y);
    void MakePileEmpty(std::uint32_t pile);
    void MarkBuildingSight(std::uint32_t first);
    void MarkRevealPointsSight();
    void MarkSettlerSight(std::uint32_t first);
    void MarkTerrainEdge(std::uint32_t terrain);
    void MergeAreaContents(std::uint32_t into, std::uint32_t from);
    void MergeTileByte10Regions(std::uint32_t x, std::uint32_t y);
    void MergeTileWord16Regions(std::uint32_t x, std::uint32_t y);
    void MinerJobDig(std::uint32_t settler);
    void MinerJobEnter(std::uint32_t settler);
    void MinerJobFood(std::uint32_t settler);
    void MoveAreaContents(std::uint32_t oldArea, std::uint32_t newArea);
    void MoveSettlerToBuildingTileA(std::uint32_t settler);
    void MoveSettlerToBuildingTileB(std::uint32_t settler);
    void MoveTileToAreaAndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t oldArea, std::uint32_t newArea);
    std::uint32_t NextTransformTerrain(const TerrainGrid* grid, std::uint32_t from, std::uint32_t arg3);
    std::uint32_t NotifyLocalPlayer(std::uint32_t player, std::uint32_t type, std::uint32_t x, std::uint32_t y);
    void OpenDockLineTile(std::uint32_t x, std::uint32_t y, std::uint32_t player);
    void PayForSpell(std::uint32_t player, std::uint32_t spell);
    void PileDecAmountComing(std::uint32_t pile);
    void PileDecAmountLeaving(std::uint32_t pile);
    void PileIncAmountComing(std::uint32_t pile);
    void PileIncAmountLeaving(std::uint32_t pile);
    std::uint32_t PileNeighbourBuildingByteE(std::uint32_t pile);
    void PlaceTown(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    std::uint32_t PlanSiteLevelling(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t player,
                                    std::uint32_t height);
    std::int32_t PlayerOfColour(std::uint32_t colour);
    void PrepareLoadedTerrain();
    std::uint32_t PushUiFeedback(std::uint32_t value);
    void QueueEvent(std::uint32_t type, std::uint32_t a, std::uint32_t b, std::uint32_t c);
    void QueueMarkedTile(std::uint32_t x, std::uint32_t y, std::uint32_t player);
    void QueueMarkedTileNoOwner(std::uint32_t x, std::uint32_t y);
    void QueueMarkedTileTerrain5To7(std::uint32_t x, std::uint32_t y);
    void QueueMarkedTileWithRoom(std::uint32_t x, std::uint32_t y);
    void QueuePendingEvent(std::uint32_t type, std::uint32_t a, std::uint32_t b);
    std::uint32_t RandomBelow6();
    void RebuildFogOfWar();
    void RecountPlayerGoods();
    void RecountPlayerPopulation();
    void ReleaseBuildingExtraTiles(std::uint32_t building);
    void ReleaseSiteWorkers(std::uint32_t number);
    void ReleaseSpellTarget(std::uint32_t settler);
    void RemoveBuildingFromAreaRequests(std::uint32_t building);
    void RemoveBuildingFromTiles(std::uint32_t buildingId);
    void RemoveBuildingGoods(std::uint32_t number);
    void RemovePileFromTile(std::uint32_t pile);
    void RemoveSettlerFromLists(std::uint32_t settler);
    void RemoveTileFromArea(std::uint32_t x, std::uint32_t y);
    std::uint32_t ReplaceTerrainF3(std::uint32_t newType);
    void ReplaceTerrainNextTo(std::uint32_t terrain, std::uint32_t neighbour, std::uint32_t replacement);
    std::uint32_t ReplaceTerrainType(std::uint32_t oldType, std::uint32_t newType);
    void ReplaceTileByte10AndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t expected, std::uint32_t value);
    void ReplaceTileWord16AndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t expected, std::uint32_t value);
    std::uint32_t RequestSettlerForBuilding(std::uint32_t number, std::uint32_t type);
    void ResetCivilianOnTile(std::uint32_t x, std::uint32_t y);
    void ResetSettlerToIdle(std::uint32_t settlerNumber);
    void RestoreSettlerAnimation(std::uint32_t settler);
    void ScatterObjectGroups(std::uint32_t required, std::uint32_t low, std::uint32_t high, std::uint32_t density,
                             std::uint32_t blockMode, std::uint32_t extra);
    std::uint32_t ScatterObjects(std::uint32_t required, std::uint32_t object, std::uint32_t density,
                                 std::uint32_t blockMode, std::uint32_t extra);
    void ScatterTerrainNear(std::uint32_t required, std::uint32_t terrain, std::uint32_t density);
    void ScatterTileByte11(std::uint32_t base, std::uint32_t density);
    std::uint32_t ScreenCenterTileX();
    std::uint32_t ScreenCenterTileY();
    void SendNearestSettlerToBuilding(std::uint32_t building);
    void SendNearestSettlerToPile(std::uint32_t pile, std::uint32_t player, std::uint32_t building);
    std::uint32_t SendNearestWorkerToBuilding(std::uint32_t building, std::uint32_t list, std::uint32_t maxDistance);
    void SetAreaBuildingSlotA(std::uint32_t building, std::uint32_t slot);
    void SetAreaBuildingSlotB(std::uint32_t building, std::uint32_t slot);
    void SetBuildingInputWord24(std::uint32_t building, std::uint32_t goods, std::uint32_t value);
    void SetBuildingInputWord2A(std::uint32_t building, std::uint32_t goods, std::uint32_t value);
    void SetDiagonalTileByteB(std::uint32_t flags);
    void SetOwnerOfFreeTile(std::uint32_t x, std::uint32_t y, std::uint32_t owner);
    void SetPileGood(std::uint32_t pile, std::uint32_t good);
    void SetSettlerAnimation(std::uint32_t settler, std::uint32_t kind);
    void SetSettlerSavedAnimation(std::uint32_t settler, std::uint32_t kind);
    void SetSettlerTarget(std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    void SetSoldierAnimationInBuilding(std::uint32_t settler);
    void SetTileAreaMarked(std::uint32_t x, std::uint32_t y, std::uint32_t value);
    void SetTowerSoldierAnimation(std::uint32_t settler);
    std::uint32_t SettlerGroup(std::uint32_t settler);
    void ShiftStatistics();
    void SpawnSettlersAround(std::uint32_t count, std::uint32_t type, std::uint32_t player, std::uint32_t x,
                             std::uint32_t y);
    void SpawnSettlersOnWater(std::uint32_t count, std::uint32_t type, std::uint32_t player, std::uint32_t x,
                              std::uint32_t y);
    void SpawnSpellEffects(std::uint32_t arg1, std::int32_t x, std::int32_t y, std::uint32_t arg4,
                           std::uint32_t spell);
    void SpellAddFish(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellBurnTrees(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellConvertGoods(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    void SpellConvertSettlers(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    void SpellCreateStones(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellDisarmBowmen(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    void SpellGatherUnits(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t centreSettler);
    void SpellGodlyGoods(std::uint32_t player, std::uint32_t x, std::uint32_t y);
    void SpellGoodsBan(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t settler);
    void SpellGoodsSummon(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t settler);
    void SpellGrowCrops(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellHalveResources(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellMarkSoldiers(std::uint32_t player, std::int32_t x, std::int32_t y, std::uint32_t spell);
    void SpellRevealMap(std::uint32_t player);
    void SpellRevealSpot(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SpellTeleportEnemies(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t centreSettler);
    void SpellTransformLand(std::uint32_t player, std::int32_t x, std::int32_t y, std::uint32_t spell);
    void SpellTreeCurse(std::uint32_t player, std::int32_t x, std::int32_t y);
    void SplitAreaAtTile(std::uint32_t x, std::uint32_t y);
    void SplitTileByte10Region(std::uint32_t x, std::uint32_t y);
    void SplitTileWord16Region(std::uint32_t x, std::uint32_t y);
    std::uint32_t SplitWord16RegionsAround(std::uint32_t x, std::uint32_t y);
    std::uint32_t SpreadTerrainRandomly(std::uint32_t from, std::uint32_t neighbour, std::uint32_t to,
                                        std::uint32_t percent);
    void SpreadTerrainTransform(TerrainGrid* grid, std::uint32_t gx, std::uint32_t gy);
    void StartTutorialWait();
    std::uint32_t StealGoodFromPile(std::uint32_t pile);
    void TakeBuildingExtraTiles(std::uint32_t building);
    void TakeGoodFromPile(std::uint32_t pile);
    std::uint32_t TileShade(std::uint32_t x, std::uint32_t y);
    std::uint32_t TileSlope(std::uint32_t x, std::uint32_t y);
    std::uint32_t TransformTerrainAround(std::uint32_t kind, std::int32_t x, std::int32_t y);
    std::uint32_t TutorialWaitDone();
    void UnblockCastleTiles();
    void UnblockTile(std::uint32_t x, std::uint32_t y);
    std::uint32_t UpdateAllBorderFlags();
    void UpdateBorderFlagsAround(std::uint32_t x, std::uint32_t y);
    std::uint32_t UpdateEconomy();
    void UpdateEnvironment();
    void UpdateFogSlice(std::uint32_t slice);
    void UpdateMinimapSlice(std::uint32_t slice);
    std::uint32_t UpdateSettlers();
    void UpdateShadeAround(std::uint32_t x, std::uint32_t y);
    std::uint32_t UpdateSoldier(std::uint32_t settler);
    std::uint32_t WalkSettler(std::uint32_t settler);
    void WearPath(std::uint32_t x, std::uint32_t y);

    std::uint32_t AddBuildingSite(std::uint32_t x, std::uint32_t y, std::uint32_t player, std::uint32_t type);
    void AddTimer(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                  std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);
    void BlockBuildingLine(std::uint32_t number);
    std::uint32_t BuildMinimap();
    void BuildingDone(std::uint32_t buildingId);
    std::uint32_t CenterCameraOnLocalPlayer();
    std::uint32_t CenterCameraOnTile(std::uint32_t x, std::uint32_t y);
    void ChangePileGood(std::uint32_t pile, std::uint32_t good);
    std::uint32_t CheckBuildingSite(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t player,
                                    std::uint32_t mode);
    std::uint32_t ClampCamera();
    void ClearAreaGoodsSettings1D2(std::uint32_t area);
    void ClearBuildingFlag02(std::uint32_t b);
    void ClearBuildingFlag04(std::uint32_t b);
    void ClearBuildingFlag08(std::uint32_t b);
    void ClearBuildingFlag10(std::uint32_t b);
    std::uint32_t CreateSettler(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t player);
    void CreateSevenTileUnit(std::uint32_t type, std::uint32_t player, std::uint32_t x, std::uint32_t y);
    std::uint32_t GoToNotification(std::uint32_t list);
    std::uint32_t IsOnMap(std::uint32_t x, std::uint32_t y);
    std::uint32_t MinimapPixel(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1);
    void NextSearchGeneration();
    std::uint32_t PickHitArea(std::int32_t x, std::int32_t y);
    void PlaceDockLine(std::uint32_t number, std::uint32_t x, std::uint32_t y);
    std::uint32_t PlaceSettlerNear(std::uint32_t settler, std::uint32_t x, std::uint32_t y);
    std::uint16_t Random();
    void RecalculateTerritory(std::uint32_t x, std::uint32_t y);
    void RecallBuildingCarriers(std::uint32_t building);
    void RecallCarriersOfOtherSites(std::uint32_t building);
    void RecallSiteCarriers(std::uint32_t building);
    void ResetAreaConditionCounters(std::uint32_t area, std::uint32_t kind);
    std::uint32_t SeenObjectAt(std::uint32_t x, std::uint32_t y);
    void SetBuildingFlag02(std::uint32_t b);
    void SetBuildingFlag04(std::uint32_t b);
    void SetBuildingFlag08(std::uint32_t b);
    void SetBuildingFlag10(std::uint32_t b);
    void SetPromotionCost(std::uint32_t player);
    std::uint32_t SettlerStartHealth(std::uint32_t settler);
    std::uint32_t SubtractPlayerCounter(std::uint32_t player, std::uint32_t index, std::uint32_t amount);
    void TileAtScreenPoint(std::int32_t screenX, std::int32_t screenY);
    std::uint32_t TileScreenX(std::uint32_t x, std::uint32_t y);
    std::uint32_t TileScreenY(std::uint32_t x, std::uint32_t y);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};

static_assert(sizeof(void*) != 4 || sizeof(CGameData) == 0x153a128, "size passed to operator new in OnStart");
static_assert(sizeof(void*) != 4 || offsetof(CGameData, statistics) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, chart) == 0x2d038);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, chart_axis) == 0x2d23a);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, objective_timeout) == 0x2d248);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, counters_disabled) == 0x2d250);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, camera_x) == 0x2d25c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, redraw) == 0x2d264);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, minimap_ready) == 0x2d278);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_selection_mode) == 0x2d284);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_special_menu) == 0x2d298);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_2d29c) == 0x2d29c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_2d2a4) == 0x2d2a4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, notification_blink) == 0x2d2c8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, map_size) == 0x2d2d0);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, local_player) == 0x2d2d4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, random_state) == 0x2d2dc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, last_search_x) == 0x2d2e4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_cursor_mode) == 0x2d2f0);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, search_generation) == 0x2d300);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tutorial_wait) == 0x2d304);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tutorial_step) == 0x2d308);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, jump_return_x) == 0x2d314);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, jump_tick) == 0x2d31c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, notification_icon) == 0x2d2cc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, notifications) == 0x2d320);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, notification_timers) == 0x2e5e0);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, pending_events) == 0x2f990);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, pending_event_index) == 0x32870);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, events) == 0x32878);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, event_index) == 0x366f8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, timers) == 0x36700);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, timer_high_water) == 0x67440);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tiles) == 0x67444);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, warmap_max_player) == 0xde7444);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, warmap_a) == 0xde7448);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, warmap_b) == 0xdf2848);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tile_ring) == 0xdfdc48);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tile_ring_index) == 0xe07888);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, tile_ring2) == 0xe07890);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, walk_region_high_water) == 0xe114d8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, walk_region_used) == 0xe114dc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, area_high_water) == 0xe115dc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ids4096_used) == 0xe115e4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, wide_region_used) == 0xe125e8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, areas) == 0xe145e8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, trades) == 0x10f45e8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, trade_high_water) == 0x110a578);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, fog_cycle) == 0x110a580);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, landscape_step) == 0x2d2fc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, offsets) == 0x110a588);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, territory_scratch) == 0x1158788);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, active_settlers) == 0x118a47c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, active_settler_counts) == 0x11940bc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, players) == 0x11943dc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, end_warning_minutes) == 0x2d24c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, random_map_symmetry) == 0x2d274);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, command_attempts) == 0x2d2d8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, objectives_enabled) == 0x1195dcc);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, objectives) == 0x1195dcd);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, pile_claims) == 0x1195dd4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, player_races) == 0x1195fd4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, site_cache) == 0x1196024);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, digger_footprints) == 0x1222ed4);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, minimap) == 0x1223656);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, pile_high_water) == 0x1238858);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, piles) == 0x123885c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, settler_high_water) == 0x12a5e5c);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, settlers) == 0x12a5e60);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, building_high_water) == 0x1499e60);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, buildings) == 0x1499e64);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, reveal_points) == 0x14d28a8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, map_effects) == 0x14d2bc8);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_feedback) == 0x1539484);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, ui_feedback_count) == 0x15394ac);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, victory_conditions) == 0x15394b1);
static_assert(sizeof(void*) != 4 || offsetof(CGameData, reciprocal) == 0x1539528);

// ---------------------------------------------------------------- tile helpers
// Tile (x, y) is world->tiles[x][y]. Some original functions instead carry a
// tile as a 32-bit byte offset from the world (0x67444 + (x * 0x300 + y) *
// 24) and step it by +-0x4800 / +-0x18, reading tiles before or after the
// map (other world fields) near the edges; the arithmetic wraps at 2^32.
// These helpers keep that arithmetic explicit and identical.
constexpr std::uint32_t kTileBytes = sizeof(layout::Tile);                   // y + 1
constexpr std::uint32_t kTileRowBytes = layout::kMapRowTiles * sizeof(layout::Tile);  // x + 1

// Byte offset of tile (x, y) from the start of the world, computed in 32
// bits like the original (wraps for out-of-range coordinates).
inline std::uint32_t TileOffset(std::uint32_t x, std::uint32_t y) {
    return static_cast<std::uint32_t>(offsetof(CGameData, tiles)) + (x * layout::kMapRowTiles + y) * kTileBytes;
}

// The tile record at a 32-bit byte offset from the world (TileOffset plus
// steps). The offset need not be a real tile of the map: the original reads
// whatever lies there.
inline layout::Tile& TileAtOffset(CGameData* world, std::uint32_t offset) {
    return RawAt<layout::Tile>(world, offset);
}

namespace layout {

// Record numbers start at 1; these are the allocators' limits.
constexpr std::uint32_t kMaxArea = 0xffe;        // AllocArea
constexpr std::uint32_t kMaxSettler = 0x7cfe;    // CreateSettler
constexpr std::uint32_t kMaxTrade = 998;         // AllocBuildingExtra
constexpr std::uint32_t kMaxTimer = 9998;        // AddTimer

}  // namespace layout

}  // namespace s3re::game
