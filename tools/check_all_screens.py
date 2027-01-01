#!/usr/bin/env python3
"""Every set of pictures of the game, compared with the original's (tools/check_screens.py runs one set).

    python tools/check_all_screens.py --portable               our program against the pictures kept
    python tools/check_all_screens.py --portable place race-   only the sets with one of these in the name
    python tools/check_all_screens.py --only-original          make the original's that aren't kept yet
    python tools/check_all_screens.py --list

The original's pictures are kept in evidence/ (tools/evidence.py). One game at a time; a set takes one to three
minutes. Logs: build/screens-<set>.txt. Other options go to check_screens.py.
"""
import argparse
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = "--random-map 384,0 --computers 1 --goods high"

# name: (script, options). --runs 3: water and plants follow the clock, so a pixel must be as in one of three runs.
SETS = {
    "screens": ("screens", "--ticks 320"),
    "resolutions": ("resolutions", "--ticks 760"),
    **{f"panels-{n}": ("panels", f"--ticks 480 --save 'slot {n}.sav'") for n in (1, 2, 3)},
    **{f"statistics-{n}": ("statistics_screens", f"--ticks 700 --save 'slot {n}.sav'") for n in (1, 2, 3)},
    **{f"buildings-{n}": ("buildings", f"--ticks 1000 --save 'slot {n}.sav'") for n in (1, 2, 3)},
    "units": ("units", "--ticks 660 --save 'slot 1.sav'"),
    "modifier-keys": ("modifier_keys", f"{GAME} --race roman --ticks 1610"),
    **{f"place-{race}": ("player_actions", f"{GAME} --race {race} --ticks 800")
       for race in ("asian", "roman", "egyptian", "amazon")},
    **{f"race-{race}": (f"race_{race}", f"{GAME} --race {race} --ticks 1330")
       for race in ("roman", "egyptian", "asian", "amazon")},
    **{f"units-{race}": ("race_units", f"{GAME} --race {race} --ticks 780")
       for race in ("roman", "egyptian", "asian", "amazon")},
    **{f"spells-{race}": ("race_spells", f"{GAME} --race {race} --spell-test 300 --ticks 840")
       for race in ("roman", "egyptian", "asian", "amazon")},
    "landscapes": ("landscapes", r"--map 'Map\MULTI\640-6-Desertstorm.map' --ticks 500"),
    "trade": ("trade_routes", "--seed 1234 --trade-test 100 --ticks 2650"),
    **{f"mission-{n}": ("mission", f"--mission {n} --ticks 200") for n in (1, 5, 12, 23, 34, 41, 56)},
}
# Only when asked for by name (`mission-` runs all of them).
ON_REQUEST = {f"mission-{n}": ("mission", f"--mission {n} --ticks 200") for n in range(1, 73) if f"mission-{n}" not in SETS}


def options_of(name):
    script, options = {**SETS, **ON_REQUEST}[name]
    words = [quoted or plain for quoted, plain in re.findall(r"'([^']*)'|(\S+)", options)]
    return ["--script", os.path.join("tools", "input_scripts", script + ".txt"), "--runs", "3", "--seconds", "400", *words]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--list", action="store_true")
    args, more = parser.parse_known_args()
    names = list(SETS) if not args.filter else [
        n for n in {**SETS, **ON_REQUEST} if any(n == f or f in n and f not in {**SETS, **ON_REQUEST} for f in args.filter)]  # a whole name: only that set
    if not names:
        parser.error("no set has such a name (--list shows them)")
    failed = []
    for name in names:
        command = [sys.executable, "-u", os.path.join("tools", "check_screens.py"), *options_of(name), *more]
        if args.list:
            print(f"{name:20} {' '.join(command[3:])}")
            continue
        log, start = os.path.join(ROOT, "build", f"screens-{name}.txt"), time.time()
        with open(log, "w", encoding="utf-8") as f:
            code = subprocess.run(command, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT).returncode
        with open(log, encoding="utf-8", errors="replace") as f:
            text = f.read()
        different = len(re.findall(r": DIFFERENT", text))
        good = len(re.findall(r": (?:identical|every pixel|the same but)", text))
        print(f"{name:20} {'ok' if code == 0 else 'FAILED'}: {good} the same, {different} different, {time.time() - start:.0f} s", flush=True)
        if code != 0:
            failed.append(name)
    if not args.list:
        print(f"check_all_screens: {len(names) - len(failed)} of {len(names)} sets ok" + (f"; failed: {' '.join(failed)}" if failed else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
