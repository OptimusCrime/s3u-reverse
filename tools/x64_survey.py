"""Compile the direct build's files with the 64-bit compiler and count what
does not fit yet (docs/64bit_plan.md).

Syntax check only (/Zs), nothing is written but the report. Pointers cut to
32 bits (C4302, C4311, C4312) and layout changes are errors here.

  python tools/x64_survey.py [filter ...] [--jobs 8] [--top 30]

A filter is a part of a path under src/s3re. The full list goes to
build/x64-survey.txt (one line per message, each message once).

A file is compiled again only when it, one of the project's headers it
includes, the flags or the compiler changed (build/x64-survey-cache.json; --all
compiles everything). `--record` (without a filter) writes the counts into
docs/x64_progress.json, which tools/progress.py shows on the 64-bit tab.
"""

import argparse
import collections
import concurrent.futures
import contextlib
import datetime
import hashlib
import io
import json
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
INCLUDE = "Note: including file:"
RECORD = os.path.join(ROOT, "docs", "x64_progress.json")
MESSAGE = re.compile(r"^(.*?)\((\d+)(?:,\d+)?\)\s*: (?:fatal )?(error|warning)(?: (C\d+))?\s*: (.*)$")
CLANG = (r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\bin\clang-cl.exe")
CLANG_FLAGS = ["-m64", "-w", "-ferror-limit=0"]  # only what clang refuses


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


class Results:
    """What each file's last compile said, valid while its inputs are the same."""

    def __init__(self, key, use, cache):
        self.key, self.hashes, self.files, self.cache = key, {}, {}, cache
        if use:
            with contextlib.suppress(OSError, ValueError):
                stored = json.load(open(self.cache, encoding="utf-8"))
                if stored["key"] == key:
                    self.files = stored["files"]

    def hash(self, path):
        if path not in self.hashes:
            try:
                self.hashes[path] = hashlib.sha1(open(path, "rb").read()).hexdigest()
            except OSError:
                self.hashes[path] = "missing"
        return self.hashes[path]

    def get(self, name):
        entry = self.files.get(name)
        if entry and all(self.hash(path) == value for path, value in entry["inputs"].items()):
            return entry["code"], entry["output"]
        return None

    def put(self, name, code, output, inputs):
        self.files[name] = {"code": code, "output": output, "inputs": {path: self.hash(path) for path in inputs}}

    def save(self):
        with open(self.cache, "w", encoding="utf-8") as out:
            json.dump({"key": self.key, "files": self.files}, out)


def record(clean, files):
    """Today's point in docs/x64_progress.json (a later one of the day replaces it)."""
    import x64_cuts
    with contextlib.redirect_stdout(io.StringIO()) as listing:
        x64_cuts.main([])
    cuts = int(listing.getvalue().strip().splitlines()[-1].split()[0])
    data = json.load(open(RECORD, encoding="utf-8"))
    today = datetime.date.today().isoformat()
    data["points"] = [p for p in data["points"] if p["date"] != today or p.get("start")]
    data["points"].append({"date": today, "compile": clean, "files": files, "cuts": cuts})
    with open(RECORD, "w", encoding="utf-8", newline="\n") as out:
        json.dump(data, out, indent=2)
        out.write("\n")
    print(f"recorded: {clean} of {files} files, {cuts} cut addresses")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("filters", nargs="*")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--top", type=int, default=30)
    parser.add_argument("--all", action="store_true", help="compile every file, also those that did not change")
    parser.add_argument("--clang", action="store_true",
                        help="with clang (still for Windows): what the compiler macOS uses refuses; "
                             "the list goes to build/clang-survey.txt")
    parser.add_argument("--record", action="store_true", help="write the counts into docs/x64_progress.json")
    parser.add_argument("--no-windows", action="store_true",
                        help="with clang and src/portable instead of the Windows headers: "
                             "what a file still takes from Windows; the list goes to build/no-windows-survey.txt")
    args = parser.parse_args()
    if args.record and (args.clang or args.no_windows):
        parser.error("--record is for the Microsoft compiler")
    if args.record and args.filters:
        parser.error("--record needs the whole survey, no filter")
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

    flags, report = FLAGS, "x64-survey"
    if args.clang or args.no_windows:
        cl, report = CLANG, "clang-survey"
        if args.no_windows:
            report = "no-windows-survey"
            includes.insert(0, "/I" + os.path.join(ROOT, "src", "portable"))
        flags = [f for f in FLAGS if not f.startswith(("/w", "/W"))] + CLANG_FLAGS
    cache = os.path.join(ROOT, "build", report + "-cache.json")
    results = Results(hashlib.sha1(repr((flags, includes, cl)).encode()).hexdigest(), not args.all, cache)
    sources = os.path.normcase(os.path.join(ROOT, "src"))

    def compile_one(name):
        known = results.get(name)
        if known:
            return name, *known
        run = subprocess.run([cl, *flags, "/showIncludes", *includes, os.path.join(SOURCES, name)], env=env, capture_output=True,
                             text=True, errors="replace")
        path = os.path.join(SOURCES, name)
        inputs, output = {path}, []
        for line in (run.stdout + run.stderr).splitlines():
            if line.startswith(INCLUDE):
                header = os.path.normpath(line[len(INCLUDE):].strip())
                if os.path.normcase(header).startswith(sources):
                    inputs.add(header)
            else:
                output.append(line)
        output = "\n".join(output)
        results.put(name, run.returncode, output, inputs)
        return name, run.returncode, output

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
    results.save()
    with open(os.path.join(ROOT, "build", report + ".txt"), "w", encoding="utf-8") as out:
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
    if args.record:
        record(clean, len(names))
    return 0 if clean == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
