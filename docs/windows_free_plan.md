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

**Functions (level 2, done 2026-12-25).** The same headers declare every function the game takes from the
system, named after what it does (`Milliseconds`, `NewSignal`, `DrawTextInside`), with the parameters the original
passes. `system/*.cpp` defines each with one line, a call through the original's import table (`game/globals.h`):
in the injected build the emulator and the tests see the same call as the original's, in the direct builds the table
holds Windows' functions (`host/game_imports.cpp`). `system/c_library.*` and `system/languages.*` are what our C runtime
needs beyond that. No interface classes, no function tables.

**Our own system (level 3).** The portable program answers these functions itself: `src/portable/system/<subject>.cpp`
defines the functions of `src/s3re/system/<subject>.h` with the C++ library and `src/platform/platform.h`, in place of
`src/s3re/system/<subject>.cpp` and the import table. When every subject has moved, `src/portable/windows.h`, the
other stand-ins for Windows' headers and `windows_*.cpp` are gone, and nothing in that program has a Windows name.
The Windows program (`x64-release`) stays as it is, to compare with.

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

## Level 3: subjects

| Part | Subjects | Comes from |
|---|---|---|
| A | `threads`, `clock`, `files`, `memory`, `program`, `environment`, `c_library` | `windows_objects.cpp`, `windows_files.cpp`, `windows_system.cpp`, `windows_not_provided.cpp`, `system_c.cpp`, `libraries.cpp` |
| B | `drawing`, `windowing`, the mouse and scripts | `windows_drawing.cpp`, `windows_window.cpp`, `direct_input.cpp`, `input_inject.cpp` |
| C | `registry`, `languages`, `media`; `host/`'s stand-ins for DirectX, CD music, the import table | `windows_registry.cpp`, `windows_text.cpp`, `src/host/cd_audio.*`, `host/direct_play.cpp`, `host/display.cpp`, `host/game_imports.cpp` |

**Part A is done (2026-12-25):** `system/{threads,clock,files,memory,program,environment,c_library}.cpp`, `libraries.cpp`
(the other half of `program.h`: DirectX by name, S3.EXE as the game's own module), `text_format.cpp`, and the shared
headers `objects.h`, `texts.h`, `times.h`, `numbers.h` (error numbers), `start.h` (what `main` tells them). Which imports
the portable program answers itself: `ANSWERED_THERE` in `tools/game_variables.py`. Shims, to go with their users:
`windows_shims.h`, `portable/objects.h`, `mouse_library.cpp`, `system/wait_for_input.cpp`, and `NewComponent`'s way
through the import table. `tools/windows_names.txt` keeps the Windows names our headers no longer declare, for the check.

Rules: behaviour stays exactly as it is (these files were compared with Windows, `docs/portable_plan.md`); the error
numbers of `LastSystemError` stay, because the game reads and logs them. Shared pieces are in
`src/portable/system/objects.h` (objects behind handles) and `texts.h`. The check programs of `src/platform/*_check*` compare our
functions with Windows': they follow the new names.
