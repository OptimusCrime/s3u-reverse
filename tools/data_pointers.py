#!/usr/bin/env python3
"""The pointers stored in S3.EXE's data (standalone stage 3, step 5).

S3.EXE has no relocations, so nothing says which words of its .rdata and
.data are addresses. In the direct build our copies of those sections
(game/global_access.h, host/our_data.cpp) still hold S3.EXE's addresses
where the original stored pointers; the host rewrites them at startup
(host/data_pointers.cpp: to our copies, or for code to the function the
host's jump at that address goes to). This tool decides which words are
pointers.

A word counts when its value lies in S3.EXE's image and one of these holds:
  - it is a field of a structure the compiler made whose layout is known:
    vtables (the RTTI locator before each, the slots), RTTI locators,
    class hierarchy descriptors, base class arrays and descriptors, the
    exception tables (function infos, unwind and try-block maps, catch
    handlers, throw infos, catchable type arrays and types);
  - its target is the start of something known: a function
    (re/functions.csv), a global or table (re/globals.csv), one of those
    structures, or a string (NUL before it, printable text up to a NUL).
Never a word that continues a text (the printable bytes before it and its
own, up to a NUL, make 4 or more characters: "...@@@@" reads as
0x00404040), nor the import directory at the end of .rdata. Never a word
inside data that holds no pointers: a global whose type in
re/globals.csv is a char, integer, float or byte array (the embedded
ProtectCD image, the CRT's tables...), or a text (texts.h, wide texts
included); but such an array whose every word points at a function or a
string is a pointer table (the sprite blitters' span tables g_shadeSpans
and g_maskedSpans, the CRT's day and month names g_crtLcTimeC).

Words whose value points into the middle of a function (the exception
tables' funclets and catch blocks: dead now, no original function runs)
are left out: the host has no function to send them to.

Usage:
  python tools/data_pointers.py report        counts by kind, the unexplained words
  python tools/data_pointers.py gen           write src/s3re/host/data_pointers.cpp and code_targets.cpp
  python tools/data_pointers.py check         exit 1 if gen would change it
"""

from __future__ import annotations

import bisect
import collections
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from trivial import load_image  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "src", "s3re", "host", "data_pointers.cpp")
CODE_OUT = os.path.join(ROOT, "src", "s3re", "host", "code_targets.cpp")

# A function registered for an original address (hooks.h, host/host_mode.h).
REGISTERED_RE = re.compile(r"\bS3RE_(?:HOOK\w*|HOST_CRT|PASSTHROUGH)\(\s*(0x[0-9a-fA-F]+)\s*,")
TEXT = (0x401000, 0x6547F6)
RDATA = (0x655000, 0x691B36)
DATA = (0x692000, 0x7EAAC8)
IMPORTS_END = 0x65538C  # the import slots at the start of .rdata: resolved by the host, not S3.EXE pointers
IMPORT_DIRECTORY = 0x6907C0  # to the end of .rdata: import descriptors, lookup tables, names (RVAs, not pointers)
FUNC_INFO_MAGIC = 0x19930520

NOT_POINTERS = {0x65DE00}  # the C runtime's "Tue", which reads as 0x657554

BASE_SIZES = {"char": 1, "int8_t": 1, "uint8_t": 1, "uint8": 1, "bool": 1, "int16_t": 2, "uint16_t": 2,
              "char16_t": 2, "int32_t": 4, "uint32_t": 4, "int": 4, "float": 4, "double": 8, "int64_t": 8,
              "uint64_t": 8}


def in_range(value, bounds):
    return bounds[0] <= value < bounds[1]


def in_data(value):
    return in_range(value, RDATA) or in_range(value, DATA)


class Image:
    def __init__(self):
        self.base, self.bytes = load_image()

    def word(self, address):
        return struct.unpack_from("<I", self.bytes, address - self.base)[0]

    def c_string_length(self, address):
        end = self.bytes.find(b"\0", address - self.base)
        return end - (address - self.base)

    def wide_string_length(self, address):
        k = address - self.base
        n = 0
        while self.bytes[k + 2 * n:k + 2 * n + 2] != b"\0\0":
            n += 1
        return 2 * n

    def continues_text(self, address):
        """Whether the word at `address` is the middle or end of a text."""
        k = address - self.base
        word = self.bytes[k:k + 4]
        if 0 not in word or not all(32 <= c < 127 for c in word[:word.index(0)]):
            return False
        before = 0
        while 32 <= self.bytes[k - 1 - before] < 127:
            before += 1
        return before + word.index(0) >= 4 and before > 0

    def is_string(self, address):
        if not in_data(address):
            return False
        k = address - self.base
        text = self.bytes[k:k + 120]
        end = text.find(b"\0")
        return end >= 1 and all(32 <= c < 127 or c in (9, 10, 13) or c >= 0xA0 for c in text[:end])


def read_csv(name):
    with open(os.path.join(ROOT, "re", name), encoding="utf-8") as f:
        return list(csv.DictReader(f))


def is_pointer_table(image, functions, address, size):
    """Whether every word of the array points at a function or a string."""
    def points(value):
        return value in functions or (image.is_string(value) and image.bytes[value - image.base - 1] == 0)
    return size >= 4 and size % 4 == 0 and all(points(image.word(a)) for a in range(address, address + size, 4))


def pointer_free_ranges(image, functions):
    """[(begin, end)] of data that holds no pointers."""
    ranges = []
    for row in read_csv("globals.csv"):
        address = int(row["address"], 16)
        if not in_data(address):
            continue
        kind = row["type"].replace("const ", "").replace("std::", "").strip()
        m = re.fullmatch(r"(\w+)((?:\[[0-9a-fA-Fx]*\])*)", kind)
        if kind == "text" or (m and m.group(1) == "char"):
            ranges.append((address, address + image.c_string_length(address) + 1))
        elif m and m.group(1) in BASE_SIZES and m.group(2):
            dims = re.findall(r"\[([0-9a-fA-Fx]*)\]", m.group(2))
            if any(d == "" for d in dims):
                continue
            size = BASE_SIZES[m.group(1)]
            for d in dims:
                size *= int(d, 0)
            if not is_pointer_table(image, functions, address, size):
                ranges.append((address, address + size))
    with open(os.path.join(ROOT, "src", "s3re", "game", "texts.h"), encoding="utf-8") as f:
        for m in re.finditer(r"^S3RE_(?:WIDE_)?TEXT(?:_FROM_GAME)?\((k\w+),\s*(0x[0-9a-fA-F]+),", f.read(), re.M):
            address = int(m.group(2), 16)
            if not in_data(address):
                continue
            length = (image.wide_string_length(address) + 2 if m.group(1).startswith("kWide")
                      else image.c_string_length(address) + 1)
            ranges.append((address, address + length))
    return sorted(ranges)


def compiler_structures(image):
    """(structure starts -> kind, addresses of words that are pointer fields)."""
    w = image.word
    known, fields = {}, set()
    with open(os.path.join(ROOT, "re", "classes.json"), encoding="utf-8") as f:
        classes = json.load(f)
    vtables = {int(v["address"], 16): len(v["slots"]) for c in classes["classes"] for v in c["vtables"]}
    for vtable, slots in vtables.items():
        known[vtable] = "vtable"
        fields.add(vtable - 4)
        fields.update(vtable + 4 * k for k in range(slots))
        col = w(vtable - 4)
        known[col] = "rtti"
        fields.update((col + 12, col + 16))
        td, chd = w(col + 12), w(col + 16)
        known[td] = known[chd] = "rtti"
        fields.add(chd + 12)
        bca = w(chd + 12)
        known[bca] = "rtti"
        for i in range(w(chd + 8)):
            bcd = w(bca + 4 * i)
            fields.update((bca + 4 * i, bcd))
            known[bcd] = "rtti"
            known[w(bcd)] = "rtti"
    # Every type descriptor, also of types without RTTI of their own
    # (pointers ".PAV...", int, char...): {type_info's vtable, 0, ".name"}.
    type_info_vtable = w(next(k for k, v in known.items() if v == "rtti" and in_range(k, DATA)))
    for a in range(DATA[0], DATA[0] + 0x116000 - 12, 4):
        if w(a) == type_info_vtable and w(a + 4) == 0 and image.bytes[a + 8 - image.base] == ord("."):
            known[a] = "rtti"
            fields.add(a)
    type_descriptors = {k for k, v in known.items() if v == "rtti"}
    for a in range(RDATA[0], RDATA[1] - 28, 4):
        if w(a) != FUNC_INFO_MAGIC:
            continue
        known[a] = "eh"
        states, unwind, tries, try_map = w(a + 4), w(a + 8), w(a + 12), w(a + 16)
        if unwind and in_data(unwind):
            known[unwind] = "eh"
            fields.add(a + 8)
            fields.update(unwind + 8 * i + 4 for i in range(states))
        if try_map and in_data(try_map):
            known[try_map] = "eh"
            fields.add(a + 16)
            for t in range(tries):
                entry = try_map + 20 * t
                handlers = w(entry + 16)
                fields.add(entry + 16)
                if in_data(handlers):
                    known[handlers] = "eh"
                    for c in range(w(entry + 12)):
                        fields.update((handlers + 16 * c + 4, handlers + 16 * c + 12))
    # Throw infos {attributes, unwind, forward compat, catchable type array},
    # arrays {count, types...}, catchable types {properties, type descriptor,
    # 3 displacements, size, copy function}: found top-down from the arrays.

    def catchable_type(a):
        return w(a) < 16 and w(a + 4) in type_descriptors and w(a + 20) < 0x100000

    for a in range(RDATA[0], RDATA[1] - 8, 4):
        n = w(a)
        if 1 <= n <= 16 and all(in_data(w(a + 4 + 4 * i)) and catchable_type(w(a + 4 + 4 * i)) for i in range(n)):
            known[a] = "eh"
            for i in range(n):
                ct = w(a + 4 + 4 * i)
                fields.add(a + 4 + 4 * i)
                known[ct] = "eh"
                fields.update((ct + 4, ct + 24))
    arrays = {k for k, v in known.items() if v == "eh"}
    for a in range(RDATA[0], RDATA[1] - 16, 4):
        if w(a) < 4 and w(a + 12) in arrays and w(a + 8) == 0:
            known[a] = "eh"
            fields.update((a + 4, a + 12))
    return known, fields


def classify():
    """(pointer word addresses sorted, Counter of kinds, unexplained [(address, value)])."""
    image = Image()
    functions = {int(r["address"], 16) for r in read_csv("functions.csv")}
    globals_ = {int(r["address"], 16) for r in read_csv("globals.csv")}
    known, fields = compiler_structures(image)
    free = pointer_free_ranges(image, functions)
    free_starts = [r[0] for r in free]

    def pointer_free(address):
        i = bisect.bisect_right(free_starts, address) - 1
        return i >= 0 and address < free[i][1]

    pointers, kinds, unexplained = [], collections.Counter(), []
    for section, begin, end in (("rdata", IMPORTS_END, IMPORT_DIRECTORY), ("data", DATA[0], DATA[0] + 0x116000)):
        for a in range(begin, end - 3, 4):
            v = image.word(a)
            if not (in_range(v, TEXT) or in_data(v)):
                continue
            if a in NOT_POINTERS or pointer_free(a) or (a not in fields and image.continues_text(a)):
                kinds[(section, "in text")] += 1
                continue
            if in_range(v, TEXT):
                if v in functions:
                    kind = "function"
                else:
                    kinds[(section, "inside a function (left)")] += 1
                    continue
            elif a in fields or v in known:
                kind = "compiler structure"
            elif v in globals_:
                kind = "global"
            elif image.is_string(v) and image.bytes[v - image.base - 1] == 0:
                kind = "string"
            else:
                kinds[(section, "unexplained (left)")] += 1
                unexplained.append((a, v))
                continue
            kinds[(section, kind)] += 1
            pointers.append(a)
    return pointers, kinds, unexplained


def generate(pointers, kinds):
    out = ["// Generated by tools/data_pointers.py gen from S3.EXE's bytes, re/classes.json,",
           "// re/functions.csv and re/globals.csv: do not edit.",
           "// The words of S3.EXE's .rdata and .data that hold pointers (standalone stage 3, step",
           "// 5): the host rewrites them in our copies (host/data_relocation.cpp). Counts:"]
    for (section, kind), n in sorted(kinds.items()):
        out.append(f"//   {section:5} {kind:28} {n:6}")
    out += ["", '#include "host/data_relocation.h"', "", "#include <cstddef>", "#include <cstdint>", "",
            "namespace s3re::host {", "", "namespace {", "",
            "// raw-ok: S3.EXE data addresses (the words to relocate).",
            "const std::uint32_t kDataPointers[] = {"]
    for k in range(0, len(pointers), 6):
        out.append("    " + " ".join(f"0x{a:06x}," for a in pointers[k:k + 6]) + "  // raw-ok")
    out += ["};", "", "}  // namespace", "",
            "const std::uint32_t* DataPointers(std::size_t* count) {",
            "    *count = sizeof(kDataPointers) / sizeof(kDataPointers[0]);",
            "    return kDataPointers;",
            "}", "", "}  // namespace s3re::host", ""]
    return "\n".join(out)


def generate_code_targets(pointers):
    """The functions the game's variables and tables point at (not the vtables' slots:
    our classes have their own), for the 64-bit build, which registers no hooks."""
    import call_lint

    image = Image()
    _, fields = compiler_structures(image)
    registered = set()
    for path in call_lint.source_files():
        if "_tests" in os.path.basename(path):
            continue
        with open(path, encoding="utf-8", errors="replace") as f:
            registered |= {int(a, 16) for a in REGISTERED_RE.findall(call_lint.strip_comments(f.read()))}
    rows = sorted((int(r["address"], 16), r["type"]) for r in read_csv("globals.csv"))
    starts = [r[0] for r in rows]

    def in_vtable(address):
        """In a vtable: a field of one, or the variable before it in globals.csv is one."""
        i = bisect.bisect_right(starts, address) - 1
        return address in fields or (i >= 0 and rows[i][1] == "vtable")

    values = {image.word(a) for a in pointers if in_range(image.word(a), TEXT) and not in_vtable(a)}
    addresses = sorted(values & registered)
    out = ["// Generated by tools/data_pointers.py gen: do not edit.",
           "// Our functions for the code addresses in S3.EXE's variables and tables, for the 64-bit",
           "// build (host::CodeTarget): the program registers no hooks, so the linker leaves out",
           "// every function nothing uses. The variables are the registrations' (game/call.h).",
           "", '#include "common/word_size.h"', "", "#if S3RE_64BIT()", "", '#include "host/host_mode.h"', "", "#include <cstddef>", "#include <cstdint>", "",
           'extern "C" {']
    out += [f"extern const std::uintptr_t s3re_code_0x{a:08x};" for a in addresses]
    out += ['}  // extern "C"', "", "namespace s3re::host {", "", "namespace {", "",
            "const CodeAddress kCodeTargets[] = {"]
    out += [f"    {{0x{a:08x}, &s3re_code_0x{a:08x}}},  // raw-ok" for a in addresses]
    out += ["};", "", "}  // namespace", "",
            "const CodeAddress* CodeTargets(std::size_t* count) {",
            "    *count = sizeof(kCodeTargets) / sizeof(kCodeTargets[0]);",
            "    return kCodeTargets;", "}", "", "}  // namespace s3re::host", "", "#endif  // S3RE_64BIT()", ""]
    return "\n".join(out), len(addresses), len(values)


def main(argv):
    if not argv or argv[0] not in ("report", "gen", "check"):
        print(__doc__)
        return 2
    pointers, kinds, unexplained = classify()
    if argv[0] == "report":
        for (section, kind), n in sorted(kinds.items()):
            print(f"{section:5} {kind:28} {n:6}")
        print(f"pointers to relocate: {len(pointers)}")
        for a, v in unexplained[:int(argv[1]) if len(argv) > 1 else 40]:
            print(f"  unexplained 0x{a:06x} -> 0x{v:06x}")
        return 0
    text = generate(pointers, kinds)
    code, registered, wanted = generate_code_targets(pointers)
    if argv[0] == "check":
        for path, wanted_text in ((OUT, text), (CODE_OUT, code)):
            old = open(path, encoding="utf-8").read() if os.path.exists(path) else None
            if old != wanted_text:
                print(f"data_pointers: {os.path.relpath(path, ROOT)} is out of date (python tools/data_pointers.py gen)")
                return 1
        print(f"data_pointers: {len(pointers)} pointers, up to date")
        return 0
    for path, new_text in ((OUT, text), (CODE_OUT, code)):
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(new_text)
    print(f"src/s3re/host/data_pointers.cpp: {len(pointers)} pointers")
    print(f"src/s3re/host/code_targets.cpp: {registered} functions of ours for {wanted} addresses")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
