"""Which whole-game checks a batch needs (user decision 2026-12-21).

Compares the direct build with code_diff's reference (`code_diff.py save`
on the clean tree before the batch) like code_diff does, then looks again
at the changed functions with every data address blanked out and every
call target replaced by a digest of the callee's own code. A function that
is equal that way only had variables move or a callee renamed: it needs no
whole-game check. Each function that really changed is mapped to the
S3.EXE functions of its source file (`S3RE_HOOK*(address, Name)`: its own
hook when the names match, otherwise every hook of the file), and those to
the whole-game sources that call them (`re/whole_game_calls.csv`), and the
sources to the checks of `build/allchkm.sh`.

  python tools/select_checks.py                 the report and the checks
  python tools/select_checks.py --names         only the check names, space-separated
  ... --build DIR                               another build (as code_diff.py)

Not a replacement for the full set: all 14 checks still run every ~3
batches and at the end of a session (side effects such as the heap bug of
2903e33c don't show in the changed functions). Blanking data addresses can
hide a function that now reads another variable; the full runs catch that.
"""

from __future__ import annotations

import argparse
import csv
import glob
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools", "emutest"))
import code_diff  # noqa: E402
import changed  # noqa: E402

csv.field_size_limit(1 << 30)

HOOK = re.compile(r"S3RE_HOOK\w*\(\s*(0x[0-9a-fA-F]+)\s*,\s*(\w+)")

# allchkm.sh's checks, in its order.
CHECKS = ["faultmci", "faultsound", "faulttimer", "focusloss", "lobby", "lobbypatch", "lobbygame",
          "ai", "save", "random", "spells", "saveduring", "menus", "lan"]


# Rough minutes per check (2026-12-21 runs): the cover below prefers cheap ones.
MINUTES = {"faultmci": 1, "faultsound": 1, "faulttimer": 1, "focusloss": 2, "lobby": 14, "lobbypatch": 3,
           "lobbygame": 9, "ai": 4, "save": 2, "random": 3, "spells": 5, "saveduring": 3, "menus": 20,
           "lan": 6}


NARROW = {"faultmci", "faultsound", "faulttimer", "focusloss"}


def cover(needed: dict[str, set[str]]) -> list[str]:
    """A cheap set of checks that together call every changed function once
    (greedy weighted set cover): one whole-game run per function is the
    evidence standard; the full set every ~3 batches does the rest."""
    left = set().union(*needed.values()) if needed else set()
    chosen: list[str] = []
    # The fault and focus-loss checks compare less (their own lines, short
    # runs): only for functions that no other check calls.
    for pool in ([c for c in needed if c not in NARROW], [c for c in needed if c in NARROW]):
        while left and pool:
            best = max(pool, key=lambda c: (len(needed[c] & left) / MINUTES.get(c, 10), -CHECKS.index(c)))
            if not needed[best] & left:
                break
            chosen.append(best)
            left -= needed[best]
    return [c for c in CHECKS if c in chosen]


def check_of(source: str) -> str:
    """The allchkm.sh check that comes closest to a whole_game_calls.csv source."""
    kind, _, detail = source.partition(":")
    if kind == "lan":
        return "lan"
    if kind == "lobby":
        if detail == "patch":
            return "lobbypatch"
        if detail.startswith("tcpip") or detail == "warp":
            return "lobbygame"
        return "lobby"
    if kind in ("menu", "mission"):
        return "menus"
    if kind == "random":
        return "random"
    if kind == "replay":
        return "ai"
    if kind == "save":
        return "save"
    if kind in ("save-during-run", "save-load-back"):
        return "saveduring"
    if kind == "spells":
        return "spells"
    if kind == "scripted":
        return {"fault-mci-open": "faultmci", "fault-dsound-create": "faultsound",
                "fault-mm-timer": "faulttimer", "focus-loss-2": "focusloss"}.get(detail, "ai")
    return "ai"


def short(key: str) -> str:
    """'file.obj ?Name@@' -> 'Name'."""
    name = key.split(" ", 1)[1]
    return name[1:].split("@")[0] if name.startswith("?") else name


def symbols_named(code: changed.CodeFingerprints, key: str) -> list[int]:
    obj, name = key.split(" ", 1)
    return sorted(a for a, (n, o) in code.symbols.items()
                  if o == obj and changed.base_name(changed.stable_name(n)) == name and code._in_text(a))


def is_address(code: changed.CodeFingerprints, value: int) -> bool:
    """Also constants the compiler derived from data addresses (`mov eax,
    &array[n]; sub eax, p`: past the image's end, 0x10de3c00 on 88d047cf):
    every 32-bit value up to 16 MB above the image base counts as one.
    Real numbers that large are rare; the full runs catch the rest."""
    return code_diff.is_address(code, value) or code.base <= value < code.base + 0x1000000


def loose(code: changed.CodeFingerprints, symbol: int, cache: dict, depth: int = 0) -> str:
    """Digest of a function's instructions with data addresses blanked and
    call/jump targets outside it replaced by the callee's (shallow) digest."""
    if (symbol, depth) in cache:
        return cache[symbol, depth]
    body = bytes(code._bytes(symbol)).rstrip(b"\xcc")
    end = symbol + len(body)
    lines = []
    for ins in code.disassembler.disasm(body, symbol):
        text = ins.op_str
        for op in ins.operands:
            value = (op.imm if op.type == 2 else op.mem.disp if op.type == 3 else 0) & 0xFFFFFFFF
            if not is_address(code, value):
                continue
            if symbol <= value < end:
                label = f"self+{value - symbol:#x}"
            elif op.type == 2 and (ins.group(1) or ins.group(2)) and code._in_text(value):  # jump/call
                target = code.symbol_at(value)
                label = "CODE" if depth or target is None else "CALL:" + loose(code, target, cache, 1)
            else:
                label = "DATA"
            text = text.replace(hex(value), label)
        lines.append(f"{ins.mnemonic} {text}")
    result = hashlib.sha1("\n".join(lines).encode()).hexdigest()
    cache[symbol, depth] = result
    return result


def digests(code, key, cache) -> list[str]:
    return sorted(loose(code, s, cache) for s in symbols_named(code, key))


def hooks_by_object() -> dict[str, list[tuple[int, str]]]:
    result: dict[str, list[tuple[int, str]]] = {}
    for path in glob.glob(os.path.join(ROOT, "src", "s3re", "**", "*.cpp"), recursive=True):
        text = open(path, encoding="utf-8", errors="replace").read()
        found = [(int(a, 16), n) for a, n in HOOK.findall(text)]
        if found:
            result.setdefault(os.path.basename(path)[:-4].lower() + ".obj", []).extend(found)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", default=os.path.join(ROOT, "build", "x86-direct", "bin", "Release"))
    parser.add_argument("--names", action="store_true")
    args = parser.parse_args()
    before, after = code_diff.load(code_diff.REFERENCE), code_diff.load(args.build)
    old, now = code_diff.digests(before), code_diff.digests(after)
    from collections import Counter
    differ = sorted(k for k in old.keys() & now.keys() if Counter(old[k]) != Counter(now[k]))
    new, gone = sorted(now.keys() - old.keys()), sorted(old.keys() - now.keys())
    cb, ca = {}, {}
    real, moved = [], []
    for key in differ:
        (moved if digests(before, key, cb) == digests(after, key, ca) else real).append(key)
    gone_digests = Counter(d for k in gone for d in digests(before, k, cb))
    renamed, added = [], []
    for key in new:
        d = digests(after, key, ca)
        if d and all(gone_digests[x] > 0 for x in d):
            renamed.append(key)
        else:
            added.append(key)

    hooks = hooks_by_object()
    calls: dict[int, set[str]] = {}
    with open(os.path.join(ROOT, "re", "whole_game_calls.csv"), newline="", encoding="utf-8") as f:
        reader = csv.reader(f)
        header = next(reader)
        for row in reader:
            calls[int(row[0], 16)] = {header[i] for i in range(1, len(row)) if row[i] not in ("", "0")}

    needed: dict[str, set[str]] = {}
    uncalled = []
    for key in real + added:
        obj = key.split(" ", 1)[0].lower()
        file_hooks = hooks.get(obj, [])
        own = [a for a, n in file_hooks if n == short(key)]
        addresses = own or [a for a, _ in file_hooks]
        sources = set().union(*(calls.get(a, set()) for a in addresses)) if addresses else set()
        if not sources:
            uncalled.append(key)
        for source in sources:
            needed.setdefault(check_of(source), set()).add(short(key))
    checks = cover(needed)
    if args.names:
        print(" ".join(checks))
        return 0
    print(f"{len(differ)} changed: {len(real)} really, {len(moved)} only moved data or renamed callees; "
          f"{len(new)} new ({len(renamed)} renamed), {len(gone)} gone")
    for title, keys in (("really", real), ("added", added), ("moved", moved), ("renamed", renamed)):
        for key in keys:
            print(f"  {title:8}{key}")
    for key in uncalled:
        print(f"  no whole-game source calls the hooks of {key.split(' ')[0]} ({short(key)})")
    print("checks:", " ".join(checks) or "(none)",
          f"(~{sum(MINUTES.get(c, 10) for c in checks)} min; {len(needed)} checks call something changed)")
    for check in checks:
        names = sorted(needed[check])
        print(f"  {check}: {', '.join(names[:6])}{' ...' if len(names) > 6 else ''}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
