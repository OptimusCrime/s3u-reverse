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
   **Nothing is deleted on `main` before the user's long game on the Mac is over;** steps 5 and part of 7 are ready on the branch `cleanup/drop-32bit` (entry 108). Then the 32-bit build goes (decided).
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

### 2026-12-28 (106): the original and our program in one network game
- **Our network layer speaks Windows' DirectPlay packets** (`S3RE_NETWORK_PROTOCOL=directplay`; stages 0 to 3 of `docs/original_network_plan.md`):
  `direct_play.cpp` is split into calls, session and transport; `check_directplay.py` passes in all combinations with Windows' objects.
- **`check_multiplayer.py --mixed --directplay --portable ...`: S3.EXE and the portable program, traces identical over 1,500 ticks, each as host once.**
  Also the 64-bit program, three players, a computer player, and with a third of our messages lost, doubled or delayed.
  A game set up through our lobby server, a player who gives up, a kick; host or guest killed: those left stay identical, the new host too.
  A "stalled" S3.EXE as host was the check's fault: a guest's window without focus never began its menus (`--stay-active` in `platform_sdl.cpp`).
- **The internet lobby works in the portable program** (Windows, Linux; not tried on the Mac yet): it said "Internet connection not detected", because the lobby loads
  `wsock32.dll` by name. Now `src/portable/system/internet_library.cpp`. Still missing there: the lobby's downloads by FTP (`docs/todo/network.md`).
- `--fixed-delay` crashed 64-bit programs (32-bit pointers in `net_schedule.cpp`, a test option only): put right.
- **`docs/enhancements_plan.md`** (user's wish: widescreen, zoom, History Edition, Settlers United): research and plan, **the very last phase**.
- **A plan of everything left was drafted for the user's review**: network, Mac, backlog, what the game's folder still offers, clean-up, enhancements.
  Its later steps wait for their word. Open: one program with a switch or two builds for the enhancements.
- `capture_packets.py` records without Wireshark, `directplay_packets.py` shows the packets; all of them are read without a byte left over.
- The Mac's fixes built everywhere: in-process tests 2299 of 2299, simulations 12 of 12 (64-bit, portable, Linux).
  `check_portable_use.py` failed on Linux only because its windows shared a screen: one at a time there now.
- **`docs/game_folder.md`:** every file of the original's folder (user's question). Found by it: our names of Ctrl and Alt were swapped (put right,
  names only); `0.dat` of the Amazons is used; what `SETUPS3.EXE` sets has no place on a Mac (`docs/todo/ui.md`).
- For the Mac: `build/mac-saves.tar.gz` on the PC (`docs/todo/macos.md`), film hashes in the repository.
- **Next, for the user:** the Mac's long game (`docs/todo/macos.md`, keys in `docs/game_folder.md`); then stage 5, the Mac against S3.EXE on the PC, by hand.
- **Next, without the user:** stage 6 (a killed program, wrong password in real games); `player_actions.txt` with new pictures of the original
  (`docs/todo/evidence.md`).
