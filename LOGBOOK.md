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

**Stage 4 (idiomatic C++) is under way:** see `docs/progress.html` for the share
of ordinary C++; all 472 virtual classes are real (2026-12-23) (`tools/idiomatic.py`, `docs/progress.html`). Vectors know their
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

- `check_menus.py`'s `input-single-player` failed once in our build (2026-12-24, entry
  92) and never again. Possible cause, not shown: DrawFrame flips g_hitAreaReadHalf
  before it stores g_hitAreaReadCount (as the original does), and the input script's
  SyncDrawThread goes on at the flip, so a click could use the old count. If it comes
  back, start from the kept `menu-check/failed-*` folder.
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

### 2026-12-24 (92): round 8, the last of the ordinary C++

| Merge | Content | Tests of the merged tree |
|---|---|---|
| 75fb4b12 | s10/game, s10/net, four constructors named | 2166 in-process, 8 specs re-run |
| cb3708b0 | s10/tail: leftover registers, reused stack slots, address tests | 476 in-process, 48 specs in full |

Hand-written code (10,771 functions): 95.6% ordinary C++, 408 documented exceptions,
66 unfinished (81 casts, 14 untyped, 11 called; about 20 of them the shared headers
that turn addresses into variables and calls).
- Full emulator suite on cb3708b0's code: 16,636 specs, 0 mismatches; without full
  coverage only RenderTerrain, ProcessEvents, DrawPanel. Self-test 61/61.
- Results no longer compared (`eax_mask`): every direct call in S3.EXE followed until
  the register is read or overwritten, also through functions that return it: nobody
  reads one. Calls through vtables judged by class.
- Whole-game checks on cb3708b0: 13 of 14 passed at once. **`menus` failed on
  `input-single-player`** (10 of 11 scripts passed): screens same, trace different
  from the first hash (tick 32) in our run; the original's was the usual one. Not
  reproduced: the script passed twice right after, and its in-game part on a `-map`
  game (150 ticks) was identical in 13 of 13 runs of the original, this build and the
  build of 2026-12-23. Cause unproven, see "Open questions".
- `tools/compare_builds.py` also compares functions whose signature changed.
  `check_menus.py` keeps the logs and traces of a failed script.

**Next:** the user looks at the list of documented exceptions; then the 64-bit build.

### 2026-12-24 (91): the ordinary C++ tail, round 7

User: go on until done, but keep the parallel work down: six agents took the CPU to
nearly 100%. At most three heavy jobs at once, over all worktrees together.

| Merge | Content | Tests of the merged tree |
|---|---|---|
| 6f108f17 | s9/net, s9/watcom, s9/ui, s9/graphics | 1349 in-process, 16 specs re-run |
| b63f0242 | s9/framework, s9/msvc6 | 1583 in-process, 1 spec re-run |

0 mismatches, vtable_order 0 FAIL, direct_objects 0 failed. Hand-written code:
93.2% -> 94.3% ordinary C++, documented exceptions 130 -> 356, unfinished about 600
-> 260. Most new exceptions are one idiom: MSVC passes overrides and destructors of
classes with a virtual base the place of that base instead of the object
(`docs/reimplementation_notes.md`). Whole-game checks and the full emulator suite
have not run on these merges yet.

Tools: `tools/compare_builds.py <dirA> <dirB>` compares every function of two direct
builds by instructions in about 6 s (2026-12-23's checked build against b63f0242: 212
functions with other instructions). Deleting an incomplete class (C4150) is an
error now.

### 2026-12-23 (90): the last classes, 472 of 472

User: six agents allowed until stage 4 is done; the virtual classes come before
the rest of the ordinary C++ code; the screen is free for checks.

| Merge | Content | Tests of the merged tree |
|---|---|---|
| 77d819e9 | CUDPSession, CLobbySession | whole-game: 13 of 14 passed (below) |
| 9ab6a588 | nine dialogs | in-process, changed specs |
| 398634cb | registry classes, WCExcept, sound and FTP members, map select and lobby dialogs | 1017 in-process, 43 specs |
| 4c55fa6a | game setup dialog, String / unsigned vectors | 138 in-process, 2 specs |
| d91cb791 | the lobby's lists, CLobbyManager | 312 in-process, 7 specs |

**Every class with a vtable (472) is a real C++ class.** Original vtable constants
are named only by tests and by three lines of our own tooling (`lan_start.cpp`,
`determinism.cpp`). No mismatches; vtable_order 0 FAIL, direct_objects 0 failed.

Whole-game checks on 77d819e9: 13 passed; **menus did not** (7 of 11 scripts ran
out of their 140 s in the original and in ours, every screen reached identical):
too much other work on the computer (repeated below, alone: passed).

The functions that `code_diff.py` listed as changed although nobody edited them
(eight AI functions, music, menu thread) have identical instructions; only data
addresses moved.

**The virtual classes step is finished.** Evidence for the final code (d91cb791):
- Full emulator suite with the stricter harness (s8/harness): 16,636 specs, 0
  mismatches, incomplete coverage only in the bounded RenderTerrain, ProcessEvents
  and DrawPanel; self-test 61 of 61 caught. It found four CAnnounceType specs with
  2% valid cases, fixed (2000 of 2000 valid, 0 mismatches). 82 minutes on 8 workers.
- **All 14 whole-game checks passed** (22:32-23:26, nothing else running).

**Next:** the ordinary C++ tail (about 610 functions; agents' plans in
`build/setup/tail-plans.md`, rules in `build/setup/brief6.md`), then 64-bit.
