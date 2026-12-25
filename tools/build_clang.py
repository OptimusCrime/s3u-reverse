#!/usr/bin/env python3
"""Build the 64-bit program with clang instead of Microsoft's compiler (still for
Windows; step 1 of docs/portable_plan.md): build/x64-clang/bin/Release/s3re.exe.

python tools/build_clang.py [--jobs 10] [--configure]

Uses the clang and Ninja that come with Visual Studio. The errors are printed;
everything goes to build/log-x64-clang.txt.
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import time

import x64_survey

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CMAKE = (r"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions"
         r"\Microsoft\CMake")
BUILD = os.path.join(ROOT, "build", "x64-clang")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--jobs", type=int, default=10)
    parser.add_argument("--configure", action="store_true", help="run CMake's configuration again")
    args = parser.parse_args()
    clang = x64_survey.CLANG.replace("\\", "/").replace("/Llvm/bin/", "/Llvm/x64/bin/")
    ninja = os.path.join(CMAKE, "Ninja", "ninja.exe")
    cmake = os.path.join(CMAKE, "CMake", "bin", "cmake.exe")
    commands = []
    if args.configure or not os.path.exists(os.path.join(BUILD, "build.ninja")):
        commands.append(f'"{cmake}" -S "{ROOT}" -B "{BUILD}" -G Ninja -DCMAKE_MAKE_PROGRAM="{ninja}" '
                        f'-DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="{clang}" -DCMAKE_C_COMPILER="{clang}" '
                        "-DS3RE_DIRECT_CALLS=ON -DS3RE_HIGH_ADDRESSES=ON")
    commands.append(f'"{ninja}" -C "{BUILD}" -j {args.jobs} -k 0')
    os.makedirs(BUILD, exist_ok=True)
    script = os.path.join(BUILD, "build.bat")
    with open(script, "w", encoding="ascii") as f:
        f.write(f'@call "{x64_survey.VCVARS}" >nul\n' + "".join(f"{c}\n@if errorlevel 1 exit /b 1\n" for c in commands))
    start = time.time()
    log = os.path.join(ROOT, "build", "log-x64-clang.txt")
    with open(log, "w", encoding="utf-8") as f:
        code = subprocess.run(["cmd", "/c", script], stdout=f, stderr=subprocess.STDOUT).returncode
    text = open(log, encoding="utf-8", errors="replace").read()
    errors = sorted(set(re.findall(r"^.*(?:error:|error LNK|undefined symbol|CMake Error|ninja: error).*$", text, re.M)))
    for line in errors[:40]:
        print(line[:260])
    print(f"exit {code}, {len(errors)} different errors, {time.time() - start:.0f} s; log build/log-x64-clang.txt")
    return code


if __name__ == "__main__":
    sys.exit(main())
