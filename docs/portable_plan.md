# Towards macOS: the portable layer

Phase 2 of the project. Starts from the 64-bit direct build (`docs/64bit_plan.md`), the only
one that can leave Windows: it uses none of S3.EXE's addresses or code.
**Survey and order: 2026-12-25. Step 1 is done, step 2 half.**

## What is there already

- **One place where the game meets Windows.** Game code calls Windows only through the
  import table (`S3RE_IMPORT`, `host/game_imports.cpp`): 158 functions. A portable
  layer replaces entries of that table; the game code stays.
- **Half of DirectX is ours in 64-bit:** DirectDraw (`host/display.cpp`), DirectPlay
  (`host/direct_play.cpp`, `docs/network_layer.md`; sockets, nearly the same on macOS) and
  the CD audio (`host/cd_audio.h`). DirectInput and DirectSound are still Windows'.
- **clang builds the whole program** (still for Windows): `python tools/build_clang.py`, two
  minutes, `build/x64-clang/bin/s3re.exe`. (`x64_survey.py --clang` only compiles.)
- **Exceptions are standard C++ in the 64-bit build.** `S3RE_TRY` / `S3RE_FINALLY`
  (`msvc6/try_finally.h`) and `S3RE_TRY_CATCH` / `S3RE_CATCH` (`msvc6/catch_match.h`) are
  `__try` in 32-bit, where the tests compare the frames with the original's, and a guard
  object or a `catch` in 64-bit. A throw is a `throw` of the object's own type
  (`msvc6/class_data.cpp`). New code uses these, never `__try` itself.

- **`src/portable/`: our own `windows.h`**, `mmsystem.h`, `dinput.h`, `shellapi.h` (and stubs
  that include the first), only what the game uses. On the include path only where the real
  ones don't exist. `python tools/x64_survey.py --no-windows` compiles with them: 778 of 822
  files; all game code but four files, the rest is host, tooling and C runtime.
  `python tools/portable_headers.py` compares every value and structure with the real ones.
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
   Done: the program runs like this, all traces identical. Left: it still links the whole game
   and calls Windows for files, events and the heap.
3. **The platform table on SDL** (window, input, sound, timers, files, threads), first
   on Windows next to the real one, compared with `check_screens.py` and the menu checks.
4. **macOS:** compiler and packaging; needs a Mac.

Steps 1 to 3 can be done and checked on the Windows machine. For step 2 on another system
without a Mac: WSL (Linux) would do, not installed at the moment.
