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
   **Nothing is deleted on `main` before the user's long game on the Mac is over;** step 5 and most of 6 and 7 are ready on the branch `cleanup/drop-32bit` (entries 108 and 109). Then the 32-bit build goes (decided).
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

### 2026-12-29 (109): the clean-up goes on, on the branch only
- **`main` is unchanged but for the documents**, so the Mac can stay on it for the long game. All of this is on `cleanup/drop-32bit`; merging is as in entry 108.
- **Steps 6 and 7 of `docs/cleanup_plan.md` are mostly done there** (against `main`: 471,000 lines out, 46,000 in, generated files included). Member functions are members, calls are plain calls;
  classes, their members and the global objects are built and freed by C++'s own constructors and destructors; strings are values; locks free themselves; the imitated
  `__finally` is gone. What is left, by place: `docs/todo/cleanup.md` on the branch.
- **Faults found by it and put right on the branch:** an exception while the mouse overlay was updated ended the program; the report of a credits text that can't
  be read was never written (whether `main` has these two was not checked; both only on errors). Made by the clean-up itself and caught by the memory
  checker or the lobby check: faults in the lobby logon, an edit field's text freed twice.
- The lobby check that seemed to hang after "Result 9" was only a window without the focus, not a fault.
- **Checks of the newest state** (code of `67432282`): 46 of 46 simulations with the 64-bit Windows program, the portable one and Linux; mixed network games with
  the original, either one as host; lobby (`features`, `coverage`) and all 12 menu scripts; no findings by the memory checker; pictures: 19 of 38 sets the same at 15:09,
  the rest still running (`build/all-screens.txt` in the worktree).
- **Three of these failed once and passed when repeated alone:** menus `single-player` (its log: the window lost the focus, `WM_ACTIVATEAPP 0`, and never got it
  back), lobby `features` (the *original* didn't finish its script; cause unknown, its log was overwritten), pictures `place-egyptian` (the draw thread didn't answer; probably the
  focus too, the user was at the PC, but its log was overwritten). To do: the menu and picture checks should notice a lost focus and say so.
- Known differences new with the clean-up (a clan's team search that hangs in the original, empty lists, out of memory, the order of frees after an
  exception): `docs/known_differences.md` on the branch.
- **Next, for the user:** as in "Current focus": update and rebuild on the Mac (`main`), the long game, a copy of `evidence/` on another disk.

### 2026-12-29 (108): the 32-bit build dropped, on a branch; all 72 missions
- **Branch `cleanup/drop-32bit`** (worktree `../wt-drop32`, pushed, **not merged: waits for the user's long game on the Mac**): step 5 of the clean-up. Tests, hooks'
  installation, launcher, host, emulator suite and 21 tools deleted (291,000 lines); then the first part of step 7, 20,599 calls by address as plain calls;
  then the first part of step 6, the start-up stubs of 3,493 objects nothing reads (11,386 functions, 56,000 lines, `re/dropped_functions.txt`).
  **Proof: up to the plain calls the portable program is byte for byte the same** (also the Linux one after step 5), and the 64-bit one with Windows' functions has the same
  functions and sizes. The stubs' step took only the stubs and their table out of both; 46 of 46 simulations with each, pictures the same. S3.EXE runs with the launcher kept in `evidence/programs`: pictures and a mixed network game pass.
- **To merge:** if the Mac's game led to changes on `main`, `git merge main` on the branch first; `python tools/evidence.py check`; tag `main` as the last version comparable
  function by function; merge; `python tools/progress.py`. Then the rest of step 6: 182 start-up objects and the compiler's tables (`tools/vtable_tables.py gen` no longer runs on the branch; the step removes it).
- **`build/x64` was built without optimization and without `/EHsc`** (its CMake cache had lost the options, since when is unknown; only that folder). Made anew: 46 of 46
  simulations. CMake refuses such a cache now.
- All 72 missions are sets of pictures (`check_all_screens.py --portable mission-`): **all as the original's**, 15 pictures each. Mission 1 made no picture once
  and passed eight times after that; the log was lost, the cause is unknown (`docs/todo/evidence.md`; logs of failed runs are kept now). Evidence: 5,846 files.

### 2026-12-28 (107): downloads, settings, the backlog gone through, the evidence in one place
- **The portable program downloads** (lobby banner, updates): our own FTP client, `src/portable/system/download_library.cpp`. `check_lobby.py --portable ...
  --all-banners`: all 20 identical to S3.EXE's. An update is never started, it is a Windows program for S3.EXE.
- **Two faults found on the way, by the memory checker** (`build_clang.py --check address`): the new code freed each connection twice (the game closes
  connection and session), which ended the program now and then without a word; and, older, in all 64-bit programs, a PNG with a `pCAL` block wrote past its memory
  (pointers counted as 4 bytes). The checker's stack part is off now: it crashes by itself on `throw;`, in a program of twenty lines too.
- **`s3re --settings`** shows and changes what only `SETUPS3.EXE` could; the help pages open where capitals matter (Linux: 24 dead links before, 0 now).
- The settings' real names in `GameConfig` (`fog_speed`, `scroll_mode`, `build_help`, ...).
- **The backlog is short now** (`TODO.md`): most of it was outdated. Accepted differences are a reference now, `docs/known_differences.md`.
- **`evidence/`** (`tools/evidence.py`): what the original did, from eight checkouts in one place, not committed. `simulate.py` finds 46 games there instead of 12: all
  identical. `tools/check_all_screens.py` runs all 38 sets of pictures (1,585; 22 sets were never made
  with the original before): **all the same in the portable program.** New: `modifier-keys`, the manual's keys that are held with the mouse (waypoints, patrol,
  "all of this kind"), Tab and F12. Its first version passed without testing anything, as nothing was selected: read the log of a new script, not only the result.
- **All 12 menu scripts pass in the portable program.** Two failed at first (`game-end`, `single-player-end`): the kept originals of 11 December were traced without
  `--trace-skip-local-view`, so they could never match. Made again with S3.EXE, put in with `evidence.py replace`. Checksums don't show such a fault, a run of every check does.
- 25 scripts that had done their one job deleted (`tools/typing/`, in git before).
