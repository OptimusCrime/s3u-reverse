#!/usr/bin/env python3
"""Checks src/portable (our stand-ins for the Windows headers, docs/portable_plan.md)
against the real headers: every constant's value and every structure's size and
fields. Compiles generated static_asserts with Visual Studio's compiler, 64-bit
(the sizes in 32 bits follow from the same declarations).

python tools/portable_headers.py [--keep]
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys

import x64_survey

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORTABLE = os.path.join(ROOT, "src", "portable")
HEADERS = ("windows.h", "mmsystem.h", "dinput.h", "shellapi.h")
OPAQUE = {"_CONTEXT"}  # only passed on: not the real layout


def assertions(text: str) -> list[str]:
    """static_asserts that hold when the real headers agree with this text."""
    out = []
    for name, value in re.findall(r"^constexpr \w+ (\w+) = (.+?);", text, re.M):
        out.append(f'static_assert(static_cast<long long>({name}) == static_cast<long long>({value}), "{name}");')
    for name, value in re.findall(r"^#define (EXCEPTION_\w+) (\d+)$", text, re.M):
        out.append(f'static_assert({name} == {value}, "{name}");')
    packing = 0
    for line, name, body in re.findall(r"^(#pragma pack\(\w+(?:, \d)?\))|^struct (\w+) \{\n(.*?)^\};", text, re.M | re.S):
        if line:
            packing = 1 if "push" in line else 0
            continue
        if "virtual" in body or name in OPAQUE:
            continue
        fields = re.findall(r"(\w+)(?:\[\w+\])?;", body)
        ours = f"Ours_{name}"
        lines = re.sub(r"\b" + name + r"\b", ours, body)
        out.append(f"#pragma pack(push, {packing or 8})\nstruct {ours} {{\n{lines}}};\n#pragma pack(pop)")
        out.append(f'static_assert(sizeof({ours}) == sizeof({name}), "{name}");')
        out += [f'static_assert(offsetof({ours}, {f}) == offsetof({name}, {f}) && '
                f'sizeof({ours}::{f}) == sizeof({name}::{f}), "{name}::{f}");' for f in fields]
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--keep", action="store_true", help="keep build/portable_headers.cpp")
    args = parser.parse_args()
    lines = ["#define DIRECTINPUT_VERSION 0x0300", "#include <winsock2.h>", "#include <windows.h>",
             "#include <mmsystem.h>", "#include <dinput.h>", "#include <shellapi.h>", "#include <cstddef>", "#include <cstdint>"]
    for header in HEADERS:
        lines += assertions(open(os.path.join(PORTABLE, header), encoding="utf-8").read())
    source = os.path.join(ROOT, "build", "portable_headers.cpp")
    with open(source, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    run = subprocess.run(["cl", "/nologo", "/std:c++20", "/Zs", "/DNOMINMAX", source], env=x64_survey.environment(),
                         capture_output=True, text=True, shell=True)
    for line in run.stdout.splitlines():
        if "error" in line:
            print(re.sub(r"^.*?portable_headers\.cpp", "", line))
    count = sum(line.startswith("static_assert") for line in lines)
    print(f"{count} values, sizes and fields compared: {'all as in Windows' if run.returncode == 0 else 'DIFFERENT'}")
    if not args.keep and run.returncode == 0:
        os.remove(source)
    return run.returncode


if __name__ == "__main__":
    sys.exit(main())
