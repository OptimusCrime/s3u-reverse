#!/usr/bin/env python3
"""Compares the memory layout of every class of ours between two source trees.

    git worktree add ../before <commit>      (or any copy of src/)
    python tools/struct_layouts.py ../before . [--x64] [--injected] [--jobs N] [FILE.cpp ...]

The compiler prints each class's layout (/d1reportAllClassLayout); the classes whose
members or size differ are listed. In 32-bit no class may change without a reason: the
layouts are the original's. --x64: the 64-bit compiler; --injected: the files and flags
of the injected build, tests included (default: the direct build's). Static checks are
switched off, so that a failing one does not hide the rest. About 2 minutes.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import x64_survey  # noqa: E402

CLASS = re.compile(r"class (.+?)\s+size\((\d+)\):")
ANONYMOUS = re.compile(r"\?A0x\w+@")


def layouts_of(output):
    found, name, body = {}, None, []
    for line in output.splitlines() + [""]:
        m = CLASS.match(line)
        if m:
            name, body = m[1] if "s3re" in m[1] and not m[1].startswith("std::") else None, [m[2]]
        elif name and not line.strip():
            found.setdefault(name, "\n".join(body))
            name = None
        elif name and "|" in line and "alignment member" not in line:
            body.append(ANONYMOUS.sub("", line.strip()))
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("before")
    parser.add_argument("after")
    parser.add_argument("files", nargs="*")
    parser.add_argument("--x64", action="store_true")
    parser.add_argument("--injected", action="store_true")
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    if not args.x64:
        x64_survey.VCVARS = x64_survey.VCVARS.replace("vcvars64", "vcvars32")
    env = x64_survey.environment()
    cl = next(os.path.join(p, "cl.exe") for p in env.get("PATH", env.get("Path", "")).split(";")
              if os.path.isfile(os.path.join(p, "cl.exe")))
    flags = [f for f in x64_survey.FLAGS if not f.startswith(("/we", "/W4"))] + ["/w", "/d1reportAllClassLayout"]
    if args.injected:
        flags = [f for f in flags if not f.startswith(("/DS3RE_DIRECT", "/DS3RE_WITH_TESTS"))] + ["/DS3RE_WITH_TESTS=1"]
    deps = next(d for d in (os.path.join(ROOT, "build", b, "_deps") for b in ("x86-direct", "x86")) if os.path.isdir(d))
    flags += [f"/I{os.path.join(deps, d, s)}" for d in os.listdir(deps) for s in ("", "src")]

    def tree(root, no_checks):
        sources = os.path.join(os.path.abspath(root), "src", "s3re")
        names = args.files or ([os.path.relpath(os.path.join(d, f), sources) for d, _, files in os.walk(sources)
                                for f in files if f.endswith(".cpp")] if args.injected else x64_survey.direct_sources())
        includes = [f"/I{sources}", f"/I{os.path.dirname(sources)}", "/FI" + no_checks]

        def one(name):
            run = subprocess.run([cl, *flags, *includes, os.path.join(sources, name)], env=env, capture_output=True,
                                 text=True, errors="replace")
            return name, run.returncode, layouts_of(run.stdout)

        found, failed = {}, []
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            for name, code, layouts in pool.map(one, names):
                failed += [name] if code else []
                for key, value in layouts.items():
                    found.setdefault(key, value)
        print(f"{root}: {len(found)} classes, {len(failed)} files do not compile {failed[:5]}", flush=True)
        return found, failed

    with tempfile.TemporaryDirectory() as folder:
        no_checks = os.path.join(folder, "no_checks.h")
        with open(no_checks, "w", encoding="utf-8") as out:
            out.write("#define _ALLOW_KEYWORD_MACROS\n#define static_assert(...)\n")
        (before, failed_before), (after, failed_after) = tree(args.before, no_checks), tree(args.after, no_checks)
    changed = [k for k in before if k in after and before[k] != after[k]]
    for name in changed:
        a, b = before[name].split("\n"), after[name].split("\n")
        first = next((f"{x!r} / {y!r}" for x, y in zip(a[1:], b[1:]) if x != y), "more or fewer members")
        print(f"  {name}: size {a[0]} / {b[0]}; {first}".replace("\\t", " "))
    print(f"{len(changed)} classes differ, {len(before.keys() - after.keys())} gone, {len(after.keys() - before.keys())} new")
    return 1 if changed or failed_before or failed_after else 0


if __name__ == "__main__":
    sys.exit(main())
