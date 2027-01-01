# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **Internet games:** the relay as the usual way, with the list of games in the menu; a direct address as the fallback. Since 2027-01-01
  the relay is a setting and a typed address is tried directly too (`docs/network_layer.md`); missing: a server that runs somewhere and is the default,
  a dialog for the setting, a host's fallback (below). The lobby's protocol of
  1998 sends passwords in clear text: before strangers use `s3lobby` it needs encryption (proposal below).
- **The lobby on the Mac itself:** not tried yet. (On Windows the portable program's lobby, with its downloads by a small FTP client of our own,
  `src/portable/system/download_library.cpp`, is checked by `tools/check_lobby.py --portable`.)

## Proposal: the lobby's passwords (2027-01-01, nothing built, the user decides)

**Today.** The lobby speaks UDP with resends of its own (`re/lobby_protocol.md`). `CLMLogon` carries name, password and serial number
as plain texts; so do the passwords of games (`CLMAddGroupToGroup2`, `CLMAddPlayerToGroup`), chat, and a new password
(`/password OLD NEW`). To the relay (TCP) the relay's key, a session's password and the game's messages go in clear too. The server itself
keeps only a salted PBKDF2 hash and drops the serial number while reading. Anybody on the way (an open Wi-Fi, a provider) reads the passwords.

Only our program and our server must understand each other, so the connection may change as it likes. The original's client then no
longer gets in; the test equipment (`tools/lobby_server/server`) can keep the old protocol for comparisons with it.

| | A. TLS | B. Encrypted datagrams of our own | C. Password proof |
|---|---|---|---|
| How | The lobby's blocks go through one TLS 1.3 connection (TCP), each behind its length; the relay's connections likewise | The client knows the server's public key, sends a fresh key of its own, and both encrypt every datagram with what follows from the two (the pattern "NK" of the Noise protocol) | The server sends a random number, the client answers with a hash of it and the password (SCRAM-SHA-256, RFC 5802) |
| Library | Ours: Mbed TLS (C, CMake, Apache licence), a new dependency. Go: its standard library | Ours: Monocypher (two C files). Go: `golang.org/x/crypto`, the server's first dependency | none: SHA-256 is in `program.cpp`, Go has the rest |
| A listener learns | who talks to the server, and when | the same | everything but the password; a weak one can be guessed at leisure from what was heard |
| Somebody in between who changes things | is noticed, if the client checks the server's certificate | is noticed | can take over the connection after the logon |
| Protects | password, serial number, games' passwords, chat; the relay's key and messages | the same for the lobby; the relay needs it again for a stream | the account's password only; making an account and changing its password need something extra |
| Work (a guess) | 2 to 3 sessions, half of it building the library on three systems | 2 sessions, and a protocol of our own that nobody else has checked | 1 session |
| Risk | size of the library; TCP instead of UDP (the lobby is no matter of milliseconds) | mistakes in our own design | a false sense of safety |

**How the client knows the server** (A and B): a certificate from a public authority needs a domain name and, on our side, a list of
authorities. Simpler for a server among friends: the server makes its own key at the first start and prints its
fingerprint, and the player enters it with the address (`HOST:PORT#FINGERPRINT`). Both can exist; the fingerprint first.
Without a check, TLS protects only from listeners: then the log should say so.

**Recommendation: A, with the fingerprint.** It is the only one that covers everything that is sent, for lobby and relay by the
same means, and the cryptography and its protocol are other people's, well tested. Steps, each useful alone: (1) `s3lobby` listens with TLS for
the relay, and our `Computer` connections to it use it (a small, separate place: `ConnectThroughRelay`, `TryRelay`); (2) the lobby's blocks
over the same; (3) the old UDP port off in `s3lobby`. Both protocol numbers ("S3R1", the logon's 14) go up, so an old program gets
a refusal and no riddle. C alone is not worth it: it leaves chat, games' passwords and the serial number readable.

**To decide besides:** our client could leave the serial number out of the logon, since our server never looks at it. The
program's own check of it would stay as it is. And what the relay passes on between players stays readable for the relay's owner with A:
only encryption from player to player would change that, which nobody has asked for.

## Proposal: direct and relayed players in one game

With a relay set, an address the player types is also searched and joined directly (since 2027-01-01). The
**host's** side stays one or the other: with a relay it opens no port, so its game can't be found at its address, and when the relay
can't be reached it can't open a game at all (an error after up to 5 seconds, the reason in the log). `--network-relay none` is the
way out. Falling back by itself would be a surprise: a port opened, a question of the firewall, and the others, who
look at the relay, don't see the game.

Both at once would be a larger change. A session's computers are all connected to each other, and the host tells a new one the
others' addresses. In a mixed game each needs two addresses (direct and the relay's number), a relayed player can't be reached by a
direct one without a relay, and the new computer would have to try both ways for each. That means a new join answer and hello, so a new
protocol number ("S3N2"). Proposal: not now. If it is wanted, let the host open its ports as well, and require the relay of everybody
in such a game; the direct way is then only the faster one, tried for a second first.
