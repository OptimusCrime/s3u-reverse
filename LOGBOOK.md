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

**Next (updated in session 60). The user's priority (2026-11-24): function
batches (reimplement + verify), less cleanup; cleanup only where it blocks
a batch. The user wants each round followed by the next right away.**
**Network decision (2026-11-29):** non-network leftovers first; ask the
user about network/lobby code again once they are done.

**Rounds 8-11 are merged with full round evidence** (session entries
below and in the archive). All round-11 worktrees are removed (use
`tools/remove_worktree.py`, never a hand-made rmdir).

**Round 12 is running (started 2026-11-29, session 60)**: four worktree
agents from 84ce4f0, in `../s3re-wt-<name>-r12` on branches
`wip/<name>-r12`, emulator salts 0x5E21..0x5E24xxxx:
1. console: the serial-string functions 0x40fb40 / 0x40fdec / 0x40ff70,
   0x40f4a0, 0x410370, the registry reader 0x40d700, the iostream readers
   0x405e50 / 0x406420 / 0x410da0, CConsoleThread vf04 / OnStart, main
   window vf28 / vf30, Window_sub_45dff0, MsgWaitFor, the CD window
   procedure 0x615bd0 and CTimer TimeProc 0x60d640 (missing starts).
2. framework: the two HandleUnhandledException, CStructuredException,
   the SE translator 0x610380, CGameThread ctor, CMessagedThread::Start,
   DetachFromMedium, CCDAudio::Init, then perhaps CThread::Execute.
3. dialog: the rest of dialog.cpp (SetTextW, SetMaxLength, SetEnabled,
   list/text/dropdown setters, three destructors, OnKeyDown, the
   CStaticText setter renames), CDrawThread::OnStart, the game-setup
   `Net_sub_*` around 0x4a0890.
4. libs: operator new/delete and malloc family (in-process evidence),
   `_output` / `_input`, strftime, RTTI runtime, `_Xlen` / `_Xran`,
   setjmp/longjmp, the rest of PaintLib/libpng, the CRT rule for every
   remaining crt row, the postponed credits renames.
The agents commit on their branches only. Merge one at a time (watch for
duplicate hooks of the same address, duplicate import declarations and
API probes, duplicate Wrong*/Fake* helper names, and Python blocks that
need their closing bracket between the two halves), then the round
evidence as for round 11. If a session restarts mid-round: check
`git log` on each branch and resume. After round 12 the game code left
is essentially lobby/network (~1,000 functions): ask the user.

Blocked: the AI functions that send SendPrioritizeSite (message byte 6
uninitialized; needs a runtime observation).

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
