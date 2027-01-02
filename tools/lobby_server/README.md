# lobbyserver: our Settlers 3 lobby server (test equipment)

A replacement for the Blue Byte lobby servers, written in Go (standard
library only), so the original `S3.EXE` and our hooked build can log on to
something we control and their lobby traffic can be compared. Plan:
`docs/history/lobby_server_plan.md`; everything the client expects:
`re/lobby_protocol.md` (framing, protocol messages, message catalogue,
result codes, with addresses).

**The server for real players is another program, `s3lobby`** (`cmd/s3lobby`; packages `lobby`,
`accounts`, `relay`, `service`; `OPERATING.md`). It shares `protocol` and `messages` with this
one; its packages `secure` (keys, TLS) and `service` (the lobby's blocks over TCP) are its own. **Note for the test server: what
the game sends it, passwords too, is not encrypted.** Our program talks to it only with `--lobby-cleartext` (`tools/portable_launcher.py`), and only on the same computer.

## Go

Go 1.27 is installed at `C:\Users\thoma\AppData\Local\Programs\go\bin\go.exe`
(not on PATH; use the full path or prepend the folder to PATH). In Git Bash:

```sh
export PATH="/c/Users/thoma/AppData/Local/Programs/go/bin:$PATH"
```

## Build, test, run

From `tools/lobby_server/`:

```sh
go build -o bin/lobbyserver.exe .   # bin/ is gitignored
go test ./...
go vet ./...
bin/lobbyserver.exe -index 127.0.0.1:3344 -lobby 127.0.0.1:3345 -log lobby.log
```

Stop it with Ctrl+C. It never exits on bad input: malformed datagrams,
unknown messages and socket errors are logged and the server goes on.

| Flag | Default | Meaning |
|---|---|---|
| `-index` | `127.0.0.1:3344` | UDP address of the index server role (the address the game is pointed at) |
| `-lobby` | `127.0.0.1:3345` | UDP address of the lobby server role |
| `-advertise` | the `-lobby` address | `host:port` put into the server list (message 6); `0.0.0.0` becomes `127.0.0.1` |
| `-name` | `s3re` | the lobby server's name in the list (the logon dialog shows the first name) |
| `-log FILE` | none | also append the log to FILE |
| `-quiet` | off | nothing on stdout |
| `-diff` | off | diffable log (below) |
| `-seed N` | 0 (random) | seed for our open nonces |
| `-features` | off | drive the client's other lobby features (below) |
| `-peer` | `127.0.0.1:0` | UDP address of the bot member (with `-features`; any free port) |
| `-ftp` | off | TCP address of the FTP role, e.g. `127.0.0.1:21` (below, "FTP") |
| `-ftp-root DIR` | `testdata/ftp` | folder the FTP role serves (read only) |
| `-banner FILE` | none | a file below `-ftp-root` offered as the lobby banner (repeatable: one per server page visit, in turn; needs `-ftp`) |
| `-patch FILE` | none | a file below `-ftp-root` offered as a patch download by the index server (repeatable, one folder; needs `-ftp`) |
| `-logon-plan LIST` | none | planned failures of the first logon attempts (below, "Logon plan") |

Two clients on one machine: the game binds UDP 3343 and moves up when a
port is taken, so start the server first (it takes 3344 and 3345) and the
clients get 3343, 3346, ...

## The log

One line per message, in and out, to stdout and the `-log` file:

```
21:37:03.975 index 127.0.0.1:3343 <- new blk=1 CheckFileVersion(17) version=271 edition=1 language=2
21:37:03.975 index 127.0.0.1:3343 -> send blk=1 Result(9) code=9 value=0
21:37:03.975 index 127.0.0.1:3343 -> ack blk=1 Acknowledge(0) ids=[1]
21:37:03.975 lobby 127.0.0.1:3343 <- new blk=1 Logon(7) protocol=14 name="Tester" password=<masked> flags=0x5 serial=<masked>
21:37:03.975 lobby 127.0.0.1:3343 -- note logon "Tester" accepted as player 1
```

Fields: time, role (`index`/`lobby`), peer, direction (`<-` from the
client, `->` to it, `--` note, `!!` error), what the protocol did with the
message (`new`, `dup`, `held` (out of order), `acks`, `unseq`
(unguaranteed), `unknown` (no connection); `deliver-late` when a held block
is handled; `send`, `ack`, `resend`), the block number, then the message
decoded (`Name(id) field=value`; unknown ids as hex). Strings are quoted,
their bytes read as Latin-1.

**Passwords and serials are never logged** (shown as `<masked>`, also in
hex dumps of undecodable messages; malformed datagrams are logged by size
only) and never stored.

`-diff` makes two runs comparable with `diff`: no times, peers as `c1`,
`c2`, ... (order of first contact), nonces as `*`, and no timing-dependent
lines (receipt lines, acks, resends, duplicates); what is left is every
message handled in sequence (`deliver`), every message sent in a new block
(`send`) and the notes. The two roles run in their own goroutines, so
compare per role (`grep '^index '`, `grep '^lobby '`); within a role the
order is fixed.

## What is implemented (first version)

- `protocol/`: blocks (datagrams) of messages with the 4-byte header,
  guaranteed blocks (MessageId 2 + sequence number), acks (0) and
  MinMissingAck (1), close (3), adjust timeout (254), open with nonce (255)
  only in block 1. Per client address a mirror of the client's
  `CPlayerProtocol` (states 0..8 numbered as the client's): answer an open
  with our own open in our block 1, sequence the client's blocks (hold out
  of order ones, ack duplicates again), ack every guaranteed block in a
  separate ack block `[MessageId(last sent)][Ack(ids)][MinMissingAck]` (the
  client's layout), resend our unacknowledged blocks after 750, 1500, 3000,
  5000, 5000 ms with acks appended, keepalive ack every 5 s, timeout after
  60 s without a block (or what the client set with 254), close handshake
  (answer the client's close with ours; forget the connection once both
  sides have acked everything), a new open with another nonce restarts the
  connection.
- `messages/`: pack/unpack for CheckFileVersion (17), Result (9),
  GetLobbyServerList (5), LobbyServerList (6), Logon (7), OwnPlayer
  (Message14), AddGroupToGroup (15, without record/data), the client's
  JoinGroup and the server's AddPlayerToGroup (both id 12),
  RemovePlayerFromGroup (13), ChatMessage2 (30), the 16-byte sockaddr;
  `Describe` for the log (also decodes Logout 10, GetTextMessage 22,
  GetImageList 29, ChatMessage 11, ChatCommand 34).
- `roles/`: index server: CheckFileVersion -> Result 9 (up to date; never
  patches), GetLobbyServerList -> one entry (the lobby role); lobby server
  (`roles/lobby.go`): Logon -> Result 102, then OwnPlayer(player id);
  groups (below); Logout and a lost connection take the player out of
  every group. Other messages are acknowledged and logged, not answered
  yet.

### Groups (lobby role)

The group tree (`DefaultGroups`): the top-level ids the client hard-codes
(1 server page, 2 zones, 3 games, 4 message board, 30..38 game option
groups), one zone (100 "s3re") with two chat channels (1000 "Chat", 1001
"Quiet"). Zone and channel ids are ours.

- **Join** (client's AddPlayerToGroup 12): `AddGroupToGroup(0, G)` (the
  client's list of joined groups), `AddGroupToGroup(G, child)` per visible
  subgroup, and for a chat channel `AddPlayerToGroup(G, member)` for the
  server's member, the other members and the joiner itself (address: the
  port it gives, the IP we see instead of its 0.0.0.0); the other members
  get `AddPlayerToGroup` of the joiner. No Result: Result 12 would make
  the lobby manager leave the group again (CLobbyManager::TakeStatusMessage
  0x452510). A group we don't have: `Result(10, G)`. A second join of a
  joined group is not answered (the client asserts it is not joined yet).
- **Leave** (13): echoed to the leaver (its client drops the group only
  then) and sent to the other members of a chat channel.
- **The server as a chat member:** every channel lists the server (player
  id 999999, name `-name`, the advertised address). The client sends chat
  (ChatMessage2 30) to each member's address directly, so the server gets
  every line and logs it as a note (`chat: player P in group G ...`);
  it relays nothing (the other members got it from the sender). Our
  choice, so chat can be checked; how the Blue Byte servers did it is
  unknown. `-advertise` must then be an `ip:port` the clients reach.
- **Games** (2026-12-10): a client's `AddGroupToGroup2` (32) with group
  -1 in a channel it is in creates game group 5000, 5001, ... below that
  channel (the record's 0.0.0.0 replaced by the observed IP); the
  channel's members get `AddGroupToGroup2(channel, game, ...)` (their game
  list), the creator `Result(12, id)`; later joiners of the channel get
  it among the subgroups, and a join of the game is answered as any join
  (`AddGroupToGroup2(0, game, ...)`). `RemoveGroupFromGroup` (16) from
  the host at the start unlinks the game from the channel (nothing sent);
  `GameStatus` (31) is answered `Result(108)` (stored; nothing kept).
  Evidence: `tools/check_multiplayer.py --lobby` (docs/tools/runtime_checks.md).
- `server/`: the two UDP sockets, one goroutine each, 50 ms timer tick.
- `testclient/`: a minimal client (one UDP socket, the client's block and
  ack layout, block 1 with the trailing MinMissingAck(1) as captured) that
  runs the minimal logon sequence; used by the loopback test.

## Features: test commands, the bot member (`roles/features.go`, `roles/bot.go`)

For `tools/check_lobby.py --script` (2026-12-11), which drives the
client's chat, chat commands and private chats. Always on: chat commands
(`ChatCommand`, 34) in a group the player is in are answered:

| Command | Answer |
|---|---|
| anything not starting with `/s3re ` | `ChatCommandResponse` (35): "Unknown command TEXT", "Try /s3re chat" |
| `/s3re chat` | from the server's member (999999): `ChatMessage` (11), `ChatMessage2` (30) flags 0 and flags 1 (whispered) |
| `/s3re groups [ids]` | the subgroup 1999 "Extra" in the group (15), its updates `UpdateGroup` (25), `GroupUpdate2` (33), `GroupSettings` (26), the group's `IdList` (20), `ImageList` (28), `ServerNumbers` (27), an unasked `TextMessage` (21) id 4711; `ids` limits it to those message ids |
| `/s3re ungroup` | `RemoveGroupFromGroup` (16) of 1999 |
| `/s3re players` | `AddPlayerToGroup37` (37, player 777 "Rich37") and `38` (778 "Rich38") at the server's address |
| `/s3re unplayers` | both removed (13) |
| `/s3re invite` | the bot asks for a private chat (needs `-features`) |
| `/s3re bad N` | the bot sends a message with id N (one the client never accepts: a data error closes the bot's connection) |
| `/s3re vanish` | the server closes its lobby socket 2 s later (`server.VanishDelay`): the client's next datagram gets an ICMP port unreachable, its receive fails, and the lobby session reports the lost connection |
| `/s3re spam N` | N chat lines (11, 1..200) from the server's member: past the client's 100-line chat backlog |
| `/s3re sync` | a chat line (11) to a group the client never joined (77777) on the lobby connection: a CSyncError, the rest of the block held back (later server messages too: use it last) |
| `/s3re syncbot` | the same line from the bot (needs `-features`), on its open connection to the client in an unguaranteed block when there is one (a private chat's), else on a new one |
| `/s3re kickbot` / `/s3re addbot` | the bot removed from / added to the command's group (13 / 12; the server's bookkeeping unchanged) |
| `/s3re kickme [GROUP] [sync]` | the client's own player removed from GROUP (default the command's group; 13; bookkeeping unchanged): the client drops it and then the private chats of the group that moved to its index (S3.EXE reuses the old index); with `sync` the `sync` line in the same burst |
| `/s3re joinextra` | AddGroupToGroup(0, 500): the client takes group 500 into its joined groups (bookkeeping unchanged; sorts before the channels) |

Each ends with `ChatCommandResponse` "done: ...". A private chat request
to the server's member (an `AddGroupToGroup` with group 0) is accepted
with `Result(100, 999999)`, but the client never gets that far with the
original either: it opens a private chat's connection to the member's
address, which for the server's member is the lobby connection, so the
connection is reopened and the server forgets the logon (seen
2026-12-11); private chats go to the bot.

With `-features`: the server page (group 1) has two texts (ids 0x91, 0x92);
the status a game reports at its start is followed by a line from the
server ("The game is stored", `ChatCommandResponse`); the index answers `CheckFileVersion` with a
`PatchInfo` (18) that offers nothing (dword 0, two URLs, two files)
instead of `Result(9)`; the logon is answered with `ClanLogon` (36:
player, clan 42 for the first, 43 for the second, "BB") instead of `OwnPlayer` (14); the message board
(group 4) has the theme groups the client looks for, "MessageThemesEnglish"
(4001; topics 4101 "Topic one" and 4102 "Topic two") and
"MessageThemesGerman" (4002; topic 4201 "Thema"): the client joins the
one of its language (CLobbyManager::Update 0x4532f0), its group page lists
the topics, and a topic's join is followed by its `IdList` (20: 7001..7003
or 7011) (`GetTextMessage` (22) is always answered with a `TextMessage`
(21: the id, "Message ID", two argument lines)); and
the peer role
(log role `peer`) is a second member "Bot" (999998) of every chat channel
on its own UDP socket. On `/s3re invite` it opens a connection to the
client (`Endpoint.Open`: our open in block 1 with the request, an
`AddGroupToGroup` with group 0 and the channel as parent, as another
player's game would) and logs the answer (`Result` 100 / 101); it accepts
the client's requests (`Result(100, 999998)`) and echoes every private
line ("Echo: ...").

## Logon plan (`roles/logon_plan.go`)

`-logon-plan hold,version,no-servers,refuse:3` makes the first logon
attempts fail, one step per attempt (an attempt starts with the client's
`CheckFileVersion`); after the list every attempt is normal (`ok`):

| Step | What the server does |
|---|---|
| `hold` | `CheckFileVersion` is not answered (the client's logon status dialog waits; the client cancels it or times out) |
| `version` | `CheckFileVersion` is answered with `Result(8)` (the client's patch-info error, text 0x90065) |
| `no-servers` | the lobby server list is empty (the client's error 30) |
| `close-index` | `GetLobbyServerList` is answered by closing the index connection (CloseConnection): the client does not tell its session (2026-12-14): its logon status dialog times out after 80 s ("The lobby server could not be found") |
| `refuse:N` | the logon is answered with `Result(N)` (2, 3, 5, 6 have texts of their own); 7 (wrong serial: the client clears its stored serial, a registry write), 8, 9 and 102 are refused by the parser |
| `ok` | normal |

Each planned step is noted in the log. The client side is
`s3re_launcher --lobby-logon-plan` (`tools/check_lobby.py --logon-plan`).

## FTP: the lobby banner and patch downloads (`ftp/`, `roles/banner.go`)

The client downloads two kinds of files with WinINet's FTP client
(`Menus::priv::CFTPThread`, re/lobby_protocol.md 1.3): the update files
the index server offers, and the lobby banner. `-ftp ADDR` runs a small
read-only FTP server (package `ftp`: USER/PASS (anything; logged as
`<masked>`), SYST, PWD, CWD, TYPE, MODE, STRU, NOOP, REST, PORT, EPRT,
PASV, EPSV, SIZE, RETR, QUIT; writes are refused) serving `-ftp-root`.
The game always connects to **port 21** (and anonymously, unless the
host is the hard-coded Blue Byte patch server), so use
`-ftp 127.0.0.1:21`; on Windows no rights are needed for that. Its log
lines are notes of the role `ftp`, one per command and answer
(`s1 <- RETR /banners/x.png`, `s1 -> 226 Transfer complete`), without
data addresses and ports, so two runs compare with `-diff`.

- `-banner FILE`: the server page (group 1) gets the flag 0x4000000, so
  the client asks for its image list (`GetImageList` 29) when it joins
  it; each request is answered with `ImageList` (28): a first image and,
  last, the banner `ftp://<ftp host>/FILE` with image id 7000, 7001, ...
  (a new id each time, so the client downloads again; files in turn).
  The client's lobby dialog (CLobbyDialog::ShowServerInfo 0x448d20) then
  downloads it to `<game>\Banner\Banner.png` and decodes it (PaintLib,
  libpng 1.0.2) into the banner surface.
- `-patch FILE`: the index server answers `CheckFileVersion` with a
  `PatchInfo` (18) that offers the files (dword 1, the folder's URL, the
  files with versions 1, 2, ...): the logon dialog asks whether to
  download the update, and the download dialog fetches the files to
  `<game>\Patches\` and registers them under `HKLM\...\Patches`, from
  where the game **runs** them at its next start or exit (Update.exe).
  Test equipment only: run the game against it only with the launcher's
  `--ftp-dir` (tools/check_lobby.py --patch does), which redirects the
  download and refuses the registration.

`testdata/ftp/` holds what the checks serve: `banners/*.png` (our own
pictures, made by `testdata/make_banners.py`: every colour type, Adam7,
tRNS, all ancillary chunks libpng 1.0.2 reads, mixed deflate block
kinds, and four broken files; `--check` verifies them) and `patches/*.txt` (two text files,
never anything runnable).

## Tests

`go test ./...`:

- framing round trips and parse errors (`protocol/wire_test.go`);
- reference bytes (`protocol/reference_test.go`, `messages/messages_test.go`):
  the client's first datagrams (open + CheckFileVersion, GetLobbyServerList,
  close, the ack block, open + Logon) and a Result, as hex constants that the
  in-process C++ test `LobbyServer_ReferenceBytes`
  (`src/s3re/game/net/lobby_reference_bytes.cpp`) checks against the client's
  real `CLM*` writers (`s3re_launcher.exe --test LobbyServer_ReferenceBytes`);
  our ack and data blocks are compared against them byte for byte;
- the connection logic with a fake clock (`protocol/endpoint_test.go`):
  handshake, resend times, keepalive and the 60 s timeout, adjust timeout,
  out-of-order and duplicate blocks, close handshake, restart with a new
  nonce, unknown peers, 20000 random datagrams without a panic;
- the real client's captured datagrams (`protocol/capture_test.go`,
  `testdata/`): layout, and a replay into an endpoint without errors;
- the lobby role's groups (`roles/lobby_test.go`): joins of the zones
  page, a zone and a channel (exact messages), a second client in the
  channel, leave echoes, chat noted and not relayed, logout, refusals
  (before logon, unknown group, other player id, leave of an unjoined
  group), byte layouts of 15 / 12 / 30;
- the FTP role (`ftp/ftp_test.go`): passive and active retrieval over
  real TCP, refused paths and writes, no password in the log; the banner
  image lists (`roles/banner_test.go`);
- loopback (`server/loopback_test.go`): two test clients run index ->
  lobby over real UDP and must end in Result 102 + OwnPlayer (ids 1, 2); no
  secret in the log; two runs give the same `-diff` log per role.

## Captures of the real client

`testdata/` (from the tooling branch wip/l2, `tools/udp_log.py`; format and
details in `testdata/README.md`): what the original client and our build
send to an index server that never answers. Facts the server relies on,
checked by `protocol/capture_test.go`:

- block 1 is `MessageId(1)`, `OpenConnection(nonce)`,
  `CheckFileVersion(160, 4, 1)` and a trailing `MinMissingAck(1)` (no ack
  list while there is nothing to acknowledge), so a guaranteed block may
  carry acks and is still sequenced;
- the keepalive is `MessageId(1)` + `MinMissingAck(1)` only (16 bytes);
- block 1 is repeated about every 515 ms, 10 times, then only keepalives
  every ~5.1 s (not the 750/1500/... ms of the table: open question in the
  capture's README). Our server answers the first copy and acknowledges the
  repeats again; the replay test feeds the whole capture to an endpoint.

## Decisions (where re/lobby_protocol.md is unsure)

- **Acks in a separate block**, never piggybacked on new data blocks (the
  client does the same; it appends acks only to resends, so we do too).
  Data block first, then the ack block.
- **MinMissingAck value** = (our blocks acknowledged in sequence) + 1. When
  it moves we send an ack block right away, so the client can drop its
  pending acks and become idle (its close handshake needs that to finish
  cleanly instead of timing out).
- **Lenient where the client is strict**: a malformed datagram, an ack for a
  block we never sent, or a close in an unexpected state is logged and
  ignored; the client would close the connection (data error). A close
  while we wait for the ack of our block 1 is accepted.
- **Cleanly closed connections** are forgotten as soon as both sides have
  acknowledged everything and our last ack went out; later datagrams from
  that address are logged as `unknown`. A new open (block 1) from an
  address whose connection is closed starts a new one.
- **Player ids** count up from 1 per server run, in logon order (stable for
  diffing). Result 102's value is 0.
- **Any name, password and serial are accepted**; one OwnPlayer per
  connection (a second Logon on the same connection is ignored, the client
  asserts there is only one).
- **Separate ports** for index and lobby (re/lobby_protocol.md section 6,
  item 7: reusing one address is untested).
- **Nonces**: ours like the client's (`rand() % 255 + 1`), reproducible with
  `-seed`.
- **0.0.0.0 self-addresses**: a join's address (the client's getsockname,
  0.0.0.0:port) becomes the observed IP with the client's port
  (`messages.SockAddr.WithObservedAddress`) before other clients see it.

## Unknowns / next

- Tried against the real game (2026-12-09, `tools/check_lobby.py`): see
  docs/history/lobby_server_plan.md step 3. Not answered yet: GetTextMessage (22),
  IdList/ImageList/server numbers for the server page and the message
  board, game updates (25), chat commands (34); a game group is never
  removed (its members stay until they log out).
- Two clients at once: docs/history/lobby_server_plan.md, step 3.
