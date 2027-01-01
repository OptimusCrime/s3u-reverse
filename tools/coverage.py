#!/usr/bin/env python3
"""Which lines of the program the unit tests run, and optionally the simulated games.

python tools/coverage.py [--build] [--simulate] [--missing] [--folder game/net] [--jobs 4]

--build: builds the program that counts first (build/portable-coverage, `build_clang.py --check coverage`).
--simulate: also the games of tools/simulate.py (a few minutes; kept until --simulate is given again).
--missing: lists the functions that never run, the longest first (--folder: only there; --at-least 1: also short ones).

Prints the covered lines per folder: by the unit tests alone, and with the games if their counts are there.
"""

from __future__ import annotations

import argparse
import collections
import glob
import json
import os
import subprocess
import sys

import compiler

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build", "portable-coverage")
COUNTS = os.path.join(BUILD, "counts")
SOURCES = os.path.join(ROOT, "src")
LLVM = os.path.dirname(compiler.CLANG.replace(r"\Llvm\bin", r"\Llvm\x64\bin"))


def program(name: str) -> str:
    return os.path.join(BUILD, "bin", name)


def run_counted(command: list[str], name: str) -> int:
    """Runs a command; the counted programs in it add to up to four files <name>-....profraw."""
    for old in glob.glob(os.path.join(COUNTS, f"{name}-*.profraw")):
        os.remove(old)
    environment = dict(os.environ, LLVM_PROFILE_FILE=os.path.join(COUNTS, f"{name}-%4m.profraw"))
    result = subprocess.run(command, env=environment, capture_output=True, text=True, errors="replace")
    print(f"{name}: exit {result.returncode}; {(result.stdout.strip().splitlines() or ['(no output)'])[-1]}")
    return result.returncode


def counts(names: list[str]) -> dict:
    """What llvm-cov says about the runs with these names together."""
    raw = [file for name in names for file in glob.glob(os.path.join(COUNTS, f"{name}-*.profraw"))]
    merged = os.path.join(COUNTS, "-".join(names) + ".profdata")
    subprocess.run([os.path.join(LLVM, "llvm-profdata.exe"), "merge", "-sparse", *raw, "-o", merged], check=True)
    text = subprocess.run([os.path.join(LLVM, "llvm-cov.exe"), "export", program("s3re_tests.exe"), "-object",
                           program("s3re.exe"), f"-instr-profile={merged}"],
                          check=True, capture_output=True, text=True, encoding="utf-8").stdout
    return json.loads(text)["data"][0]


def source_name(path: str) -> str | None:
    """The file's name below src/s3re or src; None for the tests and for what isn't ours."""
    name = os.path.relpath(path, SOURCES).replace(os.sep, "/") if path.lower().startswith(SOURCES.lower()) else "../"
    return None if name.startswith(("../", "tests/")) else name.removeprefix("s3re/")


def folder_of(name: str) -> str:
    parts = name.split("/")[:-1]
    return "/".join(parts[:2]) or "."


def lines_per_folder(data: dict) -> dict[str, list[int]]:
    folders = collections.defaultdict(lambda: [0, 0])
    for file in data["files"]:
        name = source_name(file["filename"])
        if name is not None:
            lines = file["summary"]["lines"]
            folders[folder_of(name)][0] += lines["covered"]
            folders[folder_of(name)][1] += lines["count"]
    return folders


def functions_never_run(data: dict) -> list[tuple[int, str, int]]:
    """(lines, file, first line) of the functions without a run; a template or inline function counts once."""
    found = {}
    for function in data["functions"]:
        name = source_name(function["filenames"][0])
        if name is None or not function["regions"]:
            continue
        first, _, last = function["regions"][0][:3]
        runs, _ = found.get((name, first), (0, 0))
        found[name, first] = (runs + function["count"], last - first + 1)
    return sorted(((lines, *place) for place, (runs, lines) in found.items() if runs == 0),
                  key=lambda f: (-f[0], f[1], f[2]))


def source_line(name: str, line: int) -> str:
    for folder in ("s3re", "."):
        path = os.path.join(SOURCES, folder, name)
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                return f.read().splitlines()[line - 1].strip()
    return ""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--build", action="store_true")
    parser.add_argument("--simulate", action="store_true")
    parser.add_argument("--missing", action="store_true")
    parser.add_argument("--folder", default="")
    parser.add_argument("--at-least", type=int, default=5, metavar="LINES")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.build and subprocess.run([sys.executable, os.path.join(ROOT, "tools", "build_clang.py"), "--check", "coverage",
                                      "--target", "s3re s3re_tests", "--jobs", str(args.jobs)]).returncode != 0:
        return 1
    os.makedirs(COUNTS, exist_ok=True)
    code = run_counted([program("s3re_tests.exe")], "tests")
    if args.simulate:
        code |= run_counted([sys.executable, os.path.join(ROOT, "tools", "simulate.py"), "--program", program("s3re.exe"),
                             "--jobs", str(args.jobs)], "games")
    with_games = bool(glob.glob(os.path.join(COUNTS, "games-*.profraw")))
    tests = counts(["tests"])
    everything = counts(["tests", "games"]) if with_games else tests

    alone, together = lines_per_folder(tests), lines_per_folder(everything)
    print(f"{'folder':28}{'lines':>8}{'unit tests':>12}" + (f"{'with games':>12}" if with_games else ""))
    rows = [(name, alone[name], together[name]) for name in sorted(alone) if name.startswith(args.folder)]
    rows.append(("all", [sum(r[1][k] for r in rows) for k in (0, 1)], [sum(r[2][k] for r in rows) for k in (0, 1)]))
    for name, (covered, lines), (covered_together, _) in rows:
        print(f"{name:28}{lines:8}{covered / max(lines, 1):12.1%}"
              + (f"{covered_together / max(lines, 1):12.1%}" if with_games else ""))
    if args.missing:
        print("\nnever run: lines, place, its first line")
        for lines, name, first in functions_never_run(everything):
            if lines >= args.at_least and name.startswith(args.folder):
                print(f"{lines:5}  {name}:{first}  {source_line(name, first)}")
    return code


if __name__ == "__main__":
    sys.exit(main())
