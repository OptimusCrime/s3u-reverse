#!/usr/bin/env python3
"""Two builds of ours play the same long games, without a window: their traces must be the same.

    python tools/compare_builds.py OLD_PROGRAM [NEW_PROGRAM] [--ticks 60000] [--jobs 4]

For rewrites of the simulation: the original's kept traces (tools/simulate.py) are mostly 2,000 to 20,000 ticks long,
too short for the later professions. Here every race plays against computers of all races for an hour and more, with
trades, workshops and spells. OLD_PROGRAM: built from a state known to be right, in a worktree
(python tools/build_clang.py). Exit code 0: all the same.
"""
import argparse
import concurrent.futures
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import simulate  # noqa: E402

RACES = ("roman", "egyptian", "asian", "amazon")
TESTS = ["--workshop-test", "100", "--trade-test", "300", "--spell-test", "5000"]


def games():
    """[(name, options)]: every race on a map with much land and on one with much water."""
    for number, race in enumerate(RACES):
        other = RACES[(number + 1) % 4]
        for size, kind, computers, goods, tests in ((576, number, 5, "medium", TESTS), (640, 3 - number, 7, "low", [])):
            seed = 3000 + 10 * number + computers
            yield (f"{race} {size},{kind} against {computers} {other}, goods {goods}, seed {seed}",
                   ["--random-map", f"{size},{kind}", "--computers", str(computers), "--race", race, "--computer-race", other,
                    "--goods", goods, "--seed", str(seed), *tests])


def last_tick(lines):
    return int(lines[-1].split()[1]) if lines else 0


def play(program, options, args):
    """(exit code, the trace's lines without its head) of one game."""
    folder = tempfile.mkdtemp(prefix="s3re-compare-")
    try:
        shutil.copyfile(program, os.path.join(folder, "s3re.exe"))
        launcher = os.path.join(folder, "s3re_launcher.exe")
        shutil.copyfile(os.path.join(build_dirs.original_bin_dir(), "s3re_launcher.exe"), launcher)
        with open(os.path.join(folder, "s3re_settings.txt"), "w", encoding="ascii") as f:
            f.write(simulate.SETTINGS)
        command = [launcher, "--host", "--exit-after-ticks", str(args.ticks), "--timeout", "3000", "--trace-determinism", "--fast",
                   "--trace-skip-local-view", *options]
        code = subprocess.run(command, env=dict(os.environ, S3RE_SIMULATE="1"), capture_output=True).returncode
        lines = []
        for name in glob.glob(os.path.join(folder, "determinism-*.tsv")):
            with open(name, encoding="utf-8", errors="replace") as f:
                lines += [line for line in f if line[:1] in "TH"]  # (not the head: # ...)
        return code, lines
    finally:
        simulate.remove(folder)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("old")
    parser.add_argument("new", nargs="?", default=simulate.DEFAULT_PROGRAM)
    parser.add_argument("--ticks", type=int, default=60000)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        started = time.time()
        runs = [(name, pool.submit(play, args.old, options, args), pool.submit(play, args.new, options, args))
                for name, options in games()]
        for name, old, new in runs:
            (old_code, old_lines), (new_code, new_lines) = old.result(), new.result()
            first = next((i for i, (a, b) in enumerate(zip(old_lines, new_lines)) if a != b), None)
            same = old_lines == new_lines and bool(old_lines) and old_code == new_code == 0
            failed += not same
            print(f"{name}: {'identical' if same else 'DIFFERENT'}, {last_tick(old_lines)} and {last_tick(new_lines)} ticks, "
                  f"exit codes {old_code} and {new_code}", flush=True)
            if first is not None:
                print(f"  old: {old_lines[first].strip()[:200]}\n  new: {new_lines[first].strip()[:200]}")
    print(f"COMPARISON {'FAILED' if failed else 'OK'}: {time.time() - started:.0f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
