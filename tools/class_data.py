#!/usr/bin/env python3
"""Our own copies of the class data the original's compiler made
(standalone stage 3, step 11): the RTTI behind our vtables (complete object
locators, class hierarchies, base class arrays and descriptors, type
descriptors), virtual-base tables and C++ throw infos with their catchable
types.

Starts from the RTTI locators of the vtables in game/vtables.h
(S3RE_VTABLE) and from its S3RE_DATA_CONSTANT entries, follows every
pointer, and writes each structure as an array g_class_0x<address> of the
same words in src/s3re/msvc6/class_data.cpp: a pointer to another structure
as that array's address, a function as ours (S3RE_CALL), a type
descriptor's name as text. Only the direct build uses them
(S3RE_DATA_CONSTANT there, and vtable_tables.cpp's locators).

Usage: python tools/class_data.py gen     write class_data.cpp, class_data.h, class_callees.h
       python tools/class_data.py check   exit 1 if class_data.cpp or class_data.h would change
"""

from __future__ import annotations

import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import call_lint  # noqa: E402
import declare_callees  # noqa: E402
import vtable_tables  # noqa: E402
from trivial import load_image  # noqa: E402

ROOT = call_lint.ROOT
OUT_CPP = "src/s3re/msvc6/class_data.cpp"
OUT_H = "src/s3re/msvc6/class_data.h"
OUT_CALLEES = "src/s3re/msvc6/class_callees.h"
CONSTANT = re.compile(r"^namespace (\w+) \{|^S3RE_DATA_CONSTANT\([^,]+, (\w+), (0x[0-9a-f]{6})\)", re.M)
CODE = (0x401000, 0x655000)
VBTABLE_MOST = 8          # entries; none of the original's has more
SMALL_OFFSET = 0x100000   # no object is that large


class Builder:
    def __init__(self):
        self.base, self.image = load_image()
        self.registrations = call_lint.scan()[3]
        self.structures = {}  # address -> (comment, [text of each word], writable)
        self.not_ours = []

    def word(self, address):
        return struct.unpack_from("<I", self.image, address - self.base)[0]

    def words(self, address, count):
        return [self.word(address + 4 * k) for k in range(count)]

    @staticmethod
    def pointer(address):
        return f"S3RE_CLASS_DATA(0x{address:x})"

    def add(self, address, comment, words, writable=False):
        self.structures[address] = (comment, words, writable)

    def type_descriptor(self, address):
        if address not in self.structures:
            start = address + 8 - self.base
            name = self.image[start:self.image.index(b"\0", start)]
            padded = name + b"\0" * (4 - len(name) % 4)
            text = name.decode("ascii")
            vtable = self.word(address)
            self.add(address, f"type descriptor {text}",
                     [f"reinterpret_cast<std::uintptr_t>(&g_vtable_0x{vtable:x}[1])", "0"]
                     + [f"0x{value:08x}" for value in struct.unpack(f"<{len(padded) // 4}I", padded)], True)
        return self.pointer(address)

    def hierarchy(self, address):
        if address not in self.structures:
            signature, attributes, count, array = self.words(address, 4)
            self.add(address, "class hierarchy", [])
            bases = [self.base_class(self.word(array + 4 * k)) for k in range(count)]
            self.add(array, "base classes", bases)
            self.add(address, "class hierarchy", [str(signature), str(attributes), str(count), self.pointer(array)])
        return self.pointer(address)

    def base_class(self, address):
        if address not in self.structures:
            descriptor, *rest = self.words(address, 6)
            self.add(address, "base class", [self.type_descriptor(descriptor)] + [f"0x{v:x}" for v in rest])
        return self.pointer(address)

    def locator(self, address):
        if address not in self.structures:
            signature, offset, constructor, descriptor, hierarchy = self.words(address, 5)
            self.add(address, "complete object locator",
                     [str(signature), f"0x{offset:x}", f"0x{constructor:x}", self.type_descriptor(descriptor),
                      self.hierarchy(hierarchy)])
        return self.pointer(address)

    def function(self, address):
        if address == 0:
            return "0"
        try:
            name = declare_callees.declaration(address, self.registrations)[3]
        except declare_callees.NotDeclarable:
            self.not_ours.append(address)
            return f"0x{address:08x}"
        return f"reinterpret_cast<std::uintptr_t>(S3RE_CALL(0x{address:08x}, {name}))"

    def catchable_type(self, address):
        if address not in self.structures:
            properties, descriptor, a, b, c, size, copy = self.words(address, 7)
            self.add(address, "catchable type",
                     [str(properties), self.type_descriptor(descriptor), f"0x{a:x}", f"0x{b:x}", f"0x{c:x}",
                      str(size), self.function(copy)])
        return self.pointer(address)

    def throw_info(self, address):
        if address not in self.structures:
            attributes, unwind, forward, array = self.words(address, 4)
            count = self.word(array)
            types = [self.catchable_type(self.word(array + 4 + 4 * k)) for k in range(count)]
            self.add(array, "catchable types", [str(count)] + types)
            self.add(address, "throw info", [str(attributes), self.function(unwind), str(forward), self.pointer(array)])

    def vbtable(self, address, starts):
        first, *rest = self.words(address, VBTABLE_MOST)
        if first not in (0, 0xFFFFFFFC):
            sys.exit(f"class_data: {address:#x} does not look like a virtual-base table")
        words = [f"0x{first:x}"]
        for k, value in enumerate(rest, 1):
            if address + 4 * k in starts or not 0 < value < SMALL_OFFSET:
                break
            words.append(f"0x{value:x}")
        if len(words) < 2:
            sys.exit(f"class_data: the virtual-base table {address:#x} is empty")
        self.add(address, "virtual-base table", words)


def roots():
    """[(namespace, name, address)] of the S3RE_DATA_CONSTANT entries."""
    with open(vtable_tables.VTABLES_H, encoding="utf-8") as f:
        text = f.read()
    out, namespace = [], ""
    for opened, name, address in CONSTANT.findall(text):
        if opened:
            namespace = opened
        else:
            out.append((namespace, name, int(address, 16)))
    declared = len(re.findall(r"^S3RE_DATA_CONSTANT\(", text, re.M))
    if declared != len(out):
        sys.exit(f"class_data: vtables.h has {declared} S3RE_DATA_CONSTANT lines, {len(out)} understood")
    return out


def generate():
    build = Builder()
    entries = roots()
    starts = {address for _, _, address in entries} | {v - 4 for v in vtable_tables.rtti_vtables()}
    for vtable in vtable_tables.named_vtables():
        build.locator(build.word(vtable - 4))
    for namespace, _, address in entries:
        if namespace == "type_descriptor":
            build.type_descriptor(address)
        elif namespace == "throw_info":
            build.throw_info(address)
        else:
            build.vbtable(address, starts)
    title = ["// Generated by tools/class_data.py gen from S3.EXE's class data and game/vtables.h: do not edit."]
    header = title + [
        "// The direct build's copies of the class data the original's compiler made (RTTI,",
        "// virtual-base tables, throw infos; standalone stage 3, step 11), by original address.", "",
        "#pragma once", "", "#include <cstdint>", "",
        "// The address of the class data at `address`: S3.EXE's, or in the direct build ours.",
        "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS",
        "#define S3RE_CLASS_DATA(address) (reinterpret_cast<std::uintptr_t>(&::s3re::game::g_class_##address[0]))",
        "", "namespace s3re::game {"]
    source = title + ["", '#include "msvc6/class_data.h"', "",
                      "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", "",
                      '#include "game/call.h"', '#include "game/vtables.h"', '#include "msvc6/class_callees.h"', "",
                      "namespace s3re::game {", "",
                      "using vtables::g_vtable_0x65db8c;  // type_info's", ""]
    for address, (comment, words, writable) in sorted(build.structures.items()):
        kind = "std::uintptr_t" if writable else "const std::uintptr_t"
        header.append(f"extern {kind} g_class_0x{address:x}[];")
        source.append(f"{'' if writable else 'extern '}{kind} g_class_0x{address:x}[] = {{  // {comment}")
        line = "   "
        for word in words:
            if len(line) + len(word) > 108 and line.strip():
                source.append(line)
                line = "   "
            line += f" {word},"
        source += [line, "};"]
    header += ["}  // namespace s3re::game", "", "#else",
               "#define S3RE_CLASS_DATA(address) (static_cast<std::uintptr_t>(address))", "#endif", ""]
    source += ["}  // namespace s3re::game", "", "#endif", ""]
    return "\n".join(source), "\n".join(header), build


def current(path):
    path = os.path.join(ROOT, path)
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        return f.read()


def up_to_date():
    source, header, _ = generate()
    return current(OUT_CPP) == source and current(OUT_H) == header


def main(argv):
    if argv not in (["gen"], ["check"]):
        print(__doc__)
        return 2
    if argv[0] == "check":
        ok = up_to_date()
        print("class_data: " + ("up to date" if ok else "out of date (python tools/class_data.py gen)"))
        return 0 if ok else 1
    source, header, build = generate()
    for path, text in ((OUT_CPP, source), (OUT_H, header)):
        with open(os.path.join(ROOT, path), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print(f"{OUT_CPP}: {len(build.structures)} structures; functions we don't provide: "
          f"{', '.join(hex(a) for a in build.not_ours) or 'none'}")
    return declare_callees.main(["--out", os.path.join(ROOT, OUT_CALLEES), "--scan", OUT_CPP,
                                 "--title", "The functions in our class data (msvc6/class_data.cpp), named through",
                                 "--title", "S3RE_CALL (standalone stage 3, step 11)."])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
