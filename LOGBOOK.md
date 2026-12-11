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

**Next (user, 2026-12-11): the standalone exe.** Plan:
`docs/standalone_plan.md` (stage 1, an image host: `s3re.exe` holds
S3.EXE's data at its addresses and jumps to our code where the original's
code was; then a data file; then delinking). Its open questions are for
the user. Measure: `python tools/standalone_deps.py`. **State:**
`s3re_launcher --host` runs `s3re_host.exe` (no S3.EXE code runs; it
stops at the first C runtime function not provided: iostream::InitCout in
the C++ initializers). Three agents write the host's C runtime
(wt-c1 wip/host-ios: iostream; wt-c2 wip/host-crt: heap, stdio, time,
files, locale, threads; wt-c3 wip/host-eh: float internals, exception
runtime); then merge, and iterate host runs to the menu and a replay. Coverage leftovers in the game code are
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
`docs/reimplementation_notes.md`). The user asked (2026-12-07) how far a
standalone exe is; a plan in `docs/` was offered, no answer yet.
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

### 2026-12-11 (72): whole-game coverage 74.5% -> 91.3%

- Counting: `S3RE_HOOK` keeps its counting thunk; Debug builds add a
  stub on each replacement's own entry (direct calls from our code mark
  it as run, `S3RE_NO_DIRECT_COUNT` turns them off); NAKED/ALWAYS hooks
  get a flag stub (hooks.h `Counted`). Recounted: scripted-seed127, fun8,
  random768, the user's full game (138,402 ticks), 3 savegames, 4 random
  maps, LAN 2p/2p+2c/4p, lobby 2p/3p/give-up/chat: all identical.
- Full `--test` found a real bug: std::string/std::wstring::_Copy
  (0x402270/0x4289e0) retried a faulting copy for ever; the original's
  catch (...) retries once and lets a second fault through. Fixed with
  tests (`*_CopyFaultingText_*`). Second full run: 2249/2250, the one
  failure the flaky ConsoleThreadState (backlog).
- Agents (wt-c1..c3), all merged, all checks identical to the original:
  lobby features (chat commands, private chats via a bot peer, groups,
  messages 18/25/33/36/37/38; findings in re/lobby_protocol.md 3.6),
  menus (9 scripts incl. campaign/tutorial missions and game ends; screen
  hashes), spells/saving (`--spell-test`, `--save-at`). Tooling version 25.
- New recording `vulcan8-seed555-ai` (20,000 ticks, 7 computers).
- `re/whole_game_calls.csv` split (whole_game_runs.csv; no names);
  progress.py caches its history in build/ (5.5 min -> 4 s).
- Second round of agents, all merged, all identical to the original:
  FTP/banners (Go FTP role, generated test PNGs; found a heap overflow
  in the original's libpng on 16-bit grey PNGs, copied on purpose),
  real input (`--input-script`; Alt+digit stores groups, not Ctrl),
  rare paths (`--fault`, `--focus-loss`, overlays, setup team controls),
  lobby leftovers (StartGame via warp; 22 base handlers proven
  unreachable). Tooling version 29. Full `--test` 2250/2250 twice.
- Simulation leftovers (wip/cov-sim): campaign missions 5/7/23/34/38/
  41/56/58, tutorial walk, trade test, NGO, statistics, Asian computers,
  computer spell casts, in-game chat; all identical to the original
  after fixing ChatEnter (tests `CLogicThread_ProcessEvents_ChatEnter*`).
  Tooling version 31. Evidence files switched to the wide layout (47 MB
  -> 2.7 MB, lossless).

### 2026-12-10 (71): 3-player lobby game and a game that ends, against the original

- `check_multiplayer.py --lobby --players 3 --against-original`: PASS
  (all guests = host, ours = original, 1,500 ticks; server logs equal
  apart from the GUID and one connection's close order); call counts
  `lobby:tcpip-3p` (13,875 called).
- **A game that ends:** launcher `--give-up-at TICK`
  (tooling/give_up.cpp, tooling version 22): the local player sends
  DestroyBuilding for each of its military buildings; check
  `--give-up TICK` (first guest). It loses; both clients send the
  end-of-game GameStatus (winner 0). With `--fixed-delay 40
  --against-original`: PASS, identical server logs (winner 0, tick
  690), call counts `lobby:tcpip-2p-giveup` (13,931 called).
- **Map effects depend on the view:** without the fix host and guest
  differed from tick 608 in about half the runs: MapEffect::MakeDrawRecord
  0x544100 (draw side, original behaviour) sets an endless effect's
  duration to 0 in the world when it is drawn; only the guest saw its
  castle's destruction effect. Effects never feed back into the
  simulation (every spawn's result is dropped), so the whole map-effect
  table is now local view (`--trace-skip-local-view`, trace v6,
  diff_world_dumps.py too).

### 2026-12-10 (70): lobby games through our server; full --test clean

- LAN with computer players: `--computers 2`, our pair host = guest over
  3000 ticks, call counts `lan:tcpip-2p-2c` (13,715 called). Committed
  with the timing note (ours vs original is informational with commands).
- Full `--test` after session 69's fixes: 2241/2241 passed.
- **Lobby games.** Capture first (`check_lobby.py --host-game`): New Game
  in the channel (`OnNewGame` 0x443340 = PostCommand(12): the setup in
  lobby mode, then the LAN host tooling) sends `AddGroupToGroup2`
  (32, 118 bytes: decoded in re/lobby_protocol.md 3.5) and needs no
  answer to reach the waiting room. Server (Go): game groups (Result(12,
  id), the game to the channel and later joiners), RemoveGroupFromGroup
  (16) unlinks, GameStatus (31) -> Result(108); message types with
  captured reference bytes in the unit tests. Tooling `--lobby-host`,
  `--lobby-join` (lobby_start.cpp, then lan_start.cpp roles lobbyhost /
  lobbyjoin); tooling version 19. `check_multiplayer.py --lobby
  --against-original`: **PASS** (ours and original: host = guest, our
  host = original host over 1,500 ticks; server logs identical but for
  ports, GUID and the logout order); call counts `lobby:tcpip-2p`
  (13,890 called). The "lobby id" 0 in the game (CLAN-Create, GameStatus)
  is the own player's +8, set to 0 by OnMessage14: probably a clan id.
- std::wstring::_Copy 0x4289e0: the `catch (...)` 0x428a38 (retry after
  a failed allocation), as std::string::_Copy; tests
  WString_CopyOutOfMemory_* (the catch-less version is caught); emulator
  spec still passes.
- DirectX::CGameThread::CGameThread 0x5b5f60: its EH states (the
  CThread part's destructor 0x60dff0 on this + 4, freeing a throwing
  constructor's memory) and the catch (...) 0x5b6053 (delete the event,
  rethrow) via msvc6::CatchAllCleanUpRethrow; tests
  GameThreadConstructorThrows_* (stubs throw at each callee; the test
  requires every path to be reached). Both catches of the EH audit done.
- **3-4 player games:** `check_multiplayer.py --players N` (guests from
  `<build>-guest`, `-guest2`, ...; host `--lan-humans N`: team 1's
  players up-down; tooling version 21). 3 players PASS (ours); 4 players
  `--against-original` **PASS** (all guests = host, ours = original),
  call counts `lan:tcpip-4p`. Full emulator suite (`--full`, Release,
  after this session's changes): 16,620 functions, 0 mismatches, 3
  incomplete (the bounded DrawPanel, RenderTerrain, ProcessEvents). A 3-player lobby game (`--lobby --players
  3`, ours): PASS; the server answered every client message.
- **Timing-independent command schedule** (`--net-fixed-delay D`,
  tooling/net_schedule.cpp, S3RE_HOOK_ALWAYS on OnLogicRequest 0x46c3d0
  and OnNetRequest 0x46c8d0; tooling version 20): the issuer stamps its
  step into the request's unused bytes 6..7, the host schedules at that
  step + D (re/commands_lockstep.md). `check_multiplayer.py
  --against-original --computers 2 --fixed-delay 40 --ticks 2000`:
  **PASS** (ours = original with computer players; before, even two
  original runs differed from tick 46); no misses.

