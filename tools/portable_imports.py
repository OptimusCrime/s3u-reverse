#!/usr/bin/env python3
"""Which functions from outside does the portable program's own code call? Read from its compiled objects.

    python tools/portable_imports.py [--list]

After tools/build_clang.py --portable; a few seconds. Everything must come from the C and C++ library:
a name Windows' import libraries define (kernel32, user32, gdi32, ...) is an error. (src/platform/sockets.cpp,
with its few lines per system, and SDL are libraries of their own and not looked at.) Exit code 0 when all is well.
"""
import argparse
import collections
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import x64_survey  # noqa: E402

NM = os.path.join(os.path.dirname(x64_survey.CLANG), "llvm-nm.exe")
OBJECTS = os.path.join(ROOT, "build", "portable", "src", "s3re", "CMakeFiles", "s3re.dir")
LIBRARIES = ("kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "winmm", "ws2_32", "rpcrt4", "dsound",
             "ddraw", "dinput", "dxguid", "uuid", "version", "comctl32", "ntdll", "iphlpapi")


def symbols(files: list[str]) -> list[tuple[str, str, str]]:
    """(file, kind, name)"""
    out = []
    for start in range(0, len(files), 60):
        text = subprocess.run([NM, "-A", *files[start:start + 60]], capture_output=True, text=True).stdout
        out += re.findall(r"^(.*?\.(?:obj|lib)[^\s]*):\s*(?:[0-9a-f]+)?\s*([A-Za-z])\s+(\S+)", text, re.M | re.I)
    return out


def windows_names() -> set[str]:
    folders = [f for f in x64_survey.environment().get("LIB", "").split(";") if f]
    names, found = set(), 0
    for library in LIBRARIES:
        for folder in folders:
            path = os.path.join(folder, library + ".lib")
            if os.path.exists(path):
                names |= {name.removeprefix("__imp_") for _, kind, name in symbols([path]) if kind != "U"}
                found += 1
                break
    if found < 10 or "CreateFileA" not in names:
        sys.exit("Windows' import libraries not found")
    return names


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--list", action="store_true", help="also list the names taken from the C and C++ library")
    args = parser.parse_args()
    files = glob.glob(os.path.join(OBJECTS, "**", "*.obj"), recursive=True)
    if len(files) < 500:
        sys.exit("no objects: python tools/build_clang.py --portable")
    defined, wanted = set(), collections.defaultdict(set)
    for path, kind, name in symbols(files):
        if kind == "U":
            wanted[name.removeprefix("__imp_")].add(os.path.relpath(path, OBJECTS))
        else:
            defined.add(name)
    outside = {name: where for name, where in wanted.items() if name not in defined}
    bad = sorted(set(outside) & windows_names())
    for name in bad:
        print(f"{name}: {', '.join(sorted(outside[name])[:3])}")
    if args.list:
        print(*sorted(n for n in outside if n not in bad and not n.startswith("?")), sep="\n")
    print(f"{len(files)} objects, {len(bad)} functions of Windows called")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
