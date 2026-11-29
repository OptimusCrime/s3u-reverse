#!/usr/bin/env python3
"""Hooked functions with branches into the bytes their hook overwrites.

A hook (Detours) replaces the first instructions of the original function,
at least 5 bytes (a jmp to our code), and its Original_ trampoline holds a
copy of those instructions followed by a jump back to the first instruction
after them. A branch whose target lies inside the overwritten instructions
(start < target < start + length, where length is the size of the whole
instructions that cover the first five bytes) lands in the middle of the jmp:
calling the original through Original_ then crashes or runs garbage (found
with DirectX::CGameThread::Main 0x5b63d0, whose loop jumps back to
0x5b63d4; its test puts the prologue back before calling the original).
A branch to the start itself from inside the function (a loop or a
recursive call back to the first instruction) goes to our replacement
instead, so a test through Original_ would silently run ours from the
second iteration on; those are listed too ("start").

The scan covers every direct jmp/jcc/call/loop/jcxz in build/s3.asm
(from any function, not only the hooked one) against every function of
re/functions.csv whose hook column is not "none". Passthrough hooks
(S3RE_PASSTHROUGH) run the original through its trampoline in the game
itself, so a finding there matters outside tests too.

Usage:
  python tools/prologue_branches.py [--asm build/s3.asm] [--all-hooks]
    --all-hooks  also lists functions whose inventory hook is "none"
                 (to see which would be affected once hooked)
Exit code 1 when a hooked function has a finding not in HANDLED (docs/tools/analysis.md).
"""

from __future__ import annotations

import argparse
import bisect
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import asm_tools  # noqa: E402

BRANCH = re.compile(r"^(j[a-z]+|call|loop[a-z]*)\s+([0-9A-F]{8})$")
OVERWRITE = 5  # bytes of the jmp Detours writes

# Branch sources that are data dumpbin decoded as code (jump tables or
# padding between functions), with the reason.
NOT_CODE = {
    0x005973C9: "inside the jump-table bytes after 0x5973b6 (dumpbin desyncs before StaticInitEntry_7e8088)",
    0x0060F941: "inside the jump table 0x60f930 before Win32::CWindowBase::CWindowBase",
}

# Findings already handled, with where (checked 2026-11-29, wip/drawer-r10).
HANDLED = {
    0x005B63D0: "its test restores the prologue (directx_gamebase_tests.cpp RunOriginalMain)",
    0x0060D6B0: "its test runs the original bytes (win32_timer_queue.cpp OriginalRunBytes)",
    # Recursive calls to the start: Original_ recurses into ours in-process;
    # the emulator specs run the original's own recursion (AI_* / DeleteNote).
    0x00551330: "recursion; emulator spec CComputerPlayer_DeleteNote runs the original's",
    0x00559ED0: "recursion; emulator spec AI_SiteTree_EraseSubtree runs the original's",
    0x0055ABC0: "recursion; emulator spec AI_SiteTree_CopySubtree runs the original's",
    0x0059CAE0: "recursion; emulator spec AI_FieldMap_EraseSubtree runs the original's",
    0x005A19A0: "recursion; emulator spec Credits_TextStueck_Destroy runs the original's",
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--asm", default=os.path.join(asm_tools.ROOT, "build", "s3.asm"))
    parser.add_argument("--all-hooks", action="store_true")
    options = parser.parse_args()

    asm = asm_tools.read_asm(options.asm)
    inventory = asm_tools.load_inventory()
    starts = asm_tools.load_starts()
    addresses = [a for a, _ in asm]

    # Length of the overwritten instructions of every candidate function.
    hooked = {}
    for start, row in inventory.items():
        if row["hook"] == "none" and not options.all_hooks:
            continue
        i = bisect.bisect_left(addresses, start)
        if i == len(addresses) or addresses[i] != start:
            continue
        j = i
        while j < len(addresses) and addresses[j] < start + OVERWRITE:
            j += 1
        if j == len(addresses):
            continue
        hooked[start] = addresses[j] - start
    hooked_starts = sorted(hooked)

    findings = []
    for address, ins in asm:
        m = BRANCH.match(ins)
        if not m or address in NOT_CODE:
            continue
        target = int(m.group(2), 16)
        k = bisect.bisect_right(hooked_starts, target) - 1
        if k < 0:
            continue
        start = hooked_starts[k]
        if not start <= target < start + hooked[start]:
            continue
        if target == start:
            # Only branches from inside the function itself matter here;
            # every other caller is meant to reach the hook.
            if asm_tools.containing(starts, address) != start:
                continue
            kind = "start"
        else:
            kind = "inside"
        findings.append((start, kind, address, ins, target))

    for start, kind, address, ins, target in findings:
        row = inventory[start]
        note = HANDLED.get(start)
        print(f"{start:#010x} {row['name']} hook={row['hook']} overwritten={hooked[start]} "
              f"{kind}: {address:08X} {ins}" + (f"  [handled: {note}]" if note else ""))
    open_ = {f[0] for f in findings if f[0] not in HANDLED}
    print(f"{len(findings)} branches into overwritten prologues "
          f"({len({f[0] for f in findings})} functions, {len(open_)} not handled, {len(hooked)} scanned)")
    return 1 if open_ and not options.all_hooks else 0


if __name__ == "__main__":
    sys.exit(main())
