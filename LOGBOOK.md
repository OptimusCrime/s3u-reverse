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

**Stage 4 (idiomatic C++) is under way:** 81.90% of the functions are
ordinary C++ (`tools/idiomatic.py`, `docs/progress.html`). Vectors know their
elements' class, virtual calls go through interfaces, classes have real
methods. Batches run as subagents by `docs/tools/stage4_batches.md`.
**Next:** see the last session entry; 64-bit after this stage (user, 2026-12-17). Whole-game
coverage is 92.45% (round done 2026-12-14; what is left is mostly dead in
practice).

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

### 2026-12-19 (83): stage 4 batches by subagents

Lobby/multiplayer checks for 115b5bbe passed first thing. Then batches, one
subagent at a time (user: "keep going with stage 4 batches").

| Commit | Batch | Measure after |
|---|---|---|
| bcf93f36 | menu thread's element handlers `ElementThis<menus::CDrawThread>*` (own `ElementPlace` specialisation: element at +0x150), `CScreen_OnMessage` typed, `Crt_sprintf`/`sscanf`/`OperatorDelete` real signatures (44 declarations), `CRequestType::packet` a `std::uint8_t*`; generated CDrawThread methods passed `this` instead of the element (unused). 916/916 tests, emulator 0 mismatches; lobby, lobby game and the 11 menu scripts passed | 80.6% |
| 0ecfcd61 | DirectInput typed: `direct_input.h` (DIRECTINPUT_VERSION 0x0300, struct sizes asserted), `CDirectInputDevice : CObject` with `IDirectInputA*`/`IDirectInputDeviceA*`, DI* wrappers with SDK types, folded getter 0x618250 typed per class (`TYPED_GETTERS`: HWND / Win32Handle). Finding: the cooperative level 6 is DISCL_NONEXCLUSIVE\|DISCL_FOREGROUND (old comment said EXCLUSIVE); a first wrong try was caught by ConsoleEnterState_MatchOriginal. Full ctp 1081 run with that 1 failure, after the fix the 14 tests of the touched files pass; emulator 0 mismatches; AI replay (6000 ticks) and the 11 menu scripts (incl. real input) passed | 80.73% |
| fceb5051 | registry keys are `HKEY`s (SDK `HKEY_*` constants, ADVAPI32 imports take `HKEY__*`), `OnMouseData(const DIDEVICEOBJECTDATA*)`, typed getters for CRegistryKey / CInternetHandle / CMemoryBlock. 1447 tests 0 failed; emulator only the 4 slow specs (not counted); 19 of 25 code_diff changes are data-address shifts. `RedirectRegCreateKey` (tooling, `--ftp-dir`) changed register allocation only: tooling version not bumped. Lobby patch and the 11 menu scripts passed | 80.79% |

**Gains per file-by-file batch are down to 0.06-0.2%** (estimate given to the user: ~50 batches to 90%, ~100 to near 100%, realistic ceiling ~95%). User agreed (2026-12-19) to one analysis batch: sort the remaining 2,514 casts by pattern and find mechanical sweeps like `deleting_destructors.py`.

| Commit | Batch | Measure after |
|---|---|---|
| 54dca916 | analysis: `tools/typing/cast_patterns.py`, `docs/todo/stage4_cast_patterns.md` (3009 items in 1994 functions, 1432 functions with exactly one; no second sweep as big as deleting destructors; ranked sweeps; ceiling ~87% mechanical, ~88% with exceptions, 96-98% with real classes and the long tail) | 80.79% |
| 9065ecbd | sweep 1: `tools/typing/forwarders.py`, 52 calls through local forwarding helpers -> `S3RE_CALL`, helpers removed (18 host_crt rewrites held back: the tool lacks a namespace check). 136/135 tests, 6 specs 0 mismatches; AI replay, savegame and random map passed | 80.92% |
| 2903e33c | sweep 2, first pass: 9 hooked functions take their class as self (`CDirectXApplication*`, `CLocalPlayer*`, `CLMGeneric*`, `CGameNetSession*`, `RequestNote*`, ...), `DirectX_GetApplication` called as the argument-less cdecl it is, 4 `As*` helpers gone. Only 3 functions changed machine code (no ECX/EDX zeroing before that call), all with specs: 7 specs 0 mismatches, 51/49 tests. Most of the 73 "one-class" selfs are byte views or folded getters (sweep 4); the rest is listed in the todo | 81.07% |

**User decisions 2026-12-19** (in `docs/standalone_plan.md`, stage 4):
folded functions get one typed alias per signature; casts the original's
memory forces go through one named helper per idiom and count in a
separate "documented exception" column. **Next:** sweep 2 (untyped self
always cast to one class, 75 functions), then 3 (`Address`/`Word`
helpers), 4 (folded aliases), 8 (exception column in idiomatic.py).

| Commit | Batch | Measure after |
|---|---|---|
| 1dbf1136 | sweep 3, first pass: pointer-to-number helpers -> real parameter/result types (`CMapFile_AddChunk(const ChunkHeader*)`, `Lobby_ScaleBy4_44c450 -> RECT*`, ImageDescription copy, DpName `char*`, ...); 19 of 204 items: the family is a long tail, not one root. 345/342 tests, 8 specs 0 mismatches (PrepareDrawData's spec hit its time budget at 527/620 blocks: not counted); AI replay and menus passed, **the lobby feature check failed** (below) | 81.28% |

**Finding: the host's heap was not the original's (fixed in the next
commit).** The lobby feature check failed on 1dbf1136 (twice): the lobby
dialog's private chat slot flags +0x5e7c read 100,0,48 / 95,0,48 instead of
0,0,0, the move mask +0x5e34 3407907 instead of 0, and one run stalled at
the script's invite step. Neither the original's constructor nor ours
writes those fields; the original gets zeros from its C runtime's private
heap (`_heap_init` 0x628496: `HeapCreate(0, 0x1000, 0)` into `_crtheap`
0x7e9740, used by `_heap_alloc`), ours took the blocks from the process
heap shared with our DLL, logging, DirectX and Winsock (the garbage was
ASCII text). Bisected in ../wt-checks (`build/bisect-lobby.sh`): 9065ecbd
passes twice, 2903e33c fails twice, 2903e33c without its DirectX
application part passes; that part changes no behaviour, it only shifted
our process's allocations. Fix: `msvc6/host_crt_heap.cpp` allocates from a
heap of its own made like the original's. With it, on 1dbf1136 + the fix:
all 14 whole-game checks and the 11 menu scripts passed;
HostCrtHeap/CrtHeap tests pass. `HostCrtFiles_MatchOriginal` fails with and
without the fix (one file's times differ by 3600 s: backlog,
`docs/todo/known-differences.md`).

| Commit | Batch | Measure after |
|---|---|---|
| 0a1365f3 | sweep 4, first pass: typed aliases for folded functions (`S3RE_FOLDED` in `game/call.h`: one alias per caller signature for NoOp_retN, JmpThunk_*, AdjustorThunk_*; hook build still calls the original address); GameConfig +0x84 typed as the sound format (1, 2 or 4), not a map-file pointer. 1882/1868 tests, 0 failed; emulator: no covered function changed in the hook build (only the 4 slow specs ran, not counted); 173 functions changed in the direct build. All 14 whole-game checks and 11 menu scripts passed; `saveduring` hung once at startup (our run, right after the CD-music MCI open, launcher timeout) and passed on its rerun (backlog) | 81.44% |
| a14710d1 | rest of sweep 4: `typecall.py` knows `...` (extra arguments one dword each, never an object); `Hooked_DebugLog`, `HostCrt_Fprintf`/`Execl`/`Spawnl` ordinary typed calls; FILE struct in `msvc6/crt_file.h`; `HostCrt_Free(void*)`; DebugLog's folded `ret` as `EmptyDestructor`/`EmptyCleanup` (fixes 3 direct-build deleters that called our DebugLog with the object as format); 11 per-class aliases for `SHARED_GETTERS`, no generated method casts `this` any more. 1533/1523 tests, 0 failed; no hook-build function changed; 56 functions changed in the direct build | 81.68% |
| 43484f69 | sweep 5, first pass: the 13 `MapEffect_Make_*` builders take `std::uint32_t tick` (Edx()/Tick() helpers gone), time_t locals typed. 49/48 tests; 6 specs 0 mismatches (UpdateSoldier 290/294 blocks in quick mode). Whole-game on this commit: all 14 checks passed; menu scripts 10/11, `input-single-player` crashed once at game launch (ours, exit 0xC0000409, after game-setup, screens equal up to there) and passed on its rerun (backlog) | 81.90% |

**Next time:** continue the sweeps of `docs/todo/stage4_cast_patterns.md` by subagents (`docs/tools/stage4_batches.md`): rest of sweep 5 (callee parameter types: `GameOperatorDelete` per file, `Lobby_EqualField4` aliases per class, save header `save_time`, localtime results, stream read/write), then 6 (typed fields), 7 (self casts, bases), 8 (the "documented exception" column, user decision 2026-12-19). After each batch: the whole-game checks picked from its direct-build code_diff (`build/allchkm.sh`, idle machine). Watch the two one-off host-mode failures (backlog, known-differences.md): keep the log of a failed run.

### 2026-12-18 (82): eight batches overnight by subagents

Run as the user asked (evening of 2026-12-17): one subagent at a time, each
doing one batch by `docs/tools/stage4_batches.md`, the main session checking
the report and the pushed state between them. "Ordinary C++" went from 68.5%
to 72.9% (unchecked casts 4,350 -> 3,458, untyped objects 809 -> 597).

| Commit | Batch | Measure after |
|---|---|---|
| 14129b9c | lobby: the sender is a `lobby::SocketAddress*`, message fields `CLMGeneric*`; `tools/typing/retype.py` | 69.6% |
| 3260ec85 | lobby: status list, player address, `CLobbyClientError : CException`, typed vectors | 70.0% |
| 9fb824d2 | console thread is a `CGameAppDraw`, drawers `CGameDrawer`s, `framework::AllocateObject<T>` | 70.3% |
| 925eeb0c | `CNetBounceThread : NetThreadBase`, `CWaitableBag : CObject`, `CTimer : CWaitable`, FTP and menus net thread | 70.7% |
| 24a70612 | UI overrides take `ui::ElementThis<Class>*` (the virtual base's place; untyped in ui 166 -> 53) | 71.5% |
| 1c07fbe8 | list box items, list view columns/lines, game setup vectors | 71.8% |
| 866b57ff | Watcom skip lists, iterators, intrusive list insert | 72.4% |
| 275d63f3 | net messages and event packets typed (`std::uint8_t*`, `CurrentStepMessage`) | 72.5% |
| 7def1900 | net pending packets (`watcom::PointerVector<T>`), protocol message vectors `ValueVector<CLMGeneric>`, sync list | 72.9% |
| 58fcc853 | (morning, user awake) `watcom::PtrVector::data` is a `void*`; `tools/typing/vector_data.py` | 73.3% |
| 439e56a1 | ten files' vector helpers take element pointers/structs (`ImageDescription`, `ServerData`) | 73.7% |
| adff8e1c | lobby vector members, vector_init, protocol and menu net helpers per element type | 74.3% |
| d4f1e956 | lobby vector elements by type, Assign helpers return `void*`, finds take `const void*` (vector-data numbers 50 -> 34) | 74.4% |
| 50ae2d54 | 193 deleting destructors take their object typed (`tools/typing/deleting_destructors.py`; untyped 591 -> 398; message's 147/34 split should read 139/35) | 76.3% |
| 76b30ff8 | string members and thread destructors typed (`CWin32Handle*` part at +4, `CEventFile*`) | 76.6% |
| 52405007 | `tools/declare_callees.py` handles template parameter types and forward-declared types again (regen.sh works) | 76.6% |
| 40869b9e | the application classes typed (CApplication chain, `framework::ThreadThis<X>`); the message's counts should read 13 functions in win32_app_destructors.cpp and 17 changed constructors/destructors | 76.7% |
| 8ce8725a | `g_app` is a `framework::CApplication*`, window classes (`CWindowBase*`) and net/menu thread destructors typed (message's "5 WindowProcs" should read 4) | 76.8% |
| 73ee383b | lobby_frames.h: `Cleanups` take typed destructors (`tools/typing/cleanups.py`, ~230 sites), throwers, string/message calls; 22 lobby functions changed without emulator specs, so the 4 lobby/multiplayer whole-game checks were run: all passed | 77.0% |
| 2528b0c8 | lobby readers in handler tables (`lobby_message_fields.h`), 12 frame thunks with typed self/args, session constructor's member table gone; non-test `Call`/`Address`/`Pointer` 103 -> 17; 19 functions without specs, the 4 lobby/multiplayer whole-game checks passed | 77.1% |
| 04a46912 | ui: dialog buttons `CButton*`, `RunModalDialog(CDialog*)`, logon dialog, menus drawer `primary`; globals `.get()`; 28 unused helpers removed and 21 test-only ones moved to test sections (part of the gain); ui casts 887 -> 762; the 4 lobby/multiplayer whole-game checks passed | 77.75% |
| 02d1cdb0 | (user: keep going with stage 4) `CWin32Handle::handle` is a `Win32Handle` (void*), `MessageQueue_Push(const void*)`; `tools/typing/unused_helpers.py`: 45 dead helpers deleted, 77 test-only ones under `S3RE_WITH_TESTS` (139 of the 162 casts removed, and 122 functions left the count: most of the gain); 1 function's machine code changed (symbol name only) | 78.8% |
| 0595c8c2 | `MessageQueue : CWaitable` with `CEvent*` event, `CWindowBase::window` an `HWND` (`struct HWND__;` forward-declared), CTimer's timer fields function pointers (message's "5 by names only" lists 4) | 79.1% |
| c22afc3b | computer players and their queue `MessageQueue*` (AI code identical), winsock wrappers take pointers, net callees typed; net casts 655 -> 548 | 79.6% |
| 7162cb15 | ui: `CScreenGroup::captured`, `CStaticSurface::surface`, 8 handlers' senders typed, dialog views replaced by their classes; ui casts 743 -> 672; 3 main-menu handlers changed without specs: the menu check (11 scripts) passed | 79.95% |
| d4c32a86 | `declare_callees.py` keeps global types global (regen.sh builds without hand edits); `CFunctor::owner` a `CControl*` (only ~8 casts: owner/handler are not read at Bind sites), functor invokers, base-slot stubs, NewGame calls typed; menu check passed | 80.0% |
| 115b5bbe | `CLobbyManager_HostGame`'s pointer parameters typed, `HostGameArgs` struct, `CLobbyManager::GetState` (0x601270); net_thread_announce typed calls and `PointerVector<CRequestType>`/`<CAcknowledgeType>`; `CUDPSession::senders` typed; `CException : CObject`, MM/MCI/DirectPlay/DirectDraw exceptions as subclasses (61 declarations). Commit message says GetState replaces 4 casts: 5 casts at 4 places. HostGame and OnNetAnnounce changed without emulator specs: the 4 lobby/multiplayer whole-game checks passed on an idle machine (2026-12-19; host 324 variables checked, 0 written past their end, no faults) | 80.4% |

- **Evidence per batch:** debug and direct-release builds, inventory check,
  `code_diff` read function by function, in-process tests of everything
  changed (all passed in the end), emulator specs of the changed functions
  (0 mismatches; specs that `--changed` missed run by name). Functions whose
  machine code changed without an emulator spec are named in each commit.
  The five slow specs were never counted as passed.
- **Whole-game checks:** all 14 with the 11 menu scripts passed after batch 4
  (925eeb0c). After batch 8 (275d63f3), the
  night's code up to batch 8: all 14 and the 11 menu scripts passed again.
  Batch 9 (7def1900) has its in-process tests (674 passed) and 84 emulator
  specs (0 mismatches) but no whole-game run yet; its only changed function
  without a spec is `Lobby_CLMMessageBlock_GetMessages`.
- **Whole-game checks on 439e56a1** (covers batch 9 and the `void*` change):
  13 of 14 and the 11 menu scripts passed. The lobby feature check failed
  once because the *original's* run stalled (its script never finished:
  "Whisper: Player not found") while an agent ran tests on the machine; run
  alone it passed with every log identical. Run the lobby check on an idle
  machine.
- **Whole-game checks on 40869b9e** (covers everything since 439e56a1), on an
  idle machine: all 14 and the 11 menu scripts passed.
- **Vector data as numbers:** `grep -rE "reinterpret_cast<std::uintptr_t>\([^()]*(\.|->)data\)" src/s3re`
  168 after 58fcc853, 86 after 439e56a1, 50 after adff8e1c (23 in tests).
- **Findings on the way:** our CGroup::Clear read 8 bytes past a 0x40-byte
  local (a 0x48-byte record); ours now zeroes the bytes the original's
  CGroupInfo constructor never writes (documented, masked exactly). A first
  try at calling Net_IsLocalPlayerId without ECX was taken back after
  emulator and test mismatches.
- **Process slips:** batch 5's agent edited sources during a build (everything
  was rebuilt and tested afterwards); batch 2 moved some casts into
  `FrameAt<T>` in lobby_chat_command.cpp (counted, but not real progress).
  Batch 8's commit message says 20 emulator specs; it was 19.
- Batches typically took 35-65 minutes and 240-300k tokens each. Gains per
  batch fell from 0.4-1.9% (morning) to 0.1-0.2% (afternoon); 04a46912 got 0.7%.
  Asked the user (evening) whether to keep going, switch to 64-bit or pause:
  "keep going with stage 4 batches".

**Next time:** (0000) ui: MenuDrawThread handlers' `self` as `ui::ElementThis<menus::CDrawThread>*`,
CControl_AcceptsFocus / NoOp stubs untyped;
(000) `CRequestType::packet` as `std::uint8_t*`; net_thread_announce's 4 casts at
folded-function boundaries (0x5dc820, 0x5bd200); directx_input's `Method`/`Value`/`CreateFn`,
win32_throwers' sprintf/FormatMessage casts; `kBagWaitFor`; the folded `GetHandle`
0x618250 returns a number (~6 casts: per-class getters or direct reads);
command handlers' `sender` as a number (~155 declarations for ~12 casts);
(00) the last 11 non-test `Call`/`Address`/`Pointer` uses: GamePlayerStatusInsertAt's
value, GetPatchInfos' result vectors, the chat log as an `old_ios` stream,
`CLobbyServer::GetSecond`; then move the helpers into a test header;
(0) framework untyped (113): win32_throwers.cpp and directx_input.cpp (the
throwers and DirectX exceptions as CException subclasses, ~16),
framework_helpers.cpp, win32_app_start.cpp (needs a place type for the
CMessageQueue part, like ThreadThis), folded_getters.cpp (shared between
classes: per-class views or direct field reads); CFTPThread_Destroy;
`MessageQueue : CWaitable`;
(1) the last 34 vector-data conversions (4 kept on purpose, null-slot tests): number-based `Call(...)`
helpers in lobby_chat_log (`BacklogAt`/`AssignFromTemporary`),
lobby_get_lobby_server, lobby_logon_to_server::ServerAt, lobby_chat_received
(`AssignOrDefault`); the "EAX = data" `Assign` helpers in lobby_containers,
lobby_record_vectors, net_small could return `void*`; `EqualElements(uint32)`
(sorted_find, lobby_containers) as `const void*`; build/ctp.sh runs groups 5-6
unfiltered with fewer than 81 test names (fix it);
(2) net (batch 9 did the pending vector and protocol message vectors): the
net thread's `outgoing` vector as `PointerVector<CRequestType>` (shares
`InsertAt`/`RemoveAt` helpers with net_thread_announce.cpp), skip-list
iterator casts in protocol_player_state.cpp, then lobby_frames.h,
menu_net_thread_lists.cpp, menu_net_thread_leave.cpp, net_thread_tick_message.cpp; (3) ui: lobby_logon.cpp, menu_drawer_surfaces.cpp,
controls.cpp (virtual-base pointer work), the menus drawer's `primary` as
`CPrimarySurfaceObject*`; (4) a common Watcom base (WCExcept) for the folded
WCSkipNonTempBase_Destroy 0x423a10; `fileformats::SkipListDict` deriving from
`SkipNonTempBase`; `SLink` without payload; (5) `CLandscapeSurface :
COffscreenSurface`; `CConsoleThread`'s virtual bases; (6) the older list in
the session 81 entry (262 -> 250 calls with hand-written types, slot calls
through helpers, drawer surface slots, slow emulator specs with `--full`).

### 2026-12-17 (81): vectors, interfaces, DirectPlay and the lobby typed

"Ordinary C++" went from 65.6% to 68.5% of the functions (unchecked casts
5,117 -> 4,350, calls by table slot 377 -> 13). Seven code batches:

- **Vectors** know their elements' class (`watcom::ValueVector<T>`);
  **virtual calls** go through interfaces (`Virtual().Method()`).
- **DirectPlay** (`framework/direct_play.h`), its sessions and players;
  `msvc6::DynamicCast<T>` for all dynamic casts.
- **Calls through local wrappers** (`Call(CallAddress(S3RE_CALL(..)), ..)`)
  became typed calls and methods: 333 + 207. They had hidden their casts, so
  the percentage fell for a moment.
- **The lobby:** `lobby::MessageHandler` (the session's part at +0x48),
  `lobby::GroupRecord` for group entries, strings and groups as parameters.
- **New scripts** in `tools/typing/`: `tomethod.py`, `bufobj.py`, hints for
  parameters and results in `infer2.py`. About 410 declarations were typed by
  inference; read its picks, some name a wrong class.
- **Evidence:** every batch had the emulator specs of the changed functions (0
  mismatches) and its in-process tests; at the end all 14 whole-game checks
  of the direct build with its 11 menu scripts passed (the final code).
- `LobbyGroup_MatchOriginal` failed once: it compared the build number of an
  emptied group, which the original's CGroupInfo constructor 0x5e2d20 never
  writes. Those bytes are left out now. In Release the test still fails, on
  another difference (`docs/todo/readability.md`).
- The five slow emulator specs (CGraphicsData_Open, CDrawer_DrawPanel,
  CDrawer_DrawFrame, CLogicThread_SaveGame, CLogicThread_PrepareDrawData)
  still have no complete recorded pass.
- `build/x86-directm` (the whole-game checks' program) is a copy of
  `build/x86-direct`'s output: building it writes to `x86-direct`, so copy
  `s3re.exe` and `s3re.map` over before running the checks.

**Decided by the user (evening of 2026-12-17):** work on through the night
with subagents, one at a time, at this session's token pace; first get rid
of the dynamic access (this stage), 64-bit after that. The agents' guide:
`docs/tools/stage4_batches.md`. Estimate given for the rest of the stage: 25
to 50 hours at this session's pace.

**Next time:** (1) the
files with most casts: `lobby_text_reply.cpp`, `console_thread_small.cpp`,
`lobby_session_logout.cpp`, `lobby_group.cpp`, `console_enter_state.cpp`;
the sender of the lobby's messages is a `Lobby::CAddress*` kept as a number;
(2) the 262 calls with hand-written types; (3) slot calls through local
helpers that `idiomatic.py` doesn't see (`waitable_bag.h`,
`drawer_lifetime.cpp`, `draw_thread_steps.cpp`,
`net_thread_acknowledge.cpp`, `drawer_stop_video.cpp`,
`menu_drawer_video.cpp`); (4) the drawer's surface slots: no caller in our
code reads the result of ReleaseSurfaces, Shutdown or
SetConfiguredDisplayMode; `Initialize`'s is kept by the draw thread, and
RestoreSurfaces, ReleasePalettes, CreateSurfaces and InitSurfaces hand theirs
on, so follow those first; (5) the slow emulator specs with `--full`.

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
