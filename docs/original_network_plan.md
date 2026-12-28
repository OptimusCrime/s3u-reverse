# Network games with the original game

The goal (`docs/todo/network.md`): people with our program and people with the original S3.EXE in one network
game. The game's own messages are the same in both; missing is what carries them, the packets of Windows'
DirectPlay. **Stages 1 to 3 are built (2026-12-28): with `S3RE_NETWORK_PROTOCOL=directplay` ours speaks these packets, also in one session with
Windows' DirectPlay.** Games of S3.EXE with our program on one computer are tick for tick the same (stage 4). Our present network layer: `docs/network_layer.md`.

**In short:** the packets are published by Microsoft and the game needs a small part of them: 17 of the 49 messages
and the game's own data, over plain TCP and UDP. The "reliable protocol", the hard part, is **not** used over TCP/IP. Reading and
writing the messages can be tested on every system; whether they are right only Windows can tell.

How sure a statement is: **[spec]** Microsoft's specification, **[code]** our verified source, **[Wine]** Wine's tests
(they speak the protocol with fake packets and are written to pass on Windows too; not run by us), **[guess]** ours.

## Sources

| Source | Used for |
|---|---|
| [\[MC-DPL4CS\]](https://learn.microsoft.com/en-us/openspecs/windows_protocols/mc-dpl4cs/) "DirectPlay 4 Protocol: Core and Service Providers", revision 20.0, 2024-04-23 | sessions, players, data. "CS" below |
| [\[MC-DPL4R\]](https://learn.microsoft.com/en-us/openspecs/windows_protocols/mc-dpl4r/) "DirectPlay 4 Protocol: Reliable", revision 15.0, 2024-04-23 | the envelope for sessions with the "DirectPlay protocol" flag. "R" below |
| Wine: `dlls/dplayx/tests/dplayx.c`, `dlls/dpwsockx/dpwsockx_main.c` (LGPL) | cross-check. **Read only, copy nothing**; never open it while writing our code |
| Wireshark's `packet-dplay.c` (GPL; same rule) | reads captures; incomplete ([wiki](https://wiki.wireshark.org/DPlay)) |
| Microsoft KB 240429 ([copy](https://infania.net/misc/kbarchive/kb/240/Q240429/index.html)) | ports for firewalls |

**Versions.** The game creates `CLSID_DirectPlay` with `IDirectPlay4A` and `IDirectPlayLobby3A`
(`CDirectPlay::DPConnect` 0x5c07f0, `DPLConnect` 0x5c0830, `game/framework/directx_play.cpp`) [code]. The interface doesn't matter for the packets: all of
dplayx.dll speaks the DirectPlay 4 protocol, in the dialect of the installed DLL (CS note 2) [spec]: 9 = DirectX 6,
10 and 11 = 6.1, 12 = 7.1, 13 = 8, 14 = 9 (CS 2.2.3). Windows Vista and later bring 14. DirectPlay 8 ([MC-DPL8CS]) is another protocol, not needed.

## What the game uses

All **[code]**. Files under `src/s3re/game/`; `ui/`, `net/`, `framework/` left out where clear.

| Call | Where | With what |
|---|---|---|
| `EnumConnections` | `CGameNetSession::GetConnections` 0x5bbb00 | flag 1. Modem and serial are taken out (`GetUsableConnections` 0x46fca0, `net_session_connections.cpp`) |
| `CreateCompoundAddress` | `CTCPConnectionShortcut` 0x5bacb0 (`directx_netsession_game.cpp`) | service provider TCP/IP + `DPAID_INet`, the typed address as text (may be empty) |
| `InitializeConnection` | `CGameNetSession::Connect` 0x5bb810 | that address, flags 0 |
| `GetCaps` | `CNetSession::OpenGame` 0x46ff80 (`net_session_open.cpp`) | flag 1 (guaranteed); only bit 0x40, "guaranteed supported", is read |
| `EnumSessions` | menu: `RefreshSessionLists` 0x461f60 (`menu_net_thread_sessions.cpp`) | flags 0x11 (available, async), application id, the typed password or "", time-out 0 |
| | from the lobby: `FindSession` 0x5bbed0 | flags 2 (all) + 0x10, up to 20 seconds, then 0x20 (stop); password "ein13password" (`menu_net_thread_open.cpp`) |
| `EnumPlayers` | `CDirectPlay::GetPlayers` 0x5bbfe0 | flag 0x80 with a session's id: the players of a session **not joined** (the one selected in the list) |
| `Open` | `OpenGame` 0x46ff80 | 2 create / 1 join; description below |
| `CreatePlayer` | `CNetSession::CreateLocalPlayer` 0x470250 | one per computer, short and long name, a data block (`CLMPlayerdata`: clan, text), an event, flags 0 |
| `Send` | `CLocalPlayer::Send` (`directx_play_players.cpp`) | to one player or 0 (all); flag 1 guaranteed or 0 |
| `Receive`, `GetMessageCount` | same file | by receiving player; purely local |
| `GetPlayerData` | wrapper only | local |
| `GetSessionDesc`, `SetSessionDesc` | `SetMaxPlayers`, `CloseJoining` 0x471510 (`net_session_small.cpp`) | the number of players; flags \|= 0x21 (no joining, no new players) at the start |
| `DestroyPlayer` | `CLocalPlayer::Clear` | its own player |
| `Close` | `CGameNetSession` | leaving |

Not used: groups, `SetPlayerData` (only its wrapper exists, no caller found), names changed later, DirectPlay's chat, secure sessions. Starting from a
DirectPlay lobby program (`ReadConnectionSettings`) stays unsupported, as today.

**Session description** (`net_session_open.cpp`): size 0x50, flags **0x44** = change of host (0x4) + keep-alive (0x40);
+0x200 when private; +0x2000 "DirectPlay protocol" **only if `GetCaps` lacks bit 0x40**; the application id
at 0x6970f8; maximum of players; name; password ("" when none); user values 1 and 2 the build info, 3 the version, 4 bit 0
"Amazons". A guest refuses to join when the build info differs (`connection_join_game.cpp`), so ours must
send the original's values, as it does.

**So: peer to peer.** Neither the client/server (0x1000) nor the multicast server flag (0x800) is ever set:
everybody has connections to everybody, data goes straight to its receiver, and CS's "ask for multicast" messages don't occur.

**And no reliable protocol over TCP/IP**, provided `GetCaps` reports bit 0x40 there. Wine's test expects it of
Windows' TCP/IP provider, for guaranteed and other messages [Wine]; the old [SDK text](https://techshelps.github.io/MSDN/DXMEDIA/directx/dxm/help/dplay/dpbu0082.htm) says the bit is set when the provider can guarantee delivery. Our own test never
compares the capabilities on a connected object, but the recorded game answers it: **yes** (question 1 below).

**What it sends:**

| Messages | Guaranteed | Bytes at most |
|---|---|---|
| waiting room: game setup 0x19 (`net_session_add_player.cpp`) | yes | 315 |
| player lists 0x14 / 0x1a (`net_session_setups.cpp`) | yes | 5 + 24 per player |
| chat keys 0x1b (`net_session_send_keys.cpp`) | yes | 2,048, in practice a few |
| kick, load-game info, new host, last common step | yes | 8 to 20 |
| waiting room's "alive" 0x10, every 2.5 s (`net_session_send_alive.cpp`) | **no** | 12 |
| the game itself: steps and commands (`net_thread_bundle_server.cpp`, `_client.cpp`, `net_thread_send_mask.cpp`) | **no** | about 1,300 (from the loop's limits) |

The game itself runs on messages that may get lost: it has its own checksum, acknowledgement and resending, and sends each bundle
twice. **Ours carries everything over TCP today and ignores the flag**; with originals, flag 0 must go over UDP,
where loss, doubles and changed order are normal. The game's code for that is the original's, but in our builds it has hardly ever
been needed. None of these comes near a UDP packet's limit, so CS's splitting of large messages
(2.2.39 to 2.2.41) is not needed for sending [guess]; receiving it: refuse and log.

## The protocol, as far as needed

### Ports and connections

- **UDP 47624**: the host listens for searches (CS 3.2.3) [spec]. KB 240429 names *TCP* 47624 for the first
  connection. We listen on both; question 2.
- **2300 to 2400**, TCP and UDP: each program's own ports (CS 2.1) [spec]; TCP from 2300 to 2349, UDP from
  2350 to 2399 [Wine].
- **Two TCP connections per pair of computers**, one each way: whoever has something to say connects to the
  other's TCP port and only writes there; answers come on the other's connection [Wine; spec for the search answer].
  **This is the greatest difference from ours**, and why joining needs an open port on the *guest* too.
- Everything DirectPlay itself says goes over TCP, except search (UDP) and ping (UDP) [Wine].

### The frame

Low byte first; texts are UTF-16 with a closing zero (the game's calls are ANSI: Windows converts by code page, ours by 1252); offsets count from the signature
(the examples in CS 4.1 and 4.2 add up only so).

```
[u32 size | 0xFAB00000]  size of the whole, 20 bits    \ "provider header", 20 bytes
[16 sockaddr]            u16 2, u16 port (high byte first), u32 0, 8 zeros   / (the sender's TCP port)
[u32 'play' 0x79616c70][u16 command][u16 dialect]      8 bytes, not on the game's own data
```

- The address in it is 0.0.0.0: the receiver takes the IP address from the socket and the port from here.
- CS 2.2.6 (picture and text) puts `Version` before `Command`, Wine and Wireshark the other way round: command first. CS's own
  examples (4.1, 4.2) list it first too.
- **The game's data**: `[u32 from][u32 to][bytes]`; over TCP behind the provider header, **over UDP
  without any header** (CS 2.2.45, 3.1.4.16.2; Wine). `to` = 0 stays 0 for "all", sent to each computer once.
- Is a packet DirectPlay's or the game's? CS 3.1.5 looks for 'play' at offset 8, CS 3.1.4.16.2 speaks of offset 20 "into the data";
  20 fits the frame, and Wireshark looks there. Data that would be mistaken for it travels wrapped [25, 2.2.47]; the game's should never be [guess].

### Call by call

Numbers in brackets: command, section of CS.

| Call | On the wire |
|---|---|
| `EnumSessions` | search [2, 2.2.29] by UDP to port 47624: application id, password offset (32, or 0), flags, password. Broadcast 255.255.255.255; with a typed address to that computer [guess; Wine sees it arrive on 127.0.0.1]. Repeated while async. The host **connects by TCP** to the searcher's port and sends the answer [1, 2.2.30]: description (80 bytes), name offset (92), name. Who is answered: 3.2.5.3 |
| `EnumPlayers`, not joined | question [4, 2.2.27], no body, to the host by TCP; answer [41, 2.2.53] as in joining |
| `Open`, create | nothing sent; listen on 47624; a new session id; a random number in the description's `Reserved1` |
| `Open`, join | see "Joining" |
| `CreatePlayer` | [5, 2.2.49] flags 0x8 to the host; id in [7, 2.2.50]; then [8, 2.2.21] with names, addresses and data to **every** computer; no answer |
| `Send` guaranteed | the game's data over the TCP connection |
| `Send` otherwise | the game's data over UDP to the player's datagram port |
| `SetSessionDesc` | [26, 2.2.51] from the host to all: description, name, password |
| `DestroyPlayer` | [11, 2.2.25] to all |
| `Close` | [11] for the player, then for the computer's system player (3.1.5.14); then the connections close |
| keep-alive | below |
| `GetCaps`, `Receive`, `GetSessionDesc`, ... | nothing: answered locally |

### Joining (CS 4.3; 3.1.5.1, 3.2.5.4 to 3.2.5.6)

1. Guest to host: request an id [5], flags 0x9 (system player, local). Every computer has one **system player** the game never sees.
2. Host: [7] id, 24 zero bytes, two zero offsets, result. Refused: `DPERR_NONEWPLAYERS` when full or closed.
3. Guest: [19, 2.2.11] its system player as a "packed player" (2.2.2, 48 bytes + names, 32 bytes of addresses, data),
   password, and a last dword. CS calls that the tick count; Wine's test expects **the session's `Reserved1`**, and Wireshark's source notes that it looks like an id. We send `Reserved1`; question 4.
4. Host to each other computer: [46, 2.2.8] the same packed player, now with the guest's IP address filled in (note 22). Each
   answers [47, 2.2.9] to the host. At most 15 seconds (3.2.6.1).
5. Host to guest: [41, 2.2.53] description, name, password and all players as "super-packed players" (2.2.3: 16
   fixed bytes, the last four of them the mask; always a system player's version or another one's system player; then what the mask names).
   Sent after 15 seconds also if not everybody answered. The number of records is the sum of three counts, the third "shortcuts"; in the
   older [3] Windows leaves that one uninitialized (note 9): should it do so here, our reader refuses the message (question 7). Or [36, 2.2.10] with an error; probably the answer to a wrong password [guess].
6. `Open` returns; then `CreatePlayer`. The guest waits 5 seconds for each answer (3.1.2.2).

A dialect of 13 or more also knows [56, 2.2.22]: "the player I made lately, in case you missed it". Received, treat it as
[8]; sending it is right only as CS 2.2.22 lists.

**Player ids** (3.2.5.4): the lowest 16 bits the place in the table, the upper 16 a count, all XOR `Reserved1`.
Ours are computer number * 65536 + count; the game treats ids as opaque, but our code uses `Player::Computer()`. With
DirectPlay a player's computer is its `SystemPlayerID`.

### Keep-alive and leaving

- Every 35 seconds a computer that said nothing gets a ping [22, 2.2.42] and answers [23] with the same tick count. The host asks all, guests
  only the host; 8 unanswered: gone (3.1.2.5, 3.1.6.2, 3.2.6.2). Over UDP with the provider header [Wine].
  That is nearly five minutes; the game's own time-outs (`net_thread_timeouts.cpp`, `net_thread_left_players.cpp`) act first.
- "You are dead" [24, 2.2.55] comes only from the host: to somebody unknown who sends a ping or an answer to one (3.2.5.10, 3.2.5.11), and to
  whoever sends the host a [53] (3.1.5.32). Guests ignore unknown pings (3.1.5.30). Whoever receives [24] has lost the session.
- **The host leaves** (3.1.7.1): the system player with the **lowest id** takes over, announces itself with [53, 2.2.33]
  and its player gets `DPSYS_HOST`. If it isn't us: ping until that comes. The specification itself calls
  this fragile when several leave at once. The game's part: `CNetSession` slots 7 and 11, `CNetThread::OnNetNewHost`.
- A lost connection without [11]: probably the same as leaving at the next failed send [guess]; question 6.

**Messages needed:** 1, 2, 4, 5, 7, 8, 11, 19, 22, 23, 24, 26, 36, 41, 46, 47, 53 and the game's data; 56 only to read. Any other: log and ignore.

## What the recordings showed (2026-12-28)

Recorded while Windows' own DirectPlay objects played the script of `direct_play_tests.cpp` on 127.0.0.1. All packets are read by our
reader without a byte left over; 103 of them are a test now (`tools/directplay_packets_recorded/script.txt`).

| | Question | Answer |
|---|---|---|
| 1 | Does `GetCaps` report bit 0x40 over TCP/IP? | **yes**: a real game's description has flags 0x44, so the reliable protocol (R) is not used |
| 2 | How a typed address is searched | by UDP **and** by TCP to 47624, each gets an answer. Without an address: by UDP to 255.255.255.255 |
| 3 | Empty password, private sessions | an empty text, not offset 0. Without the password a session that has one answers searches with flag 0x40 only; a private one only the right password |
| 4 | The last dword of [19] | the session's `Reserved1`, as Wine says |
| 5 | Connections | one each way, kept and used again; ended about 5 seconds after leaving |
| 6 | Leaving | [11] for the player, then for its system player. The host leaving two others: 2.5 seconds later [53] from the new host, flags 7 (script "hostleaves"). A killed program: not recorded, but played (stage 6) |
| 7 | Undefined bytes and flags | names count their closing zero; the 6 bytes behind the player are in [8], not in [56]; the counts of groups and shortcuts are 0; [26] holds stray pointers. Flags: [41] system players 5, the host's f, players 4, the host's own c; [19] 9; [46] 5; [8] 8 |
| 8 | Dialect | 14 |
| 9 | Who holds port 47624 | `dplaysvr.exe` (seen with `netstat`). It passes searches on to the host's UDP port, with token 0xCAB and the sender's address filled in, and keeps the port until the host's **program** ends, not only its session |

- A wrong password: the id is still given [7], then [36] with 0x88770154. Joining a closed session sends nothing.
- Ids: `(uses << 16 | place) ^ Reserved1`, the lowest free place. The host removes a player with [11] to all.
- `SetPlayerData` without guarantee goes by UDP [15].

### Recording more

As administrator, without Wireshark: `tools/capture_packets.py OUT.pcap -- COMMAND` (127.0.0.1; `--address` for another address of
this computer); shown by `tools/directplay_packets.py OUT.pcap [--connections]`. Recordings hold the players' and possibly the
computer's names and addresses: **they stay in `build/`**.

## Firewalls, home routers, Windows

- **Every player** needs incoming TCP and UDP 2300 to 2400; the host also 47624 (UDP, TCP to be safe). Not
  only the host: hosts connect back to guests, and guests to each other.
- **Behind a home router** port forwarding on every side; two players behind one router can't both have the same ports, and
  one of them on the host's side is known to the others by its local address. That is the original's own limit. A VPN (one virtual
  local network) is the way that works without all this [guess].
- **Our relay can't help:** the original can't speak to it. A small program next to an original that passes its packets on through the
  relay is imaginable, but another project.
- **Lobby games** use the same DirectPlay session, found through the host's address from the lobby: same ports, same rules.
- **`directplay.cmd`** of the GOG release switches on the Windows feature "DirectPlay" with DISM (needs an administrator, once); also in Windows
  10 and 11 under "Legacy Components". Players with the original need it, ours doesn't. It doesn't open the firewall: Windows asks at the first start, and
  `dplaysvr.exe` may need permission of its own [guess].
- **S3.EXE and S3_multi.EXE** differ in 7 bytes, none known to touch the network code: both should play with us [guess].
- **One computer:** ports from 2300 up are shared by taking the next free one, but only one program holds 47624. Next to an original that hosts, ours can join, not host.
- **macOS** asks for access to the local network; `tools/mac_app.py` has the text for it. The application firewall may ask as well.
- Nothing is encrypted or authenticated (CS 5.1). As today: check every length, count and offset, and accept messages about a player only from its own computer or the host.

## How to build it

**Where** (`src/s3re/host/`):

- `direct_play.cpp`: the game's *calls*; `play_session.{h,cpp}`: the session as this computer knows it (players, queues, events);
- `play_transport.h`: what carries it to the others: search, host, join, players, data, description, leave. Two of them:
  `own_transport.cpp` (ours over TCP and through the relay, unchanged) and `directplay_transport.cpp` (Windows' packets, with
  `directplay_messages.{h,cpp}`: bytes to records and back, no sockets).

**Which one:** all computers of a session must speak the same. During the work: `S3RE_NETWORK_PROTOCOL=directplay`. Proposal for the
end: DirectPlay's for every direct connection, ours only through the relay; a search then finds everybody and nobody has to choose. **The user's decision**, after stage 5.

| Stage | What | Check | Where |
|---|---|---|---|
| 0 | **passes, 2026-12-28.** `check_multiplayer.py --mixed`: one original and one injected 32-bit build of ours, both through *Windows'* DirectPlay | both traces identical over 1,500 ticks, each as host once. This proves that the game's own messages fit, apart from the protocol | PC |
| 1 | `directplay_messages`: write and read each message | **built, see below.** The two examples of CS 4 (70 and 128 bytes), written and read; every message there and back; cut and damaged packets under the address and undefined-behaviour checks (`build_clang.py --check`); later the packets of the captures, byte for byte apart from listed fields | Mac, light |
| 2 | Split `direct_play.cpp`; the new transport | **built, see below**; the 162 lines of our usual connections unchanged; ours with ours over the new packets the same; a game of 1,500 ticks on Linux, also with losses, identical | any |
| 3 | **The test's script with mixed objects**, Windows' and ours, in all eight combinations of three computers | **passes, 24 of 24** (three scripts), 2026-12-28 | PC (32-bit build, no game window) |
| 4 | **passes on one PC, 2026-12-28.** Whole games: `--mixed` with our protocol against the original, then the 64-bit and the portable build; 3 players; with computer players and `--fixed-delay 40` | identical traces, each side as host once; lobby game once | PC, game lock |
| 5 | Two computers: the Mac's program and the original on the PC, host on either side, search by broadcast and by address, a whole game by hand | traces (`--trace-determinism`) identical; the user plays | Mac + PC |
| 6 | **played on one PC, see below.** Pings, vanished computers, the host leaving, wrong password, full and closed games | captures B, C, E and the same runs mixed; `check_multiplayer.py --host-ticks`, `--kick`, `--give-up` | Mac with ours, then PC |
| 7 | The choice above, ports and firewall in the user's guide, `network_layer.md` | | |

**Stage 1 as built (2026-12-28):** `src/s3re/host/directplay_messages.{h,cpp}`; the check is `src/platform/directplay_messages_check.cpp`.

- `ninja -C build/macos portable_directplay_check`, then `python tools/check_directplay_messages.py`; with
  `--program-dir build/macos-address/bin` for a build with `-DS3RE_CHECK=address` (or `undefined`). `--self-test` puts mistakes
  into a copy of the code, one at a time, and expects each to be found.
- Fields the specification calls undefined or ignored are kept in the records (`undefined_...`, `ignored_...`). A packet that can't be written
  again from its record, because of bytes no field covers or parts in another order, is read but reported (`Reading::exact`): log those from stage 3 on.
- **CS 4 gives lists of fields, no bytes.** So the "bytes of the examples" in the check, like the packet of each kind laid out by hand, are our reading of the
  specification (byte order of port and application id, order of command and dialect). Only the captures and stage 3 can confirm them.

**Stages 2 and 3 as built (2026-12-28):** `python tools/check_directplay.py` (Windows, no game window; `--record` keeps the packets).
Three scripts of `direct_play_tests.cpp` (everything but passwords; passwords; the host leaves two others), each with three computers on
127.0.0.1 in all combinations of Windows' DirectPlay and ours. The lines must equal those of our usual connections, which equal Windows'.

- **Next to Windows on one computer:** a port Windows holds for all addresses can still be taken for 127.0.0.1, and then packets go to
  only one of the two. So ours asks for the port on all addresses first.
- **One network check at a time:** `check_directplay.py` (about ten minutes, mostly waiting for the port), `check_relay.py` and games share
  ports and `s3re.log`; run together they fail (2026-12-28).
- On one computer ours can't be found as host while `dplaysvr.exe` runs. Between two computers that doesn't matter.
- `check_multiplayer.py --directplay` plays whole games over these packets, `--loss 10` with 10 % each of the messages without guarantee
  lost, doubled and delayed.

**Stage 4, played 2026-12-28** (`--mixed --directplay --portable PROGRAM`; S3.EXE through Windows' DirectPlay, every trace pair identical):

| Program | Players | Extra | Ticks | Host |
|---|---|---|---|---|
| portable | 2 | | 1,500 | each once |
| portable | 3 | the host leaves after 800 ticks (`--host-ticks 800`) | 800 | each once |
| 64-bit | 2 | | 1,000 | each once |
| portable | 3 | 1 computer player | 500 | S3.EXE |
| portable | 2 and 3 | losses 10 | 500 | S3.EXE |
| portable | 3 | 1 computer player, losses 10, `--fixed-delay 40` | 1,000 | each once |

| portable | 2 | the guest gives up at tick 150, `--fixed-delay 40` | 400 | each once |
| portable | 2 | the host kicks the guest in the waiting room (`--kick`) | none | each once: the same slots |
| portable | 2 | set up through our lobby server (`--lobby --seconds 300`) | 500 | each once |

Losses are simulated in our program only (about a third of its messages without guarantee lost, doubled or delayed). `--mixed-host original` (or `ours`)
plays one direction. A guest whose window opened behind others used to wait for the focus and never joined, which looked like a stalled host:
`--stay-active` now makes the portable program's window active when it opens.

**Stage 6, played 2026-12-28:** `--kill ROLE:TICK` ends one of three programs without a word to the others. Host or guest killed at tick 224,
S3.EXE or ours as host: in all four games the two who are left stay identical to tick 500, the new host included. Not played by hand or in a check:
joining a full or closed game (the test's script covers the refusal). A wrong password can't happen: a LAN game always has an empty one
(`game_setup_ok.cpp`), a lobby game always the same.

## Risks

- **The specification is wrong in places** (byte order of the header fields, 'play' at 8 or 20, the last dword of [19]). The recordings settled these.
- **UDP under the game:** all our network evidence with our own layer is over TCP. Loss may bring out errors of ours that no check has seen (or the original's own, to be kept). Stage 2's losses on purpose are for that.
- **Bytes the original sends uninitialized** (listed in `net_session_setups.cpp`, `net_session_send_alive.cpp`, `net_session_add_player.cpp`) are 0 in ours. The original doesn't read them, by our reading of
  the code; stage 0 confirms it.
- **Lockstep between 32-bit x87 and other processors:** traces were equal so far; a mixed game would drift apart visibly. The traces of stage 4 show the tick.
- **DirectPlay's own weaknesses** (host change, minutes until a silent computer is dropped): copied as they are, not improved.
- **It needs the original and the old Windows feature** to be checked. So this comes before the clean-up (`docs/cleanup_plan.md`), and the captured packets stay as tests afterwards.
