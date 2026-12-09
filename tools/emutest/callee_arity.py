"""Checks the argument counts of stubbed callees against S3.EXE's `ret N`.

A callee stub declared with the wrong argument count can hide a wrong call
in our code: when the original pushes an argument of the next call before
calling a callee (`push 1; push team; call TeamRow; push eax; call
GetCellUpDown` = GetCellUpDown(TeamRow(team), 1)), a reading of the
assembly that gives TeamRow two arguments and GetCellUpDown one balances the
stack in the original, in our code and in both stubs alike, so neither the
in-process test nor the emulator spec sees a difference (2026-12-09,
CGameSetupDialog::ReadControls and CMenuSharedData's constructor; in the
game the Debug CRT's "ESP not saved" check fired).

Checked: every emulator spec callee with a "thiscall" or "stdcall" count
(tools/emutest/specs) and every in-process stub `.This<A, N>()` /
`.Std<A, N>()` in src/s3re (A an address or a `constexpr std::uintptr_t`
of the same file) against the callee's `ret N` in build/s3.asm, when all
the `ret`s of the callee's function (bounded by the next start in
re/functions.csv) agree (functions with catch blocks, whose blocks end in a
bare `ret`, are skipped). Addresses that specs use as probes for something
other than the function there are listed in INTENTIONAL.

Usage: python tools/emutest/callee_arity.py [--asm build/s3.asm]
Exit code 1 when a count differs.
"""

from __future__ import annotations

import argparse
import bisect
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))

import asm_tools  # noqa: E402

# Addresses used as probes for something else than the function at that
# address (spec comments say so), and specs whose callee tuples mean
# something else (the forwarding thunks' "3").
INTENTIONAL = {
    0x0041abd0,  # DLG_METHOD_PROBE (specs/ui.py): a fake virtual method
    0x006308ea,  # COS_MODULE_PROBE (specs/framework.py): an int3, never executed
    0x0060b500,  # OS_ALLOCATOR (specs/logic.py) in CLogicThread_OnStart: a probed link allocator
    0x00401010,  # a probe address in Lobby_CSocketAddress_GetText's spec
}
THUNK_SPEC = re.compile(r"(_thunk$|^JmpThunk_|^AdjustorThunk_|^VtordispThunk_)")


def ret_sizes(asm, addresses, starts, start):
    end = asm_tools.function_end(starts, start) if start < starts[-1] else start + 0x1000
    i = bisect.bisect_left(addresses, start)
    head = [asm[k][1].split() for k in range(i, min(i + 3, len(asm)))]
    if [h[:1] for h in head] == [["push"], ["mov"], ["push"]] and head[2][1:] == ["0FFFFFFFFh"]:
        return set()  # an EBP frame with try/catch: its catch blocks end in a bare `ret`
    sizes = set()
    while i < len(asm) and asm[i][0] < end:
        text = asm[i][1].split()
        if text and text[0] == "ret":
            sizes.add(int(text[1].rstrip("h"), 16) if len(text) > 1 else 0)
        i += 1
    return sizes


def spec_callees():
    import specs
    for spec in specs.SPECS:
        if THUNK_SPEC.search(spec.ours):
            continue
        for address, callee in (getattr(spec, "callees", None) or {}).items():
            if (isinstance(callee, tuple) and len(callee) >= 2 and isinstance(callee[0], int)
                    and callee[1] in ("thiscall", "stdcall")):
                yield address, callee[0], f"spec {spec.ours}"


STUB = re.compile(r"\b(?:This|Std)<\s*(\w+)\s*,\s*(\d+)\s*>\s*\(\s*\)")
CONSTANT = re.compile(r"constexpr\s+std::uint(?:ptr|32)_t\s+(\w+)\s*=\s*(0x[0-9a-fA-F]+)")


def stub_callees():
    for folder, _, files in os.walk(os.path.join(ROOT, "src", "s3re")):
        for name in files:
            if not name.endswith((".cpp", ".h")):
                continue
            path = os.path.join(folder, name)
            text = open(path, encoding="utf-8", errors="replace").read()
            constants = {m.group(1): int(m.group(2), 16) for m in CONSTANT.finditer(text)}
            for m in STUB.finditer(text):
                token, count = m.group(1), int(m.group(2))
                address = int(token, 16) if token.startswith("0x") else constants.get(token)
                if address is not None:
                    line = text.count("\n", 0, m.start()) + 1
                    yield address, count, f"{os.path.relpath(path, ROOT)}:{line}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--asm", default=os.path.join(ROOT, "build", "s3.asm"))
    args = parser.parse_args()
    if not os.path.exists(args.asm):
        print(f"callee_arity: {args.asm} not found (docs/tools/analysis.md: build/s3.asm)")
        return 2
    asm = asm_tools.read_asm(args.asm)
    addresses = [a for a, _ in asm]
    starts = asm_tools.load_starts()
    differences = collections.defaultdict(list)
    for address, count, where in list(spec_callees()) + list(stub_callees()):
        if address in INTENTIONAL or address < 0x00401000 or address >= 0x0063a000:
            continue
        sizes = ret_sizes(asm, addresses, starts, address)
        if len(sizes) == 1 and next(iter(sizes)) != 4 * count:
            differences[(address, next(iter(sizes)))].append(f"{where} ({count})")
    for (address, size), places in sorted(differences.items()):
        print(f"0x{address:08x} ret {size} ({size // 4} argument(s)), stubbed with another count in:")
        for place in places:
            print(f"    {place}")
    print(f"callee_arity: {len(differences)} callee(s) with a different count")
    return 1 if differences else 0


if __name__ == "__main__":
    sys.exit(main())
