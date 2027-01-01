# Running the game: launcher options and checks, until December 2026

**Archive (2026-12-31).** What is true today is in `docs/tools/runtime_checks.md`. This is the full account from the time our code ran
inside S3.EXE: every option with how it was built and what it found. The options still work the same in `s3re.exe`, except those named below.

Moved out of `CLAUDE.md` on 2026-11-24. How to run the original game with
our DLL unattended, and the whole-game checks built on it. Before any run
that opens the game window, take the game lock (`docs/tools/game_lock.md`).

**Since 2026-12-29 the build that ran inside S3.EXE is gone.** The options below are options of `s3re.exe` itself; those that hook, count,
test in process or leave out hooks (`--test`, `--skip-hooks`, `--unverified`, `--host`) exist only in the launcher kept in `evidence/programs/`, which
still runs S3.EXE (`tools/build_dirs.py`). For everyday checks: `simulate.py`, `check_all_screens.py`, `check_menus.py`.

## Launcher options

- **The simulation is deterministic** given the map, the RNG seed and (so
  far, no) player input, verified by unattended runs.
- **Launcher options for runtime checks:** `--trace-determinism` writes a
  per-tick trace (compare two with `tools/compare_traces.py`); `--seed N`
  forces the RNG seed; `--exit-after-ticks N` ends the game at tick N;
  `--timeout S` kills it after S seconds; `--dump-tick N` dumps the hashed
  world memory at tick N. Game options go after `--`, e.g.
  `-- -map Map\MULTI\384-2-Lakes.map` starts that map without menus.
  `--unverified` also installs the unverified reimplementations.
  `s3re.log` logs every seed and the step count.
- **Tick pacing and `--fast`:** `CLogicThread::OnStart` starts a periodic
  64 ms `Win32::CTimer` (CLogicThread+0x3bc; 15.6 ticks/s), and
  `CLogicThread::Step` waits on its wait set (+0x3dc,
  `CWin32WaitableBag::WaitFor` `0x463100`, 500 ms) and runs a tick only
  when the timer was the signalled object; other objects wake it without a
  tick (hence ~240 steps/s). `CNetBounceThread` answers step messages at
  once, so it doesn't pace. `--fast` (`src/s3re/tooling/fast.cpp`) makes
  only that wait in Step poll and report the timer: every tick is original
  code, only the idle steps between ticks go. About 450 ticks/s on the
  384 map (1,000 ticks: ~65 s -> ~2 s of game time, ~8 s per run with
  loading). The game's own fast-forward (`g_stepCountdown` += 882) is not
  used: it skips work in the simulation. Shown identical (2026-11-10): the
  original with `--fast` twice; normal against `--fast` on
  scripted-seed127.bin (3,000 ticks) and "slot 1.sav" (2,000 ticks; this
  found the UI-only field +0x2d2c8, now skipped by trace v4); the original
  against ours with `--fast`. check_replay.py, check_save.py and
  check_determinism.py and check_random_map.py use `--fast` by default
  (`--no-fast` to opt out).
  Recording with `--synthetic-input` stays at normal speed (that input
  follows the wall clock).
- **Cached reference traces of the original:** check_replay.py,
  check_save.py and check_random_map.py `--against-original` reuse the
  original's trace from
  `build/trace_cache/` (`tools/trace_cache.py`: key = S3.EXE and input
  hashes, launcher arguments, trace format version and original-mode
  tooling version; a longer cached run serves a shorter one). Flags:
  `--no-cache`, `--refresh-cache`, `--verify-cache` (rerun the original and
  compare with the cache); `python tools/trace_cache.py prune
  [--older-than DAYS]` removes entries the current DLL can't use.
  (check_determinism.py runs only our code, so it has nothing to cache.)
  **Version rules:** change the trace format or
  what it hashes -> bump "s3re determinism trace vN" in
  `src/s3re/tooling/trace/determinism.cpp` (old reference traces, e.g. a
  recording's `.tsv`, must then be regenerated); change any code that runs
  in `--original` mode (passthrough and `S3RE_HOOK_ALWAYS` hooks, trace,
  replay, seed, load-save, fast) -> bump `S3RE_ORIGINAL_TOOLING_VERSION` in
  `src/s3re/tooling/version.h`.
- **First-call ticks:** at exit s3re.log also has "first-call <name>
  <tick>" for each called replacement; `python tools/first_calls.py
  s3re.log` (and the checks) summarize how many were first called after
  ticks 100/500/1,000/2,000.
- **Starting from a savegame:** `--load-save FILE` (a path, or a name in
  `Save\`, e.g. `"slot 1.sav"`) starts the game directly from that
  savegame, with the game's own loader: the launcher passes a copy
  (`s3re-loaded.sav` next to the DLL) as `-map`, and at the menu thread's
  first update (`Menus::CDrawThread::Update` `0x493880`, state 0x14) the DLL
  calls `GameSettings::LoadSaveGame` (`0x432b00`, as the load dialog does)
  and then does what the dialog's result 10 does (`0x494e03`).
  `CLogicThread::OnStart` then runs the savegame loader `0x508fa0`; the RNG
  state comes from the file (`--seed` has no effect). With a loaded save,
  `--exit-after-ticks N` counts from the save's start tick. Not combinable
  with `-map` or the command recorder. Code: `src/s3re/tooling/savegame_start.cpp`.
  `python tools/check_save.py "slot 1.sav" --ticks N [--against-original]`
  runs it unattended (twice original, or original vs ours), compares the
  traces, checks that no savegame in `Save\` changed, and writes the call
  counts to `save-check/<save>-calls.tsv`. Results: `re/savegame_checks.md`.
- **Starting a random-map game:** `--random-map SIZE[,SYMMETRY[,FIELD0C]]`
  (sizes 128..768 in steps of 64; the dialog offers 384 and up; symmetry
  bits 0..3) starts a game on a map from the game's random map generator
  (`0x5166d0`) without menus. The launcher passes `-map` (default
  `Map\MULTI\384-2-Lakes.map`), whose player setup is used; a pass-through
  hook on `GameSettings::NewGame` (`0x431ab0`), only at the `-map` call site
  in `Menus::CDrawThread::Update` (return address `0x493a56`), replaces the
  map file with a memory-only `Dirk::CMapFile` holding chunk 5 (size, a
  second dialog value, symmetry, seed) and chunk 1 (random-map kind, start
  positions), built exactly like the map dialog does (`0x481e90`).
  `CLogicThread::OnStart` then calls GenerateRandomMap with that chunk. `--seed N` also
  becomes the map seed (GenerateRandomMap seeds the RNG through `SeedRandom`); without
  `--seed` the launcher picks a random one. `--goods low|medium|high` (start
  goods, NewGame arg 9), `--computers N` (N computer opponents, one party
  each; rewrites NewGame's party vectors) and `--race R` (your race, via a
  pass-through on `Dirk::CPlayer::Set` 0x49f120) go with it; there is no
  computer-player difficulty in the game (`re/game_setup.md`, which also
  documents NewGame's arguments). Combinable with the command recorder
  (recording version 3 stores the setup; `--replay-commands` restarts the
  same game), not with `--load-save`. Code:
  `src/s3re/tooling/random_map_start.cpp`. `python
  tools/check_random_map.py --maps "384,0;448,3" --ticks N
  [--against-original] [--map FILE]` runs it unattended (twice original, or
  original vs ours) and records call counts as source `random:SIZE,SYM seed N`.
- **The host (no S3.EXE code runs):** `s3re_launcher --host` starts
  `s3re_host.exe` instead of S3.EXE, with the same options (not
  `--original`, `--test`); `check_replay.py --host`, `check_save.py
  --against-original --host` and `check_random_map.py --against-original
  --host` run our side there (docs/history/standalone_plan.md). Host runs don't
  merge call counts into `re/whole_game_calls.csv` (they check the host,
  not the replacements). s3re.log says "host: S3.EXE code reached at
  0x..." when the game reaches a C runtime function the host doesn't
  provide yet, and logs every exception the host sees with its C++ type
  and message ("host: exception ...").
- **Leaving out single replacements:** `--skip-hooks NAME[,NAME...]` (hook
  names as in the "hooked NAME" lines of s3re.log) installs everything
  except those, so the original runs there: to find which replacement makes
  a whole game diverge, or to count our callees of an original function
  (before session 72 calls from our own replacements bypassed the counting
  thunk; e.g. `check_random_map.py --against-original --skip-hooks
  CGameData_GenerateRandomMap` counted ExpandTerrain and MarkTerrainEdge;
  Debug builds now mark direct calls too). A name ending in `*` leaves
  out every hook starting with it (session 57; e.g. `"StaticInit_*,StaticDtor_*"`
  for the static-initializer stubs; the list is limited to 4 KB).
- **Diagnostics in `s3re.log`:** the game's own `DebugLog` messages (688
  call sites, silent in the release build; at most 5 per call site, with
  callers; calls from our replacements show as `s3re.dll+RVA`), and for access violations in game code the registers, memory
  and callers (`src/s3re/crash_log.cpp`). The game also appends its own
  crash reports to `Settlers3Ultimate/errorlog.txt`.
- **Lobby runs (2026-12-09):** `--lobby-server HOST:PORT` makes the game
  use exactly that lobby index server instead of the value names of
  `HKLM\...\Siedler3\1.0\Index Server` or the default
  `siedler3svr.bluebyte.de:3344` (re/lobby_protocol.md 1.2); registry
  and hosts file stay untouched. The hook on `GameConfig::ReadSettings`
  (`0x40d700`, `S3RE_HOOK_ALWAYS`: ours, or the original with
  `--original`) replaces the configuration's index server list (+0x3c)
  after the call with the game's own vector code; the list is only read
  later (`CMenuSharedData::ConnectToLobby` 0x4676e0) and never written
  back. `--lobby-logon NAME [--lobby-password TEXT]` clicks, from the
  menu thread's `Update` hook (`savegame_start.cpp`), what a player clicks:
  skips the intro video (`OnVideoFinished` 0x497c40, as any key does),
  the main menu's Internet button (`CButton::Click` 0x41a9b0 on
  CMainMenu+0x4d4 -> OnInternetButton -> result 8 -> CLogonDialog,
  menu state 6), answers the dialog's "first logon?" question (only when
  the registry's `FirstLogon` is set) with its second button, types name
  and password into the edits (`CEditControl::SetText` 0x418b40) and
  clicks the log-on button (+0x370 -> `CLogonDialog::LogOn` 0x43a130,
  which runs the `CLogonStatusDialog` that talks to the index server).
  A message box on the main menu (serial prompt, no DirectPlay) stops the
  driving; the tooling never answers a serial prompt. s3re.log gets
  "lobby-server:" and "lobby-logon:" lines (menu states, each click).
  `--exit-after-seconds N` ends the game N seconds after the DLL loaded
  (exit code 0; the call counts are logged, then TerminateProcess: no
  clean shutdown, so no settings are written to the registry and the
  lobby connection is not closed). `python tools/udp_log.py [--port
  3344] [--out FILE]` prints what the client sends (hex, messages split
  and named; the logon message's payload, which holds the serial, is
  masked). Example:
  `s3re_launcher --original --lobby-server 127.0.0.1:3344 --lobby-logon
  test --exit-after-seconds 60` with the logger running. Code:
  `src/s3re/tooling/lobby_start.cpp`, `exit_timer.cpp`; first capture:
  `tools/lobby_server/testdata/README.md`.
  `tools/check_lobby.py` records the call counts of our run (when the
  check passed, both sides ran) in re/whole_game_calls.csv as source
  `lobby:logon-chat` (`lobby:logon` with `--no-chat`; ticks 0), so the
  lobby code it runs counts as whole-run evidence on the progress page
  (2026-12-09: 549 functions no game check reaches; `--no-record` skips).
  `--lobby-chat TEXT` (with `--lobby-logon`) goes on in the lobby
  (menu state 7) as a player would, each step once the server's answer is
  on the screen: the zones button (CLobbyDialog+0x1044, manager state 2,
  joins group 2), the first zone (`OnRoomListCell` 0x442a30, when the
  zone list +0x5d8c has entries), the first channel (`JoinGroupAt`
  0x442c90, when the channel list +0x5da8 has entries; manager state 3),
  and, when the member list (+0x5dfc) shows another member, TEXT into the
  chat edit (+0x2a5c) and `OnSendChat` 0x443de0. s3re.log: "lobby-chat:"
  lines, the last "lobby-chat: sent".
  `--lobby-host` (with `--lobby-logon`; 2026-12-10) goes on to the first
  channel (with or without a chat line) and clicks New Game there
  (`OnNewGame` 0x443340, PostCommand(12): the game setup in lobby mode);
  the map selection, the setup's OK and the waiting room are then the LAN
  host's tooling (`S3RE_LAN_ROLE=lobbyhost`). `--lobby-join` waits in the
  channel until its game list (+0x5dc4) has a game, calls `OnJoinGame`
  0x4435f0 for the first and goes on in the waiting room as a LAN joiner
  (`lobbyjoin`). s3re.log: "lobby-host:" / "lobby-join:" lines.
  `check_lobby.py --host-game` runs one host against the server (the
  server log then has the `AddGroupToGroup2` and our answers).
- **`python tools/check_lobby.py`** (2026-12-09): the lobby check, the
  original against ours. Builds the Go server (`tools/lobby_server`),
  takes two free UDP ports (never 3343..3359, the client's), and per side
  starts the server (`-diff -seed 1`), runs `s3re_launcher [--original]
  --lobby-server 127.0.0.1:<index> --lobby-logon s3retest --lobby-chat
  "Hello from s3re" --exit-after-seconds 75` under the game lock, stops
  the server. The two server logs are compared per role (index, lobby)
  line by line, without the block numbers (how many messages share a block
  depends on the client's 250 ms timing); it also requires the logon, the
  joins of group 2, zone 100 and channel 1000, the server's chat note
  with the text, no server error lines, and "lobby-chat: sent" in both
  s3re.logs. Exit code 0 = PASS. Options: `--no-chat` (logon only),
  `--chat TEXT`, `--name`, `--seconds`, `--only original|ours` (one side,
  no comparison), `--build`, `--out` (default
  `build/x86/bin/<build>/lobby-check/`: `server-<mode>.log`,
  `s3re-<mode>.log`). Two game runs of ~1.5 minutes each.
- **`python tools/check_lobby.py --script tools/lobby_scripts/features.txt
  --features --coverage-log lobby:features`** (2026-12-11: PASS, server
  logs (index 13, lobby 244, peer 79 lines), 1,600 dump lines and the
  chat log identical; 292 replaced functions seen that no check reached
  before): the lobby features check. After the chat line the launcher's `--lobby-script FILE`
  (`src/s3re/tooling/lobby_script.cpp`, env `S3RE_LOBBY_SCRIPT`) runs the
  script's steps in the channel, one every ~1.5 s once the menu is idle:
  `say TEXT` (the chat edit, then the send button: chat lines and the
  client's chat commands `/help`, `/chatlog`, `/ignore`, `/unignore`,
  `/whisper`, `/w`, `/msg`, and the server's test commands `/s3re ...`,
  tools/lobby_server/README.md "Features"), `type` / `append`, `click
  help|whisper|ignore|send|private|invite|move1|move2|move4|menu1..4|create`
  (the dialog's buttons, also those of pages not shown), the member list's functors
  (`cell|selected|selection NAME`), `pick NAME` (writes the dialog's
  selected player +0x5e48, which S3.EXE never sets), `private-open NAME`
  (what the private chat button does once its checks pass),
  `private-say K TEXT`, `private-close K`, `modal-group NAME` (the
  create-group dialog's name and OK), `gcell N` (the group page's list
  cell), `box [N]` / `box? [N]` (click a message box's button; `?`: if
  one comes), `wait`, `pause MS` (no dump before the next step: for
  answers whose arrival time varies). Before each step it dumps the
  client's lobby state to s3re.log (`lobby-dump:` lines: the dialog's
  lists, slots and requests; under the session's lock the new chat log
  lines (backlog), every joined group with its fields, ids, images,
  players and subgroups, the ignore list, the private chats, the asked
  text). The check compares, besides the server logs (roles index, lobby
  and with `--features` peer), the `lobby-dump:` / `lobby-script:` lines
  and the chat log file the game writes for `/chatlog`
  (`Settlers3Ultimate/Chatlog.txt`, kept as `chatlog-<mode>.txt` without
  time stamps; the file is removed again, an older one restored), and
  requires "lobby-script: done". `--features` starts the server with
  `-features` (patch info, clan logon, the bot member). With `--script`
  nothing is written to `re/whole_game_calls.csv`; `--coverage-log
  SOURCE` copies our s3re.log to `build/coverage-logs/SOURCE.log`
  (`:` -> `_`) for recording the call counts later. Two runs of ~6
  minutes.
- **`python tools/check_lobby.py --script tools/lobby_scripts/coverage.txt
  --features --registry-guard --coverage-log lobby:coverage`**
  (2026-12-11): what features.txt leaves out. Script steps added for it
  (lobby_script.cpp): `char C` (the chat edit's `CEditControl::OnChar`
  with one character, `\xNN` allowed: OnEditActivated), `option
  K|none|all` (the games page's option boxes: LobbyDialog_OnOptionBox),
  `leave` (LobbyDialog_OnLeaveButton, which no button calls), `click exit`
  (the side menu's exit button: the script ends when the menus have left
  the lobby, "lobby-script: done (left the lobby ...)"), `modal-third`
  (the create-group dialog's third button). The script: the bot's bad
  messages 4, 5, 7, 8 (the base handlers CLMMessageHandler::OnMessage04/
  05/07/08) and 19, 40 (OnInvalidMessage), typed characters, the create
  dialog, leave, the option boxes, the message board (theme group
  `MessageThemesEnglish`, its topics, the move buttons: MoveSelection,
  GetTextMessage, CLMTextList), exit.
- **`--registry-guard`** (launcher; env `S3RE_REGISTRY_GUARD`,
  `src/s3re/tooling/registry_guard.cpp`; tooling, also with
  `--original`): S3.EXE's RegSetValueExA and RegDeleteKeyA imports are
  refused (ERROR_ACCESS_DENIED) and RegCreateKeyExA passes only for a key
  that exists; each refusal is logged ("registry-guard: ...", the value
  name, never the data). check_lobby.py `--registry-guard` (always on with
  `--logon-plan`) and in every check_lobby run a comparison of the game's
  registry keys before and after (sha256 of `reg query /s` of
  HKLM\SOFTWARE\WOW6432Node\BlueByte and the user's VirtualStore copy;
  only "unchanged"/"CHANGED" is printed; a change fails the check).
- **Logon failures: `python tools/check_lobby.py --logon-plan
  reject-char,cancel,status-cancel,error,error,error,create
  --server-option=-logon-plan=hold,version,no-servers,refuse:3
  --server-host localhost --password s3re --script
  tools/lobby_scripts/vanish.txt --coverage-log lobby:logon-errors`**
  (2026-12-11). The server's `-logon-plan` (tools/lobby_server/README.md,
  "Logon plan") fails the first attempts; the launcher's
  `--lobby-logon-plan LIST` (env `S3RE_LOBBY_LOGON_PLAN`,
  lobby_start.cpp) makes the attempts on the logon dialog: `reject-char`
  (a non-ASCII character into the name edit: Lobby_ShowMessage90159),
  `cancel` (the dialog's cancel: CLogonDialog::OnCancel, the main menu,
  then Internet again), `status-cancel` (log on; after 3 s the logon
  status dialog's Cancel: CLogonStatusDialog::OnCancel / Close), `error`
  (log on; the error box confirmed: CLobbyClientError), `create` (the
  create-player dialog: OK as shown (the name comes from the logon
  dialog, no password: "Please Enter a Password"), with the name set
  again (the same box), with a different repetition ("Password
  verification does not match."), each box confirmed, then the matching
  one: the run's logon as a new player). Lines "lobby-plan: ..." (compared).
  `--server-host localhost` makes the client resolve the server's name
  (gethostbyname). The script vanish.txt ends with `/s3re vanish`: the
  server closes its lobby socket, the client's receive fails and its
  session reports the lost connection (ReportConnectionError); the
  script confirms the boxes on the way out. The configuration changes on
  these paths are in memory only (Lobby_ForgetLogin, SetLobbyLogin);
  `Result(7)` (Lobby_ClearSerial, a registry write) is never used.
- **`python tools/check_lobby.py --script tools/lobby_scripts/coverage2.txt
  --features --registry-guard --coverage-log lobby:coverage2`**
  (2026-12-14, coverage round): the server's test commands `/s3re spam
  N`, `sync`, `syncbot`, `kickbot`, `addbot`, `kickme [sync]`
  (tools/lobby_server/README.md "Features"): 105 chat lines past the
  chat backlog's 100 (removeAt), a private chat closed because the bot
  left the channel (RemoveAt), a CSyncError from the bot's connection
  and our own player removed from group 500 (which `joinextra` put
  before the channel in the sorted joined groups: S3.EXE then drops the
  private chats of the group at the old index, the channel:
  RemoveAtChecked). HoldBackMessagesFrom was not reached (the same line
  from the server ends in a data error that closes the lobby
  connection). PASS 2026-12-14 (with the server of commit 9b4bca13;
  `syncbot` later moved to the open connection, see holdback.txt). The
  base handlers
  CLMMessageHandler::OnMessage06/09/11..16/18/20/21/25..28/30/32/33/35..38
  and vf05 are dead: CLobbySession (the only derived class, vtable
  0x65d01c) overrides every one of those ids, and Dispatch never calls
  slot 5; only ids 4, 5, 7, 8, 10, 17, 22..24, 29, 31, 34 reach a base
  handler (coverage.txt, features.txt).
- **`python tools/check_lobby.py --script tools/lobby_scripts/holdback.txt
  --features --registry-guard --coverage-log lobby:holdback`**
  (2026-12-14): `/s3re syncbot` with a private chat open: the bot sends
  the line on the open connection (a known player) in an unguaranteed
  block (Endpoint.SendUnguaranteed: the client hands out sequenced blocks
  with its take flag set, and a CSyncError there closes the connection),
  after a private line in a block whose id skips one
  (Endpoint.SkipSequenceID: the catch holds back only when the protocol
  has ids received ahead of sequence, IsIdle_606550 +0x170), for
  CPlayerProtocol::HoldBackMessagesFrom.
- **`python tools/check_lobby.py --logon-plan error
  --server-option=-logon-plan=close-index --seconds 200 --coverage-log
  lobby:index-closed`** (2026-12-14): the index server answers the first
  attempt's GetLobbyServerList by closing the connection. PASS
  (2026-12-14), but the client does not report the peer's close to its
  session (no OnConnectionClosed until it closes the connection itself),
  so GetLobbyServer's connection-lost branch was not reached: the logon
  status dialog waits in state 2 until its 80 s time-out (text 0x90062,
  "The lobby server could not be found"), the box is confirmed and the
  second attempt logs on. Note: without `--script`, check_lobby writes
  re/whole_game_calls.csv itself.
- **FTP runs: the lobby banner and patch downloads** (2026-12-11):
  `python tools/check_lobby.py --all-banners
  --coverage-log lobby:banner-<name>` and `python tools/check_lobby.py
  --patch patches/s3re-test-patch.txt --patch patches/s3re-test-patch2.txt
  --coverage-log lobby:patch`. The Go server also runs its FTP role on
  127.0.0.1:21 (the game always connects to port 21; the lock is taken
  before the server starts) serving `tools/lobby_server/testdata/ftp`
  (`--ftp-root`). Launcher options (tooling, also with `--original`):
  `--ftp-dir DIR` (env `S3RE_FTP_DIR`, `src/s3re/tooling/ftp_redirect.cpp`)
  wraps S3.EXE's imports CreateFileA, CreateDirectoryA,
  SetCurrentDirectoryA, RegCreateKeyExA and GetProcAddress (which hands
  out a wrapper for wininet's FtpGetFileA): every path that starts with
  `<game folder>Banner` or `<game folder>Patches` goes to `DIR\Banner` /
  `DIR\Patches`, and on a thread that downloaded into Patches the
  creation of the patch registry key (`g_ftpPatchesKeyPath`) is refused
  with ERROR_ACCESS_DENIED, so a downloaded patch is never registered and
  the game never runs it (CConsoleThread::RunPatches 0x407c30 would start
  Update.exe with it). The launcher refuses a `--ftp-dir` inside the game
  folder. Each redirected call is logged as "ftp-redirect: ..." (paths
  relative to DIR). `--lobby-patch` (env `S3RE_LOBBY_PATCH`, needs
  `--lobby-logon` and `--ftp-dir`): after the log-on click it answers the
  update question (text 0x90064) with yes and confirms every later
  message box with its first button, logging each box's text
  ("lobby-patch:"), through the game's error box for the refused patch key (Windows error 0x80070005, Registry.cpp line 48); after its button the menus stop in the original and in ours alike (seen 2026-12-11, not analysed), so the check expects that box and the run ends by `--exit-after-seconds`. The check gives each
  mode its own empty `<out>/ftp-<mode>` and compares, besides the server
  logs (now also the role `ftp`: every FTP command and answer), the
  "ftp-redirect:" / "lobby-patch:" / "lobby-script:" lines and the files
  that arrived (names and SHA-256; each must be a file the server
  served). `--banner FILE` (repeatable; `--all-banners`: every picture
  of `tools/lobby_server/testdata/make_banners.py` in its order, then a
  file the server does not have) generates the lobby script
  `<out>/banner-script.txt`: one server page visit per banner (`click
  menu1`, `pause 3000`, `banner NN-name`, `click menu2`, `pause 2000`).
  The lobby script step `banner [LABEL]` logs the dialog's banner (image
  id, value, URL), its download thread (done, error, status) and a hash
  of the banner surface (with `--screen-dump` also a BMP in
  `screens-<mode>/`). The server answers each visit's `GetImageList`
  with the next banner (a new image id), so the dialog downloads and
  decodes each in turn into the same `Banner.png`; the broken pictures
  end in LoadBanner's catch; the missing file ends the banner downloads
  of the run (the failed download thread is kept, so no new one starts).
- **`python tools/check_multiplayer.py --against-original`** (2026-12-10:
  PASS, all three comparisons identical over 1,500 ticks; about 12
  minutes):
  the two-instance LAN check (docs/history/lobby_server_plan.md step 5). Per pair
  (ours, then the original) the host `s3re_launcher [--original]
  --lan-host Host` and, once the host's waiting room is open (at the
  latest after `--join-delay`, 120 s), the guest `--lan-join Guest` (from
  `<build>-guest`, address 127.0.0.1), both with `--windowed` (side by
  side: host at 0,0, guest at `--guest-x` 960), `--stay-active --seed 127
  --trace-determinism --trace-skip-local-view --exit-after-ticks 1500` and
  `--exit-after-seconds` as a time-out, under one game lock. The menu
  tooling (`src/s3re/tooling/lan_start.cpp`) clicks LAN, TCP/IP, New Game,
  in the map selection the setup dialog opens by itself the random map
  (size 384) with the seed 4321 and OK, then the setup's OK (host) /
  Search for games, the game, and Join Game once the selection's request
  is done (guest), Ready in the waiting room (`OnReadyCell` 0x48d930 on
  the local player's row), and the host's Start (+0xa34, `OnStartGame`
  0x48c590) once every player passes CanStartGame's checks (logged per
  player while it waits; the tooling never closes open slots). Every 10 s
  a "lan: heartbeat" line says where it waits; a message box is logged
  with its text. PASS = host vs guest traces identical
  (`compare_traces.py`) on at least `--min-ticks` (200) common ticks for
  each pair, and our host's trace identical to the original host's. Logs,
  traces and `--dump-tick` world dumps:
  `build/x86/multiplayer/<mode>-<role>.log/.tsv/-world-N.bin`; the "lan:",
  "stay-active:", "menu-hang:" and "NET:" lines are printed. On PASS our
  pair's call counts (host and guest merged) go to re/whole_game_calls.csv
  as source `lan:tcpip-2p` (`--name`, `--no-record`). `--original` runs
  only the original pair; `--fullscreen` drops `--windowed` (fails: see
  below).
  - **`--lobby`** (2026-12-10: PASS against the original, all three
    comparisons identical over 1,500 ticks; about 12 minutes): the same
    two-player game set up through our lobby server: per pair the Go
    server (`tools/lobby_server`, built first unless `--no-go-build`) on
    two free ports, log `<mode>-server.log`; host `--lobby-server ...
    --lobby-logon Host --lobby-host`, guest `--lobby-logon Guest
    --lobby-join` (the guest's lobby socket gets 3344). The original's
    and our server logs were identical apart from the ports, the GUID
    and which client logs out first. Call counts as
    `lobby:tcpip-2p`.
  - **`--players N`** (2..4; 2026-12-10): N instances, the host and
    N - 1 guests, each guest from its own copy of the build folder
    (`<build>-guest`, `<build>-guest2`, ...: own s3re.log and trace),
    windows spread over `--guest-x`; the first guest starts when the
    host's waiting room is open, the others `--guest-interval` (30) s
    apart. The host gets `--lan-humans N` (launcher; tooling: team 1's
    players up-down raised by N - 2 before the setup's OK; the default
    setup has two teams of one human). Every guest's trace is compared
    with the host's. Call counts as `lan:tcpip-Np`. 3 players: PASS
    (ours, 1,500 ticks); 4 players `--against-original`: PASS (every
    guest = host for both, our host = the original's, 1,500 ticks;
    `lan:tcpip-4p`, 13,444 functions called). With `--lobby`: 3
    players PASS (ours; each guest logs on and joins from the channel).
  - **`--give-up TICK`** (2026-12-10): the first guest gets
    `--give-up-at TICK` (launcher; src/s3re/tooling/give_up.cpp: at that
    game tick the local player sends DestroyBuilding for each of its
    military buildings, like the demolish button). With no other
    military buildings left it loses: CheckGameEnd decides, Step sends
    0xfc / 0xfd and both clients report the end to the lobby (`--lobby`:
    a second GameStatus with the winner). Use with `--fixed-delay` for
    ours vs original (the commands' steps).
  - **`--fixed-delay N`** (launcher `--net-fixed-delay N` on both
    instances; tooling/net_schedule.cpp, also `--original`): commands run
    N steps after they were issued instead of at a step that depends on
    network timing (re/commands_lockstep.md, "Command steps in network
    games"), so ours vs original counts again with `--computers`.
    2026-12-10: `--against-original --computers 2 --fixed-delay 40
    --ticks 2000` PASS, all three comparisons, no "net-schedule: missed"
    line. The two request functions (0x46c3d0, 0x46c8d0) are hooked with
    S3RE_HOOK_ALWAYS for it, so their calls are no longer counted.
  - **`--windowed`** (launcher, tooling, also `--original`;
    `src/s3re/tooling/windowed.cpp`): two full-screen instances can't
    share DirectDraw's exclusive mode; the one behind loses every surface
    and can't restore it (CSurface::DDRestore -> DDERR_NOEXCLUSIVEMODE ->
    CAppNotActiveException), so a dialog its menus open (CGameSetupDialog
    after New Game) throws in its constructor and never appears (the
    first run, 2026-12-10 00:40). The windowed mode works at the COM level
    (CoCreateInstance detour, IDirectDraw2 / surface vtables patched, also
    after ddraw.dll is unloaded and loaded again): normal cooperative
    level, no mode switch (the window is resized, WM_DISPLAYCHANGE sent),
    the primary surface an RGB 565 system-memory surface shown with GDI
    on Flip / Blt / Unlock, WM_ACTIVATEAPP 0 swallowed, ClipCursor off.
    Behind another
    window DirectInput refuses the mouse (DIERR_OTHERAPPHASPRIO: an error
    box before the game starts), so the game is told that it is active
    before it creates its mouse. `--window-pos X,Y`, `--window-title T`.
  - **`--trace-skip-local-view`**: each instance keeps its own player's
    view in the world: the local player +0x2d2d4, command_attempts
    +0x2d2d8 (counts the waits for the network), tile bytes +0x09 (fog
    level), +0x0d (the local team's sight) and +0x0e..+0x0f (seen_object),
    the minimap image, the players' net_slot (Player +0x1c: -1 on the
    host, 0xff on a guest for a computer player), and (trace v6,
    2026-12-10) the whole map-effect table +0x14d2bc8: drawing an endless
    effect sets its duration to 0 in the world (MakeDrawRecord 0x544100),
    so it depends on each instance's view (found with a guest demolishing
    its castle: only the guest saw the effect). These are left out of
    the hashes (found by diffing the world dumps of host and guest:
    nothing else differed). Single-player checks hash them.
    `tools/diff_world_dumps.py --local-view` skips the same bytes.
  - **`--computers N`** (check_multiplayer.py; launcher `--lan-computers
    N`, host): before the setup dialog's OK the host raises team 0's
    players and computers up-downs (the team list +0x2a08, column 1 / 2)
    by N, so NewGame makes N computer players: their commands go through
    lockstep, the idle humans' don't. Call counts as `lan:tcpip-2p-Nc`.
    The comparison ours vs original (host) is then informational only:
    commands are announced with an execute step that depends on network
    timing, so two runs of the original differ too (2026-12-10: two
    original runs from tick 46 on; host = guest within each run). With
    two computer players both pairs kept host = guest over 3,000 ticks.
  - **The build checksum** (g_buildInfo, Win32::ChecksumModuleCode over
    S3.EXE's code in memory): the hooks' jumps made it differ from
    instance to instance, and the guest refused the host ("The host has a
    different version of the game"). ChecksumBlock now reads the code
    from a copy made before the hooks (`src/s3re/pristine_code.h`), in
    both modes: (3c44fe57, 3d439f21), the unmodified game's
    (`Win32Checksum_UnmodifiedGameCode`).
- **`--exit-after-ticks` shuts the game down normally** (WM_CLOSE to its
  windows, killed after 15 s if that hangs), so threads run their OnExit.
  When the watchdog kills it, s3re.log has "hang:" lines with EIP and the
  return addresses on every thread's stack (module+offset; s3re.dll
  offsets via `s3re.map`), and the "calls" lines are missing (they are
  written at DLL detach), so the checks record no call counts. Session 57:
  a Debug-build stack mismatch in CDrawer::PlayAmbientSounds made the
  game lose activation and StopThreads wait forever.

- **Menu runs (session 72, 2026-12-11):** `--menu-script NAME` (launcher;
  `src/s3re/tooling/menu_script.cpp`, also `--original`) clicks through
  the menus by a fixed script from the menu thread's Update hook
  (`savegame_start.cpp`), with the game's own button code
  (`CButton::Click` 0x41a9b0 on a dialog's button runs its functor and
  posts its result as a click does) and list functions. Each step waits
  for a menu state and screen (the current screen's vtable), idle (no
  message box, no modal dialog), with a message box or with a modal
  dialog, for 3 frames and 1.5 s (the menus update about twice a second),
  then acts; videos are skipped; every step is logged ("menu-script:"
  lines, a heartbeat every 10 s). Scripts: `menus` (load-game dialog with
  both tabs, campaign -> nation selection -> the Romans -> campaign
  dialog and back, credits, the option button twice with its message
  boxes, the online help with ShellExecuteExA intercepted (logged, fails:
  no browser opens), quit), `campaign` (the first Roman mission starts),
  `tutorial`, `load-save` (the load-game dialog's OnEntryChosen for
  `--menu-save NAME`, default "slot 1.sav"; LoadSaveGame only reads
  `Save\`), `single-player` (the single-player button, the modal map
  selection: Single tab, `--menu-map NAME` chosen with
  CMapSelectDialog::OnMapSelected, default "Beginner I", OK; the setup
  dialog's OK; the launch dialog's Romans race button and start; the
  briefing's start), `campaign-end` / `tutorial-end` /
  `single-player-end` (the same, finished with `--give-up-at` and
  `--finish-at`: the statistics, then the campaign dialog again or the
  main menu, quit), `game-end` (for a `-map` game with `--give-up-at` and
  `--finish-at`: the statistics dialog after the game, the main menu,
  quit). The script parks the mouse cursor in the bottom right corner of
  the screen first. `--exit-after-ticks` counts from the first tick with a
  menu script (as with `--load-save`).
  **`--finish-at TICK`** (tooling/give_up.cpp, also `--original`): at that
  tick the logic thread calls CLogicThread::FinishGame 0x53e720, as the
  "yes" of the in-game quit confirmation does: the game ends and the menus
  open with the statistics (CGameStatsDialog).
  **Screen hashes** (`src/s3re/tooling/screen_hash.cpp`, reusable):
  `HashDirectDrawSurface(surface, &hash, bmpPath)` hashes any DirectDraw
  surface (FNV-1a 64 over the visible pixel bytes, locked read-only through
  IDirectDrawSurface7), `LogMenuScreen(thread, label)` the menus' back
  surface (Menus::priv::CDrawer +0x90; the cursor is not in it) as
  "screen: LABEL HASH WxHxBITS"; `--screen-dump DIR` also writes each as
  `DIR\LABEL.bmp`. `tools/screen_lines.py` parses and compares the screen
  lines of two logs (usable from any check).
  **`python tools/check_menus.py [--scripts a,b] [--ticks N]`** runs each
  script with the original and with ours (both under one game lock,
  `--windowed` at 0,0) and compares the screen lines (same labels, same
  hashes) and, for scripts that run a game, the determinism traces
  (`--trace-determinism --fast --seed 4321`). Both runs must reach the
  script's end; the files under `Save\` are hashed before and after.
  `--original-twice` checks the screens' stability, `--screen-dump` keeps
  the BMPs, `--only original|ours` runs one side, `--dump-tick N[,N]`
  writes world dumps next to the logs (`tools/diff_world_dumps.py`).
  The `-end` scripts hash with `--trace-skip-local-view`: the give-up's
  demolition makes an endless map effect that the draw thread ends when it
  first draws it (MapEffect::MakeDrawRecord 0x544100), so with the building
  in view (tutorial, campaign) the map-effect table depends on timing
  (2026-12-11: ours vs original differed at tick 320 only, the dumps only
  in that table; two runs of the original and four of ours of
  campaign-end with dumps were identical). On PASS the ours log is
  copied to `build/coverage-logs/menu-<script>.log` (source `menu:<script>`;
  the script does not write re/whole_game_calls.csv). Logs and traces:
  `build/x86/bin/<build>/menu-check/`.
  **Real input (2026-12-11):** `--synthetic-input` (check_replay.py)
  never gave whole-game evidence for the input handlers: it moves the
  desktop mouse with SendInput while a *recording* is made with the
  original code, and the comparisons replay that recording, in which
  nobody clicks (the window's button handlers, the dialogs' controls and
  ProcessEvents' click paths never ran under our code). Instead,
  `src/s3re/tooling/input_inject.cpp` delivers real window messages
  inside the process: the game window is subclassed, and an injected
  message is sent (SendMessageTimeout, a registered private message
  carrying WM_MOUSEMOVE / WM_LBUTTONDOWN / ... / WM_KEYDOWN / WM_CHAR)
  to it and handed to the game's own window procedure on the console
  thread, as Windows dispatches it, so CSiedlerMainWindow's handlers
  (OnLButtonDown 0x45b630, OnKey, OnChar, ...) run and push the input on
  the console queue. Mouse points are game screen coordinates (the
  client point sent is the point minus the client origin, so
  ClientToScreen gives the point back; with `--windowed` too); while an
  injected message is handled GetMessagePos (a detour) answers the last
  injected point. From the first injection on, real mouse and keyboard
  messages to the game window are dropped and counted ("input: real
  input message ... dropped"), so the user's mouse cannot reach the
  game. Nothing is sent to the desktop. Also with `--original`.
  **Menu steps with real input** (menu_script.cpp): `MouseClick` (the
  middle of a control's rect, also a member control of it: an up-down's
  button, a dropdown's arrow), `MouseRight`, `ListBoxLine` (a visible
  line of a CListBox), `ListViewLine` (left, then right click on a line
  of a CListView), `Keys` (names), `Type` (WM_CHAR). Script
  `input-single-player`: single-player with every button clicked by the
  mouse, Tab / Shift+Tab in the map selection, its map list and player
  list, the setup's game name edit (keys, typing), team setup dropdown
  ("Teams", then "Map Defaults" again), team count up-down and team list,
  the launch dialog and briefing by mouse; then the game with
  `tools/input_scripts/single_player.txt` (2026-12-11: PASS, screens and
  traces over 400 ticks identical).
  **`--input-script FILE`** (launcher, `S3RE_INPUT_SCRIPT`;
  `src/s3re/tooling/input_script.cpp`): input in a running game at fixed
  ticks: lines `TICK ACTION ARGS` (TICK absolute or `+N` from the first
  tick seen), actions `move`, `click`, `dclick`, `ldown`/`lup`,
  `rclick`, `rdown`/`rup`, `drag P1 P2` (box selection), `key K...`
  (`ctrl+1`, `shift+x`, names), `keydown`/`keyup`, `type TEXT`, `note`,
  `msg MESSAGE WPARAM LPARAM` (2026-12-14: any window message, numbers
  with 0x for hex; `tools/input_scripts/window-messages.txt` sends the
  non-client mouse buttons, Alt+B, SC_KEYMENU and WM_SETCURSOR);
  points `X,Y`, `panel:C,R` (sidebar grid cell), `minimap:C,R` (grid cell from the
  minimap's origin: the buttons left of it, `minimap:3,3` the players menu) or `map:DX,DY` (from the
  map view's centre). The logic step hook sends the due lines before the
  step; since the console queue is the logic thread's ui_events, that
  step's ProcessEvents handles them, so the tick is fixed. A click into
  the sidebar while the save/load menu is open is skipped (a script never
  saves). Every action is logged ("input: tick T: ...", with the open
  menu, the selected building and the mouse position). Hit tests on the
  map use the draw thread's hit areas (PickHitArea), so what a click
  selects can depend on draw timing: compare with check_menus.py (traces)
  or replay a recording (`check_replay.py --input-script FILE`: live
  commands are dropped in a replay).
  **`--lan-warp`** (host of a lobby game, tooling/lan_start.cpp;
  `check_multiplayer.py --lobby --warp`): once, first in the waiting
  room, the host clicks the warp button (+0x9a0, CGameLaunchDialog::OnWarp
  0x48c820 -> CLobbyManager::StartGame 0x455340: the game goes into its
  lobby option group, CreateGroup / UpdateGroup).
  (2026-12-11: `check_multiplayer.py --against-original --lobby --cells
  --warp --ticks 300 --no-record --coverage-log lobby:warp` PASS: host =
  guest and ours = original over 300 ticks.)
  `check_multiplayer.py --coverage-log SOURCE` copies our instances' logs
  to `build/coverage-logs/SOURCE-<role>.log` on a pass.
  **`--lan-kick`** (host): kicks the first synchronized guest with its
  remove-player cell, then closes the waiting room with Cancel
  (`check_multiplayer.py --against-original --kick --clan --seconds 90`; `--clan`:
  **`--lan-clan`**, the game setup's clan button, so the guest's team is
  found by its clan).
  **`--lan-cells`** (host of a LAN game, tooling/lan_start.cpp;
  `check_multiplayer.py --cells`): once, in the waiting room, the host
  clicks the Romans race button and, on the first open slot, the
  close-slot cell twice and the remove-player cell twice
  (CGameLaunchDialog 0x48cfd0 / 0x48c8b0), logging the slot types before
  and after. A one-button report box shown meanwhile is confirmed (a
  lobby game set up with the defaults is a ladder game: closing or filling a slot is refused with
  text 0x90138; OnRemovePlayerCell still calls
  CLobbyManager::UpdateGameGroup after it). With `--lobby` the guest gets
  no `--lan-cells` (its team cell only shows the ladder refusal). A guest with `--lan-cells` (check_multiplayer.py `--cells`
  passes it to the first guest) uses its own row with real input
  (window messages, "Real input" above) before it is ready: a click on its
  team cell (OnTeamCell 0x48d9e0: RequestParty for its own team), a click
  into its chat cell, "hi s3re!" and a backspace typed there (OnChatCell
  0x48d620 -> Dirk::CPlayer::TypeChatKey 0x49f750); "lan: join: cells:"
  lines.

  **`--lan-team-switch`** (guest of a LAN game, tooling/lan_start.cpp;
  `check_multiplayer.py --team-switch`, first guest; coverage round
  2026-12-14): before it is ready, the guest calls the team cell functor
  (OnTeamCell, as `--lan-cells` calls the host's cells: a real click on
  another player's row does not reach it) for the first row of another
  team (RequestParty with that team: NextRequestStamp; on the host
  ResolveTeamRequests moves it: MissingFreeSlots, TakePlayer /
  AddWaitingPlayer, PlaceWaitingPlayers), waits until its team changed
  (at most 4 tooling rounds of about 10 s), then asks for its own team
  again the same way ("lan: join: team switch:" lines). A player only
  moves into an open slot, and the default two-player setup has none, so
  check_multiplayer passes the host **`--lan-open-slot`**: team 0's
  players up-down + 1 before the setup's OK, and once every filled slot's
  player is ready the open slots are closed (OnCloseSlotCell) so the game
  can start. After the switch the guest types 120 characters into its
  chat cell (real input; TypeChatKey keeps the last 100, but its cut,
  std::wstring::erase, did not run on 2026-12-14: probably the edit's
  own length limit). 2026-12-14: `check_multiplayer.py --against-original
  --team-switch --host-ticks 500 --ticks 900 --no-record --coverage-log
  lan:team-switch-host-leaves` PASS (host = guest for both, our host = the
  original's over 500 ticks; the guests differ from tick 567 on, after the
  host left).
  **`check_multiplayer.py --host-ticks N`**: the host gets
  `--exit-after-ticks N` (a normal shutdown, it leaves the session), the
  guests play on to `--ticks`: the player-left path on the guests
  (UpdatePlayerPresence -> BroadcastCorrectExecuteTo -> CorrectExecuteTo;
  a new time server, OnNetNewHost). Host vs guest is compared on the
  host's ticks; our guest vs the original guest is printed as
  informational only (the step at which a guest notices the host leaving
  depends on timing).
- **Input-script action `open-save-list`** (tooling version 34, coverage
  round 2026-12-14): the one allowed click while menu 7 is open: in a
  single-player game on menu 7's first page, its "save" button (panel
  20,25), which only reads the slots' captions and shows the slot list
  (page 2, CDrawer::PanelCaption); clicks on the slot list stay blocked.
  `tools/input_scripts/save_list.txt` opens menu 7 (panel 3,100), the
  list, and leaves with key a; `check_scripted.py scripted:save-list
  --compare "input:" -- --random-map 384 --seed 1234 --exit-after-ticks
  150 --input-script tools/input_scripts/save_list.txt` (2026-12-14:
  PASS, traces identical over 150 ticks, Save\ unchanged; PanelCaption
  32 calls).
- **`check_multiplayer.py --compare-guests`** (with `--host-ticks`): our
  guest's trace must equal the original guest's; give the guests a
  `--ticks` that ends them before the dropped host becomes a computer
  player ("Neuer Computer 0 bei step N", N depends on timing; 509 / 512
  on 2026-12-14, the traces then differed from tick 567). 2026-12-14:
  `--against-original --host-ticks 500 --ticks 540 --compare-guests
  --coverage-log lan:host-leaves-540` PASS (our guest = the original's
  over 540 ticks, with the leave and OnNetNewHost on the guest).
- **The system layer** (2026-12-25): `python tools/check_platform.py [formats|sound|window]` compares SDL and the C++
  library with Windows' functions (real keys, mouse, screen: about 40 seconds under the game lock);
  `platform_fonts_check.exe`, `portable_drawing_check.exe` (letters, texts), `portable_files_check.exe` (files) and
  `portable_system_check.exe` (text conversion, sorting, the registry) in `build/portable/bin/`.
- **What the original did, kept for good** (2026-12-28, `docs/cleanup_plan.md` step 4): `evidence/` in the main checkout, not
  committed (the pictures show the original's art). `python tools/evidence.py collect` copies the original's traces, pictures and
  menu runs there from every checkout, `check` compares all files with their SHA-256, `pack FILE` makes one archive. `simulate.py`,
  `check_screens.py` and `check_menus.py` look there first; pictures of an older tooling version count too.
- **All sets of pictures:** `python tools/check_all_screens.py --portable [NAME...]` (`--list`; `--only-original` makes what is not kept yet).
- **Pictures of a running game** (2026-12-24): `python tools/check_screens.py [--host]
  [--build x64/Release] [--map M | --save "slot 1.sav"] [--script FILE] [--ticks N]
  [--runs N]` runs an input script with the
  original and with ours and compares the pictures its `screen LABEL` lines take
  (hash in the log, BMP in `<bin>/screens-<side>/`); `--original-twice` shows what
  depends on the real time. The original's pictures are kept in `build/screen_cache`, for good in `evidence/`
  (`--no-cache` makes them again). Scripts: `tools/input_scripts/screens.txt` (default),
  `panels.txt` (every page of the side panel, `--ticks 480`), `resolutions.txt` (all three
  resolutions, `--ticks 760`), `units.txt` (selected units: specialists, mages, soldiers, stored
  groups, hold position, move orders; `--ticks 660 --save "slot 1.sav"`), `statistics_screens.txt`
  (the statistics and area menus, `--ticks 700 --save "slot 1.sav"`) and `buildings.txt` (the window of every building type and
  construction sites, `--ticks 1000 --save "slot N.sav" --runs 3`).
  **Things no short game has** (2026-12-25, `src/s3re/tooling/showroom.cpp`): the actions `make-building T
  [STAGE]` and `make-unit T [N]` make buildings and settlers with the game's own functions, `play-as RACE|N`
  changes the local player, `reveal 1` shows the map, `view-terrain`, `view-unit`, `view-job`, `view-effect` and
  `view-tile` move the camera, `survey` logs what there is. A settler only one race has (24..29, 38, 45..47)
  made for another race crashes the original's draw thread (0x5fcdfb, no picture for it). The kind of game:
  `--random-map 384,0 --computers 1 --goods high --race R` with `race_R.txt` (every building of the race, its
  sites and side panel, `--ticks 1330`), `race_units.txt` (all settlers, a battle, ships, the fog's edge,
  `--ticks 780`) and, with `--spell-test 300`, `race_spells.txt` (`--ticks 840`); `player_actions.txt` (minimap,
  placing, work areas, all resolutions, `--ticks 800`; its `place-*` pictures need the action
  `settle`, as MarkBuildingSite works out a sixteenth of the marks per drawn frame); `trade_routes.txt` (`--seed 1234 --trade-test 100
  --ticks 2650`); `modifier_keys.txt` (Shift, Ctrl and Alt with the mouse, Tab, F12; `--ticks 1610`); `landscapes.txt` (every terrain; `--map 'Map\MULTI\640-6-Desertstorm.map'` has all of them,
  `--ticks 500`); `mission.txt` with `--mission N` (a campaign mission through the menus, `--ticks 200`).
  **Two runs of the original differ too** (2026-12-25, `buildings.txt`: 3 of 61 pictures):
  water and plants move with the clock and only parts of the picture are redrawn, so it
  matters which frames were drawn. `--runs N` therefore compares with up to N runs of the
  original (a pixel must be as in one of them) and repeats ours for the pictures that
  still differ; a real difference shows in every run. The action `screen` first has the whole
  terrain and the side panel drawn anew: otherwise the picture depends on what was drawn
  when (terrain transitions, the panel's numbers). `settle` waits until the marks for good places
  are worked out (sixteen drawn frames); put it before a picture or click that depends on them. Move the mouse off the panel
  in the tick of a click: when a tooltip appears depends on the real time.
  `--portable [PROGRAM]` compares the portable program (`docs/portable_plan.md`) instead: it is
  started directly, its settings are a file in the pictures' folder, its options the same
  environment variables as everywhere (`S3RE_WINDOWED=1`, `S3RE_MENU_SCRIPT`, ...).
- **Menu script `cancels`** (`check_menus.py --scripts cancels --seconds
  120`; coverage round 2026-12-14): the single-player dialogs' Cancel
  buttons: the map selection's (back to the main menu: the setup dialog
  that opened it closes too), the setup dialog's (main menu), the launch
  dialog's; the script ends after the last one, `--exit-after-seconds`
  ends the run (so
  always pass `--seconds`: it idles in the main menu until then).
- **Menu script `leftovers`** (`check_menus.py --scripts leftovers`): the
  map list's scroll bar with the mouse, the game setup's type buttons, the
  screen after a campaign's last mission, the credits with the end of
  their music (`src/s3re/tooling/menu_script.cpp`); no game runs.
- **The game's `-record` / `-play` (event file, coverage round
  2026-12-14):** `check_scripted.py NAME -- <launcher args> -- -record`
  writes `siedler3.evt` into the game folder (the working directory;
  CNetBounceThread: CEventFile Open (write), WriteEvent, SetHeaderValue,
  Close), a second run with `-- -play` reads it (Open (read), ReadEvent;
  the file's commands are added to the live ones, the same in both runs).
  Delete `Settlers3Ultimate\siedler3.evt` afterwards.

## Determinism, recording and replay

- **Unattended determinism check:** `python tools/check_determinism.py
  [--ticks N]`. It opens the game window, so the user's screen is busy
  while it runs (with `--fast` about 10 s per 1,000-tick run, mostly
  loading; about 1 minute per 1,000 ticks with `--no-fast`).
- **Recording and replaying commands:** `--record-commands FILE` records
  every command; `--replay-commands FILE` replays a recording instead of the
  live commands. Recordings (format in `src/common/recording_format.h`)
  store the game seed, the map and the random-race setting (version 3+ also
  the `--random-map` setup). **Recordings are committed, as text** (user
  decision 2026-11-22): format version 4 (`s3re-recording 4`, one line per
  command: step, then the message bytes as hex; `#` comments), extension
  `.s3rec`, in the top-level `recordings/` (list and provenance in
  `recordings/README.md`; traces `.tsv` there are gitignored). The DLL
  writes v4 and flushes every line; all readers still read the binary
  versions 1-3 (`tools/command_log.py convert IN OUT` turns them into v4;
  `python tools/test_command_log.py` tests the formats). Tools take a path
  or a name in `recordings/` (`--recording scripted-seed127`). Whole-game
  sources are `replay:<name without extension>`. The launcher
  starts the replay with that seed and map (an explicit `--seed`/`-map`
  must agree) and the DLL stops the game (exit code 3) if the running game
  doesn't match. Old version 1 recordings need `--seed` and `-map`, or
  `tools/command_log.py upgrade`. `python tools/check_replay.py`
  checks record/replay unattended (replay identical, and a recording with one
  command removed must diverge); add `--synthetic-input SEED` to have
  `tools/synthetic_input.py` play the recorded game with random mouse input
  (SendInput; it only acts while `S3.EXE` is the foreground window).
  `tools/command_log.py list FILE` shows a recording. `--log-commands` logs
  every command to `s3re.log`.
- **UI state lives inside the world object.** Camera position, selected
  menu, overlay marks on map tiles, a scratch buffer shared by the UI and
  the simulation, and a few more change with mouse input and are not
  repeated by a replay. The determinism trace leaves them out of its hashes;
  each excluded field and the code evidence for it is listed in
  `src/s3re/tooling/trace/determinism.cpp` (keep `tools/diff_world_dumps.py` in
  sync). To find new ones: `--dump-tick N[,N...]` in both runs, then
  `python tools/diff_world_dumps.py A.bin B.bin`, then check the writers in
  the code before excluding anything.
- **A replay only makes sense in the game it was recorded in.** With
  another seed the recorded commands run in a different game, which can
  even crash the original (e.g. buildings of the wrong race). Recordings
  now carry their seed and map (see above).
  `recordings/scripted-seed127.s3rec` was recorded with seed 1234 (127 was
  the synthetic-input seed); it was upgraded to version 2 and converted to
  version 4.
- **Recording a whole game played by the user:** `python
  tools/play_game.py` (defaults: 768 random map, 2 computer players, high
  goods, random seed, `--original`, normal speed, trace on; takes the game
  lock for the session; `--map NAME` plays a map of the game instead, e.g.
  `--map M704-2-Longrun`: the launcher's `--race`/`--goods`/`--computers`
  also work with `-- -map FILE`, stored as recording setup flags 2,
  `kSetupMapOptions`) writes `recordings/NAME.s3rec` (+ `.s3rec.tsv`
  trace and `.log`, both gitignored). User guide: `docs/recording_a_game.md`.
  Commands are flushed per command; quitting or closing the window ends the
  recording. F12 (the game's fast-forward, `g_stepCountdown` += 882) is a
  UI event that a recording can't contain; the recorder logs a warning.
  Single-player saving is not a command (ProcessEvents) and doesn't affect
  the recording.

## Scripted checks of rare game paths (2026-12-11)

Tooling that makes a running game do what no recorded game reached, in
original mode exactly as in ours (it runs on the logic thread after a step,
from the CLogicThread::Step hook, and reads only the deterministic world),
so that the original and our code can be compared on it.

- **`--spell-test TICK`** (S3RE_SPELL_TEST; `src/s3re/tooling/spell_test.cpp`,
  tooling version 23). **It changes the game:** at the first step that ends
  with g_gameTick >= TICK every active player gets mana 1,000,000 (Player
  +0x8c) and two priests (SettlerType::Mage, made with the game's
  CGameData::CreateSettler 0x50c9e0 on the first free land tile 4..14 tiles
  from its home, and from the next player's home; "home" is the castle,
  else the first tower, else the start position: random maps start
  without a castle); a spell that needs the forward priest gets a fresh one
  made the same way just before its cast (the first one rarely survives in
  enemy land); then at
  TICK + 10 + 30 * slot each such player sends CastSpell (21) for spell slot
  0..7 of its race, pushed on the logic thread's queue like the UI's
  commands (so the recorder records them). Targets: the enemy castle for the
  spells on enemies around the target (10, 11, 15, 24, with the forward
  priest); the own castle with the forward priest for 13 (TeleportEnemies)
  and 28 (GoodsBan); the nearest water / tree / crop tile for AddFish /
  BurnTrees / GrowCrops; the own castle otherwise. Then (tooling version
  24) a catapult battle at TICK + 250, for the catapults' shots
  (SoldierShoot, MapEffects::SpawnProjectile0/1/2 by the shooter's race):
  each such player gets a "defender" catapult (made with the game's
  CGameData::CreateSevenTileUnit 0x50dd20, on the first place 6..12 tiles
  from its home where all seven tiles are free) and an "attacker" 12..16
  tiles from the enemy's defender (SoldierShoot only shoots at targets at
  least 10 tiles away, Amazons 3, and the attack stops walking within the
  race's range, S3.EXE 0x659db0: 28, 32, 36, 17), which gets
  SetSettlerGroup (3) + MoveUnits (9) to the enemy's defender (Amazons,
  whose gongs only attack buildings: to the enemy's home) at the first
  step after it left job 0 (MoveUnits skips a settler in job 0, which a
  new settler keeps for tens of ticks). "spell-test:" lines in s3re.log
  (priests, targets, mana, catapults, every 50 ticks the attackers' state).
  The tooling runs before the determinism trace's row of the step (the
  CLogicThread::Step hook calls the tooling, then the trace): with the trace
  first, the priests' random numbers showed up in an extra row for the same
  tick whenever the next step did not advance the tick, which depends on
  timing (one original run had it, the other runs not).
  **`python tools/check_spells.py`** runs, per race (`--races`, default all
  four: you that race on a random map `--map-size` 384 with `--computers` 1,
  high goods, `--seed` 1234, `--spell-tick` 300, `--ticks` 1200), the
  original and ours with `--spell-test` and `--record-commands`; PASS when
  the traces are identical (with `--trace-skip-local-view`: the map-effect
  table depends on drawing, MakeDrawRecord, and two runs of ours differed
  there once the spells' effects existed), both recordings hold the same
  commands at the same steps (bytes 3 and 9..11 left out where they are
  uninitialized stack bytes, i.e. except PlaceBuilding 9..10 and CastSpell;
  also PrioritizeSite's bytes 6..7, the known difference of
  AI::SendPrioritizeSite: 00 00 in the original, 0xcc 0xcc in our Debug
  build) and every player cast 8 spells. 2026-12-11: **PASS for all four
  races** (you that race vs one Asian computer, 1,200 ticks); together the
  four runs call every spell handler and helper of GodlyEvents.cpp.
  With the catapult battle (tooling version 24) all four races PASS again
  (same seed and ticks): CreateSevenTileUnit 4 calls per run, the shots
  call MapEffects::SpawnProjectile with the shooter's race as the kind
  (Roman run: SpawnProjectile0 and 2, Egyptian run: 1 and 2, Asian run: 2;
  the Amazons' kind 3 goes to 0x545860), FindNearbyOwnCatapult once. The
  Amazon run sends RevealMap (0xf1) when its RevealMap spell ends; its
  bytes 4..7, which nothing reads and the original never writes, are left
  out like the other unwritten bytes (the original had cc fc ea 07).
  `--map FILE` runs a map file's own players instead: Map\SINGLE\Goldrush.map
  (3 players, races 3, 2, 2; tooling version 23, before the catapults)
  PASSES too, and its map load calls CreateSevenTileUnit 2 and
  SpawnSettlersOnWater 1 (its catapults and ship); coverage log
  `spells_Goldrush-seed1234.log`. It prints the spell functions
  our run called and copies our s3re.log to
  `build/coverage-logs/spells_<race>-<size>-seed<N>.log` (listed in
  `build/coverage-logs/index.tsv` with the source name
  `spells:<race> random <size>,0 seed <N>`); it never writes
  re/whole_game_calls.csv.
- **`--save-at TICK --save-dir FOLDER`** (S3RE_SAVE_AT / S3RE_SAVE_DIR;
  `src/s3re/tooling/save_at.cpp`, tooling version 23): at the first step
  that ends with the tick >= TICK (counted from the savegame's start tick
  with `--load-save`) the game saves itself through its own functions at
  their S3.EXE addresses, as the save menu and the multiplayer save
  commands do: SaveGameToSlot (single player, slot 3), ReadSaveSlotInfo
  for the eight slots (the captions, logged), SaveGameToSlot (multiplayer)
  + CommitMultiplayerSave, SaveGameToSlot (multiplayer) +
  DiscardMultiplayerTempSave. For the time of these calls g_gameFolder
  (0x7a7c80, the prefix of every path they build) holds FOLDER\, so the
  files go to FOLDER\Save\ (`slot 3.sav`, `Multi\<GUID>.mps`) and the game's
  Save folder is never touched. The launcher refuses `--save-at` without
  `--save-dir` and a folder under the game folder. Nothing in the
  simulation changes; ReadSaveSlotInfo's chunk cache draws CRT rand()
  numbers on the logic thread (as the save menu does), the same in both
  modes. "save-at:" lines in s3re.log.
  **`python tools/check_save_during_run.py`** (`--from "slot 1.sav"`
  default, or `--random-map SIZE,SYM --seed N --computers N`; `--save-at`
  100, `--ticks` 300, `--load-ticks` 300): the original and ours play the
  same game and save at the tick into `build/x86/bin/<build>/save-during-run/`;
  PASS when the traces are identical, the "save-at:" results are equal (the
  captions' dates left out) and the saved files are equal chunk by chunk
  outside the masked bytes, and both saved `slot 3.sav` loaded back
  (`--load-save`, each with its own code) give identical traces too.
  `tools/savegame_diff.py A B` is the file comparison: checksums, chunk
  list, decoded bytes; masked are only bytes the game never writes or that
  differ by nature: chunk 0 the save time and the bytes after the map
  name's zero, chunk 1 +0x22..+0x23, +0x30 (g_lastDrawnTick 0x7dfd4c, the
  tick of the last PrepareDrawData fill, which the draw thread's timing
  decides: it was the only difference in the first run from "slot 1.sav")
  and the player names' bytes after their zero, bit 0x80 of each tile's
  draw_flags in the tile rows (the "redraw" bit drawing clears, skipped by
  the trace too: 7 tiles differed on the random map), chunk 0x14 byte +0xb of each player record and the records past the
  count (the original's stack bytes), chunk 0x1a +0x22..+0x23 and, for a
  new game, the GUID (re/file_formats.md "Verified savegame writer").
  `--original-twice` compares two runs of the original instead.
  2026-12-11: **PASS** from "slot 1.sav" and "slot 2.sav" (704 x 704,
  save 100 ticks after the start, 300 ticks) and on random map 384 seed
  1234 with 2 computers (save at tick 400, 700 ticks): traces, results and
  both files (`slot 3.sav`, `Multi\<GUID>.mps`; `temp.mps` gone after the
  discard) equal outside the masks, the loaded-back games identical over
  300 ticks; SaveGame 3 calls, SaveGameToSlot 3, ReadSaveSlotInfo 8,
  CommitMultiplayerSave 1, DiscardMultiplayerTempSave 1 per run. The
  check also guards the game's Save folder (hash and backup as
  check_save.py, plus every file's size and time). Coverage logs as
  check_spells.py: `save-during-run_<game>.log`, `save-load-back_<game>.log`.
- `check_save.py --no-record` skips the merge into re/whole_game_calls.csv.
- **`python tools/check_scripted.py NAME [--compare PREFIX] [--require
  TEXT] [--expect-exit N] [--no-trace] [--min-ticks N] [--only
  original|ours] -- <launcher arguments>`** (2026-12-11): the generic
  original-against-ours check for one launcher command: both runs under
  one game lock, `--windowed` at 0,0 (`--fullscreen` drops it), with
  `--trace-determinism` (unless `--no-trace`) and `--exit-after-seconds`
  (`--seconds`, 300); PASS when the traces are identical, the s3re.log
  lines starting with each `--compare` prefix are identical in order
  (long hex numbers masked), the exit codes are equal (or `--expect-exit`)
  and Save\ is unchanged. On PASS our log goes to
  `build/coverage-logs/NAME.log` (`:` -> `_`); it never writes
  re/whole_game_calls.csv. Logs: `build/x86/bin/<build>/scripted-check/`.
- **`--fault KIND[,KIND...]`** (launcher, also `--original`; S3RE_FAULT,
  `src/s3re/tooling/fault_inject.cpp`): a system call of the game fails
  so its own error paths run; only S3.EXE's import slots change. Kinds:
  `mci-open` (MCI_OPEN answers MCIERR_INVALID_DEVICE_NAME: ThrowMCIError,
  CMCIException, caught by CCDAudio::Init; the game goes on without CD
  music), `dsound-create[:N]` (the N-th and later DirectSoundCreate answer
  DSERR_NODRIVER: CDirectSoundException, caught by DetectDirectX /
  CSoundData::Open, no sound), `mm-timer[:DELAY]` (no waitable timers, so
  every CTimer uses timeSetEvent; the first one with DELAY ms, default 64
  = the logic thread's tick timer, answers 0: ThrowMMError in
  CLogicThread::OnStart, nobody catches it, CThread::
  HandleUnhandledException -> CWindowedApp::OnException -> CApplication::
  HandleUnhandledException shows the "Error!" box ("Multimedia Error #0 at
  iTimerId != NULL, file ...Synchronize.cpp, line 389") and exit(-1)).
  `seh-timer[:DELAY]` (2026-12-14: like mm-timer, but the failing
  timeSetEvent raises an access violation, "read from 0x10": the SE
  translator throws a CStructuredException (constructor, Describe,
  RecordExceptionInfo appends to `errorlog.txt`), CThread::Execute catches
  it, the "Error!" box, exit(-1)), `dd-display-mode` (2026-12-14, needs
  `--windowed`: the first IDirectDraw2::SetDisplayMode answers
  DDERR_UNSUPPORTED: CConsoleThread::EnterState throws a
  CDirectDrawException, uncaught, the box describes it with GetDescription
  / ErrorCodeToString, exit), `dd-pixel-format` (2026-12-14, needs
  `--windowed`: every Lock of the front surface reports RGB 444; meant
  for CGraphicsData::Open's ASSERT on the format, but the graphics file
  names carry the format, so Open throws CFileNotFound first: "File
  siedler3_00.f00f0f.dat not found!", exit), `dd-overlay-caps`
  (2026-12-14, needs `--windowed`: IDirectDraw::GetCaps claims overlay
  support; with the registry preset gdi-mouse-off CDrawer::InitSurfaces
  then creates the overlay cursor (CMouseSurface::Create,
  COverlaySurface::Create), which DirectDraw refuses
  (CDirectDrawException); its catch hides the cursor, and
  COverlaySurface::Hide -> DDUpdateOverlay on the never-created overlay
  reads address 0: a CStructuredException, the box, exit -1, on both
  sides), `dd-restore` (2026-12-14, with `--windowed --focus-loss`: the
  first Restore of a lost surface answers DDERR_NOEXCLUSIVEMODE, so
  CSurface::DDRestore throws a CAppNotActiveException, which the draw
  thread's Step catches and deletes), `heap-alloc[:BYTES]` (2026-12-14: the first HeapAlloc of exactly
  BYTES, default 22258992, the world's block, answers null: CLogicThread::
  OnStart's ThrowOutOfMemory, COutOfMemory, uncaught, the box, exit),
  `co-create-guid` (2026-12-14: the first
  CoCreateGuid answers E_FAIL: GameSettings::NewGame throws through
  ThrowHResult, uncaught, the box, exit), `registry-copy` (the game's
  registry key is a copy, `--registry-setup` below), `box-no` (2026-12-14, no failure: MB_YESNO
  boxes are answered IDNO, for RunPatches' question below).
  With any kind the MessageBoxA import is wrapped: each box is logged
  ("fault: box 'CAPTION': 'TEXT' (style ...)") and answered IDOK unseen
  (box-no: IDNO for MB_YESNO).
- **`check_scripted.py --registry-setup PRESET[,PRESET...]`** (2026-12-14,
  `tools/registry_copy.py`, with the launcher's `--fault registry-copy`):
  the game's key (HKLM, not writable without administrator rights; S3.EXE
  reads it directly, the user's VirtualStore copy was not used in a test
  run) is replaced by a copy: before each run the check copies HKLM's
  `SOFTWARE\WOW6432Node\BlueByte\Siedler3` tree to
  `HKCU\Software\s3re-registry-copy\BlueByte\Siedler3` and adds the
  presets' values; the fault kind makes the game's RegOpenKeyExA /
  RegCreateKeyExA of `HKLM\SOFTWARE\BlueByte\Siedler3...` open the copy
  ("fault: RegOpenKeyExA ... -> the copy"), so the game's writes land
  there too; the copy is removed after the runs ("registry copy:
  removed"). Presets: `patches` (an "Index Server" value name, read by
  GameConfig::ReadSettings through GetValueCount / GetValueInfo /
  EnumValue; Patches with InPatch 1, KeyName "5" and sub keys 5, 6
  (not installed, PatchId / Version 1, files that do not exist) and 7
  (installed): RunPatches asks MB_YESNO, with `--fault box-no` IDNO, then
  DeleteDonePatchKeys marks and deletes 5 and 6), `gdi-mouse-off`
  (General\GDIMouse 0: CDrawer::InitSurfaces tries the overlay mouse,
  Dirk::CMouseSurface), `no-alpha` (General\NoAlpha 1, which clears the
  config bytes +0x5a, +0x5b, +0x5d: a flipping primary, CPrimaryFlipSurface,
  and the dithered shadows, ShadowSpan_Dither). `python
  tools/registry_copy.py show` lists the copy (serial values hidden).
- 2026-12-14 results (cov-errors, Debug, original against ours, all PASS):
  `scripted:registry-detach` (`--registry-setup patches,gdi-mouse-off
  --compare "fault:" -- --fault box-no,registry-copy --fast --seed 4321
  --exit-after-ticks 300 -- -map Map\MULTI\384-2-Lakes.map -detach`;
  300 ticks, traces identical; the game's `-detach` makes DetachMemory
  run for the graphics, sound and module), `scripted:no-alpha`
  (`--registry-setup no-alpha`, `--fault registry-copy`, otherwise the
  same; 300 ticks), `scripted:fault-seh-timer` / `fault-dd-display-mode`
  / `fault-co-create-guid` / `fault-dd-pixel-format` / `fault-heap-alloc`
  (`--no-trace
  --compare "fault:" -- --fault KIND -- -map Map\MULTI\384-2-Lakes.map`;
  exit -1 on both sides, the same box text), `scripted:overlay-mouse`
  (`--registry-setup gdi-mouse-off --no-trace --expect-exit -1 -- --fault
  registry-copy,dd-overlay-caps -- -map ...`).
  Round 2 (2026-12-14, PASS): `scripted:window-messages` (`--compare
  "input: tick" -- --input-script tools/input_scripts/window-messages.txt
  --fast --seed 4321 --exit-after-ticks 200 -- -map ...`; 200 ticks,
  traces identical; compare "input: tick", since the subclass line names
  the thread id), `scripted:fault-dd-restore` (`--compare "fault:"
  --require "focus-loss: every surface" -- --fault dd-restore
  --focus-loss 100,1500 --fast --seed 4321 --exit-after-ticks 1500 --
  -map ...`; 1,500 ticks). `scripted:no-alpha-ai` (no-alpha on a
  `--random-map 448,0 --computers 3` game, 4,000 ticks) passed but did
  not reach the masked spans (MaskedSpan16_Level*). Not reachable in a
  run: CWindowBase::Destroy (CGameAppDraw::Shutdown runs, but the window
  is not the application's own, +0x40 = 0).
  Checks: `check_scripted.py fault-mci-open --compare "fault:" -- --fault
  mci-open --fast --seed 4321 --exit-after-ticks 300 -- -map
  Map\MULTI\384-2-Lakes.map` (likewise `dsound-create:1`), and
  `check_scripted.py fault-mm-timer --compare "fault:" --no-trace
  --expect-exit -1 -- --fault mm-timer -- -map Map\MULTI\384-2-Lakes.map`.
- **`--focus-loss TICK[,MS]`** (launcher, needs `--windowed`, also
  `--original`; S3RE_FOCUS_LOSS, `src/s3re/tooling/windowed.cpp`): at the
  first logic step ending at tick >= TICK a helper thread posts
  WM_ACTIVATEAPP 0 to the game window (let through once), MS ms later
  (1500) WM_ACTIVATEAPP 1; once the game handled that, every DirectDraw
  surface and DirectSound buffer counts as lost: IsLost answers
  DDERR_SURFACELOST until Restore; Lock / Blt / BltFast / Flip answer it
  once; sound buffers' Play / Lock / SetVolume answer DSERR_BUFFERLOST
  once, Restore clears (DirectSoundCreate wrapped through the
  GetProcAddress import). The game's CheckResult then restores
  (CDirectDraw::RestoreLostSurfaces -> CDrawer / CGameDrawer::RestoreSurfaces
  -> RestoreIfLost -> DDRestore; CSoundEffectBuffer::Restore ->
  CSoundEffect::Restore). Nothing of the desktop's focus changes.
  "focus-loss:" lines. Check: `check_scripted.py focus-loss --require
  "focus-loss: every surface" -- --focus-loss 100,1500 --fast --seed 4321
  --exit-after-ticks 3000 -- -map Map\MULTI\384-2-Lakes.map` (which
  surface is lost first depends on the draw threads, so the "focus-loss:"
  lines are not compared; the traces are).
- **Building overlays** (input-script actions, `input_script.cpp`):
  `buildings` (logs the local player's buildings per type),
  `view-building T[,T...] [N]` / `view-site ...` (the camera on the N-th
  finished building / site of those types via the game's
  CenterCameraOnTile 0x51b560; it becomes the target) and
  `click-building` (a click whose 20 x 37 click box holds the target's hit
  area and no settler or other building, so LeftUp selects the building).
  `tools/input_scripts/building_overlays.txt` selects one building of each
  work-area type, clicks the work area button (DrawWorkAreaOverlay) and
  sets the work area by a map click (SetWorkArea; ExecuteCommands draws
  the overlay again), then tries trade buildings (none in the three
  savegames). Check: `check_scripted.py overlays-slot2 --compare
  input-script: -- --load-save "slot 2.sav" --input-script
  tools/input_scripts/building_overlays.txt --fast --exit-after-ticks 400`.
- **`--lan-setup-teams`** (launcher, with `--lan-host`; S3RE_LAN_SETUP_TEAMS,
  `lan_start.cpp`): before the host's setup OK, the team setup dropdown's
  arrow, its drop list's line 1, the team count up-down (up, up, down),
  the dropdown back to line 0, all with real input, each stage after the
  settle frames with a screen hash ("screen: lan-setup-*") and the
  dropdown's state ("lan: host: setup teams: ..."). Check (host alone, no
  guest, ~3 minutes per side): `check_scripted.py lan-setup-teams
  --no-trace --seconds 180 --compare screen: --compare "lan: host: setup
  teams" --require lan-setup-after -- --lan-host Host --lan-setup-teams
  --stay-active`. 2026-12-11: PASS (8 screens, each different where the
  dialog changed, identical to the original; team count 2 -> 3 -> 4 -> 3,
  setup line 1, then 0). In the single-player setup the same clicks do
  nothing (menu:input-single-player): there the drop list's line click
  never reaches CDropdown::OnListSelect.
- **`--tutorial-walk TICKS`** (S3RE_TUTORIAL_WALK,
  `src/s3re/tooling/tutorial_walk.cpp`, tooling version 30; also
  `--original`): in the tutorial (g_campaignMission 99) a step whose goal
  the game has not reached within TICKS ticks is ended with the game's own
  CLogicThread::AdvanceTutorialStep 0x53f950 (the call UpdateTutorial makes
  when a goal is reached), so every step's goal check (CountBuildings*,
  CountSettlers*, IsUiSelection*, IsGameOutcome1, ...) runs; the walk stops
  at step 600 (its next step 610 is not in the table). Once per game tick: a
  logic step that does not advance the tick (timing) is skipped (the first
  version acted twice in such a tick in one run and diverged by a tick).
  `tools/input_scripts/tutorial_walk.txt` keeps the build menu's first page
  open meanwhile (key Q), so steps 40..55 are reached by the game itself
  and IsUiSelectionParam2 runs. Check: `check_scripted.py
  mission:tutorial-walk --compare tutorial-walk: --compare "menu-script:
  step" --compare "input: tick" --min-ticks 1900 -- --menu-script tutorial
  --tutorial-walk 30 --input-script tools/input_scripts/tutorial_walk.txt
  --fast --seed 4321 --trace-skip-local-view --exit-after-ticks 2000`.
- **Campaign missions: `--menu-script mission --menu-mission N`**
  (menu_script.cpp, S3RE_MENU_MISSION; N = g_campaignMission 1..72: 1..24
  the three campaigns of 8, 25..48 the Mission CD's, 49..72 the Amazons'
  two of 12): the campaign button, the Romans, then the menu thread's
  mission index +0x144 = N - 1 and SetActualScreen 0x494550 with state 16,
  what the menus do when a campaign goes on with its next mission
  (0x495426): a new CCampaignDialog for that mission (screen
  "campaign-mission"), whose start button runs it. Which mission calls
  which goal helper: CheckGameEnd (game_end_check.cpp). Check per mission:
  `check_scripted.py mission:N --compare "menu-script: step" --compare
  "menu-script: mission" --require "menu-script: script 'mission' done"
  --min-ticks T-10 -- --menu-script mission --menu-mission N --fast --seed
  4321 --trace-skip-local-view --exit-after-ticks T`. In these unattended
  missions the first goal check (one call of the mission's helpers) already
  decides the game (no more checks follow), the same in both runs.
- **`--trade-test TICK`** (S3RE_TRADE_TEST, `src/s3re/tooling/trade_test.cpp`,
  tooling version 30; also `--original`): at TICK every active player with
  a home places a marketplace and a harbour (CheckBuildingSite mode 0 finds
  the place, a PlaceBuilding command places it, as the build menu does);
  once built, a harbour gets its dock (SetHarbourDock 23 towards the
  nearest open water: BlockBuildingLine, BlockTileAndMoveSettler,
  PlaceDockLine), both get mode 1, an end point (and a marketplace two
  route points) and full orders of the first eight trade-menu lines
  (SetTradeRoute 0x12, as the trade pages send them); 2,000 ticks later
  they are torn down (DestroyBuilding 6: CrushBuilding -> DropInputPile).
  Once per game tick; "trade-test:" lines (places, routes as the commands
  left them). With `tools/input_scripts/trade_overlays.txt` the local
  player's harbour and marketplace are selected after their routes are set
  (view-building / click-building: DrawBuildingRouteOverlay,
  DrawOverlayLine). Check: `check_scripted.py trade:test --compare
  trade-test: --compare "input: tick" --min-ticks 5990 -- --trade-test 100
  --input-script tools/input_scripts/trade_overlays.txt --random-map 384,0
  --computers 1 --race roman --goods high --fast --seed 1234
  --trace-skip-local-view --exit-after-ticks 6000`.
- **`--workshop-test TICK`** (S3RE_WORKSHOP_TEST,
  `src/s3re/tooling/workshop_test.cpp`, tooling version 43; also
  `--original`): every active player builds its race's war machine workshop
  and a shipyard; each product is ordered, stopped or finished, the
  building is destroyed at work, and the ships are shot at until they
  sink. "workshop-test:" lines.
- **`tools/input_scripts/priest.txt`** with `--spell-test 100`: one priest
  selected (`view-settler` / `click-settler`), the spell page with its bars.
- **`check_lobby.py --script tools/lobby_scripts/server_page.txt`** opens the
  lobby's server page with the texts the Go server sends (0x91/0x92);
  **`check_multiplayer.py --lobby --clan --server-features ...`** gives every
  player a clan, so the server also announces the stored game.
- **Many maps, original against ours: `python tools/check_maps.py`** runs
  only the original on the game folder's maps and some random maps (setup
  from the map's name) into the trace cache; then `python
  tools/simulate.py` plays them in our 64-bit program and compares.
  `--computers N` with `-map` gives at most one computer player per party of
  the map's own team setup (tooling version 45): for more, NewGame reads
  behind the map's start positions, in the original and ours alike, and the
  race is whatever lies in memory (2026-12-25: 3 of 29 maps differed so).
- **`--ngo MINUTES`** and **`--computer-race R`** (random_map_start.cpp,
  S3RE_NGO / S3RE_COMPUTER_RACE, tooling version 30; also `--original`; at
  the -map start's NewGame call, also on a plain -map game): `--ngo` passes
  NewGame arguments 12 and 13 = 1 and MINUTES (the game setup's "new game
  objectives" checkbox and time, re/game_setup.md): OnStart chooses the
  objectives (ChooseNewGameObjectives, IsNgoObjectiveChosen) and
  CheckGameEnd decides the game by them when the time is up
  (DecideNgoOutcome; 1 minute = 937 ticks). `--computer-race` gives every
  computer player's record (type 2) that race, as a chunk 2 race would
  ("computer-race:" lines). `check_spells.py --computer-race R` uses it:
  the AI's battle spells (AI::CastBattleSpells, the casters by the mage's
  race) need a computer player of that race with the spell test's mana and
  priests. `tools/input_scripts/ngo.txt` opens the objectives menu (G).
- **`tools/input_scripts/statistics.txt`**: menu 2's four pages (keys A S D
  F: goods counts, statistics bars, conditions with percentages, the
  transport order's goods map, whose clicks call GoodsPriorityPosition),
  menu 3 page 4's goods history chart (key V and grid clicks:
  BuildStatisticsChart), the other menu pages and the objectives menu.
- **`check_multiplayer.py --host-input-script FILE`**: `--input-script` for
  the host (in-game input in a LAN game), e.g.
  `tools/input_scripts/chat.txt`: Enter / F5 / F6 open the chat line, typed
  characters and keys go to ChatInputChar / ChatInputKey.
- 2026-12-11 results of the coverage checks above (wip/cov-sim, Debug,
  original against ours, traces identical): `mission:tutorial-walk`
  (2,000 ticks), `mission:5` / `7` / `23` / `38` / `41` (600 ticks),
  `mission:34` / `58` (4,000), `mission:56` (83,000: the final assault from
  tick 81000), `trade:test` (6,000, with the route overlays and the destroy
  page), `scripted:ngo` (the game ends by the objectives at tick 928, both
  sides), `scripted:statistics-slot1` (400 ticks from "slot 1.sav"),
  `scripted:asian-ai-448` (`--random-map 448,0 --computers 3
  --computer-race asian --race roman --goods high --seed 777`, 20,000
  ticks), `check_spells.py --races roman --computer-race roman` and
  `--races egyptian --computer-race egyptian` (spell checks OK).
  `lan:chat` (`check_multiplayer.py --against-original
  --host-input-script tools/input_scripts/chat.txt --ticks 400`) first
  FAILED: our ProcessEvents crashed when Enter opened the chat (ChatEnter
  passed the result string to PlayerSetupById, ret 4, instead of to the
  name getter 0x5db260: an unbalanced stack); fixed, with
  CLogicThread_ProcessEvents_ChatEnterMatchesOriginal, which crashes with
  the old code (0xc0000096 like the game); after the fix `lan:chat`
  PASS (400 ticks, ours = original, host = guest).
- 2026-12-11 results of the checks above (original against ours): all
  PASS: `fault-mci-open`, `fault-dsound-create` (300 ticks, traces
  identical), `fault-mm-timer` (exit -1 for both, the same box text),
  `focus-loss` / `focus-loss-2` (3,000 ticks, traces identical; the second,
  at tick 1000, also restored sound buffers), `overlays-slot2` (400 ticks
  from "slot 2.sav", 87 input lines identical, DrawWorkAreaOverlay 20
  calls), `lan-setup-teams`.

## Whole-game check (workflow step 6)

Whole-game check (at milestones, not per batch; it's slow):
`python tools/check_replay.py --recording <file> --against-original
--ticks 3000` replays a recorded game with the original code
(`s3re_launcher --original` leaves out all replacements) and with ours,
and the traces must be identical. It only covers functions the game
actually called: replacements run behind a counting thunk, the counts
are logged at exit ("calls <name> <n>" in s3re.log) and check_replay.py
lists the ones that were never called. Record the call counts with
`python tools/record_call_counts.py --recording NAME --seed S --ticks T`
(inventory notes and `re/whole_game_calls.csv`; savegame checks record
themselves); never claim whole-game evidence for an uncalled
function. Keep
recordings worth keeping in `recordings/` (committed, with a line in
its README; make one with `check_replay.py --synthetic-input SEED`, the
recording is `replay-check/recording.s3rec` next to the DLL).

## The simulation without a window

`python tools/simulate.py [FILTER ...] [--max-ticks N] [--program FILE]` (2026-12-25) runs
the logic thread alone in the 64-bit program (`S3RE_SIMULATE=1`,
`src/s3re/tooling/simulate.cpp`) and compares its trace with the original's for every run in
the trace cache (this checkout's and the main one's): savegames, recordings, random maps.
All of them take about half a minute at the default of at most 20,000 ticks, in parallel,
without the screen and the game lock, so it belongs in every batch that touches the
simulation. It starts at `CLogicThread::OnStart` (complete, the CD check included). It says
nothing about menus, drawing, sound, the network or threads, and records no call counts.
`--program build/x64-clang/bin/s3re.exe` checks the clang build, `--program
build/portable/bin/s3re.exe` the one without Windows' functions (`docs/portable_plan.md`).
`--program build/portable-undefined/bin/s3re.exe` (or `-address`, `-alignment`; `tools/build_clang.py
--check ...`) looks for undefined behaviour and memory errors at the same time and prints each finding.
`--window` runs the whole game instead (window, threads, drawing, sound; takes the game lock), one run
after the other: all twelve at 3,000 ticks in 40 s. `--keep` keeps the logs and traces.

## The films

`python tools/check_films.py [filter]` (23 s, no window) compares our film decoder
(`src/s3re/host/films`) with the game's own codec: every picture and all the sound of
the 22 films. Rules and findings: `re/film_format.md`. In a run, the log says "film:
... pictures" when one is opened and how many were shown when it ends.

## Whole-game evidence

- **Whole-game evidence** is kept in `re/whole_game_calls.csv`: one row per
  function and whole-game check source (`replay:<recording>`,
  `save:<savegame>`, `random:<size>,<symmetry> seed <n>`, `lobby:`, `lan:`,
  `menu:`, `mission:`) with the largest call count: one line per function, one
  column per source (empty = not measured); each source's ticks, commit,
  date and note are in `re/whole_game_runs.csv`, and the few results that
  differ from them in `re/whole_game_overrides.csv` (this layout since
  2026-12-11, when one row per function and source passed 45 MB; columns
  in `tools/whole_game.py`, always read and write through its
  `load`/`record`). `tools/record_call_counts.py` (after
  check_replay), `tools/check_save.py --against-original` and
  `tools/check_random_map.py --against-original` (when identical) write it. A verified function is then "seen in a whole game"
  (some count > 0), "tests only" (counted 0 in every check) or "no
  whole-game check yet" (no row). **How calls are counted (session 72,
  2026-12-11):** `S3RE_HOOK` replacements run behind the counting thunk
  (exact count of calls from the original code, and the first tick); in
  Debug builds each of them also gets a stub on its own entry in s3re.dll
  that marks it as run, so a direct call from another of our replacements
  (e.g. PlanSiteLevelling inside our CheckBuildingSite) turns a thunk count
  of 0 into 1; `S3RE_HOOK_NAKED` and `S3RE_HOOK_ALWAYS` hooks get a stub
  in front (`mov byte [flag], 1; jmp`, no register, flag or stack change)
  and log 1 or 0, not a count (`src/s3re/hooks.h`, `Counted`). Release
  builds keep only the thunk counts (inlining). Counts recorded before
  session 72 lacked all three, so older 0s can hide runs;
  `python tools/whole_game.py summary` lists the tests-only functions and
  flags those reachable from seen replacements in our code. The progress
  page and `inventory.py stats` show this split.
- The statically linked C runtime sits at the end of `.text`, roughly from
  `0x61e4ef` onwards (exact boundary unknown). Game code comes before it.
  Known runtime functions include `operator delete` at `0x61e4ef`,
  `_purecall` at `0x61f061`, and `operator new` at `0x61efb9`.

- **Don't run `--test` from the same build folder during a whole-game
  check** (session 54): `check_random_map.py` reads `s3re.log` next to the
  DLL, and a concurrent `s3re_launcher --test` overwrites it, so the check
  reports "the random map was not set up".
- **Keep the game window focused during whole-game checks** (session 55):
  if it loses focus (a click elsewhere, a locked screen), the game throws
  `CAppNotActiveException` ("Application is not active") and the check
  reports "run failed (exit code 4294967295)". Rerun that check.
- **Heap check for in-process tests (b1-part2, 2026-12-06):** with the
  environment variable `S3RE_TEST_HEAPCHECK=1`, `s3re_launcher --test`
  checks the game's C runtime heap after every test (HeapValidate on
  `_crtheap`, then the MSVC 6 small-block heap: each block's size tags,
  the free lists against the pages, the list bits and counts) and stops
  with `[test] HEAP  game heap inconsistent after <test>` at the first
  test that leaves it broken. Use it when a test crashes inside the game's
  malloc/free (0x6289f2 and around): the crash usually comes from an
  earlier test's overflow or double free and moves with the heap layout.
  Tests can call `test::CheckGameHeap()` themselves to narrow it down.
  Note: an `__except` in our DLL that catches a game C++ exception runs the
  thrown object's destructor (`__except_handler4` ->
  `__DestructExceptionObject`); don't free its members again.
- **All in-process tests:** `python tools/all_tests.py Release` (6 runs side by side, about 6 minutes
  instead of 23). Run it for Release too, at milestones: on 2026-12-25 it found a mistake of ours that
  Debug doesn't have (PngGamma).
- **Long `--test` filters:** inside S3.EXE `GetEnvironmentVariableA`
  returns nothing for values over ~256 characters (probably the
  compatibility layer); the DLL reads `S3RE_TEST_FILTER` and
  `S3RE_SKIP_HOOKS` with the wide API (fixed 2026-12-06; before that a
  long filter ran every test).

## Windows Firewall prompts

Windows asks once per program path, so new builds and LAN guest copies ask
again. `tools/allow_firewall.ps1`, run by the user in a PowerShell opened as
administrator, adds rules for all of them (local network only; `-List`
shows them, `-Remove` deletes them).
