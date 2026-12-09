# lobbyserver: our Settlers 3 lobby server (test equipment)

A replacement for the Blue Byte lobby servers, written in Go (standard
library only), so the original `S3.EXE` and our hooked build can log on to
something we control and their lobby traffic can be compared. Plan:
`docs/lobby_server_plan.md`; everything the client expects:
`re/lobby_protocol.md` (framing, protocol messages, message catalogue,
result codes, with addresses).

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
  (Message14), the 16-byte sockaddr; `Describe` for the log (also decodes
  AddPlayerToGroup 12, RemovePlayerFromGroup 13, Logout 10,
  GetTextMessage 22, GetImageList 29, ChatMessage 11/30, ChatCommand 34).
- `roles/`: index server: CheckFileVersion -> Result 9 (up to date; never
  patches), GetLobbyServerList -> one entry (the lobby role); lobby server:
  Logon -> Result 102, then OwnPlayer(player id); Logout is noted. Other
  messages are acknowledged and logged, not answered yet.
- `server/`: the two UDP sockets, one goroutine each, 50 ms timer tick.
- `testclient/`: a minimal client (one UDP socket, the client's block and
  ack layout, block 1 with the trailing MinMissingAck(1) as captured) that
  runs the minimal logon sequence; used by the loopback test.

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
- **0.0.0.0 self-addresses**: no message handled so far carries one
  (Logon has no address); `messages.SockAddr.WithObservedAddress` is ready
  for the group joins (12) and game records of the next steps.

## Unknowns / next

- Not tried against the real game yet (the lead runs it with the launcher's
  `--lobby-server` option). Watch for: the client accepting our block 1
  (state 1 -> 3), message 6 being accepted (it needs the connection idle),
  the index close handshake ending cleanly, the lobby dialog opening.
- After logon the lobby dialog joins groups (AddPlayerToGroup 12 for groups
  1, 2, 3, 4, 30..38); the server logs those but does not answer yet (step 3
  of the plan: AddGroupToGroup / AddPlayerToGroup answers).
