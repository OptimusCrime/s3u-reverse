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

**Rounds 9 and 10 are merged** (session 59 entries); evidence done for
both. All worktrees are removed.

**Round 11 is running (started 2026-11-29, session 60).** The user's
decision (2026-11-29): non-network leftovers first, ask about network
code again once they are done. Five worktree agents from 80ccf47, in
`../s3re-wt-<name>-r11` on branches `wip/<name>-r11`: console (ConsoleInit,
Console, mainwindow, GameParams, Registry, Detach, LogicInit), framework
(Win32/Classes.cpp, DirectX/Gamebase.cpp), drawer (Ddraw, Dsound,
SoundData, graphicsdata), dialog (rest of dialog.cpp + small
Rainer/Pathing/eventqueue leftovers), libs (Credits, stl/thirdparty/
watcom, the CRT rule). Emulator salts per agent 0x5E11..0x5E15xxxx. The
agents commit on their branches only; merge one at a time, then the
round evidence (as for round 10), progress.py, logbook. If a session
restarts mid-round: check `git log` on each branch and resume.

Non-network leftovers (the
agents' backlog items in docs/todo/ui.md, known-differences.md console
section, evidence.md):
1. Console startup readers still original: App_sub_40d700 (registry),
   0x40fb40 / 0x40ff70 (the serial string with the rand() keystream, to
   reimplement exactly), 0x40f4a0, 0x410370, the iostream readers
   0x405e50 / 0x406420 / 0x410da0, FindCD 0x4131d0 and its helpers,
   CConsoleThread vf04 0x404b60 and OnStart 0x40b3f0; main window vf26,
   vf28, vf30, Window_sub_45dff0; HandleUnhandledException and the
   Describe functions; CD window procedure 0x615bd0 and CTimer TimeProc
   0x60d640 (missing starts).
2. UI: CVScrollBar::Draw 0x41e580 (x87, Lock, catch-rethrow), Dialog::Init
   0x416190, the CStaticText field rename (+0x3c / +0x40), the remaining
   constructors (CEditControl, CStaticSurface, CListBox, CTextView,
   CDropdown), the missing starts 0x421260 and 0x4271e0.
3. Drawer/DirectX: __RTDynamicCast, CThread::OnStart 0x610370,
   CWindowedApp::OnStart 0x60f880, EnumDevicesCallback 0x5b7430.
4. Libraries: PaintLib MakeBmpFromFile/MakeBmp/raiseError/DoDecode,
   png_create_read_struct, png_init_read_transformations (gamma and
   background are unreachable in the game), the remaining CRT candidates
   (64-bit helpers need EDX compared, _ftol, rand, sprintf family).
5. The **decision point on network code** (skipped by the user's
   decision 2026-11-09): the rest of game code is lobby/network
   (netdialogs, lobbyclient, Lobby, LobbyDialogs, Net, protocol,
   LobbyManager, MenuNetThread, netsession: ~580 KB). Ask the user.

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

