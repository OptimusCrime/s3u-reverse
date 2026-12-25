# The game's code without Windows

User decision (2026-12-25): first all Windows-specific code becomes platform-neutral while it is still
built for Windows and compared with the original there; other systems come after that. The layer below
(window, sound, fonts: `src/platform`) is a piece of work of its own (`docs/portable_plan.md`). This plan is
about the game itself, `src/s3re` without `host/`, `test/` and `tooling/`.

**Measured by `python tools/windows_names.py`** (`--groups`, `--imports`, `--files [folder]`;
`--check` is part of `inventory.py check`: only the files in its list `LEFT` may still use them).
`python tools/windows_code.py` counts the headers and the calls (the progress page). Test code and the 32-bit
halves (`#ifndef _WIN64`) don't count: they are compared with a Windows program.

**State: level 1 (batches 1 to 5) is done.** `game/`, `watcom/`, `thirdparty/` (but the crash report) and `msvc6/`
(but `host_crt_*.cpp`, `system_c.cpp`) name nothing of Windows. Next: level 2.

## Where it started (2026-12-25, 1168 files)

| | files | uses |
|---|---|---|
| include a Windows or compiler header | 277 | |
| ... of these: use no name from it | 136 | |
| Windows type names, constants, direct calls | 221 | 2030 |
| lines with an import (`g_importX`) | | 631 (156 functions) |

By subject (uses): rectangles and points 817 (`RECT` alone 780), windows and input 319 (`HWND`), plain types
(`LONG`, `DWORD`) 239, exceptions 154, texts and languages 101 (the C runtime only), drawing 62, COM and
DirectInput 58, files 54, threads and locks 47, registry 44, memory 39, the rest 96.
The import types in `game/globals.h` are neutral already (`void*`, `std::uint32_t`), and DirectDraw,
DirectSound and DirectPlay have declarations of our own.

## Design

**`src/s3re/system/`: the game's own declarations**, one small header per subject, in namespace `s3re`.
They have the layout Windows has, because the original's records contain them and the original hands them
to Windows. Names say what a thing is, and never equal a Windows name: test code includes `<windows.h>`
too, and its macros would replace them. For the same reason our own classes have no methods called
`PostMessage`, `SendMessage`, `DispatchMessage` or `SetPort` any more (`QueueMessage`, ...).

| Header | Contents |
|---|---|
| `geometry.h` | `PixelRect`, `PixelPoint`, `PixelSize`; `IsEmpty`, `PointInside`, `Intersect` |
| `handles.h` | `WindowHandle`, `DeviceContext`, `RegistryKeyHandle`, ...: pointers to types only declared |
| `files.h`, `memory.h`, `clock.h`, `windowing.h`, `registry.h`, `fonts.h`, `version.h`, `cd_audio.h` | the few structures and constants of each subject |
| `exceptions.h` | the record and numbers of the system's exceptions |
| `threads.h`, `environment.h` | `PauseThread`, `RaiseSemaphore`; `LauncherOption`: what the game code called by Windows' name directly |
| `compiler.h` | the compiler's own functions (`_ReturnAddress`, ...): the one place with `<intrin.h>` |

- **Layouts are checked in one file**, `game/framework/windows_layouts.cpp`: `static_assert`s against
  the real headers, in 32 and in 64 bits. The portable program doesn't have that file.
- **Plain types:** `std::uint32_t` for `DWORD`, `std::int32_t` for `LONG`, and so on.
- **Exceptions:** `S3RE_TRY...` and `S3RE_CATCH` stay as they are; their 32-bit half needs the compiler's
  `<excpt.h>`, which only `msvc6/try_finally.h` and `msvc6/catch_match.h` include. A filter answers
  `msvc6::kCaught` or `msvc6::kNotCaught`.
- **Test code** may use Windows: `*_tests.cpp` and test kits include `<windows.h>` themselves, a source file with
  a test section does so under `#if S3RE_WITH_TESTS`. The direct builds, which have no tests, prove
  that the rest doesn't need it.

**Functions (level 2).** The same headers get functions named after what they do, and `system/*.cpp` defines
them with one line each: `std::uint32_t MillisecondsNow() { return g_importGetTickCount.get()(); }`. (`threads.cpp` and
`environment.cpp` call Windows directly: those places did so before, past the import table.)
No interface classes, no function tables: the import table is that already.

| Build | what the import holds |
|---|---|
| injected (32-bit, with S3.EXE) | S3.EXE's import slot: tests and emulator see the same call as the original's |
| direct (`s3re.exe`, 32 and 64 bits) | the Windows function (`host/game_imports.cpp`) |
| portable | `src/portable`'s function |

Later, when nothing is compared by import any more, a definition in `system/*.cpp` can call the C++ library
or `src/platform` directly, and `src/portable/windows.h` shrinks function by function until it is gone.

Where a value is only arithmetic (`Intersect`), the direct builds compute it; the injected build
calls the original's import, because the emulator compares the calls. `SystemGeometry_MatchesWindows`
compares the two.

## What stays by nature

- `test/`, `tooling/`, `*_tests.cpp`, `src/launcher`, the DLL's own files (`dllmain`, `hooks`, logs): they exist to
  compare with a Windows program.
- `host/`: Windows' side of the direct build and our stand-ins for DirectX. `display.cpp`, `sound_mixer.cpp` and
  `direct_play.cpp` are in the portable program too: their Windows types go last (batch 9).
- The original's crash report (`thirdparty/exception_report.cpp`): left out of the portable program.
- The 32-bit halves of `msvc6/` (exception frames): the emulator and the tests compare them with S3.EXE's.

## Batches, level 1 (headers and types)

1. `game/ui`: `RECT`, `LONG`, device contexts, fonts.
2. `game/graphics`, `game/sound`.
3. The folders that mostly only include: `game/net`, `game/logic`, `game/ai`, `game/fileformats`, `game/mapgen`,
   `game/settlers`, `game/spells`, `game/world`, `watcom`.
4. `game/framework`: registry, windows, messages, DirectInput, memory.
5. `thirdparty` and `msvc6` without the host C runtime.
6. `msvc6/host_crt_*.cpp`: the C runtime behind the original's functions. It calls Windows directly (texts and
   languages, heap, thread data), so its types go together with its functions in level 2.

## Batches, level 2 (functions; uses in brackets)

7. Small and simple first: time (`GetTickCount`, `timeGetTime`: 45), waiting and events (30), errors and debug output (64).
8. Files and folders (60), modules and libraries (25), registry (10), text formatting (18).
9. Drawing texts (70), windows, messages, cursor (70), then `host/`'s stand-ins and `msvc6/host_crt_*`.

One commit per batch. Checks: the four builds and the portable one, `compare_builds.py` against the build before (a
change of types leaves the machine code alone), emulator specs and in-process tests of what changed,
`simulate.py` on the 64-bit and the portable program. After batches 1, 2 and 4 also the menu and picture checks.
