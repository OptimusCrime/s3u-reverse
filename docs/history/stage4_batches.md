*(History: finished; its tools were deleted with the 32-bit build.)*

# Doing one stage 4 batch

For an agent (or a session) that makes a part of the code ordinary C++.
Background: `docs/history/standalone_plan.md` (stage 4). Finished 2026-12-25; the scripts of `tools/typing/` named here were deleted 2026-12-28 (in git before).

**Goal:** fewer accesses the compiler can't check: `reinterpret_cast`, an
address kept as a number, calls through hand-written function types, calls
by table slot, `void*` objects. Behaviour must not change at all. What
counts is real types (a parameter that is a `const msvc6::String*`, an
object with methods), not a lower number: hiding a cast in a helper is not
progress. Start with the declaration (parameter, field, result) that causes
most casts and change its callers with it.

## Steps

1. `git status` is clean and equals `origin/main`. Remaining work:
   `python tools/idiomatic.py --files [AREA]`, `--list PATH`.
2. Read the code and its header comment before giving something a class.
   The evidence is what the functions do with it, the original
   (`build/s3.asm`, `re/structs.md`), never a guess because it compiles.
3. Change the code. Duplicate declarations of a function must all change
   (other types give another mangled name). After changing a hooked
   function's signature: `python tools/class_methods.py gen`.
   `python tools/typing/chains.py --write` removes casts that became
   useless. Commit nothing yet; `tools/typing/loop.py` discards uncommitted
   work.
4. Quick build while working: `bash build/r.sh debug 40` (short error list).
5. `bash build/steps.sh <name>` (about 3 min): cleanup, generators, debug and
   direct-release builds, checks, and saves the tree id to
   `build/batch<name>.tree`. Both builds rc=0, `0 error(s)`.
6. `python tools/code_diff.py --list 500`: functions whose machine code
   changed against the saved reference (`code_diff.py save` on the clean
   tree before you start). Most should be unchanged; explain the others.
7. Tests, both needed:
   - in-process: `bash build/ctp.sh origin/main build/ct-<name>` (about 9 min;
     prints `wanted N` and failures; the `test(s) run` totals must reach N)
   - emulator: `bash build/emuwt.sh $(cat build/batch<name>.tree)
     --require-coverage > build/emu-<name>.txt 2>&1`: 0 mismatches. A spec
     that ends with a time-budget warning is not counted, never "passed".
     Since 2026-12-21 (user decision) `--changed` remembers such a run
     (section "budget" of the pass store) and skips that spec while its
     code, spec and harness are unchanged; `--full` runs them all.
   If code changed after that, run the affected tests again.
8. `python tools/progress.py`, `python tools/inventory.py check`, commit with
   what was done and the evidence, `git push origin main`.
9. Whole-game checks (main session, idle machine, after copying
   `build/x86-direct/bin/Release/s3re.exe` and `s3re.map` to
   `build/x86-directm/bin/Release/`): `python tools/select_checks.py`
   (against the `code_diff.py save` reference) names the checks that call
   the functions whose machine code really changed (moved variables and
   renamed callees don't count); run only those with `bash
   build/allchkm.sh <names>` (none: no run). **All 14 every ~3 batches and
   at the end of a session** (`bash build/allchkm.sh`), and bisect on a
   failure: side effects such as the heap bug of 2903e33c don't show in
   the changed functions (user decision 2026-12-21). Never edit
   `build/allchkm.sh` while it runs (bash reads it as it goes).

## Rules

- **A failing test is a finding.** Never loosen, mask or skip a test to make
  it pass, unless the original's code proves that the compared bytes are
  uninitialized there; then follow `docs/reimplementation_notes.md` (mask
  exactly those bytes, document them) and say so in the commit and report.
  Check that it is the same difference before calling it a known one. If you
  can't explain a failure, take that change out of the batch.
- In the commit and report write only what was run and seen, with numbers.
- Don't edit sources while a build runs in the same checkout. Work in the
  main checkout; leave the other worktrees alone.
- No runs that open the game window; the main session does those.
- Long commands with `run_in_background`, no unbounded waiting loops. At the
  end stop what you started and run `python tools/leftover_processes.py`.
- Making a class a real C++ virtual class (sweep 9): follow
  `docs/history/virtual_classes_plan.md` (pattern, rules, test changes).
- Keep output short (`| tail`, `cut -c1-200`), read parts of files, and stop
  after one batch.
- Don't change `LOGBOOK.md`; report instead: commits, the measure before and
  after, evidence, what was left out and why, what to do next.

The helper scripts in `build/` are not in git (`r.sh`, `steps.sh`, `ctp.sh`,
`emuwt.sh`); without them use the commands of CLAUDE.md's workflow.

## Parallel batches (2026-12-22)

Several agents work at once, one worktree and one area each; the main
session merges and pushes. `bash tools/stage4_worktree.sh <worktree>
<branch>` prepares a clean, merged worktree (branch from main, its own
helper scripts, builds, `code_diff.py` reference; compiler processes
capped by `S3RE_MP`). What differs from the steps above:

- Work only in your worktree (every command starts there); never build,
  edit or commit in the main checkout or another worktree.
- Stay in your area's files. When a root type in a shared header has to
  change, change it with all its users, keep that in a commit of its own
  and name the header in the report. Leave roots that belong to another
  running area alone and report them.
- Emulator: `bash build/emuwt.sh --require-coverage > build/emu-<name>.txt
  2>&1` (builds this worktree's Release DLL; no tree id).
- One commit per finished batch on your branch, with its evidence; **no
  push**, and no change to `LOGBOOK.md`, `docs/progress*`,
  `docs/history/virtual_classes_plan.md`, `docs/history/stage4_cast_patterns.md`:
  put notes for them in the report. Skip `tools/progress.py`.
- Run independent slow steps side by side (the in-process tests and the
  emulator specs after the builds; `--require-coverage` specs by name in
  parallel), but only one build at a time per worktree.
- Every test of the steps above still runs, per batch.

The main session, per round: merge the branches one by one (generated files:
regenerate with `steps.sh`, don't merge by hand), build, run the changed
tests and specs of the merged tree, `progress.py`, then the whole-game
checks (all 14 per round), and push.
