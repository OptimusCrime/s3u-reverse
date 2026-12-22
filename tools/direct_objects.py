"""How the direct build's program constructs and destroys the classes with a
virtual base (docs/virtual_bases_plan.md, section 9).

The in-process tests run in the injected build only. This runs the machine
code of build/x86-direct/bin/Release/s3re.exe itself, in Unicorn: the hooked
constructor with the hidden "most derived" flag set and 0, the destructor of
the own part, the deleting destructor through the compiler's own vtable, on
memory filled with a pattern. Every function entered is logged, so the number
of runs of the virtual base's constructor and destructor is counted, not
inferred; what flag 0 must leave alone (vbptrs, everything outside the own
part and the ios) is compared.

  python tools/direct_objects.py            run the checks, exit 1 if one fails
  python tools/direct_objects.py --calls    also print the calls of each step
  python tools/direct_objects.py --asm X    the constructor and destructor of X
"""

from __future__ import annotations

import argparse
import os
import re
import struct
import sys

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from unicorn import UC_ARCH_X86, UC_HOOK_CODE, UC_MODE_32, Uc, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_SS)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build", "x86-direct", "bin", "Release")
STACK, GDT, TIB, ARENA, STOP = 0x00200000, 0x00310000, 0x00320000, 0x00400000, 0x00500000
IMPORTS = 0x00600000
STACK_BYTES, ARENA_BYTES = 0x100000, 0x10000
OBJECT, BUFFER, TABLES, TEXT, HEAP = ARENA + 0x1000, ARENA + 0x3000, ARENA + 0x4000, ARENA + 0x5000, ARENA + 0x8000
FILL = 0xA5
FAR = 0x40  # how much further away the derived object has the virtual base
IOS_BYTES, IOS_LOCK = 0x50, 0x38
SPACE = "@old_ios@msvc6@s3re@@"

# class: (offset of its ios when it stands alone, vbptr offsets, arguments)
STREAMS = {
    "Ostream": (0x8, (0,), "buffer"), "OstreamWithassign": (0x8, (0,), "buffer"), "Ofstream": (0x8, (0,), ""),
    "Ostrstream": (0x8, (0,), "text"), "Istream": (0xC, (0,), "buffer"), "Iostream": (0x14, (0, 0xC), "buffer"),
    "Fstream": (0x14, (0, 0xC), ""),
}
SYMBOL = re.compile(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ", re.M)


def descriptor(base, access):
    entry = 0xFFFF | (base & 0xFFFF) << 16 | (base >> 16 & 0xFF) << 32 | access << 40 | 0xCF << 48 | (base >> 24) << 56
    return struct.pack("<Q", entry)


class Program:
    def __init__(self):
        pe = pefile.PE(os.path.join(BUILD, "s3re.exe"), fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image = bytearray(pe.get_memory_mapped_image())
        # Windows functions called directly (inlined _mtlockinit): the import slots
        # lead to stand-ins, stdcall with one argument.
        functions = ((b"InitializeCriticalSection", "init"), (b"DeleteCriticalSection", "term"),
                     (b"EnterCriticalSection", "lock"), (b"LeaveCriticalSection", "unlock"))
        self.imports = {IMPORTS + 0x10 * i: self.lock(what) for i, (_, what) in enumerate(functions)}
        wanted = {name: IMPORTS + 0x10 * i for i, (name, _) in enumerate(functions)}
        pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for library in pe.DIRECTORY_ENTRY_IMPORT:
            for slot in library.imports:
                if slot.name in wanted:
                    struct.pack_into("<I", self.image, slot.address - self.base, wanted.pop(slot.name))
        if wanted:
            sys.exit(f"not imported: {wanted}")
        with open(os.path.join(BUILD, "s3re.map"), encoding="utf-8", errors="replace") as f:
            found = [(name, int(address, 16)) for name, address in SYMBOL.findall(f.read())]
        self.address = dict(found)
        self.names = {}
        for name, address in found:
            self.names.setdefault(address, name)
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.uc.mem_map(self.base, (len(self.image) + 0xFFFF) & ~0xFFFF)
        for start, size in ((STACK, STACK_BYTES), (GDT, 0x1000), (TIB, 0x1000), (ARENA, ARENA_BYTES), (STOP, 0x1000), (IMPORTS, 0x1000)):
            self.uc.mem_map(start, size)
        self.uc.mem_write(GDT + 16, descriptor(0, 0xF3) + descriptor(TIB, 0xF3) + descriptor(0, 0x93))
        self.uc.reg_write(UC_X86_REG_GDTR, (0, GDT, 0xFF, 0))
        self.uc.reg_write(UC_X86_REG_FS, 3 << 3 | 3)
        self.uc.reg_write(UC_X86_REG_SS, 4 << 3)  # flat, 32 bits (ESP is cut to 16 otherwise)
        self.stand_ins = {self.one("?Crt_OperatorNew@"): self.new, self.one("?Crt_OperatorDelete@"): self.delete,
                          self.one("?Host_MtLockInit@"): self.lock("init"), self.one("?Host_MtLockTerm@"): self.lock("term")}
        self.uc.hook_add(UC_HOOK_CODE, self.on_code)
        self.reset()
        # The functions' addresses (addr::k...) are filled in by the program's own
        # initializers before anything else runs.
        initializers = [a for n, a in self.address.items() if n.startswith("??__Ek") and "@addr@old_ios@" in n]
        for address in initializers:
            self.call(address, 0)
        self.image = bytes(self.uc.mem_read(self.base, len(self.image)))

    def one(self, start):
        found = {a for n, a in self.address.items() if n.startswith(start)}
        if len(found) != 1:
            sys.exit(f"{start}: {len(found)} symbols in the map")
        return found.pop()

    def reset(self):
        self.uc.mem_write(self.base, bytes(self.image))
        self.uc.mem_write(ARENA, bytes([FILL]) * ARENA_BYTES)
        self.uc.mem_write(TIB, b"\xff\xff\xff\xff" + bytes(0xFFC))
        self.heap, self.events, self.entered = HEAP, [], []

    # The stand-ins return to the caller with a value (all cdecl).
    def new(self, argument):
        block, self.heap = self.heap, self.heap + (argument + 15 & ~15)
        self.events.append(("new", argument))
        return block

    def delete(self, argument):
        self.events.append(("delete", argument))
        return 0

    def lock(self, what):
        def run(argument):
            self.events.append((what, argument))
            return 0
        return run

    def on_code(self, uc, address, _size, _data):
        name = self.names.get(address)
        if name is not None:
            self.entered.append(name)
        if address in self.imports:
            esp = uc.reg_read(UC_X86_REG_ESP)
            back, argument = struct.unpack("<II", uc.mem_read(esp, 8))
            self.imports[address](argument)
            uc.reg_write(UC_X86_REG_ESP, esp + 8)
            uc.reg_write(UC_X86_REG_EIP, back)
        elif address in self.stand_ins:
            esp = uc.reg_read(UC_X86_REG_ESP)
            back, argument = struct.unpack("<II", uc.mem_read(esp, 8))
            uc.reg_write(UC_X86_REG_EAX, self.stand_ins[address](argument))
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
            uc.reg_write(UC_X86_REG_EIP, back)

    def call(self, address, this, *arguments):
        """A thiscall / fastcall with an unused EDX; the callee pops."""
        self.events, self.entered = [], []
        esp = STACK + STACK_BYTES - 0x1000 - 4 * len(arguments)
        self.uc.mem_write(esp, struct.pack(f"<{len(arguments) + 1}I", STOP, *arguments))
        self.uc.reg_write(UC_X86_REG_ESP, esp)
        self.uc.reg_write(UC_X86_REG_ECX, this)
        self.uc.reg_write(UC_X86_REG_EDX, 0)
        try:
            self.uc.emu_start(address, STOP, count=200000)
            stopped = "after 200000 instructions"
        except UcError as error:
            stopped = str(error)
        eip = self.uc.reg_read(UC_X86_REG_EIP)
        if eip != STOP:
            top = self.uc.mem_read(self.uc.reg_read(UC_X86_REG_ESP), 4)
            sys.exit(f"stopped at {eip:#x}, stack top {top[::-1].hex()}: {stopped}; entered: " + " ".join(self.entered[-6:]))
        if self.uc.reg_read(UC_X86_REG_ESP) != esp + 4 + 4 * len(arguments):
            sys.exit("the stack pointer is wrong after the call")
        return self.uc.reg_read(UC_X86_REG_EAX)

    def dword(self, address):
        return struct.unpack("<I", self.uc.mem_read(address, 4))[0]

    def count(self, start):
        return sum(1 for n in self.entered if n.startswith(start))


class Checks:
    def __init__(self, program, show):
        self.p, self.show, self.failed = program, show, 0

    def expect(self, what, ok):
        if not ok:
            self.failed += 1
            print(f"    FAILED: {what}")

    def step(self, name):
        p = self.p
        print(f"  {name}: ~Ios {p.count('??1Ios' + SPACE)}, Ios {p.count('??0Ios' + SPACE)}, "
              + ", ".join(f"{w} {sum(1 for e in p.events if e[0] == w)}" for w in ("init", "term", "new", "delete")))
        if self.show:
            print("      " + " ".join(n.split("@")[0] + "@" + n.split("@")[1] for n in p.entered))


def arguments(kind):
    return {"buffer": (BUFFER,), "text": (TEXT, 0x40, 2), "": ()}[kind]


def check(p, c, name, alone, vbptrs, kind):
    print(name)
    ctor, dtor = p.one(f"?Host_{name}_Ctor@"), p.one(f"?Host_{name}_Dtor@")
    p.reset()
    # Whole: flag 1.
    ios = OBJECT + alone
    result = p.call(ctor, OBJECT, *arguments(kind), 1)
    c.step("constructor, flag 1")
    c.expect("returns this", result == OBJECT)
    c.expect("one Ios constructed", p.count("??0Ios" + SPACE) == 1)
    c.expect("its lock made once, at the class's own place",
             [e for e in p.events if e == ("init", ios + IOS_LOCK)] == [("init", ios + IOS_LOCK)])
    for v in vbptrs:
        table = p.dword(OBJECT + v)
        c.expect(f"the vbptr at {v:#x} is a compiler's table ({p.names.get(table)})", p.names.get(table, "").startswith("??_8" + name))
        c.expect("whose entry 1 leads to the ios", OBJECT + v + p.dword(table + 4) == ios)
    vtable = p.dword(ios)
    c.expect(f"the ios has the class's own vtable ({p.names.get(vtable)})", p.names.get(vtable, "").startswith("??_7" + name + SPACE))
    after = bytes(p.uc.mem_read(OBJECT - 0x100, 0x100)), bytes(p.uc.mem_read(ios + IOS_BYTES, 0x100))
    c.expect("nothing written around the object", all(b == FILL for part in after for b in part))
    # Its destruction through the vtable: slot 0, `this` = the ios.
    owned = kind != "buffer"
    p.call(p.dword(vtable), ios, 1)
    c.step("deleting destructor, slot 0")
    c.expect("one Ios destroyed", p.count("??1Ios" + SPACE) == 1)
    c.expect("its lock ended once", p.events.count(("term", ios + IOS_LOCK)) == 1)
    c.expect("the object freed once, last", p.events[-1] == ("delete", OBJECT) and p.events.count(("delete", OBJECT)) == 1)
    c.expect("its own buffer freed once", sum(1 for e in p.events if e[0] == "delete") == (2 if owned else 1))
    # A part of a larger object: flag 0, the ios FAR further away.
    p.reset()
    far = ios + FAR
    p.call(p.one("?Host_Ios_Ctor@"), far)
    p.uc.mem_write(TABLES, b"".join(struct.pack("<4I", 0, far - OBJECT - v, 0, 0) for v in vbptrs))
    for i, v in enumerate(vbptrs):
        p.uc.mem_write(OBJECT + v, struct.pack("<I", TABLES + 16 * i))
    p.call(ctor, OBJECT, *arguments(kind), 0)
    c.step("constructor, flag 0")
    c.expect("no Ios constructed", p.count("??0Ios" + SPACE) == 0 and not p.count("??1Ios" + SPACE))
    c.expect("no lock of the ios touched", ("init", far + IOS_LOCK) not in p.events)
    c.expect("the vbptrs are still the larger object's",
             all(p.dword(OBJECT + v) == TABLES + 16 * i for i, v in enumerate(vbptrs)))
    c.expect("the vtable stored in the far ios", p.names.get(p.dword(far), "").startswith("??_7" + name + SPACE))
    c.expect("nothing written where the ios would lie alone",
             all(b == FILL for b in p.uc.mem_read(ios, FAR)))
    p.uc.mem_write(far, struct.pack("<I", 0))
    before = bytes(p.uc.mem_read(OBJECT, 0x100))
    p.call(dtor, ios)
    c.step("destructor of the part")
    c.expect("no Ios destroyed", p.count("??1Ios" + SPACE) == 0 and not p.events)
    changed = [i for i, (x, y) in enumerate(zip(before, p.uc.mem_read(OBJECT, 0x100))) if x != y]
    c.expect("only the vtable word of the far ios written (or nothing)", all(0 <= OBJECT + i - far < 4 for i in changed))


def disassemble(p, name):
    disassembler = Cs(CS_ARCH_X86, CS_MODE_32)
    starts = sorted(p.names)
    for symbol in sorted(n for n in p.address if re.match(rf"\?\?(0|1|_D|_G|_E){name}@", n) or f"?Host_{name}_Ctor@" in n
                         or f"?Host_{name}_Dtor@" in n):
        start = p.address[symbol]
        end = next((a for a in starts if a > start), start + 0x200)
        print(f"\n{symbol}  {start:#x}")
        for ins in disassembler.disasm(bytes(p.image[start - p.base:end - p.base]), start):
            if ins.mnemonic == "int3":
                break
            target = int(ins.op_str, 16) if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x") else None
            print(f"  {ins.address:#x}  {ins.mnemonic} {ins.op_str}  {p.names.get(target, '')}".rstrip())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--calls", action="store_true")
    parser.add_argument("--asm", metavar="CLASS")
    options = parser.parse_args()
    p = Program()
    if options.asm:
        return disassemble(p, options.asm)
    c = Checks(p, options.calls)
    for name, (alone, vbptrs, kind) in STREAMS.items():
        check(p, c, name, alone, vbptrs, kind)
    print(f"{len(STREAMS)} classes, {c.failed} failed check(s)")
    return 1 if c.failed else 0


if __name__ == "__main__":
    sys.exit(main())
