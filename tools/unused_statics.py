"""Finds the static objects of S3.EXE that nothing uses: header constants
(strings, ratios) the compiler repeated in every source file, with a static
initializer and a destructor but no reader. The direct build leaves their
initializers out (standalone stage 3, step 8; tools/static_inits.py gen
marks them in static_init_table.cpp).

An object counts as used if any of these holds (doubt keeps it):
  - four bytes anywhere in S3.EXE's code outside the registered stubs, at
    any alignment, hold an address inside it (strings are 16 bytes, ratios
    4; other objects reach up to the next static object);
  - a dword of S3.EXE's data sections does;
  - our code outside the stubs names such an address;
  - the initializer of a used object reads it.
REVIEWED lists the matches found to be coincidences by hand.

Usage:
  python tools/unused_statics.py gen     write re/unused_statics.txt
"""

from __future__ import annotations

import bisect
import csv
import glob
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "s3re")
EXE = os.path.join(ROOT, "Settlers3Ultimate", "S3.EXE")
OUT = os.path.join(ROOT, "re", "unused_statics.txt")
DATA_BEGIN, DATA_END = 0x695970, 0x7ED000  # after the initializer table
IMAGE_BASE = 0x400000
# Objects the search finds "users" for that are coincidences (checked
# 2026-12-15: no instruction operand in the disassembly refers to them).
REVIEWED = {
    0x7A77E8: "bytes inside instructions (0x5d31d4, 0x604304)",
    0x7A82E0: "bytes inside an instruction (0x6042f9)",
    0x7A88E0: "bytes inside an instruction (0x4f1775)",
    0x7A95E8: "bytes inside an instruction (0x5a53c6)",
    0x7AA5E0: "bytes inside an instruction (0x4d0366)",
    0x7AABE0: "bytes inside an instruction (0x460820)",
    0x7AB0B0: "picture or table data 0x751288",
    0x7ABD00: "bytes inside an instruction (0x4d562c)",
    0x7E0058: "constant data 0x691650",
    0x7E0128: "bytes inside an instruction (0x4ef460)",
    0x7E02E0: "bytes inside an instruction (0x621cbb)",
    0x7E13E0: "bytes inside an instruction (0x5d23e8)",
    0x7E16F0: "picture or table data 0x74dca0",
    0x7E19E8: "bytes inside an instruction (0x622fdb)",
    0x7E24E0: "picture or table data 0x7909c0",
    0x7E27E0: "bytes inside an instruction (0x5b6ca4)",
    0x7E2C30: "bytes inside an instruction (0x4c7903)",
    0x7A8380: "a field's offset in the world object (CheckGameEnd 0x512741)",
    0x7E7B68: "the end of loops over g_aiCatapultVectors (0x55b81b, 0x55b926, 0x55ba3d, 0x593478)",
    0x7E33F8: "an AI::WrappedPos that is only constructed (no operand refers to it)",
}
# Generated files that list every address, and the stubs' declarations.
NOT_USERS = ("game_variables.cpp", "data_pointers.cpp", "static_stub_decls.h")


# What each kind of initializer constructs: a std::string or a float.
OBJECT_BYTES = {"StringFromChars": 16, "ConcatInit": 16, "FloatRatio": 4}


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def sections():
    with open(EXE, "rb") as f:
        exe = f.read()
    pe = struct.unpack_from("<I", exe, 0x3C)[0]
    count = struct.unpack_from("<H", exe, pe + 6)[0]
    table = pe + 24 + struct.unpack_from("<H", exe, pe + 20)[0]
    for k in range(count):
        name = exe[table + 40 * k:table + 40 * k + 8].rstrip(b"\0").decode()
        _, address, size, offset = struct.unpack_from("<4I", exe, table + 40 * k + 8)
        yield name, IMAGE_BASE + address, exe[offset:offset + size]


def static_objects(stub_text):
    """The objects the StaticInit_* functions construct: {address: the
    static data addresses its initializer reads}, {address: size if known}."""
    operands, sizes = {}, {}
    for line in stub_text.splitlines():
        initializer = re.search(r"__cdecl StaticInit_([0-9a-f]+)\(\) \{ (?:return )?(\w*)", line)
        if not initializer:
            continue
        target = int(initializer.group(1), 16)
        addresses = {int(x, 16) for x in re.findall(r"S3RE_DATA\((0x[0-9a-fA-F]+)\)", line)}
        if target in addresses:
            operands.setdefault(target, set()).update(
                a for a in addresses if a != target and DATA_BEGIN <= a < DATA_END)
            if initializer.group(2) in OBJECT_BYTES:
                sizes[target] = OBJECT_BYTES[initializer.group(2)]
    return operands, sizes


def unused():
    stub_files = glob.glob(os.path.join(SRC, "msvc6", "static_*.cpp"))
    stub_text = "\n".join(read(path) for path in stub_files)
    operands, sizes = static_objects(stub_text)
    ordered = sorted(operands)
    low, high = ordered[0], DATA_END

    def owner(address):
        """The object the address is in, or None."""
        start = ordered[bisect.bisect_right(ordered, address) - 1]
        return start if address - start < sizes.get(start, DATA_END) else None

    stubs = {int(x, 16) for x in re.findall(r"S3RE_HOOK\((0x[0-9a-fA-F]+)", stub_text)}
    with open(os.path.join(ROOT, "re", "functions.csv"), encoding="utf-8", newline="") as f:
        functions = sorted(int(row["address"], 16) for row in csv.DictReader(f))

    used = set()
    for name, begin, data in sections():
        if name not in (".text", ".rdata", ".data"):
            continue
        for at in range(0, len(data) - 3, 1 if name == ".text" else 4):
            if data[at + 3] != 0:  # every address is 0x00......
                continue
            value = int.from_bytes(data[at:at + 4], "little")
            if not low <= value < high:
                continue
            if name == ".text":
                k = bisect.bisect_right(functions, begin + at) - 1
                if k >= 0 and functions[k] in stubs:
                    continue
            used.add(owner(value))

    for path in glob.glob(os.path.join(SRC, "**", "*.*"), recursive=True):
        if path in stub_files or os.path.basename(path) in NOT_USERS or not path.endswith((".cpp", ".h")):
            continue
        for x in re.findall(r"\b0x0*([67][0-9a-fA-F]{5})\b", read(path)):
            if low <= int(x, 16) < high:
                used.add(owner(int(x, 16)))

    used -= {None, *REVIEWED}
    pending = list(used)
    while pending:
        for operand in operands[pending.pop()]:
            source = owner(operand) if operand >= low else None
            if source is not None and source not in used:
                used.add(source)
                pending.append(source)
    return ordered, [a for a in ordered if a not in used]


def load():
    """The committed list, as a set of addresses."""
    return {int(line, 16) for line in read(OUT).splitlines() if line.startswith("0x")}


def main():
    if sys.argv[1:] != ["gen"]:
        print(__doc__)
        return 2
    objects, result = unused()
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Generated by tools/unused_statics.py gen: S3.EXE's static objects\n"
                "# without a user (the direct build does not construct them).\n")
        f.writelines(f"0x{a:06x}\n" for a in result)
    print(f"{len(objects)} static objects, {len(result)} without a user")
    return 0


if __name__ == "__main__":
    sys.exit(main())
