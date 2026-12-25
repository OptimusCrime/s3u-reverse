# Plan: a lobby server, and lobby / multiplayer checks

Status: decided (2026-12-09, user), for the milestone "Lobby and multiplayer
checks" in `docs/roadmap.json`. Protocol facts: `re/lobby_protocol.md`
(every fact with its address and confidence V/I/G).

## Goal

Check the lobby and network code at system level, the way recorded games
and savegames check the simulation: run the original game and our build
against the same counterpart and compare what they do. Every function of
that code is verified one by one (in-process tests, emulator specs); what
is missing is evidence that they work together: logon, chat, creating and
joining a game, and a multiplayer game that stays in lockstep.

The original Blue Byte servers are gone, so the counterpart is a lobby
server of ours. It is test equipment first; that people could also use it
to play is a side effect, not a goal of this milestone.

## What the protocol research found (summary of re/lobby_protocol.md)

- **Transport:** everything lobby-related is UDP (WinSock 1.1, one socket
  per session, client port 3343 or the next free one). The same socket
  talks to the index server, the lobby server and other players (chat is
  peer to peer).
- **Finding the server:** index servers come from the value names of
  `HKLM\...\Siedler3\1.0\Index Server` (`host:port`), default
  `siedler3svr.bluebyte.de:3344`; the index server returns the lobby
  servers (message 6).
- **Framing:** 4-byte message header (id, 0, size), messages concatenated
  into one datagram; guaranteed blocks start with id 2 + sequence number;
  ack lists, resends (750/1500/3000/5000 ms), 60 s timeout. No encryption,
  no checksum.
- **Catalogue:** the client sends 16 lobby message ids and handles 22;
  about 25 result codes. Minimal logon: open + version check (answer
  Result 9: no patch) -> server list -> open + Logon (answer Result 102,
  then Message 14 with the player id).
- **Games:** the game itself runs over **DirectPlay** TCP/IP between the
  players (the lobby record carries the host's IP and the session GUID;
  fixed session password). The server sees results afterwards.
- **Serial:** sent in clear text at logon, checked only locally. Our
  server accepts any and never stores or logs it.
- **Unknowns:** the answer to a group join, how a game's creator learns
  its group id, messages 26/27/33/37/38, some logon flags.

## Design

### The server (`tools/lobby_server/`, Go)

- One process, two UDP ports: index role (3344) and lobby role (e.g.
  3345); one role per port until we know a single address can do both.
- Layers (Go packages, see `tools/lobby_server/README.md`): `protocol`
  (blocks, messages, sequence numbers, acks, resends, timeouts, the
  connection states as the client has them), `messages` (pack/unpack per
  message id from the layouts in re/lobby_protocol.md), `roles` (index and
  lobby: version
  check without patches, server list, logon, players, groups/channels,
  chat relay where needed, games list, result reports).
- Behaviour beyond the client's view is a choice, written down where we
  make it (e.g. which group a new player lands in).
- Every datagram in and out is logged as text (one line per message,
  decoded fields) so runs can be compared; serial fields are masked in the
  log.
- Unit tests against byte layouts built from our own client code (the C++
  `CLM*` writers can produce reference bytes in an in-process test).

### Pointing the game at it (no admin rights)

A launcher option `--lobby-server HOST:PORT` (tooling, `S3RE_HOOK_ALWAYS`
style, also in original mode): replaces the index server list that
`GameConfig::ReadSettings` 0x40d700 reads, so neither the registry nor
the hosts file has to change. (Registry value or hosts entry still work
for a plain, unhooked S3.EXE; documented, not needed.) Bump
`S3RE_ORIGINAL_TOOLING_VERSION`.

### Driving the menus without a person

Lobby checks need the game to log on, join a channel, chat, create or
join a game and start it, unattended. Tooling hooks call the dialogs'
own handlers (the functions we reimplemented: CLogonDialog, CLobbyDialog,
CGameSetupDialog, CGameLaunchDialog ...) from a small script
(`--lobby-script FILE`: logon name, actions, waits for states), the same
idea as `--random-map` driving the `-map` start. Both original and our
build run the same script.

### Multiplayer games: DirectPlay

- DirectPlay is an optional Windows feature; `Settlers3Ultimate\
  directplay.cmd` enables it (DISM, needs admin once). **The user runs it
  once**; we don't.
- Two game instances on this machine: host and guest. Each needs its own
  lobby port (automatic: 3343, 3344 taken by the server -> 3345...) and
  probably its own DirectPlay port (to check).
- A LAN game (DirectPlay TCP/IP without the lobby) is a smaller first step
  for the multiplayer part and needs no server at all.

### What gets compared

1. **Lobby traffic:** the server's decoded log for (original client) vs
   (our client), same script. Must be identical except fields known to
   vary (the open nonce from `rand()`: seeded with `--seed` or masked;
   addresses, ports, timestamps).
2. **Multiplayer lockstep:** both instances write the determinism trace;
   in a 2-player game host and guest must have identical traces per tick,
   and the pair (ours, ours) must match the pair (original, original) for
   the same seed and the same commands. Mixed pairs (ours vs original)
   check that our network messages are byte-compatible.
3. **Commands:** the command recorder (`--record-commands`) on both
   instances; replay against the original as in single player.

## Steps (each a batch with its own evidence)

1. **UDP logger** on 3344 + `--lobby-server`: start the original, open the
   online menu, log what the client sends. Confirms redirect, framing and
   the first messages (cheap; one game run).
   **Progress (2026-12-09, wip/l2): done.** Launcher options
   `--lobby-server HOST:PORT` (hook on GameConfig::ReadSettings,
   original mode too), `--lobby-logon NAME` / `--lobby-password` (menu
   tooling: skips the intro, clicks Internet, answers "first logon?",
   types the name, clicks log on; `src/s3re/tooling/lobby_start.cpp`),
   `--exit-after-seconds N`, and `tools/udp_log.py` (Python, not Go: test
   equipment until the Go server exists). The original and our build send
   the same first block (only the open nonce differs); captures in
   `tools/lobby_server/testdata/`. The menu-driving part of step 4 exists
   for the logon; `--lobby-script` can grow from it. Open: the seen
   resend timing (testdata README).
2. **Protocol layer + index role:** open/ack handshake, version check
   (Result 9), server list. Goal: the logon dialog shows our lobby server.
   *Progress (2026-12-09, wip/l1):* first version of the server in
   `tools/lobby_server/` (Go; README there): protocol layer, index role and
   the lobby logon (Result 102 + Message 14) done and tested with unit
   tests, reference bytes from the client's own writers
   (`LobbyServer_ReferenceBytes`) and a loopback test client.
   *End to end (2026-12-09, lead):* the original and our build, each with
   `--lobby-server 127.0.0.1:3344 --lobby-logon s3retest
   --exit-after-seconds 75` against `lobbyserver.exe`, log on and reach
   menu state 7 (the lobby); the server's logs of the two runs, without
   acks/resends and with the nonce masked, are identical (index: open,
   CheckFileVersion(160,4,1), Result 9, GetLobbyServerList, list, close;
   lobby: open, Logon, Result 102, OwnPlayer 1). After that the client
   sent nothing but keepalives in 45 s (no group join yet).
3. **Lobby role, logon:** Result 102 + Message 14 -> the lobby dialog
   opens. Then player list and channels; chat between two clients.
   **Progress (2026-12-09, wip/l4): groups and chat with one client
   done.** What the client needed: nothing after the logon (the lobby
   manager starts offline in state 1 and joins no group until a zone
   button is clicked); then per join `AddGroupToGroup(0, G)`, the visible
   subgroups as `AddGroupToGroup(G, child)`, for a chat channel the
   members as `AddPlayerToGroup`, and the leaves (13) echoed back; no
   Result (re/lobby_protocol.md 3.4 "Confirmed"). The server's lobby role
   has a fixed tree (groups 1..4, 30..38, zone 100, channels 1000/1001),
   rewrites the joiners' 0.0.0.0 to the observed IP, and is itself a
   member of each channel (id 999999, its advertised address), so the
   clients' peer-to-peer chat reaches it and is logged (not relayed).
   Tooling `--lobby-chat TEXT` (zones button, first zone, first channel,
   one chat line through the dialog's own handlers) and the check
   `tools/check_lobby.py` (docs/tools/runtime_checks.md). Evidence:
   check_lobby.py PASS, the original and ours identical per role (index:
   version check, server list, close; lobby: logon, the zone/zone/channel
   joins and leaves, all our answers, the chat line "Hello from s3re");
   both s3re.logs show 1 zone, 2 channels, 2 members (us and the server)
   and "lobby-chat: sent".
   **Two clients (next, not done):** each game instance needs its own
   window, so the game lock (one game at a time) needs a two-instance
   mode (one lock owner starting both launchers, e.g. `check_lobby.py
   --two`), and the scripted steps need roles (one waits for the other's
   join before chatting; the second's `--lobby-chat` then shows up in the
   first's chat view, which the tooling could log from the dialog's chat
   lines). Ports: each client binds UDP 3343 or the next free port
   upward. check_lobby.py runs the server on free high ports, so the
   clients get 3343 and 3344 and nothing collides. With the server on its
   defaults 3344/3345 the second client would try 3344, which the
   server's index socket holds on 127.0.0.1 while the client binds
   INADDR_ANY: whether Windows refuses that bind (WSAEADDRINUSE -> the
   client moves on to 3346) or lets both share the port is not tried yet;
   keep the server off 3343..3359 to avoid the question (the join's
   address in the server log shows the port each client got). Still to
   check: that S3.EXE allows a second instance at all (no single-instance
   check known), and that the two lobby players see each other's chat
   peer to peer over 127.0.0.1.
4. **Menu script tooling** (`--lobby-script`) for logon/chat; first
   comparison original vs ours on the server log.
   *Progress (2026-12-09):* the comparison exists (`tools/check_lobby.py`,
   with the fixed script logon + `--lobby-chat`); a general
   `--lobby-script` is not needed until games are created (step 6).
5. **LAN game** over DirectPlay between two instances (after the user
   enabled DirectPlay): start, play N ticks with synthetic input, compare
   traces of host and guest and against the original pair.
   *Progress (2026-12-09, wip/l5):*
   - **Two instances on one machine work.** No single-instance check
     (the mutex `MutexSiedler3` is created but never tested); two
     launchers ran at once to the menus and both exited cleanly. Both
     are fullscreen DirectDraw (exclusive mode, own display mode); the
     game has no windowed mode (the config's `-blit` / Byte5B branches
     only skip page flipping, re/directx_framework.md). The instance in
     front is active; the other gets WM_ACTIVATEAPP 0 and its game
     threads that "wait while inactive" (CGameThread +0x29) stop
     stepping. That did not hurt in the menus; **for a running game it
     is the expected blocker** (the inactive instance's logic thread may
     pause, stalling lockstep for both; and a focus loss in a check
     throws CAppNotActiveException, docs/tools/runtime_checks.md).
     Options when we get there: (a) tooling that keeps the background
     instance "active" (ignore WM_ACTIVATEAPP 0 and skip its drawing),
     (b) a second machine or a VM for the guest, (c) a DirectDraw
     windowing layer (dgVoodoo/DxWnd-like; not installed, and it would
     add files to the game folder).
   - **DirectPlay is enabled:** the LAN button passes
     GameConfig::HasDirectPlay (no "DirectPlay missing" box); the
     connection dialog's provider list has exactly one entry, DirectPlay
     TCP/IP (DPSPGUID_TCPIP), filled by the menu net thread about 8 s
     after the dialog opens. The game's own address edit (+0x154) holds
     the host address, so no DirectPlay system dialog is needed.
   - **Tooling:** `s3re_launcher --lan-host NAME` / `--lan-join NAME
     [--lan-address IP]` (src/s3re/tooling/lan_start.cpp; original mode
     too, tooling version 14): main menu -> LAN -> TCP/IP + name/address
     -> New Game + setup dialog OK (host) / Search for games + Join
     (guest); logs "lan: ..." per state/screen/step.
     `tools/check_multiplayer.py` runs host + guest (guest from a copy of
     the build folder, its own s3re.log) under one game lock and lists
     the S3.EXE windows (error boxes) while they run.
   - **Original (`--original`):** host reaches the game setup dialog
     (menu state 9, CGameSetupDialog) after "New Game"; the net thread
     logs "NET: CloseSession / Close begin / Close end exception" (DPClose
     without a session, caught). The setup dialog's OK was not clicked
     within 45 s (the tooling waits for an idle dialog: no modal, no
     message box; to check: what is modal there). Same result in a second
     original run with both instances (`check_multiplayer.py --original`).
   - **Ours: a bug.** After "New Game" ours shows "DirectPlay Error
     DPERR_NOSESSIONS occured at CDirectPlay::DPClose" and a Debug CRT
     "Run-Time Check Failure #0 (ESP not saved)" from s3re.dll, and never
     reaches the setup dialog: a reimplementation on that path calls
     through a wrongly declared function pointer (backlog:
     docs/todo/ui.md "LAN game").
   - **Guest:** after "Search for games" with 127.0.0.1 no session was
     listed (no host session existed yet: the host never got past the
     setup dialog).
   Next: fix the ESP bug; find why the original's setup dialog is not
   idle (or click its OK regardless); drive the waiting room
   (CGameLaunchDialog: guest Ready 0x48d930, host OK/start 0x48c590);
   then solve the inactive-instance problem before traces can be
   compared (`--trace-determinism` + `--exit-after-ticks` on both).
   *Progress (2026-12-10, wip/l7; static analysis only, no game run: the
   user was playing):*
   - **The inactive instance:** only the two draw threads pause while
     inactive (+0x29); the logic and net threads never do, so lockstep
     does not stall on activation. But the menus run in the menus' draw
     thread, so the background instance's menus stopped: that explains
     the host's setup dialog never getting its OK click (the guest
     started 30 s later and took the front). New launcher option
     `--stay-active` (also `--original`, tooling version 15) clears that
     thread's +0x29; its drawing then ends in the caught
     CAppNotActiveException. Details and why it cannot change the
     simulation: re/commands_lockstep.md "Two instances".
   - **Seed:** the host's NewGame draws it (rand()) and the guests get it
     with the setup (RemoteSetup); `--seed` replaces it and goes to both
     instances (re/commands_lockstep.md).
   - **Waiting room:** the tooling logs the settings (map, seed, host,
     local player, player count), clicks Ready on the local player's row
     (OnReadyCell 0x48d930), and the host clicks Start (+0xa34, OnStartGame
     0x48c590) when every player passes CanStartGame's checks (Value58 0,
     Flag54 set, which is 1 for every non-local player, slot filled +0x5c)
     and there are two players; the per-player states are logged while it
     waits. The map is the setup dialog's default (logged; to fix a small
     map, drive CGameSetupDialog::OnChooseMap 0x4878b0 next if the default
     is large or has open slots).
   - **Check:** `python tools/check_multiplayer.py --against-original`
     (docs/tools/runtime_checks.md): both pairs with `--stay-active --seed
     127 --trace-determinism --exit-after-ticks 1500`, host vs guest per
     pair and ours vs original (host), call counts as `lan:tcpip-2p` on
     PASS.
   Open (needs the first run): whether the default map's open slots block
   the start (SlotOpen in the log), whether the guest's Ready needs state
   4/5, whether the traces of host and guest differ in local-player
   fields of the world (the trace's header/map/rest hashes say which).
   *Done (2026-12-10, session 69): `check_multiplayer.py
   --against-original` PASSES.* Our host vs guest, original host vs
   guest, and our host vs the original host: identical traces over 1,500
   ticks (random map 384 with the map selection's seed 4321, world seed
   127, two idle players). Call counts recorded as `lan:tcpip-2p` (13,441
   of 16,027 replaced functions called). What it took: `--windowed` (two
   full-screen instances can't share DirectDraw's exclusive mode: the one
   behind loses its surfaces and its dialogs throw), the build checksum
   from the unhooked code (the guest saw a "different version"), map
   selection and join driving, `--trace-skip-local-view` (host and guest
   worlds differ only in local view), and two fixes in ours:
   CNetSession::CloseSession's missing `catch (CDirectPlayException*)`
   (the net thread died at New Game) and its lock released on unwind.
   Answers to the open points: the default setup blocks nothing after
   the map selection; the guest's Ready works; host and guest differ in
   local-view fields only (re/commands_lockstep.md).
   Still open: player input (both players are idle: the command recorder
   is single-player), a savegame-based LAN game. Done 2026-12-10: 3-4
   players (`--players N`), commands comparable with `--net-fixed-delay`.
6. **Lobby games:** create group/game, join, start through the lobby (the
   unknowns above get answered here, by trying and by reading the client
   code again); game results back to the server.
   **Progress (2026-12-10): a two-player lobby game works, ours = the
   original.** The server creates game groups (AddGroupToGroup2 32 ->
   Result(12, id), the game shown to the channel), unlinks them (16) and
   answers GameStatus (31) with Result(108) (re/lobby_protocol.md 3.5).
   Tooling `--lobby-host` / `--lobby-join` (lobby_start.cpp, then the LAN
   setup and waiting-room tooling), check `check_multiplayer.py --lobby
   --against-original`: PASS (host = guest for both pairs, our host = the
   original's over 1,500 ticks; the two server logs identical). Open:
   game updates in the waiting room (25), the end-of-game status (winner,
   final tick: needs a game that ends) (more than
   two players work since: `--players N`). The "lobby id" 0 in the game is
   probably a clan id (re/lobby_protocol.md 6, item 3).
7. **The other lobby features (2026-12-11, coverage):** the lobby script
   (`--lobby-script`, `src/s3re/tooling/lobby_script.cpp`, scripts in
   `tools/lobby_scripts/`) drives chat lines, the client's chat commands
   (`/chatlog`, `/ignore`, `/whisper`, ...), the dialog's buttons and
   member list, private chats (with the server's member and with the bot
   member, the server's peer role) and the create-group dialog; the
   server's test commands (`/s3re ...`) send the messages nothing else
   sends (11, 18, 20, 21, 25, 26, 27, 28, 33, 35, 36, 37, 38). Check:
   `check_lobby.py --script tools/lobby_scripts/features.txt --features`,
   which also compares the client's lobby state dumped before every step
   and the chat log file (docs/tools/runtime_checks.md).
8. **Evidence and docs:** new check script(s) (`tools/check_lobby.py`,
   `tools/check_multiplayer.py`), whole-game-style records, the roadmap
   milestone done.

## Next stage (2026-12-25): a server for real players

One program, `s3lobby` (`tools/lobby_server/cmd/s3lobby`), for Windows, Linux
and macOS, with no file beside it except a config (optional) and its accounts
file. The test equipment (`lobbyserver.exe`) stays as it is: the checks compare
its logs. Both share the packages `protocol` and `messages`; the lobby itself is
written anew (`lobby/`), without the test commands. Nothing is deployed yet.

1. **Limits** in `protocol/` (off for the test equipment): connections in all and
   per address, datagrams per second, held and unacknowledged blocks, short
   time-outs for openings that are never confirmed. Fuzz tests.
2. **Accounts** (`accounts/`): one JSON file, written to a new file and renamed;
   passwords as salted PBKDF2; a ban list as a text file. The serial number is
   thrown away where the logon message is read. Any is accepted.
3. **Lobby** (`lobby/`): zones and channels from the config, chat groups made by
   players, the games list with its updates, the message of the day. Chat goes
   through the server by default: behind home routers the clients can't reach
   each other, and nobody sees the others' addresses.
4. **Relay** (`relay/`): games between players behind home routers, for our own
   network layer only (`docs/network_layer.md`).
5. **Operation** (`service/`, `cmd/s3lobby/`): config, log without private data,
   health and statistics on this computer only, orderly stop, builds for three
   systems, operator's guide.
6. **Load test:** some hundred simulated players over 127.0.0.1.

Built 2026-12-25 (all six; how to run it: `tools/lobby_server/OPERATING.md`). Checks with real
clients: `tools/check_s3lobby.py` (logon and chat), `check_multiplayer.py --lobby --s3lobby`
(a game made and joined in a channel) and `--relay`. Left:

- hosting it: domain, ports, who may register, what to tell the players about clear-text
  passwords (the user's decisions);
- `go test -race` (needs a C compiler; none here) and a run of the Linux build, the systemd unit
  and the Dockerfile;
- the game's whisper with chat through the server (`/tell` replaces it); a chat line shows up only
  for clients in the channel, server answers only there too;
- a setting for the relay and the lobby server in the game's own menus or the launcher;
- a relay address given out by the lobby, so that players don't type it;
- ladder and statistics (GameStatus is answered, not kept), clans, the message board.

## Decisions (user, 2026-12-09)

- **Server language: Go** (the user's choice over Python). Go 1.27 is
  installed at `C:\Users\thoma\AppData\Local\Programs\go\bin\go.exe`
  (not on PATH; `tools/lobby_server/README.md`).
- **DirectPlay: yes**, enable it for step 5 (`directplay.cmd`, admin: ask
  the user when the UAC prompt can be accepted).
- **Scope: as simple as possible for now** (test equipment). Later (user):
  our version of the game should support a server we host online, so keep
  the server's design open for that (accounts, persistence, a public
  address in our client's settings), without building it now.
