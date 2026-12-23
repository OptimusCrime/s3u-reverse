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

**Stage 3: the direct build uses no S3.EXE address any more
(2026-12-15).** 0x400000..0x7ed000 is inaccessible while the game runs;
replay, savegame, random map and menus are identical to the original
(`docs/standalone_plan.md`, stage 3 steps 6 to 12). Variables, tables, texts, class data and imports
are all our own; only the numbers of the tables come from the user's
game, through `s3re_data.dat`.

**Stage 4 (idiomatic C++) is under way:** 92.40% of the functions are
ordinary C++, 308 of 472 virtual classes are real (`tools/idiomatic.py`, `docs/progress.html`). Vectors know their
elements' class, virtual calls go through interfaces, classes have real
methods. Batches run as subagents by `docs/tools/stage4_batches.md`.
**Next:** see the last session entry; 64-bit after this stage (user, 2026-12-17). Whole-game
coverage is 92.45% (round done 2026-12-14; what is left is mostly dead in
practice).

**Session 72 (2026-12-11): whole-game coverage 74.5% -> 91.3%** of the
bytes identical in a whole-game check (`python tools/progress.py`;
target 90-93% reached; 100% verified without the C runtime). Every
replacement that runs is now counted (stubs for naked/ALWAYS hooks,
direct-call stubs in Debug). New checks, all identical to the original
(details: `docs/tools/runtime_checks.md`): lobby features, banners and
patch download over FTP, message board, logon errors, create-player
dialog, lobby game by warp (`check_lobby.py`, `--lobby-script`,
`--registry-guard`, `--ftp-dir`); menu scripts incl. campaign/tutorial
missions and game ends (`check_menus.py`); real window input from inside
the DLL (`--input-script`); spells of all races and a catapult battle
(`check_spells.py`); saving during a run (`check_save_during_run.py`);
injected faults, focus loss, building overlays (`check_scripted.py`,
`--fault`, `--focus-loss`); campaign missions and their conditions,
trade buildings, the NGO objectives, the statistics window, computer
players' spells (`--menu-mission`, `--tutorial-walk`, `--trade-test`,
`--ngo`, `--computer-race`); a 20,000-tick 8-player AI recording. Two
real bugs found and fixed: std::string/wstring::_Copy (endless retry)
and ChatEnter in ProcessEvents (Enter in a LAN game crashed ours: an
argument passed to the wrong callee). Full `--test` 2252/2252 on
1f805504 (with the ChatEnter fix). Evidence:
`re/whole_game_runs.csv` (per source), `re/whole_game_calls.csv` (wide:
one line per function, one column per source, 2.7 MB) and
`re/whole_game_overrides.csv`.

**Standalone exe (user, 2026-12-11): stages 1 and 2 done.** Plan and
state: `docs/standalone_plan.md`. `s3re_host.exe` runs the game with none
of S3.EXE's code (C runtime: host versions, `msvc6/host_crt_*.cpp`) from
`s3re_image.dat` (made once from the user's S3.EXE, no code in it);
started by hand it finds the game folder itself. Identical to the
original in the host: recorded games (incl. the 8-player AI one, 3,000
ticks), a savegame, a random map (`check_replay.py` / `check_save.py` /
`check_random_map.py --against-original --host`), Debug and Release;
menus and a menu-started game run. A lobby game in the host is identical to the original too (2026-12-12);
the host plays the CD music itself (no `_INMM.dll`). **Stage 3 step 1
(calls) rounds d and e done (2026-12-14):** 9,229 `S3RE_CALL` sites, 9
calls by address left (each with a reason, `docs/todo/known-differences.md`,
"Standalone stage 3, step 1"); the direct-call build
(`--build x86-direct/Release`) replays the full-game recording and loads
`slot 1.sav` in the host identical to the original. **Step 2 (compiler
stubs), first part done (2026-12-14):** every code address the
static-initializer stubs, deleting destructors and thunks pass on is
named through S3RE_CALL; the host runs the C++ initializer table as our
functions; `tools/declare_callees.py` writes the declarations (also the
tool for step 3). **Step 3 (vtables), mechanical part done (2026-12-14):** the direct
build gives objects our copies of the 586 RTTI vtables
(`tools/vtable_tables.py`, `S3RE_VTABLE` in game/vtables.h); host replay
and `slot 1.sav` identical to the original. **Step 4 (globals), first part done (2026-12-14):** in the direct build
the game's variables live in `g_ourData`, our copy of S3.EXE's .data
(`GameGlobal`, `S3RE_DATA`; filled at DLL startup in the host); replay
and savegame identical. **Step 5 (constant tables and texts), parts 1
and 2 done (2026-12-14):** .rdata copied too (`g_ourRdata`), texts and
tables mapped, the 15,102 pointers inside both copies relocated
(`tools/data_pointers.py`, `host/data_relocation.cpp`); with S3.EXE's
data made inaccessible replay, savegame and
random map are identical to the original. Details of what is left:
`docs/todo/known-differences.md`. **User decisions 2026-12-12** (`docs/standalone_plan.md`
"Decisions"): lobby game in the host first, then stage 3; `_INMM.dll`
replaced by our own winmm/CD-music playback in stage 3; vtables
mechanical first; `s3re_image.dat` is in `%LOCALAPPDATA%\s3re\` (done). Coverage leftovers in the game code are
small (DrawValueBar, PanelCaption, ReleaseBuildingExtraTiles, the
byte-10 flood fill, the ship-sunk effect; `python tools/whole_game.py
summary` lists all).

**Left without whole-game evidence, on purpose or unreachable:** the C
runtime (`platform`, 2.9%); libpng paths PaintLib never requests (gamma,
background, dither, swaps); 22 CLMMessageHandler base handlers (every
slot overridden by CLobbySession: re/lobby_protocol.md);
ProtectCD_RunEmbeddedCheck (S3.EXE never calls it); error paths that end
the game (CStructuredException writes errorlog.txt into the game folder,
CDirectDrawException, ThrowHResult); multi-monitor/overlay code;
Lobby_ClearSerial (writes the serial). Possible later: the libpng
grey-16 overflow in the original (re/picture_code.md) is copied on purpose.

**Standing decisions** (details in `CLAUDE.md` and the archive):
reimplementation coverage may run ahead of verification
(`S3RE_HOOK_UNVERIFIED`, 2026-11-09); new code follows
`docs/coding_style.md`; x87 floating point as `double` in the original's
order (CLAUDE.md "Floating point"); uninitialized stack data may be
replaced by a fixed value under documented conditions, the scene kit
(`test/scene.h`) is the test heap (2026-12-04,
`docs/reimplementation_notes.md`).
Backlog: `TODO.md` and `docs/todo/*.md`.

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

### 2026-12-23 (88): round 2 confirmed, parallel round 3

**Round 2 is confirmed by the whole-game checks**, after two fixes: 13 of the
14 passed on bc66e51f, `menus` on the next fix.

- **bc66e51f, the comparison tool:** the direct build's CGameData now has the
  compiler's vtable, which the determinism trace did not recognize (header
  hash different at tick 32; faultmci, faultsound, focusloss). Not a game bug.
- **"Fix the menus' missing pictures":** round 2 had left out the Draw
  overrides of CStaticImage, CStaticFrame and CStaticColorIndexedFrame, so
  the direct build drew nothing there (`menus`: 9 of 11 scripts). In-process
  tests and specs can't see this: they run the injected build, with the
  original's vtables. `vtable_order.py` now fails on a slot whose function
  is only the base's ("no override?").

**Round 3, merged** (virtual classes 226 -> 308 of 472, ordinary C++ 92.09% -> 92.40%):

| Branch | Content |
|---|---|
| s6/sessions | session vectors, CMapFile, CSoundData, CFileMapping dictionaries |
| s6/surfaces | CPrimarySurface, CFlipSurface, CPrimaryFlipSurface (vb5); both waitable bags |
| s6/lobby | the lobby's vectors, queues and sessions |
| s6/windows | 12 classes: windows, input, message queue, local players |
| s6/netproto | protocol, net thread and CSyncInfo containers; `net::ThreadWaits` |
| s6/uilists | list view, screen group, game settings (teams, players) |

Merged tree (7401db79): 1814/1814 in-process tests; every changed spec 0
mismatches (29 on the merged tree, the rest on the branches, same compiled
code); `vtable_order` 308 classes, 0 FAIL, 61 undecided; `direct_objects` 38
classes, 0 failed; `ctor_refs` read through, nothing unexpected; **all 14
whole-game checks passed** (05:44-06:38). `CNetThread_OnPingTimeReceived` hits
the 60 s spec budget (229 cases, all blocks, no mismatch).

**The full emulator suite (`--full`) of this round is done** (2026-12-23,
11:40-13:38, 8 workers, round 3's code): 16,620 specs, 0 mismatches; 3 with
incomplete coverage (CDrawer_DrawPanel, CLogicThread_ProcessEvents, CLandscapeSurface_RenderTerrain).
Passes are now recorded while a run goes on: a stopped full run continues with
`--full --resume`. The `OnParentChanged` rename (round 2, below) is done.

**Round 4 is running** (user, 2026-12-23: at most 2-3 agents, the computer must
not get hot; no time pressure): `wt-c1` s7/apps (vb6, vb7, vb13), `wt-c2`
s7/controls (vb9-vb11), `wt-c3` s7/containers (leftover containers, registry,
addresses). Brief: `build/setup/brief4.md`, with the load limits.

**Then (user, 2026-12-23: go on round after round without asking; 2-3 agents):**
per round: merge the branches one by one, build, changed in-process tests and
specs, `vtable_order.py --strict`, `ctor_refs.py`, `direct_objects.py`, all 14
whole-game checks (`menus` matters most after UI classes), full emulator suite
(8 workers), progress, push, next round.

- **Round 5:** the 19 dialogs (vb12a, b, c; first "Tooling that knows an object
  by its vtable word" in `docs/virtual_classes_plan.md`); sound and internet
  (CSoundData, the DirectSound and sound file classes, CCDAudio,
  CInternetHandle, CInternetConnection, CFTPSession).
- **Round 6:** lobby leftovers (CLobbySession, CLMMessageHandler, CUDPSession,
  what round 4 leaves), the C++ runtime classes (exception, bad_cast,
  streambuf, type_info, ...).
- **After that:** the ordinary C++ tail (811 of 10,673 functions on
  2026-12-23, most in framework, ui, net, msvc6); document the places that
  must stay raw. Then 64-bit.
- Loose: `UnmapView`'s find mode 1 has no FindMode name; `/EHa`
  (docs/todo/known-differences.md).

### 2026-12-22 (87): parallel rounds, six agents in worktrees

User decision (2026-12-22): progress was too slow, work in parallel; the main
session merges, tests and pushes, then goes on with the next tasks.
Procedure: `docs/tools/stage4_batches.md` "Parallel batches"; worktrees
`wt-c1`..`wt-c6`, set up by `tools/stage4_worktree.sh`; helpers in
`build/setup/` (not in git): `brief.md` (common brief), `round.sh NAME BASE`
(builds, changed in-process tests and specs of the main checkout).

**Round 1, merged and pushed** (measure 83.85% -> 91.3% ordinary C++,
virtual classes 10 -> 128 of 470):

| Branch | Content | Tests |
|---|---|---|
| s4/ai (c96ed726) | BLACK_BOARD_AGENT/NOTE hierarchies real; ai 88.6 -> 96.4%, other simulation folders | per batch; fast-forward |
| s4/watcom (6e0732c1) | typed skip-list nodes, vector callbacks, msvc6 RTTI/exception structs, libpng/zlib; test fix (use after free in TextException_ThrowWithCompilerDescriptor) | with net |
| s4/net (5b054b5c) | net outside the lobby: 74.7 -> 94.4% of its files | merged tree: 529/529 in-process (wanted 518), 2 specs, 0 mismatches; CDrawer_DrawPanel, PrepareDrawData, SaveGame `--full` 0 mismatches |
| s4/lobby (ae7c4d33) | CGroup, CPrivateChat, CMemoryBlock, CLMGeneric and 24 message classes, CPlayerProtocol, CLobbyManager real; fixes the double construction of CPlayer in AssignOrDefault from f83ee971 | merged tree: 771/771 in-process, 6 specs, 0 mismatches |
| s4/framework (58a283d7) | framework, sound and graphics typed | merged tree: 1855/1855, 5 specs, 0 mismatches |
| s4/wclists, s4/vbase (70de1d5a) | Watcom lists and iterators real; design and pilot for virtual bases | merged tree: 1027/1027, 11 specs, 0 mismatches |
| s4/ui, s4/roots (6fa3f2eb) | UI 79.5 -> 90.8%, logic 91.9 -> 96.0%; 31 UI callbacks real class templates | 1607/1607, 5 specs, 0 mismatches; CGraphicsData_Open and PrepareDrawData `--full` 0 mismatches |
| s4/cobject2 | Win32::CObject real, by `tools/typing/cobject_root.py`; CompleteApp's layout trap (plan, "Findings") | 813/813, changed specs 0 mismatches, audit 0 unexpected; `save` passed on the merged main |

**Whole-game checks: all 14 passed on 6fa3f2eb** (17:16-18:29; the direct
build). `lobby` and `lobbypatch` failed on the first run: the game lost the
window focus just after the logon click (a remote-desktop session opened at
the second one; what took it at the first is not known). Repeated with the
same build and a recorder of the foreground window: no focus loss, both
identical to the original. The fullscreen lobby checks need the PC left
alone (`WM_ACTIVATEAPP 0` in `build/all-<name>.log` = disturbed). Other work
(builds with 4 workers, changed tests) ran beside some checks. Functions
without a spec whose only evidence besides in-process tests are these checks:
CNetThread_OnNetAnnounce, Lobby_CPlayerProtocol_Update, CFTPThread::Main,
MenuCNetThread::Step, CLobbyManager_Construct, OnGroupMessage, 14 dialog
constructors, CCampaignEndDialog_Construct, MenuDrawThread_OnGameEnded,
CMainMenu_OnCampaignButton, CFunctor1::Invoke, Lobby_ShowMessage90159 (which
of them a check really calls: not looked up).

**Round 1 is complete: every branch merged and pushed.**

**Round 2 (2026-12-22, evening) is complete: all six branches merged and
pushed** (91.3% -> 92.09% ordinary C++, virtual classes 128 -> 226 of 472).

| Branch | Content | Tests of the merged tree |
|---|---|---|
| s5/containers (3bc7b500) | Watcom vectors and skip lists as class templates (first step) | 1051/1051 |
| s5/streams (0c2653be) | iostreams (vb2), the 22 exceptions (vb3, vb4) with virtual bases; `tools/direct_objects.py` | 1568/1568, 1 spec |
| s5/surfaces, s5/threads (60fd0dac) | surfaces, CDirectDraw, drawers; handles, waitables, files, timers, threads | 1060/1060, 24 specs, CDrawer_Construct `--full` |
| s5/controls, s5/roots (e5398bb8) | CScreenElement, screens, controls, statics (vb8); CGameData, CComputerPlayer, CGraphicsData, CTextSurface, lobby client and protocol, CEventFile, the DirectPlay family | 1485/1485, 14 specs |

All specs 0 mismatches, `vtable_order --strict` 226 classes 0 FAIL,
`direct_objects.py` 33 classes 0 failed. `cobject_root.py --audit`: its 18
"unexpected" errors are the converted classes' own constructors (add those
files to AUDIT_EXPECTED); no hidden object.

**Pitfalls:** Git Bash rewrites `/MPn` in environment variables to a path (use
`-p:CL_MPCount`); stopping a build can leave its Tracker/cl tree running, which
locks headers (check by worktree path and start time, stop by id); a real class
as a template value, local or by-value argument runs hidden constructors
(`tools/ctor_refs.py`).

### 2026-12-21 (86): real virtual classes, design and first conversions

The user chose real C++ virtual classes (option (a)) and asked for the
design batch. **Design: `docs/virtual_classes_plan.md`** (with dated
corrections from the batches). In short: hooked `X_Construct` becomes
`::new (self) X()`; destructors `noexcept(false)` (same EH frame as MSVC
6); a class-level game-heap `operator delete` makes slot 0 the scalar
deleting destructor through 0x61e4ef; virtuals declared in re/classes.json
slot order; **injected build: option (i)**, each constructor/destructor
level stores S3.EXE's vtable (`S3RE_ORIGINAL_VTABLE`) so the original's
code and its dynamic_cast keep working and tests compare equal; the direct
build uses the compiler's vtables and, for converted classes, the
compiler's type descriptors (`tools/class_data.py`). Thrown classes keep
`msvc6::ThrowObject` with the original's throw info and hold the object in
`msvc6::ObjectBytes<T>`. Migration: roots outside CObject first (~8-10
batches), then one mechanical batch for `CObject`, then subtree by subtree
(~15-20), Watcom templates (~5), virtual bases (~10).

**User decisions (2026-12-21):** virtual classes are a separate figure, a
sub-goal of stage 4 (`idiomatic.py --virtual`); the progress page got tabs
(Overview, Reverse engineering, Ordinary C++, History; opens on the current
milestone's tab), more page iterations later, low priority. Roadmap: stage
3 done, "Ordinary C++" current, 64-bit next (24b76a2d).

| Commit | Batch | Whole-game | Virtual classes | Ordinary C++ |
|---|---|---|---|---|
| 0ee318f2 | design + pilot: PaintLib `CDataSource`/`CFileSource` real (`msvc6/virtual_class.h`). 17/16 tests (a first run crashed: a test used the objects as plain data, so the real destructor ran on garbage); specs 0 mismatches | lobby, lobbygame passed | 2 of 470 | 83.79% |
| 0450dcf8 | `idiomatic.py --virtual` (rule in its docstring: a class is real when its vtable constants appear only in `S3RE_ORIGINAL_VTABLE`), tabs on `docs/progress.html` (checked under node with a DOM shim and headless Edge screenshots) | (no game code) | 2 of 470; 1,610 places, 678 stores, 527 view calls | 83.79% |
| b1e9dea6 | PaintLib `CBmp` (abstract), `CAnyBmp`, `CPicDecoder`, `CPNGDecoder` real; `ObjectBytes<T>`. 15/14 tests; 9 + 14 specs 0 mismatches; `CLobbyDialog_LoadBanner` + helper changed without a spec (in-process passed) | lobby, lobbygame passed | 6 of 470 | 83.82% |
| 91c20226 | compiler type descriptors for converted classes in the direct build (`class_data.py` `CPP_CLASSES`; tests `CrtRtti_CompilerDescriptorsInMixedHierarchy`, `TextException_ThrowWithCompilerDescriptor`), `CTextException` real; counting fix (throw_info/type_descriptor constants no longer counted as vtable uses: 1,601 -> 1,434 places). 20/19 tests; specs 0 mismatches | all 14 + 11 menu scripts passed | 7 of 470 | 83.83% |
| 1e037b24 | `Dirk::CMapFile` real (Watcom dictionary members stay plain data with their own vtable words; hand-built stack CMapFiles as `ObjectBytes`; `DeleteOwned` uses `delete` for polymorphic classes). 154/153 tests; specs 0 mismatches (`--full`) | selected: save, passed | 8 of 470 | 83.83% |
| 25615f7e | `CRequestType` real; `DestructorOf(r).DeletingDestructor(1)` -> `delete r`. First test round failed (NetHelpTypes_MatchOriginal, spec ScalarDeletingDestructor): the qualified `~X()` call in the hooked deleting destructor was inlined, but the original calls ~CRequestType and test and spec watch that call; fixed by calling it through its S3.EXE address (plan section 1 corrected). 42/41 tests; specs 0 mismatches | selected: lan, passed; all 14 + 11 menu scripts passed (session-end run) | 9 of 470 | 83.83% |
| f83ee971 | `LobbyClient::CPlayer` real (4 constructors, destructor; 24 hand-built objects as `ObjectBytes<Player>`); `msvc6::ConstructKeepingVtableWordOnThrow`: MSVC 6's CPlayer/CGroup constructors store the vtable late, so after a throw the original leaves the old word at +0 (caught by in-process throw cases). **CGroup taken out:** converted, 15 specs passed, but LobbyGroup_MatchOriginal (same vtable-word case; CGroup() stores earlier, needs a conditional helper) and LobbyChatReceived_MatchOriginal case 10 (the original allocates 0x21 bytes and throws, ours builds a whole CGroup) failed; unexplained, attempt saved in `build/vc6-cplayer-cgroup-attempt.patch` (gitignored). 229/226 tests; 4 + 6 specs 0 mismatches; OnGroupMessage, AddPlayer, BuildPlayer changed without own specs (in-process passed) | lobby, lobbypatch passed; lobbygame failed in both builds (focus: DIERR_OTHERAPPHASPRIO while the user typed), rerun passed | 10 of 470 | 83.85% |

- Known difference (documented in the plan, vc4): the original's CMapFile
  constructor/destructor have EH frames that destroy members on unwind;
  ours have none (matters only if Close or a dictionary constructor throws).

**Next time:** CGroup again from the saved patch: a conditional
keep-the-old-word helper (keep it only for throws before the original's
store), then explain LobbyChatReceived case 10 before committing; then
`CPrivateChat` (needs CGroup; its constructors build members through S3.EXE
addresses that specs watch), `CMemoryBlock` together with `Lobby::CLMGeneric`,
AI agents, the 24 lobby message classes;
callers of CMapFile/CRequestType still construct through the hooked
functions (`new`/locals need each frame's EH states checked);
`tools/vtable_order.py` with the first `CObject` batch. Progress page
iterations (low priority): tables behind toggles, the virtual figure per
hierarchy, a measured standalone figure on the overview.
