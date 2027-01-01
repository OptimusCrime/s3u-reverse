# Logbook archive: December 2026

Session entries moved out of `LOGBOOK.md`, newest first. Nothing here is
current: the plan is in `LOGBOOK.md`. Search it (`grep`), don't read it whole.

### 2026-12-29 (109): the clean-up goes on, on the branch only
- All of this was made on `cleanup/drop-32bit` (merged since, entry 110).
- **Steps 6 and 7 of `docs/cleanup_plan.md` are mostly done there** (against `main`: 471,000 lines out, 46,000 in, generated files included). Member functions are members, calls are plain calls;
  classes, their members and the global objects are built and freed by C++'s own constructors and destructors; strings are values; locks free themselves; the imitated
  `__finally` is gone. What is left, by place: `docs/todo/cleanup.md` on the branch.
- **Faults found by it and put right on the branch:** an exception while the mouse overlay was updated ended the program; the report of a credits text that can't
  be read was never written (whether `main` has these two was not checked; both only on errors). Made by the clean-up itself and caught by the memory
  checker or the lobby check: faults in the lobby logon, an edit field's text freed twice.
- The lobby check that seemed to hang after "Result 9" was only a window without the focus, not a fault.
- **Checks of the newest state** (code of `67432282`): 46 of 46 simulations with the 64-bit Windows program, the portable one and Linux; mixed network games with
  the original, either one as host; lobby (`features`, `coverage`) and all 12 menu scripts; no findings by the memory checker; pictures: all 38 sets
  the same.
- **Three of these failed once and passed when repeated alone:** menus `single-player` (its log: the window lost the focus, `WM_ACTIVATEAPP 0`, and never got it
  back), lobby `features` (the *original* didn't finish its script; cause unknown, its log was overwritten), pictures `place-egyptian` (the draw thread didn't answer; probably the
  focus too, the user was at the PC, but its log was overwritten). To do: the menu and picture checks should notice a lost focus and say so.
- Known differences new with the clean-up (a clan's team search that hangs in the original, empty lists, out of memory, the order of frees after an
  exception): `docs/known_differences.md` on the branch.

### 2026-12-29 (108): the 32-bit build dropped, on a branch; all 72 missions
- **Branch `cleanup/drop-32bit`** (worktree `../wt-drop32`; merged since, entry 110): step 5 of the clean-up. Tests, hooks'
  installation, launcher, host, emulator suite and 21 tools deleted (291,000 lines); then the first part of step 7, 20,599 calls by address as plain calls;
  then the first part of step 6, the start-up stubs of 3,493 objects nothing reads (11,386 functions, 56,000 lines, `re/dropped_functions.txt`).
  **Proof: up to the plain calls the portable program is byte for byte the same** (also the Linux one after step 5), and the 64-bit one with Windows' functions has the same
  functions and sizes. The stubs' step took only the stubs and their table out of both; 46 of 46 simulations with each, pictures the same. S3.EXE runs with the launcher kept in `evidence/programs`: pictures and a mixed network game pass.
- Left of step 6: 182 start-up objects and the compiler's tables (`tools/vtable_tables.py gen` no longer runs on the branch; the step removes it).
- **`build/x64` was built without optimization and without `/EHsc`** (its CMake cache had lost the options, since when is unknown; only that folder). Made anew: 46 of 46
  simulations. CMake refuses such a cache now.
- All 72 missions are sets of pictures (`check_all_screens.py --portable mission-`): **all as the original's**, 15 pictures each. Mission 1 made no picture once
  and passed eight times after that; the log was lost, the cause is unknown (`docs/todo/evidence.md`; logs of failed runs are kept now). Evidence: 5,846 files.

### 2026-12-28 (107): downloads, settings, the backlog gone through, the evidence in one place
- **The portable program downloads** (lobby banner, updates): our own FTP client, `src/portable/system/download_library.cpp`. `check_lobby.py --portable ...
  --all-banners`: all 20 identical to S3.EXE's. An update is never started, it is a Windows program for S3.EXE.
- **Two faults found on the way, by the memory checker** (`build_clang.py --check address`): the new code freed each connection twice (the game closes
  connection and session), which ended the program now and then without a word; and, older, in all 64-bit programs, a PNG with a `pCAL` block wrote past its memory
  (pointers counted as 4 bytes). The checker's stack part is off now: it crashes by itself on `throw;`, in a program of twenty lines too.
- **`s3re --settings`** shows and changes what only `SETUPS3.EXE` could; the help pages open where capitals matter (Linux: 24 dead links before, 0 now).
- The settings' real names in `GameConfig` (`fog_speed`, `scroll_mode`, `build_help`, ...).
- **The backlog is short now** (`TODO.md`): most of it was outdated. Accepted differences are a reference now, `docs/known_differences.md`.
- **`evidence/`** (`tools/evidence.py`): what the original did, from eight checkouts in one place, not committed. `simulate.py` finds 46 games there instead of 12: all
  identical. `tools/check_all_screens.py` runs all 38 sets of pictures (1,585; 22 sets were never made
  with the original before): **all the same in the portable program.** New: `modifier-keys`, the manual's keys that are held with the mouse (waypoints, patrol,
  "all of this kind"), Tab and F12. Its first version passed without testing anything, as nothing was selected: read the log of a new script, not only the result.
- **All 12 menu scripts pass in the portable program.** Two failed at first (`game-end`, `single-player-end`): the kept originals of 11 December were traced without
  `--trace-skip-local-view`, so they could never match. Made again with S3.EXE, put in with `evidence.py replace`. Checksums don't show such a fault, a run of every check does.
- 25 scripts that had done their one job deleted (`tools/typing/`, in git before).

### 2026-12-28 (106): the original and our program in one network game
- **Our network layer speaks Windows' DirectPlay packets** (`S3RE_NETWORK_PROTOCOL=directplay`; stages 0 to 3 of `docs/original_network_plan.md`):
  `direct_play.cpp` is split into calls, session and transport; `check_directplay.py` passes in all combinations with Windows' objects.
- **`check_multiplayer.py --mixed --directplay --portable ...`: S3.EXE and the portable program, traces identical over 1,500 ticks, each as host once.**
  Also the 64-bit program, three players, a computer player, and with a third of our messages lost, doubled or delayed.
  A game set up through our lobby server, a player who gives up, a kick; host or guest killed: those left stay identical, the new host too.
  A "stalled" S3.EXE as host was the check's fault: a guest's window without focus never began its menus (`--stay-active` in `platform_sdl.cpp`).
- **The internet lobby works in the portable program** (Windows, Linux; not tried on the Mac yet): it said "Internet connection not detected", because the lobby loads
  `wsock32.dll` by name. Now `src/portable/system/internet_library.cpp`. Still missing there: the lobby's downloads by FTP (`docs/todo/network.md`).
- `--fixed-delay` crashed 64-bit programs (32-bit pointers in `net_schedule.cpp`, a test option only): put right.
- **`docs/enhancements_plan.md`** (user's wish: widescreen, zoom, History Edition, Settlers United): research and plan, **the very last phase**.
- **A plan of everything left was drafted for the user's review**: network, Mac, backlog, what the game's folder still offers, clean-up, enhancements.
  Its later steps wait for their word. Open: one program with a switch or two builds for the enhancements.
- `capture_packets.py` records without Wireshark, `directplay_packets.py` shows the packets; all of them are read without a byte left over.
- The Mac's fixes built everywhere: in-process tests 2299 of 2299, simulations 12 of 12 (64-bit, portable, Linux).
  `check_portable_use.py` failed on Linux only because its windows shared a screen: one at a time there now.
- **`docs/game_folder.md`:** every file of the original's folder (user's question). Found by it: our names of Ctrl and Alt were swapped (put right,
  names only); `0.dat` of the Amazons is used; what `SETUPS3.EXE` sets has no place on a Mac (`docs/todo/ui.md`).
- For the Mac: `build/mac-saves.tar.gz` on the PC (`docs/todo/macos.md`), film hashes in the repository.
- **Next, for the user:** the Mac's long game (`docs/todo/macos.md`, keys in `docs/game_folder.md`); then stage 5, the Mac against S3.EXE on the PC, by hand.
- **Next, without the user:** stage 6 (a killed program, wrong password in real games); `player_actions.txt` with new pictures of the original
  (`docs/todo/evidence.md`).

### 2026-12-28 (105): the game runs on macOS
- First build on the M3 Pro without a change to the game code. 46 of 46 simulations identical over their full lengths, files and
  sound mix as on Windows, all 21 picture sets identical, thread check without new kinds of reports, a real window with music.
- `portable_launcher.py` has the four options it lacked; `virtual_screen.py` runs unseen on macOS; Microsoft Sans Serif for the
  missing MS Sans Serif. With Windows' own two font files (copied by the user) all 12 menu scripts pass.
- `tools/mac_app.py` makes `Settlers 3.app`: asks for the game's folder once, settings and log in `~/Library`. Tried windowed and full screen.
- Two faults of the portable layer found by real use, both fixed: a crash when quitting during the intro film (pens freed twice), and
  the right button did not scroll (`docs/portable_plan.md`, "macOS").
- Then four more faults, found by tests and Clang's checkers, all fixed: the view jumped when a drag began (macOS), quitting in the first tenths
  of a second crashed (a null throw record), joining a LAN game read a freed name (every system), a race when the window closes during
  the film. `tools/check_portable_use.py` (new, 18 s) quits at 30 moments and scrolls with an SDL mouse.
- Address and undefined checkers: no report in 46 simulations and 28 runs of the whole program.
- `docs/original_network_plan.md`: 17 of DirectPlay's 49 messages are needed; every player needs open ports, not only the host.
- Stage 1 of it is written and merged: `host/directplay_messages.cpp`, checked by `tools/check_directplay_messages.py` (`--self-test`: 12
  mistakes put in, 12 found). The game doesn't use it, and nothing shows yet that Windows accepts these bytes.
- **State of the checks, on the merged code:** 46 of 46 simulations, 12 of 12 menu scripts, LAN on one Mac, files and system, quits and scrolling:
  pass. Pictures: 20 of 21 sets at once; `player_actions.txt` failed by 1 picture of 60 beside other work and passed alone (it depends
  on timing, `docs/todo/evidence.md`). The pictures and menus were taken before stage 1's unused files were added.
- **Next, for the user:** play `build/macos/Settlers 3.app` for 15 to 20 minutes (folder: the checkout's `Settlers3Ultimate`): dragging with
  the right button, building and selecting, a savegame named with å, ø, æ, save, quit and load, sound and music, Cmd+Tab and back. The log is
  `~/Library/Application Support/Settlers 3/s3re.log`, written anew at each start: look at it before starting again.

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
  `docs/history/lobby_server_plan.md`). Nothing is hosted; the user decides on address, registration, chat and relay key first.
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

### 2026-12-24 (94): in-game pictures compared; fast mode in 64-bit

- **`tools/check_screens.py`** (new; input script action `screen LABEL`): pictures of a
  running game, original against ours, pixel by pixel. `tools/input_scripts/panels.txt`
  opens every tab and page of the side panel (30 pictures), `screens.txt` the view (8).
  32-bit: all identical, also with our own DirectDraw (`screens.txt`). 64-bit: identical
  but for at most a few pixels of the minimap's edge, which depend on the number of frames
  drawn (explained in the script).
- **Found by it, 64-bit only:** the side panel read its numbers from the wrong place
  (`PanelDrawer::Value` used our offset for the original's), so the settlers' shares were
  wrong on the screen. The simulation checks cannot see such an error.
- **Two mistakes of our own tooling:** the input script gave the draw thread data it had
  not asked for, which overwrote frames: greyed-out pages and a crash, also in the
  original; and `--fast` had no effect in 64-bit (32-bit offsets of the timer), so every
  64-bit check until now ran at the game's normal speed.
- 64-bit, wider: the recordings fullgame-20261124, fun8, random768 and scripted-seed127
  (3000 ticks each) and the spells of the other three races are identical too.
  `check_spells.py` leaves out the bytes PlayerLost / PlayerWon never write.

### 2026-12-24 (93): the 64-bit game runs and simulates like the original

- **All 815 files compile in 64-bit**, no known cut address, no literal allocation size.
- **Low addresses (stage 2):** nine whole-game checks identical to the original: the
  recording with computer players (6000 ticks), savegame, saving during a run, random
  map, Roman spells, all menu scripts, focus loss, CD and sound faults. The two lobby
  checks and the timer fault need DirectPlay, which 64-bit Windows does not have
  (without it the game starts no network thread in the menus).
- **High addresses (stage 3):** linked at 0x140000000 with everything above 4 GB
  (`cmake --preset x64 -DS3RE_HIGH_ADDRESSES=ON`), one cut address was left; the same
  nine checks are identical.
- **A crash found by it:** a tooltip drawn with a text number nobody set overruns a stack
  buffer with picture data. First taken for a bug of the original; entry 94 found that our
  input script lost the frame with the number (`docs/todo/known-differences.md`). The
  check had passed all the same: now every whole-game check fails on an access violation
  in our log (`tools/crash_lines.py`).
- `tools/run_all_tests.py`: the whole in-process suite in parallel parts (one process
  takes over 50 minutes). All 2294 tests passed on the merged tree.
- New for it: our own DirectDraw objects (`host/display.cpp`; 64-bit Windows has no
  16-bit screen modes), the registry as 32-bit programs see it
  (`host/registry_view.cpp`), widened data tables, a guarded heap
  (`S3RE_GUARD_HEAP=1`), `tools/x64_try.py`, `x64_offsets.py`, `x64_sizes.py`,
  `x64_cuts.py`, `x64_survey.py`, `runtime_check.py`.
- Bugs found on the way were all of a few kinds, listed as rules in
  `docs/64bit_plan.md`: a second description of the same object, literal element sizes,
  unsigned offsets or indexes that stand for negative numbers, packed Windows structs.
  In 32-bit too: the lobby's group status local was 4 bytes too small (fixed).
- **An early 64-bit run changed the user's registry:** it could not open the serial's
  seed key, took the serial for invalid as the original would, and stored an *empty*
  value in the user's own copy of the key. The machine's value was never touched; the
  empty one was removed and the cause fixed. New 64-bit code that has not finished a run
  yet is started with `--registry-guard`.

**Next:** look at the 64-bit game's picture and compare it with the 32-bit one (also
`S3RE_OWN_DISPLAY=1`), the other races' spells and recordings in 64-bit, then stage 4
(no packed pointers); our own network layer instead of DirectPlay.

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

### 2026-12-23 (89): rounds 4 and 5

User: at most 2-3 agents and low load (the computer must not get hot; six agents
only until 17:00 that day), go on round after round, the screen is free.

| Merge | Content | Tests of the merged tree |
|---|---|---|
| 72e4148f | s7/controls: buttons, edit field, lists, scroll bar, CDialog (vb9-vb11) | branch: 772 in-process, specs 0 mismatches |
| 0cabb89a | s7/apps: application, threads, menu draw thread (vb6, vb7, vb13); CWaitable names | 1761 in-process, 19 specs |
| 4e5f948b | s7/sound, s7/runtime: sound, internet, CD audio; exceptions, stream buffers, type_info | 789 in-process |
| 677ac106 | s7/containers, s7/lobbysess (addresses, message handler), s8/dialogs-a (7 dialogs) | 777 in-process, 31 specs |

Virtual classes 308 -> 420 of 472, ordinary C++ 92.40% -> 93.1%. No mismatches,
vtable_order 0 FAIL, direct_objects 0 failed after every merge.
**All 14 whole-game checks passed on 4e5f948b** (17:29-18:23).

Fixed on the way: CScreenElement's delegating constructors stored the compiler's
vtable again (injected build, only when a constructor throws); HostFpInit stored
two S3.EXE addresses in s3re.exe's CRT table; HostCrtFiles_MatchOriginal's test
date was on a clock-change day, where the original reads uninitialized memory.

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

Rounds 4 and 5: next entry.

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

### 2026-12-19 (83): stage 4 batches by subagents

Lobby/multiplayer checks for 115b5bbe passed first thing. Then batches, one
subagent at a time (user: "keep going with stage 4 batches").

| Commit | Batch | Measure after |
|---|---|---|
| bcf93f36 | menu thread's element handlers `ElementThis<menus::CDrawThread>*` (own `ElementPlace` specialisation: element at +0x150), `CScreen_OnMessage` typed, `Crt_sprintf`/`sscanf`/`OperatorDelete` real signatures (44 declarations), `CRequestType::packet` a `std::uint8_t*`; generated CDrawThread methods passed `this` instead of the element (unused). 916/916 tests, emulator 0 mismatches; lobby, lobby game and the 11 menu scripts passed | 80.6% |
| 0ecfcd61 | DirectInput typed: `direct_input.h` (DIRECTINPUT_VERSION 0x0300, struct sizes asserted), `CDirectInputDevice : CObject` with `IDirectInputA*`/`IDirectInputDeviceA*`, DI* wrappers with SDK types, folded getter 0x618250 typed per class (`TYPED_GETTERS`: HWND / Win32Handle). Finding: the cooperative level 6 is DISCL_NONEXCLUSIVE\|DISCL_FOREGROUND (old comment said EXCLUSIVE); a first wrong try was caught by ConsoleEnterState_MatchOriginal. Full ctp 1081 run with that 1 failure, after the fix the 14 tests of the touched files pass; emulator 0 mismatches; AI replay (6000 ticks) and the 11 menu scripts (incl. real input) passed | 80.73% |
| fceb5051 | registry keys are `HKEY`s (SDK `HKEY_*` constants, ADVAPI32 imports take `HKEY__*`), `OnMouseData(const DIDEVICEOBJECTDATA*)`, typed getters for CRegistryKey / CInternetHandle / CMemoryBlock. 1447 tests 0 failed; emulator only the 4 slow specs (not counted); 19 of 25 code_diff changes are data-address shifts. `RedirectRegCreateKey` (tooling, `--ftp-dir`) changed register allocation only: tooling version not bumped. Lobby patch and the 11 menu scripts passed | 80.79% |

**Gains per file-by-file batch are down to 0.06-0.2%** (estimate given to the user: ~50 batches to 90%, ~100 to near 100%, realistic ceiling ~95%). User agreed (2026-12-19) to one analysis batch: sort the remaining 2,514 casts by pattern and find mechanical sweeps like `deleting_destructors.py`.

| Commit | Batch | Measure after |
|---|---|---|
| 54dca916 | analysis: `tools/typing/cast_patterns.py`, `docs/todo/stage4_cast_patterns.md` (3009 items in 1994 functions, 1432 functions with exactly one; no second sweep as big as deleting destructors; ranked sweeps; ceiling ~87% mechanical, ~88% with exceptions, 96-98% with real classes and the long tail) | 80.79% |
| 9065ecbd | sweep 1: `tools/typing/forwarders.py`, 52 calls through local forwarding helpers -> `S3RE_CALL`, helpers removed (18 host_crt rewrites held back: the tool lacks a namespace check). 136/135 tests, 6 specs 0 mismatches; AI replay, savegame and random map passed | 80.92% |
| 2903e33c | sweep 2, first pass: 9 hooked functions take their class as self (`CDirectXApplication*`, `CLocalPlayer*`, `CLMGeneric*`, `CGameNetSession*`, `RequestNote*`, ...), `DirectX_GetApplication` called as the argument-less cdecl it is, 4 `As*` helpers gone. Only 3 functions changed machine code (no ECX/EDX zeroing before that call), all with specs: 7 specs 0 mismatches, 51/49 tests. Most of the 73 "one-class" selfs are byte views or folded getters (sweep 4); the rest is listed in the todo | 81.07% |

**User decisions 2026-12-19** (in `docs/standalone_plan.md`, stage 4):
folded functions get one typed alias per signature; casts the original's
memory forces go through one named helper per idiom and count in a
separate "documented exception" column. **Next:** sweep 2 (untyped self
always cast to one class, 75 functions), then 3 (`Address`/`Word`
helpers), 4 (folded aliases), 8 (exception column in idiomatic.py).

| Commit | Batch | Measure after |
|---|---|---|
| 1dbf1136 | sweep 3, first pass: pointer-to-number helpers -> real parameter/result types (`CMapFile_AddChunk(const ChunkHeader*)`, `Lobby_ScaleBy4_44c450 -> RECT*`, ImageDescription copy, DpName `char*`, ...); 19 of 204 items: the family is a long tail, not one root. 345/342 tests, 8 specs 0 mismatches (PrepareDrawData's spec hit its time budget at 527/620 blocks: not counted); AI replay and menus passed, **the lobby feature check failed** (below) | 81.28% |

**Finding: the host's heap was not the original's (fixed in the next
commit).** The lobby feature check failed on 1dbf1136 (twice): the lobby
dialog's private chat slot flags +0x5e7c read 100,0,48 / 95,0,48 instead of
0,0,0, the move mask +0x5e34 3407907 instead of 0, and one run stalled at
the script's invite step. Neither the original's constructor nor ours
writes those fields; the original gets zeros from its C runtime's private
heap (`_heap_init` 0x628496: `HeapCreate(0, 0x1000, 0)` into `_crtheap`
0x7e9740, used by `_heap_alloc`), ours took the blocks from the process
heap shared with our DLL, logging, DirectX and Winsock (the garbage was
ASCII text). Bisected in ../wt-checks (`build/bisect-lobby.sh`): 9065ecbd
passes twice, 2903e33c fails twice, 2903e33c without its DirectX
application part passes; that part changes no behaviour, it only shifted
our process's allocations. Fix: `msvc6/host_crt_heap.cpp` allocates from a
heap of its own made like the original's. With it, on 1dbf1136 + the fix:
all 14 whole-game checks and the 11 menu scripts passed;
HostCrtHeap/CrtHeap tests pass. `HostCrtFiles_MatchOriginal` fails with and
without the fix (one file's times differ by 3600 s: backlog,
`docs/todo/known-differences.md`).

| Commit | Batch | Measure after |
|---|---|---|
| 0a1365f3 | sweep 4, first pass: typed aliases for folded functions (`S3RE_FOLDED` in `game/call.h`: one alias per caller signature for NoOp_retN, JmpThunk_*, AdjustorThunk_*; hook build still calls the original address); GameConfig +0x84 typed as the sound format (1, 2 or 4), not a map-file pointer. 1882/1868 tests, 0 failed; emulator: no covered function changed in the hook build (only the 4 slow specs ran, not counted); 173 functions changed in the direct build. All 14 whole-game checks and 11 menu scripts passed; `saveduring` hung once at startup (our run, right after the CD-music MCI open, launcher timeout) and passed on its rerun (backlog) | 81.44% |
| a14710d1 | rest of sweep 4: `typecall.py` knows `...` (extra arguments one dword each, never an object); `Hooked_DebugLog`, `HostCrt_Fprintf`/`Execl`/`Spawnl` ordinary typed calls; FILE struct in `msvc6/crt_file.h`; `HostCrt_Free(void*)`; DebugLog's folded `ret` as `EmptyDestructor`/`EmptyCleanup` (fixes 3 direct-build deleters that called our DebugLog with the object as format); 11 per-class aliases for `SHARED_GETTERS`, no generated method casts `this` any more. 1533/1523 tests, 0 failed; no hook-build function changed; 56 functions changed in the direct build | 81.68% |
| 43484f69 | sweep 5, first pass: the 13 `MapEffect_Make_*` builders take `std::uint32_t tick` (Edx()/Tick() helpers gone), time_t locals typed. 49/48 tests; 6 specs 0 mismatches (UpdateSoldier 290/294 blocks in quick mode). Whole-game on this commit: all 14 checks passed; menu scripts 10/11, `input-single-player` crashed once at game launch (ours, exit 0xC0000409, after game-setup, screens equal up to there) and passed on its rerun (backlog) | 81.90% |

**Next time:** continue the sweeps of `docs/todo/stage4_cast_patterns.md` by subagents (`docs/tools/stage4_batches.md`): rest of sweep 5 (callee parameter types: `GameOperatorDelete` per file, `Lobby_EqualField4` aliases per class, save header `save_time`, localtime results, stream read/write), then 6 (typed fields), 7 (self casts, bases), 8 (the "documented exception" column, user decision 2026-12-19). After each batch: the whole-game checks picked from its direct-build code_diff (`build/allchkm.sh`, idle machine). Watch the two one-off host-mode failures (backlog, known-differences.md): keep the log of a failed run.

### 2026-12-18 (82): eight batches overnight by subagents

Run as the user asked (evening of 2026-12-17): one subagent at a time, each
doing one batch by `docs/tools/stage4_batches.md`, the main session checking
the report and the pushed state between them. "Ordinary C++" went from 68.5%
to 72.9% (unchecked casts 4,350 -> 3,458, untyped objects 809 -> 597).

| Commit | Batch | Measure after |
|---|---|---|
| 14129b9c | lobby: the sender is a `lobby::SocketAddress*`, message fields `CLMGeneric*`; `tools/typing/retype.py` | 69.6% |
| 3260ec85 | lobby: status list, player address, `CLobbyClientError : CException`, typed vectors | 70.0% |
| 9fb824d2 | console thread is a `CGameAppDraw`, drawers `CGameDrawer`s, `framework::AllocateObject<T>` | 70.3% |
| 925eeb0c | `CNetBounceThread : NetThreadBase`, `CWaitableBag : CObject`, `CTimer : CWaitable`, FTP and menus net thread | 70.7% |
| 24a70612 | UI overrides take `ui::ElementThis<Class>*` (the virtual base's place; untyped in ui 166 -> 53) | 71.5% |
| 1c07fbe8 | list box items, list view columns/lines, game setup vectors | 71.8% |
| 866b57ff | Watcom skip lists, iterators, intrusive list insert | 72.4% |
| 275d63f3 | net messages and event packets typed (`std::uint8_t*`, `CurrentStepMessage`) | 72.5% |
| 7def1900 | net pending packets (`watcom::PointerVector<T>`), protocol message vectors `ValueVector<CLMGeneric>`, sync list | 72.9% |
| 58fcc853 | (morning, user awake) `watcom::PtrVector::data` is a `void*`; `tools/typing/vector_data.py` | 73.3% |
| 439e56a1 | ten files' vector helpers take element pointers/structs (`ImageDescription`, `ServerData`) | 73.7% |
| adff8e1c | lobby vector members, vector_init, protocol and menu net helpers per element type | 74.3% |
| d4f1e956 | lobby vector elements by type, Assign helpers return `void*`, finds take `const void*` (vector-data numbers 50 -> 34) | 74.4% |
| 50ae2d54 | 193 deleting destructors take their object typed (`tools/typing/deleting_destructors.py`; untyped 591 -> 398; message's 147/34 split should read 139/35) | 76.3% |
| 76b30ff8 | string members and thread destructors typed (`CWin32Handle*` part at +4, `CEventFile*`) | 76.6% |
| 52405007 | `tools/declare_callees.py` handles template parameter types and forward-declared types again (regen.sh works) | 76.6% |
| 40869b9e | the application classes typed (CApplication chain, `framework::ThreadThis<X>`); the message's counts should read 13 functions in win32_app_destructors.cpp and 17 changed constructors/destructors | 76.7% |
| 8ce8725a | `g_app` is a `framework::CApplication*`, window classes (`CWindowBase*`) and net/menu thread destructors typed (message's "5 WindowProcs" should read 4) | 76.8% |
| 73ee383b | lobby_frames.h: `Cleanups` take typed destructors (`tools/typing/cleanups.py`, ~230 sites), throwers, string/message calls; 22 lobby functions changed without emulator specs, so the 4 lobby/multiplayer whole-game checks were run: all passed | 77.0% |
| 2528b0c8 | lobby readers in handler tables (`lobby_message_fields.h`), 12 frame thunks with typed self/args, session constructor's member table gone; non-test `Call`/`Address`/`Pointer` 103 -> 17; 19 functions without specs, the 4 lobby/multiplayer whole-game checks passed | 77.1% |
| 04a46912 | ui: dialog buttons `CButton*`, `RunModalDialog(CDialog*)`, logon dialog, menus drawer `primary`; globals `.get()`; 28 unused helpers removed and 21 test-only ones moved to test sections (part of the gain); ui casts 887 -> 762; the 4 lobby/multiplayer whole-game checks passed | 77.75% |
| 02d1cdb0 | (user: keep going with stage 4) `CWin32Handle::handle` is a `Win32Handle` (void*), `MessageQueue_Push(const void*)`; `tools/typing/unused_helpers.py`: 45 dead helpers deleted, 77 test-only ones under `S3RE_WITH_TESTS` (139 of the 162 casts removed, and 122 functions left the count: most of the gain); 1 function's machine code changed (symbol name only) | 78.8% |
| 0595c8c2 | `MessageQueue : CWaitable` with `CEvent*` event, `CWindowBase::window` an `HWND` (`struct HWND__;` forward-declared), CTimer's timer fields function pointers (message's "5 by names only" lists 4) | 79.1% |
| c22afc3b | computer players and their queue `MessageQueue*` (AI code identical), winsock wrappers take pointers, net callees typed; net casts 655 -> 548 | 79.6% |
| 7162cb15 | ui: `CScreenGroup::captured`, `CStaticSurface::surface`, 8 handlers' senders typed, dialog views replaced by their classes; ui casts 743 -> 672; 3 main-menu handlers changed without specs: the menu check (11 scripts) passed | 79.95% |
| d4c32a86 | `declare_callees.py` keeps global types global (regen.sh builds without hand edits); `CFunctor::owner` a `CControl*` (only ~8 casts: owner/handler are not read at Bind sites), functor invokers, base-slot stubs, NewGame calls typed; menu check passed | 80.0% |
| 115b5bbe | `CLobbyManager_HostGame`'s pointer parameters typed, `HostGameArgs` struct, `CLobbyManager::GetState` (0x601270); net_thread_announce typed calls and `PointerVector<CRequestType>`/`<CAcknowledgeType>`; `CUDPSession::senders` typed; `CException : CObject`, MM/MCI/DirectPlay/DirectDraw exceptions as subclasses (61 declarations). Commit message says GetState replaces 4 casts: 5 casts at 4 places. HostGame and OnNetAnnounce changed without emulator specs: the 4 lobby/multiplayer whole-game checks passed on an idle machine (2026-12-19; host 324 variables checked, 0 written past their end, no faults) | 80.4% |

- **Evidence per batch:** debug and direct-release builds, inventory check,
  `code_diff` read function by function, in-process tests of everything
  changed (all passed in the end), emulator specs of the changed functions
  (0 mismatches; specs that `--changed` missed run by name). Functions whose
  machine code changed without an emulator spec are named in each commit.
  The five slow specs were never counted as passed.
- **Whole-game checks:** all 14 with the 11 menu scripts passed after batch 4
  (925eeb0c). After batch 8 (275d63f3), the
  night's code up to batch 8: all 14 and the 11 menu scripts passed again.
  Batch 9 (7def1900) has its in-process tests (674 passed) and 84 emulator
  specs (0 mismatches) but no whole-game run yet; its only changed function
  without a spec is `Lobby_CLMMessageBlock_GetMessages`.
- **Whole-game checks on 439e56a1** (covers batch 9 and the `void*` change):
  13 of 14 and the 11 menu scripts passed. The lobby feature check failed
  once because the *original's* run stalled (its script never finished:
  "Whisper: Player not found") while an agent ran tests on the machine; run
  alone it passed with every log identical. Run the lobby check on an idle
  machine.
- **Whole-game checks on 40869b9e** (covers everything since 439e56a1), on an
  idle machine: all 14 and the 11 menu scripts passed.
- **Vector data as numbers:** `grep -rE "reinterpret_cast<std::uintptr_t>\([^()]*(\.|->)data\)" src/s3re`
  168 after 58fcc853, 86 after 439e56a1, 50 after adff8e1c (23 in tests).
- **Findings on the way:** our CGroup::Clear read 8 bytes past a 0x40-byte
  local (a 0x48-byte record); ours now zeroes the bytes the original's
  CGroupInfo constructor never writes (documented, masked exactly). A first
  try at calling Net_IsLocalPlayerId without ECX was taken back after
  emulator and test mismatches.
- **Process slips:** batch 5's agent edited sources during a build (everything
  was rebuilt and tested afterwards); batch 2 moved some casts into
  `FrameAt<T>` in lobby_chat_command.cpp (counted, but not real progress).
  Batch 8's commit message says 20 emulator specs; it was 19.
- Batches typically took 35-65 minutes and 240-300k tokens each. Gains per
  batch fell from 0.4-1.9% (morning) to 0.1-0.2% (afternoon); 04a46912 got 0.7%.
  Asked the user (evening) whether to keep going, switch to 64-bit or pause:
  "keep going with stage 4 batches".

**Next time:** (0000) ui: MenuDrawThread handlers' `self` as `ui::ElementThis<menus::CDrawThread>*`,
CControl_AcceptsFocus / NoOp stubs untyped;
(000) `CRequestType::packet` as `std::uint8_t*`; net_thread_announce's 4 casts at
folded-function boundaries (0x5dc820, 0x5bd200); directx_input's `Method`/`Value`/`CreateFn`,
win32_throwers' sprintf/FormatMessage casts; `kBagWaitFor`; the folded `GetHandle`
0x618250 returns a number (~6 casts: per-class getters or direct reads);
command handlers' `sender` as a number (~155 declarations for ~12 casts);
(00) the last 11 non-test `Call`/`Address`/`Pointer` uses: GamePlayerStatusInsertAt's
value, GetPatchInfos' result vectors, the chat log as an `old_ios` stream,
`CLobbyServer::GetSecond`; then move the helpers into a test header;
(0) framework untyped (113): win32_throwers.cpp and directx_input.cpp (the
throwers and DirectX exceptions as CException subclasses, ~16),
framework_helpers.cpp, win32_app_start.cpp (needs a place type for the
CMessageQueue part, like ThreadThis), folded_getters.cpp (shared between
classes: per-class views or direct field reads); CFTPThread_Destroy;
`MessageQueue : CWaitable`;
(1) the last 34 vector-data conversions (4 kept on purpose, null-slot tests): number-based `Call(...)`
helpers in lobby_chat_log (`BacklogAt`/`AssignFromTemporary`),
lobby_get_lobby_server, lobby_logon_to_server::ServerAt, lobby_chat_received
(`AssignOrDefault`); the "EAX = data" `Assign` helpers in lobby_containers,
lobby_record_vectors, net_small could return `void*`; `EqualElements(uint32)`
(sorted_find, lobby_containers) as `const void*`; build/ctp.sh runs groups 5-6
unfiltered with fewer than 81 test names (fix it);
(2) net (batch 9 did the pending vector and protocol message vectors): the
net thread's `outgoing` vector as `PointerVector<CRequestType>` (shares
`InsertAt`/`RemoveAt` helpers with net_thread_announce.cpp), skip-list
iterator casts in protocol_player_state.cpp, then lobby_frames.h,
menu_net_thread_lists.cpp, menu_net_thread_leave.cpp, net_thread_tick_message.cpp; (3) ui: lobby_logon.cpp, menu_drawer_surfaces.cpp,
controls.cpp (virtual-base pointer work), the menus drawer's `primary` as
`CPrimarySurfaceObject*`; (4) a common Watcom base (WCExcept) for the folded
WCSkipNonTempBase_Destroy 0x423a10; `fileformats::SkipListDict` deriving from
`SkipNonTempBase`; `SLink` without payload; (5) `CLandscapeSurface :
COffscreenSurface`; `CConsoleThread`'s virtual bases; (6) the older list in
the session 81 entry (262 -> 250 calls with hand-written types, slot calls
through helpers, drawer surface slots, slow emulator specs with `--full`).

### 2026-12-17 (81): vectors, interfaces, DirectPlay and the lobby typed

"Ordinary C++" went from 65.6% to 68.5% of the functions (unchecked casts
5,117 -> 4,350, calls by table slot 377 -> 13). Seven code batches:

- **Vectors** know their elements' class (`watcom::ValueVector<T>`);
  **virtual calls** go through interfaces (`Virtual().Method()`).
- **DirectPlay** (`framework/direct_play.h`), its sessions and players;
  `msvc6::DynamicCast<T>` for all dynamic casts.
- **Calls through local wrappers** (`Call(CallAddress(S3RE_CALL(..)), ..)`)
  became typed calls and methods: 333 + 207. They had hidden their casts, so
  the percentage fell for a moment.
- **The lobby:** `lobby::MessageHandler` (the session's part at +0x48),
  `lobby::GroupRecord` for group entries, strings and groups as parameters.
- **New scripts** in `tools/typing/`: `tomethod.py`, `bufobj.py`, hints for
  parameters and results in `infer2.py`. About 410 declarations were typed by
  inference; read its picks, some name a wrong class.
- **Evidence:** every batch had the emulator specs of the changed functions (0
  mismatches) and its in-process tests; at the end all 14 whole-game checks
  of the direct build with its 11 menu scripts passed (the final code).
- `LobbyGroup_MatchOriginal` failed once: it compared the build number of an
  emptied group, which the original's CGroupInfo constructor 0x5e2d20 never
  writes. Those bytes are left out now. In Release the test still fails, on
  another difference (`docs/todo/readability.md`).
- The five slow emulator specs (CGraphicsData_Open, CDrawer_DrawPanel,
  CDrawer_DrawFrame, CLogicThread_SaveGame, CLogicThread_PrepareDrawData)
  still have no complete recorded pass.
- `build/x86-directm` (the whole-game checks' program) is a copy of
  `build/x86-direct`'s output: building it writes to `x86-direct`, so copy
  `s3re.exe` and `s3re.map` over before running the checks.

**Decided by the user (evening of 2026-12-17):** work on through the night
with subagents, one at a time, at this session's token pace; first get rid
of the dynamic access (this stage), 64-bit after that. The agents' guide:
`docs/tools/stage4_batches.md`. Estimate given for the rest of the stage: 25
to 50 hours at this session's pace.

**Next time:** (1) the
files with most casts: `lobby_text_reply.cpp`, `console_thread_small.cpp`,
`lobby_session_logout.cpp`, `lobby_group.cpp`, `console_enter_state.cpp`;
the sender of the lobby's messages is a `Lobby::CAddress*` kept as a number;
(2) the 262 calls with hand-written types; (3) slot calls through local
helpers that `idiomatic.py` doesn't see (`waitable_bag.h`,
`drawer_lifetime.cpp`, `draw_thread_steps.cpp`,
`net_thread_acknowledge.cpp`, `drawer_stop_video.cpp`,
`menu_drawer_video.cpp`); (4) the drawer's surface slots: no caller in our
code reads the result of ReleaseSurfaces, Shutdown or
SetConfiguredDisplayMode; `Initialize`'s is kept by the draw thread, and
RestoreSurfaces, ReleasePalettes, CreateSurfaces and InitSurfaces hand theirs
on, so follow those first; (5) the slow emulator specs with `--full`.

### 2026-12-17 (80): checks passed, progress page, whole-tree typing

- All 14 whole-game checks of the direct build passed on 926b6346
  (`build/allchkm.sh`); session 79's three commits are pushed.
- The computer player's agents: slot 8 (`Run`), `AI_RunMilitary`, the expand
  agent's `MakeBuildOrders` and `BLACK_BOARD_NOTE::ReportToRequester` return
  nothing (no caller in S3.EXE reads EAX). Slots 3 and 4 keep their result:
  the original's dispatch loop reads AX. `LOCAL_WARE_REQUEST_AGENT::WorkOnNote`
  returns just 100; its test and spec compare AX. Evidence: 24/24 in-process
  tests, the emulator specs with 0 mismatches. No whole-game check yet.

- **Progress page:** "Ordinary C++" on `docs/progress.html` (user request)
  shows how much code still reaches memory by address or calls by table
  slot; `tools/idiomatic.py` measures it. 49.4% of the functions were
  ordinary C++ when stage 4 started, 65.6% now.
- **Whole-tree conversions** (`tools/typing/`, list and leftovers in
  `docs/standalone_plan.md`): useless casts, inferred types, real base
  classes, calls with real signatures, test code out of the direct build.
  Unchecked casts 7,370 -> 5,117, hand-written call types 1,400 -> 288 since
  the start of stage 4.
- **`tools/code_diff.py`** compares the machine code before and after, so
  only functions that really changed need tests. Emulator: 0 mismatches
  (it caught one bug of ours: an overload that called itself, so that is
  a build error now). The five slow specs have no recorded pass.
- Four in-process tests fail in Release only, also before today's work
  (`docs/todo/readability.md`).
- Two pushed commits (1c541865, 6d47439e) don't build as `direct-release`;
  d8ca58d4 fixed it.
- Whole-game checks on 9971b2cf: all 14 pass, and the 11 menu scripts.

**Next time:** (1) the vectors as templates with typed elements; (2) the
calls by table slot, one interface struct per class; (3) the drawer's
surface slots: the results of 4, 5, 6, 11 and 12 look like leftovers (the
base class's Disconnect, SetDisplayMode and PlayVideo ignore them); still
to check are the callers of 3, 7, 8, 9 and 10. `CSurface::RestoreIfLost`
returns a real 0/1. (4) The emulator's slow specs with `--full` (skipped
at the user's request on 2026-12-17).

### 2026-12-16 (79): typed calls, and four bugs our own conversion made

Stage 4 went on: calls that described a function with a hand-written type
(`S3RE_CALL_AS`) went from 1,053 to about 530, shared helpers replaced many
copies (`watcom/error_hook.h`, `msvc6/throw.h`, `msvc6/format.h`,
`framework/waitable_bag.h`, `watcom/isv_slist.h`, `ai/ai_map_access.h`), and
the private `WideString` structs became `msvc6::WString`. A player setup's
byte +0xc is now `is_local` (was `attach_flag`): probably "this computer's
player", since only it sends its setup and records typed keys.

Bugs the conversion introduced. Already pushed: drawing an animated button's
image had `GetSequenceFrame` write 20 bytes into a 4-byte local. Found by the
tests before a push:
- the menu cursor: the original negates a copy, ours negated the object;
- `SendGameStatusToLobby`: a wrapper that looked up the player's setup was
  unpacked as if it passed its argument on;
- `note + 8` on a pointer that had become typed (now `note->id`);
- `CMainMenu::OnOptionButton`: `GetByte189` was declared to return 32 bits,
  so `!= 0` looked at more than the byte. The getters of single bytes
  (`GetMemberByte68/189`, `Menu_FtpByte8C`, `CSoundData_IsEnabled`,
  `String_EqualsText`) now return a byte.

Then: the registry key class takes strings and pointers instead of numbers
(a duplicate key struct in `console_patch_keys.cpp` is gone), about 470
calls through helpers (`Call`, `CallOn<k>`, `CallThread<k>`...) became typed
calls or methods, and destructors of 25 classes return nothing. A test that
records the object of a function that ignores it (TileDistance,
Dialog_GraphicsData) compares noise: use a stub that doesn't record it.

Then about 750 functions that returned only what happened to be in EAX, and
whose result no caller reads, became `void`. In-process tests hand such a
function over with `test::AnyFunction` (it returns 0 for a void function);
the emulator doesn't compare EAX for them. The conversion script removed two
real effects, both put back before any commit: `return ++view->unmatched;`,
and the call through a table in `CPlayerProtocol::ReceivedCloseConnection`
(the connection would not have heard that the other side closed).
`tools/lost_side_effects.py <old commit>` now compares the calls and
assignments of every function made void with the old body.
Whole virtual slots went too: the lobby session's message handlers and every
thread class's `OnStart`/`OnExit` (`CThread::Execute` ignores both).
Our naked forwarders are declared `void X();` whatever they return, so they
are excluded from the emulator rule.

The whole-game checks of these commits passed the next day (session 80).

### 2026-12-15 (78): methods and objects, and an endless recursion

- 73 classes with methods: the network session, locks, events, handles,
  threads, constructors and destructors, the UI controls
  (`ui/controls_layout.h`) and the lobby manager
  (`ui/lobby_manager_layout.h`). Raw `Field<>` accesses of typed objects
  became members, with the offsets taken from the compiler.
- **Found by the whole-game checks, not by the emulator:** two functions
  that call their base class's version called themselves after the
  conversion (CFileMapping::Close, COffscreenSurface::RestoreIfLost): a
  stack overflow at the start of the game. The emulator ran the original's
  bytes for such a call. It now reports calls to itself; all 16,620 specs
  ran with that check (quick mode, 0 mismatches; 9 hit the time budget).
- A check run that is stopped can leave `lobbyserver.exe` behind, which
  locks its log; `tools/leftover_processes.py` lists it now.

Later batches (2026-12-15/16), each with the emulator run on the changed
functions: one layout for each lobby dialog and the lobby protocol's
objects; the threads as a class hierarchy (`CWaitable` .. `CGameThread` ..);
the five large menu dialogs as structs, with 15 local views removed; 61
integer fields turned into typed pointers; one `menus::CNetThread` for nine
local copies (+0xd0 is the game's name, not the player's); the large
dialogs' constructors write named members. The whole-game checks passed up
to `e1c015ff` (pushed); the later batches still need them.

After that (2026-12-16): the controls and dialogs are a class hierarchy with
a real `CScreenElement` base (`Element()`); virtual calls go through
`game/ui/element_virtuals.h`; one UI message type, `ui::Message`
(`ui_message_views.h` is gone); callbacks are `ui::CFunctor` objects; the
scroll bar, spin control, progress bar and lists have real sub-objects.

- **A bug this introduced, found by the checks:** `CMessageBox`'s
  constructor passed its buttons instead of their elements to `AddChild`
  (a crash after the lobby log on). `ElementOf(void*)` in
  `screen_element_layout.h`, a plain cast, accepted any typed pointer; it
  is now `AsElement`, so such a call doesn't compile.
- **The emulator doesn't cover the constructors:** they have in-process
  tests only, so `run.py --changed` says nothing about them. Run
  `s3re_launcher --test` with a UI filter for every UI batch.

### 2026-12-15 (77): no image range

- **The direct build runs without S3.EXE's addresses** (stage 3 step 6,
  `docs/standalone_plan.md`): about 1,100 function addresses used as data
  became `S3RE_CODE` (`game/call.h`, `tools/code_addresses.py`), tests are
  left out of that build (`S3RE_WITH_TESTS`), the host puts the image in a
  block anywhere and keeps the function list as a table instead of writing
  jumps. Direct build vs original: REPLAY OK (3,000 ticks), SAVE CHECK
  OK, RANDOM MAP CHECK OK, MENU CHECK PASS (4 scripts).
- **The injected build is the same machine code** but for four functions
  (`run.py --changed`: 4 of 16,620 specs, all pass).
- Found on the way: the span tables g_shadeSpans / g_maskedSpans were
  missing from the relocated pointers (typed as integers); MSVC casts the
  address instead of the value of a constexpr variable bound to a
  reference template parameter (`S3RE_CODE_PARAM`).
- The direct build is one program, `s3re.exe` (step 7); a LAN game on the
  direct build is identical to the original's.
- **Real variables (step 8, done):** 316 `S3RE_GLOBAL`s have storage of their
  own in the direct build, with red zones. Five declarations were too
  small for the original's object (g_syncChecksums, g_cdAudio, g_cout,
  g_cerr, g_protectCdImage). Constants stay in the copies: the serial
  check reads past the end of its table, like the original.
- Eight names are parts of a larger variable (`S3RE_GLOBAL_PART`); they
  had separate storage in 61fa4f21 (wrong, fixed after it), overlaps no
  longer compile. `AiVector` starts at the vector's allocator word now.
- The direct build no longer constructs the 3,493 static objects nothing
  uses (`tools/unused_statics.py`): 182 C++ initializers instead of 3,675.
- Our copy of .data ends at its last constant: no variable is left in it.
- **Windows functions (step 9):** the 157 import slots are variables filled
  with s3re.exe's own imports (`S3RE_IMPORT`); S3.EXE's import table is
  not resolved any more. `check_lobby.py --host`.
- **Texts, tables, class data, data file (steps 10 to 12):** both copies of
  S3.EXE's data sections are gone (`S3RE_TEXT`, `S3RE_CONSTANT`,
  `tools/game_texts.py`, `tools/class_data.py`, `s3re_data.dat`).
- **First lobby runs of s3re.exe:** 13 calls skipped our tooling's wrappers
  (no `--lobby-server`: the game tried its default lobby server); fixed
  with `S3RE_CALL_TOOLED`, checked by `call_lint.py`. Lobby features, patch
  download, lobby game, faults and focus loss: identical to the original.
- `check_spells.py` / `check_save_during_run.py --host`; both identical
  to the original on the direct build.
- Full `--test` (Debug): 2282/2282, on the build before the LAN tooling
  and launcher edits and before step 8.
- The LAN tooling read the menu data's one-byte busy flag as four bytes
  (the guest could wait forever on uninitialized padding); original-mode
  tooling version 37.
- Builds compile in parallel (`/MP`): 12+ minutes -> about 70 s.
- Check scripts: `--build x86-direct/Release` takes the original's side
  from the normal build; `check_menus.py` / `check_scripted.py --host`.

### 2026-12-14 (76): coverage round

- **Whole-game coverage round** (user's decision, time-boxed to one
  evening, target 93-94%): 91.34% -> **92.45%** of all code (+82
  functions, about 25 KB). Analysis first: of the 1,056 tests-only
  functions, 190 (51.7 KB) are called directly by code that runs and 615
  (42.8 KB) are reached through tables, but much of that is dead in
  practice: libpng's gamma/background/shift transforms (PaintLib never
  asks for them), the 22 CLMMessageHandler base handlers (CLobbySession
  overrides every id that reaches them), container error paths. Three
  agents in worktrees (cov-errors, cov-net, cov-lobby; merged and
  recorded from build/coverage-logs/round with tools/record_log.py):
  - error paths: new `--fault` kinds seh-timer, dd-display-mode,
    dd-pixel-format, dd-overlay-caps, co-create-guid, heap-alloc[:BYTES],
    box-no, registry-copy, dd-restore; `check_scripted.py
    --registry-setup` (tools/registry_copy.py: a copy of the game's
    registry key in HKCU, presets patches, gdi-mouse-off, no-alpha);
    input-script action `msg`. Checks: registry-detach, no-alpha,
    fault-seh-timer (appends to Settlers3Ultimate\errorlog.txt as any
    crash does), fault-dd-display-mode, fault-co-create-guid,
    overlay-mouse, fault-heap-alloc, window-messages, fault-dd-restore.
  - net and menus: the game's own -record/-play event file
    (scripted:evt-record/evt-play), `--lan-team-switch`,
    `--lan-open-slot`, `check_multiplayer.py --host-ticks N
    --compare-guests` (lan:host-leaves-540: the guest compared exactly
    over 540 ticks including the host's leave; timing-dependent, a rerun
    could fail; the round-1 team-switch run is recorded host side only),
    menu script `cancels`, input action `open-save-list`
    (scripted:save-list: CDrawer::PanelCaption).
  - lobby: server test commands spam/sync/syncbot/kickbot/addbot/kickme/
    joinextra, logon-plan close-index, scripts coverage2.txt and
    holdback.txt (ThrowSyncError, CSyncError, HoldBackMessagesFrom).
  - Left, needs new tooling: a DirectPlay-lobby launch (EnterSession,
    ReadConnectionSettings), the desync dump (writes to d:\), the
    campaign-end dialog, priest value bars, mouse mode 1 handlers,
    CheckLobbyConnections (a lobby game with a player dropping).
  - Tooling version 36 (both branches had bumped).

### 2026-12-14 (75): stage 3 step 1, round e

- Full Debug `--test` on main (cd47adb3): 2277/2278. The failure,
  HostCrtLocale_SetMbcpMatchesOriginal (`_setmbcp(0)` with
  `__lc_codepage` 932), passes alone: the original's setSBUpLow leaves
  part of its `types` stack array uninitialized when 932 merges lead
  bytes; that artificial combination is skipped now (comment in the test).
- Round e (three agents, wt-c1..c3, merged): game/net 176/180, ui +
  graphics + sound 160/161, the rest 148/153 calls by address converted;
  types moved out of anonymous namespaces into headers; byte-returning
  callees masked where callers read AL; NewGame/ReadSettings name the
  real replacement. After merging: the duplicate `TimerFields` (moved by
  two agents) unified in framework/win32_timer.h, and
  CNetThreadBase::SetConnections converted. 494 -> 9 left.
- Checks on the merge: Debug/Release/direct builds, call lint (9,229
  sites, 0 errors), inventory check, targeted `--test` (the known flaky
  ConsoleThreadState failed once, passed twice; noted in
  docs/todo/evidence.md), emulator `--changed` 0 mismatches (DrawPanel
  bounded as usual), direct build in the host: REPLAY OK (full-game
  recording, 3,000 ticks) and SAVE CHECK OK (`slot 1.sav`, 1,000 ticks)
  against the original.
- Answered the user: calls by address are scaffolding of the injected
  approach, not the original's design; S3RE_CALL is a direct call in the
  direct build and can become a plain call once the injected build is
  retired (Phase 2).

- Step 2 (compiler stubs), user's request: part 1 (865433f8) the
  generated static-initializer stubs name their callees
  (`static_inits.py gen`: 8,230 stub-to-stub calls and atexit
  registrations, generated `static_stub_decls.h`; 23 constructors and
  destructors of globals declared by hand); the host runs
  `ForEachCppInitializer` (generated `static_init_table.cpp`) instead of
  S3.EXE's __xc table (3,675 initializers and 2,308 onexit functions
  ours). Part 2 (4f12a2c3): new `tools/declare_callees.py`; the deleting
  destructors (209 sites, 195 functions) and the 675 thunks (187
  targets) name their callees; the UI's by-value message views moved to
  `game/ui/ui_message_views.h` (the tool refused anonymous types).
  Checks for both parts: all three builds link, targeted `--test` 35/35
  and 218/218, emulator `--changed` 0 mismatches, direct build in the
  host REPLAY OK and SAVE CHECK OK against the original. Stub code
  references in the direct build: 46,812 -> 24,493 uses.

- Step 3 (vtables), mechanical part: `tools/vtable_tables.py gen` writes
  `msvc6/vtable_tables.cpp` (586 tables, 3,300 slots, each
  `S3RE_CALL(original, ours)`, [0] the original's RTTI locator) and
  `msvc6/vtable_callees.h` (1,376 declarations). `S3RE_VTABLE` in
  game/vtables.h: original address injected, our table direct (85
  `constexpr` copies became `const`). declare_callees.py learned
  function-like macros, `using namespace`, aliases of std/Windows types
  and prefers the definition's own file; five types and two functions
  left anonymous namespaces. The trace and world dumps record the world's
  vtable pointer as the original's (`OriginalVtableOf`, hashes
  unchanged). Bug found: calls of DebugLog's folded `ret` as an empty
  destructor fed our DebugLog garbage in the direct build (0xC0000409
  loading slot 1.sav); `S3RE_CALL_FOLDED_RET` drops them there. Checks:
  three builds, VtableTables_MatchImage (+ detects-wrong), full Debug
  `--test` 2282/2282, emulator 9 functions 0 mismatches, direct build in the host
  REPLAY OK (3,000 ticks) and SAVE CHECK OK. Game code's vtable
  references in the direct build: 483 (1,787 uses) -> 70 (202).

- Step 3 committed (87997474; full Debug `--test` 2282/2282). Step 4
  (globals), first part, user's request: in the direct build
  `GameGlobal` maps every .data address to the same offset in
  `g_ourData` (host/our_data.cpp; `OurDataAddress`, identity in the
  injected build; `original()` for layout checks), the stub generator
  wraps data operands in `S3RE_DATA` (static_inits.py gen; 117
  hand-written ConcatInits and the others too); s3re.dll copies .data
  first thing at startup in the host. Texts/tables/type descriptors in
  .data stay at the original address (step 5). Fixed: 15 constexpr uses
  of `.address()`, the CD-audio window dictionary's raw address (crashed
  the first run). Checks: direct build in the host REPLAY OK (3,000
  ticks), SAVE CHECK OK; injected build's machine code unchanged except
  one function (emulator 0 mismatches); full Debug `--test` 2282/2282.
- **Stage 3 step 5 (constant tables and texts), parts 1 and 2** (user's
  request): .rdata copied as well (`g_ourRdata`; `OurDataAddress` maps
  both sections), `GameText` mapped, the GUIDs, the naked import thunks
  (`S3RE_IMPORT_SLOT`), DebugLog accepts formats in our copies. Then
  the relocation: `tools/data_pointers.py` finds the 15,102 pointer
  words (compiler structures, function/global/string targets; text
  runs, pointer-free arrays and the import directory excluded),
  `host/data_relocation.cpp` rewrites them in the copies after the
  host's jumps (data -> our copy, code -> the jump's target), plus our
  vtables' RTTI locators and the mouse data format in the code section;
  vtables.h's vbtables/throw infos/type descriptors via
  `S3RE_DATA_CONSTANT`. New check `S3RE_HOST_GUARD_DATA=1` (S3.EXE's
  .rdata/.data NOACCESS after the relocation; AVs logged with the
  address): it found the vtables.h constants, two hand-written
  initializer guards without `S3RE_DATA`, catchable types of pointer
  types (descriptors now found by shape) and the mouse format. With the
  guard: REPLAY OK (3,000 ticks), SAVE CHECK OK, RANDOM MAP CHECK OK
  (also unguarded). Injected build: emulator `--changed` nothing
  changed; full Debug `--test` 2282/2282. The replay's "live command
  differs" lines are the known AI header byte 3 (re/computer_players.md).

### 2026-12-12 (74): decisions, lobby game in the host

- User decisions for the standalone exe (docs/standalone_plan.md
  "Decisions"): lobby in the host, then stage 3; replace `_INMM.dll`
  now; vtables mechanical first; data file in the user profile.
- `check_multiplayer.py --lobby --standalone --against-original` (2
  players, 1,500 ticks, Release): PASS, ours = original.
- `s3re_image.dat` now in `%LOCALAPPDATA%\s3re\` (`S3RE_IMAGE_DATA`
  overrides; an existing file next to the host still wins for
  development builds); written under a temporary name and renamed.
- Stage 3 step 1 ("calls"): `S3RE_CALL` / `S3RE_CALL_AS` (game/call.h;
  the injected build still calls the address, so tests and emulator are
  unchanged), preset `x86-direct`, `tools/call_lint.py` (in inventory
  check; `--who`, `--left`), `--build x86-direct/Release` in the check
  scripts. Round d1..d5 (ui 2,769 / net 2,177 / framework+sound 1,167 /
  ai+graphics+logic 1,328 / libraries+simulation 1,283 sites), all
  merged; each agent: both presets build, lint, filtered `--test`,
  emulator `--changed` 0 mismatches (d5's emulator run caught a real
  change: `rand() % 8` became unsigned through the replacement's return
  type, fixed). After merging d5+d3+d2: direct build in the host REPLAY
  OK and SAVE CHECK OK against the original; after all five, REPLAY OK
  again. `standalone_deps.py --build x86-direct/Release`, game code,
  original functions: 3,986 distinct / 45,761 uses (before the pilot,
  injected build) -> 3,761 / 26,650 (much of the rest is test code inside
  game files, counted as game, and the leftovers in the backlog).
  Release-only test failures (34, also before the round) went to the
  backlog.
- `_INMM.dll` replaced in the host (src/host/cd_audio.cpp, stb_vorbis):
  same MCI calls as GOG's DLL in a menu-started game, probe output
  identical (`s3re_cdaudio_probe`). Found: the game reads MM_MCINOTIFY's
  device id as its flags (wParam/lParam swapped in CCDAudio's window
  procedure), so the id must be 257 like GOG's.

### 2026-12-11 (73): standalone exe, stages 1 and 2

- Host C runtime by three parallel agents (iostream, heap/stdio/time/
  files/locale/threads, float internals and exception runtime; 167 host
  versions with differential tests), merged.
- Host fixes found by running it: registry virtualization like S3.EXE
  (`/MANIFESTUAC:NO`), DirectInputCreateA with the host's module,
  dinput.lib's mouse data format inside `.text` kept, the C runtime's
  empty atexit destructor 0x61e6e2, a 7 MB reservation (Release puts it
  lower). Exceptions are logged with C++ type and message.
- First standalone game: REPLAY OK in the host; then the AI recording,
  savegame and random map checks (`--host` for check_save /
  check_random_map; host runs merge no call counts), the menus script and
  a single-player game from the menus.
- The host starts without the launcher; stage 2: the image data file
  (`s3re/host/image_data.h`), import run and data run both identical.
- 75 C runtime / iostream inventory names from their host versions;
  0x622543 is `_mbsnbcnt` (was `_mbstrlen`).
- A LAN game of two host instances (`check_multiplayer.py --standalone`,
  800 ticks): host and guest identical.
- Full `--test` on main: 2277/2278; the one failure was a flaky
  comparison in the HostIos test (fixed, bcbdb133).

### 2026-12-11 (72): whole-game coverage 74.5% -> 91.3%

- Counting: `S3RE_HOOK` keeps its counting thunk; Debug builds add a
  stub on each replacement's own entry (direct calls from our code mark
  it as run, `S3RE_NO_DIRECT_COUNT` turns them off); NAKED/ALWAYS hooks
  get a flag stub (hooks.h `Counted`). Recounted: scripted-seed127, fun8,
  random768, the user's full game (138,402 ticks), 3 savegames, 4 random
  maps, LAN 2p/2p+2c/4p, lobby 2p/3p/give-up/chat: all identical.
- Full `--test` found a real bug: std::string/std::wstring::_Copy
  (0x402270/0x4289e0) retried a faulting copy for ever; the original's
  catch (...) retries once and lets a second fault through. Fixed with
  tests (`*_CopyFaultingText_*`). Second full run: 2249/2250, the one
  failure the flaky ConsoleThreadState (backlog).
- Agents (wt-c1..c3), all merged, all checks identical to the original:
  lobby features (chat commands, private chats via a bot peer, groups,
  messages 18/25/33/36/37/38; findings in re/lobby_protocol.md 3.6),
  menus (9 scripts incl. campaign/tutorial missions and game ends; screen
  hashes), spells/saving (`--spell-test`, `--save-at`). Tooling version 25.
- New recording `vulcan8-seed555-ai` (20,000 ticks, 7 computers).
- `re/whole_game_calls.csv` split (whole_game_runs.csv; no names);
  progress.py caches its history in build/ (5.5 min -> 4 s).
- Second round of agents, all merged, all identical to the original:
  FTP/banners (Go FTP role, generated test PNGs; found a heap overflow
  in the original's libpng on 16-bit grey PNGs, copied on purpose),
  real input (`--input-script`; Alt+digit stores groups, not Ctrl),
  rare paths (`--fault`, `--focus-loss`, overlays, setup team controls),
  lobby leftovers (StartGame via warp; 22 base handlers proven
  unreachable). Tooling version 29. Full `--test` 2250/2250 twice.
- Simulation leftovers (wip/cov-sim): campaign missions 5/7/23/34/38/
  41/56/58, tutorial walk, trade test, NGO, statistics, Asian computers,
  computer spell casts, in-game chat; all identical to the original
  after fixing ChatEnter (tests `CLogicThread_ProcessEvents_ChatEnter*`).
  Tooling version 31. Evidence files switched to the wide layout (47 MB
  -> 2.7 MB, lossless).

### 2026-12-10 (71): 3-player lobby game and a game that ends, against the original

- `check_multiplayer.py --lobby --players 3 --against-original`: PASS
  (all guests = host, ours = original, 1,500 ticks; server logs equal
  apart from the GUID and one connection's close order); call counts
  `lobby:tcpip-3p` (13,875 called).
- **A game that ends:** launcher `--give-up-at TICK`
  (tooling/give_up.cpp, tooling version 22): the local player sends
  DestroyBuilding for each of its military buildings; check
  `--give-up TICK` (first guest). It loses; both clients send the
  end-of-game GameStatus (winner 0). With `--fixed-delay 40
  --against-original`: PASS, identical server logs (winner 0, tick
  690), call counts `lobby:tcpip-2p-giveup` (13,931 called).
- **Map effects depend on the view:** without the fix host and guest
  differed from tick 608 in about half the runs: MapEffect::MakeDrawRecord
  0x544100 (draw side, original behaviour) sets an endless effect's
  duration to 0 in the world when it is drawn; only the guest saw its
  castle's destruction effect. Effects never feed back into the
  simulation (every spawn's result is dropped), so the whole map-effect
  table is now local view (`--trace-skip-local-view`, trace v6,
  diff_world_dumps.py too).

### 2026-12-10 (70): lobby games through our server; full --test clean

- LAN with computer players: `--computers 2`, our pair host = guest over
  3000 ticks, call counts `lan:tcpip-2p-2c` (13,715 called). Committed
  with the timing note (ours vs original is informational with commands).
- Full `--test` after session 69's fixes: 2241/2241 passed.
- **Lobby games.** Capture first (`check_lobby.py --host-game`): New Game
  in the channel (`OnNewGame` 0x443340 = PostCommand(12): the setup in
  lobby mode, then the LAN host tooling) sends `AddGroupToGroup2`
  (32, 118 bytes: decoded in re/lobby_protocol.md 3.5) and needs no
  answer to reach the waiting room. Server (Go): game groups (Result(12,
  id), the game to the channel and later joiners), RemoveGroupFromGroup
  (16) unlinks, GameStatus (31) -> Result(108); message types with
  captured reference bytes in the unit tests. Tooling `--lobby-host`,
  `--lobby-join` (lobby_start.cpp, then lan_start.cpp roles lobbyhost /
  lobbyjoin); tooling version 19. `check_multiplayer.py --lobby
  --against-original`: **PASS** (ours and original: host = guest, our
  host = original host over 1,500 ticks; server logs identical but for
  ports, GUID and the logout order); call counts `lobby:tcpip-2p`
  (13,890 called). The "lobby id" 0 in the game (CLAN-Create, GameStatus)
  is the own player's +8, set to 0 by OnMessage14: probably a clan id.
- std::wstring::_Copy 0x4289e0: the `catch (...)` 0x428a38 (retry after
  a failed allocation), as std::string::_Copy; tests
  WString_CopyOutOfMemory_* (the catch-less version is caught); emulator
  spec still passes.
- DirectX::CGameThread::CGameThread 0x5b5f60: its EH states (the
  CThread part's destructor 0x60dff0 on this + 4, freeing a throwing
  constructor's memory) and the catch (...) 0x5b6053 (delete the event,
  rethrow) via msvc6::CatchAllCleanUpRethrow; tests
  GameThreadConstructorThrows_* (stubs throw at each callee; the test
  requires every path to be reached). Both catches of the EH audit done.
- **3-4 player games:** `check_multiplayer.py --players N` (guests from
  `<build>-guest`, `-guest2`, ...; host `--lan-humans N`: team 1's
  players up-down; tooling version 21). 3 players PASS (ours); 4 players
  `--against-original` **PASS** (all guests = host, ours = original),
  call counts `lan:tcpip-4p`. Full emulator suite (`--full`, Release,
  after this session's changes): 16,620 functions, 0 mismatches, 3
  incomplete (the bounded DrawPanel, RenderTerrain, ProcessEvents). A 3-player lobby game (`--lobby --players
  3`, ours): PASS; the server answered every client message.
- **Timing-independent command schedule** (`--net-fixed-delay D`,
  tooling/net_schedule.cpp, S3RE_HOOK_ALWAYS on OnLogicRequest 0x46c3d0
  and OnNetRequest 0x46c8d0; tooling version 20): the issuer stamps its
  step into the request's unused bytes 6..7, the host schedules at that
  step + D (re/commands_lockstep.md). `check_multiplayer.py
  --against-original --computers 2 --fixed-delay 40 --ticks 2000`:
  **PASS** (ours = original with computer players; before, even two
  original runs differed from tick 46); no misses.

### 2026-12-10 (69): two-instance LAN check passes

- The first LAN run failed because the background full-screen instance
  lost its DirectDraw surfaces (the other one held exclusive mode), so
  its menus' dialogs threw in their constructors. New `--windowed` mode
  (tooling, COM level, also `--original`; src/s3re/tooling/windowed.cpp).
- The guest refused the host with "different version": g_buildInfo is
  the checksum of S3.EXE's code in memory, and the hooks changed it.
  ChecksumBlock now reads a copy of .text made before the hooks
  (pristine_code.h), giving (3c44fe57, 3d439f21) in both modes.
- LAN tooling: map selection (random map 384, seed 4321) and its OK,
  join once the selection is done, heartbeat, hang stacks, message-box
  text. `--trace-skip-local-view`: host and guest dumps differ only in
  the local player, command_attempts, tile fog/sight and the minimap.
- Ours: the menus hung after the host's New Game. CloseSession lacked
  the original's `catch (CDirectPlayException*)` around DPClose; its
  spec had exempted the catch block as an "unwind funclet". The net
  thread died and kept the settings' lock. Fixed, with tests that throw
  in DPClose. DebugLog's per-site limit now also keys replacement calls
  by format (it hid NET: lines).
- **`check_multiplayer.py --against-original`: PASS.** Each pair (host
  vs guest) and ours vs original (host) are identical over 1,500 ticks.
  Call counts are recorded as `lan:tcpip-2p`. The menu-hang watchdog now
  stops once a game runs.
- Computer players in LAN games: `check_multiplayer.py --computers N`
  (launcher `--lan-computers`). The host raises team 0's
  players/computers up-downs in the setup dialog. With 2 computers the
  original's host and guest also differed in tile seen_object and the
  players' net_slot (computer players: -1 on the host, 0xff on the
  guest; only compared with DirectPlay ids), so both are now local view
  too. Both pairs: host = guest over 3,000 ticks. Ours vs original isn't
  comparable with commands: they're announced with a timing-dependent
  execute step, and two runs of the original differ from tick 46 (the
  check reports it as informational).
- wip/clock-unwind merged: CLock is released on the unwind at 41 sites,
  as in the original's EH states (95 related tests pass). The emulator
  spec ConnectionDialog_Destroy fails with `--build Debug` only; it
  predates the merge, and Release passes (backlog: evidence.md).
- Audits by agents:
  - 36 replacements leak a raw CLock on an exception; the fix is in
    progress on wip/clock-unwind.
  - S3.EXE has 104 functions with try blocks (148 catches). Only two
    more catches are missing, both reached only on out of memory
    (backlog: docs/todo/known-differences.md). The table is in the
    agent's scratch file.

### Current focus as of session 71 (replaced in session 72)

**Session 68 (2026-12-09): 100% verified; lobby milestone started.**
Every function is verified (or `platform`); 70 non-function starts in
re/not_functions.csv. The regression found by the final full `--test`
(round s3's tiny C++ replacements changed registers the original leaves:
callers saw them) is fixed with exact naked copies and full-register
tiny tests (wip/l3); full suite 2236/2236 before the l6 merge.
**Lobby / multiplayer milestone** (`docs/history/lobby_server_plan.md`, protocol
`re/lobby_protocol.md`; user decisions: Go, DirectPlay OK, simple test
equipment first, an online server we host later). Done: Go 1.27.5
(no admin, `%LOCALAPPDATA%\Programs\go`); the Go server
`tools/lobby_server/` (protocol, index, lobby: logon, zones, channels,
chat note); launcher `--lobby-server`, `--lobby-logon`, `--lobby-chat`,
`--exit-after-seconds`; `tools/check_lobby.py` **PASS** (original vs ours
identical server logs: logon, zone, channel, one chat line); LAN tooling
`--lan-host/--lan-join`, `tools/check_multiplayer.py`. **Two-instance LAN
check works (session 69, 2026-12-10):** both instances windowed
(`--windowed`: full-screen DirectDraw can't be shared), the build checksum
taken from the unhooked code (hooks gave the guest "different version"),
map selection / join driving, `--trace-skip-local-view` (host and guest
differ only in local view: local player, command_attempts, fog, sight,
minimap). Original pair: host vs guest identical over 1,500 ticks. Our
pair: identical too after fixing CNetSession::CloseSession (missing catch
of CDirectPlayException* around DPClose: the menus' net thread died at the
host's New Game and kept the settings' lock). Ours host vs original host:
see the session entry. The unwind-safe CLock (41 sites) is merged. Two
more missing catches (out of memory only) are in the backlog.
`--computers N` adds computer players; with commands, only host = guest
per pair is evidence (timing).
**4-player LAN games pass against the original (session 70).**
**Session 71:** 3-player lobby game = original; a lobby game that ends
(`--give-up 600 --fixed-delay 40`: the guest demolishes its castle) =
original, end-of-game GameStatus identical (winner 0, tick 690).
The full `--test` after session 71's changes was still running at the
end of the session (1,064 ok, 0 failed so far): **rerun it first**
(it takes over 25 min: use a long timeout, and never run it while a
check uses the same build folder, they share s3re.log).

**NEXT (user decision 2026-12-10): raise whole-game coverage.** Verified
97.1% (100% without the C runtime); identical in a whole-game check
74.5% of the bytes (`python tools/progress.py`). The unchecked 510 KB,
by area (session 71 estimate): other game/menu code 9.3%, lobby features
5.6%, libpng/zlib paths the game never uses 2.6%, runs-but-uncounted
2.2% (S3RE_HOOK_ALWAYS hooks like CLogicThread::Step, compiler code),
error/crash handling 0.9%, save/load 0.8%, campaign/tutorial 0.7%, FTP
patch download 0.6%, copy protection 0.45%, CRT 0.2%. Plan, in order:
(1) count the uncounted ones (bookkeeping); (2) lobby features through
our server (chat commands, ignore, clans, ladder, UpdateGroup 25, game
stats): the comparison is our client vs the original client, so the
server only has to trigger the paths; (3) scripted menu runs (load-game
dialog, campaign selection, nation select, statistics after a game end:
--give-up gives one) and a save during a run; (4) campaign / tutorial
missions; (5) longer recorded games with human input (spells, rare AI and
pathing cases). Target about 90-93%; the rest (unused libpng/zlib paths,
crash handling, copy protection, FTP, CRT) keeps function-level evidence
only. Note: whole-game checks hash the world, not the screen; a
screenshot comparison would be the step for drawing / menu output.
**Commands in network games are comparable (session 70):**
`--net-fixed-delay` makes the execute step independent of timing; with
two computer players ours = original over 2,000 ticks. **Lobby games work (session 70):** `check_multiplayer.py --lobby
--against-original` PASS (both log on to our server, the host creates
the game in a channel, the guest joins it from the game list; ours =
original, and identical server logs). Full `--test` 2241/2241 (on
6678fe77 + this session's code). **Next:** (1) human player input in a
LAN/lobby game (the recorder is single-player; a command schedule that
doesn't depend on timing exists now: `--net-fixed-delay`; record
human commands per instance and replay them in a network game);
(2) the lobby's open parts: game updates (25), the server page /
message board texts. Done in session 71: 3-player lobby game and a game
that ends (`--give-up`), both against the original. Audit older tiny C++
replacements (e.g. String_MaxSize 0x402260) for the register pattern:
backlog.

**Next (updated in session 65).** The user's priority: function batches;
each round followed by the next right away. The **network/lobby code**
is being finished in rounds up to 100 % coverage. **Evidence (user,
2026-12-03): minimal** per round: the agents' own filtered tests and
their specs run by name (`run.py <filter> --build Debug`; `--changed` in a
fresh worktree selects the whole suite), after the merge the build and
one `--test`. The second `--test`, the full emulator suite, `--self-test`
and the whole-game checks wait for the cleanup phase after all code is
reversed.

**Budget (user, 2026-12-04): tokens no longer limited; as many parallel
agents as reasonable.** Rounds 17-19 (seven agents each) are merged.
Left: 110 classified game functions (`python tools/round_groups.py` or
the inventory), all large: dialog constructors with many EH states, the
CLobbySession vfNN_sub48 handlers (shared ASSERT helper in
net/lobby_text_reply.cpp), lobby readers with uninitialized allocator
bytes, the FTP thread, console startup, CMenuSharedData requests,
CNetThread / CNetSession correction loops. Left original on purpose:
CNetBounceThread::Step 0x46f6f0 (unverified, needs a whole-game replay).
**Round 21 merged (session 66): every game function has a hook.** Left
unverified on purpose: CNetBounceThread::Step 0x46f6f0 (needs a
whole-game replay). The network/lobby rounds are done. Next: the cleanup
phase (user, 2026-12-03): the full evidence set on the round-20/21 code
is done and clean (session 66, part 4). **Decided (user, 2026-12-06):
first the backlog in parallel rounds (backlog round b1: five agents,
one per area; b1 and b2 merged in session 66; **stopped there by the
user, 2026-12-07**), then the 2,045 `identified`
compiler rows and 150 trivial game rows as verified reimplementations,
so nothing original remains.** Phase 2 planning comes after that.
**Where to pick up (2026-12-07):** the backlog left after b2 (about 830 lines,
`TODO.md`): CLobbyDialog::OnIdle 0x4465e0 and the large menu/dialog
functions still `identified` (ui.md), CNetThread::OnStart 0x46a710,
~37 large CLobbySession handlers without emulator specs (evidence.md),
CLogicThread::OnStart / CConsoleThread::OnStart / EnterMenus unwinding
(known-differences.md), 186 provisional game names and ~200 `unk`
fields (naming.md), the whole-game evidence items (need game runs: ask
the user first). Then plan step 2 (compiler/trivial rows). **The user
asked (2026-12-07) how far a standalone exe is:** answered that besides
the 2,045 compiler + 162 trivial rows our code still depends on
S3.EXE's data (globals/tables/texts/vtables at fixed addresses, ~1.6 MB
.data/.rdata, which can't be committed: load from the user's install),
~100 direct calls to original addresses (CallAt, GameFunction<>), the
original's vtables, the `platform` CRT, startup and resources. Proposed
path: finish step 2 -> an intermediate exe that runs only our code but
maps S3.EXE's data/resources from the install -> own data and classes ->
Phase 2 (SDL, macOS). Offered to write that plan in `docs/`; no answer
yet.
Agents tend to stop early on large functions: tell them
to use the whole time and register S3RE_HOOK_UNVERIFIED rather than
skip.

**Decided 2026-12-04 (user):** uninitialized stack data may be replaced by
a fixed value under documented conditions, and the scene kit
(`test/scene.h`) is the test heap for code that allocates
(`docs/reimplementation_notes.md`).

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

### 2026-12-09 (68): testing round t, stubs round s, round u: 100% verified

- `--test` on the 26 b3/c test groups and the 22 c5 re-run groups (Debug
  build of main): 104 tests, 88 passed, 14 failed, 2 crashed
  (MenuThreadScreens). Failing: LoadGameCampaignList, LoadGameSaveList,
  MapSelectFillList (t1); MenuThreadScreens, C4_MenuDrawThreadUpdate,
  MenuDrawThreadOnStart (t2); MenuDrawerSetCursor, MenuDrawerInitSurfaces
  (t3); GameSetupOk, GameSetupReadControls, GameSetupOnChooseMap (t4);
  GameLaunchPlayerList, ConnectionProviderSelected (t5); NetThreadOnStart,
  LobbyAddressText_Unwind (t6).
- Agents t1..t7 in the reused worktrees wt-c1..wt-c7 (branches
  wip/t1..t7): fix, write the missing tests (CGameSetupDialog and
  CMapSelectDialog ctors, CGameLaunchDialog::OnIdle, CLobbyDialog::OnIdle,
  png gamma/background in t7), run specs by name, switch passing rows to
  verified. All seven merged; MapPreviewDraw pair verified by the lead
  (specs run). Every b3/c row verified (14,684 verified, 94.43% of bytes).
  Real bugs found: a null string release (crash), CD-prompt helpers called
  with wrong argument counts, UpdatePlayerList's getter per comparison,
  png tRNS alpha re-read per channel, string unwinding missing in seven
  functions. The rest were harness problems.
- Evidence on 3fd76062: full `--test` twice, 2200/2200; full emulator suite
  (Release, `--full --require-coverage`) 14,529 functions, 1 mismatch
  (CGameMainWindow_OnClose: the spec's random g_app hit run-dependent stack
  memory; spec fixed, rerun clean in Release and Debug), 3 incomplete (the
  bounded DrawPanel / RenderTerrain / ProcessEvents); `--self-test` 54/54.
  Whole-game checks (user allowed, 2026-12-09): check_save slots 1-3
  (2,000 ticks), scripted-seed127 replay (3,000): identical. The
  random-map checks and the random768 replay first failed in our mode: the
  --random-map tooling recognized the -map NewGame call only by the
  original Update's return address 0x493a56, and Update is ours since t2.
  Fix: our Update sets game::IsStartupMapNewGameCall() around that call
  (no tooling version bump: original mode unchanged). Then 384,0 and 448,3
  (2,000 ticks) and random768-seed4321-input7 (1,500): identical. Call
  counts: 12,104 of 14,684 verified seen in a whole game, 2,552 tests
  only, 28 never measured.
- Rounds s and u merged: s1 1,370 StaticInitEntry jmp stubs, s2 675
  vtordisp/adjustor/jmp thunks (generated naked forwarders), s3 41 trivial
  rows (+3 crt -> platform), s4 png_create_read_struct (live setjmp frame),
  DoDecode, MakeBmpFromFile, s5 WinMain, DebugLog, WaitFor, OnNetAnnounce,
  ProtectCD (s3's DefaultNoteSlot / impuls::Now kept, s5's duplicates
  dropped), u1 Win32::CThread::Execute (own funcinfo through the game's
  __CxxFrameHandler, SafeSEH .asm; CMake now has ASM_MASM), u2 70 rows to
  re/not_functions.csv. Whole-game checks on 939ef2b5 (before u1/u2): saves
  1-3, random maps, both replays identical. trivial.py check: crt rows
  may be platform.
- Lobby research: re/lobby_protocol.md; plan docs/history/lobby_server_plan.md.
- User (2026-12-09): 100% verified before the lobby/multiplayer server.
  Round s started (worktrees wt-c1..c5, wip/s1..s5): s1 StaticInitEntry
  jmp stubs (1,368), s2 vf/vtordisp/adjustor/jmp thunks (675), s3 trivial
  game/crt/watcom/stl rows, s4 png setjmp functions + MakeBmpFromFile, s5
  passthroughs / ProtectCD / CThread::Execute and the 77 not-a-function
  rows (proposal for how to count them: user decision).

### 2026-12-08 (67, part 2): final code round c (seven agents), merged; roadmap

User: one more code round (70 minutes), still no test runs. Merged, all
`S3RE_HOOK_UNVERIFIED` unless noted:
- c1: CGameLaunchDialog::OnIdle 0x48e180 (ui/game_launch_on_idle.cpp).
- c2: CMapSelectDialog::CMapSelectDialog 0x47fea0 (86 unwind states not
  mirrored, known-differences.md).
- c3: CGameSetupDialog::CGameSetupDialog 0x484410 (all 114 unwind states
  mirrored in a `__finally`; +0x3058 is OK, +0x2fc4 Cancel).
- c4: Menus::CDrawThread::Update 0x493880 (ui/menu_thread_update.cpp);
  new macro `S3RE_HOOK_UNVERIFIED_ALWAYS` + `hooks::RunUnverified()`:
  the --load-save tooling calls ours only with --unverified
  (inventory.py / whole_game.py know the macro).
- c5: unwinding mirrored in 16 verified functions (CLogicThread /
  CConsoleThread OnStart, EnterMenus, GameSettings RemoteSetup /
  ResolveTeamRequests, net/lobby helpers); rows say "tests to re-run".
- c6: in-process tests for the 8 untested b3 functions, specs for
  SetCursor and FillSaveGameList (PlayVideo: mciSendStringA etc. are no
  emulator API probes yet).
- c7: png_build_gamma_table, png_init_read_transformations,
  png_do_background (thirdparty/png_gamma.cpp, png_background.cpp).
- Merges: keep-both in globals.csv / texts.h / specs; c1 and c2 both
  declared 0x657a58: kept `g_randomMapSymmetryTexts`.
- Roadmap (user request): `docs/roadmap.json` -> README "Roadmap" section
  and the progress page (tools/progress.py); CLAUDE.md says to keep it
  current.
- Final Debug build of main clean; inventory check 0 errors; 14,515
  specs load. Nothing run.

### 2026-12-08 (67): backlog round b3 (no test runs, two hours, nine agents), merged

User: no test runs this session; agents build only. Merged so far, all
`S3RE_HOOK_UNVERIFIED`, rows `reimplemented` / `unverified`:
- part1: Menus::CDrawThread OnResultMessage 0x494260, SetActualScreen
  0x494550, OnGameLaunchResult 0x4955b0, OnMainMenuResult 0x494990
  (ui/menu_thread_screens.cpp; g_cdUnk14).
- part2: CMapSelectDialog::Draw 0x484260, CBriefingDialog::Draw 0x47a0c0
  (ui/map_preview_draw.cpp), CGameLaunchDialog::OnStartGame 0x48c590,
  CLoadGameDialog::FillCampaignList 0x47ad90.
- part3: CEventFile::Open 0x49db10, CNetThread::OnStart 0x46a710 (net/);
  an outline of CLobbyDialog::OnIdle in ui.md.
- part4: CGameSetupDialog::ReadControls 0x488ac0, CFTPSession::
  OnStatusCallback 0x619560, CMenuSharedData ctor 0x466dd0 / dtor 0x467070;
  the classification of the identified game rows (Current focus).
- Tests and specs written for all of them except where the row says "no
  tests yet (b3)"; none run. Merges: keep-both in globals.csv and the end
  of specs/ui.py / net.py (a keep-both there needs the closing `]` of the
  first block); spec name clash RC_CALLEES (ui.py vs framework.py) fixed
  as GSRC_CALLEES. Debug build of the merged main clean.
- Second hour (parts 5-9, part4 third pass), merged: CLobbyDialog::
  OnIdle 0x4465e0 (ui/lobby_dialog_on_idle.cpp, spec written); CDrawer
  SetCursor 0x4986b0 / PlayVideo 0x4988d0 / InitSurfaces 0x497ef0 (+ tail
  0x49859c), Menus::CDrawThread::OnStart 0x4932e0; CGameSetupDialog
  Validate 0x48abd0 / OnChooseMap 0x4878b0 / OnOk 0x488300,
  CLoadGameDialog::FillSaveGameList 0x47b1d0, CGameLaunchDialog::
  CanStartGame 0x4912d0 / UpdatePlayerList 0x48fb30, CMapSelectDialog::
  FillMapList 0x4821a0; CCampaignDialog::OnStartMission 0x479a30,
  CConnectionDialog OnProviderSelected 0x47db90 / OnJoinGame 0x47f480;
  CConsoleThread::CConsoleThread 0x4043d0 (copies an uninitialized
  200-byte stack buffer into g_gameFolder: a naked entry thunk saves
  it), MenuSharedData `vector50` -> `players`.
- Round total: 30 rows marked "(b3)" (all `S3RE_HOOK_UNVERIFIED`); about
  20 with tests/specs written, the rest "no tests yet (b3)". Debug build
  of the final main clean; inventory check 0 errors; 14,512 specs load.
  Possible wrong name: 0x49f540 Dirk::CPlayer::RequestedRace is called on
  GameSettings as a setup count (b3-part9, in its row).

### 2026-12-06/07 (66, part 6): backlog round b2 (five agents), merged; stopped

- part1 (UI): 16 functor targets verified (CLogonDialog::OnPoll,
  CLobbyDialog chat/room/group cells, CConnectionDialog OnSearchGames /
  OnNewGame, CMapSelectDialog OnTabButton / OnMapSelected,
  CGameSetupDialog OnTeamCountChanged / OnLadderButton /
  OnPlayersPerTeamChanged, CGameLaunchDialog::OnRaceButton); helpers
  ui/inline_message_kit.h, game_setup_inline_index.h. Left: OnIdle
  0x4465e0 and the large dialog functions.
- part2 (missing starts, net): 11 missed starts added and verified
  (ostream_Flush 0x406410, ~wstring 0x409a50, AI::PairVector::Destroy
  0x596540, CTextException copy ctor 0x5a42c0, the PNG read/error
  callbacks, the DirectPlay enum callbacks, ~CLobbyServer 0x5c5a70,
  0x60e480, the WinINet status thunk 0x618a30); CLogicThread's four lobby
  members (logic/logic_lobby.cpp) and CNetThread::PlayEventsFromFile
  verified (not called in the whole-game checks). Left: CNetThread::OnStart.
- part3 (emulator evidence): 76 network/lobby specs (net functions
  without a spec ~105 -> 43); fixes: CLobbyProtocol::SendMessage calls
  GetId before GetSize; CUDPSession::Open zeroes its temporary address;
  the SendAcknowledgements Debug mismatch was a spec problem.
  Lobby_CLMLobbyServerList_GetServers mismatches under `--build Debug`
  only (allocator byte from an unwritten frame byte; noted).
- part4 (unwinding): catch(...) cleanups after unwinding (~15 functions:
  CDrawThread::OnStart, CCDAudio::Init, surface copies, GetEffect,
  ...), UI control constructors, CLogicThread's constructor (7 states),
  CTimer, VERIFY location strings; helpers framework::UndoOnUnwind /
  DestroyedOnUnwind, test/unwind_marker.h.
- part5 (naming): GamePlayerSetup -> Dirk::CPlayer (`DirkPlayer`, 71
  files); constructors named `Class::Class`; lobby::LobbySession merged
  (no overlay structs); g_minimapLeft/Top/Bottom; Player flags /
  town_placed; hex-compare lint enforced (all three lints at 0).
- Merges: texts.h keep-both; specs/net.py rebuilt from part3's version
  plus part2's block (a plain keep-both broke a list).
- Evidence on f9a153c2: full `--test` 2134/2134; full emulator suite
  14,494 functions, 0 mismatches, 3 incomplete (the bounded DrawPanel,
  RenderTerrain, ProcessEvents). No whole-game checks this round.

### 2026-12-06 (66, part 5): backlog round b1 (five agents), merged

User decision (2026-12-06): backlog in parallel rounds first, then the
compiler/trivial rows as verified reimplementations. Round b1, one agent
per backlog area; the backlog went from 1,910 to about 850 lines.
- part1 (network/lobby evidence): 70 emulator specs (every hook in
  framework/directx_netsession*.cpp, Menus::CNetThread CreateSession /
  OpenSession, three lobby functions); `__except`-filter destructors ->
  `__try/__finally` + AbnormalTermination in about a dozen files;
  CGameNetSession::ReportError returns its code in EAX, OnDestroyPlayer
  takes strlen of the writable "" 0x7a7868. CollectSession's copy
  constructor 0x45ffd0 reads its allocator byte from a stack slot it
  doesn't own (differs Debug/Release): excluded in the spec.
- part2 (evidence tooling): **CNetBounceThread::Step 0x46f6f0 verified**
  (replay scripted-seed127 3,000 ticks, slot 1 2,000, random 384,0
  1,000: identical) -- no unverified game function left. EDX compared
  for the two checksum specs; `--self-test` reports a broken pairing and
  goes on (54/54); `inventory.py check` flags rows with the wrong field
  count; heap checker `S3RE_TEST_HEAPCHECK=1` (found the CStaticText
  double free: the DLL's runtime already destroys the caught game
  exception); the `--test` filter and S3RE_SKIP_HOOKS are read with the
  wide API (GetEnvironmentVariableA in S3.EXE returns nothing over ~256
  chars); per-process temp file names; check_random_map caches the
  original's trace, `trace_cache.py prune`.
- part3 (UI and naming): 32 missed function starts added (functor
  targets), 15 verified (ui/dialog_small_functors.cpp,
  main_menu_network_buttons.cpp, game_launch_team_cell.cpp); renames
  OnMinMissingAcknowledge / OnCloseConnection, g_config has_mission_cd /
  has_amazons / cd_found, MenuSharedData player_name / password,
  CPlayerProtocol states, NetThread::average_ping.
- part4 (file formats, AI, readability): g_activePlayerCount,
  `PlayerStatistics` in g_playerInfo (g_playerTallies gone), world
  regions named after the savegame labels (timers, warmap_a/b,
  active_settlers, digger_footprints; AddTimer), GrowCrops,
  GoodAllowedForRace; `source_files.py` OVERRIDES (about 240 cells
  fixed); the magic-category lint is enforced by `inventory.py check`.
- part5 (known differences): the throwers (DirectX, Win32, lobby,
  protocol) unwind like the original's EH maps; std::string::_Copy has
  the original's catch(...) retry; `msvc6::CatchAllCleanUpRethrow` for
  catch(...){cleanup; throw;}; x87 control word confirmed 0x027f at
  runtime; zlib 1.1.3 / libpng 1.0.2 proven against their sources;
  known-differences.md 922 -> ~330 lines, grouped by rule.
- Merge: parts 1 and 5 both rewrote the same six destructors (part5
  merged main and kept part1's versions); backlog conflicts by hand.
- Evidence on 266f862e: full `--test` 2092/2092; specs of the touched
  areas by name 0 mismatches (DirectX_C 312, Lobby_ 307, the throwers,
  String_Copy, CNetBounceThread). No full emulator run yet (round b2 adds
  function starts, which changes the harness fingerprint anyway).

### 2026-12-06 (66, part 4): full evidence run on round 20/21, all clean

The complete evidence set on 4eddc72 (Debug and Release rebuilt):
- `--test` run 1, nothing else on the CPU: 2078/2078 passed, exit 0.
- `--test` run 2, next to the full emulator suite: 2078/2078 passed.
- Full emulator suite (`--full --require-coverage`): 14,305 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs, as before).
- `--self-test`: 54/54 caught, RAM "separate".
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (2,000 ticks),
  scripted-seed127 (3,000 ticks) and random768-seed4321-input7 (1,500
  ticks) replays: all identical. Call counts recorded
  (`whole_game.py summary`): of 14,599 verified, 12,089 seen in a whole
  game, 2,483 tests only (115 of them reachable through our own code),
  27 never measured (uncounted hooks: CRT helpers, HOOK_ALWAYS, and lobby
  code that only runs online).

### 2026-12-05/06 (66, part 3): round 21 (four agents), merged; two test fixes

From 37226c2 on the last 18 classified game functions + CLobbyManager::
Update's in-process test; no helper agents this time. All verified:
part1 3 (Menus::CNetThread::Step was vf09, CFTPThread::Main was
Menu_sub_465520 + tail folded, CMainMenu ctor), part2 5 (CLobbySession
IgnorePlayer, ToggleChatLog, AddChatMessage, GetPatchInfos (was Login: no
serial handling), RunChatCommand), part3 6 (the last sub48 handlers:
OnRemovePlayerFromGroup, OnChatMessage / 2, OnAddGroupToGroup / 2,
OnResult), part4 3 + 1 (CLobbyProtocol FilterReceivedBlock /
HandleBlockMessages / ReceiveData with specs; CLobbyManager::Update now
verified; protocol::CheckFailed frees its strings while unwinding, as the
original). Most have in-process evidence only (C++ EH frames). Merge fix:
part3 still used LobbySession::unk170 (renamed ignoredPlayers by part2).
Full `--test` on the merge: 2077/2078; fixed afterwards:
- GamePlayerSetupReadNetData (2ec8381): our ReadNetPlayerData (r18)
  destroyed its locals in `__except` filters (search phase), before the
  inner CheckFailed frame's `__finally`; now `__try/__finally` like the
  original's unwind actions. Same pattern elsewhere (backlog evidence.md).
- LobbyVectorMembers (cbb00b3): its assign case let `filled` exceed
  `capacity`, so both versions overflowed a real game heap block (crash in
  malloc 0x628a8c when run alone, 0xc0000005 at shutdown in larger runs);
  `filled` is now kept within capacity. The launcher prints S3.EXE's raw
  exit code when a test run exits nonzero (055add1).
Evidence: Debug + Release build; full `--test` 2077/2078 before the fixes;
after them the agents' filtered runs: "GamePlayerSetup|NetHelp|Lobby|
Protocol" 331/331, "Lobby" 303/303 with exit code 0. 14,599 verified
(86.85 % excluding the platform library).

### 2026-12-05 (66, part 2): round 20 (five agents), merged

From a74409f on the 109 classified game functions; three agents were cut
off by the 5-hour usage limit and resumed. 82 functions verified, 1
unverified: part1 17 + 2 folded (console Main / EnterState / OnStart /
RunPatches / map renaming / mission CD, GameConfig ReadSettings /
ParseCommandLine, GameSettings RemoteSetup / ResolveTeamRequests, the
logon / download / create-group / lobby dialog ctors, ~CLobbyDialog,
CLogonStatusDialog::OnPoll; it spawned three helper agents of its own,
against the 5-agent cap), part2 19 + CLobbyManager::Update unverified
(lobby dialog handlers, CLobbyManager EnterState / StartGame / SetOption /
TakeStatusMessage, the three CMenuSharedData requests), part3 11
(CNetThread CorrectExecuteTo / ReportSilentPlayers / UpdatePlayerPresence,
CNetSession GetUsableConnections / OnCreatePlayer / ReceiveSetupMessage,
CFTPThread ctors, Menus::CNetThread CreateSession / OpenSession /
RefreshSessionLists; five tail rows folded), part4 19 (all netdialogs
leftovers incl. PromptForCD), part5 17 (CLobbySession ctor /
GetLobbyServer / SendChatMessage / CreateGroup / OpenPrivateChat, five
sub48 handlers, LogonToServer, GetServers, CLMMessage18 lists,
CPlayerProtocol::Update). Many have in-process tests only (dialog ctors,
exception-heavy code). Merge fixes: append conflicts kept on both sides;
texts declared twice by different agents unified (kSaveMultiPath,
kMapFolder, kBackslash, kSlash); specs/net.py lost a `]` again; four
Latin-1 bytes in texts.h comments. Backlog from the reports: functor
targets without inventory rows 0x48d930, 0x48d9e0, 0x48ddf0, 0x48c530,
0x48c540, 0x47df70, 0x47efd0; specs for CreateSession / OpenSession;
long `--test` filters (~300 chars) are silently dropped by the launcher;
thunk 0x40a790 still identified. Evidence: Debug + Release build, full
`--test` 2046/2046. 14,581 verified (86.75 % excluding the platform
library).

### 2026-12-05 (66): full evidence run, all clean

The complete evidence set on 8a42a5e (plus one test-helper rename), no
shortcuts:
- `--test` run 1, nothing else on the CPU: 1900/1900 passed.
- `--test` run 2, next to the full emulator suite: 1900/1900 passed.
- Full emulator suite (`--full --require-coverage`): 14,272 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs). The two lobby-r17 leftovers
  (WCValListBase_CGameThread_DestroyLink, Win32_CStructuredException_Describe)
  pass with 2000 cases.
- `--self-test`: 53/53 caught, RAM "separate". Fix: lobby_socket_error.cpp's
  test helper `WrongDescribe` renamed `WrongSocketErrorDescribe` (two
  anonymous-namespace symbols of one name made the lookup find none).
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3 (2,000 ticks),
  scripted-seed127 (3,000 ticks) and random768-seed4321-input7 (1,500
  ticks) replays: all identical. Call counts recorded: 12,077 of 14,499
  verified seen in a whole game, 2,407 tests only, 15 never measured.

### 2026-12-04 (65, part 3): round 19 (seven agents), merged

From 26e1b0a on the last 142 game functions; the agents were cut off by
the API rate limit for about two hours and resumed at 22:58. 31 functions
verified: part1 3 (CheckWinsock, DeleteDonePatchKeys, CLogonDialog::LogOn),
part2 5 (CLobbyManager and CCreatePlayerDialog ctors, LayoutColumns /
LayoutChatZone, std::string::equal_cstr), part3 3 (CheckMapChecksum with
the known-map table g_knownMaps, CLobbyManager CreateGame / HostGame),
part4 6 (CMainMenu button handlers, CheckSerialNumber, CBriefingDialog
ctor), part5 5 (CCreditsDialog / CMessageBox ctors, CheckLobbyConnection,
UpdateGameTypeOptions, SetCurrentMap), part6 3 (GetPrivateChatPartner,
OnConnectionClosed, vf18_sub48 now verified: the round-18 hang was a
stub throwing during an unwind), part7 6 (protocol GetMessages /
HoldBackMessagesFrom / SendMessage / OnOpenConnection / ReceivedAcknowledge,
CUDPSession::Receive). Missing inventory rows found: 0x439c20, 0x439f30,
0x4447a0, 0x475e70 (backlog ui.md).
The round-18 full `--test` had died in DirectXGameNetSession: a test
setup gap (a failed string allocation in TcpShortcutConstruct faults
inside an `__except`-filter unwind and recurses to a stack overflow);
fixed on wip/fix-netsession-test, backlog note in known-differences.md
(String _Copy's catch on allocation failure). Evidence: Debug build,
full `--test` on the round-19 merge 1900/1900. 14,499 verified
(86.26 % excluding the platform library, 82.27 % of those bytes).

### 2026-12-04 (65, part 2): round 18 (seven agents), merged; round 19 started

Round 18 from 272f657 on the last 214 classified game functions, split
by address: part1 7 (ParseCommandLine, Lobby_AskSerial, the create
dialogs' OnConfirm, CDownloadDialog::OnPoll, ApplySlotInfo), part2 9
(CLobbyManager::Start / UpdateGameGroup, lobby dialog handlers), part3
12 (CNetThread SendStepMessages / Bundle* / CheckPlayersOverdue /
OnLogicRequest, Menus::CNetThread Enter/LeaveSession, ConnectToLobby),
part4 11 (CNetThread / CNetSession lockstep message handlers,
SyncPlayerList, BecomeHost, CCampaignEndDialog), part5 7 (CDirectPlay
EnumSessions / GetPlayers / CollectSession, ReadNetPlayerData), part6 11
+ 1 unverified (CLobbySession vfNN_sub48 handlers with a shared ASSERT /
unwind helper in lobby_text_reply.cpp; vf18_sub48 0x5d2420 unverified:
its scene test hung after 116 cases), part7 15 (protocol readers,
CPlayerIndex copy / assign, UpdatePlayers, CCDAudio::Init,
ReceivedOpenConnection now verified). Merge fixes: kLpNew declared twice,
a use-before-declaration in a test, duplicate functions.csv rows from a
union merge, duplicated constants in menu_net_thread.cpp; the union
merge script now closes a specs block before the next one. Missing
inventory rows 0x439c20 / 0x439f30 (backlog ui.md). Evidence: Debug
build; full `--test` started on the merge. 14,468 verified (86.07 %
excluding the platform library, 80.94 % of those bytes).

### 2026-12-04 (65): round 17 (seven agents), merged; round 18 started

From d8fb25d; the user lifted the token limit. Two decisions first
(reimplementation_notes.md): the general rule for uninitialized stack
data, and the scene kit as test heap; they unblocked MoveSelection
0x457330 and the vector-copy members 0x4570f0 / 0x457790. Seven agents,
one per group (net split in two at 0x466230): neta 15 (GameSettings net
player members, Menus::CNetThread lists, CRunningSession vector; six
catch-continuation rows renamed as their parents' tails, re/false_starts.tsv),
netb 8 (CNetSession ctor / dtor / CloseSession / SendPlayerSetups /
OnDeletePlayer / CreateLocalPlayer, CNetThread ctor / dtor), session 13
+ 1 unverified (lobby protocol ctors / dtors, CPlayerIndex Open / Answer,
CheckIdle, AcknowledgeMessageIds, ...; ReceivedOpenConnection 0x605e90
unverified: one heap byte differs on its throw path), lobbyclient 13
(CLobbySession Logon / Logout / chats / groups, std::string::find),
lobby 13 (CLobbyClient ctor / dtor / SetTexts, CSocketAddress text,
lobby pair vectors), netdialogs 11 (briefing audio, StopVideo, help /
credits buttons, ...), lobbydialogs 5. Known differences added per
function. Merge: append conflicts kept on both sides; three times a
specs file lost the `]` between two appended blocks (fixed by hand).
Backlog: protocol state names, lobby session fields (naming.md).
Evidence: Debug build, full `--test` 1713/1713 (before the lobby merge),
lobby's 23 tests after it.

### 2026-12-03 (64, part 3): round 16 part 3 (two agents), merged

From 771dde6. lobby-r16 11 (the CGamePlayerStatus vector members,
WCValSortedVector<unsigned int>::insert, the server-data and image
vectors' assign / insertAt, CLMGameStatus ctor, CUDPSession::AddSender,
the two list readers 0x5ec000 / 0x5ea0f0, whose copied strings get the
low byte of a local's address as allocator byte, reproduced), net-r16 12
(GamePlayerSetup chat line / typed keys / SendSetup, CNetBounceThread
ctor, CNetThread::SetTimesFromPing, CNetSession::OpenGame,
Menus::CNetThread OpenConnection / SelectSession, a vector index fix;
CNetBounceThread::Step 0x46f6f0 registered UNVERIFIED: the single-player
command echo, needs whole-game replays incl. -record / -play). Known
differences: unwinding when a constructor's callee throws, uninitialized
allocator bytes. Merge: append conflicts in five files. Evidence: Debug
build, full `--test` (due this part) 1656/1656.

### 2026-12-03 (64, part 2): round 16 part 2 (two agents), merged

From 62c9099. netdialogs-r16 14 (the destructors of seven big menu
dialogs incl. ~CConnectionDialog, Menus::CDrawThread ctor / dtor,
CLoadGameDialog::FillList, CListViewFunctor::Invoke, two vector index
fixes, a skip-list insert), session-r16 31 (the CLMGeneric /
CPlayerIndex / CLMMessageBlock vectors, CLobbyProtocol player members,
CPlayerProtocol Reset / Open / Answer / send / receive helpers). No known
differences. Leftovers listed in docs/todo/ui.md and
known-differences.md ("Session group left after round 16"). Merge: one
append conflict in specs/watcom.py. Evidence: agents' filtered tests and
`run.py --changed`; Debug build after the merge (full `--test` skipped
by the new policy). 14,300 verified, 74.00 % of the bytes.

### 2026-12-03 (64): round 16 part 1 (two agents), merged

Resumed with a smaller round to save tokens: two agents from 0504778.
lobbyclient-r16 15 (CGroup ctors / dtor / operator= / Clear / getters /
RemovePlayer, CLobbyClient::GetGroups, CChatMessage ctor / dtor, the
CImageDescription vector's bare_resize and base copy), lobbydialogs-r16
10 (CLogonStatusDialog Close / RunDownloadDialog, the create dialogs'
GetTexts, Lobby_ClearSerial, CLobbyManager UnlinkGameGroups /
GetSelectedText / JoinStateGroup, LobbyKeyedText, CLMGameDescription::
GetName). Known differences: uninitialized string allocator bytes and
CGroup::Clear's sin_zero (unread). Blockers noted in the backlog:
0x4570f0 / 0x457790 need an operator new stub for test buffers;
MoveSelection 0x457330 reads an uninitialized stack dword. Merge: append
conflicts only; fixed three re/functions.csv rows (0x5ed970, 0x5ee0c0,
0x5ee0e0) with an unquoted comma that crashed `source_files.py apply`
(inventory check doesn't catch it). Open: `run.py --self-test` stops at
"WrongDescribe: 0 matching symbols in s3re.map"; CDrawer_DrawPanel
needs `--full` time (cleanup phase). Evidence: Debug build, `--test` 1620/1620.

### 2026-12-03 (63, part 3): round 15 (network, part 2), merged; paused

Six agents from fa643c7; 347 functions verified, none unverified:
netdialogs-r15 76 (net help types, Menus::CDrawThread / CDrawer members,
dialog members and destructors), session-r15 56 (DirectX netsession:
CConnectionShortcut, CRunningSession, CGameNetSession, CPlayerIndex,
CGameLocalPlayer / CGameRemotePlayer; in-process tests only; new test kit
test/scene.*), net-r15 22 (CNetThread Step / ProcessLogicMessages /
ReceivePackets, Menus::CNetThread, CNetSession small members; the
lockstep loops and CThread::Execute left original on purpose), lobby-r15
78 (CLM field getters, CSocketError, CSocketAddress Resolve / compare,
CUDPSession), lobbydialogs-r15 78 (lobby record vectors, CLobbyManager
and dialog members / destructors, CSiedlerMainWindow ctor / dtor /
Create), lobbyclient-r15 37 (CHelperThread lifetime, ~CLobbySession,
CPlayer / CLobbyClientError, lobby vector members). Found: our
ThrowGameException leaks the exception block when the exception's
constructor throws (known-differences.md). Merge fixes: kLpPlayer and
kWCValOrderedVector_CChatMessage declared twice; superseded backlog
items removed. Evidence (minimal policy): Debug and Release build,
`--test` 1610/1610. The user paused the work after this round.

### 2026-12-03 (63, part 2): round 14 (network, part 1), merged

Five agents from 0ef498a; 342 functions verified, none unverified:
lobby-r14 83 (WinSock loader and wrappers, CLMMessageHandler dispatch and
the 35 unhandled handlers, CLM request constructors, CSocketAddress),
session-r14 34 (WinINet wrappers, CInternetHandle / CInternetConnection /
CFTPSession, DirectPlay CLocalPlayer / CRemotePlayer), protocol-r14 73
(CLMGeneric and protocol messages, CLMMessageBlock, CPlayerProtocol /
CLobbyProtocol small members, the Watcom skip-list operations, also used
by CMapFile and the sound cache: base_random_level counts a run of zero
bits in one step, same result), net-r14 65 (CNetThread / CNetBounceThread
/ CNetSession small members, CRC32, CEventFile, GamePlayerSetup network
members, net vectors), lobbyclient-r14 87 (CLobbyClient forwarders,
record getters / setters, CPrivateChat, CLobbySession small members,
lobby containers). Known differences added: CPlayer() string allocator
bytes, a leak of two strings before a protocol fatal error. Merges: only
append conflicts (specs, CMakeLists, texts / vtables / globals, csv,
backlog), kept both sides. Evidence after the merge (minimal policy):
Debug and Release build, `--test` 1552/1552.

### 2026-12-03 (63): round 13 (non-network leftovers), merged, evidence

Four agents from 98de2c4; verified 13,437 -> 13,546 functions (80.59 %
excluding the platform library; 69.06 % of those bytes), identical in a
whole-game check 11,968 -> 11,997 (51.97 %).
- wip/game-r13 -> 36a4007: 8 functions: AI::SendPrioritizeSite (naked
  thunk copying the original's uninitialized stack bytes 3, 6, 7; the
  blocker is resolved, differences in docs/todo/known-differences.md),
  T_ECONOMY_AGENT::Run / UpdateMaterialShortages,
  COMP_EmergencyPowersActStone, CSiedlerMainWindow::SetGameCursor /
  OnMessage, the chat vector's index, Credits::FileHandle::Destroy.
- wip/ddraw-r13 -> 21f19ac: 54 functions: DirectX::CDirectPlay and
  CPlayer, the DirectX exceptions, the lobby error classes (SoundData.cpp
  range), CLobbyServer, CHelperThread OnStart / Main. Corrections:
  DPConnect / DPLConnect return ThrowIfDPFailed's EAX; Connect's try covers
  only DPLConnect; CPlayer::operator< compares case-folded copies.
- wip/console-r13 -> babdc8e: 26 functions: CMenuSharedData locks and
  lobby state, CNetThreadBase, GameConfig WriteCampaigns / serial / lobby
  login, the WinINet loader, the waitable bag waits.
- wip/libs-r13 -> a7aa2c6: 25 functions: the scanf engine _input and
  helpers, the float conversion internals, atexit, _CxxThrowException,
  __EH_prolog / _chkstk / _longjmp, Watcom deleters, PaintLib raiseError;
  every CRT `report` candidate is done. Harness: Outcome registers st0 /
  eflags / stack / fs0, RaiseException probe, Spec.debug_log_bare /
  changes_registers. CStaticText_MatchOriginal crashed after a heap
  change in one filter combination (backlog, evidence.md).
- Merges: only append conflicts (specs framework.py / net.py,
  CMakeLists.txt, globals.csv, evidence.md), kept both sides.
- Evidence on the merge: `--test` 1512/1512 twice (once with the CPU
  idle); full emulator suite 13,545 functions, 0 mismatches, 3 incomplete
  (the bounded DrawPanel, RenderTerrain, ProcessEvents); `--self-test`
  49/49; whole-game checks (saves 1-3, random maps 384,0 / 448,3, both
  replays) all identical; call counts recorded.

### 2026-12-02/03 (62): full evidence run, order of the next stages

The user decided the order: full evidence run, round 13 for the
non-network leftovers, then network/lobby rounds (current focus). The
complete evidence set on 4dbcc96 (no code changes since round 12), no
shortcuts:
- `--test` run 1, nothing else on the CPU: 1469/1469 passed (44 min).
- `--test` run 2, next to the full emulator suite: 1469/1469 passed.
  DirectXDrawer_MatchOriginal and ConsoleThreadState_MatchOriginal passed
  in both runs (not reproduced; still listed in docs/todo/evidence.md).
- Full emulator suite (`--full --require-coverage`): 13,436 functions,
  0 mismatches, 3 incomplete (the bounded DrawPanel, RenderTerrain,
  ProcessEvents specs). `--self-test`: 48/48 caught, RAM "separate".
- Whole-game checks against the original: check_save slots 1-3 (2,000
  ticks), check_random_map 384,0 and 448,3, scripted-seed127 (3,000
  ticks) and random768-seed4321-input7 (1,500 ticks) replays: all
  identical (the replays log live-vs-recorded differences in command
  bytes 3 and 9 only, the known uninitialized bytes). Call counts
  recorded (unchanged: 11,968 seen, 1,459 tests only, 10 never measured).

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

### Focus texts of December (moved out 2026-12-25)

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

### Open questions until 2026-12-28 (moved out)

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

### Focus text until 2026-12-28 (moved out)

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
the whole game with its window, GCC, ARM64 in qemu, sanitizers, files, saves, LAN with Windows. **Now macOS** on the user's MacBook:
it builds, runs as an application (`tools/mac_app.py`) and simulates as the original (2026-12-28, `docs/portable_plan.md`, "macOS"); what is left is in `docs/todo/macos.md`. Then network
games with the original (plan: `docs/original_network_plan.md`; works on one PC, two computers are next), then the clean-up (`docs/cleanup_plan.md`; after macOS, decided by the user 2026-12-27; small things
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
