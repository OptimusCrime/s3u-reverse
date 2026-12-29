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

**The order of what is left** (the user's, 2026-12-28): network games with the original, macOS, the backlog, what the game's folder still offers,
the clean-up, and the enhancements as the very last thing.
1. **Network with S3.EXE:** works on one PC (`docs/original_network_plan.md`). Two computers are next and need the user (stage 5);
   the default protocol is decided later (stage 7: ask again).
2. **macOS:** runs, simulates and draws as the original. The user plays a long game and writes down what they find; what to try is in `docs/todo/macos.md`.
3. **Backlog:** gone through on 2026-12-28, short now (`TODO.md`).
4. **The game's folder:** done (`docs/game_folder.md`).
5. **Clean-up** (`docs/cleanup_plan.md`): step 4, freezing the evidence, is complete (`tools/evidence.py`; **only on this PC, a copy elsewhere is the user's to make**).
   Step 5 and most of 6 and 7 are done and **on `main` since 2026-12-29** (the user's decision; before it the plan was to wait for the long game on the Mac).
   The last version with the 32-bit build is the tag `last-32bit`. What is left, by place: `docs/todo/cleanup.md`; next the element functions of Watcom's vectors, on a new branch.
6. **Enhancements** (`docs/enhancements_plan.md`): a switch in the one program, off by default. With a tab on the progress page. Last.

**Rules for now:** one agent at a time, no large downloads (the PC's Wi-Fi driver `bcmwl63a.sys` crashes Windows, probably under load). After each step
simulate with both programs (`tools/simulate.py` alone is the 64-bit Windows one, `--program build/portable/bin/s3re.exe` the portable one).

**Standing decisions** are in `CLAUDE.md` and `docs/reimplementation_notes.md`; the finished stages (standalone, 64 bits, ordinary C++, system layer,
Linux) in their documents and the archive.

## Open questions

- The questions of the reversing time moved to the archive (December, "Open questions until 2026-12-28"): every function is verified, none of them
  stands in the way.
- Endings seen once and never explained: `docs/todo/evidence.md`.

## Session log (recent sessions; older ones in docs/history/)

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

### 2026-12-29 (108): the 32-bit build dropped, on a branch; all 72 missions
- **Branch `cleanup/drop-32bit`** (worktree `../wt-drop32`; merged since, entry 110): step 5 of the clean-up. Tests, hooks'
  installation, launcher, host, emulator suite and 21 tools deleted (291,000 lines); then the first part of step 7, 20,599 calls by address as plain calls;
  then the first part of step 6, the start-up stubs of 3,493 objects nothing reads (11,386 functions, 56,000 lines, `re/dropped_functions.txt`).
  **Proof: up to the plain calls the portable program is byte for byte the same** (also the Linux one after step 5), and the 64-bit one with Windows' functions has the same
  functions and sizes. The stubs' step took only the stubs and their table out of both; 46 of 46 simulations with each, pictures the same. S3.EXE runs with the launcher kept in `evidence/programs`: pictures and a mixed network game pass.
- Left of step 6: 182 start-up objects and the compiler's tables (`tools/vtable_tables.py gen` no longer runs on the branch; the step removes it).
- **`build/x64` was built without optimization and without `/EHsc`** (its CMake cache had lost the options, since when is unknown; only that folder). Made anew: 46 of 46
  simulations. CMake refuses such a cache now.
- All 72 missions are sets of pictures (`check_all_screens.py --portable mission-`): **all as the original's**, 15 pictures each. Mission 1 made no picture once
  and passed eight times after that; the log was lost, the cause is unknown (`docs/todo/evidence.md`; logs of failed runs are kept now). Evidence: 5,846 files.
