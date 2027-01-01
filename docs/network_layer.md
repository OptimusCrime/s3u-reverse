# Our own network layer (DirectPlay replacement)

64-bit Windows has no DirectPlay, and neither has macOS. `src/s3re/host/direct_play.cpp`
implements what the game uses of `IDirectPlay4A` and `IDirectPlayLobby3A`
(`game/framework/direct_play.h`) over TCP/IP. The game's own network code above it
(`CGameNetSession`, the lockstep protocol, the lobby client) is unchanged.

**By default it does not talk to Windows' DirectPlay**: all players of a game need this layer.
Until 2026-12-31 it could also speak the packets of Windows' DirectPlay, for games with the original
(`docs/history/original_network_plan.md`).

## For checks

`S3RE_NETWORK_LOOPBACK=1` keeps everything on this computer (127.0.0.1): for the checks that
run several games here, so that Windows' firewall has nothing to ask about.

## How it works

- **Searching:** UDP. The host answers on the first free port of 47625 to 47628; a search goes
  to the address the player typed or to the local network, twice a second. The answer holds
  the session's description and its players. A session not heard of for 5 seconds is gone.
- **Joining:** the new computer connects to the host (TCP, first free port from 47630), sends
  the session's id and the password and gets a computer number and the others' addresses. It
  connects to each of them (every computer has a connection to every other, as with
  DirectPlay); each sends its players. `Open` returns when all have.
- **Player ids:** computer number * 65536 + a count.
- **Messages** go over these connections, so they are all guaranteed and in order. A thread
  per DirectPlay object receives them, puts them into the player's queue and sets the
  player's event.
- **Leaving:** a closed connection, or 30 seconds without a word (there is a ping every 2),
  removes the computer's players. When it was the host, the computer with the lowest number
  takes over and its player gets `DPSYS_HOST`.
- What comes over the network is checked: lengths and counts, and a computer speaks only for its own players
  (the host may also remove others'). Nothing is encrypted; neither is DirectPlay's.

Playing over the internet needs the same as with DirectPlay: every player must be reachable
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

## The relay: playing without open ports

Behind a home router a player can't be reached, so direct connections need port forwarding.
With `S3RE_NETWORK_RELAY=HOST[:PORT]` (off by default; port 3346; `S3RE_NETWORK_RELAY_KEY=TEXT`
when the relay wants a key) the network layer opens no port at all: every connection goes out
to the relay, a role of our Go server `s3lobby` (`tools/lobby_server/relay`). All players of a
session must use the same relay, and only our own network layer can.

**The relay joins connections; it doesn't know the game's messages.** Each computer still has
one connection to every other one, with the same frames as above; each is made of two TCP
connections to the relay, which copies the bytes between them. So numbering, pings, time-outs
and the change of the host are the code that direct connections use, and no computer can speak
for another one: that follows from the connection, not from a number in a message. The price is
a pair of connections per pair of computers instead of one per computer (28 pairs with 8
players), and that a message to all is sent once per player, as without the relay.

Frames as above: `[u32 length][u8 type][body]`, low byte first, texts and blocks with a u32
length. Every connection starts with `Hello`: u32 "S3R1", the key (text), u8 purpose:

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

**Trust:** the relay sees everything in clear, also the session's password (kept in memory, not
logged). It is trusted with that, and with handing the right addresses out; the host checks the
password itself. The key only keeps strangers from using the relay.

**When the control connection breaks**, it is made again with a new address; the running
session's connections are separate and go on if they can. New players can then join only through
computers that know the new address, that is the host's; a session with others in it whose
control connection broke can no longer take new players.

## Behaviour copied from Windows' DirectPlay

The in-process test `OwnDirectPlay_MatchesWindows` (`host/direct_play_tests.cpp`) runs one
script with three computers through both and compares every result, list and message (162
lines, about 80 seconds; needs the Windows feature "DirectPlay"). Not obvious, found by it:

- A search that goes on keeps the application, password and flags it was started with until
  it is stopped; stopping forgets the sessions found; stopping without a search fails
  (`DPERR_GENERIC`). A join refused because the session is closed doesn't end the search.
- "Player created" counts the new player in; `SetPlayerData` and `SetSessionDesc` also send
  their message to the caller's own player; a message to oneself is not delivered.
- A player the host removes gets "player destroyed" about itself (flag `DPPLAYER_LOCAL`).
- A computer that joined does not see the session's password.

Not compared: a computer that vanishes without closing (its time-out), modem and serial
connections (the game offers neither), groups (unused), and starting the game from a
DirectPlay lobby program (`DPERR_NOTLOBBIED` always).

## Checks

- `python tools/check_multiplayer.py --standalone` (two games;
  `--lobby` through our lobby server, `--players 3`); `--against-original` compares with two originals
  over Windows' DirectPlay.
- The relay: `go test ./relay` in `tools/lobby_server`; `check_multiplayer.py ... --relay` (whole games).
