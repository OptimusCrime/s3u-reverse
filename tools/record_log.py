#!/usr/bin/env python3
"""Record the call counts of one passing check run from its s3re.log.

Usage: python tools/record_log.py --source SOURCE --ticks T --log PATH [--note TEXT]

For checks whose script doesn't record by itself (or ran with --no-record,
e.g. in a worktree whose results are merged later): reads the "calls
<name> <n>" lines of the ours-run s3re.log at PATH and merges them into
re/whole_game_calls.csv as SOURCE (tools/whole_game.py record_named; the
source must match whole_game.SOURCE_RE). Run it only for a run that
matched the original.
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import whole_game  # noqa: E402

CALLS = re.compile(r"\bcalls (\w+) (\d+)$")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--source", required=True)
    parser.add_argument("--ticks", type=int, required=True)
    parser.add_argument("--log", required=True)
    parser.add_argument("--note", default="")
    args = parser.parse_args()
    counts = {}
    with open(args.log, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = CALLS.search(line.rstrip())
            if m:
                counts[m.group(1)] = max(int(m.group(2)), counts.get(m.group(1), 0))
    if not counts:
        print(f"no 'calls' lines in {args.log}")
        return 1
    added, updated = whole_game.record_named(args.source, args.ticks, counts, args.note)
    called = sum(1 for c in counts.values() if c)
    print(f"{args.source}: {called} of {len(counts)} hooks called; "
          f"re/whole_game_calls.csv: {added} rows added, {updated} updated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
