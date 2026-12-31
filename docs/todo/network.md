# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **DirectPlay goes, in two steps** (user, 2026-12-31: people who run another version of the game need not be able to play with ours).
  First its packets (`host/directplay_transport.cpp`, `directplay_messages.*`, their checks), after one last mixed game with S3.EXE over the
  cleaned-up network code. Then the interface: `host/direct_play.cpp` still looks like Windows' DirectPlay to the game (GUIDs, result
  codes, records with sizes); a plain session class of ours instead.
- **Refuse players with another build:** the join request of `host/own_transport.cpp` carries no version of ours. The game runs in lockstep,
  so two builds that simulate differently drift apart. A number of the simulation's behaviour in the search answer and the join request,
  and a message that says so.
- **Internet games:** the relay as the usual way, with the list of games in the menu; a direct address as the fallback. The lobby's protocol of
  1998 sends passwords in clear text: before strangers use `s3lobby` it needs encryption.
- **The lobby on the Mac itself:** not tried yet. (On Windows the portable program's lobby, with its downloads by a small FTP client of our own,
  `src/portable/system/download_library.cpp`, is checked by `tools/check_lobby.py --portable`.)
