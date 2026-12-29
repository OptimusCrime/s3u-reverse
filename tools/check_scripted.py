#!/usr/bin/env python3
"""Scripted run check: one launcher command, the original against ours.

Usage: python tools/check_scripted.py NAME [options] -- <launcher arguments>

Runs `s3re_launcher --original <arguments>` and `s3re_launcher <arguments>`
(both under one game lock, in a window at 0,0 unless --fullscreen, with
--trace-determinism unless --no-trace) and compares:
  - the determinism traces (tools/compare_traces.py), when both runs wrote
    one (--no-trace: none expected);
  - the s3re.log lines whose text (after the time stamp and thread id)
    starts with one of the --compare prefixes, in order, with hexadecimal
    pointers (0x..., and 8-digit hex words) masked;
  - the exit codes (--expect-exit CODE: both must have it; default: equal);
  - --require TEXT: a substring both logs must contain (repeatable).
The files under Save\\ are hashed before and after (they must not change).
On PASS our run's s3re.log is copied to build/coverage-logs/NAME.log (NAME
with ':' -> '_'), for recording the call counts later (this script never
writes re/whole_game_calls.csv). Logs and traces:
<our program's folder>/scripted-check/NAME-<mode>.log/.tsv.

--registry-setup PRESET[,...]: a copy of the game's registry key with the
presets' values (tools/registry_copy.py), made before each run and removed
afterwards; the launcher arguments need --fault registry-copy.

Used for the fault runs (--fault), the focus-loss runs (--focus-loss) and
the building-overlay runs (--input-script with view-building /
click-building); see docs/tools/runtime_checks.md.
"""

import argparse
import build_dirs
import glob
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import crash_lines  # noqa: E402
import game_lock  # noqa: E402
import registry_copy  # noqa: E402

LINE = re.compile(r"^\d\d:\d\d:\d\d\.\d+ \[\s*\d+\] (.*)$")
POINTER = re.compile(r"0x[0-9a-fA-F]{6,}|\b[0-9A-F]{8}\b")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def save_hashes():
    return {p: sha256(p) for p in sorted(glob.glob(os.path.join(game_lock.game_dir(), "Save", "**", "*"),
                                                   recursive=True)) if os.path.isfile(p)}


def log_lines(text, prefixes):
    out = []
    for line in text.splitlines():
        m = LINE.match(line)
        body = m.group(1) if m else line
        if any(body.startswith(p) for p in prefixes):
            out.append(POINTER.sub("<hex>", body))
    return out


def run(launcher, bin_dir, work, name, mode, args, extra):
    if mode == "original":
        # The direct build can't run the original: the normal build does.
        launcher, bin_dir = build_dirs.launchers(args.build)[1]
    cmd = [launcher]
    if not args.fullscreen:
        cmd += ["--windowed", "--window-pos", "0,0", "--window-title", f"s3re scripted check {name} {mode}"]
    if mode == "original":
        cmd.append("--original")
    elif args.host:
        cmd.append("--host")
    if not args.no_trace:
        cmd.append("--trace-determinism")
    if args.seconds:
        cmd += ["--exit-after-seconds", str(args.seconds), "--timeout", str(args.seconds + 60)]
    cmd += extra
    before = set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv")))
    print(f"  {mode}: {' '.join(cmd[1:])}", flush=True)
    started = time.time()
    result = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.time() - started
    time.sleep(2)  # trace file names have one-second resolution
    safe = name.replace(":", "_")
    log_path = os.path.join(work, f"{safe}-{mode}.log")
    shutil.copyfile(os.path.join(bin_dir, "s3re.log"), log_path)
    log = open(log_path, encoding="utf-8", errors="replace").read()
    new = sorted(set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv"))) - before)
    trace = None
    if new:
        trace = os.path.join(work, f"{safe}-{mode}.tsv")
        shutil.move(new[-1], trace)
    calls = "] calls " in log
    code = result.returncode
    if code > 0x7fffffff:
        code -= 1 << 32
    print(f"    {elapsed:.0f} s, exit code {code}, {'call counts logged' if calls else 'no call counts'}, "
          f"trace {'yes' if trace else 'no'}", flush=True)
    return {"log": log, "log_path": log_path, "trace": trace, "code": code, "calls": calls}


def trace_ticks(path):
    ticks = [int(line.split("\t")[1]) for line in open(path, encoding="utf-8", errors="replace")
             if line.startswith("T\t")]
    return (ticks[0], ticks[-1]) if ticks else (None, None)


def main():
    sys.stdout.reconfigure(errors="replace")
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        i = argv.index("--")
        argv, extra = argv[:i], argv[i + 1:]
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("name", help="the run's name (coverage log NAME.log)")
    parser.add_argument("--compare", action="append", default=[], metavar="PREFIX",
                        help="compare the log lines starting with PREFIX (repeatable)")
    parser.add_argument("--require", action="append", default=[], metavar="TEXT",
                        help="text both logs must contain (repeatable)")
    parser.add_argument("--expect-exit", type=int, help="the exit code both runs must have")
    parser.add_argument("--no-trace", action="store_true", help="no --trace-determinism (no game runs)")
    parser.add_argument("--min-ticks", type=int, default=0, help="the traces must reach this tick")
    parser.add_argument("--seconds", type=int, default=300, help="--exit-after-seconds (0: none)")
    parser.add_argument("--fullscreen", action="store_true", help="no --windowed")
    parser.add_argument("--only", choices=["original", "ours"])
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--host", action="store_true", default=True,
                        help="our runs in s3re_host.exe (s3re_launcher --host); no coverage log")
    parser.add_argument("--no-coverage-log", action="store_true")
    parser.add_argument("--registry-setup", metavar="PRESET[,PRESET...]",
                        help="before each run, a copy of the game's registry key with the presets' values "
                             "(tools/registry_copy.py; the launcher needs --fault registry-copy); removed after the runs")
    args = parser.parse_args(argv)
    presets = args.registry_setup.split(",") if args.registry_setup else []
    for preset in presets:
        if preset not in registry_copy.PRESETS:
            parser.error(f"unknown registry preset {preset} (known: {', '.join(sorted(registry_copy.PRESETS))})")

    bin_dir = build_dirs.bin_dir(args.build)
    launcher = os.path.join(bin_dir, "s3re_launcher.exe")
    if not os.path.exists(launcher):
        print(f"launcher not found: {launcher} (build first)")
        return 2
    work = os.path.join(bin_dir, "scripted-check")
    os.makedirs(work, exist_ok=True)
    modes = [args.only] if args.only else ["original", "ours"]
    before = save_hashes()
    with game_lock.held(f"check_scripted {args.name}"):
        try:
            runs = {}
            for mode in modes:
                if presets:
                    registry_copy.make(presets)
                runs[mode] = run(launcher, bin_dir, work, args.name, mode, args, extra)
        finally:
            if presets:
                registry_copy.remove()
                print(f"  registry copy: {'removed' if registry_copy.save() is None else 'NOT REMOVED'}")
    after = save_hashes()
    ok = True
    if before != after:
        print("  FILES UNDER Save\\ CHANGED")
        ok = False
    for mode, r in runs.items():
        if args.expect_exit is not None and r["code"] != args.expect_exit:
            print(f"  {mode}: exit code {r['code']}, expected {args.expect_exit}")
            ok = False
        for text in args.require:
            if text not in r["log"]:
                print(f"  {mode}: '{text}' missing in the log")
                ok = False
        if not r["calls"]:
            print(f"  {mode}: no call counts in the log")
            # (The 64-bit program registers no hooks, so it has none to count.)
            if mode == "ours" and "x64" not in args.build:
                ok = False
        for line in log_lines(r["log"], args.compare)[:40]:
            print(f"    {mode}| {line}")
    if len(runs) == 2:
        a, b = runs["original"], runs["ours"]
        if args.expect_exit is None and a["code"] != b["code"]:
            print(f"  exit codes differ: original {a['code']}, ours {b['code']}")
            ok = False
        la, lb = log_lines(a["log"], args.compare), log_lines(b["log"], args.compare)
        if args.compare:
            same = la == lb
            print(f"  compared log lines ({len(la)} / {len(lb)}): {'identical' if same else 'DIFFERENT'}")
            if not same:
                for i, (x, y) in enumerate(zip(la + [""] * len(lb), lb + [""] * len(la))):
                    if x != y:
                        print(f"    first difference at line {i}:\n      original: {x}\n      ours:     {y}")
                        break
                ok = False
        if not args.no_trace:
            if not (a["trace"] and b["trace"]):
                print("  a trace is missing")
                ok = False
            else:
                result = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "compare_traces.py"),
                                         a["trace"], b["trace"]], capture_output=True, text=True)
                first, last = trace_ticks(b["trace"])
                print(f"  traces ({first}..{last}): {'identical' if result.returncode == 0 else 'DIFFERENT'}")
                if result.returncode != 0:
                    print(result.stdout[-3000:])
                    ok = False
                if last is None or last < args.min_ticks:
                    print(f"  the trace ends before tick {args.min_ticks}")
                    ok = False
    for line in crash_lines.crashes(runs["ours"]["log"]) if "ours" in runs else []:
        print("  CRASH:", line)
        ok = False
    if ok and not args.only and not args.host and not args.no_coverage_log:
        out_dir = os.path.join(ROOT, "build", "coverage-logs")
        os.makedirs(out_dir, exist_ok=True)
        out = os.path.join(out_dir, args.name.replace(":", "_") + ".log")
        shutil.copyfile(runs["ours"]["log_path"], out)
        print(f"  coverage log: {out}")
    print("SCRIPTED CHECK " + ("PASS" if ok else "FAILED") + f" ({args.name})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
