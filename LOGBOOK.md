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

**Decided by the user on 2026-12-31:** no games with S3.EXE or other versions (DirectPlay's packets are gone, its interface follows); one program on Windows (the one with Windows' own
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

### 2026-12-29 (109): the clean-up goes on, on the branch only
- All of this was made on `cleanup/drop-32bit` (merged since, entry 110).
- **Steps 6 and 7 of `docs/cleanup_plan.md` are mostly done there** (against `main`: 471,000 lines out, 46,000 in, generated files included). Member functions are members, calls are plain calls;
  classes, their members and the global objects are built and freed by C++'s own constructors and destructors; strings are values; locks free themselves; the imitated
  `__finally` is gone. What is left, by place: `docs/todo/cleanup.md` on the branch.
- **Faults found by it and put right on the branch:** an exception while the mouse overlay was updated ended the program; the report of a credits text that can't
  be read was never written (whether `main` has these two was not checked; both only on errors). Made by the clean-up itself and caught by the memory
  checker or the lobby check: faults in the lobby logon, an edit field's text freed twice.
- The lobby check that seemed to hang after "Result 9" was only a window without the focus, not a fault.
- **Checks of the newest state** (code of `67432282`): 46 of 46 simulations with the 64-bit Windows program, the portable one and Linux; mixed network games with
  the original, either one as host; lobby (`features`, `coverage`) and all 12 menu scripts; no findings by the memory checker; pictures: all 38 sets
  the same.
- **Three of these failed once and passed when repeated alone:** menus `single-player` (its log: the window lost the focus, `WM_ACTIVATEAPP 0`, and never got it
  back), lobby `features` (the *original* didn't finish its script; cause unknown, its log was overwritten), pictures `place-egyptian` (the draw thread didn't answer; probably the
  focus too, the user was at the PC, but its log was overwritten). To do: the menu and picture checks should notice a lost focus and say so.
- Known differences new with the clean-up (a clan's team search that hangs in the original, empty lists, out of memory, the order of frees after an
  exception): `docs/known_differences.md` on the branch.
