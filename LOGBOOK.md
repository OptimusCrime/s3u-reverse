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
Stage 4), then 64-bit. Whole-game coverage is 92.45%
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

### 2026-12-17 (80): checks passed, progress page, whole-tree typing

- All 14 whole-game checks of the direct build passed on 926b6346
  (`build/allchkm.sh`); session 79's three commits are pushed.
- The computer player's agents: slot 8 (`Run`), `AI_RunMilitary`, the expand
  agent's `MakeBuildOrders` and `BLACK_BOARD_NOTE::ReportToRequester` return
  nothing (no caller in S3.EXE reads EAX). Slots 3 and 4 keep their result:
  the original's dispatch loop reads AX. `LOCAL_WARE_REQUEST_AGENT::WorkOnNote`
  returns just 100; its test and spec compare AX. Evidence: 24/24 in-process
  tests, the emulator specs with 0 mismatches. No whole-game check yet.

- **Progress page:** "Ordinary C++" on `docs/progress.html` (user request)
  shows how much code still reaches memory by address or calls by table
  slot; `tools/idiomatic.py` measures it. 49.4% of the functions were
  ordinary C++ when stage 4 started, 65.6% now.
- **Whole-tree conversions** (`tools/typing/`, list and leftovers in
  `docs/standalone_plan.md`): useless casts, inferred types, real base
  classes, calls with real signatures, test code out of the direct build.
  Unchecked casts 7,370 -> 5,117, hand-written call types 1,400 -> 288 since
  the start of stage 4.
- **`tools/code_diff.py`** compares the machine code before and after, so
  only functions that really changed need tests. Emulator: 0 mismatches
  (it caught one bug of ours: an overload that called itself, so that is
  a build error now). The five slow specs have no recorded pass.
- Four in-process tests fail in Release only, also before today's work
  (`docs/todo/readability.md`).
- Two pushed commits (1c541865, 6d47439e) don't build as `direct-release`;
  d8ca58d4 fixed it.
- Whole-game checks on 9971b2cf: all 14 pass, and the 11 menu scripts.

**Next time:** (1) the vectors as templates with typed elements; (2) the
calls by table slot, one interface struct per class; (3) the drawer's
surface slots: the results of 4, 5, 6, 11 and 12 look like leftovers (the
base class's Disconnect, SetDisplayMode and PlayVideo ignore them); still
to check are the callers of 3, 7, 8, 9 and 10. `CSurface::RestoreIfLost`
returns a real 0/1. (4) The emulator's slow specs with `--full` (skipped
at the user's request on 2026-12-17).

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

The whole-game checks of these commits passed the next day (session 80).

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
