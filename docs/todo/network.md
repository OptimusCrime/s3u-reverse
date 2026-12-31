# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **No games with the original for players** (user, 2026-12-31: people who run another version of the game need not be able to
  play with ours). So our own protocol stays the only one players get; the two-computer test of `docs/original_network_plan.md`
  (stage 5) is not needed. Proposed, waiting for the user's word: delete the DirectPlay packets
  (`host/directplay_transport.cpp`, `directplay_messages.*`, their checks) **once the clean-up of the network code is over**: until then
  mixed games with S3.EXE (`check_multiplayer.py --mixed`) are the best check of it.
- **Refuse players with another build:** the join request of `host/own_transport.cpp` carries no version of ours. The game runs in lockstep,
  so two builds that simulate differently drift apart. A number of the simulation's behaviour in the search answer and the join request,
  and a message that says so.
- **Internet games:** the relay as the usual way, with the list of games in the menu; a direct address as the fallback. The lobby's protocol of
  1998 sends passwords in clear text: before strangers use `s3lobby` it needs encryption.
- **The lobby on the Mac itself:** not tried yet. (On Windows the portable program's lobby, with its downloads by a small FTP client of our own,
  `src/portable/system/download_library.cpp`, is checked by `tools/check_lobby.py --portable`.)
