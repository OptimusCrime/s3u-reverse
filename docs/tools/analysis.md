# Static analysis: disassembly, inventory, frontier, RTTI, source files

Moved out of `CLAUDE.md` on 2026-11-24.

## Disassembly and helpers

- **The full disassembly** (`dumpbin /disasm:nobytes /out:build\s3.asm
  Settlers3Ultimate\S3.EXE`, run from PowerShell, since Git Bash mangles
  `/options`) is greppable for field offsets, e.g. `2D2DCh` to find all RNG
  state accesses. `python tools/asm_tools.py` queries it: `disasm ADDR`
  (whole functions), `leaves` (small call-free functions not yet verified:
  the next candidates), `eax-use ADDR` (do callers use the return value?),
  `xrefs REGEX` (which functions read/write a field), `callers ADDR`.
- **Picking the next functions:** `python tools/frontier.py` lists READY
  functions (not verified, every direct callee verified/CRT/DebugLog),
  ranked by how many others they unblock, then NEAR (one callee missing)
  and BLOCKERS. Default range `0x4c0000..0x560000` (simulation and logic
  thread); `--range 401000 61e4ef` for all game code. It hides the ~2,000
  static-initializer stubs (`mov ecx, global; call ctor; ret`) and lists
  identified library functions (stl/mfc/watcom/compiler) separately;
  `--library-done` counts those as done (they are not verified). Batches
  pick from READY, preferring simulation functions with callers.
- **False starts** (session 58): `re/false_starts.tsv` lists starts in
  the function lists that are code inside another function (catch
  continuations, epilogues with jump tables, obfuscated junk, e.g.
  `CLogicThread::ExecuteCommands_tail` 0x53b839). `frontier.py` never
  lists them and counts them as done when something jumps there. They
  stay in `re/*_functions.tsv` on purpose: those lists feed the
  emulator's coverage analysis and fingerprints (`changed.py`), so a
  change there would invalidate every recorded pass.
- **Trivial functions count as done, proven by their bytes** (user
  decision 2026-11-09). Some bodies are too short for a Detours hook and
  have nothing to reimplement. `python tools/trivial.py list|apply|check`
  finds them mechanically by decoding S3.EXE's bytes with capstone from
  each start (not the dumpbin listing, which jump tables desync: it once
  read 0x53ba50 `mov eax,[g_app]; ret` as `ret`; `check` also requires
  each note to quote exactly the decoded instructions): the whole body
  (start to next start, then only
  `nop`/`int 3`) is `ret [N]`; or one of `xor eax,eax` / `mov eax,IMM` /
  `or eax,-1` / `xor al,al` / `mov al,IMM` then `ret [N]`; or a forwarder
  `jmp T`, `add|sub ecx,IMM; jmp T`, or the vtordisp thunk
  `sub ecx,[ecx-K]; [add|sub ecx,IMM;] jmp T`, with T a known function
  start. Nothing else (getters, setters, initializer stubs). `apply` sets
  such rows to `identified` (never `verified`; verified/hooked rows are
  left alone) with a note starting "Trivial, proven by its bytes (...)",
  which quotes the instructions (the initializer-table `jmp init` entries
  and the import thunks were hooked and verified later, stubs-s1:
  "too short to hook" isn't a hard limit, docs/reimplementation_notes.md).
  `frontier.py` counts them as done, a
  forwarder only once its target is done (`--no-trivial` turns this off).
  Run `trivial.py check` after regenerating the function list.
  The forwarders that are compiler thunks (675 rows) are no longer
  trivial rows: they are replaced and verified (`tools/thunks.py`,
  docs/reimplementation_notes.md "This-adjusting thunks").
- **Global variables** are recorded in `re/globals.csv`, e.g. the tick
  counter `g_gameTick` at `0x7dfd48`.
- **`DebugLog` (`0x428720`)** is a printf-style call that is just `ret` in the
  release build. Its format strings (German) are useful clues about what
  calling code does.
- **Functions Ghidra missed** can be disassembled by address range with
  `dumpbin /disasm /range:<start>,<end> S3.EXE` (VS `dumpbin.exe` in
  `VC\Tools\MSVC\14.50.35717\bin\Hostx64\x86`). The function end is the next
  start in `re/ghidra_functions.tsv` / `re/extra_functions.tsv`.
- **Branches into a hooked prologue** (wip/drawer-r10): `python
  tools/prologue_branches.py` lists every hooked function (inventory hook
  not `none`) with a direct branch into the instructions its hook
  overwrites (the first 5 bytes rounded up to whole instructions; "inside":
  the Original_ trampoline can't run it, e.g. CGameThread::Main's loop to
  0x5b63d4), or a branch from inside the function to its own start
  ("start": recursion or a loop that reaches our replacement, so an
  in-process test through Original_ runs ours after the first step).
  Findings already handled are listed in its `HANDLED` table with how,
  data that dumpbin decoded as code in `NOT_CODE`; exit code 1 on an
  unhandled one. Run it after hooking a new function; `--all-hooks` shows
  what the not yet hooked functions would add.
- **Very large decompilations** (e.g. `UpdateSettlers`, 340k characters) are
  too big for the context window. Analyze the saved tool output with a
  script (callees, strings, field offsets) instead of reading it whole.
- **Declarations of our replacements by address** (standalone stage 3,
  2026-12-14): `python tools/declare_callees.py --out HEADER --scan
  FILE.cpp` writes a header declaring every function the `S3RE_CALL`
  sites of FILE name (or give addresses; `--name ADDRESS` prints the
  qualified name). It reads each registration's definition, resolves
  aliases and qualified types where the definition sees them,
  forward-declares pointer types and includes the header of a type
  passed by value; it refuses (exit 1) types in anonymous namespaces or
  defined in a `.cpp`: move those to a header first. A wrong declaration
  would fail to link in the direct-call build (`x86-direct`). Each
  generated header says how to regenerate it.
- **Function addresses as data** (standalone stage 3, step 6): `python
  tools/code_addresses.py gen` after adding an `S3RE_CODE(address,
  function)` of a new address writes `game/code_addresses.h`;
  `inventory.py check` fails if it is out of date, and call_lint.py checks
  that the function is the one registered at the address.
- **Our vtables** (standalone stage 3, step 3): `python
  tools/vtable_tables.py gen` (after a change to `game/vtables.h`'s
  `S3RE_VTABLE` lines, re/classes.json or a slot's replacement) writes
  `msvc6/vtable_tables.cpp` and its declarations `msvc6/vtable_callees.h`;
  `check` fails if they are out of date. A slot function the tool can't
  declare stops it (fix the type as for declare_callees.py).
- **The pointers in S3.EXE's data** (standalone stage 3, step 5): `python
  tools/data_pointers.py report` counts the words of .rdata and .data
  that hold pointers by kind and lists the unexplained ones; `gen`
  writes `host/data_pointers.cpp` (the list the host relocates in our
  copies), `check` fails if it is out of date. Rerun `gen` after a change
  to re/globals.csv (types: char/integer arrays are pointer-free),
  re/functions.csv (new function starts) or re/classes.json. Check a
  change with a host run of the direct build (S3.EXE's addresses are
  inaccessible there: a missed pointer faults; docs/standalone_plan.md,
  step 6).

## Function inventory

- `re/ghidra_functions.tsv` lists the 8,863 function starts Ghidra finds.
  It also keeps the 11,817 `Unwind@`/`Catch@` exception-cleanup snippets,
  with kind `funclet`, which are never counted. Regenerate it with
  `tools/import_ghidra_functions.py` from an REA evidence bundle
  (instructions in the script). Together with `re/extra_functions.tsv`, that
  makes 17,181 known functions (9,837 before stubs-r5).
- **Static-initializer stubs** (stubs-r5, 2026-11-26): `python
  tools/static_inits.py scan|list CLASS|missed|apply-starts|gen` reads the
  CRT initializer table `__xc_a..__xc_z` (0x692000..0x695970, run by
  `_initterm` 0x61f075), follows each entry to its initializer, atexit
  registration and destructor stub, and classifies every stub by byte
  pattern (classes in the script's docstring). Ghidra had missed 7,344 of
  these starts (the table entries, the destructor stubs and the bodies of
  the float initializers): they are `manual` rows in
  `re/extra_functions.tsv`, so the old StaticDtorReg_ rows no longer
  swallow the stubs after them. Adding them changed the harness
  fingerprint (every recorded emulator pass had to be rerun).
- `re/functions.csv` holds one row per function we have identified. The
  columns are documented in `tools/inventory.py`. Names use `Class::Method`.
  The `source_file` column is generated (never edited by hand) by `python
  tools/source_files.py apply` from `re/source_files.csv`: the original
  file (`Volker/GodlyEvents.cpp`), `unnamed: A.cpp..B.cpp` between two
  named ranges, or empty for library code and the CRT. `inventory.py
  check` fails when it is out of date: rerun `apply` after `source_files.py
  scan` and after tools that add rows (`rtti.py apply`, `merge_survey.py`).
  The ranges are estimates (`re/source_files.md`, "Limits").
- **Starts that are not functions** (user decision 2026-12-09):
  `re/not_functions.csv` holds the starts in the function lists that are
  code inside another function (catch continuations, `_tail*`
  continuations and epilogues, false starts, the 27
  `ProtectCD_RunEmbeddedCheck_junk_*` targets of the obfuscation's `call
  next`). They have no `functions.csv` row and are not counted
  (`inventory.py stats`, `progress.py`: "not functions: N rows, all dead";
  their bytes count with the parent). Each row keeps the former inventory
  row (name, category, source_file, notes) and the evidence: the parent
  (a verified/replaced `functions.csv` row) with its name, status, hook and
  verified_by, `parent_end` (the next real start after the parent), every
  reference to the address in S3.EXE (`source@function` or `source@funclet
  START`) and the verdict `dead` (inside the parent's range, every
  reference from the parent or a catch funclet, so the bytes never run
  while our hooks are installed). `python tools/not_functions.py --asm
  build/s3.asm --exe Settlers3Ultimate/S3.EXE` re-derives the evidence;
  `--move` moves new dead candidates (status `identified`, hook `none`,
  not trivial, not in its `REAL_FUNCTIONS`) out of `functions.csv` and
  only reports the others; `--sync-parents` refreshes the parent columns
  after a rename or a changed `verified_by` (no disassembly needed).
  `inventory.py check` requires every row to be dead inside a
  verified/replaced parent, the recorded columns to match `functions.csv`
  and the start lists, every known start to be in exactly one of the two
  files, and, when `build/s3.asm` and `S3.EXE` exist, the refs to match a
  fresh derivation. `asm_tools.load_false_starts` (so `frontier.py`)
  treats them like `re/false_starts.tsv`.
- Ghidra names made through REA are lost when the session closes. At the
  start of a session, re-apply them from `python tools/inventory.py names`
  with `set_addresses_names`.
- `python tools/inventory.py check` must pass before committing. It checks
  every hook in `src/` against its inventory row, that the tests named in
  `verified_by` exist, and that `re/whole_game_calls.csv` / `_runs.csv` / `_overrides.csv`
  match the inventory (they store addresses, not names, so a rename needs
  nothing there).

## Original source files

- `S3.EXE` has **no debug symbols** (no debug directory, symbols stripped,
  no `.pdb`/linker `.map`). But it contains 57 unreferenced `__FILE__`
  paths like `E:\Siedler3\Volker\LogicHandleNet.cpp`. The folders are
  the programmers' first names (full names from the game's credits in
  `DATA.DAT`): `Dirk\` (Dirk Ringe: app shell, UI, network, lobby),
  `Volker\` (Volker Wertich: game logic), `Rainer\` (Rainer Foetzki:
  computer players), plus `Credits\`, `DirectX\`, `Win32\`.
- Each `.obj`'s data and code are laid out in the same order, so the
  strings after a path, and the functions using them, give each named
  file a code range. `python tools/source_files.py scan` writes
  `re/source_files.csv`; `which ADDR` names the file of an address;
  `strings [FILTER]` shows a file's strings. Method, limits, link order
  and translations of the German names and messages: `re/source_files.md`.
- Only files with that assert macro left a path. Most of the simulation
  (`0x4c85a0`–`0x509980`, between DrawBuilding.cpp and GameDataSave.cpp)
  is in unnamed files. The German strings are Latin-1.
- Our source tree follows subsystems, not these files (decided
  2026-11-23, `docs/source_layout_plan.md`); the original file of each
  function is the `source_file` column of `re/functions.csv`.

## Class structure (RTTI)

- `python tools/rtti.py scan` reads the MSVC RTTI straight from `S3.EXE` and
  writes three files:
  - `re/classes.json`: classes, bases, vtables, virtual functions, and the
    functions that store each vtable
  - `re/classes.md`: the class hierarchy, for reading
  - `re/extra_functions.tsv`: function starts that the RTTI proves exist but
    Ghidra missed (kind `rtti`). Starts found otherwise are added by hand as
    kind `manual` with their evidence (e.g. 0x582540, a static-initializer
    table entry); a rescan keeps them.
  `python tools/rtti.py apply` adds `classified` rows to `re/functions.csv`
  and never changes existing rows.
- **586 classes:** game 285, Watcom container library 248 (`WC*`), MFC 34,
  C runtime and old iostreams 16, STL 3. The Watcom classes suggest the code
  base started on the Watcom compiler.
- **Game classes** are mostly framework, UI, network and AI: `Win32::*` and
  `DirectX::*` (the app and window framework, `CSiedlerMainWindow`),
  `CScreenElement` and its UI controls, `Menus::*`, `Lobby::*` and
  `LobbyClient::*` (online play), and AI agents (`BLACK_BOARD_AGENT`,
  `T_ECONOMY_AGENT` and others). The core simulation (settlers, buildings,
  map) shows no polymorphic classes, so it's probably plain structs and
  functions that need other ways to map.
- **Ghidra missed 973 functions** that are only reachable through vtables
  (listed in `re/extra_functions.tsv`). Ghidra can't decompile them through
  REA, because REA can't create functions. Disassemble them with
  `inspect_with_objdump` instead.
- **Naming in the inventory:**
  - `Class::vfNN`: virtual function in slot NN; `_subXX` if it sits in the
    vtable of a base subobject at offset XX
  - `_thunk`: a compiler-generated this-adjusting thunk
  - `Class::scalar_deleting_destructor` / `Class::~Class`: deleting destructor
    and the destructor it calls
  - `NoOp_retN`: an empty virtual function shared by many classes through
    linker folding
  When a function's purpose becomes clear, rename it and set it to
  `identified`.
- **Names are ours and can be wrong.** `S3.EXE` has no symbols: only class
  names (RTTI) and source file names come from the binary; every function
  name was given by us from what we understood at the time, and earlier
  analysis can be wrong (e.g. `EvaluateBuildingFootprint` turned out to be
  `PlanSiteLevelling`; `CGameData::GenerateRandomMap` is the random map generator).
  **Whenever a name turns out to be misleading or wrong, rename it** (also
  for verified functions, and for structs, fields and globals): update
  `re/functions.csv` (keep the old name in the notes: "Was X"), the hook and
  code names in `src/` (test names too), `python tools/whole_game.py
  fix-names`, `re/structs.md` / `re/world_layout.md` / `re/globals.csv`
  where relevant, then `python tools/inventory.py check`. If a rename is
  large or collides with work in progress, add it to `TODO.md` instead of
  skipping it. Prefer the original's real names where the binary gives
  them (RTTI class names such as `CGameData`, German log strings).
- Constructors are named `Class::Class` (variants by suffix: `_copy`,
  `_id`, `_<what>`; Watcom instantiations get the address when one class
  has several, `WCBareVectorBase_int::WCBareVectorBase_int_4377a0`).
  `classes.json` lists the functions that store each vtable
  (constructors, destructors, or code that inlined them); every writer
  that is a constructor or destructor of its own is named (b2-part5).
