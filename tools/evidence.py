#!/usr/bin/env python3
"""What the original did, kept for good (docs/cleanup_plan.md, step 4).

    python tools/evidence.py collect     copy it together from all checkouts into evidence/
    python tools/evidence.py replace PLACE FILE   a kept result that turned out wrong, by a newer run
    python tools/evidence.py check       every file is there and as it was
    python tools/evidence.py pack FILE   one archive (.tar.gz) for another disk or the Mac

evidence/traces    the simulation's traces (tools/trace_cache.py; of today's trace format)
evidence/screens   pictures of the game (tools/check_screens.py)
evidence/menus     logs, traces and pictures of the menu scripts (tools/check_menus.py)
evidence/saves     what the original saved during a run, its traces and logs (tools/check_portable_saves.py)
evidence/system    what Windows' own functions answered (tools/check_portable_system.py, check_platform.py)
evidence/programs  what starts S3.EXE for a comparison (network and lobby games need it running)
evidence/list.json SHA-256 and size of every file

The checks look here first, so they work without the build that runs inside S3.EXE and
without the worktrees the results were made in. The pictures show the original's art:
the folder is not committed. A file that is there already is never overwritten by collect: if a checkout has another
version of it, it is named and the old one kept.
"""
import argparse
import glob
import hashlib
import json
import os
import shutil
import sys
import tarfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402

FOLDER = os.path.join(build_dirs.main_checkout(), "evidence")
LIST = os.path.join(FOLDER, "list.json")


def digest(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def read_list():
    if not os.path.exists(LIST):
        return {}
    with open(LIST, encoding="utf-8") as f:
        return json.load(f)


def write_list(known):
    os.makedirs(FOLDER, exist_ok=True)
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        json.dump(dict(sorted(known.items())), f, indent=0)


def candidates():
    """(file, its place below evidence/) of everything the checkouts keep of the original."""
    import trace_cache
    version = trace_cache.source_versions()[0]
    for checkout in build_dirs.checkouts():
        for entry in glob.glob(os.path.join(checkout, "build", "trace_cache", "*.json")):
            with open(entry, encoding="utf-8") as f:
                key = json.load(f)["key"]
            if key["trace_version"] == version:
                for path in (entry, entry[:-4] + "tsv"):
                    yield path, "traces/" + os.path.basename(path)
        screens = os.path.join(checkout, "build", "screen_cache")
        for path in glob.glob(os.path.join(screens, "*", "*")):
            yield path, "screens/" + os.path.relpath(path, screens).replace(os.sep, "/")
    runs = [path for checkout in build_dirs.checkouts()
            for path in glob.glob(os.path.join(checkout, "build", "*", "bin", "*", "save-during-run", "*-loadback-original.tsv"))]
    newest = {}
    for run in sorted(runs, key=os.path.getmtime):
        newest[os.path.basename(run).replace("-loadback-original.tsv", "")] = run
    for game, run in newest.items():
        for path in glob.glob(os.path.join(os.path.dirname(run), glob.escape(game) + "-*original*")):
            for file in glob.glob(os.path.join(path, "**"), recursive=True) if os.path.isdir(path) else [path]:
                if os.path.isfile(file):
                    yield file, "saves/" + os.path.relpath(file, os.path.dirname(run)).replace(os.sep, "/")
    answers = {}
    for folder, pattern in (("portable-checks", "*.txt"), ("platform-check", "windows*")):
        for path in sorted((p for checkout in build_dirs.checkouts() for p in glob.glob(os.path.join(checkout, "build", folder, pattern))),
                           key=os.path.getmtime):
            answers[folder + "/" + os.path.basename(path)] = path
    for name, path in answers.items():
        yield path, "system/" + name
    logs = [path for checkout in build_dirs.checkouts()
            for path in glob.glob(os.path.join(checkout, "build", "*", "bin", "*", "menu-check", "*-original.log"))]
    def worth(log):  # (one whole run per script: the newest with pictures)
        return os.path.isdir(log[:-4] + "-screens"), os.path.getmtime(log)
    best = {}
    for log in logs:
        name = os.path.basename(log)
        if name not in best or worth(log) > worth(best[name]):
            best[name] = log
    for log in best.values():
        folder, stem = os.path.dirname(log), os.path.basename(log)[:-4]
        for path in glob.glob(os.path.join(folder, stem + "*")):
            for file in glob.glob(os.path.join(path, "**"), recursive=True) if os.path.isdir(path) else [path]:
                if os.path.isfile(file):
                    yield file, "menus/" + os.path.relpath(file, folder).replace(os.sep, "/")


def collect():
    known, added, other = read_list(), 0, []
    for source, place in candidates():
        target = os.path.join(FOLDER, *place.split("/"))
        if place in known:
            if os.path.getsize(source) != known[place]["size"] or digest(source) != known[place]["sha256"]:
                other.append(f"{place}: {source}")
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copy2(source, target)
        known[place] = {"sha256": digest(target), "size": os.path.getsize(target)}
        added += 1
    write_list(known)
    total = sum(entry["size"] for entry in known.values())
    print(f"evidence: {added} files added, {len(known)} in all, {total / 1e9:.1f} GB")
    for line in other[:20]:
        print(f"  another version, not taken: {line}")
    if other:
        print(f"  {len(other)} files have another version somewhere")
    return 0


def replace(place, source):
    """A kept result that turned out wrong (made with other options, say), by a newer run of the original."""
    known = read_list()
    if place not in known:
        sys.exit(f"evidence: {place} isn't kept")
    target = os.path.join(FOLDER, *place.split("/"))
    shutil.copy2(source, target)
    known[place] = {"sha256": digest(target), "size": os.path.getsize(target)}
    write_list(known)
    print(f"evidence: replaced {place}")
    return 0


def check():
    known = read_list()
    bad = [place for place, entry in known.items()
           if not os.path.exists(os.path.join(FOLDER, place)) or digest(os.path.join(FOLDER, place)) != entry["sha256"]]
    for place in bad[:20]:
        print(f"  missing or changed: {place}")
    print(f"evidence: {len(known)} files, {len(bad)} missing or changed")
    return 1 if bad or not known else 0


def pack(target):
    with tarfile.open(target, "w:gz", compresslevel=3) as archive:
        archive.add(FOLDER, arcname="evidence")
    print(f"evidence: {target}, {os.path.getsize(target) / 1e9:.1f} GB")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("command", choices=["collect", "replace", "check", "pack"])
    parser.add_argument("file", nargs="?")
    parser.add_argument("source", nargs="?", help="replace: the new file")
    args = parser.parse_args()
    if args.command == "pack":
        if not args.file:
            parser.error("pack needs a file")
        return pack(args.file)
    if args.command == "replace":
        if not args.source:
            parser.error("replace needs a kept file's place and the new file")
        return replace(args.file, args.source)
    return {"collect": collect, "check": check}[args.command]()


if __name__ == "__main__":
    sys.exit(main())
