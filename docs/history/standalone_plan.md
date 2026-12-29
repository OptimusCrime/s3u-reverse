# Plan: a standalone executable (Phase 1b)

Started 2026-12-11 (session 73), after 100% of the game's functions were
verified (16,779; the other 418 are C runtime functions with status
`platform`) and whole-game coverage reached 91.3%.

## Goal and rules

- `s3re.exe` starts and runs the game **without executing a single
  instruction of S3.EXE**. The user's own S3.EXE (checked by SHA-256)
  is only read as data: its tables, texts, vtables and the initial
  contents of its globals are Blue Byte's like the code, so they are
  never committed or compiled into our files (ground rule; user request
  2026-12-08, `docs/known_differences.md`).
- The injected build (`s3re_launcher` + `s3re.dll` inside the original)
  stays: it is how we compare against the original (tests, emulator,
  replays). Both builds compile the same game code.
- Evidence for the standalone build: the recorded games, savegames and
  random maps replay with the same determinism trace as the original
  (`check_replay.py` and friends get a `--standalone` side).

## Where we are (measured)

`python tools/standalone_deps.py --folder --top 40` disassembles the
Release `s3re.dll` and lists every address inside S3.EXE's image that our
code uses. On 2026-12-11, game code (not tests, tooling, hooks, or the
table-driven compiler stubs) referred to:

| target | distinct | uses |
|---|---:|---:|
| original functions (all hooked: the call lands in our code) | 3,891 | 45,118 |
| addresses inside original functions | 780 | 1,930 |
| vtables | 475 | 1,693 |
| constant tables (`.rdata`) | 518 | 2,968 |
| globals (`.data`) | 2,536 | 9,286 |
| import slots | 130 | 839 |

The most used are `__CxxThrowException_8`, operator new/delete, DebugLog,
the `std::string` members, `CLock`, `ThrowOutOfMemory`, `sprintf`. Of
the 418 `platform` CRT functions, 88 are called directly by game code
(heap, `_beginthreadex`, `_findfirst`, the statically linked iostream,
SEH unwinding, `_mkdir`, `_spawnl`, ...); more are reached through them.

So the game code is ours, but it is woven into S3.EXE's address space:
it calls functions by their original address (the hook sends the call to
our code), reads data at fixed addresses (`GameGlobal`), builds objects
with the original's vtables (whose slots point at original addresses),
and relies on the original's statically linked C runtime.

## The stages

### Stage 1: an image host (no original code runs)

Our executable provides the address space S3.EXE's code expects, filled
by us:

1. **Reserve 0x400000..0x7ED000.** By the time `main` runs, Windows has
   put heaps and stacks there, so the range must belong to our own
   image: `s3re.exe` is linked `/BASE:0x100000 /FIXED` with a 7 MB
   uninitialized section that covers 0x400000..0x7ed000 (tried
   2026-12-11: works every time; with the base at 0x400000 the linker
   puts `.text` first, where S3.EXE's code goes; at 0x300000 the Debug
   C runtime's 1.2 MB of code pushed the section past 0x400000).
2. **Copy S3.EXE's data** (`.rdata` 0x655000, `.data` 0x692000 with its
   zero-filled tail, `.rsrc`) from the user's file into place. Every
   `GameGlobal`, vtable and pointer table then works unchanged.
3. **Fill the code range** 0x401000..0x6547f6 with `int 3`, then write a
   `jmp` to our replacement at every hooked function (the hook table
   already maps each address to our function; naked and tiny functions
   too). Calls by original address, vtable slots and function-pointer
   tables land in our code; anything we missed stops at an `int 3` with
   its address, which names the function.
4. **Resolve S3.EXE's imports** into its import address table (KERNEL32,
   USER32, GDI32, ADVAPI32, ole32, SHELL32, RPCRT4, and GOG's
   `_INMM.dll`, loaded from the user's install for now).
5. **The C runtime:** our own startup instead of 0x621bc6 (heap, TLS,
   command line, the initializer tables `_initterm` walks: they hold the
   addresses of our replaced static initializers, then WinMain with our
   module's handle), and our implementations of the `platform` functions
   the game reaches (on top of today's CRT: malloc/free, threads, file
   search, iostream, unwinding). Their exact behaviour where it matters
   is listed in `re/crt_dependencies.md`.
6. **Resources:** S3.EXE's `.rsrc` (icon, cursors, dialogs) are loaded
   from the user's S3.EXE as a data module where the code passes its
   instance handle.

Result: the game runs from `s3re.exe`, 32-bit, fixed addresses, every
instruction ours. Check: the replays and the determinism traces against
the original.

**State (2026-12-11):** `s3re_launcher --host` starts
`build/x86/bin/<config>/s3re_host.exe` (src/host/host_main.cpp; base
0x100000, the compatibility layer `DWM8And16BitMitigation` through
`__COMPAT_LAYER`); s3re.dll's host mode (src/s3re/host/) fills the code
section with `int 3`, writes 16,781 jumps, runs `_FPinit`, the C and C++
initializers and WinMain, and logs any `int 3` reached ("host: S3.EXE code
reached at ..." in s3re.log, then the process ends with code 0xC3). The
first run reached `iostream::InitCout` 0x61ca14 in the C++ initializers.

**2026-12-11, evening: the first standalone game.** With the host's C
runtime (iostream, heap/stdio/time/files/locale/threads, float
internals and the exception runtime: 167 host versions with differential
tests, msvc6/host_crt_*.cpp) and four host fixes (registry
virtualization like S3.EXE's: the host is linked /MANIFESTUAC:NO;
DirectInputCreateA gets the host's own module; dinput.lib's mouse data
format, which lives in S3.EXE's code section, survives the int 3 fill;
the bare `ret` 0x61e6e2 the C runtime registers with atexit),
`check_replay.py --recording recordings/fullgame-20261124-0055-seed10779.s3rec
--ticks 1000 --against-original --host` says REPLAY OK: the game ran
1,000 ticks of a recorded game with none of S3.EXE's code, trace
identical to the original's. The same evening, also identical to the original:
`check_replay.py --recording recordings/vulcan8-seed555-ai.s3rec --ticks
3000 --host` (eight computer players), `check_save.py "slot 1.sav"
--ticks 1000 --host` and `check_random_map.py --maps 384,0 --ticks 1000
--host` (all with `--against-original`). The menus (`--menu-script menus`, all 24 steps) and a single-player
game started from them (`--menu-script single-player`, 500 ticks) run in
the Release host, which also replays identically. `s3re_host.exe` started
by hand (no launcher) finds the game folder (`S3RE_GAME_DIR` or the
configured one), sets the launcher's environment (image path,
compatibility layer) and starts itself again there. A LAN game of two host instances (`check_multiplayer.py --build Release
--standalone --ticks 800`): host and guest traces identical on all 800
ticks.

**2026-12-12: a lobby game in the host.** `check_multiplayer.py --lobby
--standalone --against-original --build Release` (our Go lobby server, two
host instances, 1,500 ticks): host = guest, and ours = the original's
traces on every tick. That run also made the data file in
`%LOCALAPPDATA%\s3re\` (host: import run; guest: loaded it).

### The host's C runtime

The `platform` functions the game reaches (88 called directly by our
code, about 47 more through S3.EXE's data: iostream vtables, `_purecall`,
the exception classes, the float conversion pointers; lists from
`tools/standalone_deps.py --tsv` and a scan of `.rdata`/`.data`) get host
versions:

- registered with `S3RE_HOST_CRT(address, name, function)`
  (`host/host_mode.h`), installed only in host mode; the injected build
  keeps running the original, so these rows stay `platform` (their notes
  say where the host version is);
- same calling convention, return values, output buffers and MSVC 6
  struct layouts as the original (`struct tm`, `_finddata_t` with 32-bit
  times, `FILE` for the string streams of sprintf/sscanf, the per-thread
  data `_getptd` returns, the iostream classes), built on today's C
  runtime and Win32 without the original C runtime's state (its heap,
  TLS slot, file handle table and locale tables are never set up);
- families whose objects never leave the host versions (heap blocks,
  `FILE*` of fopen, file descriptors of the iostream `filebuf`) may use
  today's objects inside;
- checked in the injected build: `S3RE_TEST` cases call the original at
  its address (not hooked there) and the host version with the same
  inputs and compare (plus a deliberately wrong version that must be
  caught); pure computations also get emulator specs;
- files: `src/s3re/msvc6/host_crt_<family>.cpp`.

### Stage 2: the data file

The one-time import step of the user request: check the SHA-256 of
S3.EXE, write the needed sections to a data file next to `s3re.exe`
(or in the user's profile), and load that instead of S3.EXE. Small
once stage 1 works.

**Done (2026-12-11):** `s3re_image.dat` (format:
`src/s3re/host/image_data.h`); since 2026-12-12 in
`%LOCALAPPDATA%\s3re\` (user decision), or `S3RE_IMAGE_DATA` if set, or
next to `s3re_host.exe` if a file is already there (development builds);
written under a temporary name and renamed, since instances share it. When it is missing or made from
another build, the host reads S3.EXE (SHA-256 checked) and s3re.dll
writes the file before it fills the code with int 3: the headers, every
section but `.text` (trailing zeros left out), the two pieces of
dinput.lib data inside `.text`, and the code checksum the game computes at
start (`ChecksumBlock` over `.text` with seed 0, which our
`Win32_ChecksumBlock` returns from the file afterwards:
`pristine::StoredChecksum`). 1.39 MB, none of S3.EXE's code. Every later
start maps only the file. Both the import run and a run from the file
replay `fullgame-20261124-0055-seed10779.s3rec` identical to the original
(1,000 ticks), with the same version checksum (3c44fe57,3d439f21). Left:
the host still needs the game folder (GFX, SND, maps and GOG's
`_INMM.dll`), as every later stage will.

### Stage 3: delinking (needed for Phase 2)

Remove the fixed addresses one kind at a time, each with a lint in
`standalone_deps.py` counting what is left:

1. **Calls:** every call by original address becomes a direct call of
   our function (3,891 functions). Mechanical, by folder, in parallel
   rounds; behaviour cannot change (the call lands in the same code).
   **How (2026-12-12):** `S3RE_CALL(address, ourFunction)` /
   `S3RE_CALL_AS(address, ourFunction, FnType)` (`game/call.h`). The
   injected build still calls the address (unchanged machine code, so
   the callee stubs of the in-process tests and the emulator's probes,
   both keyed by address, keep working); the CMake preset `x86-direct`
   (`S3RE_DIRECT_CALLS`, build `build/x86-direct`, check scripts take
   `--build x86-direct/Release`) calls our functions directly.
   `tools/call_lint.py` (in `inventory.py check`) checks each pair
   against the registrations (`--who ADDRESS` names the function,
   `--left` counts what is left); `standalone_deps.py --build
   x86-direct/Release` measures. Callees are declared in the calling
   file when no header has them (a wrong declaration fails to link).
   Pilot: mapgen, economy, world, operator new/delete and DebugLog; the
   direct build replays `fullgame-20261124-0055-seed10779` in the host
   identical to the original (1,000 ticks). Round d (2026-12-12, five
   agents by folder): 8,736 sites in all; game code's references to
   original functions in the direct build 3,761 distinct / 26,650 uses
   (from 3,986 / 45,761); the direct build replays the full-game
   recording and loads `slot 1.sav` in the host identical to the
   original. Round e (2026-12-14, three agents): 9,229 sites, 9 calls by
   address left (each with a reason); game code 3,755 / 25,234; the
   direct build again REPLAY OK and SAVE CHECK OK in the host.
   Leftovers: `docs/known_differences.md`.
2. **Compiler stubs:** the table-driven static initializers, atexit
   registrations, thunks and deleting destructors become ordinary C++
   (static objects, virtual functions); they exist only because the
   original's compiler made them.
   **How (2026-12-14), first part: name the callees.** The stubs keep
   their shape (their globals still live at S3.EXE's addresses until step
   4, so "static objects" has to wait for it), but every code address
   they pass on becomes `CallAddress(S3RE_CALL(address, ourFunction))`:
   the generators (`tools/static_inits.py gen`, `tools/thunks.py gen`)
   name the callees, the declarations come from generated headers
   (`msvc6/static_stub_decls.h`; `msvc6/thunk_callees.h` and
   `msvc6/deleting_destructor_callees.h` by the new
   `tools/declare_callees.py`, which finds each replacement's definition
   and writes an exact declaration, forward-declaring pointer types and
   refusing types it can't see; hand-written:
   `msvc6/static_stub_callees.h`). The host runs the C++ initializer
   table as our functions (`ForEachCppInitializer`, generated
   `msvc6/static_init_table.cpp`; test StaticInitTable_MatchesImage). The
   UI message views passed by value moved to
   `game/ui/ui_message.h` for this. Left: the import thunks (jumps
   through S3.EXE's import table: step 4), the small C initializer and
   terminator tables (C runtime functions the host skips but reads from
   S3.EXE's data), and turning the stubs into real static objects and
   virtual destructors (after steps 3 and 4).
3. **Vtables:** our own vtable objects (475) with our functions in the
   original's slot order, then real C++ classes where that is practical.
   **Mechanical part done (2026-12-14):** `tools/vtable_tables.py gen`
   writes `msvc6/vtable_tables.cpp`, a copy of each of the 586 RTTI
   vtables `game/vtables.h` names (3,300 slots; [0] the original's RTTI
   locator, still S3.EXE's data, for dynamic_cast/typeid), each slot
   `S3RE_CALL(original, ours)`, declarations by declare_callees.py in
   `msvc6/vtable_callees.h` (1,376 functions; for it, five types and two
   functions left their anonymous namespaces). `vtables.h` declares those
   constants with `S3RE_VTABLE(kName, address)`: the original address in
   the injected build, our table in the direct build (constant-initialized,
   not constexpr: copies of them are `const`). Test
   VtableTables_MatchImage: every table equals the image word for word.
   The determinism trace and world dumps record the world's own vtable
   pointer as the original's (`OriginalVtableOf`; same hashes, no trace
   version change). Found on the way: calls of DebugLog's folded `ret` as
   an empty destructor sent our DebugLog a garbage format in the direct
   build (fast-fail 0xC0000409 loading `slot 1.sav`):
   `S3RE_CALL_FOLDED_RET` leaves them out there. Direct build, game code:
   vtable references 483 (1,787 uses) -> 70 (202), the rest virtual-base
   tables and exception data (steps 4-5). Left: real C++ classes (class
   by class, where it makes the code clearer).
4. **Globals:** our own variables (2,536), initialized from the data file
   where the original had initial values.
   **First part done (2026-12-14):** in the direct build every address
   inside S3.EXE's .data that our code names (`GameGlobal`, and the
   generated static-initializer stubs' operands through `S3RE_DATA`)
   means the same offset in `g_ourData`, our copy of the whole section
   (`host/our_data.cpp`). s3re.dll fills it from the image data first
   thing at startup in the host, so every variable starts with the
   original's initial value; the injected build keeps the original
   addresses (`OurDataAddress` is the identity there; `GameGlobal::
   original()` is the S3.EXE address for layout checks). One copy of the
   whole section keeps overlapping declarations and offsets inside
   objects consistent. Texts, constant tables and RTTI type descriptors
   that live in .data stay at the original's address (step 5); they
   are constant, so the original copy is still right for them. Evidence:
   direct build in the host REPLAY OK (3,000 ticks) and SAVE CHECK OK.
   Left: pointers in S3.EXE's initial data that point at variables
   (none hit by the replays so far; a check that poisons the original
   copies of the moved variables would find readers of the old ones), a
   measure in `standalone_deps.py` that tells texts in .data from
   variables, then real C++ variables instead of offsets into the copy.
5. **Constant tables and texts:** loaded from the data file into memory
   at any address, with the pointers inside them relocated (S3.EXE has
   no relocations: we find them, as for vtables, from the code that
   reads them).
   **First part done (2026-12-14):** the direct build copies .rdata too
   (`g_ourRdata`, import slots included as the host resolved and patched
   them) and maps every address our code names there: constant tables
   (`GameGlobal`), texts (`GameText`), the GUIDs, the three naked import
   thunks (`S3RE_IMPORT_SLOT`); DebugLog takes formats in our copies.
   Evidence: direct build in the host REPLAY OK, SAVE CHECK OK, RANDOM
   MAP CHECK OK. Left (part 2): the pointers stored inside the copies
   still hold S3.EXE's addresses (string tables, RTTI locators and
   descriptors, throw infos, vbtables, function-pointer tables), so the
   original image stays mapped. Measured 2026-12-14 in .rdata/.data:
   about 25,000 pointer-like words, most into code (compiler EH tables:
   dead now that no original function runs, and the initializer table).
   **Second part done (2026-12-14), the relocation:**
   `tools/data_pointers.py` decides which words of S3.EXE's .rdata and
   .data hold pointers: fields of the compiler's structures (vtables,
   RTTI locators/hierarchies/base classes, every type descriptor, the
   exception tables: function infos, unwind and try maps, handlers,
   throw infos, catchable type arrays and types) and words whose value
   starts something known (a function of re/functions.csv, a global of
   re/globals.csv, a string), never inside pointer-free data (char,
   integer and float arrays of re/globals.csv, texts) or a text run, nor
   in the import directory. 15,102 words (report: `python
   tools/data_pointers.py report`); generated into
   `host/data_pointers.cpp`. In the direct build the host
   (`host/data_relocation.cpp`, after its jumps are written) rewrites
   them in our copies: data addresses to our copy, code addresses to the
   target of the host's jump there (our function; 13 starts the
   breakpoint handler dispatches keep S3.EXE's address); our vtable
   copies' RTTI locators and the mouse data format kept in the code
   section (its GUID pointers) too. The class-data constants of
   game/vtables.h (vbtables, throw infos, type descriptors) point at
   our copies (`S3RE_DATA_CONSTANT`). Left out on purpose: about 12,000
   words pointing into the middle of functions (the exception tables'
   catch blocks and funclets, dead because no original function runs).
   **The check:** `S3RE_HOST_GUARD_DATA=1` makes S3.EXE's own .rdata and
   .data inaccessible after the relocation, so any read of the
   original's data faults (and the host logs the address and the
   s3re.dll return addresses). It found four leftovers (the vtables.h
   constants, two hand-written initializer guards, catchable types of
   pointer types, the mouse data format). With it on: REPLAY OK (3,000
   ticks), SAVE CHECK OK, RANDOM MAP CHECK OK. This also covers step 4's
   stale readers of moved variables.
6. **No image range (done 2026-12-15).** The direct build uses no address
   of S3.EXE at all:
   - **Function addresses as data** (callbacks, cleanup stacks, function
     tables, template arguments) are `S3RE_CODE(address, ourFunction)`
     (`game/call.h`): the address in the injected build, in the direct
     build the variable `s3re_code_<address>` that the function's
     registration defines (declared in the generated
     `game/code_addresses.h`, `tools/code_addresses.py`). `Original_*` is
     our replacement there. Game code of the direct build names no
     original function any more (3,755 distinct before).
   - **Tests stay out of the direct build** (`S3RE_WITH_TESTS`): they need
     the originals.
   - **The image is a block of memory anywhere:** the host reads the data
     file (`s3re_image.dat`) into it and passes its address to s3re.dll
     (`S3RE_HOST_BLOCK`, `host/our_data.h` ImageBase). s3re.dll copies
     .data, .rdata and dinput.lib's mouse format (in .text,
     `g_ourCodeData`) to its own arrays and closes the block but for the
     PE headers, which `GetModuleHandleA(NULL)` returns.
   - **No jumps:** the host's jump table is the list that resolves the
     function pointers in S3.EXE's data (`CodeTarget`).
   - **The check is always on:** 0x400000..0x7ed000 stays reserved and
     inaccessible, so a stray read or call of an original address faults;
     a call ends the process and s3re.log names the function ("host:
     S3.EXE code address called: ..."). `S3RE_HOST_GUARD_DATA` is gone.
     It found the sprite blitters' span tables (typed as integers in
     re/globals.csv, so data_pointers.py had skipped them).
   Evidence, direct build against the original: REPLAY OK (3,000 ticks),
   SAVE CHECK OK, RANDOM MAP CHECK OK, MENU CHECK PASS (menus, cancels,
   campaign, tutorial), and a LAN game (1,000 ticks: host = guest =
   original).

7. **One program (done 2026-12-15).** The direct build is `s3re.exe`:
   everything that is s3re.dll otherwise, with the host's main linked in
   (`src/s3re/CMakeLists.txt`). Whoever starts it (`s3re_launcher --host`,
   or s3re.exe itself when started by hand) creates it suspended and
   reserves S3.EXE's range in it before Windows puts a heap there
   (`host/reserve_range.h`; s3re_host.log says "address range is
   reserved, nothing in it"). Replay (3,000 ticks), savegame: identical
   to the original. The injected build keeps s3re_host.exe + s3re.dll.

8. **Real variables (done 2026-12-15).** 316 of the game's variables are
   declared `S3RE_GLOBAL(g_x, 0x..., type)` in `game/globals.h`. In the
   injected build that is the GameGlobal it was; in the direct build each
   is a variable of ours with its own storage, defined in the generated
   `host/game_variables.cpp` (`tools/game_variables.py gen`; `inventory.py
   check` notices when it is out of date) and filled with the original's
   initial value at startup. `VariableAddress` maps an original address
   to it, for the relocation and the generated stubs.
   - No variable is left in the copies: our copy of .data ends at the
     last constant (0x7a7870, `kDataBytes`), the section's zero-filled
     rest is not copied, and an address there that no variable covers
     stays in the closed range (a fault, not a silent read). Still places
     in the copies: constants and constant tables (on purpose: the game's
     data, and the original reads past the end of some, e.g. the serial
     check's 0x655554); the import slots went with step 9.
   - A type smaller than the real object would now overwrite a
     neighbour. Each variable is followed by a red zone, checked when the
     game ends: s3re.log says "N variables checked, 0 written past their
     end", or VARIABLE TOO SMALL. The old places are filled with 0xDD.
     **A big block write can jump the red zone before the crash**, and a
     run that ends early proves nothing: read the check's verdict too.
   - Sizes corrected this way: g_syncChecksums (0x280 -> 0x1000 bytes:
     CGameData's constructor clears the whole block, which zeroed g_app),
     g_cdAudio, g_cout, g_cerr, g_protectCdImage.
   - **Parts of another variable** (8) are declared `S3RE_GLOBAL_PART` and
     share its storage. Commit 61fa4f21 gave them their own, which was
     wrong: the stonecutter slopes kept zeros for two rows, and the CD
     state written through g_config was not seen through g_cdTriedFirst
     and its neighbours. No check had caught it. Now the generated file
     has a static_assert per variable (no overlap with the next declared
     object; parts inside their whole).
   - **Unused static objects (done 2026-12-15).** 3,493 of the 3,637
     objects with a static initializer (header constants repeated per
     source file: strings, ratios) have no user; `tools/unused_statics.py`
     finds them in S3.EXE's bytes (doubt keeps an object, except the
     matches listed there as checked by hand) and writes
     `re/unused_statics.txt`. The direct build leaves their initializers
     out (`S3RE_VISIT_UNUSED` in static_init_table.cpp): 182 run instead
     of 3,675. Their stub functions are still linked in, through the
     function table.
   - Identical to the original on s3re.exe (2026-12-15, all on the final
     state of this step): replay (3,000 ticks), the 8-player computer game
     (vulcan8, 6,000 ticks), savegame, random map (1,000 each), Roman
     spells, saving during a run, all 11 menu scripts, a LAN game (600).

9. **Windows functions as our own imports (2026-12-15).** The 157
   functions the game calls through S3.EXE's import table are declared
   `S3RE_IMPORT(g_importX, 0x..., type)`: a GameGlobal in the injected
   build, in the direct build a variable filled at startup with the
   function s3re.exe itself imports (`host/game_imports.cpp`, generated
   by `tools/game_variables.py gen` from the names). They stay variables
   because the host (GetModuleHandleA, ...) and the tooling (faults, FTP
   redirect, registry guard) put their own functions there.
   mciSendCommandA is our CD player (`host/cd_audio.cpp`); GOG's
   `_INMM.dll` (S3RE_GOG_INMM=1) only works in s3re_host.exe now. The
   other 62 slots belong to the C runtime we replaced. s3re.exe no longer
   resolves S3.EXE's import table, and the old slots are filled with 0xDD.

   First lobby, fault and focus-loss runs of s3re.exe (2026-12-15), all
   identical to the original. The lobby runs failed at first: 13 calls
   named the plain function where our tooling wraps it
   (S3RE_HOOK_ALWAYS), so `--lobby-server` did nothing in the direct
   build. Such calls are `S3RE_CALL_TOOLED(address, wrapper, type)`
   (`game/call.h`) now, and `call_lint.py` refuses the plain form.

10. **Texts and constant tables of our own (2026-12-15).** The 1,771
   texts are in our source: `S3RE_TEXT(kName, 0x..., "the text")`
   (`game/texts.h`; `tools/game_texts.py check` compares each with S3.EXE,
   part of `inventory.py check`). Three stay out of the source and are read
   from the game (`S3RE_TEXT_FROM_GAME`: the patch server's address and
   logon). The 206 constant tables are `S3RE_CONSTANT(g_x, 0x..., type)`:
   storage of our own, **filled from the user's game at startup** (user
   decision: the game's numbers stay out of the repo), in
   `host/game_constants.cpp` (generated). Each has a margin with the
   original's neighbouring bytes, because the original reads some tables
   outside their bounds (`g_chartGoods` from index 1, libpng's gamma shift
   9 of 8, the serial check). Overlapping tables don't compile unless one
   is declared a part of the other.
11. **No copy of S3.EXE's sections (2026-12-15).** The RTTI, virtual-base
   tables and throw infos are generated like the vtables
   (`tools/class_data.py` -> `msvc6/class_data.cpp`, 2,934 structures).
   Strings that only tables point to (map lists, error names, day names)
   get storage when the host relocates the tables' pointers
   (`host/data_relocation.cpp`). `g_ourData` and `g_ourRdata` are gone: an
   address nothing of ours covers now faults in the reserved range.
12. **A data file of our own (2026-12-15).** s3re.exe writes and reads
   `s3re_data.dat` (same folder and layout as `s3re_image.dat`, which
   s3re_host.exe keeps using): the PE headers and only the ranges our
   variables, tables and strings are filled from (`UsedRanges`,
   `host/our_data.h`). A stamp over those ranges makes a file from another
   version of our program be made again. After startup only the headers
   stay in memory (the game uses them as its module handle).

What is left of stage 3: 64-bit. Phase 2 (a portable layer
instead of DirectX, macOS) starts from there.

### Stage 4: idiomatic C++ (user decision, 2026-12-14)

The user wants every address-shaped access gone eventually: the game
written as ordinary C++, calling functions on objects and their
instances. Stage 3 removes the dependence on S3.EXE's memory but keeps
the injected-era style (counted 2026-12-14 in game code, tests and
generated files left out: about 14,700 `S3RE_CALL` sites, 10,600
`reinterpret_cast`, 700 `GameGlobal`, 400 hand-written vtable slot
calls, 220 `CallThis`; 69 `virtual` declarations). Stage 4 replaces it,
class by class:
- real class declarations with `virtual` methods instead of our vtable
  tables; calls `obj->Method()` instead of slot or address calls;
- members instead of offsets and casts; typed pointers instead of
  `uint32_t` addresses (also needed for 64-bit);
- globals and constant tables as typed C++ variables instead of offsets
  into the copied sections;
- `S3RE_CALL` sites become plain calls once the injected build is no
  longer needed for a class.

**Methods (started 2026-12-15).** `tools/class_methods.py` gives a class
methods generated from our replacements: `world->TileSlope(x, y)` instead
of `S3RE_CALL(kTileSlope, CGameData_TileSlope)(world, nullptr, x, y)`. The
function's address is written once, in the generated header, so this works
in both builds and the tests still see the call at the original address.
Done for the world, the map effect table, `GameSettings`, `CMapFile` and
its stream, the menus' shared data, `CDrawer`, `CLogicThread`, `String` and
`WString` (about 1,160 calls), then `GameConfig`, the players' setups, map
effects, the net thread, the lobby session, the computer player's lists
and trees, some controls and `PtrVector` (about 220 calls), then surfaces,
screen elements, graphics data and the lobby classes, then the computer
player, DirectPlay, DirectDraw, DirectSound, the registry, sound data, the
menus' thread and the lobby client (73 classes with the UI controls and the lobby manager). Functions that take a
value in EDX get no method (`class_methods.py skipped` lists them). How to check such a conversion: the
compiled code hardly changes (50 of 16,620 functions here), and
`tools/emutest/run.py --changed` finds and runs exactly those.

A call site that named the function with its own function type (S3RE_CALL_AS,
the CallThis/Call0 helpers) may declare another return type than the
function has: a `bool` or signed one, or the whole EAX of a function that
returns a byte. Turning such a call into a method call changes what is
compared (`GetError() >= 0` became always true); the site keeps its type
with a cast, or stays a call by address when the method returns less.

**Measuring it (2026-12-17).** `python tools/idiomatic.py` counts, per area,
the functions that are ordinary C++ and what is left in the others:
unchecked casts, calls by table slot, functions with an untyped object,
calls with a hand-written type (`--files`, `--list PATH`, `--history`).
"Ordinary C++" on `docs/progress.html` shows it, with a point per commit.
Virtual functions stay: the goal is real ones instead of tables. Don't
swap one spelling for another to please the number (a `static_cast` from
`void*` is as unchecked as a `reinterpret_cast`): type the object.

**Checking a typing-only change (2026-12-17).** Such a change should leave
the machine code alone, and that can be shown instead of tested:
`python tools/code_diff.py save` before the edits (direct-release build),
`python tools/code_diff.py` after them lists the functions that compile
differently, `--tests` prints the in-process tests of their files. Only
those need tests and emulator runs. 834 collapsed casts in 215 files: 2 of
38,738 functions differed.

**Whole-tree conversions (2026-12-17).** The scripts were in `tools/typing/` (deleted 2026-12-28, in git before)
(its README lists them). Done: 834 casts that did nothing, about 850
declarations typed by following values through the program, real base
classes for 24 structs (`CSurface : CSimpleSurface`, `NetSession :
CGameNetSession`, ...) and for the Watcom vectors (`VectorBase :
PtrVector`), 393 calls with the function's own signature. What is left
resists for these reasons:
- values held as numbers on purpose: element addresses, list links,
  `base + offset`;
- about 260 calls whose hand-written type has another number of arguments or
  returns a value the function doesn't (look at each);
- functions also used through hand-written function types (deleting
  destructors, static strings, Watcom tables).

**Vectors and virtual calls (2026-12-17).** `watcom::ValueVector<T>` is a
Watcom vector that knows its elements' class. A virtual call goes through a
*view*: a struct of pure virtual functions in the order of the vtable, which
our struct returns from `Virtual()` (`surface->Virtual().RestoreIfLost()`);
the struct itself keeps its vtable pointer as a field. Views derive from each
other like the classes do: `framework/virtuals.h`,
`AgentVirtuals` (ai_layout.h), `ListVirtuals`, `SkipListVirtuals`,
`BmpVirtuals`... An object we only delete: `framework::DestructorOf(object)`.
Calls by table slot went from 377 places to 13 (COM calls, the message
handler's table of slots, run-time library code).

**Inferred types need reading.** `tools/typing/infer2.py` picks a class from
how a value is used, so it also gives one to a leftover EAX or to a helper
for any type (`NewObject`). Read its picks before building; generic helpers
go into its `GENERIC` list.

**Local wrappers hide casts (2026-12-17).** `Call(CallAddress(S3RE_CALL(k, F)),
self, a)` takes numbers, so neither the compiler nor `idiomatic.py` sees
what is converted there. `tools/typing/typecall.py` turns such calls into
calls with F's own type, `tomethod.py` those into `object->Method(a)`, and
`bufobj.py` turns a byte array that only ever holds one class into an object
of that class. The cast count can rise for a moment: the casts were there
before, only hidden. COM objects are structs of virtuals too
(`framework/direct_play.h`); dynamic casts go through
`msvc6::DynamicCast<T>`.

**Functions that return nothing (2026-12-16).** A function whose result is
only what the original left in EAX becomes `void` once no caller reads it.
The compiler finds direct uses, but not those through a hand-written type or
a virtual table. Removing `return f(x);` must keep the call: run
`python tools/lost_side_effects.py <old commit>`.

**Typed `this` (2026-12-15).** A method call needs a typed object, so the
functions themselves take `NetThread* self` instead of `void*` or a number
(about 540 functions so far). Where each file had its own partial view of an
object (17 for the net thread), they are merged into one struct. Traps:

- An overriding function calls its base class's version by the same name.
  With a typed `self`, `self->Close()` is the derived class's own function:
  endless recursion in the game (2026-12-15: CFileMapping::Close,
  COffscreenSurface::RestoreIfLost). Name the base class there:
  `self->CWin32Handle::Close()`. A function that always calls itself is a build
  error now (C4717). The
  emulator used to miss it (the call ran the original's bytes); now a run
  that enters its own original more often than the original does is a
  mismatch.
- `self + 0x54` compiles for a typed pointer too, and then means 0x54
  objects. Look for `+`/`-` on every pointer that gets a type.
- Some member functions get `this` at a second base and subtract the offset.
  Give that base its own struct with one function that goes back to the
  object: the lobby session's message handlers take a `lobby::MessageHandler*`
  (+0x48) and call `self->Session()`.
- A function named after a class may take something else (a player number).
- Tests hand raw addresses and wrong versions with other signatures to the
  functions: `test::AnyPointer`, `test::AnyFunction` (`test/difftest.h`).

Done since: locks, events, threads and their subclasses, surfaces, screen
elements, controls, the network session, the lobby's and the menus' dialogs.
Integer fields that hold an address get their pointer type once the class has
a struct. Also done (2026-12-16): the UI controls' and dialogs' constructors
and lists, the menu thread, DirectPlay sessions, the lobby session and its
protocol, the FTP thread, the waitable bag, and the Watcom vectors and skip
lists (`watcom/skip_list_nodes.h`: nodes as `SkipNode<Pair>`). Next: the
parameters that are still `void*` or numbers although the function only
casts them to one class (the lobby's messages and strings first), then the
rest of the raw accesses (DirectDraw surface interface, duplicate structs
for one class).

Order: after stage 3, because stage 3 keeps every layout byte-identical
and every function 1:1 with the original, which the function-level
evidence (emulator, in-process tests) needs. Stage 4 ends that, so it
rests on the whole-game checks (recordings, savegames, random maps,
lobby games, menu scripts) and a determinism trace that hashes the
simulation's state by meaning, not raw layout (to be written first).
Self-contained classes first (UI controls, file formats, containers),
the world (`CGameData`) last. Raise whole-game coverage before stage 4
starts: afterwards the original can no longer be compared function by
function.

**User decisions 2026-12-19** (after the cast-pattern analysis,
`docs/history/stage4_cast_patterns.md`):
- **Folded functions with several signatures** (the linker merged
  identical code: `NoOp_retN`, `JmpThunk_*`, `AdjustorThunk_*`): one typed
  alias per signature, each mapped to the same original address; in the
  direct build each alias is its own trivial body. No casts at the call
  sites.
- **Casts the original's memory forces** (the MSVC 6 allocator byte from
  a leftover register, return-address/stack slots, Win32 API idioms such
  as `FormatMessage`'s `FORMAT_MESSAGE_ALLOCATE_BUFFER`): one named helper
  per idiom, documented in `docs/reimplementation_notes.md`;
  `tools/idiomatic.py` counts a function whose only issue is such a
  helper in a separate column, "documented exception", shown separately
  on the progress page: neither unfinished work nor ordinary C++.

**User decision 2026-12-21 (virtual classes):** stage 4 goes to **real C++
virtual classes**, option (a): our constructors become real C++
constructors and the compiler makes the vtables, in the original's slot
order; the `self->vtable = vtables::kX` stores and the `Virtual()` views go
away class by class. Known consequences to plan for: MSVC puts a vtable
pointer at +0 of every class with virtual functions, so `CObject` and all
classes derived from it change together; in the injected build the
original's code calls through our vtables, so the RTTI data at vtable[-1]
that its `dynamic_cast` reads must keep working (or the switch happens only
in the direct build). Rejected: (b) storing the original's vtable as a
documented exception. The design (construction, layout, the injected
build keeping the original's vtable word, RTTI, slot order, migration
order) and the pilot: `docs/history/virtual_classes_plan.md`. Counting (user, 2026-12-21): a separate figure, a sub-goal of
stage 4 that leaves the "ordinary C++" percentage alone: classes whose
vtable the compiler makes against those our code still names
(`tools/idiomatic.py --virtual`, "Ordinary C++" tab of `docs/progress.html`).

## Order and checks

Stage 1 first, because it gives a running standalone game early and
every later stage keeps it running (each stage's evidence: the replays
from `s3re.exe` identical to the original's traces). Stage 3's steps can
overlap; calls and compiler stubs first, since vtables and globals are
easier once no original address is called.

## 64-bit (user wish, 2026-12-11)

The user wants the whole code converted to 64-bit (easier to ship; macOS
has no 32-bit programs at all since 10.15, Linux distributions are
dropping 32-bit). Plan: stay 32-bit through stage 3, because every check
against the original (injected DLL, emulator, replays) needs our code in
a 32-bit process; make "builds and replays identical as 64-bit" the last
step of stage 3, once no original address, vtable or S3.EXE data is
used. The work then: pointers stored in game structs (layout.h, world and
savegame layouts are 32-bit and byte-compatible with the original) become
32-bit indices or handles, pointer/int casts, the host-only 32-bit
assembly goes, and the x87 code (CLAUDE.md "Floating point") runs as SSE2
doubles (same results at 53-bit precision; the traces confirm it).

## Decisions (user, 2026-12-12)

The plan's earlier open questions were settled by doing: stage 1 kept
32-bit fixed addresses, and stage 2 reads a data file instead of S3.EXE.
Decided on 2026-12-12:

- **`_INMM.dll`:** replace it now, in stage 3: plain `winmm` calls plus
  our own CD-music playback, so the standalone build needs nothing from
  the install but data files (GFX, SND, MUSIC, maps). Its behaviour (the
  MCI commands the game sends, the tracks it plays) must be checked
  against the original with GOG's DLL.
  **Done 2026-12-12:** the host resolves seven of the eight `_INMM.dll`
  imports to winmm and `mciSendCommandA` to our cdaudio device
  (`src/host/cd_audio.cpp`: `MUSIC\TrackNN.ogg` decoded by stb_vorbis,
  `cmake/StbVorbis.cmake`, played through waveOut). Device id 257 as
  GOG's (the game reads the id's low byte as the notify flags, see the
  file), and GOG's notification rules (a stop sends "successful", a new
  play or close drops a pending one silently). Evidence:
  `s3re_cdaudio_probe gog|ours <game folder>` prints the same results,
  modes and notifications for both; a menu-started game in the host sends
  the same MCI commands with GOG's DLL and ours (`mci:` lines in
  `s3re_host.log`), the second track starting 156.4 s / 156.6 s after the
  first. `S3RE_GOG_INMM=1` makes the host load GOG's DLL instead (for
  such comparisons).
- **Order:** first a lobby game in the host (`check_multiplayer.py
  --lobby --standalone`), then stage 3 in parallel agent rounds by
  folder, calls and compiler stubs first.
- **Vtables (stage 3 step 3):** mechanical first, our own vtable tables
  in the original's slot order; real C++ classes later, class by class,
  where they make the code clearer.
- **`s3re_image.dat`:** in the user profile (`%LOCALAPPDATA%\s3re\`,
  the matching folder on macOS later), so any install location works;
  next to the exe stays as a fallback for development.
