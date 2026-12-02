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

**Next (updated in session 61). The user's priority (2026-11-24): function
batches (reimplement + verify), less cleanup; cleanup only where it blocks
a batch. The user wants each round followed by the next right away.**
**Network decision (2026-11-29):** non-network leftovers first; ask the
user about network/lobby code again once they are done.

**Rounds 8-12 are merged with round evidence** (session entries below
and in the archive). The round-12 worktrees are removed (use
`tools/remove_worktree.py`, never a hand-made rmdir).

**Next: ask the user about the network/lobby code.** After round 12 the
game code left is essentially lobby/network (~1,000 functions), plus the
leftovers each round-12 agent put in the backlog (`docs/todo/*.md`).
**Before the next stage**, run the complete evidence set without
shortcuts (user, 2026-12-02; `docs/todo/evidence.md`, first item: the
second `--test` run of round 12 was skipped, and the flaky
DirectXDrawer_MatchOriginal / ConsoleThreadState_MatchOriginal tests need
settling).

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

### 2026-12-02 (61): round 12 merged, evidence

Four agents from 84ce4f0; verified 13,376 -> 13,437 functions, 68.05 %
of the bytes excluding the platform library (415 rows), identical in a
whole-game check 11,953 -> 11,968 (51.71 %).
- wip/console-r12 -> b7a6ebd: 8 functions: GameConfig registry
  (ReadSerial / WriteSerial / ReadCampaigns / WriteSettings),
  CWin32Waitable waits, CTimer::TimeProc, the CD audio window procedure.
- wip/dialog-r12 -> c8bd46e: 23 functions: the rest of dialog.cpp
  (setters, list items, text view, destructors, OnKeyDown),
  CDrawThread::OnStart, CTeam slot functions.
- wip/framework-r12 -> 522ac51: 12 functions: CStructuredException and
  the SE translator, HandleUnhandledException (CThread, CApplication),
  CGameThread ctor, CMessagedThread::Start, DetachFromMedium.
- wip/libs-r12 -> c43b9e6: 18 functions: operator new / delete and
  malloc (Spec.not_intercepted), the RTTI runtime, _Xlen / _Xran,
  _output and helpers, strftime, _setjmp3; free / calloc platform;
  Credits::TextStyle::TextStyle rename. Merge c2a7e7e: CSV rows merged
  three-way by address (no conflicting rows), header and self-test
  conflicts were keep-both.
- Evidence on c2a7e7e: full emulator suite (`--full --require-coverage`):
  13,436 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents specs); `--self-test` 48/48 + RAM
  "separate"; `--test` 1468/1469: DirectXDrawer_MatchOriginal failed once
  (Initialize, EAX only) and passed 3/3 alone; the second full run was
  stopped on the user's request (backlog item). Whole-game checks against
  the original: check_save slots 1-3 (2,000 ticks), check_random_map
  384,0 and 448,3, scripted-seed127 (3,000 ticks) and
  random768-seed4321-input7 (1,500 ticks) replays: all identical; call
  counts recorded.
- GitHub reports the repository moved to OptimusCrime/s3u-reverse (push
  still works through the redirect; remote not changed yet).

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
