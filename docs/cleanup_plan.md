# The clean-up: from a proven copy to a modern program

The user's wish (2026-12-27): delete what is no longer needed and make the code as pragmatic and modern as
possible. **Decided by the user the same day: most of it after macOS**, small things now. Measured by
`tools/cleanup.py` (`--record` for the page), shown on the "Clean-up" tab of `docs/progress.html`; the steps
and their status stand in `docs/cleanup_progress.json`, by hand.

## Why it is mostly last

About 60 % of all lines exist only to compare our code with the original, function by function: tests that
call both, emulator specs, hooks, the compiler's stubs, the original's calling conventions and record
layouts. That comparison is what makes "behaves exactly like the original" more than a claim. Once it is
deleted, a function can't be compared any more; only the whole game can, with what was kept from the
original: traces, pictures, films, savegames.

So: **first Linux and macOS, then network games with the original (`docs/todo/network.md`; it needs the original to
compare with), then freeze the evidence, then delete.** A new system brings errors to light, and the
function-level comparison finds them fastest. What doesn't touch the evidence can be done at any time.

## Steps

**Now, any time (nothing is lost):**
1. Merged branches and finished worktrees.
2. Scripts that did one job once (moved files, rewrote casts, compared 32 with 64 bits) and that no document
   or script uses any more.
3. Generated files that are too large for git (`docs/progress-data.js`).

**After macOS, before anything is deleted:**
4. Freeze the evidence: the original's traces, pictures and film hashes for every check, complete and stored so
   that `simulate.py`, `check_screens.py`, `check_menus.py` and `check_films.py` need neither S3.EXE's code nor the
   32-bit build. Pictures and savegames of the original hold its art: they stay out of the repository.
   A git tag marks the last version that can be compared function by function.
   **Complete (2026-12-28):** `tools/evidence.py` keeps it all in `evidence/`; the checks look there first. Complete: traces (46 games),
   menu scripts (12), films (`tools/indeo/hashes-win32.txt`), pictures as listed by `tools/check_all_screens.py`. Network and lobby games need a running
   S3.EXE: so the finished launcher and DLL are kept as well (`evidence/programs/`), and S3.EXE can be started without their sources.
   All of it was run that day: in-process tests, the emulator suite with `--full`, simulations, all pictures and menus with the portable program.
   The tag is `last-32bit` (2026-12-29, right before step 5 came to `main`).

**Then delete:**
5. The build that runs inside S3.EXE: hooks, launcher, in-process tests, emulator specs.
   **Done 2026-12-29** (291,000 lines). The portable program is byte for byte the one before; the one with Windows' functions has the same
   functions and sizes. S3.EXE is run by the launcher and DLL kept in `evidence/programs`. `S3RE_FUNCTION(address, function)` and `S3RE_METHOD(address,
   Class::Method)` say which function stands for an address (they make no code). The tests' names in `re/functions.csv` (`verified_by`) are found in the history.
6. The compiler's stubs and tables: ordinary C++ objects instead.
   **Begun 2026-12-29:** the start-up and exit stubs of 3,493 objects nothing reads are deleted (11,386 functions, `re/dropped_functions.txt`); 182 objects are left.
   Also gone: the constructors' hidden "most derived" argument, the made-up places of virtual bases, the stores of the original's vtables,
   the string's allocator byte and the frames imitated for it, 41 destructors that only ended the program.
   **Constructors, destructors and exceptions are C++'s own:** classes, their members and the global objects are built by constructors
   and freed by destructors, plain `new` and `delete` work for every class (on the game's heap), strings are passed and returned as
   values, and the last imitated `__finally` is gone. Left: raw storage in a few places (`msvc6::ObjectBytes`, about 20), the element functions of
   Watcom's vectors (`watcom/vector_elements.cpp`).
   **To find what nothing uses any more:** `python tools/build_clang.py --check unused --target s3re`, then `python tools/unused_functions.py`.

**Then rewrite, one subsystem at a time, each step proven by the frozen checks:**
7. Member functions without `__fastcall` and its unused second argument; addresses only in comments that help.
   **Begun 2026-12-29:** 20,599 calls by address (`S3RE_CALL(address, function)(...)`) are plain calls, 3,262 address constants gone; the
   machine code is the same. The unused second argument is gone (15,500 places); about 1,670 functions are member functions of their classes, the
   controls' callbacks take one (`ui::On<&CMessageBox::OnOk>`); no call goes by an address. `tools/class_methods.py` keeps the declarations.
8. Watcom's containers and Microsoft's 1998 string: the standard library's. (Order of iteration and of equal
   elements is part of the simulation: compare before swapping.)
9. libpng 1.0.2, zlib 1.1.3, PaintLib: one current library.
10. Memory with owners (`std::unique_ptr`) instead of new and delete by hand.
11. Records free of the original's bytes; reading and writing savegames, maps and network messages as code of its
    own, as their formats stay. The world (`CGameData`) last.
12. Names for the fields left as `unk`, or their removal when nothing reads them.
13. Documents: one for playing and building, one for the code; the reversing notes into an archive.

## Rules

- Behaviour stays identical; the simulation's traces are compared after every step.
- One kind of change per commit, so that a difference is found by bisecting.
- A count needn't reach zero. A cast where a file is read can be the plainest way; it then says why.

## Decided by the user (2026-12-28)

- **The 32-bit build is given up with step 5.** Nothing but the comparison needs it. It was to stay until the user's first long game on the
  Mac is over; on 2026-12-29 the user asked for the merge before it. The tag `last-32bit` still builds it, should that game find something to compare.
- **Enhancements are a switch in the one program, off by default**, not a second build (`docs/enhancements_plan.md`).
- Network games use our own protocol only (user, 2026-12-31); the packets of Windows' DirectPlay go, later also the interface shaped like it.

## Open question for the user

- Decided 2026-12-31 (user): the original's savegames and maps stay readable for good (a new savegame of ours needn't open in the original);
  no network games with the original; the second Windows program, with Windows' own functions, goes.
