# Checking the program

What proves that our program still behaves as the original. A function can't be compared any more, only the whole game, with what the
original did (`evidence/`). Every script says more in its own head (`python tools/X.py --help`); how each option came about and what it
found: `docs/history/runtime_checks_until_2026-12.md`.

`P` below is `build/portable/bin/s3re.exe` (`python tools/build_clang.py`).

## Which check when

| When | Check | Time | Screen |
|---|---|---|---|
| Every change | `python tools/format.py`, `python tools/inventory.py check` | seconds | no |
| | `build/portable/bin/s3re_tests.exe`: unit tests (`src/tests`, GoogleTest; `--gtest_filter=Random*`) | a second | no |
| | `python tools/simulate.py --program P`: 46 games of the original, tick by tick | 1 to 2 minutes | no |
| What is drawn | `python tools/check_all_screens.py --portable [NAME...]` (`--list`): pictures, pixel by pixel | half a minute a set | yes |
| Menus, clicks | `python tools/check_menus.py --portable [--scripts ...]` | minutes | yes |
| Films, sound files | `python tools/check_films.py` | 23 s | no |
| Memory, ownership | `python tools/build_clang.py --check address` (or `undefined`, `alignment`), then `simulate.py --program build/portable-address/bin/s3re.exe` | minutes | no |
| Unsigned numbers made `int` | `python tools/build_clang.py --check sign` of the program **before** the change, then `simulate.py` with it: its log names the lines where a number really wraps or goes below zero; afterwards `undefined` (signed sums that overflow) | minutes | no |
| Network | `python tools/check_multiplayer.py` (`--against-original`; `--lobby`, `--relay`, `--players 3`, `--kill`) | minutes | yes |
| Lobby | `python tools/check_lobby.py --portable`, `python tools/check_s3lobby.py`; `go test ./...` in `tools/lobby_server` | minutes | yes |
| The simulation rewritten | `python tools/compare_builds.py OLD_PROGRAM --ticks 100000` (eight long games of all races, an older build of ours against the new one); `python tools/simulate.py --max-ticks 0 fullgame` | 5 minutes | no |
| Saving | `python tools/check_portable_saves.py` | minutes | yes |
| Quitting, dragging the map | `python tools/check_portable_use.py` | minutes | yes |
| System layer | `python tools/check_platform.py`, `python tools/check_portable_system.py`, `portable_drawing_check.exe` | a minute | the first |
| Two systems | `python tools/check_lan_systems.py` (Windows with Linux) | minutes | yes |
| What no test runs | `python tools/coverage.py --build [--simulate] [--missing --folder game/net]` | 5 minutes, then seconds | no |
| Leftovers of old C++ | `python tools/tidy.py` (clang-tidy, `.clang-tidy`) | a minute for a few files | no |

After every push GitHub checks the formatting and the inventory, builds for Linux and macOS and runs the unit tests there
(`.github/workflows/checks.yml`). It has no game, so it can't say whether the program behaves as the original.

**Coverage:** `tools/coverage.py` builds `build/portable-coverage` with clang's counters (`build_clang.py --check coverage`), runs the unit
tests and, with `--simulate`, the 46 games, and prints the covered lines per folder by the tests alone and with the games; `--missing` lists the
functions that never ran, the longest first. What the games run is compared with the original there, so a unit test is worth most
where neither figure counts. Tests that need S3.EXE's tables write the entries themselves (`src/tests/game_tables.h`); `src/tests/job_world.h` is a
small country for the settlers' jobs.

**Without the PC's screen:** menus, pictures and network games also run on Linux in WSL, several at once, each on a screen of its own
(`tools/virtual_screen.py`), without the game lock: `tools/wsl_checks.sh build`, then `all` (every menu script, all 38 sets of pictures and a network
game in about 20 minutes) or single ones; its head says how. Use it first, above all with several agents: on 2026-12-31 twelve checks
waited in line for the one screen. The lobby check needs Windows, and one run of the menus there before a milestone is still worth it.

## Rules

- **Take the game lock before any run that opens the window** (`docs/tools/game_lock.md`); the scripts do it themselves.
- **The game must keep the focus.** A click elsewhere or a locked screen ends a run ("Application is not active") or stops the menus: run
  that check again, alone, before believing it.
- Never write to `Settlers3Ultimate/Save/`.
- `evidence/` is what the original did. It is not committed (its pictures show the original's art) and can't be made again without
  S3.EXE: `python tools/evidence.py check` compares every file with its SHA-256, `pack FILE` makes one archive for another disk.
- **A change of what the simulation does on purpose** (the same map, random numbers and commands give another game): raise `kSimulationVersion`
  in `src/s3re/game/net/simulation_version.h` by one, so that players with the old and the new program can't start a game together.
- A trace that changed on purpose: a new number in "s3re determinism trace vN" (`src/s3re/tooling/trace/determinism.cpp`). The kept traces are
  of that format, so this makes them worthless: avoid it. `S3RE_ORIGINAL_TOOLING_VERSION` (`src/s3re/tooling/version.h`) belongs to runs of S3.EXE.

## When a simulation differs

1. `python tools/simulate.py NAME --keep --program P`: the first tick that differs and what (random numbers, a region of the world).
2. `git bisect` with that one game (one kind of change per commit makes this work).
3. `--dump-tick N` in both builds, then `python tools/diff_world_dumps.py A.bin B.bin`: the fields that differ.

## Options of the program for unattended runs

`python tools/portable_launcher.py --program P [options] [-- game's own options]` starts it with them.

| Option | What |
|---|---|
| `--seed N`, `--fast` | the random seed; no waiting between ticks (the simulation is the same) |
| `--exit-after-ticks N`, `--exit-after-seconds N`, `--timeout S` | end the game, or kill it |
| `--load-save FILE`, `--random-map SIZE[,SYMMETRY]`, `-- -map FILE` | start in a game: a savegame, a random map, a map |
| `--computers N`, `--race R`, `--goods low\|medium\|high` | who plays, with what |
| `--trace-determinism`, `--dump-tick N`, `--trace-skip-local-view` | what the simulation did, per tick (`tools/compare_traces.py`) |
| `--record-commands FILE`, `--replay-commands FILE`, `--log-commands` | a player's commands (`docs/recording_a_game.md`, `recordings/`) |
| `--windowed`, `--window-pos X,Y`, `--window-title T`, `--stay-active` | the window |
| `--input-script FILE`, `--menu-script NAME`, `--screen-dump` | clicks and keys, menus, pictures of them |
| `--lan-host`, `--lan-join`, `--lan-humans N`, `--lobby-...` | network and lobby games without a person |
| `--save-at N`, `--save-dir DIR`, `--spell-test`, `--trade-test`, `--workshop-test`, `--give-up-at N`, `--finish-at N` | rare paths |

S3.EXE itself runs with the launcher kept in `evidence/programs/` (`tools/build_dirs.py`), which also has `--original` and `--test`.

## Function-level evidence (finished)

What each verified function was checked with, before the clean-up: `re/functions.csv` (`verified_by`), `re/whole_game_calls.csv`
(how often it ran in which whole game; `tools/whole_game.py`). The progress page shows it. The code that made it is in the
history (tag `last-32bit`).

## Windows Firewall prompts

Windows asks once per program path, so new builds and copies ask again. `tools/allow_firewall.ps1`, run by the user in a
PowerShell opened as administrator, adds rules for all of them (local network only; `-List` shows them, `-Remove` deletes them).
