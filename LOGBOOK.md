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

**Stage 4 (idiomatic C++) is under way:** 83.76% of the functions are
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

### 2026-12-21 (85): less test time, sweep 7 passes 3 to 5

**User decision (2026-12-21, "too much time running tests"), now step 9 of
`docs/tools/stage4_batches.md`:** per batch only the whole-game checks that
`tools/select_checks.py` picks (functions whose direct-build code really
changed: moved data, derived address constants and renamed callees don't
count; a cheap set of checks that runs each of them once, fault/focus-loss
checks only as a last resort); all 14 every ~3 batches and at session end;
`run.py --changed` skips specs that hit the time budget before with
unchanged code (pass store section "budget"; `--full` runs them).
`build/allchkm.sh [names]` runs a subset and keeps each check's s3re.log.
Never edit it while it runs (bash reads it as it goes: done once today,
that run was stopped and restarted).

| Commit | Batch | Whole-game | Measure after |
|---|---|---|---|
| (f10cd278) | session 84's last batch | all 14 passed (lobbypatch needs `--seconds 120`, below) | 82.57% |
| f65b0061 | sweep 7, third pass: AI agents derive from `BlackBoardAgent` (`AiTaggedRecord` was it), `CLandscapeSurface : COffscreenSurface`, `AsSurface`/`AsLandscape` gone (typed test objects), 0x46db20 `CExecuteType::scalar_deleting_destructor`. 800/791 tests; 5 + 14 specs 0 mismatches | selected: save, passed | 82.72% |
| 77560cf9 | sweep 7, fourth pass: `msvc6/exception.h` (Exception, BadCast, BadTypeid, LogicError, ...; 18 functions typed), `CExecuteType_Destroy` moved to net_help_types, `CCDAudio::Init`, `CEventFile`/`CDirectDraw : CObject`. 623/618 tests (6 exception groups printed no line in ctp.sh, run by name: 11/11); 7 specs 0 mismatches | none needed (only error throwers changed, no game run calls them) | 83.02% |
| 88d047cf | sweep 7, fifth pass: **DDLock/Lock/DDBlt/DDBltFast/CheckResult belong to `CSimpleSurface`** (renamed; re/structs.md "DirectX surfaces"), CDrawer's `draw_surface`/`primary_surface` and `SurfaceCopy_*` typed, `CWin32Handle`/`CWindowBase`/`CMessageQueue`/LobbyClient/`CGraphicsData`/`CTextSurface : CObject`. 881/872 tests; 8 + 46 specs 0 mismatches; `CDrawer_DrawFrame` (UnlockDrawSurface inlined, the one real change) `--full`: 600 cases, 303/303 blocks, 0 mismatches | all 14 + 11 menu scripts passed | 83.14% |

| 20186ae1 | sweep 7 sixth pass / sweep 9 first pass: `CGameData`, `ai::ComputerPlayer`, `LobbyProtocol : CObject` (`framework/object.h`); **sweep 9 pattern** `obj->Virtual().Method()` (each class's `...Virtuals` struct in slot order, one cast inside its `Virtual()` view): CDirectDraw's RestoreLostSurfaces, `CDirectSound`/`CDirectSoundBuffer` views, Watcom `DestroyLink`, DirkPlayer's `GetPlayerData`. 892/889 tests + 14 by name; 7 + 12 specs 0 mismatches; `DirkPlayer_ReadNetPlayerData` without a spec. A `self->Construct()` base call recursed forever in CGameData_Construct (caught by the direct build's C4717, fixed before testing) | selected: save, lan, passed | 83.27% |
| 2a3d3146 | sweep 9 second pass: `Virtual()` views for PaintLib `CBmp`/`CPicDecoder`/`CFileSource`, `Lobby::CUDPSession`; `g_directSound` a `CDirectSound*`; gfx/sound `mappings[]` `CFileMapping*`; menu net thread player vectors; screen element helpers. 1302/1290 tests; 11 + 53 specs 0 mismatches (`CGraphicsData_Construct` `--full`) | selected: lobbypatch, lan, passed | 83.53% |
| 01073bb4 | sweep 9 third pass: `map2654` a `CMapFile*` (`GetSelectedMap(CMapFile**)`), `DeleteOwned` through each class's `Virtual()`, the lobby handler table as `OnMessageNN` slots (Dispatch a switch of 35 virtual calls like the original's jump table 0x5eeed4), vtable words `std::uint32_t` (menu_shared, credits), `watcom::VectorAt(uintptr)` gone. 619/618 tests; specs 0 mismatches | all 14 + 11 menu scripts passed | 83.60% |
| 53ad081e | **sweep 8 first pass: the "documented exception" column** (user decision 2026-12-19): `tools/idiomatic.py` `EXCEPTION_HELPERS`, a column on `docs/progress.html` (yellow bar part); helper `msvc6::AllocatorByteFrom` (allocator byte from a leftover pointer, 77 uses in 56 files), documented in `docs/reimplementation_notes.md` "Documented exceptions". `__forceinline`: with plain `inline` an out-of-line copy appeared. 209/200 tests; 2 really changed functions, specs pass (`CTextSurface_DrawText` `--full`). 58 exceptions | selected: save, passed | 83.67% |
| 05dba6de | sweep 8 second pass: allocator pointers and Watcom allocator function fields typed (no helper); `msvc6::ByteOverLeftover` (AL over a leftover pointer, 13 uses); return-slot sites as `const char*`; `framework/win32_api_idioms.h`: `ProcedureAs<Fn>` (GetProcAddress), `AllocatedBufferArgument` (FormatMessage), `WindowLongOf`/`WindowLongObject`. 227/220 tests; 9 really changed, all with specs (`CDrawer_InitSurfaces` `--full`). 84 exceptions | selected: lobby, lobbypatch, save, lan, passed | 83.71% |
| ef170430 | sweep 8 third pass: real SDK types (`ddraw::DeviceContext` = `HDC__*`, `_SECURITY_ATTRIBUTES*`, `DDCreateSurface(..., ddraw::Surface**)`, `MAKEINTRESOURCEA`); helpers `UntypedOutArgument` (API `void**` out, as IID_PPV_ARGS) and `MessagePointer<T>` (pointer in WPARAM/LPARAM). 643/638 tests; 1 + 23 specs 0 mismatches; **no machine code changed** in the direct build. 88 exceptions | session-end full run: all 14 + 11 menu scripts passed (faultmci, faultsound, focusloss on a rerun: the first run hit DIERR_OTHERAPPHASPRIO in the original and ours alike while the user was answering a question at the machine) | 83.76% |

**Decided by the user (2026-12-21, end of session): (a), real C++ virtual
classes** (`docs/standalone_plan.md`, "User decision 2026-12-21"). The
question was: real C++
virtual classes need our constructors to stop storing the original's
vtable (`self->vtable = vtables::kX`): (a) real constructors with the
compiler's vtables in the original's slot order (MSVC would put a vtable
pointer at +0 of every class with virtual functions, so `CObject` and all
derived classes change at once; in the injected build the original code
calls through our vtables, so the RTTI locator at [-1] must still serve
its dynamic_cast), or (b) one documented "store the vtable" idiom like the
sweep 8 exceptions.

- **Window-focus checks need the machine alone:** faultmci / faultsound /
  focusloss fail in both games (DirectInput `DIERR_OTHERAPPHASPRIO`, the
  focus-loss marker missing) when someone uses the desktop during them;
  ask questions before or after a full run, not during it.
- **Lobby patch check:** after the registry error box both games wait 3 to
  51 s; the default 75 s cut first the original, then ours. `allchkm.sh`
  gives it 120 s (backlog, known-differences.md).
- `build/ctp.sh` dropped the result lines of some wanted tests (exception
  groups) while its totals still reached "wanted"; not looked into.

**Next time:** plan the move to real virtual classes (decision above): a
design batch first (how `CObject` and its derived classes switch together,
the injected build's RTTI at vtable[-1], or direct build only; one small
class hierarchy as the pilot), then class by class; sweep 10 (vbtables ->
virtual bases) follows the same plan. Smaller work besides:
sweep 9's remaining view-cast sites whose object is still a number, GDI
handles kept as numbers (`Dialog_Font`, pens, bitmaps, the cursor cache:
ordinary typing), the lobby_player_records by-value argument slot (a
possible third exception idiom), then the long tail by file
(`python tools/idiomatic.py --files`). Notes per sweep in
`docs/todo/stage4_cast_patterns.md`.
- `tools/emutest/run.py`'s filter is one substring (a `|` list matches
  nothing); `build/ctp.sh` sometimes prints no result line for wanted tests
  (agents run those by name).

### 2026-12-20 (84): sweeps 5 to 7 by subagents, user away

The user left for ~5 hours ("continue without any input"). Four batches, one
subagent at a time (`docs/tools/stage4_batches.md`); after each, all 14
whole-game checks of the direct build with the 11 menu scripts
(`build/allchkm.sh`, idle machine, `x86-direct` copied to `x86-directm`).

| Commit | Batch | Measure after |
|---|---|---|
| 57894cbf | sweep 5, second pass: `Lobby_EqualField4` aliases per class (`LobbyClient_CGroup_IsSame`/`CPlayer_IsSame`), one `msvc6::Msvc6Tm` (`msvc6/crt_tm.h`), `save_time` a time_t and `localtime` results typed, CEventFile's stream fields typed, `Crt_wcslen`/`wcscpy` take `std::uint16_t`. 263/254 tests, 0 failed; no hook-build replacement changed (only the 4 slow specs ran, not counted); direct build 31 changed (9 call the aliases). All 14 checks + 11 menu scripts passed | 82.06% |
| a7c9ebb1 | sweep 6, first pass: `ai::AiVector<T>` (hunter/catapult vectors), zlib function-pointer fields, most numeric `GameOperatorDelete` callers typed (`NewObject` template in ui_list_parts). 1263/1254 tests, 0 failed; 4 + 44 specs by name, 0 mismatches (`png_zalloc` hit its budget: not counted); `CGameSetupDialog_OnTeamSetupSelected` changed without a spec. All 14 + 11 passed | 82.27% |
| da3ec027 | sweep 6, second pass: `CSoundData::primary` a `CDirectSoundBuffer*`, `ControlDrawState<Control>` in ui_image_draws, PNG palettes `PngColor*`, zlib state/blocks/hufts typed, `CLogicThread::timer`, PaintLib `CBmp*`. 239/237 tests; 11 specs `--changed` + ~150 by name, 0 mismatches. All 14 + 11 passed | 82.35% |
| 705a2a04 | sweep 6 third / sweep 7 first pass: **execute_types settled** (below); `DecoderState` merged into `CPicDecoder`; `AsHandle`/`AsStructured` gone (win32_internet, structured exception). 73/72 tests; specs 0 mismatches, `--self-test` 60/60; `CNetThread_OnNetAnnounce` changed without a spec. 13 of 14 checks + 11 menu scripts passed; the lobby feature check stalled once (below), two reruns alone passed | 82.41% |
| f10cd278 | sweep 7, second pass (user asked to finish within the hour): `CFileNotFound` in `framework_layout.h`, typed everywhere, `AsException`/`AsFileNotFound`/`AsAssertment` gone; `NetPendingPacket` -> `CAnnounceType` (renamed, `AnnounceRecord` gone); `Net_DeletePointee_49d980` -> `CExecuteType::~CExecuteType`; DropRequest typed; bundle_client's and paintlib's duplicate records gone; `declare_callees.py` keeps NoOp_ret4/8. 649/644 tests, 0 failed; 75 specs `--changed` + ~30 by name, 0 mismatches. Not checked by emulator: `MenuDrawThread_OnCampaignSelectResult` (an untraced data offset TeamRow+4 -> +8, probably a moved neighbour symbol: check it). Whole-game: only the LAN multiplayer check (passed), the full set not run | 82.57% |

- **Finding (705a2a04):** `NetThread::execute_types` holds
  `WCPtrSortedVector<CExecuteType>`; CExecuteType is a 12-byte object
  {command block, sender, sequence} with **no vtable** (the old `vtable`
  field at +0 was wrong); 0x5dc820 is the CStatusMessage constructor folded
  with CExecuteType's; 0x49d980 (`Net_DeletePointee`) is ~CExecuteType folded
  with ~CAcknowledgeType, 0x46db20 their folded scalar deleting destructor.
  New `net::OwnedBlock` base in `net_help_layout.h`.
- **One-off lobby stall (705a2a04):** our run stopped at the lobby script's
  invite step on an idle machine; two reruns passed. Third one-off host-mode
  failure in two days (backlog, `docs/todo/known-differences.md`);
  `build/allchkm.sh` now keeps each check's s3re.log (`build/all-<name>.log`)
  so the next one can be read.
- The `std::uintptr_t` overload of `GameOperatorDelete` stays: 3 callers
  (a skip-list node interior; the connection dialog's slot6c/slot78 whose low
  byte is the allocator byte: sweep 8).
- Tooling: `declare_callees.py` regenerating `vtable_callees.h` drops
  `NoOp_ret4`/`NoOp_ret8` (naked) and breaks the build; edited by hand
  (todo note).
- Sweep 6 is nearly exhausted: the remaining `infer2.py --fields` picks are
  vtable words (sweep 9) or fields of mixed type.

**Testing time (user, 2026-12-20: "too much time running tests"):** proposed,
awaiting the user's answer: (1) pick each batch's whole-game checks from
`re/whole_game_calls.csv` and the direct build's `code_diff`, ignoring
functions whose only change is a moved data address or symbol name; (2) the
full 14 every ~3 batches and at session end (bisect on failure); (3) the four
slow emulator specs only when their own code changed and in `--full`. Per
batch ~80 -> ~30-35 min. Risk: side effects like the heap bug of 2903e33c
are caught by (2), a few commits later.

**Next time:** see session 85.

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
