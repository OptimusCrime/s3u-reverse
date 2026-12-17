"""Which functions' machine code differs between two builds.

A cleanup that only changes types should leave the machine code alone; this
shows where it didn't, so only those functions need a closer look or a test.

  python tools/code_diff.py save              keep the current direct build as the reference
  python tools/code_diff.py [--list N]        compare the current build with it
  python tools/code_diff.py --tests           only print a filter for s3re_launcher --test: the
                                              in-process tests of the files whose code differs
  ... --build DIR                             another build (default build/x86-direct/bin/Release:
                                              s3re.exe, which has no test code in it)

Addresses are compared as symbol names and names without their types
(tools/emutest/changed.py, CodeFingerprints), so moved code and new
parameter types don't count. The compiler may still order or inline code
differently after a harmless change: "changed" means "look", not "wrong".
"""

from __future__ import annotations

import argparse
import glob
import json
import os
import re
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "emutest"))
import changed  # noqa: E402

REFERENCE = os.path.join(ROOT, "build", "code_diff_reference.json")


def digests(build: str) -> dict[str, list[str]]:
    """object file: short name -> the digests of the symbols of that name."""
    program = next(p for p in (os.path.join(build, n) for n in ("s3re.exe", "s3re.dll")) if os.path.exists(p))
    code = changed.CodeFingerprints(program, os.path.join(build, "s3re.map"))
    if not code.relocations:
        # s3re.exe is linked without relocations: every 32-bit value in the
        # code that lies inside the image is taken for an address
        high = code.base + len(code.image)
        for low, end in code.text:
            part = bytes(code.image[low - code.base:end - code.base])
            for start in range(4):
                words = memoryview(part[start:start + (len(part) - start) // 4 * 4]).cast("I")
                code.relocations += [low + start + 4 * i for i, w in enumerate(words) if code.base <= w < high]
        code.relocations.sort()
    result: dict[str, list[str]] = {}
    for address, (name, obj) in code.symbols.items():
        if code.own(obj) and code._in_text(address) and "s3re_hook_registrar" not in name:
            short = changed.base_name(changed.stable_name(name))
            result.setdefault(f"{obj} {short}", []).append(code.digest(address)[0])
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", nargs="?", choices=["save", "compare"], default="compare")
    parser.add_argument("--build", default=os.path.join(ROOT, "build", "x86-direct", "bin", "Release"))
    parser.add_argument("--list", type=int, default=60, metavar="N")
    parser.add_argument("--tests", action="store_true")
    args = parser.parse_args()
    now = digests(args.build)
    if args.command == "save":
        with open(REFERENCE, "w", encoding="utf-8") as f:
            json.dump(now, f)
        print(f"saved {len(now)} functions as the reference")
        return 0
    old = json.load(open(REFERENCE, encoding="utf-8"))
    differ = sorted(k for k in old.keys() & now.keys() if Counter(old[k]) != Counter(now[k]))
    if args.tests:
        objects = {re.sub(r"_tests?$", "", k.split(".obj")[0]) for k in differ}
        names: set[str] = set()
        for path in glob.glob(os.path.join(ROOT, "src", "s3re", "**", "*.cpp"), recursive=True):
            if re.sub(r"_tests?$", "", os.path.basename(path)[:-4]).lower() in objects:
                names.update(re.findall(r"S3RE_TEST\((\w+)\)", open(path, encoding="utf-8").read()))
        print("|".join(sorted(names)))
        return 0
    gone, new = sorted(old.keys() - now.keys()), sorted(now.keys() - old.keys())
    print(f"{len(now)} functions: {len(differ)} with other machine code, {len(new)} new, {len(gone)} gone")
    for title, keys in (("changed", differ), ("new", new), ("gone", gone)):
        for key in keys[:args.list]:
            print(f"  {title:8}{key}")
        if len(keys) > args.list:
            print(f"  ... {len(keys) - args.list} more {title}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
