#!/usr/bin/env python3
"""What the last phase, the clean-up, has left to do (docs/cleanup_plan.md; the "Clean-up" tab of
docs/progress.html).

    python tools/cleanup.py                  the counts
    python tools/cleanup.py --list casts     the files with one of the old habits (HABITS), most first
    python tools/cleanup.py --record         also write today's point into docs/cleanup_progress.json

Reads the sources as text, no build. Two measures:

  scaffolding  lines of code that exist only because the original had to be taken apart and compared
               with (SCAFFOLDING): they are deleted, not rewritten
  habits       places in the game's code that look like the original's machine code or its compiler
               rather than like C++ of today (HABITS): they are rewritten. Counted in what the portable
               program compiles (tools/windows_code.py), without comments and texts; addresses in
               comments don't count, they stay as long as they help.

A count is a direction, not a grade: a cast can be right where a file format is read. What may stay is
decided per step in the plan, not here.
"""

import argparse
import collections
import datetime
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import windows_code  # noqa: E402  (which lines and files belong to the game)

ROOT = windows_code.ROOT
RECORD = os.path.join(ROOT, "docs", "cleanup_progress.json")

HABITS = {
    "conventions": ("Calling conventions of the original", r"\b__(?:fast|this|std|c)call\b"),
    "casts": ("Casts between unrelated types", r"\breinterpret_cast\b"),
    "addresses": ("Addresses in S3.EXE", r"\b0x00[4-9a-fA-F][0-9a-fA-F]{5}\b"),
    "hooks": ("Registrations of replaced functions", r"\bS3RE_(?:HOOK|PASSTHROUGH)\w*\s*\("),
    "unknown": ("Fields nobody has named yet", r"\bunk\w*"),
    "ownership": ("Memory freed by hand", r"\bdelete\b(?!\s*[;(])|\b\w*OperatorDelete\s*\("),
    "layout": ("Records pinned to the original's bytes", r"#\s*pragma\s+pack|\boffsetof\s*\("),
}
PATTERNS = {key: re.compile(pattern) for key, (_, pattern) in HABITS.items()}

GENERATED = re.compile(r"s3re/(msvc6/(static_stub|static_init|class_data|vtable_tables|thunks_)|host/(code_targets|data_pointers))")
SCAFFOLDING = {
    "tests": "Tests that call the original function beside ours",
    "hooks": "Hooks, launcher and host of the build that runs inside S3.EXE",
    "generated": "Generated tables and stubs of the original's compiler",
    "tooling": "Recording, replay and traces",
    "emulator": "Emulator specs",
    "libraries": "Copies of 1998's libraries (Microsoft's, Watcom's, libpng, zlib)",
}


def kind_of(path, game, group):
    if group == "tests":
        return "tests"
    if GENERATED.match(path):
        return "generated"
    if path.startswith(("s3re/msvc6/", "s3re/watcom/", "s3re/thirdparty/")):
        return "libraries"
    if group == "tooling":
        return "tooling"
    if game is False:
        return "hooks"
    return None


def measure():
    excluded = windows_code.left_out()
    lines, habits, per_file = collections.Counter(), collections.Counter(), {}
    folders = collections.defaultdict(lambda: [0, 0, 0])
    for folder, _, names in os.walk(windows_code.SOURCE):
        for name in names:
            if not name.endswith((".cpp", ".h", ".c", ".inc")):
                continue
            full = os.path.join(folder, name)
            path = os.path.relpath(full, windows_code.SOURCE).replace("\\", "/")
            game, group = windows_code.group_of(path, excluded)
            text = open(full, encoding="utf-8").read()
            total, kind = text.count("\n"), kind_of(path, game, group)
            if kind:
                lines[kind] += total
                continue
            if game is None:  # (src/platform, src/portable: new code)
                lines["game"] += total
                continue
            active = list(windows_code.active_lines(text))
            lines["game"] += len(active)
            lines["tests"] += max(0, total - len(active))  # (tests stand under the code they test)
            found = collections.Counter()
            for _, line, header in active:
                if not header:
                    for key, pattern in PATTERNS.items():
                        found[key] += len(pattern.findall(line))
            found = +found
            habits.update(found)
            per_file[path] = found
            row = folders[group]
            row[0] += 1
            row[1] += bool(found)
            row[2] += sum(found.values())
    specs = os.path.join(ROOT, "tools", "emutest")
    for folder, _, names in os.walk(specs):
        for name in names:
            if name.endswith(".py"):
                lines["emulator"] += open(os.path.join(folder, name), encoding="utf-8").read().count("\n")
    point = {"date": datetime.date.today().isoformat(), "gameLines": lines["game"],
             "scaffolding": {key: lines[key] for key in SCAFFOLDING},
             "habits": {key: habits[key] for key in HABITS},
             "files": len(per_file), "filesLeft": sum(bool(f) for f in per_file.values())}
    rows = [{"name": n, "files": a, "left": b, "places": c}
            for n, (a, b, c) in sorted(folders.items(), key=lambda item: -item[1][2])]
    return point, rows, per_file


def record(point, folders):
    """Today's point (a later one of the day replaces it; the first stays as the start)."""
    data = json.load(open(RECORD, encoding="utf-8"))
    data["points"] = [p for p in data["points"] if p["date"] != point["date"] or p.get("start")]
    data["points"].append(point if data["points"] else {**point, "start": True})
    data["folders"] = folders
    data["names"] = {"scaffolding": SCAFFOLDING, "habits": {key: name for key, (name, _) in HABITS.items()}}
    with open(RECORD, "w", encoding="utf-8", newline="\n") as out:
        json.dump(data, out, indent=2, ensure_ascii=False)
        out.write("\n")
    print("recorded in docs/cleanup_progress.json")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--list", choices=HABITS, help="the files with this habit, most first")
    parser.add_argument("--record", action="store_true", help="write today's point into docs/cleanup_progress.json")
    args = parser.parse_args()
    point, folders, per_file = measure()
    if args.list:
        for path, found in sorted(per_file.items(), key=lambda item: -item[1][args.list]):
            if found[args.list]:
                print(f"{found[args.list]:6}  src/{path}")
        return 0
    print(f"lines to delete: {sum(point['scaffolding'].values()):,} (the game itself: {point['gameLines']:,})")
    for key, name in SCAFFOLDING.items():
        print(f"{point['scaffolding'][key]:9,}  {name}")
    print(f"places to rewrite: {sum(point['habits'].values()):,}, in {point['filesLeft']:,} of {point['files']:,} files")
    for key, (name, _) in HABITS.items():
        print(f"{point['habits'][key]:9,}  {name} ({key})")
    if args.record:
        record(point, folders)
    return 0


if __name__ == "__main__":
    sys.exit(main())
