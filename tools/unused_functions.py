#!/usr/bin/env python3
"""Lists the functions of the program that nothing reaches.

python tools/build_clang.py --check unused && python tools/unused_functions.py [FILTER]

The build is without optimization, so that no function disappears into its callers, and each function is a section of its
own, which the linker leaves out when nothing refers to it. What our object files define and the program's map doesn't
list is therefore unused, also when other unused functions call it. A virtual function counts as used while its class
is constructed somewhere.
"""

from __future__ import annotations

import glob
import os
import re
import subprocess
import sys

import compiler

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build", "portable-unused")


def main() -> int:
    wanted = sys.argv[1] if len(sys.argv) > 1 else ""
    tools = os.path.join(os.path.dirname(compiler.CLANG).replace("\\Llvm\\bin", "\\Llvm\\x64\\bin"))
    with open(os.path.join(BUILD, "bin", "s3re.map"), encoding="utf-8", errors="replace") as f:
        used = set(re.findall(r"^ [0-9a-f]{4}:[0-9a-f]{8} +(\S+)", f.read(), re.M))
    objects = glob.glob(os.path.join(BUILD, "src", "s3re", "CMakeFiles", "s3re.dir", "**", "*.obj"), recursive=True)
    unused: dict[str, set[str]] = {}
    listing = os.path.join(BUILD, "objects.txt")
    with open(listing, "w", encoding="utf-8") as f:
        f.writelines(f'"{path.replace(chr(92), "/")}"\n' for path in objects)
    names = subprocess.run([os.path.join(tools, "llvm-nm.exe"), "--defined-only", "-A", "@" + listing], capture_output=True,
                           text=True, encoding="utf-8", errors="replace", check=True).stdout
    for line in names.splitlines():
        match = re.match(r"(.*\.obj): *[0-9a-f]+ ([Tt]) (\S+)$", line)
        if match and match[3] not in used and "s3re" in match[3]:
            file = re.sub(r"^.*s3re\.dir[\\/]|\.obj$", "", match[1]).replace("\\", "/")
            unused.setdefault(match[3], set()).add(file)
    symbols = sorted(unused)
    count = 0
    for symbol in symbols:
        if re.match(r"\?(dtor|catch)\$", symbol):
            continue  # (a part of a function: what an exception does in it)
        files = sorted(unused[symbol])
        # (Only the function's own name, up to the first @@, says whose it is: std:: after it is a result's or parameter's.)
        if symbol.startswith("??$") or "?$" in symbol.split("@")[0] or f"{symbol.split('@@')[0]}@".endswith("@std@"):
            continue  # (a template, or a function of the standard library)
        text = f"{files[0]}{' +%d' % (len(files) - 1) if len(files) > 1 else ''}: {symbol}"
        if wanted in text:
            print(text)
            count += 1
    print(f"{count} unused functions ({len(used)} symbols in the program)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
