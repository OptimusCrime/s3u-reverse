# Computer players (AI)

Analysis of the computer players' code (session 47, batch 1), from the
dumpbin disassembly (`build/s3.asm`), the RTTI (`re/classes.json`) and the
source-file ranges (`re/source_files.md`). Confidence: **V** verified (a
reimplemented and tested function shows it), **R** read from the code,
**G** guess.

## Where the code is

- Range `0x54cbd0..0x59fcd0` (after Volker\landscape.cpp, before the
  Credits code; correction from the session 50 naming pass: the AI code
  really ends at 0x59e0a0, the last AI function is 0x59dcc0, then a static
  initializer block 0x59dcf0..0x59e6b0; 0x59e6f0.. is Credits code):
  502 game functions, ~50k instructions (plus ~1,270
  compiler-generated static-initializer stubs for the many static
  `std::string`s each AI source file includes). After batch 1: 74 verified
  (1.6k instructions), 428 open (48k instructions).
- Source files (`Rainer\`, Rainer Foetzki): an unnamed file with
  CComputerPlayer (`0x550900..0x553d30`, object unit 57), `Cevaland.cpp`
  (land evaluation "CEvaLand", `0x553d30..0x55ec10`), CompDoBuildHouseReq,
  CompGExpand, compGlobs (the agent factory 0x56f6d0), CompHouseReq,
  CompMapWorkerAgent (`0x58b520..0x59e7d0`, the largest).
- Entry points from outside: the constructor `CComputerPlayer::CComputerPlayer`
  0x550900 (from `CLogicThread::OnStart` 0x53c9e0 and, for a dropped
  player, `CLogicThread::ExecuteCommands` 0x535990), the per-step entry
  **0x550f80** (from `CLogicThread::Step` 0x53db30, on the 20 pointers at
  CLogicThread+0x350; a null pointer = a human or empty slot), 0x551210 /
  0x551220 (wrappers of 0x596380 / 0x596330, called by OnStart and the
savegame code 0x509980: probably loading/saving the AI state, G), and
  0x551b80 (sets the AI globals at game start).

## Classes (RTTI)

Two hierarchies, both without data in the base class (R; layouts in
`src/s3re/game/ai/ai_layout.h`):

| Class | vtable | Role |
|---|---|---|
| `CComputerPlayer` : `Win32::CObject` | 0x65a530 (1 slot) | one per computer player, 0x780 bytes |
| `BLACK_BOARD_AGENT` | 0x65a828 (13 slots) | base of the agents ("knowledge sources") |
| `BLACK_BOARD_NOTE` | 0x65a56c (4 slots) | base of the notes (requests on the blackboard) |

**Agents**: one of each kind per computer player, in
`ComputerPlayer::agents[11]` (+0x730), made by the factory
`AI::CreateAgent` 0x56f6d0 (fastcall kind; allocates, stores the vtable,
calls the constructor; V for the constructors). The word at +4 is the
kind (`BLACK_BOARD_AGENT::Init`). Slot 8 (+0x20) is each agent's "run" (R):

| Kind | Class | vtable | Constructor | Slot 8 (run) | Subtree |
|---|---|---|---|---|---|
| 0 | `LOCAL_WARE_REQUEST_AGENT` | 0x65a7f0 | 0x57ab50 (V) | 0x59f200 (NoOp) | |
| 1 | `HOUSE_GROUND_REQUEST_AGENT` | 0x65a7b8 | 0x5764f0 (V) | NoOp | |
| 2 | `HOUSE_REQUEST_AGENT` | 0x65a780 | 0x5787a0 (V) | NoOp | |
| 4 | `T_DO_BUILD_HOUSE_AGENT` | 0x65a710 | 0x5654b0 (V) | NoOp | |
| 3 | `GLOBAL_EXPAND_EMPIRE_AGENT` | 0x65a748 | 0x56cd00 (V) | 0x56cd20 | 29 fns, 1.4k ins |
| 5 | `COMPUTER_PLAYER_AGENT` | 0x65a6d8 | 0x584680 (V) | 0x5846a0 | 2 fns |
| 6 | `T_MAP_WORKER_AGENT` | 0x65a6a0 | 0x57cda0 (V) | 0x57cde0 | 56 fns, 7.3k ins |
| 7 | `T_ATTACK_AGENT` | 0x65a668 | 0x55ebe0 (V) | 0x55ec10 | 77 fns, 10.2k ins |
| 8 | `T_ECONOMY_AGENT` | 0x65a630 | 0x567850 (V) | 0x567890 | 55 fns, 4.2k ins |
| 9 | `T_SAFETY_AGENT` | 0x65a5f8 | 0x586830 (V) | 0x586850 | 16 fns, 0.7k ins |
| 10 | `CCentrumCheckAgent` | 0x65a5c0 | 0x560dd0 (V) | 0x560e00 | 48 fns, 4.3k ins |

The request agents (kinds 0, 1, 2, 4) instead have their own slots 2, 3,
4, 9, 10: slot 2 lists the note types the agent handles (0x576500 writes
one), slot 3 takes a new note (0x5654d0, 0x5787c0, 0x576510: they set
note flag 2 and note +0x18 to their kind), slots 9/10 are the note
callbacks 0x582480 / 0x582510 call. The slots the CComputerPlayer calls
(V, package A3; `agent_slot` in ai_layout.h):

| Slot | Called by | Arguments | Use |
|---|---|---|---|
| 0 | DeleteNote 0x551330, DeleteAgent 0x551490 | (1) | scalar deleting destructor (notes too) |
| 2 | AddAgent 0x551400 | (u16* types) | the note types it handles; AX = count |
| 3 | DispatchNote 0x551510 | (note) | take a new note of its type |
| 4 | WorkOnNote 0x5516e0 | (note) | work on an active note (skipped while slot 5 is non-zero) |
| 5 | WorkOnNote | () | busy |
| 7, 8 | RunAgents 0x551590 | () | slot 8 (its own work) when slot 7 says so |
| 9 | ReportToRequester 0x582480 | (parent note, note, result, value) | a note the agent made reports back (result 0 / 100 at the callers) |
| 10 | ExecuteAtHandler 0x582510 (was CancelAtHandler) | (note) | carry out a note the agent took (T_DO_BUILD_HOUSE_AGENT's WorkOnNote calls it once the house request succeeded; the chain ends in the PlaceBuilding sender 0x576430) |

Kinds 1, 2, 4 from the factory's jump table 0x56fa68 (session 48; enum
`ai::AgentKind`). Each request agent handles the notes of the type with
its number (`ai::NoteType`: 0 local ware request, 1 house ground
request, 2 house request, 4 "do build house"): GLOBAL_EXPAND_EMPIRE
(0x56cd90) and T_MAP_WORKER (0x57ce90) make T_DO_BUILD_HOUSE_NOTEs
(building type, x, y, value; e.g. a small tower); T_DO_BUILD_HOUSE_AGENT's
slot 3 turns one into a HOUSE_REQUEST_NOTE below it; HOUSE_REQUEST_AGENT's
slot 3 makes a HOUSE_GROUND_REQUEST_NOTE (0x4c bytes) and a
LOCAL_WARE_REQUEST_NOTE below that (G from the vtables they store).

**Notes**: `BLACK_BOARD_NOTE` and `HOUSE_REQUEST_NOTE` (0x65a558),
`HOUSE_GROUND_REQUEST_NOTE` (0x65a598), `LOCAL_WARE_REQUEST_NOTE`
(0x65a5ac), `T_DO_BUILD_HOUSE_NOTE` (0x65a584). Up to 300 per computer
player, by id in `ComputerPlayer::notes` (+0x280). Common layout (V,
`BlackBoardNote`): +4 flags (1 dispatched, 4 active), +6 type (indexes
`ComputerPlayer::handlers` +0x266, the agent kind that handles it), +8 own
id, +0x10 parent, +0x12 next sibling, +0x14 first child (a tree of
requests, e.g. a house request with a ground request and a build order
below it), +0x16 / +0x18 agent kinds for the callbacks.

`CComputerPlayer` keeps four id lists (V): root notes (+0x004, 100),
pending notes (+0x0ce, 50; new notes, handed to their handler by
0x5514c0 on the next step), active notes (+0x134, 100; worked on round
robin with the cursor +0x1fe) and the notes to delete ("doomed", +0x200,
50; `CComputerPlayer::DoomNote` 0x551910, e.g. through `DoomNoteOf`
0x551760 from the agents' slot 3;
deleted by 0x551790 after each active note's turn).

**The note life cycle** (V, package A3, `ai_computer_player.cpp`):

1. An agent makes a note (a derived note's constructor) and calls
   `AddNoteUnder` 0x551230 (note, parent note or none, itself) ->
   `AddNote` 0x551270: the first free id of 300 (all taken: nothing
   happens), below the parent as its first child or a root note, the
   requester (+0x16) is the agent's kind, flags 0, and the id goes on the
   pending list.
2. Next step, `UpdateBlackboard` 0x5517d0 (from 0x550f80): `RunAgents`
   0x551590 (each agent's slot 8 if its slot 7 says so), then
   `DispatchPendingNotes` 0x5514c0 -> `DispatchNote` 0x551510: the
   handler of the note's type (`handlers[type]`, filled by `AddAgent`
   0x551400 from each agent's slot 2, first come first served) gets it
   through slot 3 (flag 1 dispatched); a type nobody handles is deleted at
   once. Then `WorkOnNextActiveNote` 0x551670 -> `WorkOnNote` 0x5516e0:
   one active note per step gets a turn at its handler (slot 4, unless
   slot 5 says busy), then `DeleteDoomedNotes` 0x551790.
3. Notes report to their requester (`ReportToRequester` 0x582480, slot 9)
   and are carried out by their handler (`ExecuteAtHandler` 0x582510, slot
   10; was CancelAtHandler, renamed in session 50) by the agents' code.
4. `DeleteNote` 0x551330 deletes a note with its whole subtree (unlink,
   children first, off the pending and active lists, slot 0).
   `Shutdown` 0x550f30 (from the destructor 0x5509d0) deletes every root
   note's tree and every agent (`DeleteAgent` 0x551490) and releases the
   shared CEvaLand.

`StartBestBuilding` 0x551a70 (0x550f80 step 7): while the current area
(node key) has fewer than 4 of the player's construction sites (0x59dbb0),
the building type with the highest priority (`best[type].score`, first
of equals, the search stops at 65000) is handed on with 0x58ecb0 (moves
`best[type]` to `best[57 + type]`); when AiPlayerData +0x14 is set only a
stonecutter or small tower, when +0x10 is set only a woodcutter, sawmill,
forester or small tower (G: short of stone / wood).

## The per-step entry 0x550f80

`CLogicThread::Step` calls it once per computer player and logic step
(R). With `p` = the player index (+0x76c), it staggers its periodic work
by `p` so that the computer players don't all do the heavy work in the
same step:

1. `++steps` (+0x764). Every 15 steps (`timer274`): lower the 57 per-type
   countdowns (`AiPlayerData::candidate_values`, +0x2d2) of every node of
   the player's node list by one (stops at 0).
2. `0x5547a0` (land evaluation update, Cevaland) and `0x554980` (696
   instructions, subtree 12k: a large Cevaland step); if 0x554980 returns
   non-zero, stop here.
3. If the player has no nodes (the count of `CEvaLand::lists[p]`, through
   the CEvaLand pointer `land_evaluation` +0x774, is 0): only
   `agents[7]` slot 8 runs (probably T_ATTACK_AGENT: a player without land
   can only fight).
4. Pick the current node (`data` +0x778 / `area` +0x77c): the next
   node of the list, round robin (or the first one after the "area list
   changed" flag at CEvaLand +0xf0 + 4 * p, set by RemoveArea 0x558e80,
   which it clears; corrected in the session 50 naming pass, the
   `lea edx,[eax+eax*2]` there is only for the list). The nodes
   (`AiPlayerData`) are one per economy area of the player (R: word +8 is
   the area id; StartBestBuilding passes it to 0x59dbb0, which compares
   it with the tile area (`Tile::area`, +0x14) of the player's buildings'
   door tiles through AI::BuildingArea 0x599610).
5. `AI::SetCurrentPlayer` (globals g_aiPlayer, g_aiPlayerNumber,
   g_aiPlayerSetup, g_aiPlayerData).
6. Every 71 steps (`timer278`): `0x59bc20`, `0x59c0f0` (CompMapWorkerAgent
   area) and return.
7. Otherwise: `UpdateBlackboard` 0x5517d0 (RunAgents, DispatchPendingNotes,
   WorkOnNextActiveNote; see the note life cycle above) and
   `StartBestBuilding` 0x551a70.
8. Every 841 steps (`timer27c`): `0x59bf70`, `0x5724e0`, `0x5720c0`.
9. `CComputerPlayer::RaiseBuildPriorities` (V) and `++data->+0x20`
   (`steps_since_expansion`).

Verified and replaced in session 57 (ai_computer_player_step.cpp). Exact
details: the player dword is used whole in the timer comparisons
(`timer > p + period`, unsigned) and as the list index; step 1 restarts
timer274 at p, step 6 timer278 at p + 1 and step 8 timer27c at p + 4,
with periods 15, 71 and 841 steps; `0x59bc20` gets ECX = p's low word
with the upper half of p + 71 (0 for real players); the word arguments
of `0x59c0f0`, `0x59bf70`, `0x5724e0`, `0x5720c0` sit in stack dwords
whose upper halves are leftovers (the callees read words).

The agents' run functions (slot 8) are called from elsewhere in this tree
(e.g. 0x550f80 step 3, the factory's callers); mapping who runs which
agent when is the next analysis step.

**ConsiderBuildings** 0x56a1a0 (V, session 57): the economy agent's
round of conditions: woodcutter, stonecutter, sawmill, forester, the
residences (only when all three types 26..28 are free), coal / iron
mine, iron smelter, toolsmith, weaponsmith, fishery, farm, mill, bakery,
waterworks, pig farm, slaughterhouse, (donkey farm: NoOp), barracks, gold
mine / smelter, storehouse, hospital, (harbour, shipyard, marketplace:
NoOp); then per race: Romans charcoal burner, vineyard, small / large
temple, (catapult workshop); Egyptians gem mine, brewery, sphinx,
pyramid, (ballista workshop); Asians sulfur mine, powder maker, rice
farm, distillery, small pagoda, and the large temple condition under
the **Pyramid's** type 41 (not the large pagoda 45: an original quirk,
kept), (cannon workshop); Amazons sulfur mine 56, meadery, (laboratory),
apiary, small / large temple 54 / 55, (large gong). A type is skipped
while its countdown runs or it is blocked.

**Build priorities** (V): `AiPlayerData::best[type]` (+0x26, 6 bytes per
building type: priority, x, y) is filled by `AI::RecordBestCandidate`
0x58ec50 (type, priority, x, y): it keeps the best place per type and
resets the type's countdown to `g_aiCandidateDefaults[type]` (0x7329d0).
Agents call it with fixed priorities (e.g. 0x5699d0 / 0x569a00 /
0x569b00: types 35, 37, 39 with priority 20000 under conditions on agent
fields). RaiseBuildPriorities then lets each wanted type grow by
`g_aiBuildPrioritySteps` up to `g_aiBuildPriorityCaps`.

**Census** (V, `AiAgentData` / `AI::Census`, 0x1ad8 bytes, filled by
0x58f990): finished buildings per player and type
(`AI::Census::CountBuildings` 0x55be00) and a military strength per
player's team (`ComputeTeamStrength` 0x55bea0: 8 per soldier, kinds 2/5/8
double, 16 per small/large tower, 32 per castle; summed over the team).

## The economy agent (session 48, A2)

`T_ECONOMY_AGENT` (kind 8) run 0x567890: copies the current node's key
(area) and the player's race into the agent, takes a snapshot of the area
(0x567910: population = settlers of class 0 or a per-player global when
the byte 0x7e5ef8 is set; carriers; logs, boards, stones, coal, iron,
sulfur in stock; the node's buildings per type from
`AiPlayerData::building_counts`), then 0x56a1a0 runs one condition per
building type, skipping a type while its countdown runs or its
`type_blocked` byte is set; every player + 14 runs it also runs 0x56a000,
0x56a0f0, 0x56a840, 0x56aa60 (V for the conditions, R for the rest).

The conditions (0x568250..0x569d20, `ai_economy_conditions.cpp`, V) ask
for a building type with `AI::RecordBestCandidate` (priority, position
-1/-1). They encode the economy's build order: a sawmill per three
woodcutters, foresters by the woodcutter surplus, farms per three mines,
fisheries per two mines, mills / pig farms by the grain left over,
bakeries two per mill, slaughterhouses per two pig farms, waterworks per
two water users, a toolsmith once coal and iron are there, barracks per
three weaponsmiths, the race's drink building, small and large temple by
population, and gold mines and weaponsmiths by a "wanted for the
population" curve: population stages 0 / 40 / 100 / 500 / 2000 settlers
(`g_aiPopulationStages`), a wanted count per stage start
(`g_aiWantedGoldMines` 0, 2, 3, 5, 7; `g_aiWantedWeaponsmiths` 0..4) and
per-stage float slopes computed by static initializers; the priority
falls as have * 100 / wanted rises past 10 / 30 / 50 / 70 / 100.
The "gold mine" and "weaponsmith" counts are rows of the stonecutter
condition's per-race table at 0x65a8c8 (Roman row 0x65a8c8, Asian row
0x65a8d2), and their slopes rows of g_aiStonecutterSlopes (0x7e12b0 Roman,
0x7e1290 Asian): the mine and smith conditions read exactly those
addresses, so the data is shared. The slopes are written by one static
initializer per float (up to 0x567845, each `(count[s+1] - count[s]) /
(stage[s+1] - stage[s])`, from 0x7e12f4 down to 0x7e1280), so the original
probably declared them as separate scalars (the [8][4] array, reversed,
is our view of them). The names g_aiWantedGoldMines / g_aiWantedWeaponsmiths
stay: they say what the code uses those rows for (2026-12-06).
Session 51 (V): the coal mine 0x568bc0, iron mine 0x568d80 and iron
smelter 0x568f40 conditions take the higher (16-bit) of two priorities:
mines per the population's wanted count (the gold mine tables serve all
mines; smelters use the weaponsmith tables) and the stock per its users'
demand ((2 * users - mines) * 20 - stock; coal users: iron and gold
smelters, tool- and weaponsmiths, distilleries, powder makers; iron users:
the smiths; one smelter per two smiths). They store the last ratio in
+0x2c and the result in +0x30 (`last_priority`, was forester_priority);
the iron mine stores the iron (goods 11) in stock, the smelter the iron
ore (goods 7), in +0x4a (`ore`). The woodcutter 0x567e00 and stonecutter
0x568420 (two float curves per race and stage, 0x7e1280..0x7e137c) are V
since session 54. Session 55 (V): the residences 0x568890 skip while any
residence site is in the area; they want carriers by the population
(`g_aiWantedCarriers` 0, 20, 50, 200, 500 per stage start, slopes
`g_aiResidenceSlopes` 0x7e1380, stored in the agent: +0x38 the slope, +0x3c
the wanted count), grade carriers * 100 / wanted (65000 below 30 %, 45000,
35000, 15000 below 100 %), take 45000 while the player has surplus
carriers (Player +0xd4), and draw Random % 100 for the size: stage 0
medium; 1 small below 15 %; 2 small below 10 %, medium below 60 %, else
large; 3 small 5 %, medium 10 %, large 85 %. With nothing wanted all
three get priority 0.
The snapshot 0x567910 is done too (V, session 51, `ai_economy_snapshot.cpp`):
the "per-player global" population is the census's settler figure
(`g_aiCensus.dwords3f4[player]`, low word) once `settlers_counted` is set,
else `AI::AreaPopulation` 0x59dcc0 (CountAreaSettlersOfClass0); the goods
are logs, boards, stones, coal, iron (goods 11) and sulfur; a race above 3
leaves the race-specific counts as they were.

## Map queries (session 48, A2)

Small queries of CompMapWorkerAgent / CompHouseReq (`ai_map_queries.cpp`,
V): the building, area, walk region (searching up to 16 tiles in +x),
stones (0x7f - object), tree and resource nibbles of a tile against the
AI's map size; `AI::TerritoryRadius` (the distance of the 3500th / 4000th
/ 5000th nearest map offset for small tower / large tower / castle);
`AI::SiteKindOf` (2 storehouse, 3 military, 4 mine, 5 field, 1 other);
`AI::TakeBestCandidate` (moves best[type] to best[57 + type]); counts of
construction sites and of settlers of a type in an area; and
`AI::TeamHasActivePlayer`.

Session 51 (V): `AI::WrappedPos` 0x597070..0x597300 (`ai_wrapped_pos.cpp`):
a position on a width x height grid that wraps at the edges (Step in six
directions, torus Distance, WrapCoords; Advance moves without wrapping and
reports leaving the grid), the cursor of the AI's site searches.
`AI::CountNodeBuildingsByType` 0x572420 refills a node's
`building_counts` (the node: the player's CEvaLand list node whose word +8,
`AiPlayerData::area`, is the area). `AI::Army::Reset` 0x591e00
(`ai_army.cpp`) resets g_aiGroupOrders (also 20 x 10 bytes at +0x1c48,
meaning open) and empties the per-player hunter vectors
(`g_aiHunterVectors` 0x7e368c); the gather offsets of groups 1..9 are
(0,0), (9,18), (-9,-18), (-18,0), (18,0), (-9,18), (27,18), (-27,-18),
(18,-27).

Session 52 (V): `ai_building_queries.cpp`: `AI::CountSitesOfType` 0x59db30
(original quirk: `*area == door area || *area != 0`, so a non-zero area
counts every site of the type and area 0 only those in area 0),
`AI::FirstBuildingInArea` / `FirstMilitaryBuildingInArea` 0x58b410 /
0x58b380, `AI::MineSuccessPercent` 0x573810 (finds in the mine's 32-bit dig
history work_y:work_x * 100 / digs); `ai_land_queries.cpp`:
`AI::ResourceAmountOfKindAt` 0x571f60, `AI::ResourceAmountNear` 0x571fa0
(the tile and two hexagonal rings, WrappedPos), `AI::IsFarmLand` 0x59a720
(the Asian rice test reads the raw cell byte +0xd), `AI::NextSparseMapOffset`
0x58a250; `ai_army.cpp`: `AI::Army::GroupFightingShareAbove` 0x593040 (job
142 is UnitFighting; was GroupJob142ShareAbove) and `AI::Army::PruneHunters`
0x5934a0 (original quirk: after an erase the entry moved into the slot is
skipped).

Batch 3 (`ai_site_queries.cpp`, V): `AI::HasSiteNoteInArea` (a build
order of this type or a ground request of another type already planned
in the area; note subclass fields +0x1c type, +0x1e/+0x20 position),
`AI::HasBuildingNear` / `CountBuildingsNear` (TileDistance),
`AI::NextGarrisonedMilitaryBuilding` (round robin), `AI::CheckBasicEconomy`
(AiPlayerData +0xc: sawmill, woodcutter, small tower plus the race's
stonecutter / forester), and two CompMapWorkerAgent globals:
`g_aiArmyState` 0x7e58c8 (reset by 0x593f50) and `g_aiGroupOrders`
0x7e37d0 (set up by 0x591e00), with per player and unit group arrays
(index player * 10 + group, the world's 10 settler lists per player)
cleared by `AI::ResetUnitGroup` 0x5930f0. What the arrays mean is still
a guess (G: the computer players' unit groups and armies).

Session 54 (V, `ai_army_groups.cpp`): the unit-group bookkeeping.
Soldiers go into the first group 1..9 below the group size
(`AssignSoldier` 0x592820; when all nine are full the size grows by 5, at
most 100); mages into the group with the fewest mages (`AssignMage`
0x5926e0). A group's first soldier sets its gather position: the group's
gather offset plus the nearest (TileDistance) of the player's buildings,
one per owned economy area (its first military building, else its first
building), whose area becomes the group's home area. `CountSpareGroups`
0x591fb0 / `CountSpareSoldiers` 0x592100 pair groups by home area: per
pass the first free group is picked and every second later group of the
same area becomes spare. `DisbandWeakGroups` 0x592bf0 dissolves groups
of at most a quarter of the group size (without a target building) and
any group without a swordsman or pikeman; `MoveLastGroupInto` 0x592240
then moves the highest group into the hole (target building, defending
flag, target, steal flag, list; NOT the home area or gather position,
which the slot keeps) and shrinks the group size by 5 (not below 7).
`ReturnGroupHome` 0x592620 logs "Center - player ..." through
OutputDebugStringA and sends the group to its gather position. Dead code:
AssignSoldier's block 0x592aeb (NearestFreeInteriorMilitaryBuilding
0x58aa70) is guarded by `&highest_group == 0`, so it never runs.

Session 54 (V, `ai_army_orders.cpp`, `ai_economy_actions.cpp`): orders.
`NearestFreeInteriorMilitaryBuilding` 0x58aa70 skips buildings named by a
group's AiGroupTarget x or y word (so those two words are probably
building ids, not coordinates; to confirm) and buildings at the border
(original quirk: two of its four border probes use the searched point's x).
`WeakestFrontierMilitaryBuilding` 0x58a7e0 takes the territory radius from
the map offset table (distance of entry 3500 / 4000 / 5000 for small tower /
large tower / castle) and picks the frontier building with the fewest
soldiers in its garrison chain. Mission 56's scripted assault 0x594d40
sends player 1's groups at player 0's weakest frontier building (the
inventory said player 1's). `CheckGroupTargets` 0x594a10 ends defences
without enemies (within 135), attacks on buildings that became the
player's own, steals against more than a tenth of the group and attacks
where all attacking groups' members times a float ratio are below the
enemies within 60 (x87 compare; NaN resets). Thieves (0x594e70, cursor
AiGroupOrders +0x8e8 `thief_cursors`) and geologists (0x595050, every 7th
call, counter AiArmyState +0x4b4 `geologist_timers`; nearest mountain by
the sparse offset search from index 5000 or 500 in g_aiEnemySearch, else a
random point within 127) go to points without enemy soldiers within 18;
of the up to five retries, a point found by the fifth is dropped (quirk).
The economy agent tears down a residence when more than 10 beds are free
(0x56a000: large above 100, medium above 30, else small) and promotes
soldiers (0x56a0f0, kinds 0x81..0x83) after 14 x AiPlayerSetup +0xc4 steps,
at most 3 times (ComputerPlayer +0x768).

Session 55 (V, `ai_army_orders.cpp`): the group "targets" at AiGroupOrders
+0x3e8 are two patrol buildings and a prey settler (AiGroupTarget
`patrol0` / `patrol1` / `prey`; AI::RunMilitary 0x58f990 logs "Patrouille
point 0 / 1" and sends the group to those buildings' positions). The three
interior searches 0x58aa70 / 0x58acd0 / 0x58af60 are one body copied with
small differences (InteriorSearch); 0x58af60 never finds anything
(original bug). g_aiGarrisonedBuildings 0x7e77dc (std::bitset<4000>) marks
military buildings with a garrison or one on the way;
FirstUnassignedMilitaryBuilding 0x58ae90 returns the first tower / castle
without that bit that no group patrols.

Session 55 (V, `ai_army_groups.cpp`, `ai_army_attack.cpp`): the periodic
army work. `FindSpareGroup` 0x5923e0 picks a spare group for an attack
(quirk: TileDistance gets the building's x twice); `RebuildAssignedSettlers`
0x591c40 rebuilds the settler bitset from groups and hunters and recounts
mages; `AssignIdleUnits` 0x593cd0 puts the soldier and mage chains into
groups. `TickAttackDelays` 0x594000 resets groups whose delay runs out.
`AttackEnemyCatapults` 0x593180 sends the nearest group (>= 2 members, not
defending) after each enemy catapult in the player's land (the per-player
vectors at 0x7e7a24 are the catapults counted by the census:
g_aiCatapultVectors, was g_aiAgentVectors); the group's AiGroupTarget prey
is the catapult, the delay 70 - r % 17. `HuntEnemyThieves` /
`HuntEnemyMages` 0x593ad0 / 0x593bd0 call `SendHunter` 0x5935b0 for every
enemy thief / mage in the player's land: a free hunter of the player's
hunter vector, else a soldier taken from the nearest group. Original bug:
the soldier search tests the type of the group's last member eleven times
instead of walking the members, so only a last member that is a
swordsman, pikeman or bowman is taken. `RecruitGeologistsAndThieves`
0x592e60 orders ConvertCarriers (want = other settlers / 64 + 1) in every
area of a player with a residence while its census count is below that
(the count is not re-checked per area, so every area gets an order). The
census fields +0x2b4..+0x3f4 are now named (geologists, thieves, pioneers,
other_settlers, all_settlers).

Session 55 (V, `ai_safety_agent.cpp`): the T_SAFETY_AGENT (kind 9) runs
every AiPlayerSetup +0x148 turns and then checks +0x14a grid cells: a cell
whose centre tile is the player's gets a 16-bit danger sum over the 5 x 5
cells around it from the player's building-type bitsets (AiGridCell
+0x24): setup weights +0x14c..+0x164 for gold smelter, gold mine,
storehouse, weaponsmith, toolsmith, coal mine, iron mine, iron smelter,
harbour and the race's war workshop, small and large temple (and the
Asians' rice farm), -250 per large tower and -350 per castle cell. At 100
or more, unless a Random % 100 falls below +0x166, it asks for a large
tower (or, above 200 and a Random % 100 below +0x168, a castle) at the
cell centre with priority 30000 (RecordBestCandidate), when fewer than 3
of that type stand within 48 (64) and no site note of it is there.
SafetyAgent in ai_layout.h.

Session 55 (V, `ai_army_attack.cpp`): `StartAttack` 0x594080 (from
RunMilitary with ratio = Player::soldier_strength / 256). In mission 56
from tick 81000 the scripted assault; otherwise nothing in the first 31
calls (AiArmyState +0x190), while a gather building is pending, below 15
census soldiers, or while a group attacks. The enemy is the playing
player of another team with towers / castles / barracks whose start
position shares the player's walk region and whose team strength is the
lowest (a computer enemy without an active teammate only on a Random draw
below 200). Attack when soldiers x ratio x 0.75 exceed the enemy's, the
enemy's team strength x 2.2 is below the own x ratio, or the soldiers
exceed 4x the enemy's (missions 70 / 72 have exceptions for players 2 /
1): the target is the enemy's weakest frontier building, dropped when more
than 1.5 x (soldiers x ratio, as float) enemy soldiers are within 60; an
enemy without towers but with barracks loses its first barracks instead
when the player has enough spare groups. Up to 50 spare groups get the
target (delay 2200 - r % 550) and go there, or first to the gather
building (nearest interior military building, countdown 15). Otherwise a
"steal": when soldiers minus own towers exceed 10, the first enemy
military building with a spare, ready group in the same walk region within
120 tiles whose tenth is at least the defenders within 60 (delay 900 - r %
225, steal flag 1).

Session 55 (V, `ai_world_events.cpp`, `ai_census_settlers.cpp`):
`ProcessWorldEvents` 0x590da0 consumes the world's event ring
(CGameData::events, read index advanced; the only reader): 1 / 5 a settler
is gone (bitset bit cleared, hunter entry erased, hunters after it stop; a
catapult leaves its owner's catapult vector and the groups hunting it are
reset; otherwise empty groups are dissolved: "Army %d ist killed"); 2 a
building is gone (garrison bit cleared, attacks on it reset, home and
patrol buildings cleared); 3 a building changed hands (the new computer
owner asks for its garrison and the first group that attacked it guards
it: gather position, patrol building, home area and home building, unless
a group already has that home area); 4 a building of a computer player is
attacked: when its towers exceed twice its highest group and the attacker
has three times its soldiers, or the enemies within 30 exceed twice its
soldiers, all groups retreat into the castle (else tower) nearest to the
start ("Einigeln", MilitaryBuildingNearestStart 0x58b1a0); otherwise the
nearest groups defend it until their members reach the enemies ("Defend
Tower"); 6 the areas changed: home areas follow the home buildings'
doors. AiGroupOrders +0x190 is `home_buildings`. The census
(`CountSettlers` 0x55b880) counts the settlers in 8 slices per pass (step
0x7e06e0, cursor 0x7e0578), all at once on maps with fewer than 50 settler
slots, and fills the catapult vectors.

Session 55 (V, `ai_military.cpp`): **`AI::RunMilitary` 0x58f990** and
`T_ATTACK_AGENT::Run` 0x55ec10 (the attack agent only calls it; its catch
(...) logs "Marcus: FOE ATTACK EXCEPTION!" and rethrows). Per call:
ProcessWorldEvents, then one task chosen by step counters (each fires when
its old value is above the limit and restarts at 0): catapult hunt (> 50,
g_aiCatapultHuntSteps 0x7e79d0), thief hunt (> 420), mage hunt (> 550),
then by the military steps (> 150) the attack part or the upkeep. Upkeep:
PruneHunters, then DisbandWeakGroups (> 1100, shared), CastBattleSpells
(> 75), RebuildAssignedSettlers (> 2000 or the pending flag 0x7e7cc8 set by
LoadState), RecruitGeologistsAndThieves (> 2800 once the settlers are
counted), CountSettlers (> 1900; 1895 while a pass runs, so the slices
follow each other), CountBuildings (> 700), else ComputeTeamStrength once
both counts and census +2 are set. Attack part: ratio =
soldier_strength / 256 (float); TickAttackDelays; gather countdown (groups
with a target go to the gather building, "Gathering"); once the team
strengths are valid: CheckGroupTargets, attacking groups that steal or
of which at most 22 % fight are sent on ("Attack or Steal"), StartAttack,
the garrison check (g_aiGarrisonedBuildings: a military building without
garrison or soldiers on the way gets QueueChangeGarrison 5 (swordsman) or 3
(bowman) from each group with such a soldier within 64; else "Eine Turm ist
nicht besetzt" and the patrols go there first), AssignIdleUnits, patrol
point 0 renewal or ReturnGroupHome, SendThieves, SendGeologists, then the
patrols: each group of 1..highest without target or delay walks between
its two patrol buildings for 5..8 steps (AiGroupOrders +0x1c48, the low
two bits choose the point; "Next Step ..."), or gets new patrol points
(the call ends after a new point 0: delay 500 - r % 125 near an unmanned
tower, else v - r2 % (v / 4) with v = 10 + r1 % 16; a group standing in
area 0 goes home, delay 35 - (r & 7)). Finding: AI::CastBattleSpells
0x5953b0 indexes its four per-race flag dwords with the first mage's race
byte (settler +2) unchecked: a race above 3 reads the caller's stack
(never in a game: races are 0..3).

## How decisions reach the simulation

Most decisions don't write the world directly (the world is read through
`g_aiWorld` 0x7e3408 and `g_aiMapWorld` 0x7e7b60). Two exceptions, found
in the session 50 naming pass (re/computer_players_naming.md): the
military code writes the computer players' `active_settlers` /
`active_settler_counts` itself (AssignSoldier 0x592820, AssignMage 0x5926e0,
SendHunter 0x5935b0, DisbandWeakGroups 0x592bf0, MoveLastGroupInto
0x592240), and ProcessWorldEvents 0x590da0 consumes the world's event ring
(advances world +0x366f8). Both are simulation state, so replacements must
keep them exact. The other decisions become
**commands**: 0x21 messages pushed with `MessageQueue::Push` 0x4309c0 on
the logic->net queue (`ComputerPlayer::message_queue` +0x760, or the
global 0x7e37c8), each guarded by `0x4318a0` (a flag at game setup
0x7a7a18 +0x7c, probably "this machine runs the computer players"). So
they are recorded and replayed like human commands (CLAUDE.md "Commands
and lockstep"; ids in `re/execute_commands.md`, enum `CommandId`):

| Sender | Command | Callers |
|---|---|---|
| 0x58e6a0 | 1 PlaceBuilding | 0x58e200 |
| 0x58eac0 | 4 SetBuildingWorking | 0x573560, 0x573670, 0x59c0f0 |
| 0x58e220 | 5 SetWorkArea | 0x554980, 0x560e00, 0x573890 |
| 0x58e5c0 | 6 DestroyBuilding | 0x554980, 0x560e00, 0x56a000, 0x573890 |
| 0x58e7d0 | 7 ChangeGoodsPriority | 0x573760, 0x59bf70 |
| 0x58e8b0 | 8 SetGoodsSetting | 0x58e930 |
| 0x58ebc0 | 10 ChangeTransportOrder | 0x550a30 (initial settings) |
| 0x58e740, 0x58eb40 | 11 ChangeToolSettings | 0x56a840, 0x550a30 |
| 0x58e630 | 12 ChangeGarrison | 0x573890 |
| 0x58ea30 | 17 SetAreaCondition | 0x550a30, 0x5724e0, 0x572a30, 0x572fc0 |
| 0x58e850 | 24 PromoteSoldiers | 0x56a0f0 |
| 0x58e510 | 245 PrioritizeSite | 0x573560 |
| 0x590a30 | 3 SetSettlerGroup + 9 MoveUnits | 0x5935b0, 0x594e70, 0x595050 |
| 0x590af0 | 3 + 14 MoveUnitsMode2 | 0x595050 |
| 0x590bb0 | 12 ChangeGarrison | 0x58f990, 0x590da0 |
| 0x590c10 | 16 ConvertCarriers | 0x592e60 |
| 0x590c80 | 15 MoveUnitsMode3 / 9 MoveUnits | 0x58f990, 0x590da0, 0x592620, 0x593180, 0x594080, 0x594d40 |
| 0x590990 | 21 CastSpell | ten functions 0x5957c0..0x596210 (one per spell kind, probably) |

**Session 52 (V, package A4, `ai_commands.cpp`):** all senders above except
0x58e510 are replaced and verified. `0x4318a0` is `GameSettings::IsHost`
(byte +0x7c, set by NewGame and LoadSaveGame, cleared by the network
RemoteSetup 0x4322e0 and the reset 0x433810: G, "this machine set up the
game"). The economy senders 0x58e220..0x58ebc0 build their message in an
uninitialized stack buffer: header byte 3 and some payload bytes (listed in
ai_commands.cpp) are stack leftovers; ours writes 0 there, and
ExecuteCommands' handlers never read those bytes, **except** for
`AI::SendPrioritizeSite` 0x58e510: PrioritizeSite (0xf5) reads its player
from message byte 6, which that sender never writes, and does nothing unless
it equals the site's owner. So whether a computer player's site
prioritization works depends on the original's stack contents (round 13:
replaced with a naked thunk that reads the same leftovers, entry ESP -
0xfc, bytes 3, 6, 7; the leftovers themselves come from the callers'
frames, docs/todo/known-differences.md; the observed value in a game is
still open). The military senders 0x590990..0x590c80 build
in `g_aiCommandSender` (0x7e5de8) +0xc, so unwritten bytes keep the previous
command's values (deterministic, reproduced). 0x58e6a0 always sends the
building type's high byte as 0 (`shr cl, 8` on a byte). SendMoveGroup
attack-moves (MoveUnitsMode3) when the group has no target settler and has
the steal flag, no target building or defends; a defending group stays while
enemy bowmen are within 30 of its first member (0x58a610 on
`g_aiEnemySearch` 0x7e5de4).

The building placement check the AI uses is the simulation's own
`CGameData::CheckBuildingSite` 0x4d99e0 (verified; called from 0x575df0
and 0x5760d0 on `ComputerPlayer::world`; the mode argument there is still
to be read).

## Battle spells (session 53)

`AI::CastBattleSpells` 0x5953b0 (from RunMilitary 0x58f990, when a per-player
counter at 0x7e5918 has passed 75; it is then reset) walks the player's mages
(settler list 36). Per mage, by
the mage's own race, bit k is set when `Player::mana` pays (unsigned >=)
`Player::spell_mana[battle_spells[race][k]]` (slots from
`AI::InitBattleSpellSlots` 0x590870: the index of the race's battle spell
in `g_raceSpells`). With any bit, it counts the enemy soldiers within 20 of
the mage (`AI::CountEnemySoldiersNear` 0x58a2c0: players not of the
player's team, the nine soldier lists, TileDistance) and tries the race's
casters in a fixed order; a caster whose bit is set gets one
`CGameData::Random` draw and runs if the draw's low word is above 25000
(about 24 %), else the next one is tried. Order: Romans 11, 10; Egyptians
13, 15, 12; Asians 14, 17, 16; Amazons 24 (on the slot-1 bit), 25 (on the
slot-0 bit), the crossed pairing being an original bug (kept). The casters
(0x5957c0..0x596210, stdcall (player, mage, enemies, minimum 0)): the
Romans cast nothing in campaign mission 67; 11, 24 need at least 5
enemies, 13 at least 4, the others more than the minimum (0, i.e. any
enemy). Targets: the first settler of the wanted kind among the first 500
map offsets around the mage: enemy soldiers (10, 11, 24), own soldiers
(12, 16, 17), enemy bowmen (types 8, 30, 33: 15, 25); 13 casts at a
random map position (two draws, y first), 14 at the player's start
position when the members of its unit groups 1..9 have at most a third of
their start health. A mage of a race above 3 makes the original read its
mana bits from stack leftovers; that leads at most to a side-effect-free
enemy count, never a cast (ours skips such mages).

## Randomness and determinism

The AI uses only the simulation's RNG `CGameData::Random` 0x4feb70 (13
call sites: 0x568890, the T_DO_BUILD_HOUSE_NOTE code 0x56cd90, 0x5868a0,
0x58f990, 0x590da0, 0x593180, 0x594080, 0x594d40, 0x594f70, 0x595050,
0x5952d0, 0x5953b0, 0x595bb0). No call of the CRT's `rand` (R: the AI
range calls only operator new/delete, memmove, atexit, sprintf, the EH
helpers, two lock helpers and `__ftol`). So computer players are part
of the deterministic simulation, and their commands are in every
recording; the determinism trace hashes the world, not the AI objects
(which live on the heap), so an AI difference shows up only once it
changes a command.

## Data the AI reads from the world

Through `g_aiWorld` / `g_aiMapWorld` (both the CGameData; R): map size
(+0x2d2d0), tiles (owner, flags, walk region, area, resources), player
records (active, team, start position), building records (owner, type,
buildup, position, settings), pile and area records (`AI::AreaGoodsAmount`
0x59dc10, `AI::CountBuildings` 0x59dac0, `AI::BuildingArea` 0x599610),
settlers (to collect soldiers for attacks, 0x594080 family).

The full list (b2-part5: `python tools/world_fields.py regions|fields NAME
--range 0x54cbd0-0x59fcd0`; lower bounds, see the tool's limits) and
the layout.h field each offset falls in. Every one is a named field
(none of them reads an `unk` one):

| Region | Fields read (offset: layout.h name) |
|---|---|
| scalars | +0x298 from 0x2d038 (the map size, +0x2d2d0) |
| events / pendingEvents | the AI event ring's reader (1 function) |
| tiles | +0 settler, +2 object_number, +6 terrain, +7 object, +8 owner, +0xa flags, +0x10 walk_region, +0x11 resources, +0x14 area |
| areaHwm, areas | +0 player, +8 pile_list, +0xa piles_by_goods, +0x71 (a byte of requests_by_goods), +0x10c (in buildings_b), +0x12a settlers_by_type, +0x18a settings1, +0x23e..+0x240 settings_extra (lea) |
| offsetTable | the ring offsets (14 functions) |
| activeSettlers, activeSettlerCounts | +0 / +4 per player |
| players | +0 active, +4 race, +0xc team, +0x10/+0x14 start, +0x24..+0x68 settler_lists, +0x80 soldier_strength, +0x8c mana, +0x94 spell_mana, +0xc4 population, +0xc8 population_limit, +0xd4 surplus_carriers |
| piles | 2 functions |
| settlerHwm, settlers | +0 owner, +1 art, +2 race, +3 health, +4/+6 x/y, +0xe job, +0x10 next |
| buildingHwm, buildings | +0 owner, +2/+4 x/y, +6 art, +8 worker/garrison, +0xa/+0xc door, +0x18 request_flags, +0x19..+0x1b and +0x1f the kind bytes, +0x21 buildup, +0x30/+0x32 work_x/work_y |

## Plan for the next rounds (bottom-up)

Frontier after batch 1 (`python tools/frontier.py --range 54cbd0 59fcd0`):
215 READY, 72 NEAR. Suggested packages:

1. **A2: remaining small helpers** (READY, mostly < 70 instructions):
   the `0x5693c0..0x569c90` family (T_ECONOMY_AGENT conditions calling
   RecordBestCandidate), `0x5995c0..0x5999e0` / `0x599510..0x599870`
   (map/tile queries of CompMapWorkerAgent), `0x58ed30`, `0x58ed70`,
   `0x58ecb0`, `0x59dbb0`, `0x59dc70`, `0x5930f0`, `0x593140`, `0x593f50`,
   `0x5720c0`, `0x571d00..0x572420`, `0x597110..0x597260`.
2. **A3: CComputerPlayer core**: done (session 48): the note tree, the
   agents, the destructor, StartBestBuilding and the note callbacks (18
   functions, see the note life cycle).
3. **A4: command senders** `0x58e220..0x58ec33`, `0x590990..0x590d86`
   (need `MessageQueue::Push` and `0x4318a0`; Push is a pass-through hook
   of the recorder, so the emulator must probe it as a callee).
   `0x590990` alone unblocks 10 functions.
4. **A5: Cevaland** (land evaluation): `0x5540f0`, `0x5547a0`,
   `0x5548b0`, `0x5540a0` done (session 54, see "The land evaluation
   grid" below); open: `0x553e10`/`0x553ea0`, the lists `0x5593a0`..`0x55a440`
   (SEH, Watcom-style containers), then `0x554980`, `0x555260`,
   `0x556080`, `0x556630`/`0x5579d0` (1,361 instructions each).
5. **A6: agents' run functions**, smallest first: T_SAFETY (0.7k),
   GLOBAL_EXPAND_EMPIRE (1.4k), T_ECONOMY and CCentrumCheck (4.2k each),
   T_MAP_WORKER (7.3k), T_ATTACK (10.2k), the census/military 0x58f990
   (10.1k), then 0x550f80 itself and the constructor 0x550900 / 0x550a30.
6. Whole-game evidence comes with every recording (computer players run
   in all of them); `--skip-hooks` can isolate an AI replacement when a
   replay diverges.

## The land evaluation grid (session 54, V)

One `AiGridCell` (0xc4 bytes) per 8 x 8 tiles; fields named in
ai_layout.h, how each byte is computed in `ai_evaland_cells.cpp`.

- `EvaluateCell` 0x5540f0 tallies the cell's tiles by terrain class:
  water tiles give the flags (has water / no water) and the fish (kind 0
  resources), grass tiles the stones, trees and grain / wine / rice land
  percentages (TileSlope < 7 grain, >= 7 wine; swampy grass 0x15 rice),
  mountain tiles the five mine resources, stream tiles (class 0x60) the
  waterworks' water. Amounts are stored halved, but a sum above 250 as 250
  (so 250 -> 125, 251 -> 250; quirk kept).
- `UpdateNextCells` 0x5547a0 (every computer player step): the cursor
  visits up to 64 cells and re-evaluates up to 4 owned ones (and their 3 x
  3 sums, GridSumAround 0x554530). `ReevaluateAroundTile` 0x5548b0 does
  the 3 x 3 cells around a tile.
- `DiscountExploitedResources` 0x59bc20 (every 71 steps): for the
  player's finished woodcutters, stonecutters, mines and fisheries the
  3 x 3 sum of their resource is divided by 8 in the building's cell and by
  4, 2, 1 in the square rings 1..3 of cells around it; the 4th ring's
  shift count 3 - 4 wraps to 31 on x86, so those sums are **cleared**
  (quirk kept). Only cells whose centre tile the player owns; only when
  the work point is on the building's row or column.
- `CountResourceInOwnersLand` 0x599a30 / `CountPlayersResourcesAround`
  0x599f50 count a resource on the player's tiles of a cell / of the 3 x 3
  cells whose presence byte is set. Slope exactly 7 counts as grain, rice
  and wine land; fish (goods 8) is not handled (DebugLog per owned tile).
- The per-player building-type bitsets at +0x24 are filled at the start by
  `MarkBuildingTypesInLandGrid` 0x5723a0 (once, guarded by
  g_aiMarkBuildingTypesPending 0x7312ac).

The ground request's site search (`ai_ground_request.cpp`, V): CheckSite
0x5760d0 rates a tile (0 = impossible, else CheckBuildingSite's earth
class; mines need g_aiPlayerSetup->min_mine_resources nearby, fields keep
their work radius from the request's place, every site keeps away from
the player's fields' work areas and from its buildings of the same type,
g_aiSameTypeDistance 0x731a88). CheckAndImproveSite 0x575df0 then moves a
mine to the richest spot among the first 100 offsets and other buildings
(not the small tower) to the best-rated of the first 150 offsets.
SetForestersWorking 0x59c0f0: foresters work while the area's logs / 5 <
its woodcutters (AiPlayerData::building_counts[2]).

Open questions: who makes the
AiPlayerData nodes (one per economy area, see step 4 of 0x550f80) and
when; what
0x4318a0's flag is in multiplayer (G: only the host runs the AI).

## Forced production, wood emergency and tools (session 55, V)

`ai_force_production.cpp`. `COMP_ForceProduction` 0x572fc0 sets the area
node's `force_production` and sends SetAreaCondition commands: on, with
little coal (< 5) or iron (< 3) in the area, it enables the conditions for
coal / iron production (kinds 1..9, per race 10 / 11 / 12 / 47); off resets
them to other values (details in the function's header comment; the
meaning of the condition kinds is still open). Its log texts are swapped
("AUS" when switching on). `COMP_EmergencyPowersActWood` 0x573670 sets
`short_of_wood` and stops every site still missing boards except the wood
industry and small towers (restarts them when the emergency ends).
`AI::EnsureGoodsSupply` 0x573760 / `AI::OrderMissingTools` 0x59bf70 /
`LOCAL_WARE_REQUEST_AGENT::CheckWorkerOrTool` 0x57abc0 decide whether a
building's worker can start: per building type `g_aiBuildingToolAndWorker`
(0x732804) gives the tool and the worker's settler type; a missing tool
raises its goods priority and forces production while a toolsmith exists.

## The Execute chain (session 55, V)

`ai_request_execute.cpp`: slot 10 of the request agents carries a build
request out: T_DO_BUILD_HOUSE_AGENT::Execute 0x5656e0 -> its child of type
2 -> HOUSE_REQUEST_AGENT::Execute 0x5789b0 (100 if placed) -> its child of
type 1 -> HOUSE_GROUND_REQUEST_AGENT::Execute 0x576610 ->
HOUSE_GROUND_REQUEST_NOTE::PlaceBuilding 0x576430 (tile still own, no own
small tower within 16 for military sites, AI::IsAllowedBeforeBasicEconomy
0x5721a0, then OrderPlaceBuilding). Before the basic economy stands only the
first woodcutter, stonecutter, sawmill and forester and up to four small
towers may be placed.

Session 55 (V, `ai_request_agents.cpp`): the reports back up the chain
(slot 9). HOUSE_GROUND_REQUEST_AGENT::WorkOnNote 0x576530 checks
`positions_per_turn` (AiPlayerSetup +0) spiral positions per turn and
reports 100 with the site (x | y << 16) or 0 when the spiral runs out;
HOUSE_REQUEST_AGENT::NoteReported 0x578920 waits for both children (ground
and ware request, state bits 1 / 2, `reports`, `site` +0x28) and reports
100 with the site only if both succeeded; T_DO_BUILD_HOUSE_AGENT::
NoteReported 0x5656a0 sets the build order's state (2 placed, 8 site found,
4 no site). COMPUTER_PLAYER_AGENT::Run 0x5846a0 asks for a small tower
(priority 20000) every `small_tower_interval` (setup +0xb2) * 14 + player
runs.

## The site trees (session 55 round 2, V)

`AI::SiteTree` (ai_site_tree.cpp, layout in ai_layout.h) is MSVC 6.0's
`std::_Tree` (red-black tree, `<xtree>`) compiled into Cevaland.cpp: 38
per CEvaLand area record, values of 6 bytes (`SiteValue`: key byte, a
padding byte copied along, two words), ordered by the key, equal keys
after the older ones (`_Multi` = 1). Node 0x18 bytes: left, parent,
right, value +0xc, colour dword +0x14 (0 red, 1 black); +0x12..+0x13
never written. The nil node is shared by all site trees
(`g_aiSiteTreeNil` 0x7e0570, made by the first tree, freed with the last:
`g_aiSiteTreeNilRefs` 0x7e0574); the farm / rice farm / vineyard finders'
`map<u8, position, greater<u8>>` is a second instance with its own nil
(0x7e80a8 / 0x7e80ac; library rows 0x59c330.., not reimplemented).
Verified: constructor, destructor, _Init, copy constructor, _Copy (both),
insert, _Insert, erase (with rebalancing), erase(first, last), clear,
_Erase, ++ / --, and MakeBuildOrders' erase / it-- wrappers 0x580240 /
0x580270. Every operation takes `std::_Lockit` (0x61e6e3 / 0x61e77f) like
the library code, also nested in the inlined _Min / _Max / rotations; the
replacements take it at the same places (msvc6/lockit.h) and the
emulator compares the order of those calls (LOCKIT_PROBES). Quirks of the
library code kept: erase writes the nil node's parent link; insert's
result pair has 3 padding bytes of stack leftovers (ours 0).

## Work areas of new production buildings (session 55 round 2, V)

`ai_work_area_finders.cpp` / `ai_work_areas.cpp`. The finders walk square
rings of grid cells around the building's cell (ring r: from (x + r, y - r)
four sides of 2r cells, -x, +y, +x, -y) and return a cell centre.
- Farm 0x59ac50 (rings 1..3): score = owned grain land in the cell + 8 *
  (1 - |dx| - |dy| - ring - penalty), penalty 4 straight below the
  building's cell, 2 for the other cells below, 0 above; cells near another
  farm's work area (HasSameTypeWorkAreaNear) are skipped. The best score
  wins, but through a `std::map<u8, ...>` keyed by the score's LOW BYTE with
  unique keys (the first cell of a key stays). Rice farm 0x59b0a0 / vineyard
  0x59b430: the same with the 3 x 3 rice sum / the cell's wine land, no
  distance term.
- Woodcutter 0x59a3a0 / stonecutter 0x59a8d0 (rings 1..5): if the area
  stores more than 10 logs / stones, the owned cell with the FEWEST trees /
  stones (an ascending AI::SiteTree, key = count's low byte; G: thin out a
  sparse spot when wood is plentiful), else the first cell with any.
- Fishery 0x59b780 (rings 1..7, no bounds test): the first cell owned by
  the player whose 3 x 3 fish sum is not 0. Builds an unused SiteTree.
- Waterworks 0x59ba90: the first owned cell with stream tiles and water.
The stored values' padding byte is an uninitialized stack byte in the
original (ours 0; the nodes are freed before the return; emulator
ignore_bytes with the self-test WrongFarmKeys).

## Area records and the CEvaLand's construction (session 55 round 2, V)

`ai_area_records.cpp`; layouts `AiArea` (0x73c bytes, value offsets) and
`AiAreaNode` (0x744) in ai_layout.h. Findings:
- The record has 39 site trees at +0x4cc (not 38); `AiPlayerData::unk550`
  (the fishery condition 0x5693c0) is `site_trees[7].size`.
- The copy constructor 0x55a440 skips the padding bytes and copies the
  per-type tree pointers (+0x3e8, 57) verbatim: in a copy they still point
  at the source record's trees (AddArea appends a copy of its stack
  record and resets them in the new node right away, session 56).
- RemoveArea 0x558e80 removes only the first record with the area id and
  sets `areas_changed[player]`; EAX = the new size (head when not found).
- Acquire 0x553d30 / constructor 0x553e10 / Init 0x553ea0: grid side =
  map size / 8 (signed), cells constructed (bitsets 0x559240 through the
  vector constructor iterator 0x42c9d0) then zeroed, EvaluateAllCells,
  SumAllCells, g_aiLandEvaluation = this. Out of memory: "pEvalMap" (line
  70) / "map_part_list_ptr" (line 141). The 20 lists' allocator byte is
  the high byte of each list's own address (constructor 0x553e70 reads it
  from the saved ECX).

## The area site lists (session 56, V)

`ai_area_site_lists.cpp`, `ai_area_events.cpp`. Each area record keeps,
per building type, the candidate places of the area: grid cell centres
in a site tree ordered by a rating byte (`kSiteTreeOfType` in
ai_layout.h maps the 57 types to the 39 trees; the races' variants share
a tree: 31 drinks, 33 small temples, 34 large temples, 35 workshops and
the gong, 36 residences, 5 both sulfur mines; types 0, 15, 16, 18, the
military buildings, have none).
- **FillAreaSiteLists** 0x556630 empties all 39 trees and visits the cells
  whose centre tile the player owns and lies in the area. Own resources:
  woodcutter / stonecutter when the 3 x 3 trees / stones sum is above 5
  (key = CountPlayersResourcesAround), iron / coal / gold mines (sum > 5,
  key = CountResourceInOwnersLand of the cell), Asian sulfur and Egyptian
  gem mines only for that race, fishery (fish sum > 5 and fish in the
  cell; key = the sum's low byte), farm (grain land > 20 %), rice farm
  (rice sum > 5), vineyard (wine land > 10 %), waterworks (stream tiles
  and water; key = the stream tiles). Then the building types in the
  3 x 3 cells' per-player bitsets: "military" = small towers + 2 large
  towers + 3 castles, added to every rating; e.g. iron smelter = military
  + 8 (iron mines + coal mines), sawmill = military + 2 (4 woodcutters -
  sawmills), forester = military + 2 (2 (2 (2 (woodcutters - farms) - iron
  smelters) - iron mines - coal mines) - foresters). The full list is in
  the code. A rating > 0 goes in with its low byte as the key (wraps at
  256). The race's tail: Romans the charcoal burner, Asians the powder
  maker, Amazons the apiary.
- **RefillAreaSiteList** 0x5579d0 (player, area, type) does it for one
  type of one area (ProcessPendingEvents after a site was placed, the map
  worker's MakeBuildOrders). Quirks kept: the mines' keys come from
  CountPlayersResourcesAround (3 x 3) instead of the cell count, the
  waterworks' key is the water count, a storehouse counts barracks four
  times (Fill: twice), the charcoal burner / powder maker / apiary are
  rated for every race, and the workshops (31, 47, 48, 50) are rated into
  tree 34 (the large temples') while tree 35 is emptied: after a refill
  the workshops' candidates are gone and the large temples get extra ones.
  Residences, the lookout tower and the hospital are never emptied.
- **Who reads `site_tree_of_type`** (2026-12-06, from the replaced code,
  which covers every AI function): only the map worker's medium / large
  residences (type 24's pointer, the farm's tree; 0x57e44b / 0x57e521).
  Otherwise MakeBuildOrders and the economy take the
  tree by the fixed index kSiteTreeOfType, never through the pointers. So
  the pointers AddArea leaves uninitialized (types 0, 15, 16, 18) are never
  read.
- **AddArea** 0x555260 builds the record on its stack (force_production
  1, unk014 0xff, the residences' countdowns from g_aiCandidateDefaults),
  fills it, appends a copy and then works on the new node: building
  counts, without the basic economy the countdowns coal mine 400, iron
  mine / iron smelter 500, `sites`, COMP_FoodForMinesOptimum, and the
  type -> tree pointers. **Open point resolved:** the copy constructor's
  verbatim pointers (into AddArea's stack record) are replaced right after
  the insert for every type with a tree; types 0, 15, 16, 18 keep the
  stack record's uninitialized pointers (nobody reads them for those
  types as far as seen). std::list never moves nodes, so the pointers
  stay valid.
- **COMP_FoodForMinesOptimum** 0x572a30: per mine type in the record
  (coal: bread, iron: meat, gold and gem mines: fish, sulfur: rice) three
  SetAreaCondition commands (kinds 30..42; 0 off, 16 on): food in stock
  switches the mine's food conditions off, none switches them on (log
  lines "Brot / Fleisch / Fisch vorhanden" or "KEIN ...").
- **COMP_FoodForMines** 0x5724e0 (V, session 57; every 841 steps from
  0x550f80 step 8) shares the food between coal, iron and gold mines by
  how short their ore is: stocks coal / 2 (halved), iron ore, gold ore
  (AreaGoodsAmount). With `force_production` set and no coal or no iron
  ore it only switches the gold and gem mines' food conditions off
  (ForceProduction). Otherwise per mine type the record counts: share =
  100 - ore * 100 / total, normalized to percent = share * 100 / sum
  (integer idiv); all three within 25 of each other: plain
  COMP_FoodForMinesOptimum; else each counted mine's three food
  conditions (coal 36/30/40, iron 35/31/41, gold 37/32/39) get
  percent * 16 / 100 (0..16, the scale of "on" = 16), so the mine with
  the scarcest ore gets the most food. A type the area doesn't have
  counts 0, so the optimum needs all three types (a sum of 0 or a stock
  of 0 ends it without commands).
- The 20 lists' constructor 0x553e70 / destructor 0x5591e0 and the grid
  cells' bitset constructor 0x559240 have no function starts in Ghidra's
  list (re/extra_functions.tsv).

## The AI event ring (session 56, V)

`CEvaLand::ProcessPendingEvents` 0x554980 (step 2 of 0x550f80) drains the
world's ring of AI events (world+0x2f990, 1000 x {type, a, b}; queued by
CGameData::QueuePendingEvent 0x4e8ba0) and keeps the land evaluation up
to date; `ai_area_events.cpp`.

| Type | Queued by | a, b | Handling |
|---|---|---|---|
| 1 | BuildingDone | building | AI::OnBuildingFinished 0x573890 |
| 2 | CheckBuildingSite | site | owner a computer player: its type bit in the cell, the record's count and `sites` + 1, then the dependent types' site lists refilled (woodcutter: forester, sawmill; coal mine: tool/weapon smith, iron/gold smelter; iron mine: iron smelter; iron smelter: the smiths; mill, waterworks: bakery; bakery: mill; farm: mill, bakery; small tower: record `steps_since_expansion` = 0, the list head's bytes when there is no record); **returns 1** (one new site per step) |
| 3 | CrushBuilding | x, y | kept for the next 6 |
| 6 | CrushBuilding | type, player | the type's bit cleared unless a building of the type stands in the 8 x 8 block (log "Hier ist noch ein Haus dieses Types!"); the record (area at the block's last tile) count - 1 ("Durcheinander bei ABRISS!" if another stands and the count hits 0) |
| 4 | area functions | area | the record follows the area's owner: RemoveArea / AddArea, or FillAreaSiteLists + CountNodeBuildingsByType while populated (AreaPopulation) |
| 5 | UpdateSoldier | building, old owner | the type bit moves from the old to the new owner (computer players only) |
| 7 | UpdateSettlers | building | G: the worker finds nothing: a woodcutter gets a new work area (FindWoodcutterWorkArea), a stonecutter one from **the farm finder** 0x59ac50 (quirk kept; FindStonecutterWorkArea is 0x59a8d0), coal, gold, iron, sulfur and gem mines are torn down |
| 8 | UpdateEnvironment | x, y | ReevaluateAroundTile |

Event 1: `AI::OnBuildingFinished` 0x573890, see "A finished building" below.

## Construction (session 56, V)

`ai_computer_player_init.cpp`. `CComputerPlayer::CComputerPlayer` 0x550900
(world, message queue, player, first): fields, vtable 0x65a530; with
`first` non-zero InitAiGlobals 0x551b80 (the first computer player of a
game); g_aiMilitaryResetRequest (0x7e3410) takes `first` while it is 0;
then `Init` 0x550a30: empty blackboard (handlers and note lists 0xffff),
one agent per kind of g_aiAgentKinds (0x7312b0: 0..10), the shared
CEvaLand (Acquire), and for every economy area the player owns: AddArea,
SendToolSetting10 1, transport orders (SendChangeTransportOrder (3, 3),
(2, 3), (1, 3); Egyptians (3, 3), (1, 3), (2, 3)), area conditions
(Egyptians 25, Asians 5 and 6, everyone 2; value 8). Once per game
MarkBuildingTypesInLandGrid. `area` = 0xffffffff (the first step takes
the first node).

## The expand agent (session 56, V)

`ai_expand_empire_agent.cpp`. GLOBAL_EXPAND_EMPIRE_AGENT::Run 0x56CD20
works only when StartBestBuilding has taken a small tower
(best[57 + 15].score): it steps its cursor to the next garrisoned military
building and calls MakeBuildOrders 0x56CD90 with that building's position
and territory radius (AI::TerritoryRadius). MakeBuildOrders looks at the
point radius + 5 steps away (AI::WrappedPos::Advance):
- when the area node's `steps_since_expansion` (+0x20, counted up per
  step) is above 4200, in all six directions; the first point in another
  area of the same walk region, not another player's tile, next to foreign
  land (HasForeignCellAround) gets the small tower;
- otherwise in one random direction (CGameData::Random % 6), the same
  checks without the owner test. Then a second Random % options (one
  option per kind of site the area has no sites of: trees, stones, iron,
  coal, gold, fish, water, farmland; by race vineyard / gems / rice land and
  sulfur) decides between building at once (0, unless trees or stones are
  missing) and a search of the grid cells within the setup's radius
  (+0xC2) for a cell in another area with a wanted resource (trees > 10 /
  stones > 10 first when missing, else water, fish, race resources, coal,
  iron, gold, farmland > 20).
Quirk kept: the search only decides *whether* to build; the tower always
goes to the advanced point, not to the cell found. The order is a
T_DO_BUILD_HOUSE_NOTE (small tower, value 32) unless one is within 24
(HasSiteNoteNear). The site trees' sizes it reads show what the 39 trees
of an area record hold (index: 0 trees, 1 stones, 2 iron, 3 coal, 4 gold,
5 sulfur, 6 gems, 7 fish, 8 water, 15 farmland, 24 vineyard, 29 rice land).

## The map worker agent (session 56, V)

`ai_map_worker_agent.cpp`. T_MAP_WORKER_AGENT::Run 0x57CDE0: every 14th
run, MakeBuildOrders 0x57CE90 for each taken candidate best[57 + type]
with a score, then clears it. MakeBuildOrders is a switch of 55 nearly
identical cases, written as a table (kRules): IsAllowedBeforeBasicEconomy,
then the highest-keyed site of the type's site tree (index per type, e.g.
storehouse 23, sawmill 13, forester 14, the temples share 33 / 34, the war
workshops 35), erased from the tree; an empty tree asks
CEvaLand::RefillAreaSiteList 0x5579D0 for new sites and stops. Then one or
two checks (no order of the type in the area; no order near; no own
building of a type near; for the forester no forester bit in the grid
cells around, CEvaLand::HasBuildingTypeNear 0x558F00 given the tile
position as a cell position) and a T_DO_BUILD_HOUSE_NOTE with a value per
type (6 for mines, 16..48 for others). Special cases: large tower / castle
at the candidate's own position (with OutputDebugStringA "ooo RAINER Baue
BigTower / Castle"); the castle is only ordered when another own castle is
within 60 (the HasBuildingNear test is inverted against all the others;
kept); the small residence goes to the next garrisoned military building;
the medium and large residence take their site from the tree the farm's
type pointer (site_tree_of_type[24]) names and never refill it; the
lookout tower (6) orders a coal mine (7); the Amazon large temple (55) asks
IsAllowedBeforeBasicEconomy about the large pagoda (45); the mill checks for
waterworks within 24. The small tower (15) and donkey farm (49) do
nothing here (the expand agent places towers).
HasBuildingTypeNear's rings all start at (x + 1, y - 1) (shifted squares
instead of rings; kept).

## Weapon shares (session 56, V)

`T_ECONOMY_AGENT::AdjustSoldierShares` 0x56A840 (ai_soldier_shares.cpp):
the area's population picks a stage (> 250, > 100, > 40, else 0; the 250
is g_aiPopulationStages[3] / 2); when it differs from
`AiPlayerData::share_stage` (+0x1C, 0xFF at first) the three weapon shares
of the area (Area +0x23E..+0x240, G sword / bow / spear) are moved towards
g_aiWeaponShares[stage] ({10,35,30}, {25,30,25}, {35,25,20}, {45,20,15})
with one ChangeToolSettings command per 5. Quirk kept: a population of
exactly 40 keeps a stage that was set before.

## A finished building (session 56, V)

`AI::OnBuildingFinished` 0x573890 (ai_building_finished.cpp; from the land
evaluation's event processing 0x554980), only for computer players
(Player::active 2): the owner's area nodes of the building's area count
one construction site less (AiPlayerData::sites +0x24) and unblock the
type; then a follow-up order by type: the work area of a farm, waterworks,
fishery, rice farm or vineyard (its finder, then SendSetWorkArea), the
toolsmith's tool settings cleared, goods 13 (and 12 for the large one)
secured for the medium / large residence, a garrison order for a large
tower or castle, and for a gem mine every own gold mine and gold smelter is
torn down (G: the Egyptians trade gold for gems).

## The centre check agent (session 56, V)

`CCentrumCheckAgent::Run` 0x560E00 (ai_centrum_check.cpp; kind 10) is
the computer player's caretaker of resource buildings, not of a "centre":
every 42nd run it walks all its finished, manned buildings. A woodcutter /
stonecutter whose area stocks more than 10 logs / stones moves to trees /
stones near the player's fields that no other cutter works; otherwise,
once its work cell is empty, it gets a new work area or is torn down (a
woodcutter only on farm land without a forester within 30). Waterworks get
a new work area when their counter (+0xC) passes 60, foresters only count
(+0x12), and mines whose MineSuccessPercent is 1..6 are torn down. Every
change re-evaluates the land grid around the position first.

