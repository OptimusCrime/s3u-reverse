# Evidence and testing

Part of the backlog (index: `TODO.md`). Gone through on 2026-12-28 against the code: every one of the 16,779 functions is verified,
so the older list of missing emulator specs and tests is gone (git history has it).

- **Unit tests worth adding** (`python tools/coverage.py --missing`): the game setup's dialog (`SetUpTeams`, `UpdateGameTypeOptions`, `Validate`,
  `CheckLadder`), edit field and list (with a font of fixed widths), the menus' network thread (`RefreshSessionLists`, `LeaveSession`), the relay's
  connection (`OwnTransport::ConnectToRelay`, `ReadRelay`, `TendRelay`), the landscape's triangles, reading sounds.
- **Damaged files:** a chunk of size 0 makes `ReadChunkFromFile` loop for ever when a map is opened without the check of its checksum, and some
  loaders use a missing chunk without a look. Whether the original does the same is not checked.
- **A long game by hand** with the finished program, on the Mac first (the user plans it).
- **Endings seen once and never explained.** None came back in dozens of later runs; if one does, keep its `s3re.log` before the next run
  overwrites it. In host mode, December: a start that hung after the CD music was opened (0a1365f3), an end with 0xC0000409 before
  a game started (43484f69), a lobby script that stopped at `/s3re invite` (705a2a04). `input-single-player` of
  `check_menus.py` failed once (LOGBOOK, "Open questions"). The portable program, 2026-12-29 01:04: mission 1 through the menus made no picture
  in 400 seconds, as the first run after three idle hours; eight repeats and all other missions passed. `check_screens.py` keeps the log of a failed run now
  (`build/screens-failed-*.log`): look there if it happens again.
- **Player input in a network game** is in no comparison of traces: the recorder knows only single player. Each program's own
  commands would have to be recorded by step and replayed there, with `--net-fixed-delay`.
- **Reachable, but called by no whole-game check** (915 functions have tests only, most of them unreachable: `python
  tools/whole_game.py summary`): ShadeSpan16_Level01..08 (very low brightness), CGameData::FloodFillWalkRegion,
  AI::FieldMap::erase, CDownloadDialog's cancel button, CDirectSound::RestoreIfActive (a lost sound buffer), host
  migration in DirectPlay.
- **A live game and its replay** give other header and rest hashes from the player's first commands on, while the random numbers and the map
  stay the same for all 138,402 ticks (`recordings/fullgame-20261124-0055-seed10779`). Probably fields the mouse and the menus write,
  which a replay doesn't repeat. To know: world dumps of both at tick 200 (`--dump-tick`, `tools/diff_world_dumps.py`).
- **Where computer players do something odd,** faithfully as the original: woodcutters and stonecutters look for the cell with the *fewest*
  trees or stones once an area has more than 10; castles only near another own castle; rating the workshops changes the large temples'
  tree. Known from the code only; `re/computer_players.md`. Something to look at in a game, nothing to repair.
