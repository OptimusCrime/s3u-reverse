# Our own network layer

The network under a multiplayer game: looking for games, hosting and joining one, its players and the messages
between them, over TCP/IP. Until 2027-01-01 it had the shape of Windows' DirectPlay, which the original used.

| File | What |
|---|---|
| `src/s3re/host/network_session.h`, `.cpp` | `NetworkSession`, one computer's side of a session: the calls. A failed one throws `NetworkException` |
| `src/s3re/host/play_session.h`, `.cpp` | what a session knows: description, players, message queues, the sessions found |
| `src/s3re/host/play_transport.h`, `own_transport.cpp` | what goes over the network, directly or through the relay; one thread per `NetworkSession` |
| `src/s3re/game/framework/network_error.h` | the errors. Their numbers and names (`DPERR_...`) are the original's: the player sees them, and a host sends one to those it refuses |
| `src/s3re/game/framework/netsession_layout.h`, `local_player.h` | the game's side: `CGameNetSession` owns a `NetworkSession` and the records of the players |
| `src/s3re/host/relay_settings.h`, `.cpp` | which relay and which lobby server are used |
| `src/platform/connection.h`, `.cpp` | a TCP connection, encrypted or not |
| `src/s3re/host/secure_lobby.h`, `.cpp` | how the lobby's messages travel: what the game takes for its UDP socket |
| `src/tests/network_session_tests.cpp` | the unit tests: two or three sides in one process, over 127.0.0.1 |

All players of a game need this layer; it does not talk to Windows' DirectPlay (it could until 2026-12-31:
`docs/history/original_network_plan.md`). What it sends has not changed since.

## For checks

`S3RE_NETWORK_LOOPBACK=1` keeps everything on this computer (127.0.0.1): for the checks that
run several games here, so that Windows' firewall has nothing to ask about.

## How it works

- **Searching:** UDP. The host answers on the first free port of 47625 to 47628; a search goes
  to the address the player typed or to the local network, twice a second. The answer holds
  the session's description and its players. A session not heard of for 5 seconds is gone.
- **Joining:** the new computer connects to the host (TCP, first free port from 47630), sends
  the session's id and the password and gets a computer number and the others' addresses. It
  connects to each of them (every computer has a connection to every other); each sends its players.
  `Join` returns when all have.
- **Player ids:** computer number * 65536 + a count.
- **Messages** go over these connections, so none gets lost and they arrive in order. The
  session's thread receives them, puts them into the player's queue and sets the
  player's event.
- **Leaving:** a closed connection, or 30 seconds without a word (there is a ping every 2),
  removes the computer's players. When it was the host, the computer with the lowest number
  takes over and its player is told (`Message::Kind::kHost`).
- What comes over the network is checked: lengths and counts, and a computer speaks only for its own players
  (the host may also remove others'). Direct connections between the players are not encrypted; what goes to a server of ours is (below).

Playing over the internet: every player must be reachable
on these ports, or all use a relay (below).

## Who may play together

Every computer runs the whole simulation, so two programs whose simulations differ in anything drift apart. The original
compares a checksum of its own code; ours is the same for every build of ours, as it is made from S3.EXE. Instead
the host's session and its entry in the lobby carry **`kSimulationVersion`** (`game/net/simulation_version.h`), a number that is raised
by hand with every change after which the same map, random numbers and commands give another game (rule in
`docs/tools/runtime_checks.md`). Everything else is the original's: a game with another number is listed with the version
behind its name ("Host (1.60)"), and joining it, in the network menu or the lobby, answers with the text about another patch level.
Programs from before 2027-01-01 and the original send a checksum in the same place and are refused likewise.
Savegames still hold the original's checksum (chunk 0, read by nobody).

Checks: `src/tests/simulation_version_tests.cpp`; `check_multiplayer.py --other-version --seconds 90` (the guest gets
`--simulation-version 999999`).

## Encryption: the relay and the lobby

Since 2027-01-02 every connection to a server of ours (`s3lobby`: index, lobby, relay) is TLS 1.3 over TCP. Somebody on the
way learns who talks to the server, when and how much, and nothing else. There is no unencrypted way left in `s3lobby`, and no falling
back: the relay's protocol number is "S3R2", the logon's 15, and older programs and servers are refused.

**The server is known by its key**, not by a name, an authority or a date. `s3lobby` makes the key at its first start and
prints its fingerprint: the SHA-256 of the public key (the certificate's `SubjectPublicKeyInfo`) as 52 letters and digits (a to z, 2
to 7; hyphens and capitals don't matter). The player enters it with the address, `HOST:PORT#FINGERPRINT`, for the relay and for the lobby:

- **With a fingerprint** a server with another key gets nothing of ours, and the log says why ("its key is not the one ...").
- **Without one** the connection is encrypted but the log says `WARNING: ... NOT CHECKED`, and which key the server has shown:
  that protects from listeners, not from somebody who pretends to be the server.
- A fingerprint that is none (a letter missing) makes the address invalid. It is never ignored.

The index server names the lobby servers by number only, without keys. So they need the key of one of the index servers the player
entered; `s3lobby` has one key for all its roles.

**On our side** it is Mbed TLS (`cmake/MbedTls.cmake`; only what TLS 1.3 needs), on the server's Go's standard library. The library
is built without locks, so one mutex is around each call to it (none waits for the network). The certificate itself is not verified
(`VERIFY_NONE`): what counts is its key, and the handshake proves that the server holds it. A received piece may wait inside the library, where `select`
doesn't see it, so whoever reads goes on until nothing is left. A connection that ends without TLS's goodbye was cut off.

**The lobby.** The game still sends datagrams with numbers, acknowledgements and resends (`re/lobby_protocol.md`). Its
functions of `wsock32.dll` (`src/portable/system/internet_library.cpp`) put each one behind its length (u16, low byte first) into the TCP
connection to its address, made with the first one; an empty one is not allowed. No port is opened. The logon has the number 15 and an **empty serial number**: our
server has no use for it. The program's own check of the serial is as it was.

**The player sets the lobby server** like the relay: `s3re --lobby-server HOST[:PORT][#FINGERPRINT]` (3344 without a port), `S3RE_LOBBY_SERVER`, or for good
`s3re --settings LobbyServer=...`; else the original's list counts (its default is Blue Byte's old server, which would be asked encrypted and unchecked).

**The one exception: the test server** (`tools/lobby_server/server`) speaks the original's UDP protocol, because its runs are compared
with S3.EXE. Our program does too when `S3RE_LOBBY_CLEARTEXT=1` says so (`--lobby-cleartext` of `tools/portable_launcher.py`; the checks
pass it, `s3re` has no such option). Then it sends logon 14 with the serial, as the original, writes `WARNING: NOT ENCRYPTED` into the log, sends to 127.x.x.x only,
and refuses an address with a fingerprint. It never chooses this by itself.

**What this doesn't cover:** the relay's owner can read what goes through it (below), the lobby's owner the chat; direct games
between players, and the FTP downloads a lobby server may offer (`s3lobby` offers none), go in clear.

## The relay: playing without open ports

Behind a home router a player can't be reached, so direct connections need port forwarding.
With a relay (off by default) the network layer opens no port at all: every connection goes out
to it, a role of our Go server `s3lobby` (`tools/lobby_server/relay`). All players of a
session must use the same relay, and only our own network layer can.

**How a player sets it** (the game has no dialog for it yet). `HOST[:PORT][#FINGERPRINT]` is a name or an IPv4 address; without a port it is
3346; the fingerprint is the server's ("Encryption" above). `KEY` only when the relay's owner gave one. The first of these that is there counts:

1. for one start: `s3re --network-relay HOST[:PORT][#FINGERPRINT]` (and `--network-relay-key KEY`); `--network-relay none`
   plays without the stored one;
2. the environment variables `S3RE_NETWORK_RELAY` and `S3RE_NETWORK_RELAY_KEY`, which the checks use;
3. for good: `s3re --settings NetworkRelay=HOST[:PORT][#FINGERPRINT]` (and `NetworkRelayKey=KEY`), in the game's folder like all of
   `--settings`; `NetworkRelay=none` takes it away. It is stored with the game's other settings (`s3re_settings.txt`).

There is no default relay: without any of these games connect directly. A stored key is sent only to the stored relay.
`--settings` refuses an address that is none; from the other two places it is an error in `s3re.log` ("is no address of a
relay"), and games connect directly. Code: `src/s3re/host/relay_settings.h`, `src/portable/launch_options.h`.

**The relay joins connections; it doesn't know the game's messages.** Each computer still has
one connection to every other one, with the same frames as above; each is made of two TCP
connections to the relay, which copies the bytes between them. So numbering, pings, time-outs
and the change of the host are the code that direct connections use, and no computer can speak
for another one: that follows from the connection, not from a number in a message. The price is
a pair of connections per pair of computers instead of one per computer (28 pairs with 8
players), and that a message to all is sent once per player, as without the relay.

**An address the player types** is searched directly all the same, next to the relay: the list shows the sessions of both, and
each is joined the way it was found (`Found::relayed`); a session goes wholly through the relay or not at all.
So a game on a computer with open ports can be joined with a relay set, also when the relay can't be reached; a direct join
opens a port as without a relay. Without an address only the relay is asked, not the local network. A *host* with a relay is
found there alone, and can't open a game while the relay can't be reached (`docs/todo/network.md` has the larger design). In the lobby
the address is the one the game's entry has, not one that was typed. Until 2027-01-01 a typed address was ignored with a relay set, without a word.

Frames as above: `[u32 length][u8 type][body]` (the length counts the type and the body), low byte first, texts and blocks with a u32
length. Everything is inside TLS. Every connection starts with `Hello`: u32 "S3R2", the key (text), u8 purpose:

| Purpose | Then | Answer |
|---|---|---|
| 1 control | - | `Welcome`: u32 address, 16 secret bytes. Stays open |
| 2 connect | the 16 secret bytes, u32 address of the other computer | `Connected`, or `Refused` |
| 3 accept | 16 bytes: the ticket | `Connected`, or `Refused` |

After `Connected` the connection carries the two computers' bytes and nothing of the relay's.

On the control connection:

- **Registration:** the host sends `Publish` (u32 session flags, the session's and the
  application's id, the password, a block: the search answer) whenever something in it
  changes, and `Unpublish` when it leaves. The entry goes with its connection. An entry of the
  same session by another computer is taken only when the first is gone (change of the host).
- **Searching:** `Search` (u32 number, the application's id, the password) gets a `Found` per
  session (the number, u8 whether the password matches, the host's address, the block).
- **Joining:** the new computer connects to the host's address; the host gets `Incoming` (the
  caller's address, a ticket), opens a connection with the ticket, and the relay joins the two.
  The host answers the join request with the other computers' addresses, as ever; an address is
  the relay's random number in place of an IP address. Nobody learns another player's IP address.
- `Ping` both ways every 10 seconds.

**Limits** (configurable: `tools/lobby_server/OPERATING.md`): connections in all and per IP
address, sessions, bytes per second of a connection (the relay reads more slowly, so the sender
waits), 64 KiB for a control frame, 4 KiB for the search answer, 5 searches a second. Nothing
piles up in the relay: a pipe holds one buffer of 16 KiB each way, a control connection a short
queue. **Time-outs:** 10 seconds for the Hello and for a ticket, 60 seconds without a byte on a
connection (the game pings every 2 seconds), 20 seconds for a write the receiver doesn't take.

**Trust:** nobody on the way can read anything, but the relay itself sees everything in clear, also the session's password (kept in memory, not
logged). It is trusted with that, and with handing the right addresses out; the host checks the
password itself. The key only keeps strangers from using the relay.

**When the control connection breaks**, it is made again with a new address; the running
session's connections are separate and go on if they can. New players can then join only through
computers that know the new address, that is the host's; a session with others in it whose
control connection broke can no longer take new players.

## Behaviour that is not obvious

It is that of Windows' DirectPlay, which the game was written for: until 2026-12-31 a test ran one script with three
computers through both and compared every result and message. The unit tests keep the most of it.

- A search that goes on keeps the application, password and choice it was started with until
  it is stopped; stopping forgets the sessions found. A join refused because the session is closed doesn't end the search.
- `SetPlayerData` and `Change` also send
  their message to the caller's own player; a message to oneself is not delivered.
- A player the host throws out gets "player left" about itself, as its last message.
- After a session the game makes a new `NetworkSession` for the same address (`CGameNetSession::DPClose`), so the menu's search goes on.

## Checks

- `python tools/check_multiplayer.py --standalone` (two games;
  `--lobby` through our lobby server, `--players 3`); `--against-original` compares with two originals
  over Windows' DirectPlay.
- The relay: `src/tests/relay_tests.cpp`, `relay_setting_tests.cpp`; `go test ./relay` in `tools/lobby_server`; `check_multiplayer.py ... --relay` (whole games).
- Encryption: `src/tests/connection_tests.cpp`, `secure_lobby_tests.cpp`; `go test ./secure ./service`; `check_s3lobby.py` (also `--wrong-key`, `--without-key`) and
  `check_multiplayer.py --lobby --s3lobby`. In these and with `--relay` everything goes through a tap (`tools/s3lobby.py`), and the check fails when the password can be read in it.
