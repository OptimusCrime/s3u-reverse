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
2. **The game code's headers and types** (`docs/windows_free_plan.md`, level 1).
3. **The 157 Windows functions the game code calls by Windows' names** (level 2), after that `src/portable/windows.h`
   and `host/` themselves.

**Done before it:** the 64-bit build (`docs/64bit_plan.md`; only the direct build, `s3re.exe`, is 64-bit; the
injected build, emulator specs and in-process tests stay 32-bit), multiplayer over our own network layer
(`docs/network_layer.md`), films (`re/film_format.md`); the standalone program without S3.EXE's code or
addresses (`docs/standalone_plan.md`); ordinary C++ (stage 4) but for about 63 functions, handled along
the way (`tools/idiomatic.py`); whole-game coverage 92.45% (what is left without evidence, and why:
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

- **For the user (2026-12-25):** (1) the portable program's settings (serial) for checks of what
  comes after "single player"; (2) whether our network layer must talk to the original's
  DirectPlay (assumed: no).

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
