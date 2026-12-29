# 64-bit build: plan and rules

Goal: `s3re.exe` as a 64-bit Windows program that behaves exactly like the 32-bit
one, checked by the same whole-game checks against the original. It is the last
step before the portable layer and macOS (which has no 32-bit programs).

Only the direct build becomes 64-bit. The injected build (s3re.dll in S3.EXE), the
emulator specs and the in-process tests stay 32-bit: they need the original's code.
They keep testing the same source files, so **the 32-bit builds must not change**.

Build: `cmake --preset x64`, `cmake --build --preset x64-release` ->
`build/x64/bin/Release/s3re.exe`. Quick check without a build (about a minute, all
files; a filter makes it seconds): `python tools/x64_survey.py [filter] [--jobs N]`,
full list in `build/x64-survey.txt`.

## Stages

1. **Compiles.** Start (2026-12-24): after the layout checks and test headers were
   made 32-bit only, 673 of 815 files. Done the same day.
2. **Runs with low addresses.** The program is linked `/LARGEADDRESSAWARE:NO`: every
   address is below 2 GB, so a pointer still kept in 32 bits somewhere works. This
   separates layout errors (sizes, offsets) from cut pointers. Done when the replays,
   savegames, random maps and menus are identical to the original. Reached
   2026-12-24: the replay with computer players (6000 ticks), savegames, a random map,
   the Roman spells, the menus, focus loss and the CD and sound faults. The LAN,
   lobby and timer checks followed once we had our own DirectPlay (below).
3. **Runs with high addresses** (`S3RE_HIGH_ADDRESSES`): the default base and heap are
   above 4 GB, so every pointer kept in 32 bits faults. Same checks again.
   Reached 2026-12-24 with the same nine checks.
4. **No packed pointers.** Structs that are only in memory lose `#pragma pack(1)` where
   that misaligns pointers; only structs in files and on the network keep it.
   Done 2026-12-24: the original was compiled with natural alignment itself, so of about
   19,000 class layouts only about 50 need the packing in 32-bit (files, network messages, the
   world, the AI's agents and notes, a few others); it stays around those and is gone
   everywhere else, in both builds.

## What differs, and the rule for each

| 32-bit habit | Rule |
|---|---|
| A layout check (`static_assert(sizeof(X) == 0x18)`) of a struct with pointers | `sizeof(void*) != 4 \|\| ...`; one of a struct that goes into a file, a network message or the determinism trace must hold in 64-bit too: then the struct needs fixed-size fields, never the check loosened |
| A pointer or handle in a `std::uint32_t` / `std::int32_t` | its real pointer type; if it is a number *or* a pointer (window LONG, message parameter), `std::uintptr_t` |
| `static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p))` | silent in every warning level: `python tools/x64_cuts.py [filter]` lists them (a number, not an address: `x64-ok` in a comment). Differences of two pointers are fine |
| A dictionary whose key or value is a pointer or handle | the pair *and* the key variable passed by address are pointer-sized (`g_cdAudioWindowKey`) |
| A global declared as bytes that holds an object with pointers | `msvc6::ObjectBytes<Type>` |
| `reinterpret_cast<std::uint32_t*>(x)` on something holding pointers | the real type |
| A literal byte count for an object with pointers (`OperatorNew(0x58)`, `kNodeBytes = 0x10`, `memset(p, 0, 0x1c)`, `n * 4`) | `sizeof(Type)`, equal to the literal in 32-bit |
| An offset into such an object (`RawAt<T>(p, 0x14)`) | the member |
| A structure or index computed by the original from the pointer size (`>> 2`, `/ 4`) | `sizeof(T)` / pointer difference |
| One comparison or getter for several classes, because the original's linker folded equal code (`WCValOrderedVector` elements compared by the dword at +4) | the comparison on the element's own field: "+4" is the field after the vtable pointer in one class and a pointer in another |
| A pointer kept in a number, or passed through a 32-bit parameter | `python tools/x64_cuts.py --types [filter]` finds every narrowing cast of an address-sized value by its type (clang; 2.5 minutes for all files) |
| Assembler (`__asm`, naked) | plain C++ for the 64-bit build; the 32-bit version stays for the tests where it models registers |
| An unsigned 32-bit offset that stands for a negative number, added to a pointer (`p + (row - 1) * pitch`): it wraps in 32-bit, points 4 GB away in 64-bit | signed (`std::ptrdiff_t`) before it meets the pointer; `python tools/x64_offsets.py [filter]` lists the candidates |
| Our own copy of a Windows struct | check it against `<windows.h>` in `game/framework/windows_layouts.cpp`. Most are naturally aligned; the MCI ones are packed |
| A second description of the same object in another file | use the first one: the copy keeps the 32-bit offsets, or is packed differently (the AI's vectors: 28 bytes in one file, 32 in another); at least assert that the two agree |
| An unsigned number used as an array index that can be -1 (`counts[group]`) | a signed index: unsigned it reads 4 G elements further on |
| `offsetof(OurStruct, member)` mixed with an offset written down from the original (`Value(0xb0)`) | the original's offset of the member as a literal; ours moves with the pointers before it |
| `long`, `LONG` for pointers in Windows calls | the `Ptr` functions (`SetWindowLongPtr`), `UINT_PTR`, `LPARAM` |
| Data from S3.EXE (tables, variables) | 32-bit words in the data file; widened to our types at start (host/) |
| SEH frames, throw infos, MSVC 6 class data | real C++ `throw` / `catch` on the real classes |
| x87 code | SSE2 doubles; the same results at 53 bits (`docs/reimplementation_notes.md`) |

A 64-bit difference in the source is `#if S3RE_64BIT()` (`src/common/word_size.h`; `_WIN64` exists only
on Windows) only where the two builds must really differ; prefer one spelling that is right in both (`sizeof`, real types).

## What 64-bit Windows does not have (checked 2026-12-24)

- **DirectPlay.** `dplayx.dll` and `dpwsockx.dll` exist only in `SysWOW64`, and the
  class is registered only for 32-bit programs. Without it the game starts no network
  thread and does not open the lobby. The 64-bit build has its own
  (`host/direct_play.cpp`, `docs/network_layer.md`); `S3RE_OWN_NETWORK=1` uses it in the
  32-bit direct build too.
- **ProtectCD.** `ProtectCD_RunEmbeddedCheck` (0x5b2f70) loads a 32-bit DLL embedded in
  S3.EXE. In a 64-bit program the load fails and the check answers "failed", as the
  original does when it cannot load it. It stays that way: never bypassed.
- **Indeo 5** (`ir50_32.dll`) is a 32-bit codec: the 64-bit build plays the films with our own
  decoder and player (`src/s3re/host/films`, `re/film_format.md`; `python tools/check_films.py`).
- **DirectDraw's 16-bit screen modes.** 64-bit `ddraw.dll` lists none and
  `SetDisplayMode(..., 16)` fails (a 32-bit program gets 24 of them, emulated by a
  compatibility layer that has no effect in 64-bit). The game draws in 16 bits only,
  so the 64-bit build has its own DirectDraw objects (`host/display.cpp`): 16-bit
  surfaces in memory, shown in the desktop's colour depth. `S3RE_OWN_DISPLAY=1` uses
  them in the 32-bit direct build too, to compare with the real DirectDraw.
- **The registry as 32-bit programs see it** (`WOW6432Node`, and the per-user copy
  Windows keeps for programs that may not write the machine's keys). The game's
  settings are there; `host/registry_view.cpp` does the same for the 64-bit build,
  also below `HKEY_CLASSES_ROOT`. (Before that was included, a 64-bit run could not
  open the key of the serial's seed, took the serial for invalid as the original
  would, and stored an empty one in the user's copy. So: new 64-bit code that has not
  finished a run yet is started with `--registry-guard`.)
- DirectSound, DirectInput, WinINet and winmm exist in 64-bit.

## Checks

- A second compiler: `python tools/x64_survey.py --clang [filter]` (syntax only, list in
  `build/clang-survey.txt`); it sees what MSVC accepts silently, and is the first step
  of `docs/portable_plan.md`.
- 32-bit unchanged: keep a direct build from before the batch and run
  `python tools/compare_builds.py <before> <after>`: no function differs, or each
  difference is read and the function's emulator spec and in-process tests pass.
  Data that moved shows up as a different constant; that is no difference.
- Progress: `python tools/x64_survey.py --record` after each merge, and the dates of passed
  whole-game checks by hand in `docs/x64_progress.json`; shown on the 64-bit tab of
  `docs/progress.html` (`python tools/progress.py`).
- 64-bit: the survey for the files touched, later the whole-game checks with
  `--build x64/Release`.
- **What is on the screen:** `python tools/check_screens.py --host --build x64/Release
  [--script tools/input_scripts/panels.txt --ticks 480]`: the other checks compare the
  simulation, or the menus before a game, and miss an error in the game's own picture.
- `python tools/runtime_check.py` (after both direct builds; a console program, no
  game window): exceptions, a thread's error handling, RTTI, number formatting and PNG
  decoding print the same from the 32-bit and the 64-bit objects. Its 64-bit heap is
  above 4 GB, so a cut pointer in that code faults.
- `python tools/x64_try.py <seconds> <launcher options>`: one bounded start of the
  64-bit game (takes the game lock, refuses registry writes, stops at a crash), then
  the end of the log with the functions' names in the call stacks. The registry guard
  makes the game end with an error at exit, when it saves its settings.
- `S3RE_GUARD_HEAP=1` (64-bit only): every heap block ends at a page nobody may touch
  and freed pages are never used again, so an overrun or a use after free faults at the
  instruction that does it. New blocks are filled with 0xcd. (`x64_try.py` with
  `S3RE_TRY_WRITES=1` lets the settings be saved, so that the exit handlers run too.)
- `python tools/struct_layouts.py BEFORE AFTER [--x64] [--injected]`: every class whose
  layout differs between two source trees, from the compiler's own listing. After a change
  to a header with structs: 32-bit must show no difference.
- `python tools/x64_sizes.py`: blocks still allocated with the original's literal size.
- Per batch both injected builds (debug, release) still compile.
