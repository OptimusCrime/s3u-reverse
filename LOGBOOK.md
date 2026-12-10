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

**Session 68 (2026-12-09): 100% verified; lobby milestone started.**
Every function is verified (or `platform`); 70 non-function starts in
re/not_functions.csv. The regression found by the final full `--test`
(round s3's tiny C++ replacements changed registers the original leaves:
callers saw them) is fixed with exact naked copies and full-register
tiny tests (wip/l3); full suite 2236/2236 before the l6 merge.
**Lobby / multiplayer milestone** (`docs/lobby_server_plan.md`, protocol
`re/lobby_protocol.md`; user decisions: Go, DirectPlay OK, simple test
equipment first, an online server we host later). Done: Go 1.27.5
(no admin, `%LOCALAPPDATA%\Programs\go`); the Go server
`tools/lobby_server/` (protocol, index, lobby: logon, zones, channels,
chat note); launcher `--lobby-server`, `--lobby-logon`, `--lobby-chat`,
`--exit-after-seconds`; `tools/check_lobby.py` **PASS** (original vs ours
identical server logs: logon, zone, channel, one chat line); LAN tooling
`--lan-host/--lan-join`, `tools/check_multiplayer.py`. **Two-instance LAN
check works (session 69, 2026-12-10):** both instances windowed
(`--windowed`: full-screen DirectDraw can't be shared), the build checksum
taken from the unhooked code (hooks gave the guest "different version"),
map selection / join driving, `--trace-skip-local-view` (host and guest
differ only in local view: local player, command_attempts, fog, sight,
minimap). Original pair: host vs guest identical over 1,500 ticks. Our
pair: identical too after fixing CNetSession::CloseSession (missing catch
of CDirectPlayException* around DPClose: the menus' net thread died at the
host's New Game and kept the settings' lock). Ours host vs original host:
see the session entry. The unwind-safe CLock (41 sites) is merged. Two
more missing catches (out of memory only) are in the backlog.
`--computers N` adds computer players; with commands, only host = guest
per pair is evidence (timing).
Full `--test` on d89f742c: 2238/2238 passed. **Next:** (1) human
player input in a LAN game (the recorder is single-player; a command
schedule that doesn't depend on timing would make ours vs original
comparable), a 3-4 player LAN game; (3) lobby games (messages
32/25/31) and the server's page texts; (4) full `--test` + emulator
suite after these fixes. Audit older tiny C++ replacements (e.g.
String_MaxSize 0x402260) for the register pattern: backlog.

**Next (updated in session 65).** The user's priority: function batches;
each round followed by the next right away. The **network/lobby code**
is being finished in rounds up to 100 % coverage. **Evidence (user,
2026-12-03): minimal** per round: the agents' own filtered tests and
their specs run by name (`run.py <filter> --build Debug`; `--changed` in a
fresh worktree selects the whole suite), after the merge the build and
one `--test`. The second `--test`, the full emulator suite, `--self-test`
and the whole-game checks wait for the cleanup phase after all code is
reversed.

**Budget (user, 2026-12-04): tokens no longer limited; as many parallel
agents as reasonable.** Rounds 17-19 (seven agents each) are merged.
Left: 110 classified game functions (`python tools/round_groups.py` or
the inventory), all large: dialog constructors with many EH states, the
CLobbySession vfNN_sub48 handlers (shared ASSERT helper in
net/lobby_text_reply.cpp), lobby readers with uninitialized allocator
bytes, the FTP thread, console startup, CMenuSharedData requests,
CNetThread / CNetSession correction loops. Left original on purpose:
CNetBounceThread::Step 0x46f6f0 (unverified, needs a whole-game replay).
**Round 21 merged (session 66): every game function has a hook.** Left
unverified on purpose: CNetBounceThread::Step 0x46f6f0 (needs a
whole-game replay). The network/lobby rounds are done. Next: the cleanup
phase (user, 2026-12-03): the full evidence set on the round-20/21 code
is done and clean (session 66, part 4). **Decided (user, 2026-12-06):
first the backlog in parallel rounds (backlog round b1: five agents,
one per area; b1 and b2 merged in session 66; **stopped there by the
user, 2026-12-07**), then the 2,045 `identified`
compiler rows and 150 trivial game rows as verified reimplementations,
so nothing original remains.** Phase 2 planning comes after that.
**Where to pick up (2026-12-07):** the backlog left after b2 (about 830 lines,
`TODO.md`): CLobbyDialog::OnIdle 0x4465e0 and the large menu/dialog
functions still `identified` (ui.md), CNetThread::OnStart 0x46a710,
~37 large CLobbySession handlers without emulator specs (evidence.md),
CLogicThread::OnStart / CConsoleThread::OnStart / EnterMenus unwinding
(known-differences.md), 186 provisional game names and ~200 `unk`
fields (naming.md), the whole-game evidence items (need game runs: ask
the user first). Then plan step 2 (compiler/trivial rows). **The user
asked (2026-12-07) how far a standalone exe is:** answered that besides
the 2,045 compiler + 162 trivial rows our code still depends on
S3.EXE's data (globals/tables/texts/vtables at fixed addresses, ~1.6 MB
.data/.rdata, which can't be committed: load from the user's install),
~100 direct calls to original addresses (CallAt, GameFunction<>), the
original's vtables, the `platform` CRT, startup and resources. Proposed
path: finish step 2 -> an intermediate exe that runs only our code but
maps S3.EXE's data/resources from the install -> own data and classes ->
Phase 2 (SDL, macOS). Offered to write that plan in `docs/`; no answer
yet.
Agents tend to stop early on large functions: tell them
to use the whole time and register S3RE_HOOK_UNVERIFIED rather than
skip.

**Decided 2026-12-04 (user):** uninitialized stack data may be replaced by
a fixed value under documented conditions, and the scene kit
(`test/scene.h`) is the test heap for code that allocates
(`docs/reimplementation_notes.md`).

Backlog of the rest: `TODO.md` and `docs/todo/*.md`.

**Standing decisions** (details in `CLAUDE.md` and the archive):
core gameplay first, no network/lobby code (2026-11-09); reimplementation
coverage may run ahead of verification (`S3RE_HOOK_UNVERIFIED`,
2026-11-09); new code follows `docs/coding_style.md`; x87 floating point is written
as `double` in the original's order with `_ftol` truncation (decided
2026-11-24, CLAUDE.md "Floating point").

**Simulation state (2026-11-22):** CLogicThread::Step's three world
updates (`UpdateEnvironment` 0x4e7810, `UpdateEconomy` 0x4e05e0,
`UpdateSettlers` 0x4e9670) and all their callees are ours and verified;
so are ExecuteCommands 0x535990, CheckGameEnd 0x511c50 and all 32 spells.
Since round 8 CLogicThread::Step 0x53db30 and ProcessEvents 0x524fa0
are ours too; left in the step: PrepareDrawData 0x51f110. Jobs and spells with tests only: backlog "Evidence and
testing".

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

### 2026-12-10 (69): two-instance LAN check passes

- The first LAN run failed because the background full-screen instance
  lost its DirectDraw surfaces (the other one held exclusive mode), so
  its menus' dialogs threw in their constructors. New `--windowed` mode
  (tooling, COM level, also `--original`; src/s3re/tooling/windowed.cpp).
- The guest refused the host with "different version": g_buildInfo is
  the checksum of S3.EXE's code in memory, and the hooks changed it.
  ChecksumBlock now reads a copy of .text made before the hooks
  (pristine_code.h), giving (3c44fe57, 3d439f21) in both modes.
- LAN tooling: map selection (random map 384, seed 4321) and its OK,
  join once the selection is done, heartbeat, hang stacks, message-box
  text. `--trace-skip-local-view`: host and guest dumps differ only in
  the local player, command_attempts, tile fog/sight and the minimap.
- Ours: the menus hung after the host's New Game. CloseSession lacked
  the original's `catch (CDirectPlayException*)` around DPClose; its
  spec had exempted the catch block as an "unwind funclet". The net
  thread died and kept the settings' lock. Fixed, with tests that throw
  in DPClose. DebugLog's per-site limit now also keys replacement calls
  by format (it hid NET: lines).
- **`check_multiplayer.py --against-original`: PASS.** Each pair (host
  vs guest) and ours vs original (host) are identical over 1,500 ticks.
  Call counts are recorded as `lan:tcpip-2p`. The menu-hang watchdog now
  stops once a game runs.
- Computer players in LAN games: `check_multiplayer.py --computers N`
  (launcher `--lan-computers`). The host raises team 0's
  players/computers up-downs in the setup dialog. With 2 computers the
  original's host and guest also differed in tile seen_object and the
  players' net_slot (computer players: -1 on the host, 0xff on the
  guest; only compared with DirectPlay ids), so both are now local view
  too. Both pairs: host = guest over 3,000 ticks. Ours vs original isn't
  comparable with commands: they're announced with a timing-dependent
  execute step, and two runs of the original differ from tick 46 (the
  check reports it as informational).
- wip/clock-unwind merged: CLock is released on the unwind at 41 sites,
  as in the original's EH states (95 related tests pass). The emulator
  spec ConnectionDialog_Destroy fails with `--build Debug` only; it
  predates the merge, and Release passes (backlog: evidence.md).
- Audits by agents:
  - 36 replacements leak a raw CLock on an exception; the fix is in
    progress on wip/clock-unwind.
  - S3.EXE has 104 functions with try blocks (148 catches). Only two
    more catches are missing, both reached only on out of memory
    (backlog: docs/todo/known-differences.md). The table is in the
    agent's scratch file.

### 2026-12-09 (68): testing round t, stubs round s, round u: 100% verified

- `--test` on the 26 b3/c test groups and the 22 c5 re-run groups (Debug
  build of main): 104 tests, 88 passed, 14 failed, 2 crashed
  (MenuThreadScreens). Failing: LoadGameCampaignList, LoadGameSaveList,
  MapSelectFillList (t1); MenuThreadScreens, C4_MenuDrawThreadUpdate,
  MenuDrawThreadOnStart (t2); MenuDrawerSetCursor, MenuDrawerInitSurfaces
  (t3); GameSetupOk, GameSetupReadControls, GameSetupOnChooseMap (t4);
  GameLaunchPlayerList, ConnectionProviderSelected (t5); NetThreadOnStart,
  LobbyAddressText_Unwind (t6).
- Agents t1..t7 in the reused worktrees wt-c1..wt-c7 (branches
  wip/t1..t7): fix, write the missing tests (CGameSetupDialog and
  CMapSelectDialog ctors, CGameLaunchDialog::OnIdle, CLobbyDialog::OnIdle,
  png gamma/background in t7), run specs by name, switch passing rows to
  verified. All seven merged; MapPreviewDraw pair verified by the lead
  (specs run). Every b3/c row verified (14,684 verified, 94.43% of bytes).
  Real bugs found: a null string release (crash), CD-prompt helpers called
  with wrong argument counts, UpdatePlayerList's getter per comparison,
  png tRNS alpha re-read per channel, string unwinding missing in seven
  functions. The rest were harness problems.
- Evidence on 3fd76062: full `--test` twice, 2200/2200; full emulator suite
  (Release, `--full --require-coverage`) 14,529 functions, 1 mismatch
  (CGameMainWindow_OnClose: the spec's random g_app hit run-dependent stack
  memory; spec fixed, rerun clean in Release and Debug), 3 incomplete (the
  bounded DrawPanel / RenderTerrain / ProcessEvents); `--self-test` 54/54.
  Whole-game checks (user allowed, 2026-12-09): check_save slots 1-3
  (2,000 ticks), scripted-seed127 replay (3,000): identical. The
  random-map checks and the random768 replay first failed in our mode: the
  --random-map tooling recognized the -map NewGame call only by the
  original Update's return address 0x493a56, and Update is ours since t2.
  Fix: our Update sets game::IsStartupMapNewGameCall() around that call
  (no tooling version bump: original mode unchanged). Then 384,0 and 448,3
  (2,000 ticks) and random768-seed4321-input7 (1,500): identical. Call
  counts: 12,104 of 14,684 verified seen in a whole game, 2,552 tests
  only, 28 never measured.
- Rounds s and u merged: s1 1,370 StaticInitEntry jmp stubs, s2 675
  vtordisp/adjustor/jmp thunks (generated naked forwarders), s3 41 trivial
  rows (+3 crt -> platform), s4 png_create_read_struct (live setjmp frame),
  DoDecode, MakeBmpFromFile, s5 WinMain, DebugLog, WaitFor, OnNetAnnounce,
  ProtectCD (s3's DefaultNoteSlot / impuls::Now kept, s5's duplicates
  dropped), u1 Win32::CThread::Execute (own funcinfo through the game's
  __CxxFrameHandler, SafeSEH .asm; CMake now has ASM_MASM), u2 70 rows to
  re/not_functions.csv. Whole-game checks on 939ef2b5 (before u1/u2): saves
  1-3, random maps, both replays identical. trivial.py check: crt rows
  may be platform.
- Lobby research: re/lobby_protocol.md; plan docs/lobby_server_plan.md.
- User (2026-12-09): 100% verified before the lobby/multiplayer server.
  Round s started (worktrees wt-c1..c5, wip/s1..s5): s1 StaticInitEntry
  jmp stubs (1,368), s2 vf/vtordisp/adjustor/jmp thunks (675), s3 trivial
  game/crt/watcom/stl rows, s4 png setjmp functions + MakeBmpFromFile, s5
  passthroughs / ProtectCD / CThread::Execute and the 77 not-a-function
  rows (proposal for how to count them: user decision).


### 2026-12-08 (67, part 2): final code round c (seven agents), merged; roadmap

User: one more code round (70 minutes), still no test runs. Merged, all
`S3RE_HOOK_UNVERIFIED` unless noted:
- c1: CGameLaunchDialog::OnIdle 0x48e180 (ui/game_launch_on_idle.cpp).
- c2: CMapSelectDialog::CMapSelectDialog 0x47fea0 (86 unwind states not
  mirrored, known-differences.md).
- c3: CGameSetupDialog::CGameSetupDialog 0x484410 (all 114 unwind states
  mirrored in a `__finally`; +0x3058 is OK, +0x2fc4 Cancel).
- c4: Menus::CDrawThread::Update 0x493880 (ui/menu_thread_update.cpp);
  new macro `S3RE_HOOK_UNVERIFIED_ALWAYS` + `hooks::RunUnverified()`:
  the --load-save tooling calls ours only with --unverified
  (inventory.py / whole_game.py know the macro).
- c5: unwinding mirrored in 16 verified functions (CLogicThread /
  CConsoleThread OnStart, EnterMenus, GameSettings RemoteSetup /
  ResolveTeamRequests, net/lobby helpers); rows say "tests to re-run".
- c6: in-process tests for the 8 untested b3 functions, specs for
  SetCursor and FillSaveGameList (PlayVideo: mciSendStringA etc. are no
  emulator API probes yet).
- c7: png_build_gamma_table, png_init_read_transformations,
  png_do_background (thirdparty/png_gamma.cpp, png_background.cpp).
- Merges: keep-both in globals.csv / texts.h / specs; c1 and c2 both
  declared 0x657a58: kept `g_randomMapSymmetryTexts`.
- Roadmap (user request): `docs/roadmap.json` -> README "Roadmap" section
  and the progress page (tools/progress.py); CLAUDE.md says to keep it
  current.
- Final Debug build of main clean; inventory check 0 errors; 14,515
  specs load. Nothing run.

### 2026-12-08 (67): backlog round b3 (no test runs, two hours, nine agents), merged

User: no test runs this session; agents build only. Merged so far, all
`S3RE_HOOK_UNVERIFIED`, rows `reimplemented` / `unverified`:
- part1: Menus::CDrawThread OnResultMessage 0x494260, SetActualScreen
  0x494550, OnGameLaunchResult 0x4955b0, OnMainMenuResult 0x494990
  (ui/menu_thread_screens.cpp; g_cdUnk14).
- part2: CMapSelectDialog::Draw 0x484260, CBriefingDialog::Draw 0x47a0c0
  (ui/map_preview_draw.cpp), CGameLaunchDialog::OnStartGame 0x48c590,
  CLoadGameDialog::FillCampaignList 0x47ad90.
- part3: CEventFile::Open 0x49db10, CNetThread::OnStart 0x46a710 (net/);
  an outline of CLobbyDialog::OnIdle in ui.md.
- part4: CGameSetupDialog::ReadControls 0x488ac0, CFTPSession::
  OnStatusCallback 0x619560, CMenuSharedData ctor 0x466dd0 / dtor 0x467070;
  the classification of the identified game rows (Current focus).
- Tests and specs written for all of them except where the row says "no
  tests yet (b3)"; none run. Merges: keep-both in globals.csv and the end
  of specs/ui.py / net.py (a keep-both there needs the closing `]` of the
  first block); spec name clash RC_CALLEES (ui.py vs framework.py) fixed
  as GSRC_CALLEES. Debug build of the merged main clean.
- Second hour (parts 5-9, part4 third pass), merged: CLobbyDialog::
  OnIdle 0x4465e0 (ui/lobby_dialog_on_idle.cpp, spec written); CDrawer
  SetCursor 0x4986b0 / PlayVideo 0x4988d0 / InitSurfaces 0x497ef0 (+ tail
  0x49859c), Menus::CDrawThread::OnStart 0x4932e0; CGameSetupDialog
  Validate 0x48abd0 / OnChooseMap 0x4878b0 / OnOk 0x488300,
  CLoadGameDialog::FillSaveGameList 0x47b1d0, CGameLaunchDialog::
  CanStartGame 0x4912d0 / UpdatePlayerList 0x48fb30, CMapSelectDialog::
  FillMapList 0x4821a0; CCampaignDialog::OnStartMission 0x479a30,
  CConnectionDialog OnProviderSelected 0x47db90 / OnJoinGame 0x47f480;
  CConsoleThread::CConsoleThread 0x4043d0 (copies an uninitialized
  200-byte stack buffer into g_gameFolder: a naked entry thunk saves
  it), MenuSharedData `vector50` -> `players`.
- Round total: 30 rows marked "(b3)" (all `S3RE_HOOK_UNVERIFIED`); about
  20 with tests/specs written, the rest "no tests yet (b3)". Debug build
  of the final main clean; inventory check 0 errors; 14,512 specs load.
  Possible wrong name: 0x49f540 Dirk::CPlayer::RequestedRace is called on
  GameSettings as a setup count (b3-part9, in its row).
