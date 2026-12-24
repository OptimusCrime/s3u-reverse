"""Compile the direct build's files with the 64-bit compiler and count what
does not fit yet (docs/64bit_plan.md).

Syntax check only (/Zs), nothing is written but the report. Pointers cut to
32 bits (C4302, C4311, C4312) and layout changes are errors here.

  python tools/x64_survey.py [filter ...] [--jobs 8] [--top 30]

A filter is a part of a path under src/s3re. The full list goes to
build/x64-survey.txt (one line per message, each message once).
"""

import argparse
import collections
import concurrent.futures
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = os.path.join(ROOT, "src", "s3re")
VCVARS = (r"C:\Program Files\Microsoft Visual Studio\18\Community"
          r"\VC\Auxiliary\Build\vcvars64.bat")
FLAGS = ["/nologo", "/Zs", "/std:c++20", "/permissive-", "/EHsc", "/W4", "/utf-8", "/MT", "/O2", "/wd4505",
         "/we4302", "/we4311", "/we4312", "/we4244", "/we4267", "/we4717", "/we4150",
         "/DS3RE_DIRECT_CALLS=1", "/DS3RE_WITH_TESTS=0", "/DUNICODE", "/D_UNICODE", "/DWIN32_LEAN_AND_MEAN",
         "/DNOMINMAX", "/DNDEBUG", '/DS3RE_DEFAULT_GAME_DIR=L""']
MESSAGE = re.compile(r"^(.*?)\((\d+)(?:,\d+)?\)\s*: (?:fatal )?(error|warning) (C\d+): (.*)$")


def environment():
    text = subprocess.run(f'"{VCVARS}" >nul && set', shell=True, capture_output=True, text=True, check=True).stdout
    return dict(line.split("=", 1) for line in text.splitlines() if "=" in line)


def direct_sources():
    """The .cpp files of the direct build, from CMakeLists.txt."""
    text = open(os.path.join(SOURCES, "CMakeLists.txt"), encoding="utf-8").read()
    block = text[text.index("set(S3RE_SOURCES"):]
    block = block[:block.index("\n)")]
    names = re.findall(r"^\s+([\w/]+\.cpp)", block, re.M)
    return [n for n in names if not n.endswith("_tests.cpp") and not n.startswith("test/")]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("filters", nargs="*")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--top", type=int, default=30)
    args = parser.parse_args()
    names = [n for n in direct_sources() if not args.filters or any(f in n for f in args.filters)]
    env = environment()
    includes = [f"/I{SOURCES}", f"/I{os.path.dirname(SOURCES)}"]
    for sub in ("x86-direct", "x86"):
        deps = os.path.join(ROOT, "build", sub, "_deps")
        if os.path.isdir(deps):
            includes += [f"/I{os.path.join(deps, d, s)}" for d in os.listdir(deps) for s in ("", "src")]
            break
    cl = next(os.path.join(p, "cl.exe") for p in env.get("PATH", env.get("Path", "")).split(";")
              if os.path.isfile(os.path.join(p, "cl.exe")))

    def compile_one(name):
        run = subprocess.run([cl, *FLAGS, *includes, os.path.join(SOURCES, name)], env=env, capture_output=True,
                             text=True, errors="replace")
        return name, run.returncode, run.stdout + run.stderr

    started = time.time()
    seen, clean, codes = {}, 0, collections.Counter()
    where = collections.Counter()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for name, code, output in pool.map(compile_one, names):
            clean += code == 0
            for line in output.splitlines():
                m = MESSAGE.match(line.strip())
                if not m:
                    continue
                path = os.path.relpath(m[1], SOURCES).replace("\\", "/")
                key = (path, int(m[2]), m[4], m[5])
                if key not in seen:
                    seen[key] = m[3]
                    codes[(m[3], m[4])] += 1
                    if m[3] == "error":
                        where[path] += 1
    with open(os.path.join(ROOT, "build", "x64-survey.txt"), "w", encoding="utf-8") as out:
        for (path, line, code, text), kind in sorted(seen.items()):
            out.write(f"{path}({line}): {kind} {code}: {text}\n")
    for (kind, code), count in codes.most_common(args.top):
        sample = next(t for (p, l, c, t), k in seen.items() if c == code and k == kind)
        print(f"{count:6} {kind} {code}  {sample[:120]}")
    print("files with most errors:")
    for path, count in where.most_common(args.top):
        print(f"{count:6} {path}")
    print(f"{clean} of {len(names)} files compile as 64-bit; {sum(where.values())} different errors in "
          f"{len(where)} files ({time.time() - started:.0f} s)")
    return 0 if clean == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
