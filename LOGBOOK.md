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

**All Windows code is replaced by code for every system, while the program still builds for Windows** (the
user's order, 2026-12-25; building for macOS and Linux comes after that). Followed on the progress page's tab
"Windows code" (`tools/windows_code.py`; "parts" in `docs/windows_progress.json` by hand). Three pieces:
1. **The system layer** (`src/platform/`): SDL 3, FreeType and the C++ library instead of Windows' functions, compared
   with them (`docs/portable_plan.md`, "SDL and FreeType against Windows").
2. **The game code's headers, types and functions** (`docs/windows_free_plan.md`, levels 1 and 2): done, every system function
   has a name and a declaration of our own in `src/s3re/system/`.
3. **The portable program answers these functions itself** (level 3): done, `src/portable/system/`; no `windows.h`, no import
   table there. `tools/portable_imports.py` reads it from the compiled objects: 0 functions of Windows called.
4. **What ties the code to Windows' compiler** is gone too (table in `docs/portable_plan.md`, "What macOS does not have").
**So every step before a build on another system is done, and Linux is done too** (merged 2026-12-28, `docs/portable_plan.md`, "Linux"):
the whole game with its window, GCC, ARM64 in qemu, sanitizers, files, saves, LAN with Windows. **Now macOS** on the user's MacBook
(M3 Pro, macOS 27.2.1; steps in `docs/todo/macos.md`; what it needs from this PC is packed in `../mac-transfer`), then network
games with the original (`docs/todo/network.md`), then the clean-up (`docs/cleanup_plan.md`; after macOS, decided by the user 2026-12-27; small things
such as unused scripts now). **One agent at a time, no large downloads** (2026-12-27): the PC's Wi-Fi driver `bcmwl63a.sys` crashes
Windows, probably under load.
Not run for want of a window on the Windows screen: `check_platform.py` and `check_screens.py` with the Windows portable program.
**Rule:** after each step simulate with both programs (`tools/simulate.py` alone is the 64-bit Windows one, `--program
build/portable/bin/s3re.exe` the portable one): one may break without the other.

**Done before it:** the 64-bit build (`docs/64bit_plan.md`; only the direct build, `s3re.exe`, is 64-bit; the
injected build, emulator specs and in-process tests stay 32-bit), multiplayer over our own network layer
(`docs/network_layer.md`), films (`re/film_format.md`); the standalone program without S3.EXE's code or
addresses (`docs/standalone_plan.md`); ordinary C++ (stage 4), the last casts removed 2026-12-25 (`tools/idiomatic.py`); whole-game coverage 92.68% (what is left without evidence, and why:
the archive, December, "Focus texts of December").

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

- **Decided by the user (2026-12-25):** Linux in WSL on this computer first (WSL is installed; **it needs one restart of
  the computer**, then `wsl --install -d Ubuntu`); the portable program takes the serial from GOG's `regs.cmd`; playing against the
  original game over the network eventually (`docs/todo/network.md`); servers in Go, one standalone executable.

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

### 2026-12-27/28 (104): Linux done; the clean-up planned; blue screens
- Two blue screens (26 and 27 December) from the Wi-Fi driver, not our code. Compiled files written just before were full of zeros:
  after a crash, look for them first. Windows Update and apt are slowed down on purpose.
- `linux/window` and `linux/checks` merged (results: `docs/portable_plan.md`, "Linux"). Checked again on the merged code: 12 of 12
  simulations (-O2 and -O0), 990 pictures, a LAN game on Linux, x86 build, 126 in-process tests, `CLogicThread_ProcessEvents` in the emulator with
  `--full` (15,856 cases, 0 mismatches). Open: `player_actions.txt` depends on timing (`docs/todo/evidence.md`).
- `tools/cleanup.py`, `docs/cleanup_plan.md` and the tab "Clean-up"; `docs/progress-data.js` 3 MB instead of 43. 271 merged branches and
  9 worktrees deleted.

### 2026-12-25 (103): GOG's settings, the build files for Linux and macOS
- The portable program reads GOG's `regs.cmd` at its first start; the serial goes to the game once and plain (GOG
  stores it four times over, readable only with the `Seed` the game writes itself). The menu script passes without a question.
- CMake presets `linux` and `macos` (clang, Ninja; `-fsigned-char`, `-ffp-contract=off`, `-fno-strict-aliasing`): written,
  not yet run, they need WSL's Ubuntu.
- `port/last-casts` merged: last casts; `test/same_stack.h` for the in-process tests that failed only in Release.

- `port/letters`: random texts that differ from Windows 1062 -> 16 of 12,000 (no size the game uses).
- `work/readable`: category fields typed themselves, `LoadAmmunition` (was `LoadShip`), names for unnamed fields.
- All in-process tests pass in Release for the first time (`tools/all_tests.py`); one of the failures was ours: the
  32-bit Release build's PNG gamma tables (the game uses none).

- Runs that stalled until their time limit (menu scripts, original and ours alike): our `--windowed` posted "you are
  active" to a game whose window was not in front; it then failed to acquire the mouse and showed its error box. Now
  sent before the mouse exists (tooling version 43).
- `work/lobby-server`: `s3lobby`, one Go program for real players (index, lobby, relay; `tools/lobby_server/OPERATING.md`,
  `docs/lobby_server_plan.md`). Nothing is hosted; the user decides on address, registration, chat and relay key first.
- `work/evidence`: whole-game coverage 92.45 -> 92.68% (915 functions left with tests only, `docs/todo/evidence.md`);
  `check_maps.py`, `--workshop-test`, `--desync-test`. No difference in game code.
- `work/pictures`: seven new picture scripts identical (Romans, Amazons, landscapes, mission 1). **A bug of ours:** the
  direct build's copy of `g_raceAnimations` ended at slot 401 of 446; a finished small temple crashed the draw thread.
  The other 32 tables without a fixed length were compared with what follows them: no second case.
- Common check of the merged state: five builds, three simulations 12/12, in-process tests 2299/2299 in Release and Debug,
  whole-game checks of the 64-bit program. The full emulator suite found one mismatch, in the spec, not the game code:
  ProcessEvents with group -1 reads the word before the group counts, which the spec filled with 0..2 and the game only
  ever has as 0 (ours has counted on that since b5e7d60d). `lobby` failed once: the *original's* run hung from script
  step 9 on (its steps didn't return, as with an open message box; cause unknown, it runs full screen); rerun identical.
  In the end all 16,636 emulator specs passed in full, and the five network checks.
- Pictures, portable program against the original with the new letters: all 183 identical (`build/sdlpics.sh`). The
  `place-*` pictures of `player_actions.txt` differ between two runs of the original too (4 of 60): timing.
- **Next:** the new picture scripts with the portable program (list in `docs/todo/ui.md`); after the user's restart of
  the computer Ubuntu in WSL and the first Linux build (`cmake --preset linux`).

### 2026-12-25 (102): nothing depends on Windows' compiler

- **Wide texts are `char16_t`**, Microsoft's compiler words are in `system/compiler.h`, the calling conventions can be
  defined away in one header (`src/portable/compiler_words.h`). Checks: `portable_names.py --all`, `portable_abi.py --extensions`.
- The structs `CConsoleThread`, `lobby::CHelperThread` and `CSiedlerMainWindow` carry their original class names.
- `S3RE_64BIT()` (`src/common/word_size.h`) instead of `_WIN64`; records and containers without `long` (8 bytes on macOS
  and Linux). `tools/portable_abi.py --long` reads all files with a `long` of 8 bytes and without `_WIN32`: 0 errors.
- The portable program reads GOG's settings from the user's `regs.cmd` at its first start, so nothing is behind the serial
  question any more. Our notes were wrong: `S3.EXE`'s `SingleNumber` exists, GOG's installer writes it.
- Build `release` before the emulator tests: `emutest/run.py` doesn't always rebuild that DLL.

### 2026-12-25 (101): the game code without Windows' names

- **Level 1:** 1,193 files name no Windows header or type any more; records and numbers in `src/s3re/system/*.h`.
- **Level 2:** the 159 Windows functions the game calls have names of our own; each is one line that calls the original's import
  table, so the emulator (303 changed functions, 0 mismatches) and the in-process tests see the same call.
- **Our C runtime** (`msvc6/host_crt_*`) uses the C++ library for locks, thread data and memory.
- **Level 3:** the portable program answers all of them itself in `src/portable/system/` (threads, clock, files, memory, program,
  texts, languages, settings, drawing, windows, films), under the same names. Its `windows.h` is gone (now an `#error`), and so
  are its import table and the stand-ins of DirectX's headers. Compared again: 12 of 12 simulations, files, texts, settings 0
  differences, drawing as before (510 of 6,000 with FreeType, 9 of 12,000 with Windows' letters).
- **Whole-game checks afterwards:** all 12 of the 64-bit Windows program and 5 multiplayer games (menus, saving during a run,
  lobby and LAN again after the last merge), 180 of 183 pictures of the SDL program (3 with known letter differences).
- The checks' tooling uses `tooling/tool_time.h` (C++ library) for clock, pauses and threads in all builds.
- `tools/portable_headers.py` is gone with the headers it compared; `tools/portable_imports.py` is new.
- Two files named `environment.cpp` hid a function from `portable_abi.py`; the system one is `environment_variables.cpp` now.
- **A mistake found late:** `ImageBase` read an environment variable with `getenv` that the program sets itself with Windows'
  function, so the 64-bit Windows program crashed at its start, while the portable one ran. Hence the rule in
  "Current focus".
- Eight in-process tests fail with the *Release* DLL only, also before these changes (they pass in Debug): judge those there.

### 2026-12-25 (100): SDL and FreeType instead of Windows' functions

- **The user's order:** all Windows code goes first, with the Windows build kept to compare; macOS and Linux builds after
  that. New tab "Windows code" on the progress page (`tools/windows_code.py`).
- **The portable program (`s3re.exe`) now runs on SDL 3 and FreeType**; `s3re_windows.exe` is the same program on
  Windows' functions. Compared (`docs/portable_plan.md`, "SDL and FreeType against Windows"):
  - `tools/check_platform.py` (new): real keys, mouse, messages, whole-screen pictures, sound pace, dates and time zone.
    It found, all fixed: the held pointer moved to the middle, its place after a change of size was
    not told, our own messages counted as a loss of focus.
  - letters: Windows' last step from outline to pixels rebuilt (`sharp_letters.cpp`), and two roundings
    in FreeType changed while downloading (`cmake/freetype_rounding.cmake`; found by trying: Windows rounds halves up,
    and the two products of a projection one by one). Arial and Times New Roman are the same from 10 pixels on.
  - in-game pictures: 332 of 335 identical to the original's (buildings, panels, units, resolutions, statistics); the other three, at
    1024x768, differ in 2 to 4 pixels of one letter.
  - `simulate.py`: 12 of 12 identical.
- **Our text and registry functions against Windows'** (`portable_system_check.exe`, new; Windows' registry in a file of
  its own): fixed the order of keys, the longest sizes, the kinds of some signs and the sorting of accented letters
  and hyphens; now 10 rounds without a difference.

### 2026-12-25 (99): clang's checks for undefined behaviour and memory errors

- `tools/build_clang.py --portable --check undefined|address|alignment`, findings by `tools/simulate.py`: twelve runs to their
  ends, the whole game, menus, intro and pictures. Five places found and fixed (`StrNCount`, `CreatePile`,
  `ClearBuildingFootprint` twice, settler group -1: `SettlersInGroup`), none of which changed a result (`docs/portable_plan.md`, step 4).
- Argument lists of `Crt_Output` / `Crt_Input` no longer assume a pointer (`msvc6/argument_list.h`).
- The same check over multiplayer games (LAN, lobby, three players, computers, the host leaving): one more
  place (a null entry of a pointer list), fixed. The lobby scripts: all five to their
  end (our side only), no finding.
- **Pictures of selected units** (`tools/input_scripts/units.txt`): specialists, mages, soldiers, stored groups, hold position,
  move orders: 38 of 38 identical to the original on each of slots 1 to 3 in the portable program,
  slot 1 in the ordinary one too.
- **Pictures of the statistics** (`statistics_screens.txt`): 32 of 32 identical in both programs. Found on the way: the
  portable program wrote "0.8" where the original uses the user's decimal sign ("0,8"); now `platform::DecimalSign`.
