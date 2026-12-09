"""The function-list starts that are not functions: re/not_functions.csv.

Ghidra's function list (and re/extra_functions.tsv) has starts that are
code inside another function: catch continuations, tails and epilogues
(Ghidra splitting a function at the address a catch funclet returns to),
false starts, and the obfuscated ProtectCD check's `call next` junk
targets (re/false_starts.tsv). They are not functions, so they are not
counted (user decision 2026-12-09): they live in re/not_functions.csv
instead of re/functions.csv, one row each, with the evidence that their
bytes never run while our hooks are installed:

  address, name, category, source_file, notes   the former functions.csv
                 row (kept so nothing is lost)
  parent         the function the address lies in (a functions.csv row)
  parent_name, parent_status, parent_hook, parent_verified_by
                 copied from the parent's functions.csv row
  parent_end     the next real start after the parent (function starts
                 without funclets, false starts and not-function starts)
  inside         yes when parent < address < parent_end
  refs           every reference to the address in S3.EXE: direct branches
                 and calls from the full disassembly and from the parent's
                 raw bytes, absolute dwords anywhere in the image; each as
                 source@containing function (or "funclet START")
  verdict        dead: the parent is verified/replaced, the address lies in
                 its range and every reference comes from the parent itself
                 or an exception funclet (a catch's return address is only
                 used while the parent runs), so nothing reaches the code
                 while our hooks are installed; else check

Only dead rows are kept in re/not_functions.csv; `inventory.py check`
validates them (check_errors below, also without build/s3.asm).

Usage:
  python tools/not_functions.py [--asm build/s3.asm] [--exe PATH] [--move]
      Re-derive the evidence for every row of re/not_functions.csv and for
      every candidate still in re/functions.csv (status identified, hook
      none, not "Trivial", not a known real function) and rewrite
      re/not_functions.csv. With --move, dead candidates are moved out of
      re/functions.csv; candidates that are not dead are only reported.
  python tools/not_functions.py --sync-parents
      Refresh the parent_* columns from re/functions.csv (after a rename or
      a changed verified_by), without the disassembly.
"""

from __future__ import annotations

import argparse
import bisect
import csv
import io
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INVENTORY = ROOT / "re" / "functions.csv"
FALSE_STARTS = ROOT / "re" / "false_starts.tsv"
NOT_FUNCTIONS = ROOT / "re" / "not_functions.csv"
DEFAULT_ASM = ROOT / "build" / "s3.asm"
DEFAULT_EXE = ROOT / "Settlers3Ultimate" / "S3.EXE"
IMAGE_BASE = 0x400000

COLUMNS = ["address", "name", "category", "source_file", "parent", "parent_name",
           "parent_status", "parent_hook", "parent_verified_by", "parent_end", "inside",
           "refs", "verdict", "notes"]
PARENT_COLUMNS = {"parent_name": "name", "parent_status": "status", "parent_hook": "hook",
                  "parent_verified_by": "verified_by"}

# Real functions among the candidate rows (reimplemented on their own).
REAL_FUNCTIONS = {0x0057cdc0, 0x0059f2b0, 0x005b2f70, 0x0060e2d0}

ADDRESS_RE = re.compile(r"0x[0-9a-f]{8}")
REF_RE = re.compile(r"0x[0-9a-f]+@(?:funclet 0x[0-9a-f]+|data 0x[0-9a-f]+|0x[0-9a-f]+)")


def read_csv(path: Path) -> tuple[list[str], list[dict[str, str]]]:
    with path.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        return list(reader.fieldnames or []), list(reader)


def write_csv(path: Path, columns: list[str], rows: list[dict[str, str]]) -> None:
    out = io.StringIO()
    w = csv.DictWriter(out, fieldnames=columns, lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    path.write_text(out.getvalue(), encoding="utf-8", newline="")


def load_not_functions() -> list[dict[str, str]]:
    if not NOT_FUNCTIONS.exists():
        return []
    return read_csv(NOT_FUNCTIONS)[1]


def load_starts() -> dict[int, str]:
    """{address: kind} of every start in ghidra_functions.tsv and
    extra_functions.tsv, funclets included."""
    starts = {}
    for name in ("ghidra_functions.tsv", "extra_functions.tsv"):
        path = ROOT / "re" / name
        with path.open(encoding="utf-8") as f:
            for row in csv.DictReader((l for l in f if not l.startswith("#")), delimiter="\t"):
                starts[int(row["address"], 16)] = row["kind"]
    return starts


def load_false_starts() -> dict[int, tuple[int | None, str]]:
    parents = {}
    with FALSE_STARTS.open(encoding="utf-8") as f:
        for line in f:
            if line.startswith("#") or not line.strip():
                continue
            address, inside, _evidence = (line.rstrip("\n").split("\t") + ["", ""])[:3]
            m = re.search(r"0x([0-9a-fA-F]{6,8})", inside)
            parents[int(address, 16)] = (int(m.group(1), 16) if m else None, inside)
    return parents


def real_starts(starts: dict[int, str], not_starts: set[int]) -> list[int]:
    """The function starts that are real: without funclets and without the
    starts that are code inside another function."""
    return sorted(a for a, k in starts.items() if k != "funclet" and a not in not_starts)


def parent_end(real: list[int], parent: int) -> int | None:
    k = bisect.bisect_right(real, parent)
    return real[k] if k < len(real) else None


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


def verdict_of(parent_row, inside: bool, refs: str, parent: int) -> str:
    """dead when the parent is replaced, the address lies in its range and
    every reference comes from the parent or an exception funclet."""
    replaced = parent_row["status"] == "verified" and parent_row["hook"] == "replaced"
    own = all(label == f"{parent:#x}" or label.startswith("funclet ")
              for label in (token.split("@", 1)[1] for token in REF_RE.findall(refs)))
    return "dead" if replaced and inside and own else "check"


def derive(candidates, by_address, asm_path, exe_path, not_starts):
    """One evidence row per candidate (an inventory-like row with address,
    name, category, source_file, notes; a parent column is kept);
    returns (rows, skipped)."""
    import pefile  # requirements.txt

    pe = pefile.PE(str(exe_path), fast_load=True)
    image = pe.get_memory_mapped_image()
    starts = load_starts()
    false_starts = load_false_starts()
    real = real_starts(starts, not_starts)
    allstarts = sorted(a for a in starts if a not in not_starts)
    asm_refs = load_asm_refs(asm_path)

    def containing(address):
        i = bisect.bisect_right(allstarts, address) - 1
        start = allstarts[i]
        if starts[start] == "funclet":
            return f"funclet {start:#x}", start
        j = bisect.bisect_right(real, address) - 1
        return f"{real[j]:#x}", real[j]

    out, skipped = [], []
    for r in candidates:
        address = int(r["address"], 16)
        if r.get("parent"):
            parent = int(r["parent"], 16)
        else:
            parent, _ = false_starts.get(address, (None, ""))
            if parent is None or parent not in by_address:
                parent = parent_from_notes(r["notes"], address)
            if parent is None or parent not in by_address:
                parent = real[bisect.bisect_right(real, address) - 1]  # the function it lies in
        if parent not in by_address:
            skipped.append(r)
            continue
        p = by_address[parent]
        end = parent_end(real, parent)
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
        refs = " ".join(f"{s:#x}@{label}" for s, label, _ in sorted(sources)) or "none"
        out.append({
            "address": r["address"], "name": r["name"], "category": r["category"],
            "source_file": r["source_file"], "parent": f"0x{parent:08x}",
            "parent_name": p["name"], "parent_status": p["status"], "parent_hook": p["hook"],
            "parent_verified_by": p["verified_by"],
            "parent_end": f"0x{end:08x}" if end else "", "inside": "yes" if inside else "no",
            "refs": refs, "verdict": verdict_of(p, inside, refs, parent), "notes": r["notes"],
        })
    return out, skipped


def is_candidate(row) -> bool:
    return (row["status"] == "identified" and row["hook"] == "none"
            and "Trivial" not in row["notes"] and int(row["address"], 16) not in REAL_FUNCTIONS)


def check_errors(inventory_rows, baseline, asm_path=DEFAULT_ASM, exe_path=DEFAULT_EXE) -> list[str]:
    """For inventory.py check: every re/not_functions.csv row is a dead
    start inside a verified/replaced parent of re/functions.csv. The
    recorded columns are checked against functions.csv and the start
    lists; when build/s3.asm and S3.EXE exist, the refs and verdict are
    also re-derived from them."""
    errors: list[str] = []
    if not NOT_FUNCTIONS.exists():
        return errors
    columns, rows = read_csv(NOT_FUNCTIONS)
    if columns != COLUMNS:
        return [f"not_functions.csv: header must be {','.join(COLUMNS)}"]
    by_address = {int(r["address"], 16): r for r in inventory_rows
                  if ADDRESS_RE.fullmatch(r.get("address") or "")}
    names = {r["name"] for r in inventory_rows}
    false_starts = set(load_false_starts())
    starts = load_starts()
    not_starts = false_starts | {int(r["address"], 16) for r in rows
                                 if ADDRESS_RE.fullmatch(r["address"] or "")}
    real = real_starts(starts, not_starts)
    previous = -1
    seen = set()
    valid = []
    for line, row in enumerate(rows, start=2):
        where = f"not_functions.csv:{line}"
        if None in row or any(v is None for v in row.values()):
            errors.append(f"{where}: wrong number of fields")
            continue
        if not ADDRESS_RE.fullmatch(row["address"]) or not ADDRESS_RE.fullmatch(row["parent"]):
            errors.append(f"{where}: address and parent must look like 0x0045a120")
            continue
        address, parent = int(row["address"], 16), int(row["parent"], 16)
        if address <= previous:
            errors.append(f"{where}: rows must be sorted by address with no duplicates")
        previous = address
        if address in by_address:
            errors.append(f"{where}: {row['address']} is also a row of functions.csv")
        if address not in baseline:
            errors.append(f"{where}: {row['address']} is not a known function start "
                          "(re/ghidra_functions.tsv or re/extra_functions.tsv)")
        if row["name"] in names or row["name"] in seen:
            errors.append(f"{where}: name '{row['name']}' is used twice")
        seen.add(row["name"])
        p = by_address.get(parent)
        if p is None:
            errors.append(f"{where}: parent {row['parent']} has no functions.csv row")
            continue
        if p["status"] != "verified" or p["hook"] != "replaced":
            errors.append(f"{where}: parent {row['parent']} {p['name']} is {p['status']}/"
                          f"{p['hook']}, must be verified/replaced")
        stale = [c for c, pc in PARENT_COLUMNS.items() if row[c] != p[pc]]
        if stale:
            errors.append(f"{where}: {', '.join(stale)} differ from functions.csv "
                          f"(python tools/not_functions.py --sync-parents)")
        end = parent_end(real, parent)
        if row["parent_end"] != (f"0x{end:08x}" if end else ""):
            errors.append(f"{where}: parent_end {row['parent_end']}, the next real start after "
                          f"the parent is {end and hex(end)}")
        if end is None or not parent < address < end or row["inside"] != "yes":
            errors.append(f"{where}: {row['address']} does not lie inside its parent "
                          f"{row['parent']}..{end and hex(end)}")
        if row["refs"] != "none" and " ".join(REF_RE.findall(row["refs"])) != row["refs"]:
            errors.append(f"{where}: refs '{row['refs']}' must be 'none' or source@function tokens")
        if row["verdict"] != "dead" or verdict_of(p, row["inside"] == "yes", row["refs"], parent) != "dead":
            errors.append(f"{where}: verdict must be dead (parent verified/replaced, inside, "
                          f"every reference from the parent or a funclet)")
        valid.append(row)

    if Path(asm_path).exists() and Path(exe_path).exists():
        try:
            import pefile  # noqa: F401
        except ImportError:
            return errors
        derived, _ = derive(valid, by_address, asm_path, exe_path, not_starts)
        for old, new in zip(valid, derived):
            for column in ("refs", "parent_end", "inside", "verdict"):
                if old[column] != new[column]:
                    errors.append(f"not_functions.csv {old['address']}: {column} is "
                                  f"'{old[column]}', S3.EXE gives '{new[column]}'")
    return errors


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--asm", default=str(DEFAULT_ASM))
    ap.add_argument("--exe", default=str(DEFAULT_EXE))
    ap.add_argument("--move", action="store_true",
                    help="move dead candidates out of re/functions.csv")
    ap.add_argument("--sync-parents", action="store_true",
                    help="only refresh the parent_* columns from re/functions.csv")
    args = ap.parse_args()

    inv_columns, rows = read_csv(INVENTORY)
    by_address = {int(r["address"], 16): r for r in rows}
    existing = load_not_functions()

    if args.sync_parents:
        for r in existing:
            p = by_address.get(int(r["parent"], 16))
            if p:
                for c, pc in PARENT_COLUMNS.items():
                    r[c] = p[pc]
        write_csv(NOT_FUNCTIONS, COLUMNS, existing)
        print(f"{len(existing)} rows of {NOT_FUNCTIONS.relative_to(ROOT)} synced with functions.csv")
        return

    candidates = [r for r in rows if is_candidate(r)]
    not_starts = (set(load_false_starts()) | {int(r["address"], 16) for r in candidates}
                  | {int(r["address"], 16) for r in existing})
    old, skipped_old = derive(existing, by_address, args.asm, args.exe, not_starts)
    new, skipped = derive(candidates, by_address, args.asm, args.exe, not_starts)
    skipped += skipped_old

    keep = old + [o for o in new if o["verdict"] == "dead" and args.move]
    moved = {o["address"] for o in keep} - {o["address"] for o in old}
    keep.sort(key=lambda o: int(o["address"], 16))
    write_csv(NOT_FUNCTIONS, COLUMNS, keep)
    if moved:
        write_csv(INVENTORY, inv_columns, [r for r in rows if r["address"] not in moved])
    dead_new = [o for o in new if o["verdict"] == "dead"]
    print(f"{NOT_FUNCTIONS.relative_to(ROOT)}: {len(keep)} rows "
          f"({len(moved)} moved from functions.csv); "
          f"{len(dead_new) - len(moved)} dead candidates still in functions.csv"
          + ("" if args.move else " (--move moves them)"))
    for o in old:
        if o["verdict"] != "dead":
            print(f"  NOT DEAD (already moved) {o['address']} {o['name']}: refs={o['refs']}")
    for r in skipped:
        print(f"  no parent: {r['address']} {r['name']}")
    for o in new:
        if o["verdict"] != "dead":
            print(f"  check {o['address']} {o['name']}: parent {o['parent']} {o['parent_status']}/"
                  f"{o['parent_hook']} inside={o['inside']} refs={o['refs']}")


if __name__ == "__main__":
    main()
