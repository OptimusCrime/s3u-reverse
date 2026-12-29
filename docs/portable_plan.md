# Towards macOS: the portable layer

Phase 2 of the project. Starts from the 64-bit direct build (`docs/history/64bit_plan.md`), the only
one that can leave Windows: it uses none of S3.EXE's addresses or code.
**Survey and order: 2026-12-25. Steps 1 and 2 are done on Windows, step 3 runs there; building on another system is not tried yet.**

## What is there already

- **One place where the game meets Windows.** Game code calls Windows only through the
  import table (`S3RE_IMPORT`, `host/game_imports.cpp`): 157 functions. A portable
  layer replaces entries of that table; the game code stays.
- **Half of DirectX is ours in 64-bit:** DirectDraw (`host/display.cpp`), DirectPlay
  (`host/direct_play.cpp`, `docs/network_layer.md`; sockets, nearly the same on macOS) and
  the CD audio (`src/host/cd_audio.h`). DirectSound is ours when asked for (step 3).
- **clang builds the whole program** (still for Windows): `python tools/build_clang.py`, two
  minutes, `build/x64-clang/bin/s3re.exe`. (`x64_survey.py --clang` only compiles.)
- **Exceptions are standard C++** (`try`, `catch`, destructors; the macros that chose between C++ and `__try` went with the
  32-bit build).

- **`src/portable/`: no Windows headers.** Its `windows.h` and companions only hold an `#error`; the
  Microsoft C library's own headers (`io.h`, `process.h`, `share.h`) have stand-ins there.
  `python tools/portable_imports.py` reads from the compiled objects that no function of Windows is called.
- **The portable program** (`python tools/build_clang.py --portable`, `build/portable/bin/s3re.exe`):
  the game compiled and linked without any Windows header or library function; what is left of
  Windows in it is what Microsoft's C and C++ library use. `src/portable/system/` answers the
  functions of `src/s3re/system` under their own names (`docs/windows_free_plan.md`, level 3): files, events, threads and timers with the C++ library, texts in code page 1252,
  the registry as a text file (`s3re_settings.txt`), windows and messages, GDI texts, the mouse of
  DirectInput; the crash report is left out. It reads the user's S3.EXE as data itself (checksum
  checked); no launcher, no data file. An exception nobody takes is written to `s3re.log` with the game's
  own error text; `S3RE_PORTABLE_TRACE=1` adds files, waits, settings and the game's debug texts.
- **The simulation runs alone**, without window, threads, drawing or sound
  (`src/s3re/tooling/simulate.cpp`; `python tools/simulate.py`, `docs/tools/runtime_checks.md`).

## What macOS does not have

None of it is left in the portable program (2026-12-25); each line has a check that keeps it so.

| What | Now | Kept so by |
|---|---|---|
| Windows' headers and functions | `src/portable/system/`, `src/platform/` | `portable_imports.py`; an `#error` in `src/portable/windows.h` |
| `__try`, Microsoft's keywords, pragmas, C library names | standard C++, `system/compiler.h`, `msvc6/system_c.h` | `portable_names.py --all` |
| Microsoft's additions to the language | standard C++; calling conventions defined away (`compiler_words.h`) | `portable_abi.py --extensions` |
| Microsoft's class layout and RTTI | the compiler's own | `portable_abi.py` |
| `wchar_t` of 2 bytes | `char16_t`, `u""` | `portable_names.py --all` |
| `long` of 4 bytes, `_WIN64` | `std::int32_t` | `portable_abi.py --long`, `windows_names.py --check` |
| signed plain `char` | on ARM the option `-fsigned-char` | an assertion in `src/portable/program.cpp` |

The halves without `_WIN32` (`src/portable/system/files.cpp`, `src/portable/program.cpp`, `src/platform/sockets.cpp`) are
compiled on Linux since 2026-12-26 and on macOS since 2026-12-28.

## What is left of Windows, measured

`python tools/windows_code.py` counts it from the sources in a few seconds: game code files with a Windows
header, and the functions of the import table (157 at the start) the game still calls. It reads the code as a
build for another system would (tests, 32-bit and `_WIN32` branches don't count). `--list [folder, topic, function
or file]` shows the places left. After a batch: `--record`, then `tools/progress.py` ("Windows code" tab
of `docs/progress.html`). The parts of the system layer and their state are edited by hand in
`docs/windows_progress.json` ("parts"), with evidence once a part was compared with the Windows one.

## Order

1. **clang builds the Windows program too** (done 2026-12-25; `tools/simulate.py` identical, the
   checks with a window not run with it yet).
2. **The simulation alone** (world, map, economy, buildings, settlers, pathing, spells, ai, logic,
   file formats) as a library without `<windows.h>`: a console program loads a recording and
   writes the determinism trace. The trace must equal the original's; that check runs on any system.
   Done 2026-12-25 with the portable program: 12 of 12 runs identical at full length, the whole game of
   138,402 ticks in 48 s. Left for another system:
   Microsoft's own C library names (`fopen_s`, `sscanf_s`, `_spawnv`, `<io.h>`, `<process.h>`), and
   paths with backslashes given to `fopen` directly.
3. **Window, input, sound, texts, network** (2026-12-25: runs on Windows, compared below).
   The system itself is behind one small interface, `src/platform/platform.h` (a window with a
   picture in it, its events, the pointer, one sound output, the shapes of a font's letters, a message
   box) and `src/platform/sockets.h`. Two implementations, both built (`build_clang.py --portable`):
   - `s3re.exe`: for every system, with SDL 3 (`platform_sdl.cpp`), FreeType (`fonts_freetype.cpp`,
     `sharp_letters.cpp`) and the C++ library (`locale_standard.cpp`);
   - `s3re_windows.exe`: Windows' own functions (`platform_windows.cpp`, `fonts_windows.cpp`), kept to
     compare the two: "SDL and FreeType against Windows" below.

   Above it, in `src/portable/`:
   - `system/windowing.cpp`, `messages.cpp`, `pointer.cpp`: window classes, a message queue per thread, events to messages,
     cursors; "the screen" the game sees is the picture in the window;
   - `system/drawing.cpp`, `drawing_texts.cpp`: memory bitmaps, fonts, `DrawTextInside` with Windows' rules for lines and
     spaces. `portable_drawing_check.exe` (built with the program) compares it with the real GDI:
     random texts, fonts and formats, every pixel. `portable_drawing_check_windows.exe`, the same with
     Windows' letters, shows the layout alone: 0 of 12,000 differ, 3 of 60,000. The letters' shapes come from this computer's fonts, so another system without these
     fonts will look different in the texts, and only there;
   - `direct_input.cpp` (mouse), `system/libraries.cpp` (DirectX looked up by name), `system/internet_library.cpp` (the lobby's "wsock32.dll"), DirectDraw
     (`host/display.cpp`) with its way to the screen in `display_screen.cpp`; DirectSound is
     `host/sound_mixer.cpp`; the CD music `host/cd_audio.cpp` with `cd_audio_tracks.cpp`;
     DirectPlay is `host/direct_play.cpp`, the same as on Windows.

   Films: our own player and Indeo 5 decoder (`re/film_format.md`). (`RaiseException` is only used by the 32-bit builds and tests.)

   **Compared with the original (2026-12-25):** the main menu and the savegame dialog are the same
   pixel for pixel, and a savegame loaded through the menus simulates identically. In-game pictures:
   `python tools/check_screens.py --portable ...` (see `docs/tools/runtime_checks.md`).
   **Settings and the serial number:** at its first start the program adds what GOG's installer would write into Windows'
   registry, read from the user's own `regs.cmd` in the game folder (`src/portable/system/installer_settings.cpp`), among it
   the number GOG gives its copies (there in the form the game stores it, four times in a row; the game gets it once and
   stores it its own way, with the seed that belongs to it). The game's own check runs as ever. The menu script `menus` (campaigns, options) gives the original's pictures but for
   the list of won campaigns, which is the user's own progress. (Compared with this computer's
   registry: 48 values, only the folder and the campaigns' progress differ.) The value is never logged or committed.

   On Windows the ordinary program uses the same sound mixer with `S3RE_OWN_SOUND=1`
   (`S3RE_SOUND_DUMP=file.wav` also writes what it plays); `OwnDirectSound_MatchesWindows` compares
   every call's result with Windows' DirectSound.
4. **No ties to Microsoft's C library, compiler or C++ ABI** (2026-12-25, done as far as it can be
   checked here). Two tools, both need nothing but Visual Studio:
   - `python tools/portable_names.py --all`: every use of a name or word only Microsoft's C library or
     compiler has (`src/portable/only_standard.h` lists them; `wchar_t` and its functions are among them), and
     every `#pragma` other compilers don't know. None left outside `src/platform`
     and `#ifdef _WIN32` branches in `src/portable`.
   - `python tools/portable_abi.py`: compiles everything for the C++ ABI macOS and Linux use
     (virtual bases, vtables, names, exceptions; three minutes). 828 of 828 files compile, and the only names
     missing are those of `src/platform` and the C/C++ libraries. With `--extensions` it only checks:
     every place that uses one of Microsoft's additions to the language (clang's `-Wmicrosoft`). None left.

   How: the file functions behind the game's own C runtime (text mode, append, paths with
   backslashes) are in `msvc6/system_c.h`, with Microsoft's library in the ordinary program and
   `portable/system_c.cpp` here; `portable_files_check.exe` compares the two with random calls
   (24,000 cases, no difference). `dynamic_cast` and `typeid` are the compiler's own in 64 bits.
   What the code needs of a compiler beyond the standard (the return address, "never reached", upwards
   copying, `noinline`) is in `src/s3re/system/compiler.h` under our own names: Microsoft's words in the
   Windows builds, GCC's (which clang has too) in the portable program.

   **Sizes (2026-12-25).** Every build has 64 bits, and `_WIN64` is never asked for. Nothing depends
   on a `long` of 4 bytes: `python tools/portable_abi.py --long` reads every file with one of 8 bytes and without `_WIN32`,
   so layout checks and log formats that need Windows' sizes are errors. `tools/windows_names.py --check` keeps both that way
   (`_WIN64`, `long` in a header). `long` for a local number that stays small,
   or cast for `%lu`, is fine. The original's containers of `long` have `watcom::Long` as element (`watcom/except.h`).

   **Compiler options another system needs:** `-include src/portable/compiler_words.h`, which defines the calling
   conventions and `__forceinline` away (CMake does it where the system isn't Windows; `--extensions` compiles
   that way); on ARM also `-fsigned-char`. No `-fms-extensions` and no `-fshort-wchar`: both are
   shown by the two tools, not tried, because Microsoft's own headers need the first.
   Kept: structs without a name in unions (6 places), which GCC, clang and Microsoft all take.
   Argument lists of the formatting functions are `msvc6/argument_list.h`: a pointer in S3.EXE's code,
   a struct in the portable program (compiled for Linux and macOS, both processors, as a trial).

   **Code that only works by luck (2026-12-25).** Undefined behaviour and memory errors do no harm with
   one compiler and break with the next one or on ARM. `python tools/build_clang.py --portable
   --check undefined|address|alignment` builds the portable program with clang's checks, `tools/simulate.py
   --program build/portable-undefined/bin/s3re.exe` (also with `--window`) runs it and prints what they
   find; the picture checks run it with `check_screens.py --portable`. Result for all cached traces up to their ends (the recorded game: 138,402 ticks), the whole
   game with window, the menus, a savegame, the intro and the in-game pictures: six places, all fixed
   (three indexes past an array whose address was right or not used, one byte read behind a text, the
   settler group number -1, "no selection", which reads the word before the table: `SettlersInGroup`, a
   null entry of a pointer list compared as an object).
   Misaligned access: plain loads and stores only (packed records, file data), which ARM64 allows; no
   lock or atomic operation among them.
   Multiplayer was run with the ordinary program: `--check undefined` without `--portable`, then `tools/check_multiplayer.py --build
   x64-clang-undefined/`.
   **Threads (read, not measured):** ARM shows other threads' writes in a looser order than Intel. The
   game's hand-overs are safe there: the draw data goes through one atomic exchange
   (`draw_data_slot.h`), messages through a queue with a lock, the threads' quit, stop and activation
   requests are read and written under a lock. Single values read without one (game speed, tick
   counter for the display) can only be a moment old. clang's thread check, which would measure it,
   doesn't exist for Windows: run it on the first other system.
5. **Another system:** its file in `src/platform` (window, sound, fonts; `sockets.cpp` has an
   untried part for it), CMake without Windows' options. On the Windows machine
   this is done in WSL (below); macOS
   itself takes a Mac.

Steps 1 to 4 were done and checked on the Windows machine.

## Linux (in WSL, since 2026-12-26)

WSL 2 with Ubuntu (clang 21), Linux user `dev`; root without a password: `wsl -d Ubuntu -u root`.

- **Build:** `wsl -d Ubuntu -u dev -- bash tools/wsl_build.sh` copies the sources to Linux's own disk (`~/s3re`; reading
  them through `/mnt/c` is several times slower) and builds `~/s3re/build/linux/bin/s3re`. A worktree needs a copy of its own:
  `S3RE_COPY=~/s3re-NAME`. `S3RE_JOBS` limits the compilers (default 10). A full build takes two minutes, with ccache less.
- **Game data:** `~/s3game`, a copy of the installation (`S3RE_GAME_DIR=~/s3game`), so no run touches the user's folder.
- **Start:** `python3 tools/portable_launcher.py --program ~/s3re/build/linux/bin/s3re <options>` takes the
  launcher's options (those of its tables); `tools/portable_gdb.sh <options>` shows where the program crashes.
- **Simulation:** `python3 tools/simulate.py` inside WSL, as on Windows. **Result: all 12 runs identical to the original
  game over their full lengths** (the recorded game: 138,402 ticks).
- **With window:** `simulate.py --window`, `check_screens.py`, `check_menus.py --portable PROGRAM`, `check_platform.py` and
  `portable_gdb.sh` open the window on a screen of their own (`tools/virtual_screen.py`: Xvfb, no sound device), so they
  need neither the game lock nor the desktop; `S3RE_SCREEN=real` shows it. They compare with what earlier runs of the original
  left in any worktree (`build/screen_cache`, `build/*/bin/*/menu-check`, `build/platform-check`), as the original
  doesn't run there. `python3 tools/check_films.py --hashes` compares the film decoder of two systems.
- **As the Windows user's:** those pictures hold the user's formats and fonts. Once:
  `localedef -i sv_SE -f UTF-8 ~/locales/sv_SE.UTF-8` and `ln -s /mnt/c/Windows/Fonts ~/.local/share/fonts/windows`;
  then run with `LOCPATH=~/locales LANG=sv_SE.UTF-8` (`TZ=Europe/Stockholm` for `check_platform.py`).
- Commands for WSL with variables or quotes go into a script file: `wsl.exe` expands `$` itself. From Git Bash set
  `MSYS_NO_PATHCONV=1`.

What the first build found: of 1,230 files three did not compile (a `va_list` declared as `char*`, `struct tm`, which has more
fields there, an option only Microsoft's compiler has). Two errors at run time: a **virtual destructor has two entries in the
vtable** instead of one, so the two hand-written views of vtables were off by one (`msvc6/destructor_virtuals.h`), and
files of our own tools were opened with the backslashes in their paths.

**Results with window (2026-12-27)**, against the original's kept runs: all 12 simulations identical over their full lengths;
the 12 menu scripts identical (screens, and the traces of those with a game); all 990 pictures of the scripts without
player's actions (single minimap slices can differ in a run: which are new depends on the number of frames drawn, also in
the original); the player's actions 49 to 52 of 60 when the timing is right. **Open:** on 2026-12-28 the same program gave only 16 to 22, five times
in a row with nothing else running (the clicked building lands on another tile, and all later pictures differ), while the GCC build of
the same sources placed it as the original did: the script depends on how many frames are drawn between two actions; all 22 films. Sound was only heard to play; its mix is compared below.

What the first runs with window found:
- **a virtual base stands in the vtable**, not in a table of its own: reading the vbtable by hand crashed at the first
  click on any button (`game/ui/functors.h`, `tooling/input_points.cpp`);
- **the C library's numbers differ**: `LC_ALL` is 0 for the game's C runtime and 6 here, so the user's language was never set
  (dates and decimal signs). It was the only such name left in the game's code;
- pens were one pixel wide, on Windows too (the text fields' cursor has two);
- the input scripts took a frame for not taken when the draw thread was quick, and a pause of 1 ms is shorter than Windows'.
  The number of frames drawn decides which marks for good building places are worked out, so where a click builds.

What differs: the marks for good places (`place-*`, 9 to 11 of 60 pictures of `player_actions.txt`), which also differ between two
runs of the original; the won missions in the load menu, the user's own (`check_menus.py` leaves them out: without the
`Seed` in the registry the original decodes the installer's with a random number too). In `check_platform.py` on Linux: the
desktop's arrow, what Alt Gr writes (the X layout's affair), an accent followed by another key, and on the full screen
which of two pixels is taken where a pixel's middle lies between them.

**Further checks (2026-12-27).** All of them run in WSL; the expected results come from Windows or from kept runs of the original.

- **Compilers and processors:** `tools/wsl_build.sh [--gcc] [-O0] [--arm64] [--check undefined|address|alignment|thread]`,
  each in a build folder of its own. The 12 simulations are identical with clang and GCC, `-O2` and `-O0`, and for **ARM64**
  (macOS' processor) in `qemu-aarch64`, there also over their full lengths. With drawing on (SDL's dummy screen:
  `SDL_VIDEO_DRIVER=dummy S3RE_SCREEN=real`, the ARM build has no X11) ARM64 gives 155 of 155 pictures of
  four scripts and the same saves. `-fsigned-char` stays necessary on ARM, whose `char` has no sign. GCC refused `extern "C" extern` and gives `extern "C"` variables in anonymous namespaces names of their own (`game/call.h`).
- **Files, texts, settings, local times, sockets, mix of the sounds:** `python tools/check_portable_system.py` on Windows keeps some
  360,000 results of random calls in `build/portable-checks`, `python3 tools/check_portable_system.py --program-dir ~/s3re/build/linux/bin`
  (`TZ=Europe/Stockholm`) compares: all the same, on ARM too. Found by it: names are sorted by capital letters as NTFS does
  (the order of the savegames), a missing folder is another error than a missing file, read-only files, a file renamed to other
  capitals only. Not compared: summer time before 1997, where Windows applies today's rules and Linux those of the year.
- **Saving and loading:** `tools/check_portable_saves.py`: three games saved during a run give the original's files, and the
  original's and ours loaded back its traces.
- **Language:** the original's pictures were made on a Swedish PC (decimal comma, dates as 2026-12-29). Before `check_all_screens.py` and `check_menus.py` on Linux:
  `localedef -i sv_SE -f UTF-8 DIR/sv_SE.UTF-8`, `export LOCPATH=DIR LC_ALL=sv_SE.UTF-8 TZ=Europe/Stockholm`. Several can run at once, each with a copy of the program in a folder of its own.
- **LAN games:** `tools/check_multiplayer.py` on Linux plays two programs against each other
  (`--reference TRACE`: against a trace of the original): both the same as the original over 1,500 ticks.
  `python tools/check_lan_systems.py [--windows-hosts]` (on Windows, unseen) plays Linux against Windows through the relay:
  whoever hosts, the original's game again. Not tried: direct connections between the two systems (they would open
  ports on Windows, and its firewall would ask).
- **Sound of a whole run:** `S3RE_SOUND_DUMP=file.wav` (without the CD's music) works in the portable
  program too. When a sound starts depends on real time, so two runs are never equal byte by byte: over 20 s of a savegame the
  loudness (in steps of 50 ms) of Linux and Windows correlates with 0.94, that of two runs on Windows with 0.97.
- **Clang's checks** (`simulate.py`): undefined behaviour: one `memcmp` of no bytes with a null pointer, corrected; memory: none; what
  is lost at the end (`--leaks`) belongs to our tooling (a random map's file, `simulate.cpp`'s texts), once per run.
- **Threads** (`--check thread`; `simulate.py --window`, a LAN game, `player_actions.txt`): the queues, the draw data and the starts and
  ends of threads are in order. What is reported are the original's own unguarded variables: the minimap (drawn while it is
  renewed), numbers that are only shown or looked at (tick, outcome, fast-forward, a queue's length), the skip lists' random
  bits, and the picture-taking of our scripts. Two variables say that something else is ready, which an ARM processor
  could show too early: the new screen layout and the places for clicks. They are now written and read in order
  (`game/thread_order.h`; the same instructions on Intel). Still reported and
  harmless: the plain look at the start state before a tick (`logic_step.cpp`, compared with 0 only; the next step reads it in order).
  SDL's sound is started by the thread that takes the events.

## macOS (since 2026-12-28)

Apple M3 Pro, macOS 27.2, Apple's clang 21, Python 3.15. The first build compiled without a change to the game code.

- **Setting up:** the game in `Settlers3Ultimate/`, the PC's results unpacked in `build/` (`original-results.tar.gz`); remove
  `s3re-game.lock` and `s3re-game.queue` that came with the game folder. `python3 -m venv .venv`, then `.venv/bin/pip install pefile
  capstone` for `inventory.py check`. Windows' `C:\Windows\Fonts\sserife.fon` and `smalle.fon` in `~/Library/Fonts`: without them the
  game runs, but its menus have other letters (never commit them).
- **Build:** `cmake --preset macos`, `cmake --build --preset macos` (one minute), `build/macos/bin/s3re`. Thread check:
  `cmake --preset macos -B build/macos-thread -DS3RE_CHECK=thread`, then `ninja -C build/macos-thread s3re`.
- **Start:** `python3 tools/portable_launcher.py --program build/macos/bin/s3re [--windowed] [--load-save "slot 1.sav"]`.
- **Application:** `python3 tools/mac_app.py` builds the program and packs it as `build/macos/Settlers 3.app` (28 MB, nothing else
  needed). It asks for the game's folder at the first start and remembers it; that, the settings and the log are in
  `~/Library/Application Support/Settlers 3`. Signed for this Mac only, needs at least the macOS it was built on, and its icon is
  GOG's (the original's have only 32x32 pixels): not to be passed on. Code: `src/portable/application_start.cpp`, `src/platform/application*`.
- **Checks** take this build by default and run unseen: SDL draws into memory (`tools/virtual_screen.py`; `S3RE_SCREEN=real`
  shows the window). Set `LANG=sv_SE.UTF-8 TZ=Europe/Stockholm`, the settings of the PC the results come from.
- Commands written for Linux: `xargs -I` replaces only in short commands here, and there is no `timeout`.

**Results (2026-12-28):**
- **Simulation: all 46 kept runs of the original identical over their full lengths** (the recorded game: 138,402 ticks), the first
  time on a real ARM processor. 17 of them could not start with `portable_launcher.py` before: it lacked `--computer-race`,
  `--spell-test`, `--trade-test` and `--workshop-test`.
- **Files, texts, settings, times, sockets, sound mix:** the same as Windows (`check_portable_system.py`).
- **Pictures:** all 21 sets of `check_screens.py` identical to the original's (`player_actions.txt`, known to depend on timing, failed
  in an earlier run by 3 `place-*` pictures). 20 ran without Windows' two fonts, `mission.txt` (its menus) needs them.
- **Menus:** all 12 scripts of `check_menus.py` pass with the two fonts, pictures and traces (`load-game-campaigns` differs by the
  user's own won missions and isn't compared). Without them every menu picture differs, by the font only.
- **Threads** (one savegame of 500 ticks and `player_actions.txt`): the kinds of reports known from Linux, no other.
- **Real window:** a savegame ran 20 s with picture and CD music, ended by itself. The application, windowed
  and full screen: first start, folder chooser, intro film, menu, a tutorial, arrow keys, scrolling with the right button and (with
  `ScrollMode` 1) at the screen's edges, Cmd+Q (ends at once, without asking). Keys and pointer were sent by a program,
  not by hand.
- **LAN:** two programs on the Mac play the same game (`check_multiplayer.py`, 1,501 ticks; host against guest, not against the
  original's trace). **Films:** all 22 the same as with Windows' decoder (`check_films.py --hashes`). **Saving:** not
  checked: the original's files of `check_save_during_run.py` were not in the transfer.

**Two faults real use showed, on every system with the portable program:**
- Quitting during the intro film crashed in half of the tries: the game lets go of the same pens twice, which Windows ignores;
  our drawing objects were freed twice. Their handles are now numbers never used again (`drawing.cpp`). 12 of 12 tries end well, and
  the address sanitizer finds nothing in 4.
- The right button did not scroll: the game makes a second mouse device for a moment, and the end of that one cut off the
  movement of the one in use (`direct_input.cpp`). The input scripts send window messages, so no check covers this.

And one on macOS only: the view jumped when a drag began. SDL moves the held pointer to the window's middle and adds the way to
the first movement, to take back what macOS would report; macOS 27.2 reports nothing. That first movement is dropped (`HoldPointer`).
The user still saw jumps when playing (2026-12-28): the held pointer's 1x1 rectangle (`SDL_SetWindowMouseRect`) made macOS pull the pointer
back from the middle, as movement of up to 400 pixels. Without it 177 of 180 movements in 3 drags, sent through the HID system, arrive
exactly, and the 3 others are the dropped first ones; the place is kept by ourselves (`g_heldAt`). No check covers this: SDL's dummy driver has no such pointer.

The first two are covered by `python3 tools/check_portable_use.py` (macOS and Linux, unseen, 15 seconds): the program quit by SIGTERM at 16
moments of the film, 8 of the menu, a loading and a running game and 6 of the start, and the right button held while the mouse moves, as events given to SDL
(`platform::PretendMouse`, `src/portable/mouse_drag.cpp`). Without the two corrections 12 of the 16 quits in the film crash and the camera
stays where it is.

**Clang's checks on the Mac** (Apple's clang has all three; `-DS3RE_CHECK=address|undefined|thread` in a build folder of its own):
- *address* and *undefined*: no report in all 46 simulations over their full lengths, and in 28 runs of the whole program (input
  scripts, two savegames, maps for up to 16 players, random maps, spells, trade, workshops, ten menu scripts, three of them with the
  end of a game). macOS' address check doesn't look for lost memory.
- *thread*, the same 28 runs of the whole program: the kinds known from Linux, and three more of the same sort, two in the original's own
  code: the screen's size read by the logic thread while the draw thread changes the resolution (`prepare_draw_data.cpp`, `CollectEffects`), the
  settler groups read by the draw thread while a settler is taken out of one (`logic_helpers.cpp`), and our input
  script's looks at the draw thread's progress.
- Corrected in our own part: the end of the window during the film cleared a variable the film's thread looked at (`Close`,
  `platform_sdl.cpp`; only a report of the thread check, never seen to do harm).
- *address*, a LAN game of two programs: joining read the game's name after it was freed, as the dialog keeps the description of
  a list while the next one is made (reported in one run, and the guest ended at the same place in another; three runs after are clean). Corrected in our DirectPlay (`listed_names_`, `direct_play.cpp`),
  so for every system.
- Quitting in the first tenths of a second crashed (5 of 6 tries): the draw thread rightly ends with a `CTimeout`, which
  `CWindowedApp::OnException` throws again, with a null record. A file's own `const ThrowInfo* const kX = throw_info::kY` is copied at the
  start, or taken as 0 by the compiler, before `kY` has its value; as a reference (`const& kX`) it is right. Corrected in
  `win32_app_start.cpp`, `lobby_get_lobby_server.cpp` (an error of the lobby would have crashed the same way) and `draw_thread_start.cpp`
  (tests). The program now ends with the game's own -1. Not looked at in the Linux and Windows builds.

**The menus' font:** where MS Sans Serif is missing, Microsoft Sans Serif (macOS has it) is taken in the size the font of pictures
would have had (`WithoutPictures`, `fonts_freetype.cpp`), before it was Arial in the size asked for. Lines break where the
original's do in the campaign menu; single pixels of the letters differ.

## SDL and FreeType against Windows (2026-12-25)

Two checks compare the two implementations on Windows:

- `python tools/check_platform.py`: real key presses and mouse movements, pictures on the whole screen, the
  pointer, dates, numbers, the time zone and the pace of the sound; a program linked once with each prints
  what it got, and the lines must be the same.
- `platform_fonts_check.exe [part 0|1|2]`: every letter of the fonts the game uses and some more, pixel by
  pixel; `FACE HEIGHT LETTER [bold] [italic] [smooth]` shows one letter twice.

**Letters.** FreeType fits a letter's outline to the pixels with the font's own program, as Windows does. Two things make
the result Windows':
- FreeType's arithmetic is changed when it is downloaded and at every CMake run (`cmake/freetype_rounding.cmake`):
  roundings, the order of the divisions, two tests, and where the letter's origin is rounded. Compared point by
  point with Windows' fitted outlines (`GetGlyphOutline`), 40 of 54,432 letters differ, before 4,259;
- the last step, from the outline to its pixels, is our own (`sharp_letters.cpp`): half-way points rounded up to a
  64th; a pixel is set when its centre is inside or on the edge; where the shape is thinner than a pixel, rows before
  columns, only when neither of the two pixels is set, and never outside the letter's own box.

GDI cuts letters off above and below their line (accents on capitals in small sizes); the background reaches under letters
that stick out at an end, but not where `DrawText` looks for `&`; a word wider than the
rectangle widens it for all lines when measuring.

Results (2026-12-25): of 12,000 random texts 1,062 differed, now 16. The fonts of the game's
panels (Times New Roman 15, 20, 25; Arial 12, 16, 20; Small Fonts 8) and its MS Sans Serif 15, 18 and 24 have
every letter as on Windows, except character 127, which is none. In all fonts of the check, without soft edges,
277,130 of 325,248 letters are the same (more sizes and one more font than before: 225,246 of 286,720).
What still differs: a pixel in single letters of Arial and Times New Roman, where an edge passes a pixel's centre within a
fraction of a 64th or a stroke is thinner than a pixel (`a` in bold Times New Roman 13 and 14, `*` in its italic),
more in lines of 8 to 10 pixels; Small Fonts in sizes the game does not use; made-up italics of
the fonts of pictures; letters with soft edges. The game uses none of the last three.

**Fonts on other systems** (tried on Linux): a missing font is replaced by the first there is of a list (`kNext` and, for
Times New Roman, `kNextWithSerifs` in `fonts_freetype.cpp`): Arial, Liberation, then others, DejaVu last. The log names each
replacement once. With Liberation alone, or Ubuntu's DejaVu alone, the menus are readable, the letters a little wider.
Without any font the game says so in a message box and the log, and runs without texts.

**Accepted differences** (`check_platform.py` leaves them out): Alt Gr is only Alt with SDL (Windows adds
Ctrl); the punctuation keys have the codes of an American keyboard, while Windows' depend on the user's (the game
knows none of these keys; the letters typed with them are right); an accent followed by Enter or Backspace
arrives after it; Ctrl with `[` is no character; the mouse's own movement is only told while the
pointer is held, the only time the game asks for it.
