#!/usr/bin/env python3
"""Cache of reference traces of the ORIGINAL code, for whole-game checks.

A run with `s3re_launcher --original` is fully determined by its inputs:
S3.EXE (SHA-checked by the launcher), the recording or savegame, the
launcher options that affect the game (seed, map, --fast, game options
after `--`, ...), the number of ticks, and the DLL code that still runs in
original mode (the tooling: trace, replay, seed, load-save, fast hooks).
So check_replay.py / check_save.py --against-original store the original's
trace here and reuse it instead of running the original every time.

Cache key (all of it; a change of any part is a miss):
  - SHA-256 of S3.EXE and of the input file (recording or savegame). For a
    command recording it is the SHA-256 of its content in normal form
    (tools/command_log.py: version 4 text, own comments dropped), so a
    binary recording and its version 4 conversion, or a v4 file with
    edited comments, share one entry ("recording:<sha>")
  - the launcher arguments of the run, without --exit-after-ticks and
    --timeout, with file paths replaced by their SHA-256 (as above)
  - the trace format version ("s3re determinism trace vN", read from
    s3re.dll) and the original-mode tooling version (S3RE_ORIGINAL_TOOLING
    _VERSION in src/s3re/tooling/version.h, read from s3re.dll; bump it when
    that code changes)
  - the kind of check (replay, save or random-map; a random map has no
    input file: its map, seed and generator options are launcher arguments)
  Fast and normal speed are part of the arguments, so they have separate
  entries.
The number of ticks is not part of the key: an entry from a longer run
serves a shorter one, cut to the shorter run's ticks (both traces are then
compared up to the tick before the last one, because the last tick of a
run can be cut short).

Only the trace is cached. The call counts and first-call ticks come from
the run with our code, so nothing else of the original run is needed.

Storage: build/trace_cache/<key hash>.tsv (the trace) and .json (the key,
ticks, the tick the run counted from, date). Delete the folder to clear it,
or `python tools/trace_cache.py prune [--build Debug]` to remove the entries
that the current s3re.dll can no longer use (other trace format or tooling
version, or another S3.EXE), plus `--older-than DAYS`.

Options added to the checks (add_arguments): --no-cache (always run the
original, don't store), --refresh-cache (run the original and replace the
entry), --verify-cache (run the original and check that it equals the
cached trace; a sanity check, e.g. after changing tooling code).
"""

import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402

CACHE_DIR = os.path.join(ROOT, "build", "trace_cache")
KEPT_DIR = os.path.join(build_dirs.main_checkout(), "evidence", "traces")  # tools/evidence.py

_sha_cache = {}
_content_cache = {}


def content_sha256(path):
    """sha256(path), or for a command recording "recording:" + the SHA-256
    of its normal form (what a replay uses: header and command bytes)."""
    path = os.path.abspath(path)
    stat = os.stat(path)
    key = (path, stat.st_size, stat.st_mtime_ns)
    if key not in _content_cache:
        data = open(path, "rb").read()
        value = None
        if data.startswith((b"S3RECMD2", b"S3RECMD3", b"s3re-recording 4")):
            sys.path.insert(0, os.path.join(ROOT, "tools"))
            import command_log
            try:
                text = command_log.format_text(command_log.parse(data))
                value = "recording:" + hashlib.sha256(text.encode("utf-8")).hexdigest()
            except command_log.FormatError:
                value = None
        _content_cache[key] = value or sha256(path)
    return _content_cache[key]


def sha256(path):
    path = os.path.abspath(path)
    stat = os.stat(path)
    key = (path, stat.st_size, stat.st_mtime_ns)
    if key not in _sha_cache:
        h = hashlib.sha256()
        with open(path, "rb") as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
        _sha_cache[key] = h.hexdigest()
    return _sha_cache[key]


def dll_versions(bin_dir):
    """(trace format version, original-mode tooling version) from s3re.dll, or from the sources
    where that build doesn't exist (any more)."""
    if not os.path.exists(os.path.join(bin_dir, "s3re.dll")):
        return source_versions()
    with open(os.path.join(bin_dir, "s3re.dll"), "rb") as f:
        data = f.read()
    trace = re.search(rb"s3re determinism trace v(\d+)", data)
    tooling = re.search(rb"s3re original-mode tooling version (\d+)", data)
    return (int(trace.group(1)) if trace else None,
            int(tooling.group(1)) if tooling else None)


def source_versions():
    """The same from this checkout's sources (where there is no s3re.dll: Linux)."""
    def read(*path):
        with open(os.path.join(ROOT, "src", "s3re", "tooling", *path), encoding="utf-8") as f:
            return f.read()
    return (int(re.search(r"s3re determinism trace v(\d+)", read("trace", "determinism.cpp"))[1]),
            int(re.search(r"s3re original-mode tooling version (\d+)", read("version.h"))[1]))


def add_arguments(parser):
    group = parser.add_argument_group("reference trace cache (tools/trace_cache.py)")
    group.add_argument("--no-cache", action="store_true",
                       help="always run the original for the reference; don't use or store "
                            "the cache")
    group.add_argument("--refresh-cache", action="store_true",
                       help="run the original and replace the cached reference")
    group.add_argument("--verify-cache", action="store_true",
                       help="run the original and check it against the cached reference")


_DROP_WITH_VALUE = {"--exit-after-ticks", "--timeout"}


def make_key(kind, bin_dir, game_dir, input_file, launcher_args):
    """The cache key of an original run. launcher_args: the run's launcher
    arguments (file arguments are replaced by their hashes)."""
    args = []
    skip = False
    for arg in launcher_args:
        if skip:
            skip = False
            continue
        if arg in _DROP_WITH_VALUE:
            skip = True
            continue
        if os.path.isfile(arg):
            arg = "file:" + content_sha256(arg)
        args.append(arg)
    trace_version, tooling_version = dll_versions(bin_dir)
    return {
        "kind": kind,
        "exe_sha256": sha256(os.path.join(game_dir, "S3.EXE")),
        "input_sha256": content_sha256(input_file) if input_file else None,
        "args": args,
        "trace_version": trace_version,
        "tooling_version": tooling_version,
    }


def _key_hash(key):
    return hashlib.sha256(json.dumps(key, sort_keys=True).encode()).hexdigest()[:24]


def exit_base(log_text):
    """The tick --exit-after-ticks counted from, from s3re.log."""
    m = re.search(r"\(\d+ ticks after (\d+)\); ending the game", log_text)
    return int(m.group(1)) if m else None


def lookup(key, ticks):
    """A cached entry (dict with 'trace', 'ticks', 'base') covering at least
    `ticks` ticks, or None."""
    if None in (key["trace_version"], key["tooling_version"]):
        return None
    for folder in (KEPT_DIR, CACHE_DIR):
        stem = os.path.join(folder, _key_hash(key))
        try:
            with open(stem + ".json", encoding="utf-8") as f:
                entry = json.load(f)
        except (OSError, ValueError):
            continue
        if entry.get("key") == key and entry.get("ticks", 0) >= ticks and os.path.exists(stem + ".tsv"):
            entry["trace"] = stem + ".tsv"
            return entry
    return None


def store(key, ticks, trace, log_text):
    if None in (key["trace_version"], key["tooling_version"]):
        print("  trace cache: s3re.dll has no trace/tooling version string; not cached")
        return
    base = exit_base(log_text)
    if base is None:
        print("  trace cache: run end not found in s3re.log; not cached")
        return
    old = lookup(key, 0)
    if old is not None and old["ticks"] > ticks:
        return  # keep the longer run
    os.makedirs(CACHE_DIR, exist_ok=True)
    stem = os.path.join(CACHE_DIR, _key_hash(key))
    shutil.copyfile(trace, stem + ".tsv")
    with open(stem + ".json", "w", encoding="utf-8", newline="\n") as f:
        json.dump({"key": key, "ticks": ticks, "base": base,
                   "stored": datetime.datetime.now().isoformat(timespec="seconds")},
                  f, indent=1)
    print(f"  trace cache: stored the original's trace ({ticks} ticks) as {stem}.tsv")


def cut_trace(source, target, last_tick):
    """Copies a trace, keeping only lines up to last_tick."""
    with open(source, encoding="utf-8", errors="replace") as f, \
            open(target, "w", encoding="utf-8", newline="\n") as out:
        for line in f:
            fields = line.split("\t")
            if fields[0] in ("T", "H") and len(fields) > 1 and int(fields[1]) > last_tick:
                continue
            out.write(line)


def compare(entry, trace, ticks, work):
    """Compares a cached reference (entry from lookup) with the trace of a run
    of `ticks` ticks. Returns (ok, report). If the cached run was longer, both
    are cut to the tick before the shorter run's last one (several steps can
    share the last tick, and a run ends after the first of them)."""
    a, b = entry["trace"], trace
    if entry["ticks"] != ticks:
        last = entry["base"] + ticks - 1
        a = os.path.join(work, "cached-reference-cut.tsv")
        b = os.path.join(work, "run-cut.tsv")
        cut_trace(entry["trace"], a, last)
        cut_trace(trace, b, last)
    result = subprocess.run([sys.executable, "-I",
                             os.path.join(ROOT, "tools", "compare_traces.py"), a, b],
                            capture_output=True, text=True)
    return result.returncode == 0, result.stdout


def reference(args, key, ticks, run_original, work):
    """Gets the reference trace of the original code.

    run_original() runs the original and returns (trace path, s3re.log text)
    or (None, log). Returns (trace path, cached entry or None, ok); with a
    cached entry the caller compares with compare(entry, ...)."""
    use_cache = not args.no_cache
    entry = lookup(key, ticks) if use_cache and not args.refresh_cache else None
    if entry is not None and not args.verify_cache:
        print(f"  reference: CACHED original trace ({entry['ticks']} ticks, stored "
              f"{entry['stored']}; --refresh-cache to rerun the original)", flush=True)
        return entry["trace"], entry, True
    trace, log = run_original()
    if trace is None:
        return None, None, False
    if entry is not None:  # --verify-cache
        ok, report = compare(entry, trace, ticks, work)
        print(f"  cache check: the original's new trace vs the cached one: "
              f"{'identical' if ok else 'DIFFERENT'}")
        if not ok:
            print(report)
        return trace, None, ok
    print("  reference: ran the original" + ("" if use_cache else " (cache not used)"))
    if use_cache:
        store(key, ticks, trace, log)
    return trace, None, True


def prune(bin_dir, game_dir, older_than_days=None):
    """Removes the cache entries the DLL in bin_dir can't use any more (other
    trace format or original-mode tooling version, other S3.EXE) and, with
    older_than_days, those stored before then. Returns (kept, removed)."""
    trace_version, tooling_version = dll_versions(bin_dir)
    exe = sha256(os.path.join(game_dir, "S3.EXE"))
    limit = (datetime.datetime.now() - datetime.timedelta(days=older_than_days)
             if older_than_days is not None else None)
    kept = removed = 0
    if not os.path.isdir(CACHE_DIR):
        return kept, removed
    for name in sorted(os.listdir(CACHE_DIR)):
        if not name.endswith(".json"):
            continue
        stem = os.path.join(CACHE_DIR, name[:-5])
        try:
            entry = json.load(open(stem + ".json", encoding="utf-8"))
            key = entry["key"]
            stale = (key.get("trace_version") != trace_version
                     or key.get("tooling_version") != tooling_version
                     or key.get("exe_sha256") != exe
                     or (limit is not None
                         and datetime.datetime.fromisoformat(entry["stored"]) < limit))
        except (OSError, ValueError, KeyError):
            stale = True
        if stale:
            for suffix in (".json", ".tsv"):
                if os.path.exists(stem + suffix):
                    os.remove(stem + suffix)
            removed += 1
        else:
            kept += 1
    return kept, removed


def main():
    import argparse
    parser = argparse.ArgumentParser(description="Maintain the original's trace cache.")
    parser.add_argument("command", choices=["prune"])
    parser.add_argument("--build", default="x64/Release", help="the build whose s3re.dll decides the versions")
    parser.add_argument("--older-than", type=float, metavar="DAYS",
                        help="also remove entries stored more than DAYS days ago")
    args = parser.parse_args()
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import game_lock
    kept, removed = prune(os.path.join(ROOT, "build", "x86", "bin", args.build), game_lock.game_dir(),
                          args.older_than)
    print(f"trace cache: {kept} entries kept, {removed} removed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
