# Logbook

What is in progress and what comes next. Read this at the start of every
session; update it before stopping (see `CLAUDE.md`, "Session routine").

**Keep this file short (under ~400 lines).** It holds only the current
focus, the open questions and the session entries of the last three
sessions. At the end of a session, move older session entries to
`docs/history/logbook-YYYY-MM.md` (newest first, by the month they were
written), and remove "Current focus" text that is done or out of date
(history goes to the archive, facts to `CLAUDE.md`/`docs/`/`re/`, chores
to `docs/todo/`). The archive is for searching, not for reading whole.

## Current focus

**Next (updated in session 59). The user's priority (2026-11-24): function
batches (reimplement + verify), less cleanup; cleanup only where it blocks
a batch. The user wants each round followed by the next right away.**

**Round 8 is merged** (session 59 entry): dialog-r8, logic-r8,
console-r8, events-r8, landscape-r8 on main, all worktrees removed
(use `tools/remove_worktree.py`, never a hand-made rmdir: the game
folder was emptied once more this session and restored from the GOG
zip). Round evidence done: full emulator suite, self-test, `--test`,
whole-game checks against the original, call counts.

**Round 9 is merged** (session 59 entry, part 2); evidence done.
**Round 10 is running (started 2026-11-29, from a3861f7):** branches
wip/drawer-r10 (CDrawer::InitSurfaces, SurfaceCopy family, CGameThread /
CApplication OnStart, a scan for hooks whose loops jump into their first
5 bytes), wip/dialog-r10 (GetClippedDC, the GDI text Draws, Dialog::Init /
GetLineHeight, Reflow, edit control), wip/listview-r10 (rest of
CListView, control constructors), wip/console-r10 (registry and iostream
readers, CConsoleThread::OnStart, mainwindow rest, Win32 leftovers),
wip/libs-r10 (throwers, crash report, PaintLib/libpng rest, CRT
candidates). All five hit the usage limit once early on and were resumed.
Worktrees ..\s3re-<name>; merge one at a time, remove with
tools/remove_worktree.py, then the round's evidence. After round 10: the
decision point on network code (item 6 below).

**Next: round 9, the non-network leftovers** (each agent's backlog is in
docs/todo/; game code left: 1,617 functions, most of it lobby/network):
1. Logic thread: CLogicThread::PrepareDrawData 0x51f110 (~4,000
   instructions), CLogicThread::OnStart 0x53c9e0 (with its lobby block
   0x53d0af..0x53d3fd), ReadSaveSlotInfo 0x50b670, the multiplayer save
   helpers 0x50af70 / 0x50b3c0, DumpTableToFile 0x4ff6d0.
2. Drawer: CDrawer::InitSurfaces 0x42e430 and its callees (CMouseSurface
   ctor/Create/Hide, CTextSurface ctor, ShowPeerConnectionMessages
   0x42de80, ShowTextScreen 0x42dbb0), CGameDrawer::EnumDevicesCallback
   0x5b7430 (docs/todo/evidence.md "Frame drawer tree").
3. dialog.cpp leftovers (docs/todo/ui.md): the GDI Draw functions,
   GetClippedDC, Dialog::Init/GetLineHeight, the rest of CListView, the
   control constructors.
4. Console startup (docs/todo/known-differences.md, console-r8 section):
   CConsoleThread::OnStart 0x40b3f0, the registry and iostream readers,
   the CD/path helpers, GameSettings::NewGame (with the --random-map
   tooling hook), Dirk/mainwindow.cpp.
5. Small: the 28 odd static-initializer stubs, the 6 unverified libpng
   functions and the hanging png_read_* test, the flaky
   WatcomSortedFind test (docs/todo/evidence.md).
6. Then the **decision point on network code** (skipped by the user's
   decision 2026-11-09): ask the user whether the lobby/net threads come
   next. After round 9 almost everything left in game code is
   network/lobby (netdialogs, lobbyclient, Lobby, LobbyDialogs, Net,
   protocol, LobbyManager, MenuNetThread, netsession: ~580 KB).

Backlog of the rest: `TODO.md` and `docs/todo/*.md`.

**Standing decisions** (details in `CLAUDE.md` and the archive):
core gameplay first, no network/lobby code (2026-11-09); reimplementation
coverage may run ahead of verification (`S3RE_HOOK_UNVERIFIED`,
2026-11-09); new code follows `docs/coding_style.md`; x87 floating point is written
as `double` in the original's order with `_ftol` truncation (decided
2026-11-24, CLAUDE.md "Floating point").

**Simulation state (2026-11-22):** CLogicThread::Step's three world
updates (`UpdateEnvironment` 0x4e7810, `UpdateEconomy` 0x4e05e0,
`UpdateSettlers` 0x4e9670) and all their callees are ours and verified;
so are ExecuteCommands 0x535990, CheckGameEnd 0x511c50 and all 32 spells.
Since round 8 CLogicThread::Step 0x53db30 and ProcessEvents 0x524fa0
are ours too; left in the step: PrepareDrawData 0x51f110. Jobs and spells with tests only: backlog "Evidence and
testing".

## Open questions and loose ends

- Original source files: refine the code ranges (they run from the first
  to the last voting function; unnamed files sit in the gaps and maybe
  inside ranges, e.g. `WinMain` lands in LobbyManager.cpp). Does the
  alphabetical link order of the named files predict the names of unnamed
  ones? (`re/source_files.md`; corrections in the backlog.)
- The 128-slot position list at world+0x1195dd4 is changed per logic step
  (g_recentPositionsCursor, 0x7ace60), not per tick. Does it affect the
  simulation, and is it in the determinism hash? (found in batch 9)
- Where does the game seed (`g_gameSettings+0x88`) originally come from?
  It's copied from the settings struct at `[0x7e2eb0]+0x364` by `0x567910`.
  Not traced further. Recording the seed is enough for replays.
- `CLogicThread::Step` stores the RNG state every 256 ticks into
  `g_syncRandomHistory` (`0x7dfb58`) and sends it via `0x4309c0`. This is
  probably the multiplayer desync check, more evidence for lockstep.
- Tick pacing is understood (2026-11-10, see CLAUDE.md "Tick pacing and
  `--fast`"): a 64 ms CTimer, Step ticks only when it fired. Per-step work
  (`0x524fa0`, `0x51f110` PrepareDrawData) still runs a timing-dependent
  number of times; volatile/UI world fields known so far: `+0x2d2c8`,
  `+0x2d2e4..+0x2d2eb`, `+0x2d301` (skipped by the trace hash). Normal
  speed and `--fast` gave identical traces on the recording and one save;
  other saves/longer games may still find more such fields. `+0x2d2d8`
  (incremented by Step before every ExecuteCommands attempt, also when the
  network allowance stops it) was identical in those runs but is a
  candidate.
- Tile byte 15 is a "visited" stamp shared by the simulation's searches
  (CGameData::NextSearchGeneration) and the UI overlays. Safe as long as
  every search bumps the generation before marking; only spot-checked
  (0x4fd540 compares with 0 but runs only in OnStart).
- Byte 3 of command messages varies between runs for the same command
  (seen 3, 4, 0xa, 0xcc); possibly uninitialized like bytes 9..11.
- Bytes 9..11 of 12-byte command messages are uninitialized stack memory
  in many commands (vary between runs). Replay feeds the recorded bytes, and
  no effect on the simulation has been seen, but confirm per command id
  when decoding them.
- `ProcessEvents` (`0x524fa0`) does extra work when the game's `-record`
  flag (`0x7a800a`) is set (mouse positions scaled by `0x7acf84`, pushed
  somewhere). Not analyzed; we don't use `-record`.
- The `-record` file header value is the last ExecuteStep + 5; `-play`
  sends a type 4 message when reaching it (probably "end of movie").
- Determinism has only been tested on one 2-player map without input.
  Test other maps, computer opponents, and longer runs.

- `0x51f110(0)` (PrepareDrawData) is called between the world update
  phases when `g_stepCountdown` is 0 (session 50: fills the draw data).
- Where is the `CGameData` object allocated, and how big is it exactly?
- 84 virtual functions are shared by unrelated classes (linker folding); only
  `_purecall`, `DebugLog` and the empty `NoOp_retN` ones are named.
- The exact boundary between game code and the C runtime in `.text` is
  unknown (somewhere around `0x61e4ef`).
- `CThreadData`, `CTrace` and `CTextException` are categorized as game
  classes by default; they might be library code.

## Session log (recent sessions; older ones in docs/history/)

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

