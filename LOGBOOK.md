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

**The 64-bit build is the main work (user, 2026-12-24)**, on branch `x64/base`, merged
into main per batch. Plan, rules and tools: `docs/64bit_plan.md`; progress: the 64-bit tab
of `docs/progress.html` (`docs/x64_progress.json`). Only the direct build (`s3re.exe`)
becomes 64-bit; the injected build, emulator specs and in-process tests stay 32-bit.
It simulates and looks like the original, multiplayer included. **Now: the steps towards
macOS** (`docs/portable_plan.md`; steps 1 to 3 run on Windows: the whole game without Windows'
functions but for `src/platform/`; not yet tried on another system).

**Done before it:** the direct build uses no S3.EXE address (stage 3, 2026-12-15,
`docs/standalone_plan.md`); ordinary C++ (stage 4) is finished but for about 63 functions,
handled along the way (`tools/idiomatic.py`, `docs/tools/stage4_batches.md`); all 472
virtual classes are real; whole-game coverage 92.45%.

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

- **For the user (2026-12-25):** (1) the portable program's settings (serial) for checks of what
  comes after "single player"; (2) whether our network layer must talk to the original's
  DirectPlay (assumed: no); (3) installing something to build for another system (WSL, or a Mac).

- `check_menus.py`'s `input-single-player` failed once in our build (2026-12-24, entry
  92) and never again. Possible cause, not shown: DrawFrame flips g_hitAreaReadHalf
  before it stores g_hitAreaReadCount (as the original does), and the input script's
  SyncDrawThread goes on at the flip, so a click could use the old count. If it comes
  back, start from the kept `menu-check/failed-*` folder. Likelier since entry
  94: the input script overwrote drawing data that was not drawn yet (fixed in tooling
  version 39), which could corrupt the drawing thread's stack in the same script.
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

### 2026-12-25 (99): clang's checks for undefined behaviour and memory errors

- `tools/build_clang.py --portable --check undefined|address|alignment`, findings by `tools/simulate.py`: twelve runs to their
  ends, the whole game, menus, intro and pictures. Five places found and fixed (`StrNCount`, `CreatePile`,
  `ClearBuildingFootprint` twice, settler group -1: `SettlersInGroup`), none of which changed a result (`docs/portable_plan.md`, step 4).
- Argument lists of `Crt_Output` / `Crt_Input` no longer assume a pointer (`msvc6/argument_list.h`).
- The same check over multiplayer games (LAN, lobby, three players, computers, the host leaving): one more
  place (a null entry of a pointer list), fixed.

### 2026-12-25 (98): the films

- **The 22 films play in the 64-bit and the portable program**, with our own Indeo 5 decoder and player
  (`src/s3re/host/films`, `re/film_format.md`). `tools/check_films.py`: all 35,275 pictures and all the sound
  the same as from the game's 32-bit codec, 23 s. Before, the 64-bit build could not play them.
- The spoken briefings go through the same player in these programs. What is sent to the speakers was compared
  with the film (13.8 s of the intro: every sample right).
- `tools/indeo/player_probe.cpp` shows how Windows' own player treats the game's commands (notifications, size).
- The portable program opens the manual with the user's browser (`platform::OpenDocument`).

### 2026-12-25 (97): the game with a window, without Windows' functions

- **`src/platform/`**: the system behind one small interface (window, events, pointer, sound
  output, letter shapes, message box; `sockets.h`). Only Windows has an implementation so far.
  Above it `src/portable/` has windows and message queues, GDI texts, DirectInput's mouse; the CD
  music and DirectPlay are shared with the ordinary program (`docs/portable_plan.md`, step 3).
- **261 of 261 in-game pictures identical to the original's** (`check_screens.py --portable`: buildings
  of slots 1 to 3, `screens`, `panels`, `resolutions`), main menu and savegame dialog too, and a
  savegame loaded through the menus simulates identically.
- `tools/simulate.py --window` (new): every cached trace of the original against the whole running
  game: 12 of 12 identical at 3,000 ticks, the recorded whole game (138,402 ticks) too, in 40 s.
- `DrawTextA` is written anew from measurements: `portable_drawing_check.exe` compares it with GDI
  (9 of 12,000 random cases differ). Learned: it spaces letter pairs in the font's own units,
  scaled to the hinted letter size, and drops one space at a line's end.
- **Not compared: anything behind the serial question** (single player, campaigns, LAN, lobby): the
  portable program has its own settings file, which has no serial. Not worked around; the user's decision.
- **No ties to Microsoft's C library or C++ ABI left in the game's code**, as far as this machine can tell:
  `tools/portable_names.py` (names) and `tools/portable_abi.py` (828 of 828 files compile for the ABI
  of macOS and Linux, nothing of ours unresolved). `portable_files_check.exe`: our file functions
  against Microsoft's, 24,000 random cases, no difference. Seen on the way: Windows itself now and then leaves old text
  in the gap of a file just written, emptied and written past its end.
- Global objects copied from another file's global objects at the start (three places) worked only
  by MSVC's order of files; now references.
- clang's build of the ordinary program with optimization: 12 of 12 simulations identical.

### 2026-12-25 (96): our own network layer, clang, the simulation without a window

- **Multiplayer in 64-bit:** our own DirectPlay over sockets (`docs/network_layer.md`);
  LAN, three players, computer players, host leaving and lobby games are identical to the
  original (all instances run our layer; it does not talk to the original's DirectPlay).
- **Exceptions are standard C++ in 64-bit** (`S3RE_TRY` / `S3RE_FINALLY`, `S3RE_TRY_CATCH` /
  `S3RE_CATCH`), the same `__try` as before in 32-bit. With that **clang builds the whole
  program** (`tools/build_clang.py`, two minutes).
- **`src/portable/`**: our own small `windows.h` and friends; 778 of 822 files compile with
  them (`x64_survey.py --no-windows`), their values compared with the real headers
  (`portable_headers.py`).
- **The simulation alone** (`tooling/simulate.cpp`, `tools/simulate.py`): the logic
  thread's own start and step in one thread, no window, no drawing, no sound. It repeats
  every run the original has a cached trace of: **12 of 12 identical** (3 savegames, 5
  recordings, 4 random maps), the whole game of 138,402 ticks included (202 s); at most
  20,000 ticks each: half a minute for all. The clang program too (20,000 ticks). It does
  not cover menus, drawing, sound or the network, so the window checks stay.
- **Building pictures** (`tools/input_scripts/buildings.txt`): identical on slots 1 to 3, in
  32-bit and 64-bit. The two things that differed were what was drawn how long ago (grass
  borders, the side panel's numbers), so the script has both drawn anew before a picture
  (tooling versions 41 and 42).
- Fixed on the way: a test broken by 06e25461 (`UiDialogSetters_MatchOriginal`; the code
  was right). All 2295 in-process tests pass.

- **The portable program** (`tools/build_clang.py --portable`): the simulation compiled and
  linked without any Windows header or function, `src/portable/*.cpp` instead (files,
  threads, events, timers, settings in a text file). It reads S3.EXE as data itself. **12 of 12
  identical at full length**, the whole game in 48 s.
- `build_clang.py` had built without optimization (a misspelled CMake option); fixed, so the
  clang results before this are of an unoptimized program.
- **Our own DirectSound** (`host/sound_mixer.cpp`), for systems without one; on Windows only with
  `S3RE_OWN_SOUND=1`. Every call's result compared with Windows' in a test.
- The LAN start script took itself for ready before the session knew the computer (seen in the
  original's run on a busy machine: it then waited forever); fixed.
- **A crash at the end of a menu game** (64-bit, seen once): the command recorder's wrapper of
  `MessageQueue::Push` read the logic thread's queue after the thread was freed. Our tooling, not
  the game; it now keeps the queue's address.

### 2026-12-24 (95): structures without packing (64-bit stage 4)

- `#pragma pack(1)` is gone except around about 50 structures that need it in 32-bit too
  (`docs/64bit_plan.md`, stage 4). The 32-bit direct build is the same instruction for
  instruction (`compare_builds.py`), and no class of the injected build or its tests
  changed its layout (`tools/struct_layouts.py`, new).
- All 2294 in-process tests pass: 8 minutes with `tools/run_all_tests.py --jobs 8`.
- 64-bit: pointers are aligned now. One pair of descriptions would have drifted apart (the
  plain and the template vector: `length` and `grow`); the CD audio's parameter blocks
  stay packed, as Windows declares them.
- Next: the pictures of more situations (buildings, zoom, other resolutions), the ~60
  functions left of the ordinary C++, then our own network layer (needed for the lobby and
  LAN in 64-bit and on macOS).
