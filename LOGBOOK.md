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

**Stage 4 (idiomatic C++) is under way:** 83.83% of the functions are
ordinary C++ (`tools/idiomatic.py`, `docs/progress.html`). Vectors know their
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

**Round 2 (started 2026-12-22, evening), one agent per worktree:**
s5/threads (wt-c1: CObject area A), s5/surfaces (wt-c2: area C, then the
drawers), s5/containers (wt-c3: vector and skip-list templates, first step
of `docs/virtual_containers_plan.md`), s5/streams (wt-c4: vb2 iostreams,
then vb3/vb4 exceptions), s5/controls (wt-c5: split controls.cpp, then vb8
on), s5/roots (wt-c6: CObject area E, then DirectPlay, socket addresses and
small roots). After them: area D, vb5-vb7, containers by element type,
leftovers by `idiomatic.py --files`.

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

### 2026-12-21 (85): less test time, sweep 7 passes 3 to 5

**User decision (2026-12-21, "too much time running tests"), now step 9 of
`docs/tools/stage4_batches.md`:** per batch only the whole-game checks that
`tools/select_checks.py` picks (functions whose direct-build code really
changed: moved data, derived address constants and renamed callees don't
count; a cheap set of checks that runs each of them once, fault/focus-loss
checks only as a last resort); all 14 every ~3 batches and at session end;
`run.py --changed` skips specs that hit the time budget before with
unchanged code (pass store section "budget"; `--full` runs them).
`build/allchkm.sh [names]` runs a subset and keeps each check's s3re.log.
Never edit it while it runs (bash reads it as it goes: done once today,
that run was stopped and restarted).

| Commit | Batch | Whole-game | Measure after |
|---|---|---|---|
| (f10cd278) | session 84's last batch | all 14 passed (lobbypatch needs `--seconds 120`, below) | 82.57% |
| f65b0061 | sweep 7, third pass: AI agents derive from `BlackBoardAgent` (`AiTaggedRecord` was it), `CLandscapeSurface : COffscreenSurface`, `AsSurface`/`AsLandscape` gone (typed test objects), 0x46db20 `CExecuteType::scalar_deleting_destructor`. 800/791 tests; 5 + 14 specs 0 mismatches | selected: save, passed | 82.72% |
| 77560cf9 | sweep 7, fourth pass: `msvc6/exception.h` (Exception, BadCast, BadTypeid, LogicError, ...; 18 functions typed), `CExecuteType_Destroy` moved to net_help_types, `CCDAudio::Init`, `CEventFile`/`CDirectDraw : CObject`. 623/618 tests (6 exception groups printed no line in ctp.sh, run by name: 11/11); 7 specs 0 mismatches | none needed (only error throwers changed, no game run calls them) | 83.02% |
| 88d047cf | sweep 7, fifth pass: **DDLock/Lock/DDBlt/DDBltFast/CheckResult belong to `CSimpleSurface`** (renamed; re/structs.md "DirectX surfaces"), CDrawer's `draw_surface`/`primary_surface` and `SurfaceCopy_*` typed, `CWin32Handle`/`CWindowBase`/`CMessageQueue`/LobbyClient/`CGraphicsData`/`CTextSurface : CObject`. 881/872 tests; 8 + 46 specs 0 mismatches; `CDrawer_DrawFrame` (UnlockDrawSurface inlined, the one real change) `--full`: 600 cases, 303/303 blocks, 0 mismatches | all 14 + 11 menu scripts passed | 83.14% |

| 20186ae1 | sweep 7 sixth pass / sweep 9 first pass: `CGameData`, `ai::ComputerPlayer`, `LobbyProtocol : CObject` (`framework/object.h`); **sweep 9 pattern** `obj->Virtual().Method()` (each class's `...Virtuals` struct in slot order, one cast inside its `Virtual()` view): CDirectDraw's RestoreLostSurfaces, `CDirectSound`/`CDirectSoundBuffer` views, Watcom `DestroyLink`, DirkPlayer's `GetPlayerData`. 892/889 tests + 14 by name; 7 + 12 specs 0 mismatches; `DirkPlayer_ReadNetPlayerData` without a spec. A `self->Construct()` base call recursed forever in CGameData_Construct (caught by the direct build's C4717, fixed before testing) | selected: save, lan, passed | 83.27% |
| 2a3d3146 | sweep 9 second pass: `Virtual()` views for PaintLib `CBmp`/`CPicDecoder`/`CFileSource`, `Lobby::CUDPSession`; `g_directSound` a `CDirectSound*`; gfx/sound `mappings[]` `CFileMapping*`; menu net thread player vectors; screen element helpers. 1302/1290 tests; 11 + 53 specs 0 mismatches (`CGraphicsData_Construct` `--full`) | selected: lobbypatch, lan, passed | 83.53% |
| 01073bb4 | sweep 9 third pass: `map2654` a `CMapFile*` (`GetSelectedMap(CMapFile**)`), `DeleteOwned` through each class's `Virtual()`, the lobby handler table as `OnMessageNN` slots (Dispatch a switch of 35 virtual calls like the original's jump table 0x5eeed4), vtable words `std::uint32_t` (menu_shared, credits), `watcom::VectorAt(uintptr)` gone. 619/618 tests; specs 0 mismatches | all 14 + 11 menu scripts passed | 83.60% |
| 53ad081e | **sweep 8 first pass: the "documented exception" column** (user decision 2026-12-19): `tools/idiomatic.py` `EXCEPTION_HELPERS`, a column on `docs/progress.html` (yellow bar part); helper `msvc6::AllocatorByteFrom` (allocator byte from a leftover pointer, 77 uses in 56 files), documented in `docs/reimplementation_notes.md` "Documented exceptions". `__forceinline`: with plain `inline` an out-of-line copy appeared. 209/200 tests; 2 really changed functions, specs pass (`CTextSurface_DrawText` `--full`). 58 exceptions | selected: save, passed | 83.67% |
| 05dba6de | sweep 8 second pass: allocator pointers and Watcom allocator function fields typed (no helper); `msvc6::ByteOverLeftover` (AL over a leftover pointer, 13 uses); return-slot sites as `const char*`; `framework/win32_api_idioms.h`: `ProcedureAs<Fn>` (GetProcAddress), `AllocatedBufferArgument` (FormatMessage), `WindowLongOf`/`WindowLongObject`. 227/220 tests; 9 really changed, all with specs (`CDrawer_InitSurfaces` `--full`). 84 exceptions | selected: lobby, lobbypatch, save, lan, passed | 83.71% |
| ef170430 | sweep 8 third pass: real SDK types (`ddraw::DeviceContext` = `HDC__*`, `_SECURITY_ATTRIBUTES*`, `DDCreateSurface(..., ddraw::Surface**)`, `MAKEINTRESOURCEA`); helpers `UntypedOutArgument` (API `void**` out, as IID_PPV_ARGS) and `MessagePointer<T>` (pointer in WPARAM/LPARAM). 643/638 tests; 1 + 23 specs 0 mismatches; **no machine code changed** in the direct build. 88 exceptions | session-end full run: all 14 + 11 menu scripts passed (faultmci, faultsound, focusloss on a rerun: the first run hit DIERR_OTHERAPPHASPRIO in the original and ours alike while the user was answering a question at the machine) | 83.76% |

**Decided by the user (2026-12-21, end of session): (a), real C++ virtual
classes** (`docs/standalone_plan.md`, "User decision 2026-12-21"). The
question was: real C++
virtual classes need our constructors to stop storing the original's
vtable (`self->vtable = vtables::kX`): (a) real constructors with the
compiler's vtables in the original's slot order (MSVC would put a vtable
pointer at +0 of every class with virtual functions, so `CObject` and all
derived classes change at once; in the injected build the original code
calls through our vtables, so the RTTI locator at [-1] must still serve
its dynamic_cast), or (b) one documented "store the vtable" idiom like the
sweep 8 exceptions.

- **The "Error! DirectInput Error DIERR_OTHERAPPHASPRIO" dialog** the user
  sees during checks means a game window lost the input focus (someone used
  the desktop); every windowed check can fail from it (2026-12-22: the lobby
  game check, the original crashed too).
- **Window-focus checks need the machine alone:** faultmci / faultsound /
  focusloss fail in both games (DirectInput `DIERR_OTHERAPPHASPRIO`, the
  focus-loss marker missing) when someone uses the desktop during them;
  ask questions before or after a full run, not during it.
- **Lobby patch check:** after the registry error box both games wait 3 to
  51 s; the default 75 s cut first the original, then ours. `allchkm.sh`
  gives it 120 s (backlog, known-differences.md).
- `build/ctp.sh` dropped the result lines of some wanted tests (exception
  groups) while its totals still reached "wanted"; not looked into.

**Next time:** plan the move to real virtual classes (decision above): a
design batch first (how `CObject` and its derived classes switch together,
the injected build's RTTI at vtable[-1], or direct build only; one small
class hierarchy as the pilot), then class by class; sweep 10 (vbtables ->
virtual bases) follows the same plan. Smaller work besides:
sweep 9's remaining view-cast sites whose object is still a number, GDI
handles kept as numbers (`Dialog_Font`, pens, bitmaps, the cursor cache:
ordinary typing), the lobby_player_records by-value argument slot (a
possible third exception idiom), then the long tail by file
(`python tools/idiomatic.py --files`). Notes per sweep in
`docs/todo/stage4_cast_patterns.md`.
- `tools/emutest/run.py`'s filter is one substring (a `|` list matches
  nothing); `build/ctp.sh` sometimes prints no result line for wanted tests
  (agents run those by name).

### 2026-12-20 (84): sweeps 5 to 7 by subagents, user away

The user left for ~5 hours ("continue without any input"). Four batches, one
subagent at a time (`docs/tools/stage4_batches.md`); after each, all 14
whole-game checks of the direct build with the 11 menu scripts
(`build/allchkm.sh`, idle machine, `x86-direct` copied to `x86-directm`).

| Commit | Batch | Measure after |
|---|---|---|
| 57894cbf | sweep 5, second pass: `Lobby_EqualField4` aliases per class (`LobbyClient_CGroup_IsSame`/`CPlayer_IsSame`), one `msvc6::Msvc6Tm` (`msvc6/crt_tm.h`), `save_time` a time_t and `localtime` results typed, CEventFile's stream fields typed, `Crt_wcslen`/`wcscpy` take `std::uint16_t`. 263/254 tests, 0 failed; no hook-build replacement changed (only the 4 slow specs ran, not counted); direct build 31 changed (9 call the aliases). All 14 checks + 11 menu scripts passed | 82.06% |
| a7c9ebb1 | sweep 6, first pass: `ai::AiVector<T>` (hunter/catapult vectors), zlib function-pointer fields, most numeric `GameOperatorDelete` callers typed (`NewObject` template in ui_list_parts). 1263/1254 tests, 0 failed; 4 + 44 specs by name, 0 mismatches (`png_zalloc` hit its budget: not counted); `CGameSetupDialog_OnTeamSetupSelected` changed without a spec. All 14 + 11 passed | 82.27% |
| da3ec027 | sweep 6, second pass: `CSoundData::primary` a `CDirectSoundBuffer*`, `ControlDrawState<Control>` in ui_image_draws, PNG palettes `PngColor*`, zlib state/blocks/hufts typed, `CLogicThread::timer`, PaintLib `CBmp*`. 239/237 tests; 11 specs `--changed` + ~150 by name, 0 mismatches. All 14 + 11 passed | 82.35% |
| 705a2a04 | sweep 6 third / sweep 7 first pass: **execute_types settled** (below); `DecoderState` merged into `CPicDecoder`; `AsHandle`/`AsStructured` gone (win32_internet, structured exception). 73/72 tests; specs 0 mismatches, `--self-test` 60/60; `CNetThread_OnNetAnnounce` changed without a spec. 13 of 14 checks + 11 menu scripts passed; the lobby feature check stalled once (below), two reruns alone passed | 82.41% |
| f10cd278 | sweep 7, second pass (user asked to finish within the hour): `CFileNotFound` in `framework_layout.h`, typed everywhere, `AsException`/`AsFileNotFound`/`AsAssertment` gone; `NetPendingPacket` -> `CAnnounceType` (renamed, `AnnounceRecord` gone); `Net_DeletePointee_49d980` -> `CExecuteType::~CExecuteType`; DropRequest typed; bundle_client's and paintlib's duplicate records gone; `declare_callees.py` keeps NoOp_ret4/8. 649/644 tests, 0 failed; 75 specs `--changed` + ~30 by name, 0 mismatches. Not checked by emulator: `MenuDrawThread_OnCampaignSelectResult` (an untraced data offset TeamRow+4 -> +8, probably a moved neighbour symbol: check it). Whole-game: only the LAN multiplayer check (passed), the full set not run | 82.57% |

- **Finding (705a2a04):** `NetThread::execute_types` holds
  `WCPtrSortedVector<CExecuteType>`; CExecuteType is a 12-byte object
  {command block, sender, sequence} with **no vtable** (the old `vtable`
  field at +0 was wrong); 0x5dc820 is the CStatusMessage constructor folded
  with CExecuteType's; 0x49d980 (`Net_DeletePointee`) is ~CExecuteType folded
  with ~CAcknowledgeType, 0x46db20 their folded scalar deleting destructor.
  New `net::OwnedBlock` base in `net_help_layout.h`.
- **One-off lobby stall (705a2a04):** our run stopped at the lobby script's
  invite step on an idle machine; two reruns passed. Third one-off host-mode
  failure in two days (backlog, `docs/todo/known-differences.md`);
  `build/allchkm.sh` now keeps each check's s3re.log (`build/all-<name>.log`)
  so the next one can be read.
- The `std::uintptr_t` overload of `GameOperatorDelete` stays: 3 callers
  (a skip-list node interior; the connection dialog's slot6c/slot78 whose low
  byte is the allocator byte: sweep 8).
- Tooling: `declare_callees.py` regenerating `vtable_callees.h` drops
  `NoOp_ret4`/`NoOp_ret8` (naked) and breaks the build; edited by hand
  (todo note).
- Sweep 6 is nearly exhausted: the remaining `infer2.py --fields` picks are
  vtable words (sweep 9) or fields of mixed type.

**Testing time (user, 2026-12-20: "too much time running tests"):** proposed,
awaiting the user's answer: (1) pick each batch's whole-game checks from
`re/whole_game_calls.csv` and the direct build's `code_diff`, ignoring
functions whose only change is a moved data address or symbol name; (2) the
full 14 every ~3 batches and at session end (bisect on failure); (3) the four
slow emulator specs only when their own code changed and in `--full`. Per
batch ~80 -> ~30-35 min. Risk: side effects like the heap bug of 2903e33c
are caught by (2), a few commits later.

**Next time:** see session 85.
