# Game lock and worktrees

Moved out of `CLAUDE.md` on 2026-11-24.

- **Game lock (decided 2026-11-09):** agents may run in parallel (git
  worktrees). Before any run that opens the game window (check_replay.py,
  check_determinism.py, plain launcher runs; not `--test`), create the
  directory `Settlers3Ultimate/s3re-game.lock` atomically (mkdir; if it
  exists, wait in the queue below), write `owner.txt` (who, when) into it, and
  make sure no `S3.EXE` runs. Remove it when the run ends, also on
  failure. A lock older than 2 hours with no `S3.EXE` running is stale.
  An `S3.EXE` whose parent is `s3re_launcher --test` (in-process tests,
  no window) doesn't count as running, so test runs never block game
  checks (`game_lock.running_games` checks the parent's command line;
  an `S3.EXE` without a parent counts). **Fair queue (2026-11-10):**
  waiters write a ticket `<ns time>-<pid>-<owner>.ticket` into
  `Settlers3Ultimate/s3re-game.queue/` and only the oldest live ticket
  may mkdir the lock, so runs get the game in arrival order (checked
  every 3 s; tickets and locks of dead pids are removed; the ticket is
  removed on exit, errors and Ctrl+C). `held(owner, max_wait=None)`,
  `acquire`/`release`; `python tools/game_lock.py status` shows the
  holder, its age and the queue. A lock made by hand (mkdir, no
  `owner.txt`) is still respected. `python tools/test_game_lock.py`
  tests it without a game.
  `tools/game_lock.py` implements it (`with game_lock.held(owner):`);
  `check_replay.py`, `check_determinism.py`, `check_save.py` and
  `check_random_map.py` take it automatically; `python tools/game_lock.py status|release`. Manual
  launcher runs take it by hand. Never write to `Settlers3Ultimate/Save/`
  (`--load-save` and `check_save.py` only read and copy the savegames).
  In a worktree, make `Settlers3Ultimate` a junction to the main
  checkout's (`New-Item -ItemType Junction`; gitignored). The launcher
  starts S3.EXE from the junction's real path: Windows registers the
  `DWM8And16BitMitigation` compatibility layer S3.EXE needs by path, and
  without it DirectDraw fails (`DDERR_UNSUPPORTED` in
  `CDirectDraw::DDSetDisplayMode`, an "Error!" box).
  **Removing a worktree: use `python tools/remove_worktree.py <path>`**
  (it removes the junction, checks it is gone and that the main S3.EXE is
  still there, then runs `git worktree remove`; a Git Bash `cmd //c rmdir`
  with a wrong path failed silently on 2026-11-28 and the game folder was
  emptied again). By hand: **delete the junction first** (`cmd /c rmdir
  <worktree>\Settlers3Ultimate`, which removes only the link), then
  `git worktree remove`. `git worktree remove --force` follows the
  junction and deletes the main checkout's game files (happened
  2026-11-10; restored from `Settlers 3 Ultimate.zip` in the GOG install
  folder `C:\Program Files (x86)\GOG Galaxy\Games\Settlers 3 Ultimate`,
  whose contents equal the original copy: same S3.EXE hash, same saves).

- **Two instances (LAN games, 2026-12-09):** a multiplayer check runs two
  `S3.EXE` at once. One owner takes the lock once and holds it for both
  (`tools/check_multiplayer.py`: `with game_lock.held(...)` around starting
  and waiting for both); nobody else may start a game meanwhile, and the
  lock's "no S3.EXE runs" check only matters before the first start. S3.EXE
  has no single-instance check (CConsoleThread::OnStart creates the mutex
  `MutexSiedler3` initially owned, and Win32::CMutex::Create 0x60ca30 only
  VERIFYs the handle, no ERROR_ALREADY_EXISTS test), and a second instance
  started and ran to the menus in runs on 2026-12-09; both switch the display (fullscreen
  DirectDraw), the one in front is active, the other gets WM_ACTIVATEAPP 0.
  The second instance runs from a copy of the build folder
  (`<build>-guest`) so that each one writes its own `s3re.log`.
  Only the instance in front is active; the logic and net threads of the
  other keep running, its menus only with `--stay-active` (the
  check passes it to both; re/commands_lockstep.md "Two instances").
  The check runs both in windows (`--windowed`, side by side), since a
  full-screen instance behind the other loses its surfaces. Don't click
  into the game windows while the check runs (the mouse would act in the
  game). The whole check
  (`--against-original`: two pairs, each up to `--seconds` 600 s plus the
  guest's start delay) can hold the lock for 10-20 minutes.
