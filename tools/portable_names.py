#!/usr/bin/env python3
"""What the portable program still takes from Microsoft's C library and compiler.

    python tools/portable_names.py [filter ...] [--all] [--jobs 6]

Without a filter: the files changed since the last commit; --all takes five minutes.

Compiles every file of build/portable (configured by tools/build_clang.py --portable) once more,
only checking, with src/portable/only_standard.h in front: that makes every name it lists an
error. Also lists the lines with a #pragma that is not every compiler's (all files, read as
text: only once and pack are). Prints name, file and line. Exit code 0 if nothing is left.
src/platform and src/portable are not asked: they are the places for such names.
"""
import argparse
import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import windows_code  # noqa: E402
import x64_survey  # noqa: E402
from build_clang import CMAKE  # noqa: E402

BUILD = os.path.join(ROOT, "build", "portable")
HEADER = os.path.join(ROOT, "src", "portable", "only_standard.h")
POISONED = re.compile(r"^(.*?)\((\d+),\d+\): error: attempt to use a poisoned identifier")
# (The name of an original function, not a call.)
REGISTERED = re.compile(r"^\s*S3RE_(HOST_\w+|HOOK\w*|EXPORT\w*|CODE\w*|TEXT)\(")
OTHER = re.compile(r"^.*?\(\d+,\d+\): (?:fatal )?error: .*")
PRAGMA = re.compile(r"^\s*#\s*pragma\s+(?!(?:once|pack)\b)|^\s*_*[Pp]ragma\(")


def pragmas():
    """[(path, line number, text)] of the pragmas other compilers don't know, in what the portable program compiles."""
    excluded, found = windows_code.left_out(), []
    for folder, _, names in os.walk(os.path.join(ROOT, "src", "s3re")):
        for name in sorted(n for n in names if n.endswith((".cpp", ".h"))):
            path = os.path.join(folder, name)
            shown = os.path.relpath(path, windows_code.SOURCE).replace("\\", "/")
            group = windows_code.group_of(shown, excluded)[1]
            if group in ("tests", "left out of the portable program"):
                continue
            with open(path, encoding="utf-8") as source:
                found += [(os.path.relpath(path, ROOT), number, line.strip())
                          for number, line, _ in windows_code.active_lines(source.read()) if PRAGMA.match(line)]
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--all", action="store_true", help="every file")
    parser.add_argument("--jobs", type=int, default=6)
    args = parser.parse_args()
    if not args.filter and not args.all:
        listed = subprocess.run(["git", "status", "--porcelain", "-uall"], cwd=ROOT, capture_output=True, text=True).stdout
        args.filter = [os.path.basename(line[3:].strip()) for line in listed.splitlines() if line.strip().endswith(".cpp")]
        if not args.filter:
            left = pragmas()
            for path, number, text in left:
                print(f"{path}:{number}: {text[:110]}")
            print("no changed .cpp file (--all: every file)")
            return 1 if left else 0
    ninja = os.path.join(CMAKE, "Ninja", "ninja.exe")
    env = x64_survey.environment()
    commands = json.loads(subprocess.run([ninja, "-C", BUILD, "-t", "compdb"], capture_output=True, text=True,
                                         env=env).stdout)
    jobs = [c for c in commands if "s3re.dir" in c["output"] and c["file"].endswith(".cpp")
            and not re.search(r"src[\\/](platform|portable)[\\/]", c["file"]) and (not args.filter or any(f in c["file"] for f in args.filter))]

    def check(entry):
        command = re.sub(r"\s/Fo\S+|\s/Fd\S+|\s-c\b|\s/c\b|\s/showIncludes", " ", entry["command"])
        command = command.replace(" -- ", f' /FI"{HEADER}" /clang:-fsyntax-only /clang:-ferror-limit=0 -- ', 1)
        run = subprocess.run(command, cwd=entry["directory"], capture_output=True, text=True, errors="replace", env=env)
        return (run.stdout + run.stderr).splitlines()

    started = time.time()
    uses, others = collections.defaultdict(set), set()
    for path, number, text in pragmas():
        uses[path].add((number, text))
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for lines in pool.map(check, jobs):
            for line in lines:
                match = POISONED.match(line)
                if match:
                    path = os.path.normpath(match[1])
                    text = open(path, encoding="utf-8", errors="replace").read().splitlines()[int(match[2]) - 1]
                    if not path.lower().startswith(ROOT.lower() + os.sep) or REGISTERED.match(text):
                        continue
                    uses[os.path.relpath(path, ROOT)].add((int(match[2]), text.strip()))
                elif OTHER.match(line):
                    others.add(line.strip())
    for path in sorted(uses):
        for number, text in sorted(uses[path]):
            print(f"{path}:{number}: {text[:110]}")
    for line in sorted(others)[:20]:
        print("other:", line[:200])
    print(f"{len(jobs)} files, {sum(map(len, uses.values()))} uses in {len(uses)} files, {len(others)} other errors, "
          f"{time.time() - started:.0f} s")
    return 0 if not uses and not others else 1


if __name__ == "__main__":
    sys.exit(main())
