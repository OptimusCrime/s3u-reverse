"""How much s3re.dll still depends on S3.EXE's image: the measure of the
standalone-build milestones (docs/standalone_plan.md).

Reads the built DLL and its map file, disassembles every function of our
code, and collects each address inside S3.EXE's image (0x400000 up to the
end of its .rsrc) that an instruction uses as an immediate, a memory
displacement or a direct call/jump target, plus every such address stored
in the DLL's own data sections (tables of pointers). Each reference is
sorted

  - by its target: code (a function of re/functions.csv), a vtable or
    other compiler data, a constant table, a text, an import slot, a
    global variable (re/globals.csv), or unknown data;
  - by who refers to it: game code (src/s3re/game, msvc6, watcom,
    thirdparty, framework), tests (S3RE_TEST bodies, test/, the scene
    kit), tooling (src/s3re/tooling, the launcher options), and the hook
    machinery (hooks, Detours, counting thunks, hook registrations), and
    the compiler stubs (static initializers, atexit registrations,
    this-adjusting thunks, deleting destructors, our vtable copies:
    msvc6/static_stub_*, thunks_*, deleting_destructors, vtable_tables; a
    standalone build's compiler makes its own).

Calls through `Original_*` pointers are counted as references to the
original function they point at.

Only the game-code numbers matter for the standalone build: tests and
tooling stay in the DLL (they compare against the original), the hook
machinery goes away.

The attribution of a function to "tests" is by name and object file
(s3re_test_*, namespace s3re::test, objects under src/s3re/test); test
helpers in anonymous namespaces of game files are counted as game code,
so the game numbers are upper bounds.

Usage:
  python tools/standalone_deps.py [--build Release|Debug|x86-direct/Release] [--tsv OUT]
      [--top N] [--folder]
"""

from __future__ import annotations

import argparse
import bisect
import collections
import csv
import os
import re
import struct
import sys

import build_dirs

import capstone
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S3_BASE = 0x400000
S3_END = 0x7EB000 + 0x1840  # end of .rsrc
S3_TEXT = (0x401000, 0x401000 + 0x2537F6)
S3_IMPORTS = (0x655000, 0x655000 + 0x400)  # import address table at the start of .rdata

SYMBOL_RE = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S.*)?$")


def read_map(path):
    """(rva-sorted list of (va, name, object, is_function), preferred base)."""
    symbols = []
    base = 0x10000000
    with open(path, encoding="latin-1") as f:
        for line in f:
            if "Preferred load address is" in line:
                base = int(line.split()[-1], 16)
                continue
            m = SYMBOL_RE.match(line)
            if not m:
                continue
            section = int(m.group(1), 16)
            if section == 0:
                continue
            va = int(m.group(4), 16)
            if va < base:
                continue
            obj = (m.group(6) or "").strip()
            symbols.append((va, m.group(3), obj.split(":")[-1], bool(m.group(5))))
    symbols.sort()
    return symbols, base


def source_folders():
    """object base name -> folder of its .cpp under src/."""
    folders = {}
    for top in ("src/s3re", "src/launcher"):
        for dirpath, _, files in os.walk(os.path.join(ROOT, top)):
            for name in files:
                if name.endswith(".cpp") or name.endswith(".c"):
                    rel = os.path.relpath(dirpath, os.path.join(ROOT, "src")).replace("\\", "/")
                    folders[os.path.splitext(name)[0] + ".obj"] = rel
    return folders


def inventory():
    functions = {}
    with open(os.path.join(ROOT, "re/functions.csv"), newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            functions[int(row["address"], 16)] = row
    data = []
    with open(os.path.join(ROOT, "re/globals.csv"), newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            data.append((int(row["address"], 16), row["name"], row["type"], row["notes"]))
    data.sort()
    return functions, data


def classify_target(address, functions, function_starts, data, data_starts):
    """(kind, name) of an address in S3.EXE's image."""
    if S3_TEXT[0] <= address < S3_TEXT[1]:
        if address in functions:
            return "code", functions[address]["name"]
        i = bisect.bisect_right(function_starts, address) - 1
        name = functions[function_starts[i]]["name"] if i >= 0 else "?"
        return "code-inside", f"{name}+0x{address - function_starts[i]:x}"
    if S3_IMPORTS[0] <= address < S3_IMPORTS[1]:
        return "import", f"0x{address:x}"
    i = bisect.bisect_right(data_starts, address) - 1
    if i >= 0:
        start, name, type_, notes = data[i]
        # globals.csv has no sizes: attribute to the nearest declared object below.
        if address - start < 0x40000:
            folder = "global"
            lowered = (name + " " + type_).lower()
            if "vtable" in lowered or name.startswith("kVtable") or name.startswith("g_vtable") or "rtti" in lowered:
                folder = "vtable"
            elif name.startswith("k") and "text" in notes.lower() or "GameText" in type_:
                folder = "text"
            elif address < 0x692000:
                folder = "rdata"
            return folder, name if address == start else f"{name}+0x{address - start:x}"
    return "data-unknown", f"0x{address:x}"


# Compiler-generated code replaced table-driven (static initializers, atexit
# registrations, this-adjusting thunks, deleting destructors): in a standalone
# build the compiler generates these itself, so they are counted apart.
STUB_OBJECTS = re.compile(r"^(static_stub_|static_string_inits|thunks_|deleting_destructors|vtable_tables\.)")
TEST_OBJECTS = re.compile(r"(selftest|_tests?|test_|scene|difftest|harness)", re.I)


def classify_referrer(name, obj, folders):
    folder = folders.get(obj, "")
    if "s3re_test_" in name or "@test@s3re@@" in name or folder.startswith("s3re/test") or TEST_OBJECTS.search(obj):
        return "test"
    if folder.startswith("s3re/tooling") or folder.startswith("launcher"):
        return "tooling"
    if "s3re_hook_registrar" in name or "Original_" in name or obj in ("hooks.obj", "dllmain.obj", "detours.obj", "modules.obj", "disasm.obj",
                                      "creatwth.obj", "image.obj") or "Thunk" in name and "@hooks@" in name:
        return "hooks"
    if STUB_OBJECTS.search(obj):
        return "stubs"
    if not folder:
        return "library"  # CRT/STL of our compiler, Detours
    return "game"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--tsv", help="write every game-code reference to this file")
    parser.add_argument("--top", type=int, default=0, help="list the N most used original functions")
    parser.add_argument("--folder", action="store_true", help="break the game-code numbers down by folder")
    args = parser.parse_args()

    bindir = build_dirs.bin_dir(args.build)
    symbols, base = read_map(os.path.join(bindir, "s3re.map"))
    program = os.path.join(bindir, "s3re.exe")  # the direct build has no DLL
    pe = pefile.PE(program if os.path.exists(program) else os.path.join(bindir, "s3re.dll"))
    image_base = pe.OPTIONAL_HEADER.ImageBase
    if image_base != base:
        print(f"map base 0x{base:x} != dll base 0x{image_base:x}", file=sys.stderr)
    starts = [s[0] for s in symbols]
    folders = source_folders()
    functions, data = inventory()
    function_starts = sorted(functions)
    data_starts = [d[0] for d in data]

    # Original_* pointers: DLL data slot -> original function address
    # (Detours rewrites them to the trampoline at run time; in the file they
    # hold the original's address).
    original_slots = {}

    def dword_at(va):
        try:
            return struct.unpack("<I", pe.get_data(va - image_base, 4))[0]
        except Exception:
            return None

    for va, name, obj, _ in symbols:
        if name.startswith("?Original_"):
            value = dword_at(va)
            if value and S3_BASE <= value < S3_END:
                original_slots[va] = value

    def owner(va):
        i = bisect.bisect_right(starts, va) - 1
        return symbols[i] if i >= 0 else (0, "?", "", False)

    refs = []  # (referrer class, referrer name, obj, kind, target name, address, how)

    def add(referrer_va, address, how):
        _, rname, obj, _ = owner(referrer_va)
        who = classify_referrer(rname, obj, folders)
        kind, tname = classify_target(address, functions, function_starts, data, data_starts)
        refs.append((who, rname, obj, kind, tname, address, how))

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    md.skipdata = True
    for section in pe.sections:
        sname = section.Name.rstrip(b"\0").decode()
        va0 = image_base + section.VirtualAddress
        blob = section.get_data()[: section.Misc_VirtualSize]
        executable = section.Characteristics & 0x20000000
        if executable:
            for insn in md.disasm(blob, va0):
                if insn.id == 0:
                    continue
                for op in insn.operands:
                    value = None
                    how = insn.mnemonic
                    if op.type == capstone.x86.X86_OP_IMM:
                        value = op.imm & 0xFFFFFFFF
                    elif op.type == capstone.x86.X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0:
                        value = op.mem.disp & 0xFFFFFFFF
                        if value in original_slots:
                            add(insn.address, original_slots[value], "Original_")
                            continue
                    elif op.type == capstone.x86.X86_OP_MEM:
                        value = op.mem.disp & 0xFFFFFFFF
                    if value is not None and S3_BASE <= value < S3_END:
                        add(insn.address, value, how)
        elif sname in (".rdata", ".data"):
            for off in range(0, len(blob) - 3, 4):
                value = struct.unpack_from("<I", blob, off)[0]
                if S3_BASE <= value < S3_END:
                    va = va0 + off
                    if va in original_slots:
                        continue  # counted where the slot is used
                    add(va, value, "pointer")

    # Summary
    by = collections.defaultdict(set)
    count = collections.Counter()
    for who, rname, obj, kind, tname, address, how in refs:
        by[(who, kind)].add(address if kind not in ("code-inside",) else address)
        count[(who, kind)] += 1
    kinds = ["code", "code-inside", "vtable", "rdata", "text", "import", "global", "data-unknown"]
    whos = ["game", "stubs", "library", "tooling", "test", "hooks"]
    print(f"References from s3re.dll ({args.build}) into S3.EXE's image: distinct targets (uses)")
    print(f"{'':14s}" + "".join(f"{w:>18s}" for w in whos))
    for k in kinds:
        print(f"{k:14s}" + "".join(f"{len(by[(w, k)]):>9d} ({count[(w, k)]:>6d})" for w in whos))

    game = [r for r in refs if r[0] == "game"]
    if args.folder:
        print("\nGame code by folder: distinct original functions / data objects referenced")
        per = collections.defaultdict(lambda: [set(), set()])
        for who, rname, obj, kind, tname, address, how in game:
            folder = folders.get(obj, "?")
            per[folder][0 if kind.startswith("code") else 1].add(tname.split("+")[0])
        for folder in sorted(per, key=lambda f: -len(per[f][0]) - len(per[f][1])):
            print(f"  {folder:40s} {len(per[folder][0]):6d} {len(per[folder][1]):6d}")
    if args.top:
        print(f"\nMost used original functions in game code (distinct referrers):")
        users = collections.defaultdict(set)
        for who, rname, obj, kind, tname, address, how in game:
            if kind == "code":
                users[(tname, address)].add(rname)
        for (tname, address), names in sorted(users.items(), key=lambda kv: -len(kv[1]))[: args.top]:
            status = functions[address]
            print(f"  0x{address:06x} {tname:50s} {len(names):5d}  {status['category']}/{status['status']}")
    if args.tsv:
        with open(args.tsv, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f, delimiter="\t")
            w.writerow(["referrer_class", "referrer", "object", "kind", "target", "address", "how"])
            for r in sorted(set(refs), key=lambda r: (r[0], r[2], r[1], r[5])):
                w.writerow([r[0], r[1], r[2], r[3], r[4], f"0x{r[5]:06x}", r[6]])


if __name__ == "__main__":
    main()
