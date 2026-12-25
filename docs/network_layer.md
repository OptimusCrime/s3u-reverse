# Our own network layer (DirectPlay replacement)

64-bit Windows has no DirectPlay, and neither has macOS. `src/s3re/host/direct_play.cpp`
implements what the game uses of `IDirectPlay4A` and `IDirectPlayLobby3A`
(`game/framework/direct_play.h`) over TCP/IP. The game's own network code above it
(`CGameNetSession`, the lockstep protocol, the lobby client) is unchanged.

**It does not talk to Windows' DirectPlay**: all players of a game need this layer (a
choice for now; talking to the original means reimplementing DirectPlay's undocumented
packets).

## When it is used

| Build | DirectPlay |
|---|---|
| 64-bit | always ours |
| 32-bit direct build | Windows'; ours with `S3RE_OWN_NETWORK=1` |
| injected build | Windows' (the original's code runs there too) |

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
on these ports.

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

- `s3re_launcher --test OwnDirectPlay`
- `python tools/check_multiplayer.py --standalone --build x64/Release` (two 64-bit games;
  `--lobby` through our lobby server, `--players 3`), or `--build x86-direct/Release
  --own-network` for the 32-bit build; `--against-original` compares with two originals
  over Windows' DirectPlay.
