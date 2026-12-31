# Network

Part of the backlog (index: `TODO.md`). Each item: what, why, and
where to start. Remove an item when it is done (mention it in the
LOGBOOK session entry).

- **DirectPlay's interface goes too** (user, 2026-12-31; its packets went that day, after a last mixed game with S3.EXE).
  `host/direct_play.cpp` still looks like Windows' DirectPlay to the game (GUIDs, result
  codes, records with sizes); a plain session class of ours instead.
- **Refuse players with another build:** two builds that simulate differently drift apart. The game has the check already: the list of games
  (`ui/connection_idle.cpp`), joining (`connection_join_game.cpp`, "other patch level") and the lobby (`lobby_dialog_games.cpp`) compare the host's
  `g_buildInfo` with their own. But every build of ours has the same value: `framework/win32_checksum.cpp` still adds up S3.EXE's code. To do: a constant
  instead, a number of the simulation's behaviour raised by hand when it changes. Savegames store the value
  (chunk 0, unread) and `tools/check_save_during_run.py` compares it with the original's.
- **Internet games:** the relay as the usual way, with the list of games in the menu; a direct address as the fallback. The lobby's protocol of
  1998 sends passwords in clear text: before strangers use `s3lobby` it needs encryption.
- **The lobby on the Mac itself:** not tried yet. (On Windows the portable program's lobby, with its downloads by a small FTP client of our own,
  `src/portable/system/download_library.cpp`, is checked by `tools/check_lobby.py --portable`.)
