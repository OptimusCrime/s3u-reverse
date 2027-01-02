# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **Internet games:** the relay as the usual way, with the list of games in the menu; a direct address as the fallback. Since 2027-01-01
  the relay is a setting and a typed address is tried directly too (`docs/network_layer.md`); missing: a server that runs somewhere and is the default,
  a dialog for the setting, a host's fallback (below). Lobby and relay are encrypted since 2027-01-02.
- **A default lobby server:** without a setting the game still asks Blue Byte's old one (`siedler3svr.bluebyte.de:3344`), now over TLS and unchecked.
  When a server of ours runs somewhere, its address and fingerprint should be the default.
- **Encryption from player to player** (not asked for): the relay's owner can read a game's messages, and direct games aren't encrypted at all.
- **The lobby on the Mac itself:** not tried yet. (On Windows the portable program's lobby, with its downloads by a small FTP client of our own,
  `src/portable/system/download_library.cpp`, is checked by `tools/check_lobby.py --portable`.)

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
