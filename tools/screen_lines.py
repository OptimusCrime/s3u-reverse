#!/usr/bin/env python3
"""Screen hashes in s3re.log: parse and compare (reusable by every check).

The DLL logs "screen: <label> <hash> <w>x<h>x<bits>" (or "screen: <label>
unavailable") at defined points of a run (src/s3re/tooling/screen_hash.cpp,
LogMenuScreen; tools/check_menus.py). Two runs show the same thing when
their screen lines are the same labels, in the same order, with the same
hashes.

Usage: python tools/screen_lines.py LOG_A LOG_B   (exit code 0 = same)
"""

import re
import sys

SCREEN = re.compile(r"\] screen: (\S+) (unavailable|[0-9a-f]{16} \d+x\d+x\d+)")


def parse(log_text):
    """[(label, value)] in log order; value is "hash WxHxB" or "unavailable"."""
    return [(m.group(1), m.group(2)) for m in SCREEN.finditer(log_text)]


def compare(a, b, require=()):
    """Compares two parsed lists. Returns (ok, report lines).

    `require`: labels that must be present (with a hash) in both."""
    report = []
    ok = True
    labels_a = [label for label, _ in a]
    labels_b = [label for label, _ in b]
    if labels_a != labels_b:
        ok = False
        report.append(f"different screens: {labels_a} vs {labels_b}")
    values_b = dict(b)
    for label, value in a:
        other = values_b.get(label)
        if other is None:
            continue
        if value == "unavailable" or other == "unavailable":
            ok = False
            report.append(f"  {label}: {value} vs {other} (no hash)")
        elif value != other:
            ok = False
            report.append(f"  {label}: {value} vs {other} DIFFERENT")
        else:
            report.append(f"  {label}: {value} same")
    for label in require:
        if label not in dict(a) or label not in values_b:
            ok = False
            report.append(f"  required screen {label} missing")
    return ok, report


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    texts = [open(p, encoding="utf-8", errors="replace").read() for p in sys.argv[1:]]
    ok, report = compare(parse(texts[0]), parse(texts[1]))
    print("\n".join(report))
    print("same" if ok else "DIFFERENT")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
