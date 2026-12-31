#!/usr/bin/env python3
"""clang-tidy over our C++ (.clang-tidy says which checks, and why not the others).

    python tools/tidy.py [FILTER ...]        the files whose path has one of the filters; none: those changed since main
    python tools/tidy.py --all [--part 1/4]  every file (or every fourth, to share the work out)
    python tools/tidy.py --checks CHECKS     these checks instead ("-*,modernize-use-nullptr")
    python tools/tidy.py --fix ...           let clang-tidy change the files (then tools/format.py, and look at the diff)

Needs a build folder: tools/build_clang.py --portable. A finding that is meant to be so gets
`// NOLINT(check): why`. Exit code 1 if anything is found.
"""
import argparse
import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import x64_survey  # noqa: E402
from build_clang import CMAKE  # noqa: E402

BUILD = os.path.join(ROOT, "build", "portable")
TIDY = os.path.join(os.path.dirname(x64_survey.CLANG).replace(r"\Llvm\bin", r"\Llvm\x64\bin"), "clang-tidy.exe")
FINDING = re.compile(r"^(.+?):(\d+):(\d+): (?:warning|error): (.*) \[([\w.,-]+)\]$")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--part", default="1/1", help="N/M: only every Mth file, from the Nth")
    parser.add_argument("--checks")
    parser.add_argument("--fix", action="store_true")
    parser.add_argument("--summary", action="store_true", help="only how many of each check")
    parser.add_argument("--jobs", type=int, default=5)
    args = parser.parse_args()
    env = x64_survey.environment()
    commands = subprocess.run([os.path.join(CMAKE, "Ninja", "ninja.exe"), "-C", BUILD, "-t", "compdb"],
                              capture_output=True, text=True, env=env, check=True).stdout
    with open(os.path.join(BUILD, "compile_commands.json"), "w", encoding="utf-8") as f:
        f.write(commands)
    files = sorted({os.path.relpath(os.path.join(c["directory"], c["file"]), ROOT).replace("\\", "/")
                    for c in json.loads(commands) if "_deps" not in c["file"] and c["file"].endswith(".cpp")})
    files = [f for f in files if f.startswith("src/")]
    if args.filter:
        files = [f for f in files if any(x in f for x in args.filter)]
    elif not args.all:
        changed = subprocess.run(["git", "diff", "--name-only", "main"], cwd=ROOT, capture_output=True, text=True).stdout
        files = [f for f in files if f in changed.splitlines()]
    part, parts = map(int, args.part.split("/"))
    files = files[part - 1::parts]
    command = [TIDY, "-p", BUILD, "--quiet"]
    if args.checks:
        command.append(f"--checks={args.checks}")
    if args.fix:
        command.append("--fix")

    def run(name):
        return subprocess.run([*command, name], cwd=ROOT, capture_output=True, text=True, errors="replace", env=env).stdout

    found = set()
    # (Two at a time could change the same header.)
    with concurrent.futures.ThreadPoolExecutor(1 if args.fix else args.jobs) as pool:
        for output in pool.map(run, files):
            for line in output.splitlines():
                match = FINDING.match(line)
                if match:
                    path = os.path.normpath(match[1])
                    shown = os.path.relpath(path, ROOT) if path.lower().startswith(ROOT.lower()) else path
                    found.add((shown.replace("\\", "/"), int(match[2]), int(match[3]), match[4], match[5]))
    if not args.summary:
        for path, line, column, text, check in sorted(found):
            print(f"{path}:{line}:{column}: {text} [{check}]")
    for check, count in collections.Counter(f[4] for f in found).most_common():
        print(f"{count:6}  {check}")
    print(f"{len(files)} files, {len(found)} findings")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
