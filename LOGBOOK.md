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

**Stage 3: the direct build uses no S3.EXE address any more
(2026-12-15).** 0x400000..0x7ed000 is inaccessible while the game runs;
replay, savegame, random map and menus are identical to the original
(`docs/standalone_plan.md`, stage 3 steps 6 to 12). Variables, tables, texts, class data and imports
are all our own; only the numbers of the tables come from the user's
game, through `s3re_data.dat`.

**Stage 4 (idiomatic C++) is under way:** 91 classes have real methods
(`world->TileSlope(x, y)`, `tools/class_methods.py`); the lobby and menu
dialogs, the lobby protocol and the threads are typed objects. **Next:**
the remaining raw offsets in the UI controls' constructors and lists, the
Watcom containers, the computer player's helpers (`docs/standalone_plan.md`,
Stage 4), then 64-bit; but first the whole-game checks and the push (end of
session 79). Whole-game coverage is 92.45%
(round done 2026-12-14; what is left is mostly dead in practice).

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
data made inaccessible replay, savegame and
random map are identical to the original. Details of what is left:
`docs/todo/known-differences.md`. **User decisions 2026-12-12** (`docs/standalone_plan.md`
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

### 2026-12-16 (79): typed calls, and four bugs our own conversion made

Stage 4 went on: calls that described a function with a hand-written type
(`S3RE_CALL_AS`) went from 1,053 to about 530, shared helpers replaced many
copies (`watcom/error_hook.h`, `msvc6/throw.h`, `msvc6/format.h`,
`framework/waitable_bag.h`, `watcom/isv_slist.h`, `ai/ai_map_access.h`), and
the private `WideString` structs became `msvc6::WString`. A player setup's
byte +0xc is now `is_local` (was `attach_flag`): probably "this computer's
player", since only it sends its setup and records typed keys.

Bugs the conversion introduced. Already pushed: drawing an animated button's
image had `GetSequenceFrame` write 20 bytes into a 4-byte local. Found by the
tests before a push:
- the menu cursor: the original negates a copy, ours negated the object;
- `SendGameStatusToLobby`: a wrapper that looked up the player's setup was
  unpacked as if it passed its argument on;
- `note + 8` on a pointer that had become typed (now `note->id`);
- `CMainMenu::OnOptionButton`: `GetByte189` was declared to return 32 bits,
  so `!= 0` looked at more than the byte. The getters of single bytes
  (`GetMemberByte68/189`, `Menu_FtpByte8C`, `CSoundData_IsEnabled`,
  `String_EqualsText`) now return a byte.

Then: the registry key class takes strings and pointers instead of numbers
(a duplicate key struct in `console_patch_keys.cpp` is gone), about 470
calls through helpers (`Call`, `CallOn<k>`, `CallThread<k>`...) became typed
calls or methods, and destructors of 25 classes return nothing. A test that
records the object of a function that ignores it (TileDistance,
Dialog_GraphicsData) compares noise: use a stub that doesn't record it.

Then about 750 functions that returned only what happened to be in EAX, and
whose result no caller reads, became `void`. In-process tests hand such a
function over with `test::AnyFunction` (it returns 0 for a void function);
the emulator doesn't compare EAX for them. The conversion script removed two
real effects, both put back before any commit: `return ++view->unmatched;`,
and the call through a table in `CPlayerProtocol::ReceivedCloseConnection`
(the connection would not have heard that the other side closed).
`tools/lost_side_effects.py <old commit>` now compares the calls and
assignments of every function made void with the old body.
Whole virtual slots went too: the lobby session's message handlers and every
thread class's `OnStart`/`OnExit` (`CThread::Execute` ignores both).
Our naked forwarders are declared `void X();` whatever they return, so they
are excluded from the emulator rule.

**Next time:** (1) the whole-game checks have not run on the last three
commits: refreeze `build/x86-directm` from the direct build, run
`build/allchkm.sh` alone (about 1 h 45 min, takes the screen), then push.
The push also brings the fix for the animated button. (2) The other virtual
slots: the drawer's surface slots, the AI agents' `Run`
(`docs/todo/readability.md`). (3) The emulator's slow specs with `--full`.

### 2026-12-15 (78): methods and objects, and an endless recursion

- 73 classes with methods: the network session, locks, events, handles,
  threads, constructors and destructors, the UI controls
  (`ui/controls_layout.h`) and the lobby manager
  (`ui/lobby_manager_layout.h`). Raw `Field<>` accesses of typed objects
  became members, with the offsets taken from the compiler.
- **Found by the whole-game checks, not by the emulator:** two functions
  that call their base class's version called themselves after the
  conversion (CFileMapping::Close, COffscreenSurface::RestoreIfLost): a
  stack overflow at the start of the game. The emulator ran the original's
  bytes for such a call. It now reports calls to itself; all 16,620 specs
  ran with that check (quick mode, 0 mismatches; 9 hit the time budget).
- A check run that is stopped can leave `lobbyserver.exe` behind, which
  locks its log; `tools/leftover_processes.py` lists it now.

Later batches (2026-12-15/16), each with the emulator run on the changed
functions: one layout for each lobby dialog and the lobby protocol's
objects; the threads as a class hierarchy (`CWaitable` .. `CGameThread` ..);
the five large menu dialogs as structs, with 15 local views removed; 61
integer fields turned into typed pointers; one `menus::CNetThread` for nine
local copies (+0xd0 is the game's name, not the player's); the large
dialogs' constructors write named members. The whole-game checks passed up
to `e1c015ff` (pushed); the later batches still need them.

After that (2026-12-16): the controls and dialogs are a class hierarchy with
a real `CScreenElement` base (`Element()`); virtual calls go through
`game/ui/element_virtuals.h`; one UI message type, `ui::Message`
(`ui_message_views.h` is gone); callbacks are `ui::CFunctor` objects; the
scroll bar, spin control, progress bar and lists have real sub-objects.

- **A bug this introduced, found by the checks:** `CMessageBox`'s
  constructor passed its buttons instead of their elements to `AddChild`
  (a crash after the lobby log on). `ElementOf(void*)` in
  `screen_element_layout.h`, a plain cast, accepted any typed pointer; it
  is now `AsElement`, so such a call doesn't compile.
- **The emulator doesn't cover the constructors:** they have in-process
  tests only, so `run.py --changed` says nothing about them. Run
  `s3re_launcher --test` with a UI filter for every UI batch.

### 2026-12-15 (77): no image range

- **The direct build runs without S3.EXE's addresses** (stage 3 step 6,
  `docs/standalone_plan.md`): about 1,100 function addresses used as data
  became `S3RE_CODE` (`game/call.h`, `tools/code_addresses.py`), tests are
  left out of that build (`S3RE_WITH_TESTS`), the host puts the image in a
  block anywhere and keeps the function list as a table instead of writing
  jumps. Direct build vs original: REPLAY OK (3,000 ticks), SAVE CHECK
  OK, RANDOM MAP CHECK OK, MENU CHECK PASS (4 scripts).
- **The injected build is the same machine code** but for four functions
  (`run.py --changed`: 4 of 16,620 specs, all pass).
- Found on the way: the span tables g_shadeSpans / g_maskedSpans were
  missing from the relocated pointers (typed as integers); MSVC casts the
  address instead of the value of a constexpr variable bound to a
  reference template parameter (`S3RE_CODE_PARAM`).
- The direct build is one program, `s3re.exe` (step 7); a LAN game on the
  direct build is identical to the original's.
- **Real variables (step 8, done):** 316 `S3RE_GLOBAL`s have storage of their
  own in the direct build, with red zones. Five declarations were too
  small for the original's object (g_syncChecksums, g_cdAudio, g_cout,
  g_cerr, g_protectCdImage). Constants stay in the copies: the serial
  check reads past the end of its table, like the original.
- Eight names are parts of a larger variable (`S3RE_GLOBAL_PART`); they
  had separate storage in 61fa4f21 (wrong, fixed after it), overlaps no
  longer compile. `AiVector` starts at the vector's allocator word now.
- The direct build no longer constructs the 3,493 static objects nothing
  uses (`tools/unused_statics.py`): 182 C++ initializers instead of 3,675.
- Our copy of .data ends at its last constant: no variable is left in it.
- **Windows functions (step 9):** the 157 import slots are variables filled
  with s3re.exe's own imports (`S3RE_IMPORT`); S3.EXE's import table is
  not resolved any more. `check_lobby.py --host`.
- **Texts, tables, class data, data file (steps 10 to 12):** both copies of
  S3.EXE's data sections are gone (`S3RE_TEXT`, `S3RE_CONSTANT`,
  `tools/game_texts.py`, `tools/class_data.py`, `s3re_data.dat`).
- **First lobby runs of s3re.exe:** 13 calls skipped our tooling's wrappers
  (no `--lobby-server`: the game tried its default lobby server); fixed
  with `S3RE_CALL_TOOLED`, checked by `call_lint.py`. Lobby features, patch
  download, lobby game, faults and focus loss: identical to the original.
- `check_spells.py` / `check_save_during_run.py --host`; both identical
  to the original on the direct build.
- Full `--test` (Debug): 2282/2282, on the build before the LAN tooling
  and launcher edits and before step 8.
- The LAN tooling read the menu data's one-byte busy flag as four bytes
  (the guest could wait forever on uninitialized padding); original-mode
  tooling version 37.
- Builds compile in parallel (`/MP`): 12+ minutes -> about 70 s.
- Check scripts: `--build x86-direct/Release` takes the original's side
  from the normal build; `check_menus.py` / `check_scripted.py --host`.

### 2026-12-14 (76): coverage round

- **Whole-game coverage round** (user's decision, time-boxed to one
  evening, target 93-94%): 91.34% -> **92.45%** of all code (+82
  functions, about 25 KB). Analysis first: of the 1,056 tests-only
  functions, 190 (51.7 KB) are called directly by code that runs and 615
  (42.8 KB) are reached through tables, but much of that is dead in
  practice: libpng's gamma/background/shift transforms (PaintLib never
  asks for them), the 22 CLMMessageHandler base handlers (CLobbySession
  overrides every id that reaches them), container error paths. Three
  agents in worktrees (cov-errors, cov-net, cov-lobby; merged and
  recorded from build/coverage-logs/round with tools/record_log.py):
  - error paths: new `--fault` kinds seh-timer, dd-display-mode,
    dd-pixel-format, dd-overlay-caps, co-create-guid, heap-alloc[:BYTES],
    box-no, registry-copy, dd-restore; `check_scripted.py
    --registry-setup` (tools/registry_copy.py: a copy of the game's
    registry key in HKCU, presets patches, gdi-mouse-off, no-alpha);
    input-script action `msg`. Checks: registry-detach, no-alpha,
    fault-seh-timer (appends to Settlers3Ultimate\errorlog.txt as any
    crash does), fault-dd-display-mode, fault-co-create-guid,
    overlay-mouse, fault-heap-alloc, window-messages, fault-dd-restore.
  - net and menus: the game's own -record/-play event file
    (scripted:evt-record/evt-play), `--lan-team-switch`,
    `--lan-open-slot`, `check_multiplayer.py --host-ticks N
    --compare-guests` (lan:host-leaves-540: the guest compared exactly
    over 540 ticks including the host's leave; timing-dependent, a rerun
    could fail; the round-1 team-switch run is recorded host side only),
    menu script `cancels`, input action `open-save-list`
    (scripted:save-list: CDrawer::PanelCaption).
  - lobby: server test commands spam/sync/syncbot/kickbot/addbot/kickme/
    joinextra, logon-plan close-index, scripts coverage2.txt and
    holdback.txt (ThrowSyncError, CSyncError, HoldBackMessagesFrom).
  - Left, needs new tooling: a DirectPlay-lobby launch (EnterSession,
    ReadConnectionSettings), the desync dump (writes to d:\), the
    campaign-end dialog, priest value bars, mouse mode 1 handlers,
    CheckLobbyConnections (a lobby game with a player dropping).
  - Tooling version 36 (both branches had bumped).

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
