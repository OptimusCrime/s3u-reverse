#!/usr/bin/env python3
"""Many different games, original against ours: every map of the game folder (and
random maps) with computer players, all races and start goods.

Usage: python tools/check_maps.py [FILTER ...] [--ticks N] [--sets multi,single,user,random,stress]
                                  [--per-lock N] [--list] [--limit N]

Only the original runs here, windowed and with --fast, several games per game
lock; its traces go to the trace cache (tools/trace_cache.py), a game that is
there already is not run again. Then `python tools/simulate.py` runs the same
games in our 64-bit program, without a window and in parallel, and compares.
The setup of a game (seed, race, computer players, goods) follows from the
name of its map, so that a repeated run plays the same games.
"""

import argparse
import glob
import os
import re
import subprocess
import sys
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import game_lock  # noqa: E402
import trace_cache  # noqa: E402

RACES = ["roman", "egyptian", "asian", "amazon"]
GOODS = ["low", "medium", "high"]
# Without a map: the generator's sizes and symmetries.
RANDOM_MAPS = ["384,0", "384,1", "448,2", "512,3", "576,1", "640,0", "704,3", "768,2"]

# Everything the test tooling makes the players do, in one long game: war machines and ships,
# trade by land and sea, spells and catapult battles: (size, race, computer players, seed).
STRESS = [("768,2", "egyptian", 7, 101), ("640,1", "amazon", 5, 102), ("576,3", "asian", 7, 103),
          ("704,0", "roman", 6, 104), ("448,0", "egyptian", 3, 105), ("512,1", "asian", 4, 106),
          ("384,1", "amazon", 3, 107), ("576,2", "roman", 7, 108)]


def setup(name, computers):
    """The launcher options of a game, from the map's name."""
    number = zlib.crc32(name.encode("utf-8"))
    seed = number % 100000 + 1
    options = ["--seed", str(seed if seed < 0x10000 else seed - 50000), "--race", RACES[number // 7 % 4],
               "--goods", GOODS[number // 31 % 3]]
    if computers:
        options += ["--computers", str(computers)]
        if number // 101 % 2:
            options += ["--computer-race", RACES[number // 211 % 4]]
    return options


def games(sets):
    """[(name, launcher arguments)]"""
    found = []
    folder = game_lock.game_dir()
    for kind in sets:
        if kind == "random":
            for index, size in enumerate(RANDOM_MAPS):
                found.append((f"random {size}", ["--random-map", size, *setup("random " + size, index % 4 + 1)]))
            continue
        if kind == "stress":
            for size, race, computers, seed in STRESS:
                found.append((f"stress {size}", [
                    "--random-map", size, "--computers", str(computers), "--race", race, "--goods", "high",
                    "--seed", str(seed), "--workshop-test", "100", "--trade-test", "300", "--spell-test", "5000"]))
            continue
        for path in sorted(glob.glob(os.path.join(glob.escape(folder), "Map", kind.upper(), "*.map"))):
            name = os.path.relpath(path, folder)
            if not name.isascii():
                continue  # the launcher's command line is ASCII
            players = re.search(r"-(\d+)-", os.path.basename(path)) if kind == "multi" else None
            # A single-player map has its own computer players.
            options = setup(name, int(players.group(1)) - 1) if players else setup(name, 0)[:2]
            found.append((name, [*options, "--", "-map", name]))
    return found


def run_original(launcher, bin_dir, arguments, ticks):
    """(trace, log) of the original's run; the trace is None if it failed."""
    before = set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv")))
    command = [launcher, "--windowed", "--exit-after-ticks", str(ticks), "--timeout", str(90 + ticks // 60), *arguments]
    done = subprocess.run(command, capture_output=True, text=True)
    code = done.returncode
    time.sleep(1.1)  # trace file names have one-second resolution
    new = sorted(set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv"))) - before)
    with open(os.path.join(bin_dir, "s3re.log"), encoding="utf-8", errors="replace") as f:
        log = f.read()
    if code != 0 or len(new) != 1:
        print(f"  failed: exit code {code}, {len(new)} traces; {log.splitlines()[-1:]}\n"
              f"  {(done.stdout + done.stderr).strip()[-300:]}", flush=True)
        return None, log
    return new[0], log


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--ticks", type=int, default=5000)
    parser.add_argument("--sets", default="multi,single,random")
    parser.add_argument("--per-lock", type=int, default=6, help="games per game lock (others may be waiting)")
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    bin_dir = build_dirs.original_bin_dir(args.build)
    launcher = os.path.join(bin_dir, "s3re_launcher.exe")
    todo = []
    for name, arguments in games(args.sets.split(",")):
        if args.filter and not any(f.lower() in name.lower() for f in args.filter):
            continue
        arguments = ["--original", "--trace-determinism", "--trace-skip-local-view", "--fast", *arguments]
        key = trace_cache.make_key("map", bin_dir, game_lock.game_dir(), None, arguments)
        if trace_cache.lookup(key, args.ticks) is None:
            todo.append((name, arguments, key))
    todo = todo[:args.limit or None]
    print(f"{len(todo)} games of the original to run")
    if args.list:
        for name, arguments, _ in todo:
            print(f"  {name}: {' '.join(arguments[4:])}")
        return 0
    failed = []
    for start in range(0, len(todo), args.per_lock):
        with game_lock.held("check_maps"):
            for name, arguments, key in todo[start:start + args.per_lock]:
                began = time.time()
                print(f"{name}", flush=True)
                trace, log = run_original(launcher, bin_dir, arguments, args.ticks)
                if trace is None:
                    failed.append(name)
                    continue
                trace_cache.store(key, args.ticks, trace, log)
                os.remove(trace)
                print(f"  {time.time() - began:.0f} s", flush=True)
    print(f"{len(todo) - len(failed)} of {len(todo)} stored" + (f"; failed: {failed}" if failed else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
