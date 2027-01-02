# Logbook

What is in progress and what comes next. Read this at the start of every
session; update it before stopping (see `CLAUDE.md`, "Session routine").

**Keep this file short (under ~400 lines).** It holds only the current
focus, the open questions and the session entries of the last three
sessions. At the end of a session, move older session entries to
`docs/history/logbook-YYYY-MM.md` (newest first, by the month they were
written), and remove "Current focus" text that is done or out of date
(history goes to the archive, facts to `CLAUDE.md`/`docs/`/`re/`, chores
to `docs/todo/`). The archive is for searching, not for reading whole.

## Current focus

**The clean-up** (`docs/cleanup_plan.md`; what is left, by place: `docs/todo/cleanup.md`), in large steps by agents in worktrees of their own, merged one at
a time (`docs/tools/game_lock.md`). In parallel, for the user: a long game on the Mac (`docs/todo/macos.md`) and a copy of `evidence/` outside this PC (one is on `D:` since 2026-12-31).
After it: network games of our own (`docs/todo/network.md`), and the enhancements (`docs/enhancements_plan.md`: a switch in the one program, off by default) as the very last thing.

**Under way on 2027-01-02, stopped for a reboot in the afternoon:** unsigned numbers become `int` and needless casts go, on two branches with worktrees of their own. Go on there first
(`git log`; a commit "Unfinished, not checked" says what is missing), then merge both into `main`, simulation first:
- `cleanup/int-sim` (`../s3re-int`, c1f32d764): **every folder is converted** (`std::uint32_t` 6,988 to 814, `static_cast` 2,300 to 1,345). Windows: 598 unit tests, 46 games, eight long games against the old
  program and the `--check undefined` games are identical. **Not checked: menus, pictures, network** (code of drawing and clicks changed), GitHub's result not looked at. Next:
  1. `tools/wsl_checks.sh` (build, then menus, screens, multiplayer), then merge.
  2. Needless casts in a commit of its own, which should leave the program byte for byte the same: same type to same type, 8 or 16 bits to `int` in arithmetic, comparisons, indexes and log arguments.
  3. `map_size` and the high-water marks of the world's record as `std::int32_t`: most of the 220 comparisons of `int` with an unsigned number go (they compare without the sign: a trap).
  Later: some 600 locals and parameters of 8 and 16 bits that are plain numbers, 68 unsigned tables. To look at: with `--check undefined` the unit tests report indexes out of bounds
  (`execute_commands_net.cpp:251`, `prepare_draw_data.cpp:568` and `:802`, `panel_tests.cpp:169` and `:395`) and NaN in `truncate.h`; probably older than this work, not proven.
- `cleanup/int-ui` (`../s3re-intui`, 52ed7a2a9): sound, fileformats, tooling, framework, ui are done; graphics is converted but **not checked** (commit "Unfinished"). Next: build it and fix what fails, apply
  `next_edits.txt` (in `build/int-tool`, with the tools; order: `scan.py`, `apply.py`, `cmpops.py`, `casts.py`; `g1.py` is applied already, not again), unit tests, games; the needless casts; then on
  Linux (`/home/dev/s3re-s3re-intui`, configured without downloads, `S3RE_JOBS=3`) all menus, pictures, a network game; then merge (the two branches may touch the same headers).
  The sign matters in graphics: `DrawValueBar` at 0 counts on the wrap (stays unsigned), `ListImageChecked(-1)` is image 0, `BuildingAnimationSlot(0)` has its bounds written out.
  Seen for later: a launcher-tick function repeated in six tooling files, `containers::Vector::size()` and getters of `globals.h` that give an unsigned number, names such as `eax`.
- The agents' briefs are in `build/resume/` here, their conversion tools in `build/int-tool` of each worktree (not in git).

**Then** the rest of "Modern C++" in `docs/todo/cleanup.md` (the user's goal), the variables, tables and texts (item 8) before the small things; a run of `tools/tidy.py` with more
checks (`--checks=-*,readability-redundant-casting,...`, with the `=`) was stopped before it had found anything.

**With a window on Windows, after the merges** (the user wants to be **asked before the screen is used**): `build/resume/windows_checks.py` (copy it to where its folder `win` may lie; names as arguments):
all network checks, both lobbies (`check_s3lobby.py` is rewritten and has passed on Linux only), menus, pictures. At 6434a3e04, before TLS: seven network checks and `check_lobby.py` passed, 9 of
12 menu scripts were the same, the rest had not run.

**Decided by the user on 2026-12-31:** no games with S3.EXE or other versions (DirectPlay is gone); one program on Windows (the one with Windows' own
functions is gone); maps and savegames of the original stay readable for good; GoogleTest; a body always in braces (clang-format puts them in).

**Rules for now:** no large downloads (the PC's Wi-Fi driver `bcmwl63a.sys` crashes Windows, probably under load), at most three or four agents. After each step
`tools/simulate.py`, the unit tests, and the menus and pictures (menu scripts of a game's end depend on time: not beside other programs that need the whole processor).

**Standing decisions** are in `CLAUDE.md` and `docs/reimplementation_notes.md`; the finished stages (standalone, 64 bits, ordinary C++, system layer,
Linux) in their documents and the archive.

## Open questions

- The questions of the reversing time moved to the archive (December, "Open questions until 2026-12-28"): every function is verified, none of them
  stands in the way.
- Endings seen once and never explained: `docs/todo/evidence.md`.

## Session log (recent sessions; older ones in docs/history/)

### 2027-01-02 (115): lobby and relay are encrypted; `int` for plain numbers begins
- **TLS 1.3 for lobby and relay** (Mbed TLS here, Go's own library in `s3lobby`; `docs/network_layer.md`, "Encryption"): the server is known by its key's fingerprint, entered with the address
  (`HOST:PORT#FINGERPRINT`). Without one the connection is encrypted but not checked, and the log says so. Cleartext only towards the test server, by `--lobby-cleartext`.
  The review found: empty blocks could fill our memory without limit; a join request sent in part was never finished.
- **`std::int32_t` is `int`** where it is only a number (the program byte for byte the same).
- **Checked on the merged state, Windows:** 621 unit tests, 46 games. On the branch: unit tests and network games on Linux (direct, three through the relay, the encrypted lobby; all end with code 0),
  the password not found on the wire, GitHub's Linux and macOS. **Not checked:** anything of it with a window on Windows, eight players, two real computers, `check_lan_systems.py`, the Docker file.

### 2027-01-01 (114): every network game crashed at its end; the relay is a setting; the rest of the clean-up
- **Fault of ours, on `main` from 09:40 to 21:00:** every network game ended with a crash (f7c886b8b). The list of what a thread waits for deleted what was in it, and the network thread no longer emptied
  it first. `check_multiplayer.py` printed the exit codes 139 and passed, so the network checks of entries 112 and 113 say nothing about a game's end. The list deletes nothing now, and
  `check_multiplayer.py`, `check_menus.py` and `check_lobby.py` fail when our program ends with another code than 0.
- **The relay is a setting** (`--network-relay`, `s3re --settings NetworkRelay=HOST[:PORT]`; `docs/network_layer.md`), and an address the player types is searched directly too.
- **A guest looks its map or savegame over** before it uses it.
- **Clean-up:** 315 always-true 32-bit checks gone (the generator `tools/game_variables.py` checks sizes and overlaps now), clang-tidy worked off outside `game/net/`, 52 of 104 unnamed fields named or gone,
  `CompareTexts` gone.
- **For the user to decide:** how the lobby's passwords are encrypted (`docs/todo/network.md`; proposal: TLS with the server's fingerprint).
- **Checked:** Windows: 46 games, 595 unit tests. Linux: unit tests, all 12 menu scripts, all 38 sets of pictures, a network game of two and one of three through the
  relay (the first on Linux), all ending with code 0. GitHub: Linux, macOS. **Not on this state:** anything with a window on Windows, the lobby, a Mac.
- **Next:** on Windows, when the screen is free: menus, pictures, lobby, three players through the relay. Then the lobby's encryption.

### 2027-01-01 (113): start-up objects, 60 more unit tests, damaged files
- **The start-up objects are ordinary globals** (`g_config`, `g_gameSettings`, `g_gameFolder`, seven texts), constructed by the language instead of in S3.EXE's memory. Every seed and draw of
  `rand()` at the start and over three games is as before (logged by a temporary build). The program's end no longer takes them apart while other threads may run.
- **Damaged maps and savegames are refused** (`game/fileformats/file_check.h`) where S3.EXE searches for ever or reads past a chunk's end. Every real map and savegame found counts as whole
  (502 and 173 files, copies among them, all savegames of version 160; 150 to 159 could not be tried). `docs/known_differences.md`.
- **Own fault found by a new test:** closing a network session could delete a player's record twice (three players or more; from the clean-up).
- **585 unit tests**, 30 % of the lines by themselves and 60 % with the 46 games; `tools/unused_functions.py` no longer skips functions with `std::` types (two functions nobody called are gone).
- **Checked, the user's screen not used:** Windows: 46 games, the unit tests. Linux: all 12 menu scripts, all 38 sets of pictures, a network game of two. GitHub: Linux, macOS.
  **Not on this state:** menus, pictures and the lobby on Windows; three players through the relay (worth doing: that is where the fault was); a Mac.
- **Next:** those Windows checks when the screen is free; then `docs/todo/network.md`.

### 2027-01-01 (112): no Watcom, no DirectPlay, owners for the memory, readable code, 527 unit tests
- **The last Watcom containers are gone** (lists, dictionaries: `containers::Dictionary` over `std::map`, which keeps the original's random draws).
- **The network session is a class of ours** (`src/s3re/host/network_session.h`) instead of DirectPlay's interface. **Players whose simulation has another version are refused**, with the
  original's text: `kSimulationVersion` in `game/net/simulation_version.h`, raised by hand whenever the simulation's behaviour changes.
- **Memory has owners:** 12 places free by hand, of 206, each for a reason (`docs/todo/cleanup.md`).
- **Headers:** 581 declarations of other files' functions, written by hand in 221 files, are includes now.
- clang-tidy's findings (696) are worked off or switched off with a reason; 1,539 assertions about 32 bits, Windows' crash exception and 118 unused texts are gone.
- **The code reads like code of today** in every folder (two rounds, six branches): comments about the 1998 compiler are gone, results are returned by value, yes/no is `bool`, functions with
  a self pointer are methods, names instead of addresses; 52 functions for sprites became one loop. Casts between unrelated types: 244 to 40; unnamed fields: 252 to 104.
- **Exceptions are thrown by value**; one that ends a thread goes to the application as a `std::exception_ptr`.
- **527 unit tests** (66 before). `tools/coverage.py` measures them: 26 % of the lines by unit tests alone (7 % in the morning), 55 % with the 46 simulated games.
- **`tools/compare_builds.py`:** an older build and the new one play eight long games of all races (for professions the original's short traces hardly reach).
- **Own faults found and put right:** a failed save was reported as successful (an error compared as unsigned, from the clean-up); a savegame's chunk read after it was freed
  when a guest's savegame differs from the host's; addresses read before WinSock was loaded; temporary files' numbers in lower case; the side panel's place (found by the pictures, never on `main`).
- **Checked on Windows, nearly the final state:** all 46 games, the recorded full game to its end (138,402 ticks), 12 menu scripts, 38 sets of pictures, a lobby game, three players through the
  relay, another version refused, the lobby scripts against S3.EXE. **Linux, final state:** a network game, 5 menu scripts, 8 sets of pictures, saving and loading; all menus and sets on the branches
  before. GitHub builds and tests on macOS; **nobody has played this state on a Mac.**
- **One standstill, cause not proven:** the set `place-roman` timed out once on Windows (the draw thread stood still from some moment on) and passed alone. Probably the window lost the focus
  when another check was started; the log says so from now on (`the window lost the focus`). `check_all_screens.py` with a name no set has passed "0 of 0": an error now.
- **Next:** the long game on the Mac; what is left in `docs/todo/cleanup.md`; then `docs/todo/network.md`.

### 2026-12-31 (111): formatting, linting, one program, no DirectPlay, no old C runtime
- **Tools:** clang-format (also puts braces around every body) and clang-tidy, GoogleTest, `checks.yml` on every push (sources, Linux, macOS, lobby server).
  The progress page is published after every push: a run under way is no longer cancelled by the next push.
- **The second Windows program is gone** (8,000 lines) and with it Windows' Detours, the preset `x64` and every `S3RE_PORTABLE`.
- **DirectPlay's packets are gone** (4,400 lines), after two last mixed games with S3.EXE, each program once the host: random numbers, map and the rest of the world identical
  over 1,500 ticks.
- **libpng, zlib, PaintLib and the C runtime of 1998 are gone** (155 files): stb_image and the standard library; the few places where 1998 shows are small functions in `msvc6/`.
  37.4 million calls of old and new compared before the deletion, 3 differences (`docs/known_differences.md`).
- **All 158 declarations of Windows' import table are gone**: nothing used them.
- **Watcom's vectors are `containers::Vector` and `SortedVector`** (`src/s3re/containers/`, small classes over `std::vector`; 5,600 lines less), **texts are `std::string` and
  `std::u16string`** (`msvc6::String` and the old exception classes are gone), credits, lobby messages, sound buffers and CD windows are ordinary objects, 115 forwarders folded,
  `unique_ptr` or values in the application thread, drawer, sound data and dialogs.
- **Checks need the PC's screen no longer:** `tools/wsl_checks.sh` runs every menu, all 38 sets of pictures and a network game on Linux in 20 minutes, several at once.
- **Checked on the final state:** all 46 games (also with the memory checker), 66 unit tests on Windows and Linux, all 12 menu scripts (Linux; also with the memory checker), all 38 sets of pictures (1,585, Linux), a network game (Linux), a lobby game and the lobby scripts features and coverage against S3.EXE (Windows). Three players through the relay: on the state before containers, strings and objects. Not run: pictures and all menus of the final state on Windows (single menus on the way there), a Mac.
- **Next:** `docs/todo/cleanup.md` (lists and dictionaries of Watcom, with the random draws of the dictionaries; clang-tidy's findings; the always-true pointer size checks;
  what frees by hand), then `docs/todo/network.md` (a number for the simulation's version, a session class instead of DirectPlay's interface).
- **Faults found:** the old PNG decoder wrote over the heap with 16-bit grey pictures; the end of an unattended game let the simulation run on while the computer was busy;
  conversion scripts that appended only the first character of a text (own fault, seen only by the menu check: a list without savegames).

### 2026-12-29 (110): the 32-bit build and the Mac's branch are on `main`
- **Merged by the user's word:** `cleanup/drop-32bit` with `mac/play-test-fixes` in it (dragging the view, the kept log before, gaps in the sound logged). **`last-32bit`** is the tag
  of `main` before it: the last version that can be compared with S3.EXE function by function.
- **The last traces of the 32-bit build are gone:** its word-size switch, `dllmain.cpp` (now `windows_start.cpp`), the host's jump tables, comments about hooks, 19 source files,
  `desync_test`, the deleting destructors, about 370 declarations nothing used. Finished plans are in `docs/history/`.
  `check_directplay.py` and `check_relay.py` ran tests of the deleted build (with the kept DLL they would have passed without testing today's code): deleted; whole mixed games
  (`check_multiplayer.py --mixed`) and `go test ./relay` cover their ground.
- **Checks, without the user's screen:** 46 of 46 simulations with the 64-bit Windows program, the portable one, the memory checker (no finding) and Linux; ARM64 (in qemu) 17 of 17 over 1,000 ticks;
  Linux on a screen of its own: all 38 sets of pictures and all 12 menu scripts as the original's (but the list of the user's own won missions, as always); network games on Linux
  (own packets, DirectPlay's, three players) and Linux with Windows (`check_lan_systems.py`, each as host); `go test ./...`. The Mac build itself was not tried.
- **Checks on Linux need the PC's language (Swedish):** the statistics showed "0.8" for "0,8", the saved games other dates; the build of 2026-12-28 did the same. Not a fault:
  `localedef -i sv_SE -f UTF-8 DIR/sv_SE.UTF-8`, then `LOCPATH=DIR LC_ALL=sv_SE.UTF-8 TZ=Europe/Stockholm` (`docs/portable_plan.md`).
- **Found by the menus on Linux:** the script `input-single-player` read the map selection's player list, a list box, as the other kind of list and crashed, or not, by luck
  (the test's fault, not the game's); it now clicks where the original's run did.
- `check_all_screens.py NAME` runs only that set when it is a whole name (`mission-1` ran `mission-10` to `-19` too).
- **Not run on the merged state, as they need the screen:** pictures and menus of the Windows programs, the lobby, mixed network games (all passed on `67432282`, before the last batches
  and before the Mac's fixes, which also touch `platform_sdl.cpp` for Windows).
- **Next, for the user:** update and rebuild on the Mac, the long game (`docs/todo/macos.md`), a copy of `evidence/` on another disk.
