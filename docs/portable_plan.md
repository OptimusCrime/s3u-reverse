# Towards macOS: the portable layer

Phase 2 of the project. Starts from the 64-bit direct build (`docs/64bit_plan.md`), the only
one that can leave Windows: it uses none of S3.EXE's addresses or code.
**Survey and order: 2026-12-25. Steps 1 and 2 are done on Windows; building them on another system is not tried yet.**

## What is there already

- **One place where the game meets Windows.** Game code calls Windows only through the
  import table (`S3RE_IMPORT`, `host/game_imports.cpp`): 158 functions. A portable
  layer replaces entries of that table; the game code stays.
- **Half of DirectX is ours in 64-bit:** DirectDraw (`host/display.cpp`), DirectPlay
  (`host/direct_play.cpp`, `docs/network_layer.md`; sockets, nearly the same on macOS) and
  the CD audio (`src/host/cd_audio.h`). DirectSound is ours when asked for (step 3); DirectInput is
  still Windows'.
- **clang builds the whole program** (still for Windows): `python tools/build_clang.py`, two
  minutes, `build/x64-clang/bin/s3re.exe`. (`x64_survey.py --clang` only compiles.)
- **Exceptions are standard C++ in the 64-bit build.** `S3RE_TRY` / `S3RE_FINALLY`
  (`msvc6/try_finally.h`) and `S3RE_TRY_CATCH` / `S3RE_CATCH` (`msvc6/catch_match.h`) are
  `__try` in 32-bit, where the tests compare the frames with the original's, and a guard
  object or a `catch` in 64-bit. A throw is a `throw` of the object's own type
  (`msvc6/class_data.cpp`). New code uses these, never `__try` itself.

- **`src/portable/`: our own `windows.h`**, `mmsystem.h`, `dinput.h`, `shellapi.h` (and stubs
  that include the first), only what the game uses. On the include path only where the real
  ones don't exist. `python tools/x64_survey.py --no-windows` compiles with them: 806 of 826
  files; all game code but four files, the rest is host, tooling and C runtime.
  `python tools/portable_headers.py` compares every value and structure with the real ones.
- **The portable program** (`python tools/build_clang.py --portable`, `build/portable/bin/s3re.exe`):
  the game compiled and linked without any Windows header or library function; what is left of
  Windows in it is what Microsoft's C and C++ library use. `src/portable/*.cpp` are the functions of our
  `windows.h`: files, events, threads and timers with the C++ library, texts in code page 1252,
  the registry as a text file (`s3re_settings.txt`), the crash report left out. What has no
  replacement (windows, GDI, sound: `windows_not_provided.cpp`) ends the program with the function's
  name, so nothing is skipped unseen. It reads the user's S3.EXE as data itself (checksum
  checked); no launcher, no data file. An exception nobody takes is written to `s3re.log` with the game's
  own error text; `S3RE_PORTABLE_TRACE=1` adds files, waits, settings and the game's debug texts.
- **The simulation runs alone**, without window, threads, drawing or sound
  (`src/s3re/tooling/simulate.cpp`; `python tools/simulate.py`, `docs/tools/runtime_checks.md`).

## What macOS does not have (counted without tests and tooling)

| What | Where | Idea |
|---|---|---|
| `__try` around accesses that may fault | 8 files (debug log, crash report, surface copy, C runtime) | leave out, or check before |
| `<windows.h>` | 273 files, 19 of them in the simulation | the game's own declarations of what it uses; most files need only types |
| exception records, return addresses | 56 files | mostly the original's crash report: leave out |
| `wchar_t` of 2 bytes, `L""` | 60 files | `-fshort-wchar` or `char16_t` |
| Microsoft's RTTI structures | `msvc6/class_data.cpp` | only names are used there: `typeid` |
| `long` of 4 bytes | 22 files | `std::int32_t` |

## Order

1. **clang builds the Windows program too** (done 2026-12-25; `tools/simulate.py` identical, the
   checks with a window not run with it yet).
2. **The simulation alone** (world, map, economy, buildings, settlers, pathing, spells, ai, logic,
   file formats) as a library without `<windows.h>`: a console program loads a recording and
   writes the determinism trace. The trace must equal the original's; that check runs on any system.
   Done 2026-12-25 with the portable program: 12 of 12 runs identical at full length, the whole game of
   138,402 ticks in 48 s. Left for another system: `-fshort-wchar`, a `_WIN64` define,
   Microsoft's own C library names (`fopen_s`, `sscanf_s`, `_spawnv`, `<io.h>`, `<process.h>`), and
   paths with backslashes given to `fopen` directly.
3. **The platform table on SDL** (window, input, sound, timers, files, threads), first
   on Windows next to the real one, compared with `check_screens.py` and the menu checks.
   What is missing is the list in `src/portable/windows_not_provided.cpp`, 66 functions:
   - **window and messages** (about 30): one window, its class and procedure, a message queue per
     thread, cursor and `MessageBox`: on SDL's window and events;
   - **GDI** (about 30, mostly in `graphics/text_surface.cpp`, `ui/ui_text_draws.cpp`,
     `ui/ui_edit_text.cpp`, `ui/credits_*.cpp`): the game's texts are drawn with Windows' fonts,
     so it needs a font renderer and a font; the same pixels as Windows are not to be expected
     there, everything else can stay identical;
   - a few others: `mciSendString` (videos), UUID texts, starting a browser.

   DirectDraw is ours already (`host/display.cpp`; its way to the screen is Windows'). **DirectSound
   too: `host/sound_mixer.cpp`** (2026-12-25), without any Windows function; on Windows it plays
   through `host/sound_output.cpp` and only with `S3RE_OWN_SOUND=1` (`S3RE_SOUND_DUMP=file.wav` also
   writes what it plays). The test `OwnDirectSound_MatchesWindows` compares every call's result with
   Windows' DirectSound. DirectInput (the mouse's movement) is still to be done.
4. **macOS:** compiler and packaging; needs a Mac.

Steps 1 to 3 can be done and checked on the Windows machine. For step 2 on another system
without a Mac: WSL (Linux) would do, not installed at the moment.
