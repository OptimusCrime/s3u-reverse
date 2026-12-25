# Towards macOS: the portable layer

Phase 2 of the project. Starts from the 64-bit direct build (`docs/64bit_plan.md`), the only
one that can leave Windows: it uses none of S3.EXE's addresses or code.
**Not started; this is the survey of 2026-12-25 and the proposed order.**

## What is there already

- **One place where the game meets Windows.** Game code calls Windows only through the
  import table (`S3RE_IMPORT`, `host/game_imports.cpp`): 158 functions. A portable
  layer replaces entries of that table; the game code stays.
- **Half of DirectX is ours in 64-bit:** DirectDraw (`host/display.cpp`), DirectPlay
  (`host/direct_play.cpp`, `docs/network_layer.md`; sockets, nearly the same on macOS) and
  the CD audio (`host/cd_audio.h`). DirectInput and DirectSound are still Windows'.
- **clang takes the source.** `python tools/x64_survey.py --clang` compiles every file with
  Visual Studio's clang (still for Windows). First run: 751 of 819 files. What is left is one
  macro, `S3RE_PART_FUNCTION` (134 uses, a Microsoft linker option).

## What macOS does not have (counted without tests and tooling)

| What | Where | Idea |
|---|---|---|
| `__try` / `__except` / `__finally` | 213 files, about 1,190 lines | they repeat the original's unwinding order: `__finally` becomes a guard object, the filters for C++ exceptions a `catch` |
| `<windows.h>` | 273 files, 19 of them in the simulation | the game's own declarations of what it uses; most files need only types |
| exception records, return addresses | 56 files | mostly the original's crash report: leave out |
| `S3RE_PART_FUNCTION` (a constructor without its virtual base) | 60 files | the direct build may not need it: check who calls it with "not most derived" |
| `wchar_t` of 2 bytes, `L""` | 60 files | `-fshort-wchar` or `char16_t` |
| Microsoft's RTTI structures | `msvc6/class_data.cpp` | only names are used there: `typeid` |
| `long` of 4 bytes | 22 files | `std::int32_t` |

## Order

1. **clang builds the Windows program too**, with the same whole-game checks. Finds what only
   the Microsoft compiler accepts, one compiler at a time.
2. **The simulation alone** (world, map, economy, buildings, settlers, pathing, spells, ai, logic,
   file formats) as a library without `<windows.h>`: a console program loads a recording and
   writes the determinism trace. The trace must equal the original's; that check runs on any system.
3. **The platform table on SDL** (window, input, sound, timers, files, threads), first
   on Windows next to the real one, compared with `check_screens.py` and the menu checks.
4. **macOS:** compiler and packaging; needs a Mac.

Steps 1 to 3 can be done and checked on the Windows machine. For step 2 on another system
without a Mac: WSL (Linux) would do, not installed at the moment.
