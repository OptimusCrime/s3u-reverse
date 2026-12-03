# Logbook archive: November 2026

Moved out of `LOGBOOK.md` on 2026-11-24 (session 51) to keep the
logbook short. Nothing here is current: the plan is in `LOGBOOK.md`,
permanent facts in `CLAUDE.md` and `docs/`, the backlog in `docs/todo/`.
Search it (`grep`), don't read it whole.

## Earlier "Current focus" material (sessions 1-48)

**Done in session 47:** `CLogicThread::ExecuteCommands` 0x535990 verified
(all commands, one hook); computer players batch 1 (37 functions, AI
structure in `re/computer_players.md`); readability of map_effects,
pathing, logic_helpers, player_queries, pile kinds unified, miner aliases
dropped. Round end: see its entry.

**Done in session 46** (details in the session entries): Release is the
emulator's default build; all 32 spells verified (packages S1/S2); the
game-end check `CLogicThread::CheckGameEnd` 0x511c50 with the victory
conditions; ExecuteCommands analysed (`re/execute_commands.md`, enums
`NetMessage`/`CommandId`) and its 8 simulation callees verified; renames
(catapult/castle/field/small-tower functions, CGraphicsData,
BuildingWorkshopBytes); 17 leftover worktrees and 30 stale branches
removed. Round-end checks: see the round-end entry.

**Done in session 45** (details in the session entries): struct pass
(typed globals, real class layouts, named world fields; worklist
`re/typed_access_todo.md`, now 0 raw offsets/addresses); `GameWorld` ->
`CGameData`; readability pass of all simulation files
(`docs/coding_style.md`, `game/enums.h`; left: pathing.cpp, UI/framework/AI
files, map_effects.cpp, the typed-field switch, see TODO.md); text
recordings v4; play-and-record tool; faster verification tooling
(selection by compiled code, quick mode, Release build for the emulator).
New code follows docs/coding_style.md. Emulator policy: CLAUDE.md.

**Core gameplay first, no network (user decision 2026-11-09, after
batch 27).** Skip network code entirely for now: CNetThread, `Lobby::*`,
`LobbyClient::*`, DirectPlay, the CLM* messages. Single player against
computer players is easier to test and online play may not matter. The
user may provide a late-game save file later. Order:

1. **Building-site chain** - done in batch 28: CheckBuildingSite 0x4d99e0,
   PlanSiteLevelling 0x4da440 (was "EvaluateBuildingFootprint"),
   AddBuildingSite 0x4dd280, plus IsFreeCastleSite 0x508420 and
   IsGoodStartPosition 0x5081a0 (start positions).
2. **CGameData::GenerateRandomMap 0x5166d0** - done in batch 29 (the random map
   generator), with ExpandTerrain 0x519440, MarkTerrainEdge 0x51a2e0 and
   BuildRegionsAndAreas 0x51a580. GenerateRandomMap only runs for random maps, so it
   has whole-game evidence since session 40 (`--random-map`,
   tools/check_random_map.py).
2b. **Refactor batch - done 2026-11-10:** typed world structs
   (`src/s3re/game/layout.h`), all replacement files converted, no raw
   offsets left (`tools/typed_access_lint.py` in `inventory.py check`).
   **Next: step 3, as the parallel round of 3 packages planned in
   `re/update_settlers.md`.** Started 2026-11-10 (session 43, cut to one
   hour by the user): package C batch 1 = 3 functions (UpdateShadeAround
   0x519670, SetTerrain16Patch 0x51ba00, CountOtherPileClaims 0x510800).
   **Package B (session 44): 27 of 28 done and verified; left:
   UpdateSoldier 0x50e9f0: implemented on branch
   `wip/package-b-update-soldier` (commit 7461635), not in main yet; see
   the session 44 entry.**
   **Package C is complete (2026-11-10, session 44, parallel worktree):
   all 22 functions verified** (batches 2-6; session entry below). Left of
   the round: WalkSettler and UpdateSoldier (below), FollowRightWall
   coverage, the renames in TODO.md. Round-end checks
   done (see the round-end entry of session 44).
   **Package A (session 44): 25 of 26 done** (all of Dirk\Pathing.cpp,
   AddTileTraffic, IsWalkingJob, IsStationaryJob); **left: WalkSettler
   0x500860** (analysis in the session 44 entry).
3. **The 27 undone callees of CGameData::UpdateSettlers 0x4e9670** (17,525
   instructions), small ones first. Decide the x87 question first (below).
   READY after batch 29 (instructions): 0x50e320 (28), 0x519670 (63),
   0x50e140 (65), 0x50ccb0 (69), 0x50cb20 (72), 0x50dd20 (111), 0x51ba00
   (158), 0x5449f0 (207, MapEffects tables), 0x544630 (209, MapEffects
   tables), 0x5046b0 (221). NEAR: 0x505820 (52), 0x4d97b0 (126), 0x4fec10
   (159). Big blockers: 0x500860 (3,097, walking), 0x50e9f0 (1,791),
   0x4dbc50 (1,440), 0x50cf50 (919).
4. **CGameData::UpdatePhase2 0x4e05e0** (4,919 instructions, 8 undone
   callees).
5. **UpdateSettlers itself**, split internally (e.g. per settler job) but
   hooked as one unit.

x87 floating point (proposal, batch 28, not decided yet): the simulation
range 0x4c0000..0x560000 has very little real x87 code: 4 `fsqrt`, 4 calls
of `_ftol` 0x61fe98, a few `fild`/`fmul`/`fstp` (the ~231 `fidiv [esp]`
and the `fisttp` lines dumpbin shows are data decoded as code, e.g. jump
tables). The game never sets the FPU control word itself: every `fldcw`
is in the CRT (`_ftol` switches to truncation and back; the math library).
Windows starts threads at 53-bit precision, round to nearest (0x27F), and
plain DirectDraw doesn't change it (only Direct3D device creation does).
So x87 results equal IEEE double arithmetic, which our SSE2 build
produces with `double` (`/fp:precise`, no FMA contraction) as long as the
operations happen in the same order with the same operand widths
(`float` stores rounded where the original stores a `float`) and `_ftol`
is reproduced as truncation toward zero. Proposal: write such code with
`double`, keep the original's operation order, add emulator specs (the
emulator runs real x87 code) with values near rounding edges, and confirm
the control word once at runtime (log `_controlfp(0, 0)` from a hook on
CLogicThread::Step in the game thread). Fall back to inline `__asm` x87
only if a difference shows up. CRT transcendental functions (sin, atan,
pow) would need the original CRT code; none were found in the simulation
range so far.

Earlier (still valid as background):

**More reimplementation coverage, verification may lag (decided
2026-11-09).** The user wants the number of reimplemented functions to
grow faster; verification can follow later or when a caller needs it.
Convention: a reimplementation without evidence uses `S3RE_HOOK_UNVERIFIED`,
inventory status `reimplemented`, hook `unverified`; it is only installed
with `s3re_launcher --unverified`, so default runs and whole-game checks
stay on verified code (CLAUDE.md, "Unverified reimplementations"). Cheap
evidence (an emulator spec) is still written whenever it is quick.

Evaluation (2026-11-09; numbers from `frontier.py`, the inventory and the
disassembly; "READY" = not done, every direct callee done, all game code
0x401000..0x61e4ef, strict view without --library-done):

1. **MSVC6 std::string (STL, 63 functions, ~5,000 instructions)** - the
   single biggest blocker: every game file uses it (~2,400 destructor and
   ~2,000 constructor call sites). Before batch 21, READY was 602; with
   the 13 core members of batch 21 done it is 1,029. All of the STL done
   would give about 1,080 READY game functions (vs 672 before, game
   category only). Needed anyway (game objects embed the layout; the
   standalone build needs it). Easy to verify (emulator, fake heap).
   **Done: core in batch 21, the rest in batch 22 (39 functions incl. game
   classes with string members and logic_error/out_of_range). Only the
   throwing functions remain (bitset::_Xran x3, _Doraise x2).**
2. **Trivial shared stubs that Detours can't hook.** `NoOp` 0x59f200 (a
   lone `ret`, 9 vtable slots) alone blocks 92 NEAR functions; the
   `AdjustorThunk`/`JmpThunk` stubs (0x429d90, 0x429db0, ...) 25 each.
   Too short for a 5-byte detour, and nothing to reimplement. Proposal
   (user decision): let frontier.py count byte-proven trivial functions
   (lone `ret N`, a single `jmp`, `add ecx,N; jmp`) as done, recorded as
   such in the inventory (status `identified`, note "trivial: proven by its
   bytes"), not `verified`.
3. **Compiler/CRT library code: treat as done by mapping, not by hooks.**
   4,286 compiler stubs are identified (1,966 std::string static
   initializers, 2,271 atexit registrations, thunks): they are
   byte-pattern instances of `T global(args)`, and a standalone build
   recreates them as plain global definitions. CRT (506): use the real
   one (frontier already counts it as done). Not worth hooks.
4. **Simulation frontier (0x4c0000..0x560000)** - 100 READY, 124 NEAR.
   Best: 0x504420 (144 ins, 7 callers), 0x542990 (122, 6 callers),
   0x51b7f0/0x51d000 (unblock the area set-up 0x51a580), the AI helpers
   0x551970/0x5519b0 (4 each), the 13 MapEffect make functions. Blocker
   0x50cf50 (919 ins, settler removal?) unblocks 5 (0x51b640, 0x504f70,
   0x50e980, 0x4dbb10, 0x4dee20). Strongest checks (whole-game replay).
5. **File formats: savegames, Picture/GfxData.** Savegame loader 0x508fa0
   (677 ins, called by CLogicThread::OnStart) needs Dirk/SaveGames.cpp's
   chunk readers 0x4a60f0/0x4a6310 (unit 0x4a55e0..0x4a77c0, 30 SaveGame
   functions / 7,200 ins), plus std::string 0x413d70. (Corrected in session
   50: 0x60bab0/0x60bbe0/0x60be20 are the Watcom skip list of CMapFile's
   chunk cache, 0x4a57b0/0x4a5930/0x4a5a60 the stream's Read/Seek/HasError;
   there is no compression, see re/file_formats.md.) (Corrected in session
   50: "Picture" is the credits scroller plus PaintLib/libpng/zlib for the
   lobby banner, re/picture_code.md; the game's graphics loader is
   CGraphicsData alone, re/graphics_formats.md.) Picture and GfxData
   (67, 7,700 ins, 29 READY) were thought to be the graphics loaders: self-contained,
   verifiable by comparing decoded bytes, needed for the macOS port.
6. **Win32/DirectX framework classes** - `Win32::CObject::~CObject`
   0x610330 (13 ins) unblocks 24, `Win32::ThrowWin32Error` 0x610de0 21,
   `CAssertmentFailed` 0x612a20 14; the UI accessor block 0x429d70..
   0x42a180 (4-13 ins each, 17-25 callers each) waits on CScreenElement
   virtuals 0x415xxx-0x418xxx. Many functions per effort, but mostly
   outside the simulation; good "coverage" batches.
7. **Watcom containers (545 classified `WC*` functions)** - template
   instantiations of a few class templates; one C++ template each would
   cover many functions, but each instantiation needs its own hook and
   test. Later, once a caller subsystem (AI, lobby) is tackled.

Next steps (for 2026-11-10, in this order):
- (Savegame checks, 2026-11-09 (37).) Merge the new whole-game evidence
  from `re/savegame_checks.md` into the inventory notes; from now on run
  `python tools/check_save.py "slot N.sav" --ticks 2000
  --against-original` for the three saves at milestones, next to the
  recorded-game check (late-game code paths, later UpdateSettlers).
0. (New order, see the top of this section.) Batch 29 (step 2, GenerateRandomMap)
   is done; next is the refactor batch (2b at the top), then step 3, the
   READY UpdateSettlers callees listed at the top. Optional tooling: start a random-map game unattended, for
   whole-game evidence of GenerateRandomMap. Skip every network
   item below (Lobby 0x602580/0x600f10/0x602850/0x5ec550 etc.). Still
   NEAR in the building area: 0x4dbab0 (needs 0x51b640), 0x4dbb10/
   0x4dee20/0x4deec0/0x504a00 (all need 0x50cf50, 919 ins, probably
   settler removal), 0x4d97b0 (needs 0x4d9250, 349 ins). The start
   placement 0x5074b0 (AddPlayerTowns, 902 ins) now has its two site
   checks done.
1. (Batch 27 done 2026-11-09: assertion/out-of-memory exceptions and
   throwers, Lobby::CMemoryBlock/CLMGeneric, CStaticText, the string
   vector resize 0x40a580 (allocator byte = low byte of n, reproduced),
   0x51d2b0, CEvaLand release, 17 small framework/container/graphics
   members; 44 in all, see the session log.) Next batch, concrete:
   - Simulation: the area set-up 0x51a580 (380 ins, READY now; called by
     CGameData::GenerateRandomMap and 0x4fd540, so whole-game evidence is likely).
   - MapEffects callers: 0x545730, 0x545150, 0x5453f0, 0x5458d0 use x87
     (fild/fsqrt/fmul + _ftol 0x61fe98): decide first how to replicate x87
     results exactly (probably __asm blocks; our build uses SSE2, and the
     game's FPU control word may be single precision). 0x544630 and
     0x5449f0 have no FP but build ~10 local tables indexed by arg2 +
     2*arg1 (check for uninitialized entries).
   - Tooltip opener 0x418550 (callees now done except GDI/COM: needs API
     probes SelectObject 0x655030 / GetTextExtentPoint32A 0x655038 and the
     surface GetDC/ReleaseDC COM probes), then 0x4183c0 and 0x429f10 (25
     callers, 25 unblocks).
   - Win32::ThrowWin32Error 0x610de0 -> CHResult 0x613220 -> its text
     function 0x6134d0 (FormatMessageA / LocalFree probes needed).
   - Lobby: 0x602580 (42 callers) and 0x600f10 (40 callers) are READY;
     0x602850, 0x5ec550.
   - Small READY ones with many callers (frontier sorted by callers):
     0x428d10, 0x5da200, 0x463ab0, 0x4148a0, 0x5da3b0, 0x414770, 0x60b5f0.
2. (Item 2 done 2026-11-09: tools/trivial.py.) Then the UI
   accessor block and Win32::CObject et al. as coverage batches, with
   `S3RE_HOOK_UNVERIFIED` where a spec is not quick.
3. (Done 2026-11-09 for batches 15-21: identical.) Whole-game check
   (`python tools/check_replay.py --recording <file> --against-original
   --ticks 3000`, then `tools/record_call_counts.py`). Batch 21 runs during start-up (all
   1,966 string initializers go through String_FromChars). Record the
   call counts in the inventory.
4. Simulation frontier (item 4) and 0x50cf50.
5. Savegame loader chain (item 5), then map/GFX loaders.
6. Older items: tile base 0x67444 + determinism.cpp fixes
   (`re/world_layout.md`), adopt `re/proposed_structs.h` gradually.

Done (verified: differential tests incl. mutation tests + whole-game
replay identical to the original):
- search/statistics: TileDistance, CGameData::NextSearchGeneration,
  InitStatisticsKernel, ShiftStatistics, AddStatistic
- directions: NeighbourX/Y, Previous/NextDirection, DirectionFromDelta
- players: CGameData::AddPlayerCounter, SubtractPlayerCounter,
  ClearPlayerListLengths
- settlers: CGameData::CanSettlerEnterTile, SettlerGroup
- map: CGameData::IsOnMap, IsInsideMapBorder, TileScreenX, TileScreenY

Batch 8 (2026-11-07, 20 functions; in-process + emulator tests, full
coverage; whole-game check passed, 7 of the 20 called):
- UI state (ui_state.cpp): IsUiSelectionMode, IsUiField298,
  IsUiSelectionParam1/2, IsUiSelectionMode4Field298Is2, IsGameOutcome1,
  ScreenCenterTileX/Y, PushUiFeedback
- free ids (id_allocators.cpp): FindFreeId256/4096/8192
- map areas (map_areas.cpp): AssignTileToArea, RemoveTileFromArea,
  SetTileAreaMarked, SetAreaBuildingSlotA/B
- map marks (map_marks.cpp): Set/ClearDiagonalTileByteB,
  ClearTileByte11Slice

Batch 9 (2026-11-08, 15 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet, so no call counts):
- building/settler tiles (building_tiles.cpp): RemoveBuildingFromTiles,
  LeaveBuildingSlot, MoveSettlerToBuildingTileA/B
- goods piles (goods_piles.cpp): BuildingPileHasGoods, RecountPlayerGoods,
  PileNeighbourBuildingByteE
- tables/rings/timers (world_tables.cpp): AllocBuildingExtra,
  AllocTable36700Record, QueueEvent, QueueMarkedTile, CountDownTimers,
  AddToRecentPositions
- players (player_queries.cpp): FindPlayerByField0C,
  BuildingTypeAllowedForRace

Batch 10 (2026-11-08, 5 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- map_neighbourhood.cpp: IsNeighbourhoodTerrain (0x51b450),
  AreOffsetTilesClear (0x51b3c0)
- world_tables.cpp: QueueMarkedTileTerrain5To7 (0x51ce50),
  QueueMarkedTileNoOwner (0x51d3d0)
- ui_state.cpp: ClampCamera (0x51b4d0)

Batch 11 (2026-11-08, 2 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- world_tables.cpp: ReplaceTileWord16AndQueue (0x51c560),
  ReplaceTileByte10AndQueue (0x51c820): steps of the flood fills
  0x51c6c0 / 0x51c8a0, which use the tile ring at world+0xdfdc48 as their
  queue (good next candidates; they only call these steps).

Batch 12 (2026-11-08, 18 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet). First callers of replaced
functions; our versions call our callees directly (game/replacements.h):
- flood_fills.cpp: FloodFillTileWord16 (0x51c6c0), FloodFillTileByte10
  (0x51c8a0), FloodMarkAreaTerrain5To7 (0x51cee0), FloodSetByte10MarkedTiles
  (0x51d450), MoveTileToAreaAndQueue (0x4e6430)
- map_terrain.cpp: ReplaceTerrainF3 (0x51a400), SpreadTerrainRandomly
  (0x519330), UpdateBorderFlagsAround (0x51a460, territory border bit 0x40
  of tile byte +9)
- settler_queries.cpp: SetSettlerTarget (0x503610, 45 call sites),
  CountListSettlersNear (0x50e8f0), FindNearbySettlerType29 (0x50cdb0,
  returns the last tile's settler, an original quirk)
- game_end.cpp (CLogicThread, game-end check helpers):
  CountBuildingsOfTypes15To18 (0x514a00), CountTilesOwnedBy (0x514a90),
  CountTilesOwnedByEither (0x514ae0), SumAreaGoods10PerPlayer (0x514b40)
- ui_state.cpp: CenterCameraOnTile (0x51b560), CLogicThread::PushUiFeedback
  (0x53f560); random.cpp: RandomBelow6 (0x503880)

Batch 13 (2026-11-08, 11 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- map_generation.cpp: ScatterTileByte11 (0x51ad40), ScatterTerrainNear
  (0x51aed0), ScatterObjects (0x51b010), ScatterObjectGroups (0x51b1a0):
  random scattering used by CGameData::GenerateRandomMap (map generation; may not
  run for maps loaded from files, so whole-game evidence may be absent)
- building_goods.cpp: BuildingInputWord2A/24 (0x4df150/0x4df220) and
  their setters (0x4df2f0/0x4df3c0): per-input-slot counters of buildings
  (input goods per type in the table at 0x6a6824)
- godly_events.cpp: HasManaForSpell (0x54b240); area_piles.cpp:
  AddTilePileToArea (0x5051b0); player_presence.cpp: IsOtherPlayerNear
  (0x510650, 16x16-tile presence blocks at world+0xde7448)
- Replacements can call the game's DebugLog with the original format
  string (game/debug_log.h), so the diagnostics stay. (Correction, batch
  18: until then those calls never reached s3re.log, because the logging
  passthrough only accepted call sites in S3.EXE; now sites in s3re.dll
  are logged too, as "s3re.dll+RVA (replacement)", with the game callers.)
- Found: tile +0xa bit 0 is "blocked" (AreOffsetTilesClear checks it);
  tile word +0x2 is a pile number when the building flag 0x20 of +0xa is
  clear; areas keep one pile list per goods type (heads at area +0xa +
  type*2), so 0x514b40 sums goods type 10 only (renamed
  SumAreaGoods10PerPlayer).

Batch 14 (2026-11-08, 9 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- flood_fills.cpp: FloodMoveArea (0x4e62c0), MergeTileWord16Regions
  (0x51c5e0), MergeTileByte10Regions (0x51ca00; returns the neighbour
  count, unlike the word version)
- building_goods.cpp: AddBuildingGoodsRequest (0x4ddf30, 49 calls from
  UpdatePhase2), RemoveBuildingFromAreaRequests (0x4def80). Input word 2A
  is the link of the area's per-goods request list (heads at area +0x52 +
  goods*2), word 24 the requested amount.
- settler_queries.cpp: PlaceSettlerNear (0x50ce80, called by
  ExecuteCommands); map_terrain.cpp: GrowTerrain (0x519470),
  UpdateAllBorderFlags (0x51a420, called by CLogicThread::Step);
  ui_state.cpp: CenterCameraOnLocalPlayer (0x51b6b0)
Next candidates (all callees verified): 0x51c0f0 (assigns word-16 region
ids around a tile, 19 offsets), 0x4ddbd0 / 0x4ddd70 (send the nearest
settler of a player list to a pile / building), 0x51c1f0, 0x51caf0,
0x50dff0, 0x505650, 0x5058c0, 0x507f60.

Batch 15 (2026-11-08, 4 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- flood_fills.cpp: AssignWord16RegionsAround (0x51c0f0)
- settler_queries.cpp: SendNearestSettlerToPile (0x4ddbd0),
  SendNearestSettlerToBuilding (0x4ddd70) (player lists of waiting
  settlers at player record +0x6e / +0x76, settlers linked +0x10/+0x12),
  RemoveSettlerFromLists (0x50dff0; also edits ten global lists in
  S3.EXE's data at 0x7ad620)
Batch 16 (2026-11-08, 1 function; whole-game check NOT run yet):
area_piles.cpp: AddGoodsToPile (0x505650, 33 call sites; EAX reproduced
step by step). Next similar ones: 0x5058c0 (probably taking goods from a
pile) and 0x507f60, both DebugLog users near it.

Batch 17 (2026-11-08, 9 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- area_piles.cpp: PileIncAmountLeaving (0x5058c0; pile byte +0x2 is
  "leaving", +0x4 "art"/kind, names from its DebugLog text)
- player_queries.cpp: LogPlayerLandResources (0x507f60; DebugLog only)
- flood_fills.cpp: SplitTileWord16Region (0x51c1f0), SplitTileByte10Region
  (0x51caf0) (a tile leaves its region; a walk around it finds cut-off
  parts, which get new ids), SplitWord16RegionsAround (0x51c080)
- settler_queries.cpp: SendNearestWorkerToBuilding (0x4db500, 27 calls
  from UpdatePhase2; worker lists at player record +0x20 + list*2)
- ui_overlays.cpp: CLogicThread::DrawOverlayLine (0x523560),
  DrawWorkAreaOverlay (0x523840; four rings by the offset table's +0x8
  value, ring number in tile +0xc)
- landscape_colours.cpp: Landscape::FindOrAddColour (0x54c940; class of
  ECX not identified, a 255-colour palette)
- DebugLog calls are now compared: the emulator records format and
  arguments of every call (tools/emutest/emu.py), in-process tests can use
  game/debug_log.h's DebugLogRecorder.
Next candidates (all callees verified): 0x5236b0 (calls DrawOverlayLine,
128 instructions), 0x4de0a0 (TileDistance, SetSettlerTarget,
PileIncAmountLeaving; 255 instructions), 0x51b6f0 (blocks a tile; needs
0x4e5d50, 330 instructions, first).

Batch 18 (2026-11-08, 12 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- area_split.cpp (new): the area life cycle. CGameData::InitArea
  (0x4e6510; defaults per race), AllocArea (0x4e64c0), MoveAreaContents
  (0x4e54f0), MergeAreaContents (0x4e5a20), SplitAreaAtTile (0x4e5d50;
  a border walk around the removed tile finds cut-off parts), JoinAreasAtTile
  (0x4e6150), BlockTile (0x51b6f0), UnblockTile (0x51b770),
  SetOwnerOfFreeTile (0x51b5d0)
- world_tables.cpp: QueuePendingEvent (0x4e8ba0; the 12-byte ring that
  QueueEvent checks, type 4 deduplicated)
- settler_queries.cpp: FetchGoodsToTradeBuilding (0x4de0a0; probably
  market/port: best pile of a goods type in the area, nearest carrier of
  the area's list +0x12a, one of the building's six piles as destination)
- ui_overlays.cpp: CLogicThread::DrawBuildingRouteOverlay (0x5236b0;
  waypoints in the building extra record, probably a trade route)
- Area record layout written up in area_split.cpp's header (lists at +0x8,
  +0xa, +0x52, +0x9a, +0xe2, +0x12a; settings arrays).
- Tooling: DebugLog calls from s3re.dll now reach s3re.log.
Next candidates: 0x4dda10 (144 instructions) and 0x4dfa60 (76), both
calling only verified functions (UnblockTile / BlockTile); then 0x4dbb10
(needs 0x50cf50), 0x4dd6f0 (needs 0x50c9e0), 0x51b640 (needs 0x50e980 and
0x504f70), 0x4e6cd0 (needs 0x4e6e10). Many of the remaining direct callers are the
huge Update* functions, so leaves with unclear meaning are getting more
common.

Batch 19 (2026-11-09, 12 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- area_split.cpp: CGameData::TakeBuildingExtraTiles (0x4dd6f0; blocks the
  seven tiles next to building types 0x1f/0x2f/0x30/0x32 at position +
  offset from S3.EXE 0x659624, or launches a shipyard's ship: CreateSettler
  type 0x2b/0x2c, DebugLog "Schiffsproduktion"), ReleaseBuildingExtraTiles
  (0x4dda10, the counterpart), UnblockType12BuildingTiles (0x4dfa60, per
  race), ClearAreaGoodsSettings1D2 (0x4ff3c0)
- settler_records.cpp (new): CreateSettler (0x50c9e0, 37 call sites),
  SettlerStartHealth (0x510470; table 0x6590e4 is the start health per
  settler type, 250 for ships), ClearSettlerJob (0x510440),
  RestoreSettlerDirection (0x50e380); settler field layout in its header
- area_piles.cpp: PileIncAmountComing / PileDecAmountComing (0x505bc0 /
  0x505bf0, pile byte +0x3), RemovePileFromTile (0x504650)
- flood_fills.cpp: FloodAssignMarkedTiles (0x4e6cd0; area set-up flood)
Next candidates: 0x4ffb90 (7-byte list at world+0x1195dcd), 0x4ff380
(pure arithmetic, 64000 - 8000a - 4000b), 0x4fa6b0/0x4faa40 (type ids
1/55), then callers whose callees are now all verified (check with
`asm_tools.py callers` on the batch-19 functions, e.g. 0x51a580 the area
set-up, which needs 0x51d5b0/0x51d450/0x5194e0/0x51d570/0x51cee0/
0x51c040/0x51d2b0 checked). Blocked: 0x51b640, 0x504f70, 0x50e980 and
0x4dbb10 all need 0x50cf50 (920 instructions, settler removal?);
0x4e6e10 is a static initializer (std::string "S3Qota1.DAT"), not
simulation code.

Batch 20 (2026-11-09, 12 functions; in-process + emulator tests, full
coverage; whole-game check NOT run yet):
- area_piles.cpp: PileDecAmountLeaving (0x505ac0; counterpart of
  PileIncAmountLeaving: a fully reserved pile is listed again),
  MakePileEmpty (0x506080; goods byte 0xff, onto the area's empty-pile
  list +0x8)
- counting.cpp: CountAreaSettlersOfClass0 (0x50e750), CountAreaSettlersOfType
  (0x50e820): settlers of the area's player standing on their own tile in
  the area
- settler_records.cpp: IsSettlerJob01Or37 (0x4fa6b0), JobAfter01Or37
  (0x4faa40) (jobs 1 -> 2, 0x37 -> 0x35, probably walking)
- building_goods.cpp: GoodsRequestPriority (0x4ff380, 64000 - 8000 amount
  - 4000 coming)
- objectives.cpp (new): IsNgoObjectiveChosen (0x4ffb90; seven "new game
  objective" ids at world+0x1195dcd)
- map_generation.cpp: ReplaceTerrainNextTo (0x519270, CGameData::GenerateRandomMap);
  map_terrain.cpp: TileShade (0x519720, brightness 0..127 from the
  neighbours' heights)
- map_effects.cpp (new): MapEffect::MapEffect default (0x543830) and
  20-argument (0x543880) constructors of the 0x4c-byte records of the
  world member at +0x14d2bc8
Next candidates (READY now): the 13 MapEffect "make" functions
0x543930..0x543f70 (fixed arguments + 0x543880; they pass the caller's
EDX as argument 1), 0x519670 (calls TileShade 7 times), 0x504420 (144
instructions, 7 callers), 0x51b7f0, 0x51d000 (unblocks 0x51d2b0 and so
0x51a580).

How to find the next ones: leaf functions (no calls) in
0x4d0000..0x560000, listed by a small script over the dumpbin disassembly
(function starts from re/ghidra_functions.tsv + re/extra_functions.tsv;
count instructions, skip any with `call` or `fs:`). About 110 remain.
Not yet looked at: the draw-list inserts 0x4d7c90..0x4d8240 (called
only by the building drawing function 0x4a9960; ECX is probably not the
world). Skipped so far because their meaning is unclear (do them once understood):
0x4fa6b0/0x4faa40 (type ids 1/55), 0x4ffb90 (7-byte list at
world+0x1195dcd), 0x505bc0/0x505bf0 (byte counters in 14-byte records at
world+0x123885f), 0x510440/0x50e380/0x510470 (settler record fields),
0x504650, 0x4ff380, 0x4ff3c0, 0x523540 (reads an uninitialized stack
byte), 0x5437b0 and 0x51e650 (objects other than the world, class
unknown), 0x53f530 (CLogicThread, +0x84 unknown).

(The older step list that stood here is folded into "Next steps" at the
top of this section.)

## Roadmap: larger areas to tackle (decided 2026-11-08)

Ranked by value and how easy they are to verify:

1. **File formats: map loading first, then GFX and SND.** Needed anyway
   for the standalone build and the macOS port. Easy to verify: run the
   original loader and ours on the same file and compare the decoded bytes
   (no game state or timing involved). Lead: the byte-decoding loop at file
   offset 0xFE72 (keystream multiplier 0xFED42531) is probably the
   decryption for map or data files. Map loading also shows how the world
   object is filled at game start (helps settle the tile layout and world
   fields). Start: find where `.map` files are opened (string search,
   file-API imports) and follow it down.
2. **Keep climbing the simulation from the leaves**, alongside item 1.
   Strongest check (whole-game replay, per-tick hashes). Next up: the
   callers of replaced functions, e.g. the area flood fill 0x51a580 and the
   tile-area functions 0x4e6150/0x4e62c0/0x4e6430/0x4e6cd0.
3. **Watcom container library (248 `WC*` classes).** Generic containers
   with well-defined behaviour, used by all game code; understanding it
   makes the code built on it (e.g. the AI agents) much easier to read.
   Mainly a way to read other code, not a goal in itself.
4. **Rendering (DirectDraw path).** The main obstacle for Phase 2 (macOS)
   and big. Harder to verify (screenshot/framebuffer comparison instead of
   byte-exact state). After the file formats, since drawing depends on the
   decoded graphics.
5. **UI and menus (`CScreenElement`, `Menus::*`).** Easy to map via RTTI,
   but hardest to verify automatically and least important for
   correctness. Last, apart from the UI state that lives in the world.

Skip: MFC and the C runtime (standard libraries; use the real ones).

Suggested next session: whole-game check for batches 9-10, then start on
map-file loading.

Planned, not started: **reorganize our source tree after the original
files** (`re/source_files.md`). First plan the full layout: author folders
(`Dirk/`, `Volker/`, `Rainer/`) or subsystem folders with the original
file names, what to do with code in unnamed files, and a `source_file`
column in `re/functions.csv` filled from `tools/source_files.py`.


## Session log (sessions 1-59, newest first)

### 2026-11-29 (60): round 11 (non-network leftovers), merged, evidence

The user decided: non-network leftovers first, network later. Five agents
from 80ccf47; verified 13,209 -> 13,376 functions, all code 63.58 % ->
65.23 % of the bytes (67.14 % excluding the platform library, which grew
304 -> 414 rows), identical in a whole-game check 11,878 -> 11,953
(51.40 %).
- wip/drawer-r11 -> 0367bad: 8 functions: CEventQueueOverflow
  (ctor/dtor/Describe), CMapFile::ReadPartySetup 0x4a67c0, the skip-list
  pair inserts 0x4a6aa0 / 0x4a6ba0 and node 0x4a6d40,
  CDrawer::ShowPeerConnectionMessages 0x42de80. The rest of its files is
  DirectPlay/lobby (backlog).
- wip/dialog-r11 -> 6a83c6e: 20 functions: the CStaticSurface /
  CEditControl / CTextView / CListBox / CDropdown constructors with
  unwinding, CVScrollBar::Draw (catch(...) as an SEH filter) and
  FillBackground, Dialog::Init, four missed scroll callbacks (new
  starts), CEventQueue ctor/dtor, AI::HasBasicEconomy,
  CTextButton::SetText, std::wstring::assign_ptr_n (was Net_sub_4a0f50);
  CStaticText fields renamed format / font_type.
- wip/console-r11 -> d7ee18b: 12 functions: ChecksumBlock /
  ChecksumModuleCode, CEventQueue::Wait, FindCD / FindCDDrive /
  SetCDDrive / GetCDVideoDirectory, OnDisplayChange, the CD audio window
  dictionary insert 0x6160b0. Merge: it had hooked 0x4a6aa0 / 0x4a6ba0
  too (drawer's kept).
- wip/libs-r11 -> 792edd1: 67 functions: CRT (_ftol, 64-bit helpers,
  rand/srand, sprintf/vsprintf/sscanf, string/char helpers, exception
  classes, eh vector iterators), the credits screen (30), PaintLib
  MakeBmp; 110 CRT rows `platform` (tools/crt_dependencies.py DECIDED);
  new S3RE_HOOK_NAKED, Spec.out_registers / eax / st0.
- wip/framework-r11 -> 7094206: 65 functions: the framework exceptions'
  Describe texts, CWindow / CMainWindow / CGameMainWindow and their window
  procedures, CGameApp / CGameAppDraw, CThread::OnStart, the thread
  procedure, CMessagedThread, CWindowedApp, the app constructors and
  destructors. CThread::Execute stays original for now
  (known-differences.md). Merge: LoadCursorA declared and probed by
  console-r11 too (console's kept).
- Merge fixes 84ce4f0: two `WrongDescribe` helpers broke the self-test's
  map lookup (renamed WrongOverflowDescribe); the DestroyLink spec left
  the list's deallocator pointer random, and the original's call into
  random bytes made Unicorn itself crash with a host access violation
  (now 0 or a probe slot); run.py names the spec a worker failed on.
- Evidence on 84ce4f0: full emulator suite (`--full --require-coverage`):
  13,375 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents specs); `--self-test` 45/45 + RAM
  "separate"; `--test` 1422/1422; whole-game checks against the
  original: check_save slots 1-3 (2,000 ticks), check_random_map 384,0
  and 448,3, scripted-seed127 (3,000 ticks) and
  random768-seed4321-input7 (1,500 ticks) replays: all identical; call
  counts recorded.
- Round 12 started right after (current focus).

### 2026-11-29 (59, part 3): round 10 merged, evidence

Five agents from a3861f7 (all hit the usage limit once early and were
resumed); verified 13,112 -> 13,209 functions, all code 61.08 % ->
63.58 % of the bytes (65.02 % excluding the platform library), identical
in a whole-game check 11,819 -> 11,878 (50.71 %).
- wip/libs-r10 -> b4440fd: std::bitset::_Xran x3, logic_error /
  out_of_range ::_Doraise (new Spec.thrown_object: a by-value thrown
  object compared by contents), Dawson's crash report (RecordExceptionInfo
  and 5 helpers), the eh-vector element ctors 0x5469a0 / 0x58f910 (new
  manual starts), 12 CRT functions (strlen, strcmp, strncmp, strncpy,
  strchr, strrchr, memset, memchr, memmove, _xtoa, _itoa, _ultoa: live in
  default runs, memmove 3,608 calls per save check), iostream
  initializers set platform.
- wip/listview-r10: 22 functions: the rest of CListView (cell setters,
  CreateCell with all 9 cell types, layout, add/remove lines and
  columns, clicks) and the CDialog / CProgressBar / CUpDown / CListView /
  CVScrollBar constructors with their unwind actions.
- wip/drawer-r10: 19 functions: CDrawer::InitSurfaces 0x42e430, the
  SurfaceCopy benchmark (Cpu_* detection with a cpuid hook in emu.py,
  deterministic clocks; six new manual starts), CGameThread /
  CApplication OnStart, SetActive / IsActive; tools/prologue_branches.py
  (hooked functions whose code jumps into their first 5 bytes: 6 found,
  all handled).
- wip/console-r10: 21 functions: CTimer ctor/dtor/Start/Stop,
  CMessageQueue::ProcessMessage, CCDAudio::CreateCallbackWindow,
  DetachModule, 13 CSiedlerMainWindow input handlers (renamed from
  vfNN). Merge: emu.py had GetModuleHandleA from drawer-r10 and
  GetModuleFileNameA from libs-r10 twice: one probe each now (the
  GetModuleFileNameA one writes at most `size` bytes and draws from both
  path sets); two salts that collided with libs-r10's moved
  (0x5E00015A/B); duplicate import and text declarations kept once.
- wip/dialog-r10 -> f8eede9: 12 functions: GetClippedDC (VERIFY throws),
  the GDI text Draws (CStaticText, CTextView, CListBox, CTextButton,
  CEditControl), GetLineHeight, CSurface::ReleaseDC, Reflow, the edit
  control's OnKeyDown / OnChar / ScrollToCursor. g_mbCurMax and
  kVerifyRetval were declared by console-r10 too (kept once).
- ConsoleThreadState_MatchOriginal failed once in two agents' full runs
  (cases 1918 and 81) and passed in reruns: watch it.
- Evidence on f8eede9: full emulator suite (`--full --require-coverage`):
  13,208 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents specs); `--self-test` 44/44 + RAM
  "separate"; whole-game checks against the original: check_save slots
  1-3 (2,000 ticks), check_random_map 384,0 and 448,3, scripted-seed127
  (3,000 ticks) and random768-seed4321-input7 (1,500 ticks) replays: all
  identical; call counts recorded; `--test` 1340/1340.

### 2026-11-28/29 (59, part 2): round 9 merged, evidence

Five agents from 036cda0; verified 12,962 -> 13,112 functions, all code
58.61 % -> 61.08 % of the bytes (62.46 % excluding the platform
library), identical in a whole-game check 11,742 -> 11,819 (49.60 %).
- wip/small-r9: the 28 leftover static-initializer stubs, the six
  libpng png_read_* (the old test hung because unverified hooks aren't
  installed in plain `--test`, so Original_ jumped to itself), AI::FieldMap
  (10 std::_Tree members), crash-report helpers, a Watcom insertAt.
  **Found: 18 in-process test tables compared ours with ours** (they
  copied Original_ pointers at DLL start, before InstallAll): fixed, 73
  tests now run against the real originals; new lint
  tools/original_capture_lint.py in `inventory.py check`.
  WatcomSortedFind's flakiness: start indexes -2/-1 read reused heap
  memory (block margin added).
- wip/dialog-r9: 22 dialog.cpp functions (CListView vectors, AddChild /
  RemoveChild / PushModal, PostCommand with partly recorded by-value
  arguments in emu.py, image-control Draws, CColumn/CLine ctors,
  Dialog::Shutdown).
- wip/console-r9: 31 functions: GameSettings::NewGame (the --random-map
  hook is now S3RE_HOOK_ALWAYS; S3RE_ORIGINAL_TOOLING_VERSION 10), the
  main window's message handlers, console members, CTimer Create /
  StartPeriodic, CMessageQueue Run, GameConfig::DetectDirectX.
- wip/drawer-r9: 59 functions: DirectInput wrappers, device and mode
  lists (EnumModesCallback 0x5b7810 a new manual start), CMouseSurface,
  CTextSurface lifetime, ShowTextScreen, CGameThread / CGameMainWindow
  members. Duplicates with console-r9 / dialog-r9 declared once
  (g_importDeleteObject, g_guidSysMouse, kDirectInputException).
  CGameThread::Main's loop jumps into its first 5 bytes, so its Original_
  trampoline can't run (backlog: scan for more).
- wip/logic-r9: 8 functions: CLogicThread::PrepareDrawData 0x51f110
  (620/620 live blocks; 22 of 2,000 emulator cases fault in both and
  aren't compared), OnStart 0x53c9e0, the constructor 0x53c5e0,
  ReadSaveSlotInfo, the multiplayer save helpers, DumpTableToFile,
  StartTutorialWait. Emulator: DeleteFileA/MoveFileA probes, real GUID
  text from UuidToStringA, Spec.huge_new.
- Evidence on a3861f7: full emulator suite (`--full --require-coverage`,
  16 workers): 13,111 functions, 0 mismatches, 3 incomplete (the bounded
  DrawPanel, RenderTerrain, ProcessEvents specs); `--self-test` 43/43 +
  RAM "separate"; `--test` 1294/1294; whole-game checks against the
  original: check_save slots 1-3 (2,000 ticks), check_random_map 384,0
  and 448,3, scripted-seed127 (3,000 ticks) and random768-seed4321-input7
  (1,500 ticks) replays: all identical; call counts recorded.

### 2026-11-28 (59): round 8 (five worktree agents), merged, evidence

Five agents from a78aa0b, merged one at a time; verified 12,829 ->
12,962 functions, all code 54.05 % -> 58.61 % of the bytes (59.93 %
excluding the platform library), identical in a whole-game check 11,693
-> 11,742 (48.25 % of the bytes).
- wip/dialog-r8 -> 4774546: 64 Dirk/dialog.cpp functions (setters,
  getters, list selection, the screen message queue, list-view cells,
  text-view layout, dropdown/edit text); shared in-process kit
  game/ui/member_test_kit.h. Backlog docs/todo/ui.md (83 left).
- wip/logic-r8 -> 5278423: CLogicThread::Step 0x53db30 (now
  S3RE_HOOK_ALWAYS with the trace/recorder/--fast tooling;
  S3RE_ORIGINAL_TOOLING_VERSION 9), MessageQueue Push/Pop (the recorder's
  Push hook forwards to ours), tutorial (UpdateTutorial, AdvanceTutorialStep,
  ShowTutorialText), TakeDrawRequest, UpdateLobby, OnExit, ChatInputChar,
  three wstring helpers (13 functions). Quirk not copied: Step's F12
  fast-forward reads an unwritten local in the original (ours keeps the
  last wait's result), and the unwritten bytes of Step's net messages are
  0 (docs/todo/known-differences.md). World +0x2d304/+0x2d308 renamed
  tutorial_wait / tutorial_step.
- wip/console-r8 -> aa1680b: 49 functions: GameSettings accessors,
  ctor/dtor/Reset, player/team counts, GameConfig ctor/dtor/IsValidSerial
  (blacklist by address only)/campaign ids, CConsoleThread state changes
  (EnterMenus/EnterGame/LeaveGame/LeaveMenus, OnThreadMessage, OnExit).
  Merge: specs/ui.py lost a closing bracket between the two appended
  blocks (fixed).
- wip/events-r8 -> 51be60d: CLogicThread::ProcessEvents 0x524fa0 (65 KB)
  in game/logic/events/ (12 files; the agent ran four part agents in
  sub-worktrees), re/process_events.md. Bounded emulator spec (15,855
  cases, 0 mismatches, 2,759/3,445 blocks; focused runs per menu cover
  every part), in-process test. Unattended runs queue no input events,
  so the whole-game checks only cover its idle/hover path. -record
  question answered (right drag becomes a ScrollCamera command). Merge:
  the CLogicThread layout clashed with logic-r8: +0x44/+0x48 are
  mouse_x/y (Step sets both to 1 after FinishInitialising, checked in
  the asm), +0x220 pause_state (Step and key P).
- wip/landscape-r8 -> 8836342: CLandscapeSurface::RenderTerrain 0x54cbd0
  (was Render_sub_54cbd0; bounded spec 631/644 blocks), CDrawer::DrawFrame
  0x4b26c0 (was Render_sub_4b26c0), Create, SetBlitFunction, DoFlip,
  ~CGameDrawer (6 functions). Merge: g_dragStartX/Y declared by both it
  and events-r8 (kept once, events-r8's g_dragSelecting/g_lastMouseX/Y
  names).
- **Game folder emptied again** removing landscape-r8's worktree: a Git
  Bash `cmd //c rmdir ..\...` failed silently, `git worktree remove`
  followed the junction. Restored from the GOG folder's `Settlers 3
  Ultimate.zip` (1,640 files, S3.EXE SHA-256 matches). New
  tools/remove_worktree.py (removes and checks the junction, then git
  worktree remove); docs/tools/game_lock.md points to it.
- Evidence on main 8836342+: full emulator suite (`--full
  --require-coverage`, Release, 16 workers): 12,967 functions, 0
  mismatches, 3 with incomplete coverage (the bounded DrawPanel,
  RenderTerrain, ProcessEvents specs); `--self-test` 41/41 + RAM
  "separate"; `--test` 1234/1234; whole-game checks against the original
  (Debug): check_save slots 1-3 (2,000 ticks), check_random_map 384,0 and
  448,3 (1,000 ticks), scripted-seed127 replay (3,000 ticks): all
  identical; call counts recorded (record_call_counts.py: 130 rows).
- The repository moved on GitHub (s3u-reverse); pushes work through the
  redirect, `origin` still has the old URL (the user may change it).

### 2026-11-27 (58): rounds 6 and 7 merged, milestone evidence

Merged into main, one at a time (re/functions.csv three-way per row
against the merge base; no row was changed on both sides except
0x60b6a0):
- wip/watcom-r6 -> a8c84fc (241 Watcom instantiations): conflicts only in
  the generated progress files; the build then failed on four vtable
  constants (kWCValListBase_CScreenElementP/_bool/_MsgConsole,
  kWCIsvSListBase_MsgConsole) that menus-r5 had already put in vtables.h
  (same values): the branch's copies dropped. `--test` 1086/1086,
  emutest `--changed` 395 functions, 0 mismatches.
- wip/png-r6 -> 6437c8e (28 verified, 2 unverified): re/globals.csv both
  sides' rows kept (no duplicate addresses). `--test` 1097/1097, emutest
  `--changed` 78 functions, 0 mismatches.
- wip/text-r6 -> ec7653e (34 functions): its WideToNarrowString 0x60b6a0
  (framework/wide_to_narrow.cpp + tests + spec) duplicated main's
  (framework/wide_strings.cpp, menus-r5; same logic, main's has the
  emulator spec with the wcstombs probe and the self-test pairing): the
  branch's files, CMake lines and spec dropped, main's row kept, so
  0x60b6a0 is hooked once. specs/framework.py, re/globals.csv and
  docs/tools/emulator.md combined. `--test` 1119/1119 (the branch's
  earlier 992/993 did not reproduce); emutest `--changed` (harness
  changed, so all specs, quick) 0 mismatches.
- Milestone evidence on the merged main: full emulator suite (`--full
  --require-coverage`, Release, 15 workers, 44 min): 12,763 functions,
  0 mismatches, 0 incomplete coverage; `--self-test` 40/40 + RAM
  "separate". Whole-game checks against the original (Debug): check_save
  slots 1-3 (2,000 ticks), check_random_map 384,0 and 448,3 (1,000
  ticks), scripted-seed127 replay (3,000 ticks): all identical; call
  counts recorded (record_call_counts.py: 34 rows updated).
- Numbers (progress.py): verified 12,764 functions (74.20 %), game code
  41.1 % verified (headline), all code 48.5 % of the bytes; identical in
  a whole-game check 11,665 functions (39.48 % of the bytes).
- wip/cursor-r7 -> ef65f96 (27 verified: SetMouseCursor 0x42cb60, CDrawer
  surfaces/lifetime, CGameThread/CGameDrawThread, CDrawThread steps,
  CGameDrawer ctor/Shutdown, two Watcom vector ctors): drawer_layout.h
  combined (text-r6 panel fields + int32 unk05f6b4 + cursor-r7's tail),
  one kDDUnlock, specs appended; `--test` 1153/1153, emutest `--changed`
  27 functions 0 mismatches; verified 12,791 (48.57 % of the bytes); no
  whole-game check yet for 28.
- wip/panel-r7 -> e5c5e18 (CDrawer::DrawPanel 0x4b4d00 in six panel_*.cpp
  files, BuildingAnimationSlot 0x4b1a00): conflicts only texts.h and
  specs/graphics.py (both appended); `--test` 1157/1157, emutest
  `--changed` 0 mismatches, CDrawer_DrawPanel `--full` 8000 cases 0
  mismatches 852/868 blocks (bounded spec); check_save slot 1 (2,000
  ticks) identical to the original, DrawPanel 529 calls; verified 12,793
  (51.75 % of the bytes), identical in a whole-game check 11,691 (42.75 %).
- wip/settlerdraw-r7 -> e863d96 (CDrawer::QueueSettler 0x4c85a0, was
  Render_sub_4c85a0): draw_data_layout.h combined (panel-r7's union kept;
  sound_level +0x5c, local_player +0x98 in the union, player_team +0x294),
  texts.h / re/globals.csv appended; `--test` 1159/1159, emutest
  CDrawer_QueueSettler 8000 cases 0 mismatches 547/547 blocks;
  check_save slot 1 identical, 14,479 calls; verified 12,794 (53.46 % of
  the bytes), identical in a whole-game check 11,692 (44.46 %).
- wip/libs-r7 -> c99bb55 (37 Watcom/libpng/PaintLib functions verified,
  6 libpng unverified, 101 rows renamed/recategorized, SetErrorMode API
  probe, WrongFinishRow self-test pairing). Duplicate: the Watcom vector
  constructors 0x5b7ec0 / 0x5b7f40 were in both main (cursor-r7) and the
  branch, in the same file bare_vectors.cpp with identical code: the
  branch's functions, hooks, table entries, specs and vtable constants
  dropped, main's kept (verified_by gains the branch's
  wrong-implementation test). re/functions.csv three-way: only those two
  and 0x5b69c0 (CDirectDrawDevice::IsEqual: main's verified row, the
  branch's category game) changed on both sides. Debug + Release build,
  `--test` 1167/1167 (it took 48 min while the full emulator suite ran
  next to it), emutest `--changed` 0 mismatches. Worktree removed.
- Round 7 evidence on c99bb55: full emulator suite (`--full
  --require-coverage`, Release, 16 workers, 36 min): 12,834 functions,
  0 mismatches, 1 with incomplete coverage (CDrawer_DrawPanel, bounded
  spec, 852/868 blocks as designed); `--self-test` 41/41 + RAM
  "separate". Whole-game checks against the original (Debug; the
  original's traces from the cache): check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (1,000 ticks),
  scripted-seed127 replay (3,000 ticks): all identical;
  record_call_counts.py: 28 rows updated.
- Numbers (progress.py): verified 12,829 functions, game code 45.5 %
  verified (headline; 37.5 % in a whole game), all code 54.05 % of the
  bytes; identical in a whole-game check 11,693 functions (44.46 %).

- **CRT "platform library" status** (CLAUDE.md "Library and compiler
  code"): new inventory status `platform` (category crt only, hook none;
  understood, never reimplemented/verified). `tools/crt_dependencies.py`
  splits the 506 crt rows by the call graph of build/s3.asm: 206
  candidates (115 referenced from non-crt code, plus their OS-free crt
  callees and named rows), 300 `platform` (startup/exit, heap internals,
  locks, low-level I/O, locale, SEH runtime, iostream internals); list
  and reasons in re/crt_dependencies.md. inventory.py stats and
  progress.py/progress.html show it apart (grey, third bar "excluding the
  platform library"): all code verified 54.05% of bytes, 55.26% excluding
  the platform library (49,800 bytes).

### 2026-11-26/27 (57): merges of rounds 4-5, static-initializer stubs, milestone evidence

Merged into main: wip/app-r4 (58 functions), wip/images-r4 (98),
wip/logic-r4 (148), wip/draw-r5 (4 functions, 43.5 KB), wip/menus-r5 (47)
and wip/stubs-r5 (10,394 compiler-generated static-initializer stubs,
generated by tools/static_inits.py; 7,344 missed function starts from the
CRT initializer table added). Decisions recorded in CLAUDE.md: library
and compiler code counts; no serial numbers in the repo (the serial
literal was removed, THIRD_PARTY_NOTICES.md added).
- stubs-r5 merge (3d0d027): conflicts only in re/globals.csv (both sides
  kept, no duplicate addresses) and re/functions.csv (three-way per row:
  4,441 branch-only changes, 53 main-only, none changed on both sides,
  7,344 new rows); progress files regenerated. Every address is hooked
  once (12,469 hooks). Debug and Release build; `--test` 1064/1064.
- **Bug found by the whole-game checks:** CDrawer::PlayAmbientSounds
  0x4c7730 (logic-r4) called CSoundData::GetEffect with 5 arguments and
  CSoundEffect::Play with none; the original pushes Play's (volume, pan,
  0) before GetEffect(id, -1), which pops only 8 bytes. In the Debug build
  this failed the stack check, the game lost activation (display back to
  the desktop mode) and StopThreads waited forever, so the shutdown
  watchdog killed every run and no call counts were written (traces were
  still identical: sound isn't simulation). The in-process stubs and the
  spec probes had the same wrong counts; fixed all three. Found by
  bisecting with the new `--skip-hooks` prefix patterns (`Name*`); the
  watchdog now logs every thread's stack ("hang:" lines). This was
  probably the crashing the user saw.
- Evidence on the merged main (Release for the emulator, Debug for the
  game): full suite `--full --require-coverage` (8 workers, 49 min):
  12,460 functions, 0 mismatches, 0 incomplete coverage (PlayAmbientSounds
  rerun after the fix: 29/29 blocks, 0 mismatches); `--self-test` 40/40
  + RAM check "separate"; whole-game checks against the original:
  check_save slots 1-3 (2,000 ticks), check_random_map 384,0 and 448,3
  (1,000 ticks), scripted-seed127 replay (3,000 ticks): all identical,
  clean shutdowns, call counts recorded. Identical in a whole-game
  check: 1034 -> 11,606 functions (38.82 % of the bytes; most of the new
  ones are the static-initializer stubs, which run at every start);
  verified 12,461 functions, 45.51 % of the bytes.

### 2026-11-26 (56, round 3): framework errors, DirectDraw, UI GDI, settings load

Round 3 (wip/framework-errors, wip/settings-load, wip/ddraw-render,
wip/ui-gdi), stopped at a deadline set by the user and merged in a side
worktree (s3re-merge-r3) while round 2's whole-game checks ran; verified
1514 -> 1714.
- **Framework errors**, 54 functions: CHResult, ThrowWin32Error,
  ThrowHResult, CTimeout, CMMException, CMCIException and their throwers
  (one shared message builder), 12 exception destructors, the CEvent /
  CSemaphore / CMutex / Wait / PostMessage wrappers, CCDAudio
  Open/Close/DoPlay (win32_throwers.cpp, win32_synchronize.cpp).
- **DirectDraw**, 70 functions: a scripted fake DirectDraw
  (test/fake_ddraw.*), all CDirectDraw and surface members, CGameDrawer's
  surface management, CDisplayMode, the Watcom intrusive list code.
  Quirk kept: RemoveSurface of an unlisted surface removes the first one.
- **UI GDI**, 63 functions: fake GDI (in-process and emu.py),
  ShowTooltip, CTextView/CListBox FillBackground, CProgressBar and
  CStaticSurface Draw, 44 GameConfig functions (serial check digit reads
  past its table, kept), old iostream lock/unlock/setf, CButton /
  CVScrollBar / CDropdown members. 3 tiny functions unverified (see
  Current focus).
- **Settings load**, 15 verified: SetupLocalPlayer, LowestFreeNetId,
  FindTeamForClan, CTeam clan helpers, GamePlayerSetup SetType /
  AttachNetPlayer, index checks; LoadSaveGame and InitPlayerInfo
  reimplemented, unverified. re/false_starts.tsv: 41 false function starts
  that frontier.py now skips.
- Merge fixes: two `kOpenParenthesis` texts (second renamed
  kOpenParenthesisOnly); GameConfig::RandomRaceAmazons implemented by two
  batches (kept game_config.cpp's); spec lists whose closing bracket the
  conflict ate.
- Evidence on the merged tree (Debug and Release build): inventory check
  clean; `--test` 972/972; `--self-test` 34/34 + RAM check "separate";
  quick `run.py --changed --require-coverage` (all 1718 specs selected):
  0 mismatches except the unverified LoadSaveGame, 13 slow specs short of
  coverage in quick mode.
- Evidence completed afterwards (same day, main at e5d3a50): full emulator
  suite `--full --require-coverage` (Release, 15 workers, 31 min): 1718
  specs, 0 mismatches and 0 incomplete coverage except the unverified
  GameSettings_LoadSaveGame (77/132 blocks, spec unfinished); whole-game
  checks against the original (Debug): check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (1,000 ticks), scripted-seed127
  replay (3,000 ticks): all identical; call counts recorded. Identical in
  a whole-game check: 935 -> 1034.

### 2026-11-26 (56, round 2): AI Step, sound effects, UI controls, settings

Round 2 (wip/ai-step2, wip/sound-fx, wip/ui-controls, wip/settings-logic),
merged serially; verified 1324 -> 1514. All four hit the 5-hour usage
limit once and were resumed.
- **Computer players (wip/ai-step2)**: CComputerPlayer::Step 0x550f80,
  COMP_FoodForMines, ConsiderBuildings, WorkOnNote and three small ones.
  Left in the AI: COMP_EmergencyPowersActStone / SendPrioritizeSite
  (runtime look) and, behind them, UpdateMaterialShortages and
  T_ECONOMY_AGENT::Run. Quirk kept: the Asians' large-temple condition uses
  the Pyramid's countdown.
- **Spec name-clash guard (wip/ai-step2)**: specs/__init__.py runs the
  parts statement by statement and fails on a top-level name rebound with
  a different value; the five old clashes renamed (docs/tools/emulator.md).
- **Sound effects (wip/sound-fx)**, 56 functions: CSoundEffect (Play,
  Load, Restore, PurgeStoppedDuplicates), CSoundFile / CMemorySoundFile,
  the duplicates' dictionary, CDirectSoundException, basic CCDAudio.
- **UI controls (wip/ui-controls)**, 104 functions: 61 deleting
  destructors, CControl ctor/dtor/OnTimer, CGroupControl::Tick, buttons,
  CScreen::PostMessage, App::WaitTime (the -debug switch g_debugSwitch).
  Bug fixed in the verified CControl::SetTooltipTextId (callee argument
  counts swapped; only worked because the stack balanced).
- **Settings and logic (wip/settings-logic)**, 33 functions: std::wstring
  _Copy/_Grow/_Split/assign, GamePlayerSetup copy/assign/Set (Set is now
  S3RE_HOOK_ALWAYS with the --race override; S3RE_ORIGINAL_TOOLING_VERSION
  8), the settings' Watcom vectors, BuildOffsetTable, InitAfterMapLoad,
  ~CGameData.
- Merging: re/functions.csv conflicts are resolved per row (the branch's
  row when name/status changed, otherwise main's with the call counts).
- Evidence on the merged main: Debug and Release build; inventory check
  clean; `--self-test` 34/34 + RAM check "separate"; `--test` 942/942;
  full emulator suite `--full --require-coverage`: 1514 functions, 0
  mismatches, 0 incomplete; whole-game checks against the original
  (check_save slots 1-3, check_random_map 384,0 and 448,3, scripted-seed127
  replay): all identical; call counts recorded. Identical in a whole-game
  check: 858 -> 935.

### 2026-11-25 (56): AI agents and area lists, sound loader, UI Watcom containers

Parallel round of four batch agents (wip/ai-agents, wip/ai-areas,
wip/sound, wip/ui-watcom), merged serially; verified 1102 -> 1324.
- **Computer players, agents (wip/ai-agents)**, 23 functions: the
  expand-empire and map-worker agents' Run / MakeBuildOrders (the
  55-case switch as a rule table), HasBuildingTypeNear, AdjustSoldierShares,
  OnBuildingFinished, CentrumCheck, credits debug helpers. Quirks kept:
  castle ordered only when an own castle is within 60 (inverted test); the
  mill checks for waterworks; a finished gem mine tears down the owner's
  gold mines and smelters; the expand agent always builds at the advanced
  position.
- **Computer players, area lists (wip/ai-areas)**, 13 functions:
  FillAreaSiteLists, RefillAreaSiteList, AddArea, ProcessPendingEvents,
  COMP_FoodForMinesOptimum, CComputerPlayer::Init and ctor, the AreaList
  ctor/dtor and bitset ctor (manual rows). AddArea re-points the per-type
  site tree pointers after the insert (open point closed). Event types
  documented. Both AI agents had done OnBuildingFinished: the ai-agents one
  kept at merge. Only CComputerPlayer::Step is left in the AI.
- **Sound (wip/sound)**, 39 functions: CSoundData (ctor, Open,
  DetachFromMedium, Close, Restore, volume), GetEffect / PurgeEffects, 26
  DirectSound wrappers (framework/directx_sound.cpp, fake DirectSound in
  test/fake_dsound.*). SND format in re/sound_formats.md. Quirks kept: the
  effect cache key drops the file number; PurgeEffects spares only effects
  used exactly 300,000 ms ago. New subsystem folder game/sound/.
- **UI range (wip/ui-watcom)**, 152 functions: Watcom vectors with one
  shared helper (watcom/vector_base.h), 37 deleting destructors, MSVC6
  string/wstring members, 22 small control members, Dirk::CTeam.
  GamePlayerSetup is RTTI's Dirk::CPlayer (rename in docs/todo/naming.md).
- Evidence on the merged main: Debug and Release build; inventory check
  clean; emulator `--self-test` 32/32 + RAM check "separate"; `--test`
  894/894 (Debug); full emulator suite `--full --require-coverage`: 1324
  functions, 0 mismatches, 0 incomplete coverage; whole-game checks against
  the original: check_save slots 1-3 (2,000 ticks), check_random_map 384,0
  and 448,3 (1,000 ticks), the scripted-seed127 replay (3,000 ticks): all
  identical; call counts recorded. Identical in a whole-game check: 777 ->
  858.

### 2026-11-25 (55, round 2): emulator fix, AI land side, settings, graphics loader

Round 2 of session 55: three batch agents (wip/ai-step, wip/gfx-open,
wip/settings) and two debugging agents (wip/emufix, wip/soldierfix);
verified 1031 -> 1102. All agents hit the 5-hour usage limit once and
were resumed.
- **Emulator harness bug (wip/emufix):** Unicorn 2.1.4 placed regions in
  its RAM address space after the last block of a size-sorted list until
  something had been unmapped, so the world shared RAM offsets with
  s3re.dll code; a store to world+X then counted as self-modifying code
  at s3re.dll+X and Unicorn stopped calling the memory hooks for the rest
  of the run (writes untracked). This caused the Release-only
  GenerateRandomMap mismatch (the ai-mil merge only moved code). Fix:
  emu.new_uc() maps and unmaps a scratch page first; `--self-test` now
  checks that no store aliases code. With the fix, all specs rerun: 0
  mismatches (docs/tools/emulator.md "Unicorn RAM offsets").
- **UpdateSoldier Release-only failure (wip/soldierfix):** a test issue:
  map effect records are built in an uninitialized stack temporary, so
  pad2a/pad3b/pad3e hold stack leftovers in both versions; Debug's happened
  to match. Shared WorldPair helper (ClearEffectPadding /
  CheckpointIgnoringEffectPadding) replaces five local copies
  (docs/reimplementation_notes.md "Padding of map effect records").
- **Computer players (wip/ai-step)**, 46 functions: AI::SiteTree (MSVC6
  _Tree, 16 functions, ai_site_tree.cpp; std::_Lockit calls compared as
  probes, specs.LOCKIT_PROBES), the six work-area finders
  (ai_work_area_finders.cpp; the finders' freed-node padding byte +0xd
  ignored with a self-test pairing), area records and CEvaLand
  construction (ai_area_records.cpp), AI LoadState / LoadGlobals /
  SaveGlobals, CreateAgent. Findings: woodcutter/stonecutter finders take
  the cell with the fewest trees/stones once stock > 10; farm-type finders
  key a unique map by the score's low byte (first cell wins); area
  records have 39 site trees.
- **Graphics loader (wip/gfx-open)**, 19 functions: Win32 CFile and
  CFileMapping (framework/win32_mapping.cpp), DetachMemory, CGraphicsData
  ctor/dtor, FindDirectoryContainingFile, DetachFromMedium and Open
  (graphics/gfx_loader.cpp; Open run on the real GFX folder in both pixel
  formats and all group sets). Shared MSVC6 catch matcher
  msvc6/catch_match.h (backlog item done); test/fake_win32.h; emu.py file
  and memory API handlers and a "throw" callee kind. Quirks kept: CFile
  Seek/GetSize throw on success in one case (inverted VERIFY);
  DetachMemory never advances past an uncommitted region. Known
  difference: Open's local strings leak when a call throws (missing file).
- **Settings side (wip/settings)**, 18 functions: GameSettings::PlayerSetup
  and SaveSetup (ui/game_settings_players.cpp), SaveGameToSlot
  (single-player "slot%2i.sav", multiplayer Multi\temp.mps; the game GUID
  at GameSettings +0xb0 is formatted and discarded), TileAtScreenPoint
  (was FindNearest_b), DrawValueBar (was Logic_sub_4d79c0), DrawData,
  GamePlayerSetup ctor and getters. Renames: GamePlayerSetup::~GamePlayerSetup
  (was NetHelp::Destroy_49ec80), GameSettings::GameGuid (was CopyRectB0).
- Spec namespace clash found at merge: graphics.py redefined GFX_HEADERS
  (used by economy/logic/settlers helpers at call time); renamed to
  GFX_FAKE_HEADERS.
- Evidence on the merged main: Debug and Release build; inventory check
  clean; `--self-test` 26/26 + RAM check "separate"; `--test` 831/831 (Debug); full emulator suite
  `--full --require-coverage`: 1102 functions, 0 mismatches, 0 with
  incomplete coverage; whole-game checks against the original: check_save
  slots 1-3, check_random_map 384,0 and 448,3, the scripted-seed127 replay:
  all identical (slot 2 first failed with CAppNotActiveException when the
  game window lost focus; rerun identical). Identical in a whole-game check:
  726 -> 777.

### 2026-11-25 (55): graphics drawing, savegame writer, computer players economy and military

Parallel round of four batch agents (wip/gfx, wip/savewriter, wip/ai-econ,
wip/ai-mil), merged serially; verified 871 -> 1031.
- **Graphics drawing (`wip/gfx`, the user's choice)**, 104 functions in
  graphics/gfx_spans.cpp, gfx_images.cpp, gfx_rle.cpp, gfx_draw.cpp,
  gfx_files.cpp: the 32 shade spans, 8 masked spans, shadow spans, the
  16-bit / colour-indexed / shadow RLE blitters and their clip variants,
  the Draw methods, the table accessors, CGraphicsData::Close; 14 missing
  function starts added (re/extra_functions.tsv). Evidence: every image of
  the RGB565 set (52,892 sprites, 47,121 colour layers, 49,223 shadows,
  1,617 GUI images; GFX read only) drawn by both, whole surfaces with
  guard bytes compared. Findings (re/graphics_formats.md "Drawing,
  verified"): RLE skip = bits 0..6, bit 7 ends the row; shade level i =
  (i+1)/32 (level 0 black); construction draws the bottom
  min(h, ((h+8)*f)>>16) rows plus up to 8 dissolving rows; shadow method
  1 is a checkerboard phased by origin mod 32. Known difference: the
  SequenceFrame ctor has no catch(...) (the original only logs, a no-op,
  and rethrows). Not done: CGraphicsData::Open (needs the Win32
  file-mapping classes).
- **Savegame writer (`wip/savewriter`)**: CLogicThread::SaveGame 0x509980
  (logic/save_game.cpp), GameSettings::MapName 0x436a60, ~CMapFile
  0x4a5b50. Tests redirect g_gameFolder (0x7a7c80) to %TEMP%; files from
  original and ours byte-identical (3 savegames, 14 maps, 12 random worlds)
  outside bytes neither writes (heap/stack leftovers after names, SaveSetup
  record byte 0xb; documented), round trip through LoadSaveGame. Findings
  (re/file_formats.md "Verified savegame writer"): chunk 0x19's size counts
  its header (16 of 20 colours saved: why the loader overreads 8 bytes);
  AI chunks 0x15-0x17 written once per computer player; names copied
  without length limit. Still the original: GameSettings::SaveSetup
  0x433490, AI::SaveGlobals 0x551220.
- **Computer players, economy (`wip/ai-econ`)**, 38 functions:
  ConsiderResidences 0x568890 (x87 as double; g_aiWantedCarriers,
  g_aiResidenceSlopes), forced production / wood emergency / tool supply
  (ai_force_production.cpp), the request Execute chain down to
  PlaceBuilding (ai_request_execute.cpp; before the basic economy only the
  first woodcutter, stonecutter, sawmill, forester and 4 small towers),
  agent slots and request agents, work-area searches. Quirks kept:
  ForceProduction logs "AUS" when switching on; HasSameTypeWorkAreaNear's
  radius is a leftover register for other types. emu.py: new_fails_size
  may be a tuple. Skipped: SiteTree containers and farm/fishery finders
  (std::_Lockit, uninitialized padding in tree nodes).
- **Computer players, military (`wip/ai-mil`)**, 24 functions up to
  AI::RunMilitary 0x58f990 and T_ATTACK_AGENT::Run 0x55ec10 (ai_military.cpp,
  ai_army_attack.cpp, ai_safety_agent.cpp, ai_census_settlers.cpp,
  ai_world_events.cpp). AiGroupTarget = two patrol buildings + a prey
  settler; RunMilitary's step counters named; g_aiGarrisonedBuildings is a
  bitset<4000>. Bugs kept: SendHunter tests the last member's type 11
  times; FindSpareGroup passes x twice; ProcessWorldEvents skips the entry
  after an erased catapult. SendPrioritizeSite still needs a runtime look.
- **Round end:** a full `--test` found the minimap tests crashing after
  the LoadMap tests (both original and ours read colour entry 0xffff left
  in g_playerColourIndex); the minimap tests now set and restore the
  colour indices themselves. Evidence on the merged main: Debug and
  Release build; inventory check clean; `--test` 787/787; emulator
  `--self-test` 21/21; full emulator suite `--full --require-coverage`:
  1031 functions, 1 mismatch: CGameData_GenerateRandomMap fails in the
  Release DLL only (Debug: 10/10 cases, full coverage; in-process Release
  passes). Bisected to the wip/ai-mil merge (only AI code); a debugging
  agent is on it (wip/emufix). Whole-game checks against the original:
  check_save slots 1-3 (2,000 ticks), check_random_map 384,0 and 448,3
  (1,000 ticks), the scripted-seed127 replay (3,000 ticks, it has computer
  players: the new AI code runs in it): all identical; call counts
  recorded. Identical in a whole-game check: 582 -> 726.
- Also: the hung cl.exe from session 54 ended (the user's OK); old
  worktrees removed.

### 2026-11-24/25 (54): LoadMap, computer players land and army, logic/draw helpers

Parallel round of four batch agents (worktrees wip/loadmap2, wip/ai-land,
wip/ai-army, wip/logic-misc), merged serially; 75 functions verified.
- **`CGameData::LoadMap` 0x4fd540 (`wip/loadmap2`)**, map/load_map.cpp,
  split into helpers per chunk, the colours, UnblockCastleTiles and the
  campaign fix-ups (missions 49, 50, 53, 59, 61, 70). Evidence: all 166
  maps under Map\ (read only) loaded by both into ConstructWorld worlds
  (whole world, writable S3.EXE bytes, DebugLog, CRT rand, CMapFile
  caches), 30 synthetic variants, a wrong-implementation test, emulator
  spec 170/170 blocks. GameSettings::PlayerSetup 0x4351e0 stays the
  original (called through a typed pointer). Findings in
  re/file_formats.md "Verified map loader" (chunk 2's 45-byte slot
  records, untaken slots, garrison record byte 6, mission fix-ups; 100 of
  166 maps have only chunk 6; one tile uses slot 191, past the 20-entry
  table). SaveGame 0x509980 not started (see Current focus).
- **Computer players, land (`wip/ai-land`)**, 19 functions:
  CEvaLand::EvaluateCell 0x5540f0, EvaluateAllCells, UpdateNextCells,
  ReevaluateAroundTile, DiscountExploitedResources, HasForeignCellAround,
  FewUnownedTilesNear, MarkBuildingTypesInLandGrid (ai_evaland_cells.cpp);
  CountResourceInOwnersLand / CountPlayersResourcesAround;
  HOUSE_GROUND_REQUEST_NOTE CheckSite / CheckAndImproveSite /
  NextSpiralPosition (ai_ground_request.cpp); four order helpers
  (ai_building_orders.cpp); InitAiGlobals, SaveState (ai_state.cpp).
  AiGridCell fully named (re/computer_players.md "The land evaluation
  grid"). Quirks kept: amounts > 250 stored as 250, others halved; a
  shift count wraps to 31; fish not counted (DebugLog per tile).
- **Computer players, army (`wip/ai-army`)**, 21 functions: the army
  group bookkeeping (ai_army_groups.cpp, 9), the military-building
  searches, CheckGroupTargets (x87 compare as double), Mission56FinalAssault,
  RandomPointNearSettler(Far), SendThieves, SendGeologists
  (ai_army_orders.cpp), DemolishSurplusResidence, PromoteSoldiers
  (ai_economy_actions.cpp), ConsiderWoodcutter / ConsiderStonecutter (x87
  as double). emu.py records OutputDebugStringA and sprintf'd DebugLog
  texts; `--self-test` 21/21. Findings: mission 56's assault targets
  player 0's building; AssignSoldier's 0x592aeb is dead; AiGroupTarget
  x/y are probably building ids. Residences 0x568890 not started.
- **Logic and draw helpers (`wip/logic-misc`)**, 34 functions: CLogicThread
  members (logic_thread_members.cpp; the message ring and draw fields
  named in logic_thread_layout.h), the CDrawer draw queues (were
  Logic_sub_4d7xxx: shadows, sprites, colour layers per row;
  graphics/drawer_queues.cpp, drawer_layout.h), screen layout and ambient
  sound pan/volume (graphics/screen_layout.cpp), CGameData
  FinishInitialising (was Logic_sub_4fce90), PickHitArea (was
  FindNearest_a), BuildStatisticsChart, GoToNotification, BuildMinimap,
  RebuildFogOfWar, InitTileShadesAndMapEdge, the MapEffect queries.
- **Typed-access audit** (read-only agent, user's question): ~0.9% of
  access sites raw (~100 lines in code, the rest in tests); CGameData
  fully mapped; opaque: logic_thread_layout.h (~90% unknown bytes),
  menus/game-settings layouts; typed_access_lint.py misses byte casts of
  non-world pointers, small-object offsets, inline hex arithmetic, C
  casts. Postponed by the user.
- Evidence on the merged main: Debug and Release build; inventory check
  clean; full emulator suite `--full --require-coverage` on main after
  the first two merges (816 functions, 0 mismatches, full coverage), then
  `--changed --require-coverage` after all four (151 specs, 0
  mismatches; LoadSaveGame run `--full` alone: 40/40 blocks);
  `--test` 727/727 (Debug); whole-game checks against the original: check_save slots
  1-3 (2,000 ticks) and the scripted-seed127 replay (3,000 ticks)
  identical; check_random_map 384,0 and 448,3 (1,000 ticks) identical
  (call counts recorded; the replay's were not). Identical in a
  whole-game check: 539 -> 582. Verified: 796 -> 871.
- Lessons: `check_random_map.py` reads `s3re.log` in the bin folder, so a
  concurrent `--test` from the same build overwrites it ("random map was
  not set up"); run it after the tests. The army agent left a hung
  cl.exe (PID 10656) locking files in its worktree (its kill was denied;
  left for the user).

### 2026-11-24 (53): computer players battle spells and queries, map loader callees

- **Computer players (`wip/ai-spells`)**, 22 functions verified (in-process
  tests with wrong-implementation checks, emulator specs with all blocks
  covered; the branch's full `--test` 636/636). Battle spells
  (ai_battle_spells.cpp): the ten casters 0x5957c0..0x596210,
  AI::CastBattleSpells 0x5953b0 (the crossed Amazon casters kept),
  AI::InitBattleSpellSlots 0x590870. Enemy counts 0x58a2c0 / 0x58a610
  (ai_enemy_search.cpp); cell resources OwnersLandHasResource 0x599df0,
  WorkCellHasTrees/Stones 0x59a380 / 0x59a8b0, FindResourceCellAround
  0x59a120 (ai_cell_resources.cpp); FindNode 0x573be0, IsForceProduction
  0x572fa0 (ai_player_nodes.cpp); HasSiteNoteNear 0x571c40;
  HOUSE_GROUND_REQUEST_NOTE::Init 0x575d60. Findings in
  re/computer_players.md "Battle spells": per mage a mana check by its own
  race, then the race's casters in fixed order, each with one Random draw
  (low word > 25000, ~24%); enemies within 20 tiles; the Romans cast
  nothing in campaign mission 67; several old caster notes corrected.
  Known difference: a mage of race > 3 makes the original read leftover
  stack bytes as its mana bits (at most a side-effect-free enemy count,
  never a cast); ours skips it.
- **Map loader callees (`wip/loadmap`)**, 7 functions verified (in-process
  tests incl. whole-world comparisons on worlds built by the original
  CGameData constructor + GenerateRandomMap, emulator specs full
  coverage; the branch's full `--test` 632/632): PrepareLoadedTerrain
  0x519540 (water depth bands from the shore; map/load_map.cpp),
  SpawnSettlersOnWater 0x50dc10, PlaceTown 0x506cf0 and AddPlayerTowns
  0x5074b0 (map/player_towns.cpp), GameSettings::StartGoods 0x412300 and
  GamePlayerSetup::Colour 0x49fec0 (ui/game_settings.cpp). 0x4351e0 is
  GameSettings::PlayerSetup(index) (identified; Watcom vector access, UI
  side). Findings: the start building is a small tower (type 15) with a
  Swordsman1 garrison (job 23); start goods from GameSettings +0x74;
  AddPlayerTowns mirrors teams 1..3 by the symmetry (world +0x2d274);
  quirk kept: symmetry 3 with given start positions places teams 2/3
  whenever team 1 exists (PlaceTown(-1), never reached by the game). Test
  support for LoadMap: map/map_test_support.h.
- The residences condition 0x568890 also uses x87 float curves, like the
  woodcutter and stonecutter conditions. **Decision (the user,
  2026-11-24): x87 code is written as `double` in the original's order,
  with `_ftol` truncation and emulator specs near rounding edges**
  (CLAUDE.md "Floating point", docs/reimplementation_notes.md); the
  runtime check of the x87 control word is in the backlog. The three
  conditions are unblocked.
- Evidence on the merged main (both batches): Debug and Release build;
  `--test` 648/648; full emulator suite `--full --require-coverage`: 796
  functions, 0 mismatches, 0 with incomplete coverage (16 workers,
  1,299 s); inventory check clean. Verified: 768 -> 796.
- **Whole-game checks against the original** (run over the user's Remote
  Desktop session: works): `check_save.py` slots 1, 2, 3 (2,000 ticks
  each), `check_random_map.py` 384,0 and 448,3 (1,000 ticks), and
  `check_replay.py --recording scripted-seed127` (3,000 ticks): all
  identical; call counts recorded (re/whole_game_calls.csv). Identical in
  a whole-game check: 470 -> 539 functions; every verified function now
  has a whole-game row (257 with tests only).

### 2026-11-24 (52): savegame loader, computer players A2/A4, progress page

- **Computer players (`wip/ai-a4`)**, 28 functions verified (in-process
  tests with wrong-implementation checks; emulator specs run `--full`, 0
  mismatches, all blocks covered). A2: AI::CountSitesOfType 0x59db30
  (quirk kept: a non-zero area counts all the player's sites),
  FirstBuildingInArea 0x58b410, FirstMilitaryBuildingInArea 0x58b380,
  MineSuccessPercent 0x573810, ResourceAmountOfKindAt 0x571f60,
  ResourceAmountNear 0x571fa0, IsFarmLand 0x59a720, NextSparseMapOffset
  0x58a250, Army::GroupFightingShareAbove 0x593040 (x87 share in double,
  original order), Army::PruneHunters 0x5934a0 (skip-after-erase bug
  kept). A4 (ai_commands.cpp): 18 command senders 0x58e220..0x58ebc0 and
  0x590990..0x590c80, pushed message bytes compared; 0x4318a0 named
  GameSettings::IsHost (medium). Known difference: the economy senders
  leave header byte 3 and some payload bytes as stack leftovers (ours 0),
  which no handler reads. Not replaced: SendPrioritizeSite 0x58e510 (its
  handler reads the unwritten byte 6: behaviour depends on stack
  contents; docs/todo/computer-players.md).
- **Savegame loader (`wip/savegame`)**, 7 functions verified:
  `CLogicThread::LoadSaveGame` 0x508fa0 (logic/load_save_game.cpp, chunk
  structs in fileformats/savegame_chunks.h) and the rest of the CMapFile
  container: constructor 0x4a5a70, Open 0x4a5c80, Close 0x4a5f40,
  WriteChunk 0x4a6540, WriteChunkWithTail 0x4a6600, WriteChunkData
  0x4a66d0 (fileformats/map_file_io.cpp). Evidence: all 3 savegames (read
  only) and 26 synthetic ones loaded by the original and ours into two
  worlds: whole world, S3.EXE globals, DebugLog calls and chunk cache
  identical; all 181 game files opened through our Open; 120 random
  savegames written to temp files byte-identical; emulator specs full
  coverage. Findings (re/file_formats.md): chunk 0 is never released;
  chunk 2/1 restores only 750 of 1000 events; the game's savegames hold
  16 colours in chunk 0x19 but 20 are copied (8 heap bytes past the
  chunk; the savegame test skips colours 16..19); Close writes the
  checksum only in mode 2; known difference: a failed read in Open uses
  uninitialized stack in the original (only the error code can differ).
  New globals g_playerInfo 0x7acfa8, g_lastDrawnTick 0x7dfd4c,
  g_victoryProtectActive 0x7deb54. debug_log.cpp ignores calls from six
  Watcom destructors folded onto DebugLog's address (original-mode
  tooling version 7).
- Evidence on the merged main (both batches): Debug and Release build;
  `--test` 620/620; full emulator suite `--full --require-coverage`: 768
  functions, 0 mismatches, 0 with incomplete coverage (16 workers,
  1,152 s); inventory check clean. Verified: 733 -> 768. Not yet run
  (needs the game window): check_save.py against the original.
- **Progress page** (frontend-design subagent, on the user's request: the
  session 50 redesign was harder to read): a headline share, two stacked
  bars (game code, all code) whose segments show their own shares (the
  old strips showed running totals), a table with plain-word groups; the
  seven detailed statuses became the treemap legend; the README picture
  follows. Kept: treemap and hover card.

### 2026-11-24 (51): computer players A2 leftovers, CMapFile container, specs split

- **specs.py split** (main): `tools/emutest/specs/` with `common.py`, one
  part per source folder, `self_test.py`, `covered_elsewhere.py`;
  `specs/__init__.py` executes them in `PARTS` order into one namespace.
  Two helpers defined twice with different bodies were renamed
  (player_colour_globals, decay_traffic_tile). Evidence: every spec,
  self-test pairing and COVERED_ELSEWHERE identical before/after (by
  compiled code); all fingerprints identical (`changed.py` reads the parts
  concatenated, `specs_source`), so the recorded passes stayed valid;
  `--self-test` 21/21. Both batches' spec blocks later moved into their
  parts without changing fingerprints. **Bug of the split, found by the
  round-end full suite:** four helpers that read S3.EXE (buildings,
  common, economy, settlers parts; only some cases call them) located it
  three folders up from `__file__`, which is now `specs/__init__.py`, one
  folder deeper; fixed with `REPO_ROOT`/`S3_EXE_PATH` in common.py. The
  pushed commits 59d2b56..2495c95 have it. Lesson: a snapshot of the spec
  objects doesn't run lazily executed helper code; only the full suite
  does.
- **Computer players A2 (`wip/ai-a2`)**, 16 functions verified:
  AI::Army::Reset 0x591e00, AI::CountNodeBuildingsByType 0x572420, the
  nine AI::WrappedPos members 0x597070..0x597300 (wrapping grid cursor of
  the site searches), the coal mine / iron mine / iron smelter conditions
  0x568bc0 / 0x568d80 / 0x568f40, the economy snapshot 0x567910 and
  AI::AreaPopulation 0x59dcc0 (new ai_army.cpp, ai_wrapped_pos.cpp,
  ai_economy_snapshot.cpp). Findings in re/computer_players.md: mine and
  smelter conditions take the higher of a per-population and a
  stock-per-demand priority; the gold mine tables serve all mines; one
  smelter per two smiths; the ~93 "READY" SEH functions of the AI range
  are already classified string initializers (use `--library-done`).
- **CMapFile container (`wip/mapfile`)**, 14 functions verified in the new
  folder `src/s3re/game/fileformats/`: CMapFileStream constructor, Open,
  Close, Read, Write, Seek, GetSize, HasError (0x4a55e0..0x4a5a60) and
  CMapFile GetChunk (rolling XOR), ReleaseChunk, AddChunk, SetMemoryOnly,
  GetError, GetChecksum. The original's catch (CHResult*/CFileNotFound*) is
  an SEH filter matching MSVC 6.0 catchable types. `MapFile_AllGameFiles`:
  all 181 files under Map\ and Save\ (read only), 4,651 chunks / 395 MB
  identical between original, ours and our own decoding. emu.py: callee
  effects may return EAX, and a 5th element replaces recorded arguments.
  Format findings in re/file_formats.md ("Verified container").
- Merges: specs blocks moved into specs/ai.py and the new
  specs/fileformats.py; re/globals.csv kept both sides.
- Evidence on the merged main (both batches + the fix): Debug and Release
  build; `--test` 602/602; full emulator suite `--full --require-coverage`:
  733 functions, 0 mismatches, 0 with incomplete coverage (17 workers,
  925 s); inventory check and style lint clean. Verified: 703 -> 733.

### 2026-11-24 (51): bookkeeping restructure, readability round (a, b, c)

Bookkeeping, on the user's request (the files read every session kept
growing): LOGBOOK.md 3,526 -> ~500 lines (current focus, open questions,
last three sessions; older entries and outdated plans in
`docs/history/logbook-2026-11.md`); TODO.md is a one-screen index over
`docs/todo/<area>.md`; CLAUDE.md 863 -> 400 lines (55 -> 24 KB; it is
loaded into every session and subagent): rules, decisions and a "Where
things are" table stay, the details moved verbatim to `docs/tools/`
(emulator, runtime_checks, game_lock, analysis),
`docs/reimplementation_notes.md`, `re/commands_lockstep.md` and
docs/coding_style.md (checked line by line: nothing lost). Left: split
specs.py by subsystem.

Three parallel worktree batches, merged a, b, c:
- (a) cleanups: `tools/style_lint.py` ("narrowing" enforced in
  inventory.py check; "hex-compare"/"magic-category" report-only);
  FakeClock is a live patch (restored after a crashed test); `--changed`
  fingerprints are equal in every worktree (MSVC's per-path
  anonymous-namespace hash, data padding, past-the-end table pointers
  normalized: 206 of 703 differed, now 0); the 5 slow specs get
  `quick_cases` (full coverage needs e.g. 22,784 cases for
  UpdateSettlers, 24,240 for ExecuteCommands: `--full` only);
  GenerateRandomMap's 77 large-map blocks are `specs.COVERED_ELSEWHERE`.
- (b) the naming pass's corrections of verified code (UI OnLButtonDown,
  GetScreen, IsOffScreen, OnParentChanged, OnShow, the Dialog globals,
  std::wstring::_Eos, OnMainMenuResult; CDirectDrawDevice constructor,
  CWin32WaitableBag::WaitFor (original-mode tooling version 6),
  CMessageQueue::window; CComputerPlayer::DoomNote*, AI::CEvaLand::*,
  CellCentreOwner/TileOwner, g_aiLandEvaluation, AI global sizes and the
  census g_aiCensus), and readability of map_effect_spawns and the
  AI/UI/framework/graphics files (msvc6/game_heap.h, named vtable slots
  and message types).
- (c) 315 SettlerJob names from their handlers (375 of 405 named;
  scheme and evidence in re/enums.md; corrected: 314 ShipyardGoIn, 336
  HealerGoIn, 76..79 pile-to-pile carrier moves, 307/308 donkeys, 142
  UnitFighting); shared constants in game/enums/terrain.h, objects.h,
  resources.h (14 files' local copies gone; trees 0x44..0x53, crops,
  felled/young trees, signs, fire, hives; desert/swamp/snow classes);
  `Settler::job` is a `SettlerJob` (JobOf/SetJob gone).
- Merge: (b) conflicted in CLAUDE.md (kept the slim one, its line went
  to docs/tools/runtime_checks.md) and screen_element.cpp (includes);
  after (c), the narrowing lint flagged 7 test-input casts into
  SettlerJob: made the 16-bit truncation explicit.
- Evidence on the merged main: Debug and Release build; `--test`
  587/587; full emulator suite `--full --require-coverage`: 703
  functions, 0 mismatches, 0 with incomplete coverage (17 workers, 954 s);
  inventory check and style lint clean.
- Also answered: the serial-number and CD checks are located (no code
  change; Menus::priv::CMainMenu::CheckSerialNumber 0x476920, validator
  0x411d10, the GOG patches sit in the registry reader 0x40fb40;
  PromptForCD 0x497040 and ProtectCD_RunEmbeddedCheck 0x5b2f70); network
  code stays out of scope; library code needs no reimplementation (CRT
  behaviour list added to docs/todo/known-differences.md).

### 2026-11-24 (50): naming pass over the AI range and the file formats

The user asked to identify and name more functions in the areas we work
on next. Five parallel read-only reviews (Ghidra through REA plus
build/s3.asm), one per range: AI 0x54cbd0..0x565000, 0x565000..0x58b520,
0x58b520..0x596650, 0x596650..0x5a0000, and the file formats
(Dirk/SaveGames.cpp 0x4a55e0..0x4a77c0, the loaders in 0x4fd000..0x50a000,
Win32\Mapping.cpp, 0x60b000..0x60d000). Each wrote proposals (address,
old name, new name, confidence, evidence); the new `tools/apply_names.py`
merged them into re/functions.csv: 425 names (high -> identified, medium
stays classified, note "Named (session 50, conf): evidence. Was OLD.").
Then a mechanical rule over the whole binary found 192 more static
std::string initializers (registry path "Software\BlueByte\Siedler3\1.0"
+ "\General" / "\Index Server" / "\Patches", one set per source file
that includes the header): followed by StaticDtorReg_X, writes X, calls
0x401c70 -> `StaticInit_X`, category compiler. 15 MSVC6 container rows
moved to category stl. Understood: 58.8 % -> 64.0 % (game classified
3,047 -> 2,536). inventory.py check passes. No code changed, nothing
verified.

Findings (details in the new `re/file_formats.md` and
`re/computer_players_naming.md`):
- Maps and savegames share the Dirk::CMapFile container: a checksum over
  bytes 8..end, the file type, then chunks `[sub<<16|type][size][data]`,
  data XORed with a rolling key; no compression. A parser written from it
  recomputed the stored checksums of 384-2-Lakes.map and slot 1.sav.
- 0x4fd540 is `CGameData::LoadMap`, 0x508fa0 `CLogicThread::LoadSaveGame`,
  0x509980 `CLogicThread::SaveGame`; SaveGame's labels give the original
  names of world regions ("timer", "warmap", "activesettlers",
  "diggertab", ...; TODO.md "File formats").
- AI: CEvaLand grid cells and area records decoded, the AI event ring,
  the census layout, the request chain down to the PlaceBuilding sender,
  the military AI (`AI::RunMilitary` 0x58f990, command senders named by
  command id), AI save/load (`AI::SaveState`/`LoadState`, chunks
  0x15..0x17). Several existing names and layouts are wrong (verified
  `CancelAtHandler`, the AI globals' sizes; TODO.md), and three original
  bugs a reimplementation must keep.
- The LOGBOOK roadmap's "Win32 file wrappers" and "decompressor" guesses
  were wrong (corrected in the roadmap item).

Second round, on the user's request: the graphics loaders, three more
reviews (0x5a0000..0x5a8f20, 0x5a8f20..0x5b50ad, CGraphicsData
0x5f0000..0x600000): 313 names, and a new inventory category
`thirdparty` (inventory.py, frontier.py, source_files.py, progress) for
156 rows of PaintLib, libpng 1.0.2 and zlib 1.1.3. Notes in
`re/graphics_formats.md` and `re/picture_code.md`. Findings:
- The "Picture" range is not the game's graphics: it is the credits text
  scroller (DATA.DAT is the credits as HTML), then PaintLib + libpng +
  zlib, used only for the online lobby's Banner\Banner.png. The 26
  "Zlib_sub" rows are junk targets inside 0x5b2f70, which writes the
  ProtectCD.dll embedded in S3.EXE (0x735b58) to a temp file and calls it.
- The game's graphics are `GFX\siedler3_NN.<RGB masks>.dat`, memory
  mapped: 0x54-byte header (8 table offsets), RLE sprites, 8 brightness
  palettes; confirmed on all 45 files.
- Four verified names are wrong (png_free, CGraphicsData::TextAddress,
  GuiImagePointer, SequenceFrameCount): renamed in the next batch with the
  AI ones.

Renames of verified (and one trivial) functions found wrong by the naming
pass, each confirmed from the disassembly first: `Picture::FreeIfBoth` ->
`png_free` (category thirdparty), `CGraphicsData::VariantFrameAddress` ->
`TextAddress`, `FramePointer` -> `GuiImagePointer`, `FrameCount` ->
`SequenceFrameCount` (with the gfx_layout.h fields: TextTable
textsPerLanguage/languages, textTables, language, languageCount,
guiImageTables, SequenceTable/sequenceTables),
`BLACK_BOARD_NOTE::CancelAtHandler` -> `ExecuteAtHandler`
(`agent_slot::kCancelNote` -> `kExecute`), `AI::ListFirst` ->
`AI::SiteTree::begin`, `AI::List::begin_580220` / `empty_580230` ->
`std::multimap::end_580220` / `empty_580230` (category stl, like their
neighbours 0x580240..0x580270), `BLACK_BOARD_AGENT::vf05` -> `IsBusy`
(slot 5 stays `agent_slot::kBusy`). Hooks, trampolines, specs, docs and
re/whole_game_calls.csv follow; the seed-name tables (difftest.cpp
SeedName, run.py RENAMED_FUNCTIONS) map the new names to the old ones, so
inputs are unchanged. Evidence: Debug and Release build; all 587
in-process tests pass; `run.py --changed --require-coverage` (every spec,
because run.py changed): 703 specs, 0 mismatches, self-test 21 of 21;
8 large specs stopped at the 60 s budget before full coverage (code
unchanged; their passes need a `--full` run) and GenerateRandomMap is
capped at 1 case as usual.

Third round, on the user's request: the DirectX framework (Gamebase,
Dxbase, dinput; Ddraw and Dsound; network files left out) and the Win32
framework (Synchronize, Classes; cdaudio, Registry, Internet, Mapping,
Detach): four reviews, 269 names. Notes in `re/directx_framework.md` and
`re/win32_framework.md`. Bruce Dawson's ExceptionHandler.cpp
(0x61b990..0x61c4b8, writes errorlog.txt) is category thirdparty.
`apply_names.py` now appends to "Trivial, proven by its bytes" notes
(trivial.py check needs that note first). Findings:
- Game-thread slot 10 is OnActivate(bool) (WM_ACTIVATEAPP -> SetActive ->
  request bit 2), not "OnEvent" (CLAUDE.md corrected; also
  CComputerPlayer::Step there).
- Display: fullscreen uses a flip chain, windowed a primary plus an
  offscreen back buffer copied by a routine chosen by a startup benchmark
  of five copy methods (with CPU detection). Lost surfaces restore through
  CDirectDraw slot 3. Sounds: a master buffer plus duplicates kept in a
  Watcom dictionary, purged every 2.5 s.
- Input is the mouse only, buffered DirectInput.
- Registry: ~30 values under HKLM\Software\BlueByte\Siedler3\1.0\General
  (re/win32_framework.md has the table); CD music through MCI with a
  callback window; threads post unhandled exceptions to their parent;
  framework timeouts become infinite with `-debug`.
- Source-file ranges around DirectX\ are shifted by about one file, and
  more missing/false function starts (TODO.md).

Fourth round: the user interface, five reviews (dialog.cpp in three
parts with Draw.cpp/DrawInitSurfaces.cpp, MenuShared.cpp and netdialogs.cpp
in two; lobby/network rows left out): 472 names, notes in
`re/ui_classes.md`. Findings:
- Messages: slot 31 PostMessage goes up to CScreen's queue (+0x80), which
  Menus::CDrawThread::Update drains back down to slot 22; message types
  0x10/0x12 mouse button, 1 key, 3 character, 0x30 timer, 0x40 command.
- Menus::CDrawThread: SetActualScreen 0x494550 builds each menu state's
  screen; 0x494260 dispatches dialog results to one handler per state
  (slots 14..29); ExitMenus posts 0x801 (1 start game, 2 quit);
  modal dialogs run a nested CGameThread::Main loop.
- CListView is a table of typed cell controls; CDropdown, CDialog keyboard
  handling (Tab, Enter, Escape), the controls' fields; the draw thread
  double-buffers the draw data (FetchDrawData 0x42c780); CDrawer slots.
- Some verified UI names are misleading (CControl::OnMessage10 ->
  OnLButtonDown, CScreenElement::ParentQuery78 -> GetScreen,
  CScreenElement::Enable is the parent-changed handler,
  UI_WideEos_428880 -> std::wstring::_Eos; TODO.md), and ~16 more missing
  function starts (dialog handlers Ghidra merged into their neighbours).

Fifth round: the logic thread 0x509980..0x54cbd0 (61 names, 17 existing
names confirmed and set to identified; notes in `re/logic_thread.md`):
a tutorial ("boot camp") state machine (world +0x2d304 wait countdown,
+0x2d308 step; UpdateTutorial 0x53fbb0 when g_campaignMission == 99);
the draw-data handoff (PrepareDrawData fills a 0xc7720-byte DrawData,
PublishDrawData 0x51f0e0 swaps it to the draw thread; the verified
LogicRecord24 is the map-effect draw record); the on-screen message ring
and chat input at CLogicThread +0x414/+0x3f8; lobby/ladder status
functions; FinishGame 0x53e720 and the music start/stop/next track.
Progress page: "understood" (identified or better) added to the stats,
treemap labels, tooltips and a "Colour by" selector.
Then, on the user's request, a redesign of docs/progress.html (frontend-design
plugin): a "frontier" strip per scope (game code, all code) with markers at
the identical / verified / understood boundaries instead of nine stat boxes,
a one-sentence summary, the status table beside it, serif headings on a
cool green-grey palette, an outline on the hovered treemap box, and a new
hover card (class and method, a one-line description from the inventory
note, status chip, whole-game calls, address and size; groups: function
count, a status bar and the shares). progress.py now writes that
description (`describe`, notes without bookkeeping prefixes, first
sentence, at most 150 characters; 2,365 functions; data file 1.0 MB).


### 2026-11-24 (49): the user's full game
- The user played a whole game: `python tools/play_game.py --map
  M704-2-Longrun --race roman` (seed 10779, high goods, original code,
  normal speed, no F12), 00:55..03:23, 138,402 ticks, 23,735 commands,
  ended through the game's menu (FinishGame). Committed as
  `recordings/fullgame-20261124-0055-seed10779.s3rec` (README row). The
  aborted first attempt (seed 43191) was deleted.
- `check_replay.py --recording fullgame-20261124-0055-seed10779
  --against-original --ticks 138402`: **replay vs original: identical**
  (original 276 s, ours 343 s with `--fast`); 376 of 702 replacements
  called. The original's trace is cached.
- `record_call_counts.py`: 702 rows as source
  `replay:fullgame-20261124-0055-seed10779`; 53 verified functions are
  seen in a whole game for the first time (spells: ExecuteSpell,
  HasManaForSpell, PayForSpell, SpawnSpellEffects, SpellRevealSpot,
  SpellTransformLand; destroying buildings: DestroyBuildingAt,
  CrushBuilding, RemoveBuildingFromTiles, RecallBuildingCarriers...;
  docks: PlaceDockLine, OpenDockLineTile; piles: StealGoodFromPile,
  ChangePileGood...). Verified functions: 470 seen, 233 tests only.
- Live trace vs the original's replay (`compare_traces.py`): RNG and map
  hash identical on every tick, header hash differs from tick 192, rest
  hash from 4,992: probably UI-written fields not yet skipped by the
  trace. Needs world dumps of a live game to find (TODO.md).

### 2026-11-23 (48): source tree move, source_file column, enums split

The user answered the six questions of `docs/source_layout_plan.md` "as
recommended" (subsystem folders, the proposed names, trace/replay under
tooling, `game/enums/job_ids.h`, the `source_file` column, now). Three
commits, each verified and pushed:

1. **The move** (2d0d075): `tools/move_sources.py` (the record; mapping
   from the plan's appendix plus the four A2/A3 AI files, which go to
   `game/ai/`) moved 122 files with `git mv` into `game/{world, map,
   mapgen, environment, economy, buildings, settlers, settlers/jobs,
   pathing, spells, logic, logic/commands, ai, ui, graphics, net,
   framework}/` and `tooling/{trace,replay}/` (savegame_start.cpp to
   `tooling/`), rewrote the includes, the grouped CMake source list and
   the `src/s3re/...` / `game/...` paths in CLAUDE.md, re/, tools/ and
   src comments (LOGBOOK and the plan's appendix untouched; a bare
   `trace/` or `replay/` without `src/s3re/` is not rewritten;
   `re/update_settlers_jobs.csv` is Latin-1 and has no paths, so it is
   skipped). A second run finds nothing to do. Evidence: Debug and
   Release build, inventory check 0 errors, in-process tests 587/587,
   emulator: `--changed` selected 142 of 703 specs (not "most": the
   anonymous-namespace symbols changed less than the plan feared), 6 of
   them hit the quick budget, so the full suite ran: 703 specs, 0
   mismatches, only GenerateRandomMap 338/415 blocks (known). frontier,
   whole_game summary, progress, asm_tools run. CLAUDE.md "Code layout"
   describes the tree and its rules.
2. **`source_file` column** (e3681df): `tools/source_files.py apply`
   fills it from `re/source_files.csv` (2,769 rows in a named file, 1,032
   `unnamed: A.cpp..B.cpp`, 6,037 library/CRT empty); `inventory.py`
   documents it and `check` fails when it is out of date (tested with a
   changed value). Rerun `apply` after `scan`, `rtti.py apply` or
   `merge_survey.py` (new rows start empty).
3. **enums split** (edd82c9): `game/enums/{value, races, settler_types, buildings,
   goods, piles, spells, job_ids, commands, terrain, directions}.h`;
   `game/enums.h` is the umbrella (nothing includes it any more). The 45
   includers now include only the category headers they use (chosen by
   a script from the identifiers in their code; files that got the enums
   through `execute_commands.h` or `settler_jobs.h` include them
   directly). Every category header includes `value.h`. Evidence: Debug
   and Release build (0 warnings), `run.py --changed --dry-run` selects
   0 specs, in-process tests 587/587, inventory check 0 errors.
   re/enums.md, CLAUDE.md, coding_style.md, TODO.md updated; the TODO
   item is removed.

Next: the readability pass (Current focus 1).

### 2026-11-23 (48): round end (computer players A2 + A3, backlog cleanups, layout plan)

- Four parallel agents (entries below): computer players A2 (46
  functions) and A3 (30), backlog cleanups (4 items), the source layout
  plan (`docs/source_layout_plan.md`). The computer sleeping mid-round
  didn't break anything; all agents resumed.
- Merged main: Debug and Release build; in-process suite 587/587;
  `run.py --changed --require-coverage` 12 specs (the agents' passes were
  already recorded in main's passes file), 0 mismatches, full coverage.
- Whole game, all identical to the original: scripted-seed127 (3,000
  ticks), fun8-seed2024-input31 (5,000), random768-seed4321-input7
  (1,500), call counts recorded; slots 1-3 (2,000 ticks); random maps
  384,0 and 448,3 (2,000 ticks). Of the 76 new functions 61 are seen; the
  other 15 run directly inside our own AI replacements (destructor chain,
  note tree) and are uncounted. Totals: 703 verified, 417 seen in a
  whole game, 286 tests only.
- No full emulator suite this round (only the `--changed` runs); the
  next round end should run `--full` (TODO: 5 slow specs without a
  recorded pass).

### 2026-11-23 (48): computer players A2 (parallel worktree)

- **46 functions verified** in three batches (branch wip/ai-a2):
  - The 25 T_ECONOMY_AGENT conditions 0x568250..0x569d20
    (`T_ECONOMY_AGENT::Consider<Type>`, ai_economy_conditions.cpp): one per
    building type, asking for it with AI::RecordBestCandidate. They encode
    the economy's build order (a sawmill per three woodcutters, farms per
    three mines, fisheries per two mines, mills / pig farms by the grain
    left over, toolsmith once coal and iron are there, barracks per three
    weaponsmiths, the race's drink building and temples by population).
    Gold mines and weaponsmiths follow a "wanted for the population"
    curve (stages 0/40/100/500/2000, x87 + _ftol).
  - 14 map queries (ai_map_queries.cpp): BuildingAt, AreaAt,
    BuildingRecordArea, WalkRegionAlongRow, StoneAmountAt, IsTreeAt,
    ResourceAmount/KindAt, TerritoryRadius (distance of the 3500th /
    4000th / 5000th map offset per tower type), SiteKindOf (2 storehouse,
    3 military, 4 mine, 5 field), TakeBestCandidate, CountSitesInArea,
    CountAreaSettlersOfType, TeamHasActivePlayer.
  - 7 site queries (ai_site_queries.cpp): HasSiteNoteInArea,
    HasBuildingNear, CountBuildingsNear, NextGarrisonedMilitaryBuilding,
    CheckBasicEconomy, ResetUnitGroup, ArmyState_Reset.
  - Evidence: in-process tests AiEconomyConditions_*, AiMapQueries_*,
    AiSiteQueries_* (with wrong-implementation probes) and emulator specs
    with 0 mismatches and full block coverage for all 46.
- **Layouts** (ai_layout.h, re/structs.md): EconomyAgent (0xa0 bytes: race,
  area, population stage, goods in stock, the node's buildings per type),
  AiPlayerData (+0xc basic_economy, +0x344 building_counts, +0x3b6
  type_blocked, +0x550, best[57 + type] = taken candidates), AiArmyState
  (0x7e58c8) and AiGroupOrders (0x7e37d0) with per player and unit group
  arrays (meanings G). Globals/tables: g_aiPopulationStages,
  g_aiWantedGoldMines / Weaponsmiths and their slopes.
- Lesson: never switch on `static_cast<BuildingType>(uint16)`; it
  truncates to the uint8 enum (caught by the SiteKindOf test). Switch on
  the word with `case Value(...)` (lint idea in TODO.md).
- Next (TODO.md "Computer players"): 0x591e00, 0x572420, the larger
  economy conditions 0x567e00 / 0x568420 / 0x568bc0 / 0x568d80 /
  0x568f40, the snapshot 0x567910, more small READY ones; then A4/A5/A6.

### 2026-11-23 (48): computer players A3 (parallel worktree)

- **30 functions verified** (package A3, two commits on wip/ai-a3).
  Batch 1, `ai_computer_player.cpp`: CComputerPlayer's note tree and
  agents: AddNote 0x551270 / AddNoteUnder 0x551230, DeleteNote 0x551330
  (recursive, subtree first), AddAgent 0x551400 (agent slot 2 lists the
  note types it handles; first come first served in handlers[]),
  DeleteAgent 0x551490, DispatchNote 0x551510 / DispatchPendingNotes
  0x5514c0, RunAgents 0x551590, WorkOnNote 0x5516e0 /
  WorkOnNextActiveNote 0x551670, DeleteDoomedNotes 0x551790,
  UpdateBlackboard 0x5517d0, Shutdown 0x550f30, ~CComputerPlayer 0x5509d0
  and its deleting destructor 0x5509b0, StartBestBuilding 0x551a70 (fewer
  than 4 construction sites in the area: hand on the best build
  candidate; wood/stone shortage modes), the note callbacks
  ReportToRequester 0x582480 / CancelAtHandler 0x582510. Batch 2,
  `ai_request_notes.cpp`: the request agents' constructors (kinds 0, 1,
  2, 4), the request notes' inits 0x57ab20 / 0x578760 / 0x565470,
  T_DO_BUILD_HOUSE_NOTE's constructor 0x5801c0, BLACK_BOARD_NOTE's
  constructor / destructor / deleting destructors (0x5801b0, 0x565590,
  0x5655a0, 0x56f6b0).
- **Evidence:** in-process `AiNoteTree_*` (consistent random note
  forests, fake vtables recording every virtual call, the original side
  run entirely as original code through ScopedJumps to the trampolines;
  StartBestBuilding's callees 0x59dbb0 / 0x58ecb0 as recording stubs)
  and `AiRequestNotes_*`, both with wrong-implementation probes; seeds 0-3
  pass. Emulator: 30 new specs (virtual calls via `TREE_VIRTUALS`, agent
  slot 2 fills the caller's stack buffer as an effect; StartBestBuilding
  runs 0x59dbb0 / 0x58ecb0 as original code on preset buildings), 0
  mismatches, all blocks covered; `--changed` runs clean.
- **Findings / names:** list +0x200 is the deletion queue (`doomed_notes`;
  RemoveFromList200 -> RemoveDoomedNote), +0x1fe the active-note cursor;
  note +0x16 requester / +0x18 handler (flag 2 "taken"); the agent slots
  (`agent_slot`: 0 delete, 2 note types, 3 take, 4 work, 5 busy, 7/8 run,
  9 report, 10 cancel); factory kinds 1/2/4 = HOUSE_GROUND_REQUEST /
  HOUSE_REQUEST / T_DO_BUILD_HOUSE (`ai::AgentKind`, now shared), note
  type = handling agent kind (`ai::NoteType`); AiPlayerData nodes are
  per economy area (ComputerPlayer +0x77c `area`), +0x10/+0x14 shortage
  flags (G), best[57 + type] the candidate handed on; `RequestNote`
  fields. 0x56cd90 / 0x57ce90 renamed *::MakeBuildOrders (were named as
  T_DO_BUILD_HOUSE_NOTE constructors).
- Merged with A2 by the coordinator: conflicts only in AiPlayerData's head
  (A2's +0xc basic_economy and A3's +0x10/+0x14 combined), structs.md and
  TODO.md.
- Next (TODO.md): rename AI::List32Add* to CComputerPlayer::DoomNote*,
  who creates the AiPlayerData nodes, then 0x550a30 / 0x550f80 once A4/A5
  are in.

### 2026-11-23 (48): backlog cleanups (parallel worktree)

Four backlog items from TODO "Evidence and testing", branch wip/cleanups,
one commit each:

- **trivial.py decodes the bytes itself** (capstone on S3.EXE from each
  function start; padding checked byte by byte; `check` also requires each
  note to quote the decoded instructions). The dumpbin listing, desynced by
  jump tables, had made 0x53ba50 a false "ret". Result: 707 trivial
  functions (was 708); 0x53ba50 was the only false positive (row already
  fixed), no new ones, all 706 notes match. frontier.py: only the count
  changes (435 of 707 done).
- **Comments with old names:** Player::unk0b4[0] -> promotion_cost
  (godly_events.cpp), Building::water -> workshop (area_split.cpp),
  SpriteWord -> FrameCount, GfxData::FrameOffset ->
  CGraphicsData::VariantFrameAddress, SumAreaGoods10PerPlayer ->
  SumGoldPerPlayer, g_pixelChannelShifts -> g_pixelFormat, AreaDirection
  (found by checking Struct::member references and the "Was X" names).
- **Crashing tests no longer leave stubs behind:** CalleeStubs/ScopedJump
  record their patches in LivePatches(); after a crash RunAll restores them
  and clears the DebugLog capture (a test that ends with patches left
  fails). ReleaseSiteWorkers_MatchesOriginal crashed in the original
  because settler_high_water stayed random until the first case with
  workers; it now starts at 0. Crash seed 18266603132645735647 and seeds
  0..20 pass; with only the harness fix the crash restored 4 patches and
  MinerJobFood/StealGoodFromPile passed. In-process suite 577/577.
- **UpdateSoldier emulator memory 2.6 GB -> 247 MB:** one invalid case
  (409, random owner >= 20 -> RemoveSettlerFromLists shifts a list of
  random length) wrote 8M bytes in 20M instructions. Spec
  max_instructions = 1M (all valid cases need < 200k: same 1490 cases /
  10 invalid / 294 of 294 blocks at 200k, 1M and 20M, Release and Debug);
  memory_mb dropped; 191 s -> 67 s. run.py --help fixed. --self-test 21/21,
  --changed (200 specs, --jobs 4): 0 mismatches.

Open: FakeClock (screen_element.cpp) isn't restored after a crash
(harmless so far; TODO.md). `--changed` selected 200 specs in the fresh
worktree although only comments/tests changed (probably its own build's
fingerprints vs main's recorded passes; not investigated).

### 2026-11-23 (48): source layout plan (parallel worktree)

`docs/source_layout_plan.md` (commit 1c6b658, merged): inventory of
`src/s3re` (126 of 154 files, 70,500 of 76,117 lines in `game/`; 51 % of
the hooks in unnamed original files), options (by original file, by
subsystem, hybrid) and the recommendation: subsystem folders (world, map,
mapgen, environment, economy, buildings, settlers/jobs, pathing, spells,
logic/commands, ai; ui, graphics, net, framework), shared headers stay in
`game/`, `enums.h` split into `game/enums/`, a generated `source_file`
column in re/functions.csv, one script-driven move commit
(`tools/move_sources.py`) when no worktree is open. Waiting for the user's
answers to its open questions.

### 2026-11-23 (47): round end (ExecuteCommands, computer players 1, readability)

- Three parallel agents (entries below). ExecuteCommands' agent left five
  hung `cl.exe` processes in its worktree (builds piped into `Select-Object
  -First N` stop reading the pipe; don't pipe builds into a truncating
  reader); its worktree can only be removed once they are gone.
- Whole game, all identical to the original: scripted-seed127,
  fun8-seed2024-input31, random768-seed4321-input7 (3,000 ticks, call
  counts recorded), slots 1-3 (2,000 ticks), random maps 384,0 and 448,3
  (2,000 ticks). ExecuteCommands ran every tick (3,000 calls); most of the
  new AI functions are seen (e.g. RaiseBuildPriorities 20,650,
  Census::ComputeTeamStrength 37). Totals: 627 verified, 356 seen in a
  whole game, 271 tests only.
- Full emulator suite at the round end (`--full`, Release, 627 specs, 17
  workers, 1,423 s wall; ExecuteCommands alone 1,412 s for 31,991 cases):
  0 mismatches, incomplete coverage only GenerateRandomMap (338/415, as
  before). The round's worktrees are removed (an empty folder of the
  ExecuteCommands worktree stayed busy until the session ended).

### 2026-11-23 (47): readability: map_effects, pathing, logic_helpers, player_queries (parallel worktree)

Converted to `docs/coding_style.md`, behaviour unchanged:
- **pathing.cpp:** every helper result, phase and limit named (file-local:
  `kStepBlocked`, `kTargetNear`, `kStepRandom`, StepOut/CompareEdges/
  TraceLine/FollowRightWall results incl. the walkers' states 0x80..0x82,
  `kPhase*` (decimal, hex in the comment), the assertion line numbers in
  decimal, `kQuarterTurn`/`kFullTurn` of Angle, 16.16 constants);
  `path_mode`'s top two bits are a retry counter (`kPathRetries`, `kPathRestart`
  = 0xc1, `SwitchPathMode`); FindPath's wait bits use `kPathWait`/
  `kPathSwap`/`PathDirection` of pathing.h; direction wrap via
  `kDirectionCount`; comments per block.
- **map_effects.cpp:** -1/0xff defaults (`kUnset32/8`, `kKeepLink`), the
  256-pixel block grid (`kBlockPixels`, `BlocksFor`, tile pixel sizes),
  spawn arguments in decimal with the record field they fill (the old
  comments called the duration a "type"), the burst table as a struct.
- **logic_helpers.cpp:** WearPath's terrain values named (grass, the three
  grass variants, worn path), QueueMarkedTileWithRoom's "class 0x2_" is
  the mountain class (`kTerrainClassMountain`), race stride `kRaces`.
- **player_queries.cpp:** `BuildingTypeAllowedForRace` with `Race` names
  (type numbers stay numbers, TODO), `kNoPlayer`, the land survey's
  terrain/object/resource constants and `SurveyWeight`.
- **Pile kinds unified:** building_crush, building_done (PileAt takes a
  `PileKind`), building_sites, settler_idle, settler_queries, territory,
  update_economy use `PileKind`/`KindOf`; kind 0xff, called "free-standing"
  / "plain" in UpdateEconomy and FetchGoodsToTradeBuilding, is the output
  pile (re/enums.md).
- **Miner job aliases dropped** (`SettlerJob::Job85`..`Job224`):
  settler_jobs_metal.cpp, their only user, uses the Miner* names.
- Evidence: Release s3re.dll disassembly per function before/after
  (addresses normalized to map symbols, jump tables cut): of the
  replacements only BuildingTypeAllowedForRace (case order),
  LogPlayerLandResources (jump table labels), Spawn_544f80 (table name),
  CompareEdges (`<= 3` -> `< 4`), FollowEdge (a jump target) and TryStep
  (operand order of an add) changed; the rest of the diffs are tests
  (__LINE__) and helper symbols; the pile/alias step changed no
  replacement. Emulator `--changed --require-coverage --jobs 4` (204 specs,
  most selected by earlier unrecorded code): 0 mismatches; FollowRightWall
  `--full` 116/116 blocks; UpdateSoldier, UpdateSettlers, CheckGameEnd
  hit the budget (not touched here). In-process tests of the converted
  files: a `--test` run whose filter matched all 561 tests passed (before
  the last pile-kind step, whose files then select no spec in `--changed`
  and pass their 8 tests). `inventory.py check` 0 errors.
### 2026-11-23 (47): computer players, batch 1 (parallel worktree)

- **Analysis of the computer players** in `re/computer_players.md`: code
  range 0x54cbd0..0x59fcd0 (502 game functions, ~50k instructions, files
  Rainer\*), the two RTTI hierarchies (BLACK_BOARD_AGENT: 11 agent kinds
  per computer player made by the factory `AI::CreateAgent` 0x56f6d0, was
  "CCentrumCheckAgent::CCentrumCheckAgent"; BLACK_BOARD_NOTE: up to 300
  request notes per player, a tree by ids), the per-step entry 0x550f80
  (staggered timers with periods 15 / 71 / 841 steps, round robin over
  the player's AiPlayerData nodes), the 19 command senders (ids 1, 3..12,
  14..17, 21, 24, 0xf5; pushed on the logic->net queue, so the AI is in
  every recording), RNG: only `CGameData::Random` (13 call sites, no CRT
  rand), the data it reads, and a package plan (A2..A6).
- **37 functions verified** (new files `ai_computer_player.cpp`,
  `ai_census.cpp`, `ai_agents.cpp`): CComputerPlayer's note lists
  (Add/RemoveRootNote, Add/RemovePendingNote, Add/RemoveActiveNote,
  RemoveFromList200), Activate/DeactivateNote(Of), RaiseBuildPriorities
  (tables `g_aiBuildPriorityCaps` 0x7328e8 / `g_aiBuildPrioritySteps`
  0x73295c); BLACK_BOARD_NOTE ResetLinks, Init, MarkDispatched,
  Set/Clear/HasFlags, FindChildOfType; the census (constructor,
  CountBuildings, ComputeTeamStrength), StartPositionWalkRegion,
  EvaLand::SumAllCells, two vector helpers, list begin/empty, a pair
  constructor, CountPlayersTakingPart, and the seven agent constructors
  (GLOBAL_EXPAND_EMPIRE, COMPUTER_PLAYER, T_MAP_WORKER, T_ATTACK,
  T_ECONOMY, T_SAFETY, CCentrumCheck). Evidence: in-process tests
  `AiComputerPlayer_*`, `AiCensus_*`, `AiAgents_*` (each with
  wrong-implementation probes) and emulator specs with 0 mismatches and
  full block coverage for all 37.
- **Layouts** (`ai_layout.h`, `re/structs.md`): `ComputerPlayer` (0x780
  bytes, all fields placed), `BlackBoardNote`, the census fields
  (buildings per player/type, soldiers, team strength; renamed from
  dwordsNNN), AiPlayerData's build priorities and countdowns.
- Next (TODO.md "Computer players"): packages A2 (small READY helpers),
  A3 (CComputerPlayer note tree with virtual calls), A4 (command senders,
  need MessageQueue::Push as a probed callee), A5 (Cevaland), A6 (the
  agents' run functions).
### 2026-11-23 (47): ExecuteCommands (parallel worktree)

- **CLogicThread::ExecuteCommands 0x535990 reimplemented and verified**
  (one `S3RE_HOOK`; plan and status in `re/execute_commands.md`). Our
  version is split into readable handlers: `execute_commands.cpp` (frame:
  wait/pop, dispatch by NetMessage / CommandId, step grant, step message,
  the catch of `Win32::CTimeout*` done with SEH by its throw info; the
  simple world commands, CastSpell, the ship commands), `_units.cpp`
  (MoveUnits), `_trade.cpp` (0x12, 0x13), `_areas.cpp` (0x0a, 0x0b, 0x0c,
  0x10), `_net.cpp` (0x06, 0xf2, 0xf4, 0xf7..0xff, messages 3..0x22). The
  four non-frame parts were written by forked agents in parallel.
- **Evidence.** In-process: 10 tests (`--test "ExecuteCommands"`), per part
  a match test of 3000..4000 cases (the whole original through the
  trampoline against ours; bench `execute_commands_test.h`: thread,
  MessageQueues and rings after the world, the game's Pop/Push, stubbed
  callees, CTimeout thrown through the game's `_CxxThrowException`) and a
  wrong-implementation test. Full in-process suite 571/571. Emulator: spec
  `CLogicThread_ExecuteCommands` (case_scale 16; `S3RE_EC_ONLY` limits the
  ids for work on one part), --full: 31,991 cases, 0 mismatches, 985/985 blocks (exempt: the CTimeout catch, three dead blocks, nine dead refcount branches of inlined std::string code).
- **Known differences** (not reproducible, at the code and in the
  inventory row): uninitialized bytes of the 0x21 replies, the 0x0c
  garrison sizes for a non-military building, SetSettlerGroup counts
  beyond the message, MoveUnits ship tiles beyond 1024.
- **Names:** `g_global7dfd6c` -> `g_selectedBuilding`; Player +0xb4
  `promotion_cost`, +0xb8 `soldier_levels[3]`; CommandId 0xfb
  `CheckVersion` -> `SyncRandomCheck` (an RNG-history desync check);
  CLogicThread fields +0x4c, +0x224..+0x22c, +0x235, +0x350, +0x3b0,
  +0x3b4, +0x675 and the MessageQueue layout (`logic_thread_layout.h`,
  structs.md); new globals/tables (g_syncChecksums, g_lastSaveTick, g_app,
  g_settlerGroupChanged, g_currentSettlerGroup, g_spellCastRange,
  g_tradeMenuGoods, g_raceAttackValue659db0, ...; globals.csv). 0x53ba50 is
  GetApp (its "trivial ret" row was wrong: trivial.py read misaligned
  disassembly, TODO.md); 0x53b839 is ExecuteCommands' epilogue + jump
  tables, not a function.
- **Tooling note:** builds piped into `Select-Object -First N` left hung
  `cl.exe` processes (the pipe stops being read) that kept
  `src/s3re/game/texts.h` and `godly_events.cpp` locked; the build here
  used a shadow copy of texts.h (scratchpad) and the commit carries the
  corrected texts.h. Build with output redirected to a file, never piped
  into `-First`. `CalleeStubs` now allows callees with 0 arguments.
- **Not done:** whole-game check (main agent, round end); the godly_events.cpp
  comment rename (TODO.md).

### 2026-11-23 (46): round end (spells, game-end check, ExecuteCommands callees, renames)

- Five parallel agents (entries below): spells S1 (spells 0..4, 30;
  spells_land.cpp), spells S2 (10..29; spell_units.cpp, spell_goods.cpp),
  game-end check (CheckGameEnd 0x511c50 and callees), ExecuteCommands
  (analysis, 8 callees; command_helpers.cpp), renames. Merge fixes: one
  per-spell table `g_spellRingCounts` (0x65a1d8; S2 had called it
  g_spellArea), SpellConvertSettlers writes the named
  `Player::mission_state`.
- Release default: full `--full` suite on Release before the round (556
  specs, 0 mismatches, only GenerateRandomMap incomplete as before, 1,468 s
  on 17 workers).
- Whole game, all identical to the original: scripted-seed127,
  fun8-seed2024-input31 and random768-seed4321-input7 (3,000 ticks; call
  counts recorded, random768 for the first time), slots 1-3 (2,000 ticks),
  random maps 384,0 and 448,3 (2,000 ticks). New functions seen:
  CheckGameEnd (3,000 calls), ResetAreaConditionCounters (71); the
  spells, CheckVictoryConditions, DecideNgoOutcome and the carrier recalls
  are tests only so far (no victory conditions / spells / matching
  commands in these games). Totals: 589 verified, 327 seen in a whole
  game, 262 tests only.
- Full emulator suite at the round end (`--full`, Release, 589 specs, 17
  workers, 788 s wall): 0 mismatches, incomplete coverage only
  GenerateRandomMap (338/415, as before).

### 2026-11-23 (46): renames (parallel worktree)

- **Functions named after old guesses renamed** (TODO "Readability pass"
  and "Typed access leftovers"; each correction checked in the asm first):
  `FindNearbySettlerType29` 0x50cdb0 -> `CGameData::FindNearbyOwnCatapult`
  and `IsFreeOfSettlerType29Nearby` 0x5199e0 -> `IsFreeOfCatapultsNearby`
  (both compare the settler type with 0x29 = catapult; the first also the
  owner), `UnblockType12BuildingTiles` 0x4dfa60 -> `UnblockCastleTiles`
  (`cmp byte [+2], 12h` = BuildingType::Castle), `SetTerrain16Patch`
  0x51ba00 -> `MakeFieldTile` (terrain 0x16 = field; only callers the
  farmer/rice farmer/winegrower jobs 0x91/0xe6/0xf7), `IsFreeCastleSite`
  0x508420 -> `IsFreeSmallTowerSite` (`push 0Fh` to CheckBuildingSite).
- **GfxData -> CGraphicsData:** 0x5faaa0 `GfxData::FrameOffset` ->
  `CGraphicsData::VariantFrameAddress` (returns offset + the group's mapped
  view, an address), 0x5fad20 `SpriteWord` -> `FrameCount` (all callers use
  the word as a frame count: count - 1 or modulo), 0x5faaf0
  `AnimationPointer` and 0x5fac70 `FramePointer` keep their method names
  (code names lose the `_5faaf0`/`_5fac70` suffixes). 0x5fc540
  `GfxData::SetDword` is not a CGraphicsData method (its +0 is the vtable;
  callers construct stack locals and CDrawer's 0x14-byte array entries):
  now `GfxDword::Construct`. The ~60 survey rows `GfxData_sub_*` keep their
  subsystem prefix (no evidence yet that each is a CGraphicsData method).
- **`BuildingWaterBytes` -> `BuildingWorkshopBytes`**, union member
  `Building::water` -> `workshop` (war machine workshops, the large gong
  and the shipyard).
- **Test inputs unchanged:** `SeedName` (difftest.cpp) and `seed_name`
  (emutest/run.py, table `RENAMED_FUNCTIONS`, now also part of
  changed.py's harness fingerprint) map the new names back to the old ones.
  Because `seed_name` changed, the emulator harness fingerprint changed:
  the next `--changed` run selects all specs (a full run is due at the
  round end anyway). Run here: the 10 renamed specs (0 mismatches, full
  coverage) and `--self-test`.
- **Behaviour unchanged:** the release s3re.dll disassembly, compared per
  symbol with addresses normalized, differs only in `__LINE__` immediates
  of moved test lines, in SeedName and in symbol-boundary artefacts.
  The whole in-process suite passes (548 of 548);
  `inventory.py check` passes; `whole_game.py fix-names` updated 97 rows.
### 2026-11-23 (46): ExecuteCommands (parallel worktree)

- **Analysis of CLogicThread::ExecuteCommands 0x535990** (24 KB, one
  function): plan in `re/execute_commands.md`: the wait/pop loop, the
  message types (`NetMessage`: 1 command, 2 step grant, 3/4/5/6/8/0x22
  network and UI messages) and all 38 command ids with handler address,
  payload, callees and how often the recordings contain them (`CommandId`
  in `game/enums.h`, evidence in `re/enums.md`). The recordings contain
  ids 0x01, 0x03, 0x04, 0x05, 0x09, 0x0b, 0x0c, 0x0f, 0x10, 0x11 and 0xfb.
- **Its not-yet-done simulation callees, 8 verified** (new file
  `src/s3re/game/command_helpers.cpp`): RecallSiteCarriers 0x4dee20,
  RecallBuildingCarriers 0x4deec0, RecallCarriersOfOtherSites 0x4df8e0
  (commands 4, 0xf5, 0xf6), ChangePileGood 0x4dfb40 (0x1c, storehouse),
  SetPromotionCost 0x508450 (0x18, soldier promotion), PlaceDockLine
  0x4db710 and OpenDockLineTile 0x4dbab0 (0x14/0x17: the shipyard/harbour
  line, inverse of BlockBuildingLine), ResetAreaConditionCounters 0x51bc20
  (0x11). Evidence: in-process tests with stubbed callees (13 tests, 7
  with a wrong-implementation check) and emulator specs with 0 mismatches
  and full block coverage for all eight.
- **Fields:** Player +0xb4 = promotion cost, +0xb8..+0xc0 soldier levels;
  +0x90 (mana_total) also pays promotions (layout.h comments, structs.md).
- **Not done (too big for this session): ExecuteCommands itself.** It is
  hooked as one unit; the order for the next sessions (frame, simple
  commands, larger ones, MoveUnits, multiplayer/UI) and the test plan
  (fake queues, logicthread specs) are in `re/execute_commands.md` and
  TODO.md.

### 2026-11-23 (46): spells package S1 (parallel worktree)

- **The land spells of Volker\GodlyEvents.cpp, 8 functions verified**
  (new file `src/s3re/game/spells_land.cpp`): SpellTransformLand 0x548340
  (spells 0..3), TransformTerrainAround 0x548380 (also UpdateEnvironment's
  burning tree, kind 32), SpreadTerrainTransform 0x548760,
  IsTransformableTerrain 0x548a10, NextTransformTerrain 0x548bb0,
  CanTerrainsBorder 0x548d50, SpellCreateStones 0x548fb0 (spell 4),
  SpellTreeCurse 0x5492a0 (spell 30). 0x61ff50 is the CRT's `_chkstk`
  (renamed in the inventory; nothing to reproduce, ours gets the
  compiler's). Spells 0..3 transform terrain along chains (probably 0 dry
  swamp, 1 melt snow, 2 grass to desert, 3 green the desert; re/enums.md);
  the transform works on a 32 x 32 `TerrainGrid` on the stack
  (re/structs.md) and uses the world's tile ring as the fill queue.
- **Evidence:** in-process tests for all 8 (exhaustive for the three
  table functions; the original side runs its helpers as original code
  through `ScopedJump`s; UnblockTile/WearPath/BlockTile recorded by
  stubs; the CRT's rand() 0x61f802 replaced by a fixed sequence during
  the tests; NextTransformTerrain's assertion ("HILFE", lines 588/598,
  reachable on random grids) caught with SEH on both sides; 4
  wrong-implementation tests) and emulator specs with full coverage (0
  mismatches; exempt: SpreadTerrainTransform's ring-index wraps, dead).
  The emulator probes rand() (its per-thread data needs TlsGetValue).
  Spell specs and `Terrain` specs rerun on the final Release build: 0
  mismatches.
- **Tables:** `g_spellAreaSizes` (0x65a1f0) was index 6 of the per-spell
  ring counts: now `g_spellRingCounts` (0x65a1d8, by spell; 32 = burning
  tree 7) and `g_spellGridSides` (0x65a25c); spells.cpp uses the spell
  number instead of an area index.
- **Not run:** `run.py --changed` selects 187 specs here because the main
  checkout's pass records have no Release-build passes yet (the full suite
  was running); I ran the spell and terrain specs only. No whole-game
  check (no recorded game casts spells).
- **Open:** the spell names of 0..4 are guesses from the terrain chains;
  a recording with spells would give whole-game evidence.
### 2026-11-23 (46): spells package S2 (parallel worktree)

- **Spells 10..29 of Volker\GodlyEvents.cpp replaced and verified** (11
  functions, new files `game/spell_units.cpp` and `game/spell_goods.cpp`):
  0x54AF60 IsSpellTarget, 0x54B000 ReleaseSpellTarget (helpers),
  0x549F40 SpellMarkSoldiers (10, 12, 16, 17, 24, 25), 0x54A370
  SpellConvertSettlers (11), 0x54A7C0 SpellTeleportEnemies (13), 0x54A540
  SpellGatherUnits (14), 0x54A1E0 SpellDisarmBowmen (15), 0x549BD0
  SpellConvertGoods (18..20, 27), 0x5499B0 SpellGodlyGoods (21..23, 26),
  0x54AA40 SpellGoodsBan (28), 0x54ACD0 SpellGoodsSummon (29).
  ExecuteSpell already calls every handler through its address, so it
  needed no change.
- **Evidence:** in-process differential tests (15, incl. 4 wrong-
  implementation probes) on random worlds with settlers/piles/players;
  StealGoodFromPile and DropGoodNear stubbed, the CRT rand seeded with
  srand (0x61F7F5) before each run; map-effect padding (stack leftovers of
  the make functions) cleared before comparing. Emulator specs for all 11
  with full block coverage (exempt as dead: 0x54A00A, MarkSoldiers'
  default case, never passed by ExecuteSpell; 0x549A5C, a signed fix-up of
  Random() & 0xffff; 0x549ABE, an amount cap unreachable with the image's
  table); rand (0x61F802) is a callee probe (TLS state), also returning
  negative values to cover the signed-modulo fix-ups; a race > 3 runs the
  assert's throw path in both. No whole-game evidence (no recording casts
  spells).
- **Findings:** 0x5499B0 has no x87 code (the TODO's note was wrong); its
  and ConvertGoods' effect delays/scatter come from the C runtime's
  rand(), not CGameData::Random, so they don't touch the simulation RNG.
  **SpellConvertGoods hangs the original** when an area tile is off the
  map (0x549CD2 skips the loop increment): casting it within ~8 tiles of
  the edge loops forever; reproduced as is. Spells 13/28 take a settler as
  ExecuteSpell's a4 and work around it; 14/29 move units/goods to it.
  Spell 15 turns enemy bowmen (8, 30, 33) into type 40 (pioneers). Player
  +0x134 is a campaign-67 counter of converted Amazons. Settler flag bits
  moved to layout.h (`kSettler*`, soldier.cpp aliases them); new tables
  (g_spellArea 0x65A1D8 per spell, g_spellMaxObjects 0x65A2E0, godly and
  convert tables) and texts.
- **Open:** meaning of settler flags 0x80 (spell 24) and 0x10 for
  soldiers (spell 25); better names for Spell10..17/24/25 in enums.h (left
  as placeholders, comments updated); the spells still need a recording
  that casts them.
### 2026-11-23 (46): game-end check (parallel worktree)

- **0x511c50 is CLogicThread::CheckGameEnd** (was Logic_sub_511c50; the
  "EventGodlyGoods" string is a neighbour's). Every 50 ticks while
  g_gameOutcome is -1 (stamp at CLogicThread +0x24c): new game objectives
  whose time is up -> world +0x2d250 = 1 and the outcome from
  CGameData::DecideNgoOutcome (0x4ffc80); else a jump table over
  g_campaignMission (100 entries at 0x514424, data after the code):
  mission 0 (no campaign) and 14 others use the map's victory conditions
  (CLogicThread::CheckVictoryConditions 0x5145c0), the rest have
  hard-coded goals per campaign mission (defeat players, hold places,
  towers/temples/gongs near places, collect gold/liquor/fish/iron,
  soldiers near a place, ...). Some missions also act: 34/58 open an
  allied marketplace's trade route, 51 gives player 1 mana and summons a
  mage with two effect records, 67/68 keep state in player +0x134, 68/69
  set g_worldUpdateDisabled when won. g_gameOutcome: 1 won, 0 lost, 2 NGO
  draw, -1 undecided (Step sends command 0xfd / 0xfc). One unit, split into
  a function per mission in src/s3re/game/game_end_check.cpp.
- **Callees:** CLogicThread::IsBuildingNear (0x514bf0),
  CLogicThread::SumGoodsNear (0x514cc0), CLogicThread::CheckVictoryConditions
  (0x5145c0, ictory_conditions.cpp), CGameData::DecideNgoOutcome
  (0x4ffc80) and CGameData::PlayerOfColour (0x4ffe00, quirk: a match only at
  player 19 gives 0; both objectives.cpp). Renamed
  CountBuildingsOfTypes15To18 -> CountMilitaryBuildings and
  SumAreaGoods10PerPlayer -> SumGoldPerPlayer (whole_game fix-names).
- **Fields:** layout::VictoryConditions (world +0x15394b1: destroy
  players / buildings, hold places, protect players N minutes, collect
  goods), player +0x12c soldiers_lost / +0x130 civilians_lost / +0x134
  mission_state (were unk12c[3]), CLogicThread +0x24c
  last_game_end_check, table g_table658ee4 (globals.csv). structs.md,
  world_layout.md updated.
- **Evidence:** in-process tests for all seven (CheckGameEnd: 6,000 cases
  over missions 0..100 on a whole world with sanitized tables, globals
  saved/restored, plus a wrong-implementation test); emulator specs with
  0 mismatches and full block coverage for all seven (CheckGameEnd: 512
  blocks, 10,000 cases (case_scale 5, half on the 24 missions with rare goals), cover_until 0x514424, presets with goal /
  army / peace scenarios). Not yet in a whole-game check (mission 0 runs
  every 50 ticks in every game: the round-end checks will count it).
- **Open:** the meaning of g_table658ee4 and of the effect records mission
  51 creates; the original writes CountMilitaryBuildings / SumGoldPerPlayer
  results for owners >= 20 into its own stack frame (ours uses 256-entry
  buffers; real games have owners < 20).

### 2026-11-23 (45): faster verification tooling

- **`run.py --changed` selects by compiled code** (`changed.py`
  `CodeFingerprints`, `select_by_code`): per spec a fingerprint of our
  replacement's code in s3re.dll plus everything of ours it reaches
  (relocated addresses and call targets normalized to symbol names), its
  specs.py entry and the harness; passes go to the main checkout's
  `build/emutest_passes.json`, shared by worktrees. Measured: a new enum
  in enums.h selects 0 specs (header-based: everything that includes
  it); a changed `CGameData_Random` selects 26 (Random and its callers);
  readability commit 571aab8 15 specs (header-based 92), fb7e93c 41
  (82). The header-based selection stays as `--since REF` /
  `--by-headers`.
- **Quick mode** (default of `--changed`): stop a spec at full coverage
  after 25 % of its cases, 60 s budget per spec, no splitting;
  `Spec.quick_cases` (GenerateRandomMap: 1 case). `--full` runs all.
  First quick run of all 556 specs (12 workers): 227 s wall, 0
  mismatches; 9 specs hit the budget before full coverage and stay
  selected until a `--full` run passes (DrawWorkAreaOverlay,
  CheckBuildingSite, RecalculateTerritory, FollowRightWall, PlanLine,
  FindPath, UpdateSoldier, UpdateEconomy, UpdateSettlers).
- **Worker count from the machine:** free logical cores (measured) minus
  2, capped by free memory with 400 MB per worker plus `Spec.memory_mb`
  extras (UpdateSoldier 1,600).
- **Optimized build for the emulator:** non-Debug configurations link
  with /OPT:NOICF /OPT:NOREF, so `run.py --build Release` finds every
  replacement; Pathing_FindPath 100 cases: Debug 100 s, Release 19 s.
  Release `--full` suite (556 specs, 12 workers): 0 mismatches, only
  GenerateRandomMap incomplete (338/415, as in Debug), 1,422 s wall
  (GenerateRandomMap 10 cases 173 s; Debug's took ~1,036 s); a worker
  peaked at 2.6 GB.
- Not done: splitting enums.h (TODO.md); the full Debug `--full` suite
  wasn't rerun.

### 2026-11-22 (45): UpdateSettlers

- **`CGameData::UpdateSettlers` 0x4e9670 verified and hooked
  (`S3RE_HOOK`)**, as one unit: `update_settlers.cpp` (loop over settlers
  1..high water, counter countdown, waiting soldiers, dispatch by job via
  the handler's code range), `settler_jobs.h`, six handler files
  `settler_jobs_{units,building,metal,food,drinks,special}.cpp` (by code
  range of the original's handlers) and `settler_jobs_test.h` (shared
  harness: random settlers of one family, callees stubbed, settlers,
  buildings, piles, areas, players and call lists compared per case).
  Built by six parallel family forks, then six coverage forks.
- **Evidence:** 16 in-process tests (MatchesOriginal per family and the
  loop, 4,000 cases each, plus 10 mutation tests); `--test` 510/510.
  Emulator spec `CGameData_UpdateSettlers` (per-family presets, 60
  probed callees, probe effects such as ClearSettlerJob ending the job):
  24,000 cases (new `Spec.case_scale = 12`: one family per case, two
  12,000-case runs each left 5..7 rare blocks uncovered), 0 mismatches,
  2,236/2,236 blocks, exempt 0x4f3c25 (dead) and 0x4f922f/0x4f9263
  ("Digger trouble": DebugLog + a deliberate endless loop; ours sleeps).
  Full suite (all 556 specs, CMake and run.py changed): 0 mismatches,
  only GenerateRandomMap incomplete (known); self-test 21/21. Whole game,
  all identical to the original, UpdateSettlers called every step:
  replays scripted-seed127 and fun8-seed2024-input31 (3,000 ticks),
  slots 1..3 (2,000 ticks), random map 448,3 (2,000 ticks); call counts
  recorded. After merging readability groups 2, 3 and 5: build clean,
  `--test` 510/510, `--changed` (154 and 103 specs) 0 mismatches.
- **Known differences (unrealistic data only):** ship steering with an
  offset-table sector outside 0..5 (the original writes into a stack
  array indexed by it, ours skips); job 331 (ship loading) for races > 3
  reads a frame-slot leftover. Unbounded searches kept as in the original
  (jobs 0x37, 0xac, fisher 0xb3); the drinks job 0xf7 falls into code in
  the food range (copied).
- **Corrections to re/update_settlers.md:** only the walking handler sets
  the again flag; the writes at 0x4f23e6, 0x4f5afa and 0x4f2e00 are
  frame-slot scratch writes. Handlers use frame slots 0x14/0x20/0x30 and
  low bytes of 0x44/0x58/0x5c as scratch; no value leaks between settlers
  except the job 331 case above.
- **Field facts** in re/structs.md (Player +0xb8..+0xc0 soldier levels,
  +0x12c/+0x130 deaths; workshop/shipyard bytes +0x19/+0x1f/+0x20; pile
  +0xa of building piles; field objects). Globals: 0x7dfd6c = the site
  the UI shows; 0x659654 = ship cargo slots per race; dword
  0x7acfd0 + owner * 0x44 counts job 0x12 settlers.
- **Job names** proposed by the forks are in TODO.md (the readability
  rollout still changes enums.h); also there: the jobs only tests reach,
  to check against the user's full-game recording.

### 2026-11-22 (45): readability rollout

Groups 1..5 converted to `docs/coding_style.md` and pushed one commit per
group (groups 1..3 by helpers in worktrees ro-g1..g3, integrated and
re-verified here; groups 4 and 5 here):
1 settlers (miner_jobs, settler_queries/records/spawn, settlers, soldier),
2 buildings (building_crush/done/flags/goods/sites/tiles), 3 piles/areas
(area_piles, counting, economy, economy_helpers, goods_piles,
pile_goods_moves), 4 map (territory, area_split, flood_fills, fog_of_war,
map_generation/neighbourhood/regions/terrain, terrain_updates), 5
environment, spells, spell_effects, godly_events, map_effect_spawns.
- New enums: `Spell` (32 spells, names from ExecuteSpell's handlers and
  DebugLog texts, race lists from 0x658d64), `PileKind` (Pile::art) with
  `KindOf`; 20 miner job names (MinerEat/Dig/FoundNothing/Found per mine;
  the old `JobNN` names stay as aliases until UpdateSettlers' files use
  the new ones).
- Corrections (re/enums.md): settler type 0x29 = catapult (the
  "SettlerType29" functions), type 42 = the parts of a seven-tile unit,
  type 37 = a military building's guard (job 173); soldier class 3 =
  pikemen; player lists +0x6e/+0x76 = idle donkeys / trade ships; the
  seven extra tiles belong to the war machine workshops and the gong;
  UnblockType12BuildingTiles works on castles; terrain 0x16 is a field;
  IsFreeCastleSite / IsGoodStartPosition check the small tower (15).
- Evidence per group: build without warnings, full --test (490..494),
  emulator --changed 0 mismatches (only GenerateRandomMap's known
  coverage gap), inventory check, one whole-game check each (replay
  fun8-seed2024-input31 3000 ticks for 4, 3, 1; "slot 1.sav" 2000 ticks for
  5, 2): all identical to the original.
- The three "silent stops" of helper --test runs (after 205, 249, 258
  tests) were S3.EXE processes this session killed by mistake at its start;
  concurrent --test runs share no files or named objects.

### 2026-11-22 (45): text recordings v4 (parallel worktree)

User decision: recordings are committed to the repository, as text. The
user plays a multi-hour game tonight with `tools/play_game.py`, written
directly in the new format.

- **Format version 4** (`src/common/recording_format.h`, also
  docs/recording_a_game.md): line 1 `s3re-recording 4`; header lines
  `seed`, `settings`, `map` (required), `setup flags=.. size=..
  symmetry=.. field0c=.. map-seed=.. goods=.. race=.. computers=..`
  (optional: absent = not checked, as in v2); then one line per command:
  `STEP HEX8 HEX8 ...  # cmd XX` (step = 0x20 messages before it; the
  message bytes in memory order, 4 per group, uninitialized bytes 9..11
  kept). `#` comments anywhere, CRLF accepted, unknown keys rejected.
  Extension `.s3rec`.
- **DLL:** the recorder writes v4 and flushes every line; one parser
  (`recording::ParseRecording`, header-only, shared with the launcher)
  reads v1-v3 binary and v4 text. Exit-3 checks unchanged (setup compared
  when the file has one). In-process tests `RecordingFormat_*` (4).
  Original-mode tooling version 4.
- **Tools:** `command_log.py convert IN OUT` (binary -> v4, v4 -> normal
  form, verified by reading back), `list`/`drop`/`upgrade` on all versions
  (upgrade writes v4); `tools/test_command_log.py` (normal form of every
  committed recording, binary -> text round trip with `--binary DIR`,
  random round trips, CRLF, rejection cases). `check_replay.py
  --recording NAME` takes a name in `recordings/`; `play_game.py` writes
  `recordings/NAME.s3rec` (+ gitignored `.s3rec.tsv`, `.log`);
  `trace_cache.py` keys a recording by the hash of its normal form (binary
  and converted file share an entry; old entries invalidated once).
  Whole-game sources are now `replay:<stem>` (`replay:scripted-seed127`;
  `whole_game.load` maps old `NAME.bin` labels).
- **`recordings/`** (README with provenance): scripted-seed127,
  fun8-seed2024-input31 (converted from the main checkout's .bin),
  random768-seed4321-input7 (session 44's random-map test).
- **Evidence:** `check_replay.py --recording NAME --against-original`
  on the v4 files: scripted-seed127 (3,000 ticks), fun8-seed2024-input31
  (3,000) and random768-seed4321-input7 (1,500) all REPLAY OK (original
  reran: tooling version bump), and the original's v4 replay trace equals
  each recording's stored binary-era `.tsv`. `test_command_log.py --binary
  <main checkout recordings>`: binary -> v4 -> parsed identical, committed
  files = conversion. Fresh game with the new writer (`play_game.py --size
  384 --seed 777 --exit-after-ticks 600`): the DLL's file is byte-identical
  to `command_log.py convert`'s normal form; replay vs recorded trace
  identical, mutation diverges, replay vs original identical. A file with
  `settings 0` stops the game with exit 3; a bad hex group is refused by
  the launcher. `s3re_launcher --test`: 494/494; inventory check 0 errors.

### 2026-11-22 (45): play-and-record tool (parallel worktree)

For the user's whole-game recording (late-game code paths).

- **Game setup analysed** (`re/game_setup.md`): `GameSettings::NewGame`
  0x431ab0's 13 arguments (players / computers per party as Watcom int
  vectors, start goods arg 9 -> +0x74 = 1 low / 2 medium (0 too) / 3 high,
  read by the town placement 0x506cf0; NGO goods objective args 12/13;
  Amazons arg 11). Player records via `GamePlayerSetup::Set` 0x49f120
  (was Net_sub_49f120): type 0 human / 2 computer, race 0xff = random
  (drawn by OnStart). **No computer-player difficulty exists** (no field,
  `CComputerPlayer` 0x550900 takes world, queue, player, first). The map
  dialog's second random-map value (field0c) is read by nobody but the
  network/info screen, so landscape resources can't be chosen. F12 =
  the single-player fast-forward (ProcessEvents jump table 0x534cbc,
  `g_stepCountdown` += 882; a UI event, not a command). Single-player
  saving is in ProcessEvents (0x50ac40), not a command; sets only UI
  fields.
- **Launcher:** `--random-map` now takes `--goods low|medium|high`,
  `--computers N` (N+1 one-player parties, you in party 0; rewrites the
  party vectors, growing their buffers with the game's new/delete) and
  `--race R` (pass-through on 0x49f120 during that NewGame call), picks a
  random seed when none is given, and combines with `--record-commands`.
- **Recording format version 3** (`S3RECMD3`): v2 + a length-prefixed game
  setup block (random map size/symmetry/field0c/map seed, goods, race,
  computers). `--replay-commands` restarts the same game; the DLL checks
  the setup. v1/v2 still read (scripted-seed127.bin replayed identical).
  `command_log.py list` shows the setup; `check_replay.py` takes
  `--random-map/--goods/--computers/--race` for new recordings. The
  recorder logs a warning when F12 is used. Original-mode tooling
  version 3.
- **`tools/play_game.py`**: one command for the user (768 map, 2
  computers, high goods, random seed, `--original`, normal speed, trace
  on, game lock held), writes `recordings/NAME.bin` + `.bin.tsv` + `.log`.
  Guide: `docs/recording_a_game.md` (README and CLAUDE.md point to it).
- **Evidence:** `check_replay.py --random-map 768,0 --goods high
  --computers 2 --race roman --seed 4321 --synthetic-input 7 --ticks 1500`:
  replay identical, mutation differs, REPLAY OK; log shows 3 players (0
  human race 0, 1 and 2 computers in parties 1 and 2), towns placed for
  all three. Same recording `--against-original`: identical (214
  replacements called). `play_game.py --size 640 --race amazon
  --exit-after-ticks 600` (original code): recording v3, replay with our
  code vs the recorded trace identical.

### 2026-11-22 (45): readability pilot: enums.h (parallel worktree)

- **Style guide** `docs/coding_style.md` (the user's decisions) committed,
  with a pointer in CLAUDE.md (code layout and workflow step 2), and
  extended by the pilot: enum vs constexpr rules, placeholder names,
  "never narrow a wider value into an enum", typed fields, a before/after
  example and the lessons below.
- **`src/s3re/game/enums.h`**: `Race` (int32, 4), `SettlerType` (48, 3
  placeholders), `SettlerClass` (14 values of the class table), `BuildingType`
  (57, all named), `Good` (36 + Empty 255, 1 placeholder), `SettlerJob`
  (405 values 0..0x194, 40 named, 365 placeholders `JobNNN` with hex value,
  walking/no-op and handler address in the comment), terrain classes, the
  direction count, and `Value(e)`. Evidence and confidence per value in
  **`re/enums.md`**. The numbering agrees with the public jsettlers lists
  (hints only); every building's worker and input goods in UpdateEconomy,
  the class/health tables and the temples' drinks confirm it.
- **Corrections found by naming:** 0x21 is the harbour and 0x22 the
  marketplace (were "market-like"/"port-like" the other way round); the
  "water buildings" 0x1f/0x2f/0x30/0x32 are the catapult, ballista and
  cannon workshops and the large gong; 0xc/0xd are the tool and weapon
  smiths, 0x13 the barracks. `BuildingTypeAllowedForRace` does not fit the
  numbering (TODO.md).
- **Typed fields: accessors for now** (`game/typed_fields.h`: `JobOf`,
  `SetJob`, `TypeOf`, `GoodOf`, `RaceOf`, `ClassOf`), because changing the
  field types would touch ~30 files at once and every layout.h change
  selects all emulator specs. The field types change once all users are
  converted (TODO.md).
- **Pilot files converted** (behaviour unchanged): `settler_idle.cpp`
  (ResetSettlerToIdle: helpers per block, all job/type comparisons named),
  `update_economy.cpp` (all building types, workers, goods and consumer
  slots named; helpers for sites, soldiers, smiths, barracks, workshops,
  distribution), `settler_walk.cpp` (WalkSettler: job switch, walk
  states, ship decision split out, FindPath result constants
  `kPathWait`/`kPathSwap`/`kPathNoWay` in pathing.h). Tests converted too,
  with unchanged values and random draws.
- Evidence: build without warnings; `--test` 490/490; `inventory.py check`
  clean; emulator `--changed` (42 specs) 0 mismatches, full coverage except
  GenerateRandomMap (known) and WalkSettler in the parallel run (348/428,
  24 invalid: the stale translated-block cache fixed in the entry below,
  not our code); WalkSettler alone with its 4,000 cases: 428/428, 0
  invalid, 0 mismatches. Whole game: `check_replay.py --recording
  fun8-seed2024-input31.bin --against-original --ticks 3000` identical
  (226 of 554 replacements called).
- **Next:** the remaining files in parallel batches by file group (one
  worktree each; a batch that changes a shared header such as layout.h
  or enums.h goes last or alone): (1) settlers: settler_records,
  settler_queries, settler_spawn, soldier, miner_jobs, settlers.cpp;
  (2) buildings: building_done, building_crush, building_goods,
  building_sites, building_tiles, building_flags; (3) piles and areas:
  area_piles, pile_goods_moves, goods_piles, economy, economy_helpers,
  counting; (4) map: territory, area_split, map_*.cpp, flood fills,
  fog_of_war, terrain_updates; (5) environment and spells: environment,
  spells, spell_effects, godly_events, map_effect_*; (6) pathing.cpp alone
  (2,247 lines). Then UI/framework/AI files, and last the typed field
  types in layout.h.

### 2026-11-22 (45): emulator: split parts exact

- The WalkSettler result of the parallel suite (1976 cases, 24 invalid,
  348/428) was not caused by the case split (whole vs parts 0..1000/
  1000..2000 run alone: identical outcomes call by call) but by worker
  history: Unicorn's translated-block cache doesn't notice Python's
  mem_write. WalkSettler's Spec.globals write a stub over FindPath
  (0x4a1ee0); if Pathing_FindPath ran earlier in the same worker, the
  cached real FindPath ran instead of the stub (reproduced: FindPath 20
  cases, then WalkSettler 200 cases: 2 invalid, 295 blocks; fixed: 0,
  354 as alone).
- Fix (emu.py): `reset` flushes the cache; `write_image` (used for
  Spec.globals) and `guest_write`/undo of code bytes drop the stale
  blocks (`ctl_remove_cache`, only for executable sections);
  `set_callees` flushes (code hooks need retranslation); every call
  starts with an empty x87 stack (FPSW 0, FPTAG 0xFFFF) and EFLAGS 0x202.
- Regression check in `--self-test`: WalkSettler (each part after a
  Pathing_FindPath case) and Pathing_WalkLine, whole in a fresh emulator
  vs 3 parts: identical (the old harness reports 297 cases, 3 invalid,
  313 vs 386 blocks). Self-test 21/21.
- Full suite `--jobs 6`, before and after: identical output (555 specs,
  0 mismatches, only GenerateRandomMap incomplete as known; the "before"
  run's schedule didn't hit the bug this time). After: 1532 s wall time.

### 2026-11-22 (45): rename GameWorld -> CGameData

- The world class `GameWorld` is now `CGameData`, its RTTI name, everywhere:
  C++ types and hook/replacement names (`CGameData_X`, `Original_CGameData_X`),
  test names, emulator specs, inventory names (`CGameData::X`; a pure class
  rename, so no "Was" notes), re/*.csv and re/*.md, CLAUDE.md, TODO.md and
  the LOGBOOK above the session log (older session entries keep the old
  name). 7,786 occurrences in 97 files.
- `GameWorld::Create` 0x5166d0 is now `CGameData::GenerateRandomMap` (the
  random map generator, "Erstelle Zufallswelt"; "Was" note in the
  inventory): hook, tests, spec, docs, and the whole-game source
  "random:448,3 seed 1234 skip CGameData_GenerateRandomMap". Both TODO
  items removed.
- Test inputs are seeded from the test/spec name, so the new names gave new
  inputs, and `CGameData_ReleaseSiteWorkers_MatchesOriginal` crashed inside
  the original (TODO.md, "In-process tests that crash on other inputs").
  `SeedName` (difftest.cpp) and `seed_name` (emutest/run.py) now hash the
  old name, so every test and spec runs on exactly the inputs it was
  verified with.
- No S3RE_ORIGINAL_TOOLING_VERSION bump: hook names are not part of the
  trace-cache key (S3.EXE/input hashes, launcher arguments, trace and
  tooling versions) and the trace hashes no names; the original-mode code
  (determinism.cpp) only changed type names.
- Evidence: build without warnings; `--test` 490/490; `inventory.py check`
  clean; emulator `--self-test` 21/21, sample specs CGameData_Random*,
  Pathing_*, CGameData_WalkSettler (428/428), CGameData_UpdateEconomy
  (863/863) 0 mismatches; all 555 spec names resolve in s3re.map;
  `--test GenerateRandomMap` 4/4. Whole game: `check_save.py "slot 1.sav"
  --ticks 2000 --against-original` identical, 215 of 554 replacements
  called, counts logged under the new names (0 rows added, 474 updated in
  re/whole_game_calls.csv, i.e. every name matched a renamed row).
- Note for the next full emulator run: `build/emutest_times.json` and
  `build/emutest_last_full.json` are keyed by spec name, so the old entries
  no longer match until the next full run rewrites them.

### 2026-11-22 (45): struct pass S2: classes (parallel worktree)

- Object `RawAt`s 21 -> 0 (two test-only uses in string_members.cpp
  marked `raw-ok`); data-address uses 255 -> 250 (globals are package S1).
- `CGraphicsData` (was `GfxData`, RTTI name, Dirk\graphicsdata.cpp):
  full 0xc44 layout from its constructor 0x5f67c0 / Close 0x5fa690 (11
  per-group arrays of 70, file mappings, views) and typed frame / offset /
  sprite tables, in game/gfx_layout.h. The five test copies
  (GfxDataFields, GfxGroupTable, FakeGfx, AnyGfx, GfxFields) became one
  `test::FakeGraphics` (test/fake_graphics.h).
- UI structs renamed to their RTTI classes and completed with own vtable,
  vbptr and vtordisp (CScreenElement, CStaticText, CScreenGroup 0x80,
  CScreen 0x98, CControl 0x3c); `Menus::CDrawThread` moved to
  game/menus_layout.h with its CScreen base (+0x54) and virtual base
  (+0x150). CLandscapeSurface completed (0xa8; +0x90 CGraphicsData,
  +0xa0 colour table, now also used by Landscape_FindOrAddColour).
  GameSettings (g_gameSettings) layout header; LobbyIdObject,
  AiTaggedRecord, ComObject; DDBLTFX from <ddraw.h>; per-function structs
  for the string_members.cpp classes. Field knowledge in re/structs.md
  ("Classes outside the world"); what is left in TODO.md (typed access
  leftovers).
- Evidence: build; `s3re_launcher --test` 490/490; emulator `--changed`
  367 specs, 0 mismatches (incomplete coverage only the known
  GameWorld_Create and UpdateEconomy 0x4e26d7), plus the landscape, UI
  and surface specs after the last edits; check_save "slot 1.sav" 2,000
  ticks against the original: identical; inventory check clean.
- savegame_start.cpp (original-mode tooling) only changed a type name;
  the compiled code is the same, so the tooling version was not bumped.

### 2026-11-22 (45): struct pass S3: world records (parallel worktree)

- `layout.h` world records: 52 -> 28 `unk` fields (24 named with evidence,
  each cited in re/structs.md / re/world_layout.md). Renames only, no
  behaviour change.
- Settler: unions for the multi-use bytes: +0x8 `direction` /
  `animation`, +0x15 `slot` / `arrows` / `passengers`, +0x17
  `second_unit` / `food` / `cargo_amounts01`, +0x18 `tool_type` /
  `cargo_amounts23`, +0x1a `good` / `walk_state`; +0x16 `frame`, +0x19
  `step_time`, +0x1c `saved_animation`, +0x3c `ship_walk`.
  RestoreSettlerDirection 0x50e380 -> **RestoreSettlerAnimation**.
- Building: +0x8 `worker` / `garrison`, +0x16/+0x17 `digger_slots` /
  `builder_slots`, +0x22 `levelling_slot` / `guard` / `dock_direction`,
  +0x38 `hit_points`; bytes +0x19..+0x20 (incl. the old `state` and
  `extra_tiles`) are a union of per-kind views (`site`, `production`,
  `military`, `water`, `trading`, `temple`, `residence`, `recruiting`,
  raw `kind_bytes`); table in re/structs.md. update_economy.cpp's Byte19..
  accessors are gone.
- Player: `presence_index` -> `team`, +0x84 `site_stamp`, +0x90
  `mana_total`, +0x124/+0x128 `map_revealed` / `map_revealed_tick`
  (Step ends the reveal after 15 s). Trade: +0x1 `mode`, +0x12
  `ordered[36]`. MapEffect: +0x3a/+0x3c `source_kind` / `source_id`,
  table +0x668ac `expire_cursor`. World: +0x2d24c `end_warning_minutes`
  ("Spiel endet in %u min"), +0x2d274 `random_map_symmetry`, +0x2d2d8
  `command_attempts`, `new_game_objective` split into
  `objectives_enabled` + `objectives[7]`, `recent_positions` ->
  `pile_claims` (`PileClaim {pile, settler}`), AddToRecentPositions ->
  **AddPileClaim**, `g_recentPositionsCursor` -> `g_pileClaimsCursor`.
- Emulator spec GameWorld_UpdateEconomy: recruiting buildings 0x13 get
  small recruit counters and non-zero area counters for 3 of 4 x
  positions (derived from drawn values, the random stream is unchanged),
  so block 0x4e26d7 is covered within 2,000 cases.
- TODO.md: the naming items done are removed; the remaining unk fields
  are listed in one new item.
- Checks: build; `--test` 490/490; emulator `--changed` (357 specs);
  check_replay scripted-seed127.bin 3,000 ticks against the original.

### 2026-11-22 (45): struct pass S1: typed globals (parallel worktree)

- Every S3.EXE data address our code used (255 uses of 190 addresses in
  ~55 files, plus ~45 vtable/vbtable/throw-info constants) is now one
  typed declaration: `game/globals.h` (variables, incl. records
  `PlayerTally`, `GameConfig`, `PixelFormat` and the
  import slots), `game/tables.h` (constant tables, `NotificationKind`,
  `ShipyardInputs`, `TowerSlotOffset`), `game/texts.h` (DebugLog formats
  and other strings as `GameText`; `GameDebugLog` takes a `GameText`),
  `game/vtables.h`. Mechanism: `GameGlobal<T>` in `game/global_access.h`
  (constexpr, so no dynamic initializer; not copyable, so passing one to
  a variadic or deducing call fails to compile). Duplicates merged
  (settler type classes in 12 files, g_gameTick in 10, building layouts
  in 5); `g_playerCounters7acfe0` folded into `PlayerTally::unk0c`
  (+0x14 named too); `g_pixelChannelShifts` became `g_pixelFormat`.
  `global_address::`/old `GameGlobal()`, `ai::Global`, `AiWorld()`,
  `AgentVectors()` are gone; `RawAtAddress` stays only for computed
  heap addresses (package S2).
- `re/globals.csv`: 33 -> 190 rows (every declared global/table/string;
  vtables are in re/classes.json). `typed_access_lint.py` now rejects
  any data-address literal outside those headers (3 `raw-ok`: section
  bounds in crash_log.cpp/debug_log.cpp). `raw_access_report.py` counts
  every literal; worklist after S1 and S2: 0 data addresses, 0 RawAt.
- Verification: build clean (/W4, no warnings); `s3re_launcher --test`
  490/490; emulator `--changed` (selected all 555 specs, --jobs 3): 0
  mismatches; incomplete coverage GameWorld_Create and UpdateEconomy
  (as before) and WalkSettler 348/428 in the parallel run (1976 valid
  cases of a split run), 428/428 when rerun alone; check_replay
  fun8-seed2024-input31.bin --against-original 3,000 ticks: identical.
  Tooling version not bumped (original-mode code changed only in form).
  After rebasing on S2 (f66fdb7): g_gfxData is a `gfx::CGraphicsData*`,
  `test/fake_graphics.h` uses it, `GameSettings` comes from S2's
  `game_settings_layout.h`; rebuilt, `--test` 490/490, emulator subsets
  of the merged files (AI_, Landscape_, Render_, GfxData, UpdateSoldier,
  MinerJob, Dialog_, CScreenElement, CControl_, Win32_, Lobby_, ...) 0
  mismatches, full coverage; replay check identical again.

### 2026-11-22 (45): round end (WalkSettler, UpdateSoldier, UpdateEconomy, UpdateEnvironment)

- Four parallel agents (entries below): package A WalkSettler, package B
  UpdateSoldier (+ FollowRightWall coverage, layout aliases dropped),
  UpdateEconomy (was UpdatePhase2), package D UpdateEnvironment (21
  functions; 17 spell functions left, TODO.md).
- Round-end checks at 9adc76c: emulator self-test 21/21; full suite 555
  specs, 0 mismatches, incomplete coverage only GameWorld_Create (as
  before) and GameWorld_UpdateEconomy 862/863 (0x4e26d7, a rare branch:
  the full run uses 2,000 cases, the spec's own run 4,000; needs a preset).
  Whole game, all identical to the original: scripted-seed127.bin and
  fun8-seed2024-input31.bin (3,000 ticks), slots 1-3 (2,000 ticks),
  random maps 384,0 and 448,3 (2,000 ticks).
- New: `tools/raw_access_report.py` and its worklist
  `re/typed_access_todo.md` for the struct pass: 21 RawAt uses, 255 uses
  of 190 raw data addresses (23 of them named in re/globals.csv), ~200
  code addresses (calls of original functions, allowed), ~120 local
  structs in .cpp files (some duplicated, e.g. GfxData in 4 files).

### 2026-11-22 (45): UpdateEconomy (was UpdatePhase2), parallel worktree

- **GameWorld::UpdateEconomy 0x4e05e0** (was "UpdatePhase2", ~4,800
  instructions) reimplemented and verified, hooked as one unit in
  `src/s3re/game/update_economy.cpp`: StartEconomyCycle (phase 0),
  MarkMilitaryPresence, UpdateConstructionSite, UpdateFinishedBuilding
  (one switch on the type; helpers Production/RequestInput/CollectOutput
  and UpdateMilitaryBuilding, UpdateTileDropBuilding (0xC/0xD),
  UpdateBuilding13, UpdateResidence, UpdateWaterBuilding, UpdateShipyard,
  UpdateTradeBuilding, UpdateTemple, UpdateOffering), DistributeAreaGoods /
  DistributeGoods (phase 17). Every callee is called through its S3.EXE
  address. Renamed everywhere (inventory, docs, comments; whole_game.py
  fix-names); `re/update_phase2.md` is now `re/update_economy.md` with a
  corrections section (the earlier analysis had a few wrong details).
- **Evidence:** in-process GameWorld_UpdateEconomy_MatchesOriginal (4,000
  cases; list-walking callees as CalleeStubs with argument-derived returns
  and side effects; DebugLogs and the global 0x7acfe0 compared) + mutation
  test; emulator spec 4,000 cases, 0 mismatches, 863/863 blocks with two
  exempt dead blocks (a zero candidate; the 0x80000002 skip of the site
  object-clear list, which no table entry reaches: the original parses that
  list one dword off, from the block list's end marker on, harmless through
  the 32-bit wrap, reproduced). Whole-game, all identical to the original:
  both replays (3,000 ticks), saves slot 1..3 (2,000), random map 384,0
  (2,000); call counts recorded. Per handler type (temporary census log,
  removed again; same code otherwise): reached 2-5 7 9 0xB-0x15 0x17-0x1C
  0x1E 0x1F 0x23 0x27 0x2B 0x33 0x34 0x36 0x37 and sites; tests only: 8
  0x16 0x1D 0x20-0x22 (shipyard, trade) 0x24-0x26 0x28-0x2A 0x2C-0x32 0x35
  0x38 (a late-game recording would cover them).
- **Known differences** (unrealistic data only; header of the .cpp): trade
  buildings' goods table reads stale stack beyond 0x24 entries (ours: 0);
  phase 17's highest rank is stale stack for a first area of race > 3 (the
  original then loops/crashes; tests keep the first area's race 0..3).
- **Harness (emu.py):** Spec.callees entries may give `returns` as a
  function returns(h) and a fourth element effect(machine, ecx, args, h).
  Backward compatible; self-test 21/21 and a few probe specs rerun, the
  full suite was not run (other agents) - include it in the next round end.
- Building fields learned (re/structs.md): +0x08 worker / garrison head,
  +0x0E output pile, +0x16/+0x17 digger/builder slot bits, per-type
  meanings of +0x19..+0x20, +0x18 request-flag uses.
### 2026-11-22 (45): package D: UpdateEnvironment (parallel worktree)

Call tree of GameWorld::UpdateEnvironment 0x4E7810 mapped in
`re/update_environment.md` (39 undone functions at the start, ~7,700
instructions; most of it is Volker\GodlyEvents.cpp, the spells).

- **Batch 1 (10 functions, verified: in-process diff + mutation tests,
  emulator specs with full coverage):** the fog of war
  (fog_of_war.cpp): MarkRevealPointsSight 0x518F20, MarkBuildingSight
  0x519FA0, MarkSettlerSight 0x51A150, UpdateFogSlice 0x519010,
  SeenObjectAt 0x51D5F0; DecayTraffic 0x503980 (environment.cpp);
  MapEffect::IsExpired 0x5440C0 and MapEffects::ExpireSome 0x545D40
  (map_effect_expiry.cpp); PayForSpell 0x54B2B0 (godly_events.cpp);
  SpawnSpellEffects 0x5474E0 (spell_effects.cpp, a table of the effects
  per spell, read off the push sequences with a small symbolic walker).
- **Renames:** Tile +0xD `slice_byte` -> `sight` (fog of war), +0xE
  `original_object` -> `seen_object`, ClearTileByte11Slice ->
  ClearSightSlice, world+0x14D28A8 -> `reveal_points` (RevealPoint).
  draw_flags bits 0..5 are the fog levels (re/structs.md).
- `s3re_launcher --test` filters take several substrings separated by
  `|` now.
- **Batch 2: UpdateEnvironment 0x4E7810 itself, verified** (environment.cpp;
  in-process diff test with recording stubs for the heavy callees, mutation
  test; emulator spec 218/218 blocks with those callees probed). Still
  original callees, called through their addresses: the minimap slice
  0x4FB520, the spell dispatcher 0x5480B0 and 0x548380. Whole game, all
  identical to the original: scripted-seed127.bin (3,000 ticks) and "slot
  1.sav" (2,000 ticks). New names: Player +0x80 `soldier_strength` (UpdateSoldier's
  damage factor), world +0x2D2F4.. landscape cursor/step, +0x110A580/4
  fog/minimap cycles; globals g_fastForwarding 0x7DFD30, g_revealMap
  0x7DFD84, g_strengthDivisor 0x7ACFA4, g_objectAgeStart 0x730EFC.
  Event types 5/6/7 are building/catapult/ship hits ("Gebaeude/Katapult/
  Schiff getroffen"); the landscape pass moves fish to water neighbours.
- **Batch 3: the minimap** (minimap.cpp): UpdateMinimapSlice 0x4FB520 and
  MinimapPixel 0x4FB720 (fog brightness, settlers, borders, footprints,
  owner/terrain colours; two dead blocks exempt). Globals of the minimap
  options in re/globals.csv.
- **Batch 4: spells** (spells.cpp): the dispatcher ExecuteSpell 0x5480B0
  (handlers stubbed/probed) and spells 5 SpellRevealSpot 0x549530, 6
  SpellBurnTrees 0x549650, 7 SpellAddFish 0x549700, 8 SpellHalveResources
  0x5497F0, 9 SpellGrowTrees 0x5498A0, 31 SpellRevealMap 0x5495D0 (area
  sizes from the int32 table 0x65A1F0, which Ghidra had folded into
  constants). The other 17 spell functions (~2,800 instructions) are in
  TODO.md; they stay original code, called by address.
- **Whole game at the end (all identical to the original):**
  scripted-seed127.bin and fun8-seed2024-input31.bin (3,000 ticks), slots
  1..3 (2,000 ticks); call counts recorded (re/whole_game_calls.csv,
  inventory notes). UpdateEnvironment, ExpireSome, UpdateMinimapSlice 3,000
  calls per replay, MinimapPixel ~784k, DecayTraffic 219k, the fog
  functions ~900 each. Never called in any of them: every spell function,
  SpawnSpellEffects, PayForSpell (no game casts spells), and IsExpired in
  the replays. A recording with spells is needed for those.
- Pitfall: a Bash heredoc with `'\0'` in Python wrote a NUL byte into a
  .cpp; check with `grep -c $'\x00'` after scripted edits.

### 2026-11-22 (45): package B: UpdateSoldier

- **GameWorld::UpdateSoldier 0x50e9f0 verified** (was SaveGame_sub_50e9f0;
  src/s3re/game/soldier.cpp, from branch wip/package-b-update-soldier,
  cherry-picked onto main). In-process diff test (4000 cases; tower
  captures left out, RecalculateTerritory needs a consistent world) and
  mutation test pass. Emulator spec: new preset soldier_kill_scenario (40%
  of cases: one enemy in reach that dies: a job-3 worker of a building
  per class, a 0xae soldier in a garrison list of 1..4, a 0xad soldier
  of an empty tower -> capture; tower bowmen in job 0x8c) -> 0 mismatches,
  294/295 blocks, exempt 0x50fde8 (class-2 tower capture: dead, bowmen
  can't attack 0xad/0xae or 0x130 targets). ~10/1500 cases fault in both
  (random ring/area indices, endless random garrison walks): invalid.
- Whole-game, all identical to the original: scripted-seed127.bin (5,739
  UpdateSoldier calls) and fun8-seed2024-input31.bin (30,449), 3,000
  ticks; "slot 1/2/3.sav", 2,000 ticks (395,139 / 271,672 / 205,630).
  Real fights: slot 1 has 499 SpawnArrow calls (only UpdateSoldier calls
  it; counted in one run with `--skip-hooks GameWorld_UpdateSoldier`). No
  tower capture in any check (ClearTileOwner/RecalculateTerritory 0).
- Pathing_FollowRightWall spec back to 116/116: two route_wall presets (a
  straight corridor hit point -> P -> trace point with target P, for the
  "no angle" comparison 0x4a453c; two dead-end corridors of different
  lengths at the hit point, so the left walker comes back first and the
  right one later, "Rightwall, No way" 0x4a44c9).
- layout.h aliases dropped: Building::unk07 -> race, Player::unk0c4[6] ->
  population..surplus_carriers_marked (settler_spawn.cpp, soldier.cpp);
  settler_spawn tests pass.
- Package B is complete (28/28). Left of the round: WalkSettler 0x500860
  (package A).

### 2026-11-22 (45): package A: WalkSettler (parallel worktree)

`GameWorld::WalkSettler` 0x500860 (was Logic_sub_500860, 3,097
instructions) is reimplemented and verified in
`src/s3re/game/settler_walk.cpp`; package A is complete. Behaviour
summary in the file header and the inventory row; new settler field
knowledge (+0x15 arrows/passengers, +0x16 frame, +0x19 step time, +0x1A
soldier state, path cache marks 0xFFFD/0xFFFE, +0x3C ship walk counter)
in re/structs.md.

- **Structure:** frame update; not at the target -> a step (type 0x29
  seven-tile unit, ships with two FindPath runs and temporarily closed
  neighbour areas, everyone else: step / wait / swap / ResetSettlerToIdle);
  at the target -> the job switch (three jump tables), soldiers' states
  (shoot: target search, per-race delay, SpawnProjectile +
  AllocTable36700Record; board a ship), types 0x28/0x16, path cache.
  Every callee is called through its S3.EXE address.
- **Known difference:** race 3 soldiers shooting at a catapult/ship with a
  delay roll above 0x4e20 take building +0x38 of the last building tile
  the search looked at; without one, the original reads an uninitialized
  local (ours: building 0). Tests and spec put a building on the post tile
  for race 3.
- **Tests:** `GameWorld_WalkSettler_MatchesOriginal` (40,000 cases on a
  sanitized full world; FindPath, ResetSettlerToIdle, SpawnProjectile,
  Spawn_544e70, AllocTable36700Record, RemoveSettlerFromLists,
  MoveSettlerToBuildingTileA, SetSettlerAnimation are recording stubs;
  DebugLogs compared) and two mutation tests (shot direction, ship
  counter). `test/callee_stub.h` now takes 1..10 stack arguments (one
  generic stub template). Full in-process suite: 454/454.
- **Emulator spec:** 2,000 cases, 0 mismatches, 428/428 blocks (4 seeds
  checked); 6 dead blocks exempt (the type-0x17 step-time case inlined
  into the type 0x29 and ship paths). FindPath is replaced per case by a
  small stub written over its first bytes through `globals` (logs its
  argument, returns chosen results in call order) -- no harness change;
  7 callees probed.
- **Whole game (all identical to the original, --fast, cached
  references):** scripted-seed127.bin 3,000 ticks: 17,521 calls;
  fun8-seed2024-input31.bin 3,000 ticks: 83,180 calls; "slot 1.sav"
  2,000 ticks: 721,577 calls. SpawnProjectile/AllocTable36700Record were
  never called, so the soldier shooting (and probably ship boarding)
  paths are test-only so far.

### 2026-11-10 (44): round end of the UpdateSettlers parallel round

- Main at ff0bd87 has packages A (25/26), B (27/28), C (22/22). Left:
  WalkSettler 0x500860 (A, not started, plan in A's entry) and
  UpdateSoldier 0x50e9f0 (B, branch `wip/package-b-update-soldier`,
  280/295 blocks).
- Emulator self-test 21/21 (with B's x87 control word 0x27F change in
  emu.py); full suite at 0ff5e0c: 528 specs, 0 mismatches, only
  GameWorld_Create incomplete (as before), 761 s on 8 workers.
  `--changed --since 0ff5e0c` for A batch 3: 28 specs, 0 mismatches, but
  Pathing_FollowRightWall now covers 114/116 (0x4a44c9, 0x4a453c
  uncovered) after A's last route_case preset change; it was complete
  before. To fix next session (TODO.md).
- Whole-game at 0ff5e0c (before A batch 3), all identical to the
  original: scripted-seed127.bin and fun8-seed2024-input31.bin (3,000
  ticks each, 222/224 replacements called), "slot 1.sav" (2,000 ticks, 215
  called; call counts recorded in re/whole_game_calls.csv). The replays'
  call counts were then recorded at ff0bd87 (A batch 3 included): both
  replays identical again, 211/214 replacements counted (fewer than
  before because our FindPath calls its callees directly, past the
  counting thunk).

### 2026-11-10 (44): package B of the UpdateSettlers round (parallel worktree)

27 of package B's 28 functions verified (in-process diff + mutation
tests, emulator specs with full coverage), in four pushed batches:

- Batch 1: SetPileGood 0x5061b0, DropGoodNear 0x5046b0
  (pile_goods_moves.cpp), NotifyLocalPlayer 0x4fec10 (notifications.cpp),
  SpawnSettlersAround 0x50cb20, EnterBuildingSlot 0x50ccb0,
  CreateSevenTileUnit 0x50dd20, SetSoldierAnimationInBuilding 0x50e140,
  SetSettlerSavedAnimation 0x50e320 (settler_spawn.cpp), TileSlope
  0x4faa70 (miner_jobs.cpp), and the linker-folded getters
  GetMemberDword64 0x49f510 / GetMemberByte189 0x414030
  (folded_getters.cpp; both hookable thanks to nop padding; "Config::"
  names were wrong, the code serves several classes).
- Batch 2: map_effect_spawns.cpp (map_effects.cpp untouched): Reset
  0x543fd0, Unlink 0x545e40, RemoveMatching 0x545c80, SpawnArrow
  0x545150, SpawnProjectile0/1/2 0x5458d0/0x5453f0/0x545730,
  SpawnProjectile 0x545b90, Spawn_544630/5449f0 (stack tables);
  MinerJobEnter 0x4f9a00.
- Batch 3: ResetSettlerToIdle 0x50cf50 (settler_idle.cpp),
  TakeGoodFromPile 0x505820, StealGoodFromPile 0x505c20.
- Batch 4: MinerJobFood 0x4f9b80, MinerJobDig 0x4fa220.

**x87 decided and done:** fild/fsqrt/fmul/_ftol reproduced with `double`
in the original order and `_ftol` as truncation through int64 (NaN and
out-of-range give 0 in EAX). In-process tests (real control word) include
flight times landing exactly on integers and wrapped negative squares
(NaN); all identical. **Harness change:** `emu.py` now sets the x87
control word 0x27f before every emulated call (Unicorn starts with 0:
24-bit precision, exceptions unmasked); self-test 21/21, the MapEffect
specs clean; the full suite has not been run with it (left to the round's
end).

Notes: `build/annotate.py`-style stack annotation (track esp through
push/pop/calls) made the long push sequences reliable; it is not
committed (scratch tool). MinerJobDig leaves job/animation as
uninitialized stack for non-mine building types (not reproduced, only
mines call it). 0x544630/0x5449f0 index stack tables with race and
variant; other indices read stack garbage (not reproduced). New globals:
g_campaignMission 0x7dfdb0, g_playerTallies 0x7acfd4 (per player 0x44
bytes; meals, ore found, points; re/globals.csv). specs.py's
animation_table() reads 0x600 entries now.

**UpdateSoldier, later in session 44:** fully implemented in
`src/s3re/game/soldier.cpp` on branch `wip/package-b-update-soldier`
(commit 7461635; ClearTileOwner 0x51b640 and RecalculateTerritory
0x519a90 called through their addresses and probed in the spec). The
in-process diff test passes (4000 cases, mutation caught; tower captures
are left out there because RecalculateTerritory needs a consistent
world). Emulator spec: 0 mismatches in 1499 cases, but only 280/295
blocks covered. Missing: kills of job-3/4 victims per class
(0x50f40a..0x50f46c), garrison walks over 2+ nodes and the 0xae kill
(0x50f943..0x50f9ac), a capture-loop job (0x50fa7c), attacker idle-list
head (0x50faf0), capture class branches 2/3 (0x50fde3..0x50fdff).
Next: steer the presets (victims in job 3 with low health, 0xae victims
in longer lists, class 2/3 attackers that take empty towers), reach full
coverage, add the inventory row, merge. Test-setup pitfalls found: keep
`presence_max_player` small (IsOtherPlayerNear loops over it), sanitize
player list lengths (RemoveSettlerFromLists), valid tower slots (the
arrow offset table 0x659738), and give non-placed settlers a harmless job
(random 0xae jobs make the original's garrison walk loop forever).
Earlier analysis: **Left:** UpdateSoldier 0x50e9f0 (1,791 instructions, 5 call sites use
EAX). Callees all verified except C's 0x519a90 (call through its
address) and 0x51b640 (C, done in C batch 3). Structure from the call
list: IsOtherPlayerNear twice (0x50eaab, 0x50ff0a), attack animations
(SetSettlerAnimation x8) with TileScreenX/Y and SpawnArrow (bowmen,
g_gameTick 0x7dfd48), damage with the divisor 0x730eec (256) at
0x50f248, deaths (QueueEvent, RemoveSettlerFromLists x3,
ClearSettlerJob, DebugLogs 0x6a67fc/0x6a67dc), tower capture
(QueuePendingEvent, CreateSettler, ClearTileOwner/SetOwnerOfFreeTile
x2, RecalculateTerritory 0x519a90), notifications (NotifyLocalPlayer
x5), campaign check (g_campaignMission + GetMemberByte189 at 0x50f36f)
and movement (TileDistance, NeighbourX/Y, SetSettlerTarget) at the end.

### 2026-11-10 (44): package C complete (19 functions, parallel worktree)

All of package C of the UpdateSettlers round (re/update_settlers.md) is
reimplemented and verified, in 5 pushed batches (in-process differential
and mutation tests, emulator specs with full coverage or justified exempt
blocks; no game window runs, whole-game checks are left for the round's
end):

- Batch 2: RecountPlayerPopulation 0x5104c0, SetTowerSoldierAnimation
  0x50e200, ClearBuildingFootprint 0x51aae0 (economy.cpp,
  building_crush.cpp). Player +0xc4..+0xd8 named (population,
  population_limit(+_base), carriers, surplus_carriers(+_marked));
  Building +0x07 is the race. Both still have their old names as union
  aliases in layout.h because package B's settler_spawn.cpp uses them
  (TODO.md).
- Batch 3: ResetCivilianOnTile 0x50e980, LosePileOnTile 0x504f70,
  ClearTileOwner 0x51b640 (territory.cpp); BlockTileAndMoveSettler
  0x4dbb10, BlockBuildingLine 0x4dbb90 (the line ends at terrain 0x30,
  not a flag), DropInputPile 0x504a00, DropStoragePile 0x504b70,
  DropOutputPile 0x504e20 (building_crush.cpp).
- Batch 4: RequestSettlerForBuilding 0x4dacd0, DispatchPileCarrier
  0x5052c0 (economy.cpp). The original passes SetPileGood's good with
  garbage upper bytes (only CL loaded); SetPileGood uses the low byte.
- Batch 5: BuildingDone 0x4dbc50 (building_done.cpp). New global
  0x7acfe0 (int32[20][17], temples add 8; re/globals.csv). For races above
  3 the soldier tile of a military building is (number, number): the
  original reads its overwritten argument slot.
- Batch 6: RemoveBuildingGoods 0x4de430 (was the proposal
  "RemoveBuildingStorage") and the cycle ReleaseSiteWorkers 0x50e3b0,
  CrushBuilding 0x4d9250, DestroyBuildingAt 0x4d97b0,
  RecalculateTerritory 0x519a90. The recursion test
  GameWorld_DestructionCycle_MatchesOriginal crushes a garrisoned tower;
  the recalculation without it hands its land to the neighbouring tower's
  player and destroys a construction site there (DestroyBuildingAt ->
  CrushBuilding -> ReleaseSiteWorkers resets its diggers); the original
  side runs all four as original code (test::ScopedJump points each hooked
  address at its trampoline), ours runs our four. Known difference:
  CrushBuilding on a free record returns whether an uninitialized stack
  slot of the original is 0; ours returns 1.
- Test tooling: `src/s3re/test/callee_stub.h`: CalleeStubs (temporary
  recording stubs over a callee's first five bytes, 1..5 stack arguments,
  optional side effects; the plan from session 43 for package B's callees)
  and ScopedJump. Replacements call such callees (package B's, the
  flooding BlockTile/UnblockTile/SplitAreaAtTile/SetOwnerOfFreeTile, the
  cycle functions) through their S3.EXE addresses, so that tests can stub
  them; in the game Detours sends the call to the replacement as usual (and
  the call is counted). Emulator specs probe the same callees.
- Lessons: random test worlds make list walks loop (request lists, area
  lists, garrison chains) and "remaining amount" fields drop 2^31 units;
  set those up explicitly. A stopped background test run leaves its
  S3.EXE running; kill it by its launcher's PID (only your own).

### 2026-11-10 (44): package A (walking and pathfinding), 25 of 26 functions (parallel worktree)

Package A of the UpdateSettlers round (re/update_settlers.md), in three
batches, all verified (in-process differential + mutation tests, emulator
specs with full coverage or justified exempt blocks). WalkSettler 0x500860
is left for a follow-up batch (analysis below).

- **Batch 1 (13, 5ec27ac):** settler_walk.cpp: AddTileTraffic 0x503940,
  IsWalkingJob 0x4fa6d0, IsStationaryJob 0x4fa880 (the CSV's
  "IsWalkingOrIdleJob" returns the inverse: 1 = neither walking nor idle).
  pathing.cpp (Dirk\Pathing.cpp): TileCost 0x4a36a0, SectorTileCost
  0x4a3870, FreeTileCost 0x4a3940, DirectionOfDelta 0x4a3a40,
  DirectionOfStep 0x4a4b00, DistanceAlong 0x4a4860 (was "AreaDirection"),
  Angle 0x4a49d0 (was "SelectAngle"), TrackAngle 0x4a48f0, ChooseSextant
  0x4a23e0, SetupLineStep 0x4a3d30.
- **Batch 2 (8):** StepOut 0x4a2ec0, CompareEdges 0x4a2f70, StartEdgeWalk
  0x4a2e20, ResolveBlocker 0x4a33d0, TryStep 0x4a2c70, ChooseStepByCost
  0x4a2660, FollowEdge 0x4a3170, WalkLine 0x4a22f0.
- **Batch 3 (4):** TraceLine 0x4a3e30, FollowRightWall 0x4a4050 (the CSV's
  name kept: its DebugLogs say "Rightwall"/"Leftwall"), PlanLine 0x4a3ab0,
  FindPath 0x4a1ee0.
- **How the pathfinder works** (details in pathing.cpp and the inventory
  notes): FindPath keeps a 0x9c-byte state (layout::PathState, pathing.h)
  and runs the settler's path mode (Settler +0x2c, named in layout.h and
  re/structs.md: 1 plan a straight leg, 2 walk to the waypoint +0x28/+0x2a,
  4 blocked: look for a way around, 8 follow the obstacle's edge with
  +0x2d steps from direction +0x2e, 0x10 the edge side, 0x20 waiting for a
  settler in the way, top two bits a retry counter). PlanLine traces a line
  from the target back to the settler and walks both hands along an
  obstacle in the way to place an intermediate target. Directions 0..5
  are (1,0) (1,1) (0,1) (-1,0) (-1,-1) (0,-1) (tables 0x65867c/0x658694).
  The global 0x7a9d98 is a progress marker (sector type << 8 | phase |
  area << 16), only read by DebugLogs in CDrawThread::vf13.
- **Facts / surprises:** FollowRightWall's two walkers track TrackAngle
  maxima/minima; the left-wall walker's turn counter starts at -0x80000.
  CompareEdges ends with count 5 (no "all blocked" result) when the
  right-hand walker is enclosed. FollowRightWall's first round ignores a
  hit found in the second round. Path mode 4 is never seen at FindPath's
  start (StepOut would read the unset sextant 0xff): tests use realistic
  modes. TrackAngle's catch(...) (DebugLog + rethrow) is left out (known
  difference, only on Angle's assertion).
- **Tests:** in-process Pathing_* (10) and the walk helpers (5); emulator
  specs for all 25 (presets: a window of free tiles with obstacles and
  settler queues; the tiles around it are lazily random and act as a
  wall). Note: in-process, an original pathing function's callees are our
  hooked replacements; the emulator runs pure original code.
  Exempt blocks (reasons at the specs): FollowRightWall 7 (two dead, five
  "no angle" DebugLog calls), FindPath 2 (dead), ChooseSextant 1 (dead),
  the code after assertion calls and TrackAngle's catch handler. The
  emulator runs of FollowRightWall/PlanLine/FindPath are slow (~18 min for
  FollowRightWall's 600 cases with 8 jobs); the last preset change (walled-in
  and ringed settlers in route_case) was run for FindPath (40/40) but not
  rerun for TraceLine/PlanLine/FollowRightWall (session ended; their
  earlier runs: 22/22, 23/23, 116/118 + exempt). Rerun them in the round's
  full suite.
- **WalkSettler 0x500860 (not done), analysis so far** (Ghidra pseudocode
  read completely; jump tables 0x5033e8 and 0x503418 on the job, 0x503534
  on the job >= 0x135): (1) settler +0x16 = (+0x16 + +0x19) % (type 0x29 ?
  0x24 : 0xc) (animation step). (2) If not at the waypoint +0x24/+0x26
  ... (or a distance check with +0x34..+0x3a when +0x38 == -3): "Settler
  tries to reach spot out of map" DebugLog; type 0x29 (a 7-tile unit, cf.
  CreateSevenTileUnit 0x50dd20): clears/sets the six neighbour tiles' settler
  words from the path_cache-like chain at (n + 0x4a97a) << 6 (= Settler
  +0x20 saved_counter list), FindPath, moves; other types except ships
  (0x2b/0x2c with +0x3c != 0xff): FindPath; 0xff -> ResetSettlerToIdle
  0x50cf50 (package B, call by address); | 8 -> wait (direction stored,
  +0xc/+0x16/+0x19 = 0); | 0x10 -> swap places with the blocking settler
  (class-0 settler on foreign ground: "TROUBLE: wollte auf illegales Feld"
  + ResetSettlerToIdle of the other), with IsSettlerJob01Or37 /
  JobAfter01Or37 for an idle one; else step: NeighbourX/Y, tile settler
  words moved, AddTileTraffic (twice for jobs 0xc/0x4e, not for class !=
  0), +0x19 = terrain speed table 0x658c1c[terrain] + per-type 0x6591a4
  (type 0x17 with +0x15: +1), +0xc = +0x19 - 1. Ships: scans 7 rings for
  settlers on the six neighbour tiles, FindPath twice, "Illegal walkcount
  vorher %u Shi..." and a walk counter in +0x3c (& 7 = last direction,
  >= 0xf8 -> job 0x37, EAX = 1). (3) At the waypoint: per-job switch (47
  walking jobs -> next job, many simply job + 1 and counter 0; 0xe8/0x30/
  0x93/0xf9/0x141/0x168: MoveSettlerToBuildingTileA + SetSettlerAnimation;
  0xab soldier at a building: ClearSettlerJob or a MapEffects Spawn_544e70
  "dies"; 0x135/0x148/0x149/0x14a ships pop the next waypoint from +0x30..
  +0x3a; 2 -> job 1, EAX = 1). Jobs 0x35/0xb0 (soldiers): byte +0x1a
  states 5/4/3/2/1: SetSettlerTarget, job 0x152, "suche Ziel bei %u %u"
  target search over the offset table world+0x110a588 (radius 5): enemy
  catapult ("Angriff Katapult"), ships, or an enemy military building
  ("Angriff Gebaeude", unless a type-0xae settler guards it) -> per-race
  random delay (Random, races 0..3), direction DirectionFromDelta 0x5037f0
  + 0x8000, job 0x151, SpawnProjectile 0x545b90 (package B, by address,
  with g_gameTick) and AllocTable36700Record 0x4fefd0; type 0x2c/0x2b
  ship boarding (counters per player 0x659644, list relinking of +0x10/
  +0x12, RemoveSettlerFromLists, job 0x146). (4) Types 0x28/0x16 with
  +0x1c != 0xffff: tile flags +0xa checks, jobs 0x12e (SetSettlerAnimation
  0x10f) / 0xd4. (5) No new job: path_cache shift (+0x30.. pop into
  +0x24/+0x26, job 0x35) or job 0x37 with EAX = 1. EAX = the "run again"
  flag UpdateSettlers stores. Plan: one file settler_walk.cpp, hooked as
  one unit; tests per branch family (normal step, wait/swap, type 0x29,
  ships, soldiers' target search, waypoint jobs) with B's 0x50cf50 and
  0x545b90 probed in the emulator (Spec.callees) and stubbed in-process.

### 2026-11-10 (43): housekeeping; package C batch 1 (3 functions); game files restored

Session cut to one hour by the user (only the smallest ready package C
functions).

- **Reference traces regenerated (trace v5)** from replays with the
  original code (`--original --fast`, via `check_replay.py
  --against-original`): `recordings/scripted-seed127.bin.tsv` (3,000
  ticks; it had none) and `fun8-seed2024-input31.bin.tsv` (5,000 ticks;
  was v3). Plain replay checks against them: identical, mutation
  detected (good), both. Ours vs original: identical on both (203 and 206
  replacements called; 3,000 and 5,000 ticks).
- **Full emulator suite** on c561f41 (default 8 jobs): 458 specs, 0 mismatches, only GameWorld_Create incomplete (338/415, known); recorded as the last full clean pass. (The DLL was rebuilt while its last spec ran; the later run below repeats it.).
- **Worktrees:** removed the 10 agent worktrees whose branches were fully
  merged into origin/main and had no uncommitted changes, and their
  branches. Kept `agent-a06bfddbf49ac7135` (branch not merged by hash;
  TODO.md). **Accident:** `git worktree remove -f -f` followed each
  worktree's `Settlers3Ultimate` junction and deleted the main checkout's
  game files. Restored by extracting `Settlers 3 Ultimate.zip` from the
  GOG install folder (`C:\Program Files (x86)\GOG Galaxy\Games\Settlers 3
  Ultimate`; the copy was made from it on 2026-11-07): S3.EXE SHA-256
  matches, the three savegames equal the GOG folder's, and the cached
  original traces (whose keys include the input files' hashes) were hit
  for the recording and for `slot 1.sav`, so the inputs are the same as
  before. Lost: only game-written files (errorlog.txt, the lock queue
  directory). Rule added to CLAUDE.md (delete the junction first).
- **Package C batch 1** (re/update_settlers.md), 3 functions, all
  verified (in-process differential + mutation tests, emulator specs with
  full coverage, whole-game):
  - `GameWorld::UpdateShadeAround` 0x519670 (was Logic_sub_519670):
    after a tile's height changes (diggers levelling a site), the shade of
    it and its six neighbours is recomputed. terrain_updates.cpp.
  - `GameWorld::SetTerrain16Patch` 0x51ba00 (was Logic_sub_51ba00; the
    CSV's "RestoreGrassAt" was wrong): a grass tile surrounded by grass
    becomes terrain 0x16 (probably a field or bed made by the workers of
    settler types 0x10/0x26/0x1d, jobs 0x91/0xe6/0xf7), the grass
    variants around it plain grass; stops at the first other neighbour.
    terrain_updates.cpp; re/structs.md terrain row.
  - `GameWorld::CountOtherPileClaims` 0x510800 (was Logic_sub_510800):
    the 128-entry list at world+0x1195dd4 ("recent positions") really
    holds pile claims {pile, settler}: its only writer,
    AddToRecentPositions, is called by job 0x152 as (settler, pile); this
    counts other settlers' claims on a pile. economy_helpers.cpp; rename
    of the old names in TODO.md; re/world_layout.md updated.
  - Whole-game (`--fast`, cached original): scripted-seed127.bin 3,000
    ticks identical (UpdateShadeAround 2,858 calls, SetTerrain16Patch 0,
    CountOtherPileClaims 0); `slot 1.sav` 2,000 ticks identical
    (SetTerrain16Patch 738, others 0); fun8-seed2024-input31.bin 5,000
    ticks identical (UpdateShadeAround 15,026, SetTerrain16Patch 5,
    CountOtherPileClaims 0). CountOtherPileClaims has test evidence only
    (job 0x152 never ran in these games).
  - In-process: full `--test` 363/363 passed. Emulator `--changed`: selected all 461 specs (CMakeLists.txt changed) and ran the self-test: 0 mismatches, only GameWorld_Create incomplete (known), self-test 21/21 caught; the 3 new specs cover all blocks (1/1, 61/61, 6/6).
- **Analysed, not done (for the next package C batch):**
  - 0x50e200 (proposal `GameWorld::SetTowerSoldierAnimation`): animation
    0x176, by soldier type 0x20/0x23/8/0x1e/0x21/0xf/0x1f/0x22 ->
    0x177..0x17e, +9 for building type 0x10, +0x12 for 0x12, +0x1b /
    +0x36 for building byte +0x7 == 1 / 2, then SetSettlerAnimation (EAX =
    its). Its in-process test needs a fake GfxData object for animation
    ids 0x176..0x1d0 (logic_helpers.cpp's CompareSetSettlerAnimation only
    covers kinds < 40); dropped from this batch for time.
  - 0x5104c0 RecountPlayerPopulation: per player p, int32s at player
    +0xc4..+0xd4: +0xc4 = civilians (class 0 or 10..29), +0xc8 = +0xcc
    (base) + 10/30/100 per finished residence 0x1a/0x1b/0x1c, +0xd0 =
    carriers (type 0), +0xd4 = carriers - carriers * ((+0xc8 << 16) /
    +0xc4) >> 16 when +0xc4 > +0xc8 (unsigned), else 0. Name the fields
    in layout.h (Player::unk0c4) when it is done.
  - 0x50e980, 0x51b640, 0x504f70, 0x504a00, 0x504b70, 0x504e20, 0x4dbb10,
    0x4dbb90, 0x51aae0 read (ghidra + asm); they call package B's
    ResetSettlerToIdle 0x50cf50 (and TakeGoodFromPile 0x505820) on
    settlers found by scans up to the settler high-water mark. Plan for
    their tests: stub 0x50cf50/0x505820 during in-process tests (patch a
    `jmp` to a recording stub, restore afterwards) and probe them in the
    emulator (`Spec.callees`), so both versions' calls are compared
    without running B's code on random worlds. Facts found: settler +0x22
    holds the pile number for carrier jobs 0x4c..0x4f; 0x51b640's EAX is
    not used (asm_tools' "flow" hit continues into SetOwnerOfFreeTile);
    0x51aae0 clears a building's footprint (layout table 0x6aa170 by type
    + race * 0x39, entries 0x960 bytes, markers 0x80000000..3, footprint
    bit 0x08, search mark 0x71 -> 0, UnblockTile on the first list) and,
    for a site still in buildup 1, the levelling bit 0x04 of its 31x31
    site-cache grid (proposal `GameWorld::ClearBuildingFootprint`).
  - REA: Ghidra on Windows doesn't allow renames (`set_addresses_names`:
    "Windows Ghidra P0 does not admit database mutation"), so names can't
    be re-applied in REA sessions on this machine.

### 2026-11-10 (42): refactor batch 2b, typed world structs

- `re/proposed_structs.h` moved into the build as
  `src/s3re/game/layout.h`: `GameWorld` derives from
  `layout::GameWorldFields` (record types in namespace `layout`), every
  offset `static_assert`ed; tiles from 0x67444 (settled earlier, now used
  everywhere: the old 0x67440-based files map.cpp, map_neighbourhood.cpp,
  settlers.cpp, world_search.cpp now use the real Tile fields, same
  absolute addresses). `TileOffset`/`TileAtOffset` keep the original's
  32-bit tile byte-offset arithmetic where it steps past the map.
  `game/raw.h` (`RawAt`, `RawAtAddress`, `OffsetIn`) is the only raw
  helper; `WorldPair::Both`/`SameField`/`OffsetOf` for typed tests.
- Six parallel worktree workers converted ~60 files (groups: map/tiles,
  settlers/buildings, areas/players, piles/tables/effects, AI/UI,
  framework). Removed: ~37 per-file `At`-style helpers, all `WorldField` /
  `world_offset::` uses (world.h now just includes layout.h), ~440 world
  offset constants. New object layouts: `framework_layout.h` (Win32,
  DirectX, exceptions, lobby, GfxData), `logic_thread_layout.h`
  (CLogicThread +0x74, +0x84, world +0x3a0, queues +0x3c4/+0x3c8; one view
  shared by ui_state, ui_overlays, game_end, determinism), `ai_layout.h`,
  `screen_element_layout.h`, `settler_groups.h` (S3.EXE groups at
  0x7ad620). `MapEffect` got real fields (padding explicit);
  `ui_2d290[5]` split (ui_special_menu 0x2d298, ...).
- No code/layout conflicts found. Notes: building +0xe is read both as a
  byte and a word (kept uint16 pile_ring); AI_TileByte8 reads the owner,
  not terrain; `Settler::direction` also holds an animation id (rename in
  TODO.md). world_create.cpp's local `NextDirection` clashed with the
  hooked one in the emulator's symbol lookup (renamed NextHexDirection).
- Determinism trace v5: regions follow layout.h (header up to 0x67444, map
  rows of mapSize tiles, rest up to the object end 0x153a128), first header
  skip from 0x2d038 (was 0x2d02c), named per-tile skips;
  tools/diff_world_dumps.py in sync; keeps session 41's v4 skip of
  +0x2d2c8. Older traces (and cached original reference traces) aren't
  comparable: S3RE_ORIGINAL_TOOLING_VERSION bumped to 2.
- Rule in CLAUDE.md ("Typed access, no raw offsets"); postponed items
  (unk fields to name, remaining RawAt objects, MessageQueue) in TODO.md.
- After rebasing onto `--fast` (2090710): +0x2d2c8 named
  `notification_blink` in layout.h, trace v5 keeps its skip; rechecked on
  the final code with `--fast`: recorded game 3000 ticks vs original
  identical (202 called), `slot 1.sav` 2000 ticks identical (200 called),
  in-process 357/357.
- Verification before the rebase (normal speed): build clean, no warnings; in-process 357/357; emulator
  (see below); whole game: recorded game 3000 ticks against the original
  REPLAY OK (203 of 457 replacements called), `slot 1.sav` 2000 ticks
  against the original identical (201 called); inventory, trivial checks
  pass. No inventory status changes.
- Emulator (parallel runner from the emulator agent's worktree, `--jobs
  18`, our DLL): 458 functions, 0 mismatches; the only incomplete coverage
  is GameWorld_Create 338/415 (the known gap, TODO.md). `--self-test` 21 of
  21 caught. Still unverified by this refactor: nothing beyond what was
  unverified before (the 77 emulator blocks of Create).

### 2026-11-10 (41): parallel emulator runs, --changed, fair game lock (tooling, parallel worktree)

- **`run.py --jobs N`** (default cores-2 = 18 here, capped by free memory;
  a worker peaks at ~380 MB): specs run in spawn worker processes, output
  in specs.py order, same summary and exit code. Slowest first (times in
  build/emutest_times.json); specs slower than ~total/jobs/2 run as case
  ranges whose merged result equals a whole run (checked on 10 specs incl.
  self-test pairings, 2/3/7 parts). Full suite: 1128 s on the first run
  (no times yet), 1003 s with times, 856 s with splitting, all on a
  machine shared with another agent's emulator suite; serial is over an
  hour (GameWorld_Create alone 840-1000 s). All three parallel outputs
  identical (458 specs, 0 mismatches, only GameWorld_Create incomplete
  338/415 as known); the `--jobs 1` run matched on its first 70 specs and
  was stopped for time (TODO). Self-test parallel = serial (21/21).
- **Cross-spec state:** `Spec.globals` wrote S3.EXE globals with
  mem_write, outside the per-call undo, so they leaked into later specs
  (the 0x65539f case of session 35). `Emulator.reset` before every spec
  restores both images, zeroes the stack and forgets world bytes and
  probes. Nothing else carried over (writes are undone per call).
- **Bug found:** at HEAD the full suite crashed with "NextDirection: 2
  matching symbols" (world_create.cpp has a NextDirection helper in an
  anonymous namespace). find_our_function now prefers the non-anonymous
  match.
- **`run.py --changed [--since REF] [--dry-run]`** (tools/emutest/changed.py):
  selection from MSBuild's CL.read tlog (headers per object) and the DLL
  reference closure (calls, operand addresses and data pointers, symbols
  from s3re.map); specs.py entries by fingerprint of the entry plus the
  helpers it uses. Checked: a comment in map_directions.cpp selects 13
  specs (its 5 plus 8 callers in area_split/settler code); world.h
  selects 215; a changed helper/entry/comprehension selects exactly its
  1/1/8 specs; a comment change in specs.py selects 0; harness changes
  select all. Full runs with 0 mismatches are recorded in
  build/emutest_last_full.json (incl. the incomplete-coverage list).
- **Release build:** not usable as is (identical-function folding drops
  names from s3re.map); TODO.
- **Game lock:** an S3.EXE whose parent is `s3re_launcher --test` doesn't
  count (checked with a live --test run). FIFO queue of ticket files in
  Settlers3Ultimate/s3re-game.queue/, 3 s polling, dead-pid cleanup,
  max_wait, `status` with holder and queue; tools/test_game_lock.py
  (3 waiters in arrival order, a dead-pid ticket and lock, a timeout).

### 2026-11-10 (41): `--fast`, cached original traces, first-call ticks (tooling, parallel worktree)

- **Pacing found:** CLogicThread::OnStart starts the CTimer at
  CLogicThread+0x3bc with 64 ms (`Win32::CTimer::StartPeriodic` 0x60d3a0 ->
  `Start` 0x60d0a0: SetWaitableTimer, or timeSetEvent); Step waits on the
  wait set +0x3dc (`CWin32Waitable::WaitForXYZ` 0x463100, 500 ms, throws on
  timeout) and ticks only if the timer object was signalled. The bounce
  thread answers at once (its step+5 allowance doesn't pace). The game's
  own fast-forward (`g_stepCountdown` 0x7dfd2c += 882 in ProcessEvents,
  0x525cd2) sets 0x7dfd30, which makes UpdateEnvironment and others skip
  work, so it's not usable. The draw thread doesn't throttle the logic.
- **`--fast`** (`src/s3re/tooling/fast.cpp`, passthrough on 0x463100, only
  for the call from Step): poll, report the timer if nothing is signalled.
  check_replay/check_save/check_determinism use it by default
  (`--no-fast`); recording with `--synthetic-input` stays at normal speed.
- **Evidence (all original unless said):** fast twice, 1,000 ticks:
  identical. Recording scripted-seed127.bin, 3,000 ticks, normal vs fast:
  identical (trace v3). "slot 1.sav", 2,000 ticks, normal vs fast: header
  hash differed at a few ticks; header dumps showed only +0x2d2c8, the
  notification blink bits PrepareDrawData writes and reads only for the
  draw data (UI, timing-dependent) -> skipped, trace v4; rerun normal vs
  fast: identical. Ours vs original, both fast: save 2,000 ticks
  identical (200 of 457 replacements called), recording 3,000 ticks
  identical.
- **Speed:** recording 3,000 ticks 198 s normal vs 9-16 s fast per run
  (about 66 s vs 3-5 s per 1,000 ticks; the game loop itself runs ~450
  ticks/s, the rest is loading and shutdown). Save 2,000 ticks: 139 s vs
  20-25 s.
- **Reference cache** (`tools/trace_cache.py`, `build/trace_cache/`): the
  original's trace is reused (key: S3.EXE + input hashes, launcher
  arguments incl. --fast, trace version, `S3RE_ORIGINAL_TOOLING_VERSION`
  from `src/s3re/tooling/version.h`). `--no-cache`, `--refresh-cache`,
  `--verify-cache`. Second check_replay run: "CACHED", one run instead of
  two (saves ~16 s fast, ~200 s at normal speed).
- **First-call ticks:** the counting thunk also stores g_gameTick of the
  first call; s3re.log "first-call <name> <tick>", `tools/first_calls.py`.
  Recording (3,000 ticks): of the called replacements, 15 were first
  called after tick 500, 10-11 after 1,000, 6 after 2,000 (last at 2,828).
  Save (2,000 ticks from 366,754): 9 after 500, 6 after 1,000, 0 after
  2,000 (last ~1,900). Proposal: keep 3,000 ticks for the recording (cheap
  now) and 2,000 for saves; longer games still add functions late, so a
  longer recording (10,000+ ticks, now ~1 minute) would find more.
- Recordings' own reference traces (`FILE.tsv`, used without
  --against-original) are v3 and must be regenerated before comparing with
  v4 traces.

### 2026-11-10 (40): random-map games, --skip-hooks, a new 8-player recording (tooling, parallel worktree)

- **Random-map start without menus:** `s3re_launcher --random-map
  SIZE[,SYMMETRY[,FIELD0C]]`. How the game does it: the map dialog
  (0x47fea0 / 0x481e90) keeps a Dirk::CMapFile (0x134 bytes, ctor
  0x4a5a70), makes it memory-only (0x4a60c0: +4 = 1, so the chunk lookup
  0x4a60f0 never reads a file) and adds chunk 5 (word 5, word 0, 0x18,
  size = (combo + 6) * 64, a second dialog value, symmetry, seed = atoi of
  the seed field) and chunk 1 (1, 0, 0x20, kind 2, start positions
  min(((size-32)^2 >> 14) + 1, 20), zeros) with CMapFile::AddChunk
  0x4a63f0 (thiscall type, sub-index, data). The free-game dialog then
  calls GameSettings::NewGame 0x431ab0 (13 args, map file = arg 6);
  CLogicThread::OnStart finds chunk 5 (0x53cdfe) and calls Create(word
  seed, size, symmetry). Our tooling (src/s3re/tooling/random_map_start.cpp):
  a pass-through on NewGame, only at the `-map` call site (return address
  0x493a56), swaps in such a map file; the player setup stays the `-map`
  file's (default 384-2-Lakes: one idle human, one computer). With
  `--seed N` the map seed is N too (Create seeds through SeedRandom).
  The `-map` start can't use a random map file directly: 0x4a67c0 reads
  chunk 3, which a random map lacks. 0x431ab0 renamed GameSettings::NewGame
  (inventory row, hook passthrough).
- `--skip-hooks NAMES` (S3RE_SKIP_HOOKS, hooks.cpp): leaves single
  replacements out, for bisecting a divergence or for counting our callees
  of an original function.
- `tools/check_random_map.py` (twice original, or `--against-original`;
  `--skip-hooks`; records call counts as source `random:SIZE,SYM seed N`;
  whole_game.py accepts `random:` sources).
- Results, seed 1234: original twice identical for 384,0 and 448,3 (1,000
  ticks). Original vs ours identical for 384,0, 448,3, 512,1, 640,2
  (1,500 ticks each; 193-194 replacements called, Create 1 call each).
  With `--skip-hooks GameWorld_Create` (original Create calling our
  helpers), 448,3, 300 ticks: identical; ExpandTerrain 29 calls,
  MarkTerrainEdge 4, BuildRegionsAndAreas 1. 14 functions got their first
  whole-game evidence from random maps: Create, ExpandTerrain,
  MarkTerrainEdge, GrowTerrain, ReplaceTerrainF3, the four Scatter*
  functions, Set/ClearDiagonalTileByteB, IsNeighbourhoodByte9Clear,
  IsGoodStartPosition, FindPlayerByField0C.
- New recording (main checkout, build/x86/bin/Debug/recordings/, not
  committed): `fun8-seed2024-input31.bin` (+ `.tsv` trace): map
  Map\MULTI\448-8-Fun.map (8 players: 1 human, 7 computers), game seed
  2024, synthetic input seed 31, 5,000 ticks, 1,913 commands (7 from the
  scripted player). Replay with ours identical to the recording (205
  replacements called); a replay with the original code (`--original`) is
  identical to the recording trace too (5,000 ticks, 156 hashed ticks), so
  original = ours. Call counts recorded as `replay:fun8-seed2024-input31.bin`.
  It brought no new whole-game function (all 205 were already seen; only 7
  commands came from the scripted player, the rest from computers).
- Whole-game evidence: 258 -> 272 of 458 verified functions seen (all 14
  new ones from random maps); tests only 200 -> 186.
- Suggested inventory note text (not written, to avoid conflicts with the
  struct refactor): GameWorld::Create 0x5166d0: "Whole-game: random maps
  384,0 / 448,3 / 512,1 / 640,2 (seed 1234, 1,500 ticks) identical to the
  original, 1 call each (re/whole_game_calls.csv)." ExpandTerrain
  0x519440 / MarkTerrainEdge 0x51a2e0: "Whole-game: random map 448,3 with
  the original Create (--skip-hooks GameWorld_Create, 300 ticks)
  identical, 29 / 4 calls."
- Why checks are slow (asked by the user): every game run is real time
  (about 15 ticks/s, 1,000 ticks a minute) plus about 20 s start/stop; a
  comparison needs 2 runs, a new recording 3-4. Only one game can run at a
  time, and the lock is not FIFO, so parallel agents queue behind each
  other's checks; `--test` runs (no lock, about 10 minutes for the full
  suite) also block, because game_lock waits for any S3.EXE. Emulator
  suites with ~20 workers compete for the CPU. This session waited about
  45 minutes for the lock. Ideas in TODO.md.

### 2026-11-09 (39): batch 29 (random map generator GameWorld::Create, 4 functions)

- Emulator suite rerun in full first (the open check from batch 28, on a
  copy of the batch-28 DLL): 454 functions, 0 mismatches, 1 with
  incomplete coverage: PlanSiteLevelling missed its "no earth to move"
  return (0x4da90a; its random flat windows almost never sat at exactly
  the planned height). site_window can now take the height; with that
  preset 95/95 blocks.
- Batch 29, all verified:
  - map_generation.cpp: GameWorld::ExpandTerrain 0x519440 (one growth step
    of a terrain into another via the temporary 0xf0) and
    GameWorld::MarkTerrainEdge 0x51a2e0 (edge tiles of a terrain -> 0xf3).
  - map_regions.cpp (new): GameWorld::BuildRegionsAndAreas 0x51a580 (the
    "area set-up"): walk regions, flag 0x80 around water objects
    0x0d..0x10, economy areas per owner, water bodies, wide regions.
    Called by Create and by the map loader 0x4fd540.
  - world_create.cpp (new): GameWorld::Create 0x5166d0 = the random map
    generator ("Erstelle Zufallswelt"; (seed, mapSize, symmetry); only for
    random maps, file maps use 0x4fd540). Phases as helpers: ResetTiles,
    SeedCoarseHeights (every 64th tile), RefineHeights (midpoint steps
    32..1, border 0), LowerHeights, LogBorderErrors, RaiseRidges (ridge
    walkers, two walks per peak, a 4-state machine) + MarkRidgeHeights +
    SmoothRidgeSlopes (or SmoothSlopes with symmetry), ClassifyTerrain,
    CarveStreams (streams 0x60..0x63, joining), RemoveStrayStreamTiles,
    ShapeTerrain (fixed terrain passes), PlaceObjects (94 + 8 + 5
    scatter calls, as tables), ScatterFish, ApplySymmetry (bit 1 point
    mirror, bit 0 diagonal), FinishTiles, BuildRegionsAndAreas. SeedRandom
    is called through the game's address so --seed still applies.
  - Pitfall found while debugging: 0x6bc60 is tile (1,1)+4, not (1,0)+4
    (0x4818 = one x and one y step); the first version mixed that up in
    the ridge walker and smoothing.
- Tests: in-process 9 new tests. Create: the whole 22 MB world, EAX, the
  DebugLog calls and S3.EXE's writable sections compared, on a zeroed
  world with the real offset table (built with 0x516530) for sizes
  128..768 and all symmetry bits, odd sizes 0..200, and a world full of
  garbage (sizes 128..384); no uninitialized bytes involved (identical
  everywhere, including garbage bytes Create doesn't write: tile +0xc,
  +0xd, +0x13, +0x17). Mutations (one height bit, one extra DebugLog)
  caught. Full in-process run after pulling the save tooling: 357/357.
- Emulator: ExpandTerrain, MarkTerrainEdge, BuildRegionsAndAreas all
  blocks covered, 0 mismatches. Create: 10 cases on 33..96-tile maps, 0
  mismatches, 338/415 blocks; the rest (inner height bands, the ridge
  walks, the 255 clamp, border errors) needs bigger maps (the in-process
  tests run those sizes).
- Whole-game: scripted-seed127.bin, 3,000 ticks, against the original:
  REPLAY OK (203 of 457 replacements called; BuildRegionsAndAreas 1 call
  from the map loader; Create, ExpandTerrain, MarkTerrainEdge 0, as
  expected for a file map). check_save.py "slot 1.sav" 2,000 ticks
  against the original: SAVE CHECK OK (201 called; Create 0).
- Save-check evidence of re/savegame_checks.md (17 functions) merged into
  the inventory notes.
- Tooling: a crashing in-process test now logs the faulting module+offset
  and the accessed address.

### 2026-11-09 (38): whole-game evidence on the progress page (tooling, parallel worktree)

- New `re/whole_game_calls.csv` (tools/whole_game.py): call counts per
  function and whole-game check source (`replay:scripted-seed127.bin`,
  `save:slot N.sav`), backfilled from the inventory notes and
  re/savegame_checks.md (including the 17 functions only the savegames
  called, and 0 rows for the others). GameWorld::SeedRandom
  (S3RE_HOOK_ALWAYS, not counted) has a hand-made row (runs at every
  game start).
- Of 454 verified: 253 identical in a whole-game check, 201 tests only,
  0 never measured. 34 of the tests-only ones are reachable from seen
  replacements through our own code (calls from our code bypass the
  counting thunk), e.g. PlanSiteLevelling via CheckBuildingSite, the
  area split/merge helpers via BlockTile/UnblockTile, std::string
  _Tidy_free: they may have run uncounted. Unconfirmed; a way to confirm
  would be counting calls inside our own code too.
- record_call_counts.py and check_save.py (identical runs only) write the
  CSV; savegame_calls.py --record imports old *-calls.tsv files.
  progress.py/progress.html: three verified colours, counts, a sortable
  and filterable list of verified functions with their counts, a history
  series for whole-game bytes. inventory.py stats shows the split, check
  validates the CSV (`whole_game.py fix-names` after renames).

### 2026-11-09 (37): whole-game checks from savegames (tooling, parallel worktree)

- `s3re_launcher --load-save FILE` starts the game directly from a
  savegame with the game's own code. No command-line switch exists, so
  the launcher passes a copy of the save as `-map` (menu state 0x14), and a
  pass-through hook on `Menus::CDrawThread::Update` (0x493880) calls
  `GameSettings::LoadSaveGame` (0x432b00, what the load dialog 0x47a860
  calls) and then does what `OnDialogResult` (0x494990) does for result 10
  (state 4, 0x496c90(1)). `CLogicThread::OnStart` then runs the loader
  0x508fa0 instead of Create/SeedRandom. `--exit-after-ticks` counts from
  the save's start tick when a save is loaded.
- `tools/check_save.py SAVE --ticks N [--against-original]`, savegame
  hash/backup safety net (the user's saves were never changed),
  `tools/savegame_calls.py` (new whole-game evidence), `tools/game_lock.py`
  (the shared game-run lock, now used by check_replay.py,
  check_determinism.py and check_save.py).
- Worktree pitfall: starting S3.EXE through a junction path loses the
  `DWM8And16BitMitigation` compatibility layer (registered per path), and
  DirectDraw fails (`DDERR_UNSUPPORTED`). The launcher now resolves the
  game directory to its real path.
- Determinism from a save (original twice, 500 ticks): first the rest hash
  differed; the cause is the alignment padding of the MapEffect records
  (uninitialized stack copies, never read). Trace v3 skips it. Then slot
  1, 2 and 3 (ticks 366,754 / 386,061 / 243,319) are all identical.
- Original vs ours, 2,000 ticks per save: identical for all three, with
  batch 27 and again with batch 28. 208 replacements called; 17 of them
  had no whole-game evidence before (MapEffect make/add/links functions,
  RemoveSettlerFromLists, MakePileEmpty, Render::PackColour, ...). Of
  batch 28 only CheckBuildingSite ran (2,690 calls in slot 3, identical);
  the other four building-site functions were not called.
  Details and the list: `re/savegame_checks.md`. Not yet merged into the
  inventory notes (next step).

### 2026-11-09 (36): new direction (core gameplay, no network); batch 28 (building sites, 5 functions)

- User decision recorded at the top of "Current focus": skip network
  code, focus on core gameplay in the order building sites, Create,
  UpdateSettlers callees, UpdatePhase2, UpdateSettlers. x87 proposal there.
- Emulator suite rerun in full first (batch 27 left 2 functions reported
  with incomplete coverage from a stale run): 449 functions, 0 mismatches, again 2 with incomplete coverage (String_FromSubstrDefault 0x408dde, CStaticText_Construct 0x41c4c6). Real but harmless: both paths need the static empty string's count byte (S3.EXE 0x65539f) below 0xfe, and in a full run an earlier spec's `null_string_count` preset leaves it at 0xfe+ (globals keep what earlier cases wrote). Fixed by giving both specs `globals=null_string_count`; alone, after the String_ group and in the C* group they are fully covered.
- Batch 28, all verified, src/s3re/game/building_sites.cpp (new):
  - GameWorld::CheckBuildingSite 0x4d99e0: (x, y, type, player, mode):
    whether a building fits and how much earth it needs (size class
    1..10, the preview marks); mode 1 also places the site (levelling
    slot, footprint flags, stakes, planned heights); mode + 2 for
    unowned land (start castles). Race groups: ground 0x10 (races 0/3),
    +0x40 (race 1), +0x90 (race 2); mines only need mountain under their
    tile; 0x20/0x21 need water within ring 20.
  - GameWorld::PlanSiteLevelling 0x4da440 (was EvaluateBuildingFootprint):
    the 31x31 levelling plan (slopes 5/7 by direction) and its earth amount.
  - GameWorld::AddBuildingSite 0x4dd280: the construction-site record
    (materials, door, two empty piles, work centre per type).
  - GameWorld::IsFreeCastleSite 0x508420 and IsGoodStartPosition
    0x5081a0 (random start positions: land/resource counts with demands
    that drop after 30000/60000/100000 attempts).
  - Building layout tables in S3.EXE at 0x6aa170 (2400 bytes per race*57
    + type; marker lists 0x80000000..0x80000005) documented in
    re/structs.md, with new tile flag 0x04 (being levelled), objects
    0x70/0x71 (site centre/stakes), building +0x07 race, +0x19/+0x1a
    materials, +0x1b, +0x1c, +0x22 levelling slot, +0x28, +0x30 earth,
    +0x32 player countdown (+0x84), player +0x84, the levelling jobs at
    world+0x1196024 and the scratch grids.
- Tests: in-process 10 new tests (match + mutation for each), on
  realistic worlds (smooth heights, mountains, water, four players'
  land with areas, sparse flags; evolving: placed sites change later
  cases). Full in-process run: 347/347. Emulator: 5 new specs,
  0 mismatches, every live block covered (CheckBuildingSite: 8 dead
  blocks of the size-class chain only reachable with amount 0, and the
  empty-border path, which no layout has, exempt). Self-test 21/21.
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK (run twice). Calls: CheckBuildingSite 2,745,
  AddBuildingSite 2, IsFreeCastleSite 2; PlanSiteLevelling counted 0
  (only called from our CheckBuildingSite, which calls ours directly);
  IsGoodStartPosition 0 (this map has fixed start positions).
- Game runs now use the lock directory
  Settlers3Ultimate/s3re-game.lock (another agent runs games in
  parallel in a worktree): mkdir it (retry every 30 s), owner.txt with
  "batch-agent" and a time, no S3.EXE running; remove it after the run;
  stale after 2 hours with no S3.EXE.

### 2026-11-09 (35): batch 27 (44 functions: assertions, lobby buffers, strings, small helpers)

- Batch 27, all verified (none unverified):
  - win32_errors.cpp (new): Win32::CProgrammingError 0x614eb0,
    CAssertmentFailed 0x612a20 and its text function (vf01, our name
    Describe) 0x612e80, the assert thrower 0x6119b0 (48 callers),
    COutOfMemory 0x6124a0 and the out-of-memory thrower 0x610960 (was
    "ThrowError"; it is called where operator new returned null).
  - msvc6/string.cpp: the twin of ConcatChars 0x437480, the
    default-allocator substring constructor 0x408cc0 (allocator byte = low
    byte of the source's address), compare(const char*) 0x40a0e0.
  - lobby_memory_block.cpp (new): Lobby::CMemoryBlock Size 0x601270 (a
    4-byte body: Detours hooks it through the nop padding), Reserve
    0x601280 (+8 keeps the unrounded size, sic), Append 0x601170,
    AppendBytes 0x6011c0, At 0x600ee0, Equal 0x600ea0, copy constructor
    0x600e40, destructor 0x600e70; CLMGeneric SetHeader 0x603270,
    constructor 0x601e80 (24 callers), Equal 0x6027d0, destructor 0x602190.
    The catch(...) blocks that log and rethrow are SEH filters with the
    same DebugLog.
  - ui_static_text.cpp (new): CStaticText constructor 0x41c3e0 and
    SetStyle 0x41ca60 (both needed by the tooltip opener 0x418550).
  - watcom/string_vector.cpp (new): WCValVector<String>::resize 0x40a580
    (23 callers). Decided: the "allocator byte from the caller's stack"
    was a misreading; it is the low byte of the argument n (same stack
    slot), so it is reproduced exactly.
  - flood_fills.cpp: FloodSetWord16RoomyTiles 0x51d2b0 (word +0x16 over
    marked tiles with room, step 0x51d000); this makes the area set-up
    0x51a580 READY.
  - ai_evaland.cpp (new): the shared land evaluation object's destructor
    0x553fe0 and Release 0x553dc0 (refcount 0x7e0568, instance 0x7e056c).
  - framework_small.cpp (new): Watcom intrusive list destructor 0x60b5a0
    (30 callers) and insert 0x60b430, int vector constructors 0x4376b0 /
    0x437730 and destructors 0x414590 / 0x458590, Lobby_ScaleBy4 0x44c450,
    CWin32Handle::Set 0x60bf00, CMemoryBlock::operator= 0x600e80,
    CRegistryKey 0x616430, CEvent 0x60c510, 0x5da3a0, wide-string helpers
    0x418fb0 / 0x428880, GfxData frame/animation pointers 0x5fac70 /
    0x5faaf0, CLMMessageBlock copy constructor 0x601470.
- Rule (CLAUDE.md, "Allocator bytes of MSVC 6.0 strings"): an allocator
  byte that shares a stack slot with an argument is reproduced; one from an
  uninitialized local is 0 when the string is freed before returning, and a
  documented known difference (ignore_bytes + self-test pairing) when it
  survives (only 0x612e80's result so far).
- Emulator harness: `Spec.max_instructions` (the whole-map roomy flood
  needs more than 20M instructions in our debug build). New self-test
  pairing for the ignored allocator byte.
- Known differences: the throwers have no exception frame (the
  out-of-memory message string leaks, as with ThrowDataError); Describe's
  result allocator byte; Reserve/AppendBytes log during the first SEH pass
  instead of in the handler.
- Tests: in-process 337/337; emulator: 44 new specs, 0 mismatches, every
  live block covered (dead inlined-string blocks and catch handlers exempt
  with reasons). Full suite 446 functions, 0 mismatches; it reported 2
  with incomplete coverage, from a run that started before the last
  exempt/cover_until fixes of this batch; every batch-27 spec group
  (Lobby_, String_, Win32_, CStaticText, StringVector, AI_, Flood, Gfx,
  WCI, UI_) was rerun afterwards with full coverage, but the full suite
  was not rerun - do that first next session. Self-test 21/21.
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK, 205 of 448 replacements called; 21 of the 44 new
  ones (GfxData_AnimationPointer 13.6M, WCIntVector_Construct 2,547,
  CWin32Handle::Set 218, FloodSetWord16RoomyTiles 73, String_CompareText
  22, ...). Not called: the assertion/out-of-memory classes and throwers,
  most CMemoryBlock/CLMGeneric members (lobby), CStaticText::SetStyle,
  CEvaLand destructor, and a few helpers. Counts in the inventory notes.
- Frontier (all game code): READY 1,305 -> 1,318, NEAR 1,057 -> 1,074;
  simulation range READY 253 -> 253, NEAR 60 -> 59.

### 2026-11-09 (34): batch 26 (45 functions: exceptions, surfaces, MapEffects, helpers)

- Batch 26, all verified (none unverified):
  - win32_exceptions.cpp (new): Win32::CException 0x611a20 (message
    string by an inlined assign; allocator byte = low byte of the hidden
    mostDerived argument), CRunTimeError 0x614c60, Lobby CDataError
    0x6003b0, Lobby_ThrowDataError 0x5ffcc0 (text + ", file " + file +
    ", line " + itoa(line), built twice, thrown as new CDataError; 102
    callers).
  - directx_surface.cpp: CSurface::Release (vf01 0x5bf2c0), ~CSurface
    0x5bf240 and its deleting destructor 0x5bf220, ~CLandscapeSurface
    0x54be70 and 0x54be40.
  - map_effects.cpp: the effect table's FindFreeSlot 0x545ee0 (DebugLog
    "EFFECT: Effect overflow" at 5000), CellOfPosition 0x545eb0 (256-pixel
    blocks), LinkIntoCell 0x545df0, Add 0x5445e0, and eight spawn functions
    (0x5450d0, 0x545120, 0x544f20, 0x545070, 0x544f80, 0x544dc0, 0x544e70,
    0x545860) that build records with the make functions and add them.
  - ai_small_helpers.cpp (new): 0x551780, 0x551760 (passes the caller's
    EDX upper half), EvaLand grid reset 0x554070 and cell of tile
    0x554770, TileCentre 0x554880, TileByte8 0x599570, BlockCentreByte8
    0x554850, BuildingIfUsed 0x58e1c0. ui_state.cpp:
    CLogicThread::ClearPendingUiRefresh 0x53f530.
  - framework_helpers.cpp (new): 14 small constructors/clean-ups
    (CPlayerIndex, CMemoryBlock, CFile, CThread, CWin32Handle::Close
    (CloseHandle), CPlayer::Clear, lobby/net initializers that store the
    top byte of ECX as an allocator byte, ...) and the destructor
    NetHelp_Destroy_49ec80 (26 callers).
- Function start 0x545f30 (static initializer entry Ghidra merged into
  0x545ee0) added to re/extra_functions.tsv (kind manual) and the
  inventory.
- Emulator harness: CloseHandle API probe; `Spec.new_fails_size` (only
  allocations of one size fail: reaches the "exception object is null"
  path after the strings were built). 2 new self-test pairings (API probe
  vs delete; effect-table ignore_bytes).
- Known differences: Lobby_ThrowDataError leaks the four temporaries of the
  thrown message (the original's unwinding frees them; fatal-error path
  only); AI_TileByte8 returns 0 in the upper half of EAX off the map (the
  original keeps the caller's; callers use AX); the CSurface destructors'
  EAX is whatever ~CObject leaves (unused).
- Tests: in-process 321/321; emulator: 45 new specs (full suite 405
  functions, 0 mismatches, 0 incomplete coverage), every
  live block covered (dead inlined blocks of 0x611a20 and 0x49ec80 exempt
  with reasons); self-test 20/20.
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK, 188 of 404 replacements called; 21 of the 45 new
  ones (AI_BlockCentreByte8 166,380, MapEffects_CellOfPosition 136,011,
  AI_TileByte8 59,231, CWin32Handle_Close 367, ...). Not called: the
  exception constructors except CRunTimeError, ThrowDataError, MapEffects
  Add/FindFreeSlot/LinkIntoCell and all spawn functions, and a few lobby
  helpers. Counts in the inventory notes.
- Frontier (all game code): READY 1,255 -> 1,305, NEAR 1,111 -> 1,057;
  simulation range READY 252 -> 253, NEAR 77 -> 60.

### 2026-11-09 (33): batch 25 (33 functions: DirectDraw, UI, AI, simulation)

- Ghidra missed the function start 0x582540 (a static-initializer table
  entry right after NoOp_ret4 0x582530). `re/extra_functions.tsv` now has
  rows of kind `manual` (added by hand with evidence; `tools/rtti.py scan`
  keeps them); with it, trivial.py recognises 0x582530 and the vf27
  members below became READY.
- Batch 25, all verified (none unverified):
  - directx_surface.cpp (new): DirectX::ThrowIfDDFailed 0x405d10 (throws
    CDirectDrawException for hr < 0), ThrowIfDPFailed 0x5bb890 (DirectPlay,
    hr != 0), CSurface::CheckResult 0x5bf2e0 (42 callers; lost surface ->
    owner's restore), DDBlt 0x5bf0c0, DDBltFast 0x5bf130.
  - screen_element.cpp: the "enabled changed" vf27 of CScreenGroup 0x4177f0,
    CControl 0x418520 (closes the tooltip), CGroupControl 0x42a000 (25
    trivial thunks forward to them), and the background fill vf11
    0x415b60 (+0x04 is the fill colour, +0x1f "transparent") with the
    group's 0x417460 and 0x429e50.
  - msvc6/string.cpp: compare(pos, n, const char*, count) 0x40a140.
  - ai_helpers.cpp: CountBuildings 0x59dac0 (a non-zero area counts every
    building, sic), AreaAlongRow 0x5996c0, List32Add 0x551910,
    GridCellWrapped 0x554730, GridSumAround 0x554530, ResetAgentData
    0x55b770, ClearGlobals7e0568 0x553e00, ListFirst 0x559260.
  - graphics_helpers.cpp: GfxData::FrameOffset 0x5faaa0 (78 callers),
    Render::PutPixel16 0x4c7ac0, Render::Entry204 0x4c7ab0.
  - misc_helpers.cpp (new): GameParams::CopyRectB0 0x437400,
    Watcom::CopyByte 0x4584f0, Lobby::EqualField4 0x606ac0,
    Picture::FreeIfBoth 0x5aa0a0 (CRT free).
  - logic_helpers.cpp (new): GameWorld::WearPath 0x51b7f0 (traffic 12 on
    grass -> worn path 0x1c; neighbours' grass variants smoothed to 0x10),
    QueueMarkedTileWithRoom 0x51d000, SetSettlerAnimation 0x50e2c0
    (table 0x6a8060[kind * 4 + race], frame count from GfxData),
    CLogicThread::RemoveSettlerFromGroups 0x5428e0; map_effects.cpp:
    MapEffect::PositionAt 0x544210 (linear move with a parabolic hop),
    MapEffects::SetMapSize 0x544320.
- Emulator harness: COM probes (`Spec.virtuals` options "com": ECX not
  recorded, "returns": EAX from a function, e.g. HRESULTs), partial
  pointer contents ((offset, size) pairs, for DDBLTFX), `Spec.callees`
  (probe S3.EXE functions that can't run in the emulator: exception
  constructors, CRT free), _CxxThrowException as a thrower (compared with
  the thrown pointer and throw info), Sleep probe. Self-test pairings for
  the COM probe (DDBlt vs DDBltFast) and the callee probe/throw (DD vs DP
  check). In-process: game C++ exceptions are caught with SEH in the test.
- Known differences: ThrowIfDD/DPFailed have no exception frame (if the
  exception's constructor itself throws, the block leaks); FillBackground
  zeroes the unused DDBLTFX fields (the original passes stack garbage);
  AreaAlongRow off the map returns 0xffff with a zero upper half (the
  original keeps the caller's; callers use AX).
- Tests: in-process 307/307; emulator: 33 new specs, 0 mismatches, every
  live block covered (dead inlined-check blocks of 0x4177f0 and an empty
  copy loop in 0x55b770 exempt with reasons); full suite 360 functions,
  0 mismatches, 0 with incomplete coverage;
  self-test 18/18.
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK, 169 of 359 replacements called; 23 of the 33 new
  ones (Render_Entry204 18.0M, CheckResult 272,664, QueueMarkedTileWithRoom
  160,422, ThrowIfDDFailed 45,356, GridSumAround 9,123, CountBuildings
  8,850, WearPath 4,536, SetSettlerAnimation 3,212, AreaAlongRow 531,
  DDBlt 102, DDBltFast 101, ...). Not called: CScreenGroup::OnEnable,
  FillBackground 0x415b60 / 0x429e50, RemoveSettlerFromGroups,
  MapEffect::PositionAt, PutPixel16, CopyRectB0, Watcom::CopyByte,
  Lobby::EqualField4, Picture::FreeIfBoth. Counts in the inventory notes.
- Frontier (all game code): READY 1,232 -> 1,255, NEAR 1,194 -> 1,111;
  trivial functions done 390 -> 433; simulation range READY 250 -> 252,
  NEAR 91 -> 77.

### 2026-11-09 (32): batch 24 (41 functions: MapEffect, UI groups, misc)

- Batch 24, all verified (none unverified):
  - map_effects.cpp: the 13 MapEffect make functions 0x543930..0x543f70
    (MapEffect_Make_<address>; argument mapping read off the push
    sequences by a script). They build the record in a stack temporary
    and copy all 0x4c bytes, so the padding bytes +0x2a/+0x2b/+0x3b/
    +0x3e/+0x3f are stack leftovers in both versions (not compared).
  - watcom/ptr_vector.cpp (new): the Watcom pointer vector used for
    CScreenGroup's children: resize 0x429a00, resize + clamp 0x437fe0,
    operator[] bounds check 0x428ee0 (layout in ptr_vector.h).
  - screen_element.cpp: CScreenGroup (= the "UiGroup" class) SetFlag1F
    0x417be0, OnMoved 0x417ab0, Draw 0x417480, HandleMessage 0x417130,
    OnMouseMove 0x4176b0, the derived copies 0x429dd0 / 0x42a030 / 0x42a180
    / 0x429e10, CScreen 0x417f60; CControl (tooltip control) DeleteTooltip
    0x4187b0, OnMessage10 0x418380, OnMouseMove 0x418430 (timeGetTime
    through the import 0x655358), OnMouseEnter 0x4184b0, OnMouseLeave
    0x4184e0; CGroupControl 0x429e80 / 0x429ec0 / 0x429f50 / 0x429f90;
    CStaticControl ctor 0x41c3c0.
  - win32_classes.cpp: DirectX::CSurface ctor 0x5bf200. ai_helpers.cpp:
    AI_BuildingArea 0x599610, AI_FreeTileArea 0x58b480 (second AI world
    pointer 0x7e7b60). area_piles.cpp: GameWorld::CreatePile 0x504420.
    ui_state.cpp: CLogicThread::UpdateGroupMenu 0x542990 (menu +0x2d298
    for the ten settler groups at 0x7ad620).
- Known difference: CScreenGroup::HandleMessage returns an uninitialized
  stack byte in AL when the captured child declines a message; ours
  returns 0 (not compared on that path, documented at the function).
- Emulator harness: `Spec.ignore_bytes` (with a self-test pairing that
  differs only next to the padding: 0x5439a0 vs ours 0x543e80),
  `Spec.virtual_effects` (probed virtual calls can change memory; used to
  shorten or blow up the group's child count so the inlined bounds checks
  run), `Spec.new_fails` (operator new returns null), timeGetTime probe.
  Dead inlined-bounds-check blocks are exempt with reasons EMPTY/NEG/LEN0
  at the specs. In-process: the screen element harness got 19 more
  operations, child calls that change the child count, and a fake clock
  in S3.EXE's timeGetTime import.
- Tests: in-process 285/285; emulator: 41 new specs, 0 mismatches, every
  live block covered; full suite 327 functions, 0 mismatches, 0 with
  incomplete coverage; self-test 16/16.
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK, 147 of 326 replacements called; 16 of the 41 new
  ones (AI_BuildingArea 12,324, PtrVector_Index 785, CreatePile 86,
  CControl_OnMouseMove 39, PtrVector_Resize 18, DeleteTooltip 14, CSurface
  5, ...). Not called: the 13 MapEffect make functions, UpdateGroupMenu,
  CScreenGroup HandleMessage/OnMoved/SetFlag1F (+ copies), CControl
  OnMessage10/Enter/Leave, CGroupControl OnMessage10/Leave,
  PtrVector_ResizeClampLength. Counts in the inventory notes.
- Frontier (all game code): READY 1,231 -> 1,232, NEAR 1,414 -> 1,194;
  trivial functions done 177 -> 390 (forwarders to the group members);
  simulation range READY 261 -> 250, NEAR 78 -> 91.

### 2026-11-09 (31): batch 23 (64 functions: framework, AI, UI)

- Batch 23, all verified (none unverified):
  - game/win32_classes.cpp (10): Win32::CObject ctor 0x610320 / dtor
    0x610330 / deleting dtor 0x60bfc0, CWin32Handle 0x60be60, CWaitable
    0x60bf50, CWindowBase 0x60f960, CMessageQueue 0x60d690,
    DirectX::CSimpleSurface 0x5befb0 / 0x5befe0, CDirectSoundBuffer
    0x5c1f70.
  - game/ai_helpers.cpp (12, Rainer): AI::SetCurrentPlayer 0x551a30 (the
    AI context globals, now in re/globals.csv: g_aiWorld 0x7e3408,
    g_aiPlayer 0x7e3130, g_aiPlayerData 0x7e2eb0, ...), WordListInsert /
    Remove 0x551970 / 0x5519b0, IsOnMap 0x572090, ClampToMap 0x572050,
    AreaGoodsAmount 0x59dc10, GetBuilding 0x58e170, RecordBestCandidate
    0x58ec50, the CEvaLand grid cell / free 0x554700 / 0x554040,
    CopySixBytes 0x55a420, SetWord4 0x55ca60.
  - game/graphics_helpers.cpp (5): Render::PackColour 0x4c7b00,
    GfxData::SpriteWord 0x5fad20, GfxData::SetDword 0x5fc540, Point16
    0x5fdab0, LogicRecord24 0x5437b0; map_effects.cpp: MapEffect::SetLinks
    0x544290 (the effect records are in doubly linked lists).
  - game/screen_element.cpp (36): CScreenElement (Dirk\dialog.cpp) layout
    and 24 members (constructors, destructor, rect, SetRect/MoveBy,
    SetParent, focus, Invalidate, message entry/WantsMessage/dispatch
    jump table/TrackMouse, drawing), six dialog-global getters
    0x416870..0x416c50, and the group class reached through a virtual base
    (vbptr at this-0x7c): WantsMessage 0x417100, SetFocus 0x417650,
    KillFocus 0x417680, plus the forwarders 0x429d70, 0x429df0, 0x429fd0.
    4-byte functions (0x4156d0, 0x415830) hook fine (Detours uses the
    padding after them).
- Emulator harness: `fastcall` convention (args[0] = ECX, args[1] = EDX);
  virtual-call probes (emu.FAKE_VTABLE: each slot records slot, ECX and
  arguments; stack-pointer arguments by contents; return values 0 / 1 /
  random per call; slots declared per spec in `Spec.virtuals`, undeclared
  ones are spec errors); every import of S3.EXE and s3re.dll is bound to
  an API probe, IntersectRect / IsRectEmpty / PtInRect implemented, others
  are spec errors. The in-process UI test uses a fake vtable of recording
  stubs the same way and runs original and ours on the same buffer
  (snapshot/restore), so object pointers compare directly.
- Tests: in-process 276/276 (10 new: Win32Classes_*, AiHelpers_*,
  GraphicsHelpers_*, MapEffect_SetLinks_*, ScreenElement_*); emulator 64
  new specs, 0 mismatches, every block covered; full suite 286 functions,
  0 mismatches, 0 incomplete; self-test 15/15 (new: a wrong virtual slot,
  a wrong API call).
- Whole-game check (scripted-seed127.bin, 3,000 ticks, against the
  original): REPLAY OK, 136 of 285 replacements called; 46 of the 64 new
  ones (e.g. GfxData_SetDword 774M, Point16 116M, AI_GetBuilding 159k,
  AI_GridCell 115k, AI_AreaGoodsAmount 27k, AI_SetCurrentPlayer 9k, the
  UI ones at start-up). Not called: AI_ClampToMap, Render_PackColour,
  MapEffect_SetLinks, Win32_CObject_DeletingDestroy, CSimpleSurface(4),
  ContainsPoint, DeletingDestroy, IntersectRects, IsQuery78Zero,
  KillFocus, MoveBy, SetFlag1F, SetFocus, WantsMessage, two dialog
  getters, CopyGlobals, UiGroup_WantsMessage_429df0. Counts in the
  inventory notes.
- Frontier (all game code): READY 1,144 -> 1,231, NEAR 1,550 -> 1,414;
  trivial functions done 66 -> 177 (forwarders whose targets are now
  done); simulation range READY 261, NEAR 78.
- Not done: the 13 MapEffect make functions (0x543930..): they copy a
  stack temporary with uninitialized padding into the result, so the
  bytes differ between runs; needs an "ignore these bytes" spec option.

### 2026-11-09 (30): trivial functions counted as done; whole-game check; batch 22

- Trivial functions (user decision, item 2 of the evaluation): new
  `tools/trivial.py` finds bodies that are provably trivial by their bytes
  (rule in CLAUDE.md: `ret [N]`, constant return, `jmp`, this-adjusting
  and vtordisp thunks). 707 in game code (leaf 7, constant 17, forward
  683); `apply` marked 705 rows `identified` with a "Trivial, proven by
  its bytes (...)" note (DebugLog and max_size were already done).
  `frontier.py` counts them as done (forwarders once their target is;
  `--no-trivial`): all game code READY 1,029 -> 1,123, NEAR 1,609 ->
  1,542; simulation range READY 251 -> 253, NEAR 95 -> 93. Only 66 of the
  707 are done today, because most forwarders (635 vtordisp thunks) jump
  to unverified UI virtuals (e.g. 0x429d90 -> 0x417680, 0x429db0 ->
  0x418800 `mov al,1; ret`, itself trivial).

- Whole-game check for batches 15-21 (`check_replay.py --recording
  recordings/scripted-seed127.bin --against-original --ticks 3000`, run
  unattended): REPLAY OK, traces identical to the original over 3,000
  ticks; 79 of the 182 replacements were called. New
  `tools/record_call_counts.py` wrote the counts from s3re.log into the
  notes of the 64 rows that still said "not run yet" or had no
  whole-game note: 37 called (all 12 std::string core members, e.g.
  _Tidy 2,034, assign_substr 48,394, plus 25 simulation functions such as
  CreateSettler, AddGoodsToPile, BlockTile/UnblockTile, TileShade), 27 not
  called (e.g. the flood fills / region splits, SendNearestSettlerTo*,
  FetchGoodsToTradeBuilding, the overlays, String_TidyFree, MaxSize).

- Batch 22 (39 functions; all verified, none unverified):
  - msvc6/string.cpp, 16 std::string members: string(x, pos, n) 0x4078a0,
    string(const char*) 0x407a50, string(n, c) 0x5f3bf0, erase(pos, n)
    0x407b10 (373 call sites), operator=(const char*) 0x409a90, assign(n,
    c) 0x41f430, assign-or-empty helper 0x413d70 (null -> the text at
    0x7a7868), _Freeze 0x414490, operator[] 0x4142d0, operator+ (string,
    string) 0x409e60 / (const char*, string) 0x409f90 / (string, char)
    0x421aa0, and the __fastcall concat helpers 0x4077f0, 0x408e50,
    0x43d8e0 (a twin), 0x420cb0.
  - game/string_members.cpp (new), 18 game-class functions the survey had
    filed as std::string::sub_*: nine destructors that only destroy a string
    member (0x411980, 0x441740, 0x450ae0, 0x455170, 0x4581a0, 0x459440,
    0x45f060, 0x499470, 0x49a070; several only reached from unwind
    funclets) plus 0x5e1b10 (two strings), setters 0x412130/0x4181f0,
    operator= 0x4499e0 / 0x5be000 (session description, 80-byte
    DPSESSIONDESC2 + name) / 0x5ed590 (lobby record), constructors
    0x5bb0b0 (session description from a DirectPlay record), 0x5b6790
    (GUID + two names) and Win32::CRegistryValueInfo 0x6161e0 (name passed
    by value). The old 0x617350 "constructor" was renamed Unknown_617350.
  - msvc6/exceptions.cpp (new), std::logic_error what 0x559630,
    ~logic_error 0x5597e0, its deleting destructor 0x5597c0, copy
    constructors of logic_error 0x559640 and out_of_range 0x559850. Not
    reimplemented (they throw, never return): bitset::_Xran 0x559550 and
    its copies 0x58b520/0x596570, the _Doraise virtuals 0x5597a0/0x559830
    (named, identified).
  - Tests: in-process 266/266 (4 new: StringMembers_*, LogicError_*; the
    String_Operations test got 16 more operations); emulator: 39 new specs,
    0 mismatches, full coverage of live blocks (dead blocks listed at each
    spec with a reason code DROP/XLEN/CLEARED/UNSHARED/DESTROY/NPOS; two
    globals presets reach the copy paths: a non-empty text at 0x7a7868 and
    a full count on the static empty string); self-test 13/13 (new: a
    destructor against the one for another offset). `run.py
    --all-uncovered` lists every uncovered block. Full emulator suite: 222 functions,
    0 mismatches, 0 with incomplete coverage (globals presets must always
    write their value: a global keeps what an earlier case wrote).
  - Found: an embedded zero (assign(n, '\0')) makes the original's
    erase() crash when the string is shared: _Split re-copies by strlen,
    so the length shrinks under the running erase (memmove with a negative
    count). Faithful in ours; the in-process test avoids zero characters.
  - Whole-game check with batch 22 (same recording, 3,000 ticks): REPLAY
    OK, 90 of 221 replacements called. Batch 22 called: FromSubstr 221,
    FromText 215, Erase 212, Freeze 192, ConcatString 330, LobbyRecord_Assign
    16, ConcatCharsLeft 8, ConcatChar 4, AssignText 2, AssignTextOrEmpty 2,
    GuidNames 2, FromRepeat 1; the other 27 not called (all destructors,
    setters, exceptions, operator+ variants, At, AssignRepeat). Counts are in
    the inventory notes.
  - Frontier (all game code): READY 1,123 -> 1,144, NEAR 1,542 -> 1,550.

### 2026-11-09 (29): evaluation, unverified convention, batch 21 (std::string)

- Evaluated where reimplementation pays off (ranked list under "Current
  focus"). Top: the MSVC6 std::string core, which blocked hundreds of
  functions.
- Convention for reimplementations without evidence: `S3RE_HOOK_UNVERIFIED`
  (HookKind::Unverified, installed only with `s3re_launcher --unverified`
  / S3RE_UNVERIFIED), status `reimplemented`, hook `unverified`.
  `inventory.py check` now enforces verified<->replaced and
  reimplemented<->unverified; `stats` prints a "Reimpl." line;
  `frontier.py` counts reimplemented as done (`--verified-only` for the
  strict view). No function uses it yet: batch 21 is fully verified.
- Emulator harness (tools/emutest): fake heap (operator new/delete as a
  bump allocator in the world area, calls compared), std::_Xlen/_Xran end
  the run as a throw (compared; stack/registers then not compared), FS
  through a GDT so SEH prologues run, `Spec.edx` (fastcall),
  `Spec.cover_until` (code past a false function start) and
  `Spec.exempt_blocks` (dead or catch-only blocks, reason at the spec).
- Batch 21 (13 functions, msvc6/string.cpp): std::string _Tidy 0x402170,
  _Tidy(true) 0x401d20, max_size 0x402260, _Copy 0x402270 (+ its
  continuation 0x4022f0), _Grow 0x401f80, _Split 0x4020a0 (was misnamed
  assign_cstr), assign(const char*, n) 0x4021c0, assign(string, pos, n)
  0x401d60, ~string 0x401b60 (erase() then _Tidy(true)), the (const
  char*, n) constructor 0x401a10, the default constructor 0x407880,
  operator+(string, const char*) 0x402380 (was Unknown_sub_402380), and
  the fastcall concat helper 0x401c70 (ECX = this, EDX = left).
  Exception paths: ours has no unwind frames, so temporaries leak if
  _Xlen/_Xran throw (fatal-error paths only).
- Tests: in-process String_Operations_MatchOriginal (random operation
  sequences on six strings, real heap, compares fields, text, count bytes
  and buffer sharing) + its mutation test; all 262 in-process tests
  pass (2 of them new; the suite counts tests, not functions). Emulator: 14 String_* specs (incl. _Eos,
  which had none), 0 mismatches, every live block covered (dead and
  catch-only blocks exempted with the reason at each spec: 15 blocks; one
  _Xlen needs a 4 GB string); self-test 12/12 (new pairing: _Tidy(true)
  against ~string). Full emulator suite after the harness changes: 183
  functions, 0 mismatches, 0 with incomplete coverage.
- Found: the 1,966 static string initializers run through our
  String_FromChars at start-up (call counts in --test mode), so these
  replacements are exercised before WinMain.

### 2026-11-09 (28): function survey merged

- A survey classified every remaining function (`tools/survey_functions.py`,
  `tools/survey_lib.py`, method and findings in `re/function_survey.md`),
  merged with `tools/merge_survey.py` (never changes existing rows):
  `re/functions.csv` now has all 9,836 known functions (was 1,685, 17%).
  Understood 46.6% (mostly 4,286 compiler stubs: 1,966 `std::string`
  static initializers, 2,271 `atexit` registrations, thunks); 3,771 rows
  are only `classified` (subsystem by source file, call graph, imports,
  vtables, world fields), 90 have subsystem Unknown. Confidence is in the
  notes (high/medium/low); treat low/medium names as provisional.
- Findings: the static-initializer blocks mark the end of each .obj
  (`re/obj_units.csv`, 73 units; boundaries match UpdatePhase2,
  UpdateSettlers, CGameData::CGameData, ExecuteCommands, ...); 243
  functions push an `E:\Siedler3\...cpp` path, so `re/source_files.md`'s
  claim that no code references the paths is wrong (to correct); zlib and
  libpng are linked in (0x5b2fb3..0x5b50ad, subsystem Picture.zlib,
  category game for lack of a third-party category); the source-file ranges
  look shifted around the DirectX wrappers (open question, noted per row).
- The survey files themselves landed in the batch-20 commit 1f5e72c (that
  agent's `git add -A` picked them up while the survey was finishing); they
  were complete, so no history rewrite.

### 2026-11-09 (27): batch 20

- Earlier today, separate commits: fb4ec1b added `tools/frontier.py` (ranked
  READY/NEAR/BLOCKERS lists of functions whose callees are verified);
  31417fc mapped the world object (it is class `CGameData`, 0x153A128
  bytes, vtable at +0): `re/world_layout.md`, `re/structs.md`,
  `re/proposed_structs.h`, `tools/world_fields.py`.
- Part A: 0x401a10 is the MSVC6 `std::string` constructor from (const
  char*, n) (strlen, _Grow, two assigns); 1,966 static-initializer stubs
  call it (`push -1; push text; mov ecx, global; call; ret`). 0x401b60 is
  the `std::string` destructor (inlined erase + _Tidy; 2,358 call sites in
  end-of-scope sequences). Both `stl`, identified. `tools/frontier.py` now
  hides initializer stubs by shape (1,968 in all game code, 749 in the
  default range), lists identified library functions in a LIBRARY section
  and has `--library-done`. CLAUDE.md: entries for frontier.py and the
  world-layout files (and the world object is no longer called
  non-polymorphic).
- Batch 20 (12 functions, list under "Current focus"): in-process
  260/260 (21 new incl. 9 mutation tests); emulator specs 12/12 with full coverage; full emulator suite
  169/169, self-test 11/11.
- Found: area +0x8 is the list of empty piles (goods 0xff); the NGO bytes
  at world+0x1195dcd; the MapEffect record layout (structs.md).
- Skipped: the 13 MapEffect make functions (mechanical, next batch);
  0x5437b0/0x51e650/0x53f530/0x523540 (still unclear objects/fields);
  0x50cf50 (too large for a batch).

### 2026-11-09 (26): batch 19

- Batch 19 (12 functions, list under "Current focus"): in-process 239/239
  (19 new incl. 7 mutation tests); emulator specs 12/12 with full
  coverage; full emulator suite 157/157, self-test 11/11.
- Found: SettlerStartHealth's EAX upper half differs by path (race 3:
  type * 4, i.e. 0; else settler << 6); the emulator caught my first
  version.
- Test pitfall: building positions are words, and the original adds the
  extra-tile offset to the zero-extended word, so a position that would
  be negative (cy < dy) reads tiles far off the map: tests keep cy >= 8.
- Test pitfall: ReleaseBuildingExtraTiles does not check for an unset ship
  position (0xffff) the way TakeBuildingExtraTiles does; tests only use
  set ones for it.
- Test pitfall: a crashing in-process test leaks its WorldPair (no
  destructors after the SEH catch), and later tests with big worlds then
  crash too (address space); look at the first CRASH only.
- Several splits in one call need connected byte-10 regions (the
  extra-tile tests use one region over the whole map); the release tests
  block the tiles with the original BlockTile first, so the states are the
  game's own.

### 2026-11-08 (25): batch 18

- Batch 18 (12 functions, list under "Current focus"): in-process 220
  tests all pass (24 new incl. 12 mutation tests); emulator specs 12/12
  with full coverage; full emulator suite 145/145 (0 mismatches, full
  coverage), self-test 11/11.
- Tooling: DebugLog from our DLL is logged ("DebugLog from s3re.dll+RVA
  (replacement)", plus the game callers each time); the batch-13 note is
  corrected.
- Test pitfall: MergeAreaContents leaves the merged area's list heads as
  they were, so joining a second, disconnected piece of the same area
  links its lists twice and a later list walk loops for ever (in the
  original too). Area tests for joins use connected stripe areas
  (SetUpAreaMap stripes / area_map(stripes=True)). Likewise, every list of
  an area that a function walks must be set up (random lists cycle).
- Test pitfall: piles must lie on map tiles whose area record is inside
  the test world (PileIncAmountLeaving unlinks from the tile's area).

### 2026-11-08 (24): batch 17

- Batch 17 (9 functions, list under "Current focus"): in-process 196/196
  (18 new incl. 7 mutation tests); emulator specs with full coverage.
- New check: DebugLog arguments are compared (emulator: hook on 0x428720
  counts the format's conversions; in-process: DebugLogRecorder).
- Found: DebugLog calls made from our DLL are captured but never written
  to s3re.log, because LogMessage only logs call sites inside S3.EXE's
  code (the batch-13 claim that replacements keep the diagnostics is
  wrong in practice; fix by also accepting sites in s3re.dll).
- Test pitfall: region splits free an id when a tile had no neighbour in
  its region; with random ids shared by separate stretches, the freed id
  is handed out again while in use and the flood fill loops for ever
  (in the original too). Tests for chains of splits label each connected
  stretch with its own id, as in the game.
- The emulator calls the spec's argument generators in order, so they can
  share state (line_args in specs.py correlates end points).

### 2026-11-08 (23): batch 16, full emulator suite

- Batch 16: AddGoodsToPile (0x505650).
- Full emulator suite: 124/124, 0 mismatches, full coverage; self-test
  11/11. It first failed because a file-local helper was named NeighbourX
  like a replacement: the emulator finds our functions by name in
  s3re.map, so helper names must not collide with replacement names.

### 2026-11-08 (22): whole-game check for batches 12-14, batch 15

- Whole-game check (scripted-seed127.bin, 3,000 ticks): REPLAY OK with
  all 119 replacements, 51 called; counts in the inventory (e.g.
  RandomBelow6 128,668, AddTilePileToArea 6,371, SetSettlerTarget 3,342,
  AddBuildingGoodsRequest 250, UpdateAllBorderFlags 1). The map
  generation scatterers were not called (the map comes from a file).
- Call counts only count calls that go through the hook, i.e. from
  original code. Callees that our replacements call directly (e.g.
  IsInsideMapBorder from UpdateBorderFlagsAround, the flood-fill steps)
  now show fewer or no calls; their earlier evidence still stands.
- Batch 15 (4 functions, list under "Current focus"): in-process 177/177,
  emulator 4/4 full coverage.
- Test pitfall: region merges look one tile beyond the tiles they fill;
  near the map edge the original floods off the map (real maps have a
  border), so test tiles must stay 3 tiles inside.

### 2026-11-08 (21): batch 14 (9 functions)

- Region merges, the area flood fill, goods-request list add/remove,
  settler placement, terrain growth, the all-tiles border pass, camera on
  the local player. In-process 171/171 (11 new incl. 2 mutation tests);
  emulator 9/9 with full coverage.
- MergeTileByte10Regions returns the neighbour count in EAX, its word-16
  twin returns 0 (different stack slot loaded last); the in-process test
  caught my first version.

### 2026-11-08 (20): batch 13 (11 functions)

- Map generation scatterers, building input slots, god-event mana check,
  pile-to-area link, player presence query (list under "Current focus").
  In-process 160/160 (15 new incl. 4 mutation tests); emulator specs 11/11
  with full coverage.
- First ScatterObjects version blocked tile +0xe instead of +0xa (the old
  0x67440-based offset); the in-process test caught it, after the test
  landscape was made patchy enough for placements to happen (uniform
  8x8 terrain patches, few objects and blocked tiles).

### 2026-11-08 (19): whole-game check for batches 9-11, batch 12 (18 functions)

- Whole-game check (scripted-seed127.bin, 3,000 ticks, original vs ours):
  REPLAY OK, 40 of 81 replacements called. Call counts written into the
  inventory notes of batches 9-11 (12 of their 22 functions were never
  called; e.g. QueueMarkedTileTerrain5To7 486,138 calls,
  ReplaceTileWord16AndQueue 900,054, QueueMarkedTileNoOwner 314,910).
- Batch 12: 18 functions, mostly callers of already replaced ones (flood
  fills over the tile ring, terrain spreading, border flags, settler
  targets, game-end counts). In-process 145/145 (23 new tests incl. 6
  mutation tests); emulator 18/18 full coverage; self-test 11/11.
- emutest: "logicthread" convention (fake CLogicThread at world+0x1f80000
  whose +0x3a0 is the world) and `scratch(n)` pointer arguments
  (world+0x1f90000 + n*0x1000), both inside the lazily random, compared
  world area.
- Pitfalls: `near` is a Windows macro (don't use it as a name). The
  flood fills loop for ever when the new value equals the old one; the
  first in-process test set-up could produce that (start tile not `old`)
  and hung the test run. Big emulator flood cases (101x101 map, needed to
  cover the ring wrap) take ~14 s each; keep them rare.

### 2026-11-08 (18): batch 11 (2 leaf functions, short session)

- Replaced 0x51c560 and 0x51c820 (conditional tile-field replace + push
  onto the tile ring; flood-fill steps). In-process tests incl. a mutation
  test, emulator specs with 4/4 blocks covered. No game run this session.
- Next: whole-game check for batches 9-11, then the flood fills
  0x51c6c0/0x51c8a0 themselves, or map-file loading.

### 2026-11-08 (17): original source files

- Checked for debug info: none (no debug directory, no PDB or map file).
- Found 57 `E:\Siedler3\...` source paths and mapped them to code ranges
  through the strings stored after each path (`tools/source_files.py`,
  `re/source_files.csv`). About 88% of string references agree with one
  monotone file order. Known functions land in the expected files (e.g.
  ExecuteCommands in LogicHandleNet.cpp, CGameThread::Main in
  Gamebase.cpp).
- Wrote `re/source_files.md`: method, limits, link order, translations of
  the folder/file names and of the German debug texts.
- Pitfalls found on the way: count only string literals (globals are
  shared and pulled LogicInit.cpp over half the logic); one vote per
  function; Latin-1 strings, but don't glue a preceding 0xFFFFFFFF global
  onto a string.
- Reorganizing our sources after the original layout is postponed until
  the full layout is planned.

### 2026-11-08 (16): batch 10 (5 leaf functions, short session)

- Replaced IsNeighbourhoodTerrain, AreOffsetTilesClear,
  QueueMarkedTileTerrain5To7, QueueMarkedTileNoOwner, ClampCamera (all
  thiscall on the world). In-process tests pass (9 new incl. 3 mutation
  tests); emulator specs 0 mismatches, all blocks covered (2,000 cases
  each). Full emulator suite and whole-game check not rerun.
- Found that 0x514a00/0x514a90/0x514ae0/0x514b40 take CLogicThread in ECX;
  left for when the emulator supports that (see Current focus).

### 2026-11-08 (15): batch 9 (15 leaf functions)

- Replaced 15 world functions (list under "Current focus"). New files:
  game/building_tiles.cpp, goods_piles.cpp, world_tables.cpp,
  player_queries.cpp. In-process tests 111/111 (19 new incl. 4 mutation
  tests); emulator suite 74/74 with full block coverage; self-test 9/9.
- Record layouts learned: settlers are 0x40-byte records from 0x12a5e60
  (+0x4/+0x6 position, +0x8 state, +0x14 flags, +0x22 building); buildings
  have two tiles (+0x2/+0x4 "A", +0xa/+0xc "B") and three pile slots
  (+0x10..+0x14); goods piles are 14-byte records at 0x123885c (count at
  0x1238858; +0 goods type, +1 amount, +4 kind, +6/+8 position); tile
  +0x0 settler word, +0x2 building word, +0x8 owner, +0xa flags (0x20 =
  building). The player counters at 0x11944b8 are goods counts per type
  (RecountPlayerGoods rebuilds them at start).
- New global g_recentPositionsCursor (0x7ace60): advanced per logic
  *step*, not per tick, and it decides which slot AddToRecentPositions
  uses. If the list influences the simulation, that is timing-dependent;
  check whether world+0x1195dd4 is in the determinism hash and whether it
  matters (open question).
- First QueueEvent version was wrong (the duplicate scan stops at the
  first match); the in-process test caught it.
- Next: whole-game check (`check_replay.py --against-original`) to get
  call counts for batch 9 (at the next milestone), then continue.

### 2026-11-08 (14): progress treemap

- Added `tools/progress.py`: a treemap of all 9,836 known functions, sized
  by code bytes (distance to the next function or funclet start) and
  coloured by inventory status, grouped by category and class (unidentified
  functions by 64 KB address range). Writes `docs/progress.svg` (in the
  README) and `docs/progress.html` (stats, hover details, history per
  inventory commit). Standard library only.
- Then made `docs/progress.html` a static, hand-written page that draws the
  treemap in the browser (hover, click to zoom, history chart) from
  `docs/progress-data.js`. The script only writes the data (a `.js` file
  rather than JSON so the page also works from `file://`) and the SVG.
- Current numbers: 60 functions verified, 5,232 of 2,258,245 bytes (0.23%).
- The workflow step 7 in CLAUDE.md now includes regenerating it.

### 2026-11-08 (13): self-contained recordings

- Recording format version 2 (`src/common/recording_format.h`, shared by
  launcher and DLL): header with game seed, settings (bit 0: random races
  include the Amazons) and the -map argument. The DLL writes it when
  recording (seed from the SeedRandom hook, `game::LastSeed`) and, when
  replaying, stops the game if seed, setting or map differ. The launcher
  takes seed and map from the recording; a conflicting --seed/-map or a
  version 1 recording without --seed is refused (checked by hand: all
  three refused).
- `tools/command_log.py`: reads both versions, `upgrade` converts version
  1. `recordings/scripted-seed127.bin` upgraded (seed 1234; the version 1
  original is kept as `scripted-seed127.v1.bin`).
- `check_replay.py` passes --seed/--map only when recording (or when given
  explicitly).
- Checked with the game: a fresh 300-tick record/replay round trip
  (header written and applied, mutation detected) REPLAY OK; the upgraded
  scripted recording, replayed without --seed, original vs our code:
  traces identical over 1,000 ticks (compared by hand, see next point).
- Loose end: when the game's clean shutdown hangs ("did not finish within
  15 s"), the logic thread keeps stepping and the trace reopens as a second
  file; check_replay.py then reports "run failed (2 new trace files)"
  although the run was fine. Make run_game take the first new trace.

### 2026-11-07 (12): batch 8 (20 leaf functions)

- Replaced 20 functions (UI state queries, screen-centre tile, free-id
  search, tile areas, diagonal/slice tile marks; list under "Current
  focus"). New files: game/ui_state.cpp, id_allocators.cpp,
  map_areas.cpp, map_marks.cpp, globals.h. In-process tests 92/92 pass
  (27 new incl. 4 mutation tests); emulator suite 59/59 with full block
  coverage; self-test 9/9.
- emutest: `Spec.globals` sets S3.EXE globals per case (for
  0x730f18/0x730f1c/0x730f64; added to re/globals.csv).
- Tile layout: evidence that tile records start at 0x67444 (see next
  steps); world.h not changed yet.
- Whole-game check: first attempts crashed in the reference run (original
  code). Cause: wrong seed for the recording (see open questions), not
  our code. Found with two new diagnostics: a crash logger
  (src/s3re/crash_log.cpp: vectored exception handler, logs registers,
  memory and callers of access violations in game code) and a DebugLog
  passthrough (src/s3re/debug_log.cpp: the game's 688 debug messages,
  silent in the release build, now go to s3re.log, 5 per call site). The
  seed hook also logs the "random race includes Amazons" setting.
- With the right seed (1234): `check_replay.py --recording
  recordings/scripted-seed127.bin --against-original --ticks 3000` REPLAY
  OK with all 59 replacements; 30 of 59 called. Of batch 8: AssignTileToArea
  (8,179 calls), RemoveTileFromArea (2,092), SetTileAreaMarked (81,023),
  FindFreeId256/4096/8192 (4/7/83), ClearTileByte11Slice (448); the other
  13 (UI queries, building slots, diagonals) were not called.

### 2026-11-07 (11): emulator test harness

- tools/emutest: Unicorn-based differential harness (emu.py: PE loading,
  lazy random world, write undo, block coverage; run.py: comparison and
  report; specs.py: one spec per replacement). Linker map s3re.map added
  to the build for symbol lookup. Packages pinned in tools/requirements.txt.
- All 39 replacements match with full block coverage; the first run found
  uncovered branches in 5 functions (fixed with targeted presets).

### 2026-11-07 (10): batches 5-7, call coverage, testing strategy

- Batches 5-7 (tile neighbourhood checks, counting functions, building
  request flags): all differential tests pass (68/68).
- Added call counting to replacement hooks. The coverage run showed that
  16 of 39 replacements were never called in the scripted 3,000-tick game
  (e.g. NextSearchGeneration, all Count* functions, the SetBuildingFlag*
  functions, TileScreenX/Y), so the earlier "whole-game check passed"
  notes were wrong for them; the inventory notes now give call counts.
- Decided with the user: the whole-game replay is too slow and too
  coverage-limited as a per-batch gate. Next: an emulator-based
  differential harness (Unicorn) that runs the original bytes from S3.EXE
  and ours from s3re.dll, measures branch coverage of the original and
  checks calling-convention details; later symbolic equivalence proofs
  (angr/Z3) for loop-free functions, a shadow mode for real game data, a
  faster game clock and savegames for late-game states.

### 2026-11-07 (9): more leaf functions

- 14 more functions replaced in three batches (directions, player counters,
  settler helpers, map coordinates); each batch passed all tests and the
  whole-game check against the original. Added test/world_buffer.h.
- Some callers only overwrite AL after a call, so for those functions the
  exact EAX of the original is reproduced and tested.
- Don't rebuild while a game run is going: the link fails because the DLL
  is in use (and a rebuild between the two runs of --against-original
  would mix builds).

### 2026-11-07 (8): first simulation functions replaced

- Reimplemented and verified 5 world functions (src/s3re/game/
  world_search.cpp, statistics.cpp): 10 new differential tests incl.
  mutation tests, all 19 tests pass. Found that the statistics history
  (20 players x 36 categories x 256 samples) sits at world+0x38.
- Added original mode (`s3re_launcher --original`, `S3RE_HOOK_ALWAYS` for
  hooks that are also tooling) and `check_replay.py --against-original`.
  A scripted 3,000-tick game replayed identically with the original code
  and with ours.

### 2026-11-07 (7): scripted player input, UI state in the world

- `tools/synthetic_input.py`: random play through SendInput (verified with
  screenshots: 640x480 full screen; the build menu opens, building-site
  markers are detected in a screenshot and clicked). It produces real
  player commands.
- Replays with player input keep the RNG identical, but the world hashes
  differed. Dump diffs (`--dump-tick` now takes several ticks and dumps
  the whole hashed world; `tools/diff_world_dumps.py`) found only UI state
  inside the world: camera, menu mode/sub-pages, UI refresh flag, cursor
  mode, search generation, overlay marks (tile bytes 15/16), the tile
  redraw bit (byte 13 bit 7), the footprint check's scratch grids, a UI
  feedback list, the statistics chart. All excluded from the hashes with
  code evidence (trace format v4).
- `check_replay.py`: `--synthetic-input SEED`, `--dump-every N`; the
  mutation check now removes a player command when there is one.

### 2026-11-07 (6): commands, lockstep, record/replay

- The game's `-record` writes `Siedler3.evt` (`CEventFile`): 8-byte header
  (magic `0x47832443`, last step + 5), then 20-byte announce packets. Even
  without human input it holds about 50 commands per 1,000 ticks (computer
  player, sync checks). `-play` adds the file's commands to the live ones,
  so they run twice and the replay diverges (from tick 32).
- Single player runs a loopback network thread, `CNetBounceThread`.
  Traced the full command path: logic pushes 0x21 commands and 0x20 step
  messages on one queue; the bounce thread returns them in order; the
  executor `CLogicThread::ExecuteCommands` (`0x535990`) runs them.
- Built our own recorder/replayer on `MessageQueue::Push` (`0x4309c0`):
  `src/s3re/replay/command_log.cpp`, launcher `--record-commands`,
  `--replay-commands`, `--log-commands`; `tools/command_log.py`,
  `tools/check_replay.py`. Result: replay identical over 1,000 ticks
  (50/50 live commands matched); removing one command diverges from tick 43.
- `--exit-after-ticks` now shuts down through WM_CLOSE (needed so `-record`
  files are completed); about 1 s to exit.
- Pass-through hook on `CNetThread::OnNetAnnounce` (multiplayer only; it's
  never called in single player).

### 2026-11-07 (5): unattended runs, determinism confirmed

- The game has built-in command-line options (German help text at
  `0x6960e4`): `-map <file>` starts a map directly, `-record` / `-play`
  record and replay a "movie" (`Siedler3.evt`), `-demo` skips menus (but
  crashes with `-map`), `-debug`, `-netmon`, `-version`, `-help`.
- Added `--exit-after-ticks`, `--timeout` and `--dump-tick` to the
  launcher, and `tools/check_determinism.py` (unattended runs + compare).
- Diffing header dumps found only timing-dependent scratch fields; after
  skipping them, runs are identical (1,000 and 2,000 tick runs).

### 2026-11-07 (4): first determinism runs, RNG seeding

- First real traces: 384x384 map, about 15 ticks/s, the RNG changes every
  tick. Two runs without input differ from tick 1 (different seed).
- Disassembled all of `S3.EXE` with dumpbin to grep for the RNG state
  offsets (`0x2d2dc..0x2d2e0`). Found `GameWorld::SeedRandom` (`0x4feb40`),
  its two callers in `CLogicThread::OnStart`, the savegame-load copy of the
  RNG state (`0x509xxx`), and the sync check in `CLogicThread::Step`.
- Reimplemented `GameWorld::SeedRandom` (verified, 100,000 cases); added
  `--seed` to the launcher and step-count diagnostics to `s3re.log`.

### 2026-11-07 (3): determinism trace

- Pass-through hook on `CLogicThread::Step` (`src/s3re/game/logic_thread.cpp`)
  feeds `src/s3re/trace/determinism.cpp`. After each step that changes them,
  it logs the tick and RNG state; every 32 ticks it logs hashes of the world
  header (`0..0x67440`), the map tiles (rows of `mapSize` tiles) and the
  rest (up to 8 MB after the tile array, clamped to committed memory).
- Added `tools/compare_traces.py` (checked on synthetic traces).
- Map tile layout from `UpdateEnvironment`: tile (x, y) at world
  `+0x67440 + (x*0x300 + y)*24` (record start 0x67440 or 0x67444, not
  settled).

### 2026-11-07 (2): game loop and RNG

- Traced `WinMain` → `CConsoleThread` (the application object) →
  `Win32::CThread::Execute` → the OnStart/Main/OnExit slots. The main thread
  is a UI/message loop; the simulation runs in `CLogicThread`.
- `DirectX::CGameThread::Main` is the shared game-thread loop; slot 9
  (`Step`) is pure virtual there. `CLogicThread::Step` (`0x53db30`, missed by
  Ghidra, disassembled with dumpbin) is the simulation step. It calls three
  world updates and a per-object update on 20 objects.
- Found the simulation RNG `GameWorld::Random` (`0x4feb70`) and the tick
  counter `g_gameTick` (`0x7dfd48`). Reimplemented the RNG and verified it
  against the original over 1,000,000 calls (with a mutation test).
- Added `re/globals.csv` for global variables, `src/s3re/game/world.h` for
  world offsets, and a "Runtime structure" section in `CLAUDE.md`.
- Inventory: 1,495 rows, 15 understood, 2 verified.

### 2026-11-07 (1): project setup, tooling, class structure

- Set up the repo (gitignore excludes the game install; LF line endings via
  `.gitattributes`), GitHub remote `origin`, branch `main`.
- Confirmed REA works (Ghidra 12.1.4 backend). Ghidra's analysis of `S3.EXE`
  takes about 2–3 minutes per session.
- Analyzed the binaries: `S3.EXE` and `S3_multi.EXE` differ in 7 bytes (GOG
  serial-number patches). MSVC 6.0, C++, fixed base `0x400000`.
- Chose the approach: incremental replacement via an injected DLL, with
  differential testing (see `CLAUDE.md`).
- Built `s3re_launcher.exe` + `s3re.dll` (Detours). Verified in a real run:
  the `WinMain` pass-through hook works and the game exits cleanly.
- Built the function inventory (`re/functions.csv`, `tools/inventory.py`)
  and the differential test harness (`s3re_launcher --test`). First verified
  function: `std::string::_Eos` (`0x401f60`), with 100,000 random cases.
- Recovered the class structure from RTTI (`tools/rtti.py`): 586 classes,
  1,376 virtual functions, 210 deleting destructors, 649 thunks; 973
  functions Ghidra missed. The inventory went from 5 to 1,486 named
  functions out of 9,836 known.
