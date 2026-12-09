"""Evidence for the inventory rows that are not real functions (s5).

The rows of category game with status identified that are not "Trivial"
are, all but a few, starts in the function lists that are code inside
another function (catch continuations, tails, epilogues, the obfuscated
ProtectCD check's junk targets; re/false_starts.tsv). For each this tool
writes one row of re/not_functions.csv:

  address, name, parent (start), parent_name, parent_status, parent_hook,
  parent_verified_by, inside (the address lies between the parent's start
  and the next real start after it), refs (every reference to the address
  in S3.EXE: direct branches and calls from the full disassembly, absolute
  dwords anywhere in the image; each as source@containing function), and
  verdict: "dead" when the parent is replaced and every reference comes
  from the parent itself or its exception funclets (so nothing reaches the
  code while our hooks are installed), else "check".

Usage: python tools/not_functions.py [--asm build/s3.asm] [--exe PATH]
"""

from __future__ import annotations

import argparse
import bisect
import csv
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INVENTORY = ROOT / "re" / "functions.csv"
FALSE_STARTS = ROOT / "re" / "false_starts.tsv"
OUT = ROOT / "re" / "not_functions.csv"
IMAGE_BASE = 0x400000

# Real functions among the candidate rows (reimplemented on their own).
REAL_FUNCTIONS = {0x0057cdc0, 0x0059f2b0, 0x005b2f70, 0x0060e2d0}


def load_starts():
    starts = {}
    for name in ("ghidra_functions.tsv", "extra_functions.tsv"):
        path = ROOT / "re" / name
        with path.open(encoding="utf-8") as f:
            for row in csv.DictReader((l for l in f if not l.startswith("#")), delimiter="\t"):
                starts[int(row["address"], 16)] = row["kind"]
    return starts


def load_false_starts():
    parents = {}
    with FALSE_STARTS.open(encoding="utf-8") as f:
        for line in f:
            if line.startswith("#") or not line.strip():
                continue
            address, inside, _evidence = (line.rstrip("\n").split("\t") + ["", ""])[:3]
            m = re.search(r"0x([0-9a-fA-F]{6,8})", inside)
            parents[int(address, 16)] = (int(m.group(1), 16) if m else None, inside)
    return parents


def parent_from_notes(notes, own):
    for m in re.finditer(r"0x([0-9a-fA-F]{6,8})", notes):
        value = int(m.group(1), 16)
        if value != own and 0x401000 <= value < own and own - value < 0x4000:
            return value
    return None


def load_asm_refs(asm_path):
    """{target: [source, ...]} for branch/call targets and immediates."""
    refs = {}
    line_re = re.compile(r"^([0-9A-F]{8}): (\S+)\s*(.*)$")
    with open(asm_path, encoding="latin-1") as f:
        for line in f:
            m = line_re.match(line.strip())
            if not m:
                continue
            source = int(m.group(1), 16)
            for t in re.findall(r"\b([0-9A-F]{8})\b|\b([0-9A-F]{6,8})h\b", m.group(3)):
                value = int(t[0] or t[1], 16)
                if 0x401000 <= value < 0x640000:
                    refs.setdefault(value, []).append(source)
    return refs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--asm", default=str(ROOT / "build" / "s3.asm"))
    ap.add_argument("--exe", default=str(ROOT / "Settlers3Ultimate" / "S3.EXE"))
    args = ap.parse_args()

    import pefile  # requirements.txt

    pe = pefile.PE(args.exe, fast_load=True)
    image = pe.get_memory_mapped_image()
    starts = load_starts()
    false_starts = load_false_starts()
    with INVENTORY.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    by_address = {int(r["address"], 16): r for r in rows}
    candidates = [r for r in rows if r["category"] == "game" and r["status"] == "identified"
                  and "Trivial" not in r["notes"] and r["hook"] == "none"
                  and int(r["address"], 16) not in REAL_FUNCTIONS]
    not_starts = set(false_starts) | {int(r["address"], 16) for r in candidates}
    # The function starts that are real: without funclets and without the
    # starts that are code inside another function.
    real = sorted(a for a, k in starts.items() if k != "funclet" and a not in not_starts)
    allstarts = sorted(a for a in starts if a not in not_starts)
    asm_refs = load_asm_refs(args.asm)

    def containing(address):
        i = bisect.bisect_right(allstarts, address) - 1
        start = allstarts[i]
        kind = starts[start]
        if kind == "funclet":
            return f"funclet {start:#x}", start
        j = bisect.bisect_right(real, address) - 1
        return f"{real[j]:#x}", real[j]

    out = []
    skipped = []
    for r in candidates:
        address = int(r["address"], 16)
        parent, _ = false_starts.get(address, (None, ""))
        if parent is None or parent not in by_address:
            parent = parent_from_notes(r["notes"], address)
        if parent is None or parent not in by_address:
            # the function the address lies in
            parent = real[bisect.bisect_right(real, address) - 1]
        if parent not in by_address:
            skipped.append(r)
            continue
        p = by_address[parent]
        k = bisect.bisect_right(real, parent)
        end = real[k] if k < len(real) else None
        inside = end is not None and parent < address < end
        sources = []
        for s in asm_refs.get(address, []):
            label, start = containing(s)
            sources.append((s, label, start))
        # Relative branches and calls inside the parent's bytes (the
        # disassembly listing desyncs in the obfuscated ProtectCD check:
        # its `call next` targets are found here).
        if end is not None:
            for s in range(parent, end):
                b = image[s - IMAGE_BASE]
                if b in (0xE8, 0xE9):
                    target = (s + 5 + struct.unpack_from("<i", image, s - IMAGE_BASE + 1)[0]) & 0xFFFFFFFF
                elif b == 0xEB or 0x70 <= b <= 0x7F:
                    target = (s + 2 + struct.unpack_from("<b", image, s - IMAGE_BASE + 1)[0]) & 0xFFFFFFFF
                elif b == 0x0F and 0x80 <= image[s - IMAGE_BASE + 1] <= 0x8F:
                    target = (s + 6 + struct.unpack_from("<i", image, s - IMAGE_BASE + 2)[0]) & 0xFFFFFFFF
                else:
                    continue
                if target == address and not any(src == s for src, _, _ in sources):
                    sources.append((s, f"{parent:#x}", parent))
        packed = struct.pack("<I", address)
        off = image.find(packed)
        while off != -1:
            s = IMAGE_BASE + off
            if not any(src <= s < src + 8 for src, _, _ in sources):
                label, start = containing(s) if s < 0x63a000 else (f"data {s:#x}", None)
                sources.append((s, label, start))
            off = image.find(packed, off + 1)
        # Funclets of the parent: they lie after the CRT (0x61e4ef..) or right
        # after the parent; accept a funclet when its own reference to the
        # address is the catch's return (mov eax, address) -- reported as is.
        own = all(start == parent or label.startswith("funclet") for _, label, start in sources)
        replaced = p["status"] == "verified" and p["hook"] == "replaced"
        verdict = "dead" if replaced and inside and own else "check"
        out.append({
            "address": r["address"], "name": r["name"], "parent": f"0x{parent:08x}",
            "parent_name": p["name"], "parent_status": p["status"], "parent_hook": p["hook"],
            "parent_verified_by": p["verified_by"],
            "parent_end": f"0x{end:08x}" if end else "", "inside": "yes" if inside else "no",
            "refs": " ".join(f"{s:#x}@{label}" for s, label, _ in sorted(sources)) or "none",
            "verdict": verdict,
        })
    with OUT.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(out[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(out)
    dead = sum(1 for o in out if o["verdict"] == "dead")
    print(f"{len(out)} rows written to {OUT.relative_to(ROOT)}: {dead} dead, {len(out) - dead} to check")
    for r in skipped:
        print(f"  no parent: {r['address']} {r['name']}")
    for o in out:
        if o["verdict"] != "dead":
            print(f"  check {o['address']} {o['name']}: parent {o['parent']} {o['parent_status']}/"
                  f"{o['parent_hook']} inside={o['inside']} refs={o['refs']}")


if __name__ == "__main__":
    main()
