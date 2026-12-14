# Logbook

What is in progress and what comes next. Read this at the start of every
session; update it before stopping (see `CLAUDE.md`, "Session routine").

**Keep this file short (under ~400 lines).** It holds only the current
focus, the open questions and the session entries of the last three
sessions. At the end of a session, move older session entries to
`docs/history/logbook-YYYY-MM.md` (newest first, by the month they were
written), and remove "Current focus" text that is done or out of date
(history goes to the archive, facts to `CLAUDE.md`/`docs/`/`re/`, chores
to `docs/todo/`). The archive is for searching, not for reading whole.

## Current focus

**Coverage round (user decision 2026-12-14, before anything else):**
raise the share of all code that is identical in a whole-game check from
91.3% to about 93-94% (`python tools/progress.py`; tests-only functions:
`python tools/whole_game.py summary`), so more code is proven against
the original before stage 3 continues and Stage 4 (idiomatic C++,
`docs/standalone_plan.md`) ends function-level comparison. Time-boxed to
one session (about 3.5 hours, 2026-12-14 evening). Approach: split the
1,056 tests-only functions into dead (no path from code that runs) and
reachable, then checks (fault injection, scripts, savegames, recordings)
for the reachable ones, largest first. After the round: stage 3 again
(fill the copies from the data file, standalone_deps texts vs variables).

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
data made inaccessible (`S3RE_HOST_GUARD_DATA=1`) replay, savegame and
random map are identical to the original. **Next:** fill the copies
from the data file instead of the mapped image (stage 3's data file),
teach `standalone_deps.py` texts vs variables, then real C++
variables; details in `docs/todo/known-differences.md`. **User decisions 2026-12-12** (`docs/standalone_plan.md`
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

**Standing decisions** (details in `CLAUDE.md` and the archive):
reimplementation coverage may run ahead of verification
(`S3RE_HOOK_UNVERIFIED`, 2026-11-09); new code follows
`docs/coding_style.md`; x87 floating point as `double` in the original's
order (CLAUDE.md "Floating point"); uninitialized stack data may be
replaced by a fixed value under documented conditions, the scene kit
(`test/scene.h`) is the test heap (2026-12-04,
`docs/reimplementation_notes.md`).
Backlog: `TODO.md` and `docs/todo/*.md`.

## Open questions and loose ends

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
- Determinism has only been tested on one 2-player map without input.
  Test other maps, computer opponents, and longer runs.

- `0x51f110(0)` (PrepareDrawData) is called between the world update
  phases when `g_stepCountdown` is 0 (session 50: fills the draw data).
- Where is the `CGameData` object allocated, and how big is it exactly?
- 84 virtual functions are shared by unrelated classes (linker folding); only
  `_purecall`, `DebugLog` and the empty `NoOp_retN` ones are named.
- The exact boundary between game code and the C runtime in `.text` is
  unknown (somewhere around `0x61e4ef`).
- `CThreadData`, `CTrace` and `CTextException` are categorized as game
  classes by default; they might be library code.

## Session log (recent sessions; older ones in docs/history/)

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
