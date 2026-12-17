"""Which functions' machine code differs between two builds.

A cleanup that only changes types should leave the machine code alone; this
shows where it didn't, so only those functions need a closer look or a test.

  python tools/code_diff.py save              keep the current direct build as the reference
  python tools/code_diff.py [--list N]        compare the current build with it
  python tools/code_diff.py --tests           only print a filter for s3re_launcher --test: the
                                              in-process tests of the files whose code differs
  python tools/code_diff.py --show NAME       how the instructions of a function differ
  ... --build DIR                             another build (default build/x86-direct/bin/Release:
                                              s3re.exe, which has no test code in it)

Addresses are compared as symbol names and names without their types
(tools/emutest/changed.py, CodeFingerprints), so moved code and new
parameter types don't count. The compiler may still order or inline code
differently after a harmless change: "changed" means "look", not "wrong".
"""

from __future__ import annotations

import argparse
import difflib
import glob
import os
import re
import shutil
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "emutest"))
import changed  # noqa: E402

# Hook registrations, the stubs that count calls (named by the function's
# type) and the labels of jump tables.
NOISE = re.compile(r"s3re_hook_registrar|\?Call@\?\$Counting|^\$LN|__ehhandler|__unwindfunclet")
REFERENCE = os.path.join(ROOT, "build", "code_diff")


def is_address(code: changed.CodeFingerprints, value: int, function: int) -> bool:
    """A number in the image that is meant as an address. One into the middle
    of another function isn't (0xcccccd, a division by 320)."""
    if not code._in_image(value):
        return False
    return not code._in_text(value) or value in code.symbols or code.symbol_at(value) == function


def load(build: str) -> changed.CodeFingerprints:
    program = next(p for p in (os.path.join(build, n) for n in ("s3re.exe", "s3re.dll")) if os.path.exists(p))
    code = changed.CodeFingerprints(program, os.path.join(build, "s3re.map"))
    if not code.relocations:
        # s3re.exe is linked without relocations: the addresses are the
        # operands that lie inside the image, and the jump tables.
        for symbol in code.addresses:
            if not code._in_text(symbol):
                continue
            body = bytes(code._bytes(symbol))
            for ins in code.disassembler.disasm(body, symbol):
                for offset, size in ((ins.disp_offset, ins.disp_size), (ins.imm_offset, ins.imm_size)):
                    if offset and size == 4 \
                            and is_address(code, int.from_bytes(ins.bytes[offset:offset + 4], "little"), symbol) \
                            and not (ins.bytes[0] in (0xE8, 0xE9) or ins.bytes[0] == 0x0F and 0x80 <= ins.bytes[1] < 0x90):
                        code.relocations.append(ins.address + offset)
            for offset in range(-symbol % 4, len(body) - 3, 4):
                if symbol <= int.from_bytes(body[offset:offset + 4], "little") < symbol + len(body):
                    code.relocations.append(symbol + offset)
        code.relocations = sorted(set(code.relocations))
    return code


def digests(code: changed.CodeFingerprints) -> dict[str, list[str]]:
    """object file and short name -> the digests of the symbols of that name."""
    result: dict[str, list[str]] = {}
    for address, (name, obj) in code.symbols.items():
        if code.own(obj) and code._in_text(address) and not NOISE.search(name):
            short = changed.base_name(changed.stable_name(name))
            result.setdefault(f"{obj} {short}", []).append(code.digest(address)[0])
    return result


def listing(code: changed.CodeFingerprints, function: str) -> list[str]:
    """The instructions of a function with symbol names for addresses."""
    lines = []
    for symbol, (name, _) in code.symbols.items():
        if not name.startswith(f"?{function}@"):
            continue
        for ins in code.disassembler.disasm(bytes(code._bytes(symbol)).rstrip(b"\xcc"), symbol):
            text = ins.op_str
            for op in ins.operands:
                value = (op.imm if op.type == 2 else op.mem.disp if op.type == 3 else 0) & 0xFFFFFFFF
                if is_address(code, value, symbol):
                    target = code.symbol_at(value)
                    label = "here" if target == symbol else code.names[target][:60]
                    text = text.replace(hex(value), f"{label}+{value - target:#x}")
            lines.append(f"{ins.mnemonic} {text}")
    return lines


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", nargs="?", choices=["save", "compare"], default="compare")
    parser.add_argument("--build", default=os.path.join(ROOT, "build", "x86-direct", "bin", "Release"))
    parser.add_argument("--list", type=int, default=40, metavar="N")
    parser.add_argument("--tests", action="store_true")
    parser.add_argument("--show", metavar="NAME")
    args = parser.parse_args()
    if args.command == "save":
        os.makedirs(REFERENCE, exist_ok=True)
        for name in ("s3re.exe", "s3re.dll", "s3re.map"):
            if os.path.exists(os.path.join(args.build, name)):
                shutil.copy2(os.path.join(args.build, name), REFERENCE)
        print("saved the build as the reference")
        return 0
    before, after = load(REFERENCE), load(args.build)
    if args.show:
        a, b = listing(before, args.show), listing(after, args.show)
        print(f"{len(a)} and {len(b)} instructions")
        print("\n".join(difflib.unified_diff(a, b, "before", "after", lineterm="", n=2)))
        return 0
    old, now = digests(before), digests(after)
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
