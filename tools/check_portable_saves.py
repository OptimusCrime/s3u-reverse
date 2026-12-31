#!/usr/bin/env python3
"""Saving and loading in the portable program against the original's kept runs.

    python3 tools/check_portable_saves.py [--program PROGRAM]

tools/check_save_during_run.py (on Windows, with the original) leaves what the original saved
during a run, its traces and its log; those of the newest run of each game, in any checkout, are
compared with the portable program's: the trace, the results of the save functions, every
saved file chunk by chunk (tools/savegame_diff.py), and the trace of the original's saved
game and of ours loaded back. Everything is written into a folder of the check's own. The
game has its window, on Linux on a screen of its own (tools/virtual_screen.py). Exit code 0:
all the same.
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import check_save  # noqa: E402
import check_save_during_run as during_run  # noqa: E402
import portable_launcher  # noqa: E402
import savegame_diff  # noqa: E402
import simulate  # noqa: E402
import virtual_screen  # noqa: E402

GAMES = {  # name of the kept files: how the game starts
    "slot_1": ["--load-save", "slot 1.sav"],
    "slot_2": ["--load-save", "slot 2.sav"],
    "random-384-0-seed1234": ["--random-map", "384,0", "--seed", "1234", "--computers", "2", "--goods", "high"],
}
SLOT = "slot 3.sav"


def newest_original(game):
    """The start of the paths of the original's files of a game ("...-original" is the folder)."""
    for_good = os.path.join(build_dirs.main_checkout(), "evidence", "saves", game)  # tools/evidence.py
    if os.path.exists(for_good + "-loadback-original.tsv"):
        return for_good
    found = [path for checkout in build_dirs.checkouts()
             for path in glob.glob(os.path.join(checkout, "build", "*", "bin", "*", "save-during-run",
                                                game + "-loadback-original.tsv"))]
    return max(found, key=os.path.getmtime).replace("-loadback-original.tsv", "") if found else None


def play(program, start, ticks, extra):
    """(trace, log) of a run in a folder of its own; the trace is None if it failed."""
    folder = tempfile.mkdtemp(prefix="s3re-saves-")
    copy = os.path.join(folder, "s3re")
    shutil.copy(program, copy)
    with open(os.path.join(folder, "s3re_settings.txt"), "w", encoding="ascii") as f:
        f.write(simulate.SETTINGS)
    command = [sys.executable, os.path.join(ROOT, "tools", "portable_launcher.py"), "--program", copy, "--fast", "--windowed",
               "--trace-determinism", "--exit-after-ticks", str(ticks), "--timeout", "300", *start, *extra]
    result = subprocess.run(command, capture_output=True, text=True, errors="replace")
    with open(os.path.join(folder, "s3re.log"), encoding="utf-8", errors="replace") as f:
        log = f.read()
    traces = glob.glob(os.path.join(folder, "determinism-*.tsv"))
    if result.returncode != 0 or len(traces) != 1:
        print(f"  failed (exit code {result.returncode}): {folder}\n{result.stderr}")
        return None, log
    return traces[0], log


def ticks_of(trace):
    first, last = check_save.trace_ticks(trace)
    return last - first + 1


def saved_tick(results):
    """The tick at which a run saved ("tick N (...): saving into ...")."""
    return int(re.match(r"tick (\d+) ", results[0])[1])


def check(program, game, start, work):
    original = newest_original(game)
    if original is None:
        print(f"{game}: the original's run isn't kept (tools/check_save_during_run.py on Windows)")
        return False
    print(f"{game}: against {original}-original")
    if start[0] == "--load-save":
        start = ["--load-save", os.path.join(portable_launcher.game_dir(), "Save", start[1])]
    with open(original + "-original.log", encoding="utf-8", errors="replace") as f:
        wanted = during_run.save_results(f.read())
    # --save-at counts from the tick after the first logic step, and whether that step has a tick
    # already depends on when the drawing asks first: played again until both saved at one tick.
    save_at = int(re.search(r"\((\d+) after", wanted[0])[1])
    for attempt in range(4):
        folder = os.path.join(work, f"{game}-{attempt}")
        os.makedirs(folder)
        trace, log = play(program, start, ticks_of(original + "-original.tsv"),
                          ["--save-at", str(save_at), "--save-dir", folder])
        if trace is None:
            return False
        results = during_run.save_results(log)
        late = saved_tick(wanted) - saved_tick(results)
        if late == 0:
            break
        save_at += late
    results[0], wanted[0] = (re.sub(r" \(.*\)", "", line) for line in (results[0], wanted[0]))
    ok, report = check_save.same_traces(original + "-original.tsv", trace)
    print(f"  the run: {'identical' if ok else 'DIFFERENT'}\n{'' if ok else report}", end="")
    same = results == wanted and "done" in results
    print(f"  results of saving: {len(results)}, {'the same' if same else 'DIFFERENT'}")
    if not same:
        print("    original: " + "\n              ".join(wanted) + "\n    ours:     " + "\n              ".join(results))
    ok &= same
    theirs, ours = during_run.saved_files(original + "-original"), during_run.saved_files(folder)
    if sorted(theirs) != sorted(ours) or SLOT not in ours:
        print(f"  saved files DIFFERENT: {sorted(theirs)}, ours {sorted(ours)}")
        return False
    for name in sorted(theirs):
        same, lines, masked = savegame_diff.compare(theirs[name], ours[name], keep_guid=start[0] == "--load-save")
        print(f"  {name}: {'the same' if same else 'DIFFERENT'} ({masked} bytes the game never writes differ)")
        if not same:
            print("\n".join(lines))
        ok &= same
    for whose, saved in (("the original's", theirs[SLOT]), ("ours", ours[SLOT])):
        trace, _ = play(program, ["--load-save", saved], ticks_of(original + "-loadback-original.tsv"), [])
        same, report = check_save.same_traces(original + "-loadback-original.tsv", trace) if trace else (False, "")
        print(f"  {whose} loaded back: {'identical' if same else 'DIFFERENT'}\n{'' if same else report}", end="")
        ok &= same
    return ok



def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--program", default=simulate.DEFAULT_PROGRAM)
    args = parser.parse_args()
    before = {}
    for path in glob.glob(os.path.join(portable_launcher.game_dir(), "Save", "**", "*"), recursive=True):
        before[path] = os.stat(path).st_mtime_ns
    with tempfile.TemporaryDirectory(prefix="s3re-saved-") as work, virtual_screen.shown():
        good = all([check(os.path.abspath(args.program), game, start, work) for game, start in GAMES.items()])
    after = glob.glob(os.path.join(portable_launcher.game_dir(), "Save", "**", "*"), recursive=True)
    if {path: os.stat(path).st_mtime_ns for path in after} != before:
        print("the game's Save folder changed")
        good = False
    print(f"PORTABLE SAVES CHECK {'PASS' if good else 'FAILED'}")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
