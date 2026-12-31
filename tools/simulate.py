#!/usr/bin/env python3
"""The simulation without a window (step 2 of docs/portable_plan.md): our
64-bit program runs the logic thread alone (src/s3re/tooling/simulate.cpp)
and writes the determinism trace, which must equal the original game's.

Usage: python tools/simulate.py [FILTER ...] [--max-ticks N] [--program FILE]
                                [--jobs N] [--list]

Every whole-game run of the original with a cached trace (tools/trace_cache.py;
this checkout's cache and the main checkout's) can be repeated: savegames,
recordings and random maps. Of runs that differ only in length or in the
version of the tooling, the longest and newest is taken (an outdated trace
could only make this check fail). FILTER: parts of the names --list shows.
--max-ticks (default 20000; 0: all) leaves the rest of longer traces out.

No window opens, no game lock is needed and the runs go in parallel. New
traces of the original come from check_save.py, check_replay.py and
check_random_map.py with --against-original. Exit code 0 if every trace is
identical.
"""

import argparse
import collections
import concurrent.futures
import contextlib
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import check_save  # noqa: E402
import game_lock  # noqa: E402
import trace_cache  # noqa: E402
import virtual_screen  # noqa: E402

WINDOWS = sys.platform == "win32"
# Elsewhere the portable program (tools/wsl_build.sh), started by tools/portable_launcher.py.
DEFAULT_PROGRAM = (os.path.join(ROOT, "build", "portable", "bin", "s3re.exe") if WINDOWS else
                   os.path.join(ROOT, "build", "macos", "bin", "s3re") if sys.platform == "darwin" else
                   os.path.expanduser("~/s3re/build/linux/bin/s3re"))

# The settings of the portable program (tools/build_clang.py --portable), which
# doesn't read the registry: src/portable/system/registry.cpp. Those of the
# installation the original's traces were made with; both add-ons are there.
SETTINGS = "[HKEY_LOCAL_MACHINE\\SOFTWARE\\BlueByte\\Siedler3\\1.0\\General]\n" + "".join(
    f'"{name}"=dword:{value:08x}\n' for name, value in {
        "Mission": 1, "Plus": 1, "Gold": 1, "Tips&Tricks": 1, "Newbie": 0, "Language": 9, "Resolution": 0,
        "FogSpeed": 1, "ScrollMode": 0, "ScrollSpeed": 5, "BuildHelp": 1, "SoundFormat": 1, "Intro": 1,
        "VideoFormat": 1, "MessageLevel": 9, "NoAlpha": 0, "FontSize": 15}.items())


def cache_folders():
    """What is kept for good (tools/evidence.py), this checkout's trace cache and, from a worktree, the main one's."""
    folders = [trace_cache.KEPT_DIR, trace_cache.CACHE_DIR, os.path.join(build_dirs.main_checkout(), "build", "trace_cache")]
    return [f for i, f in enumerate(folders) if os.path.isdir(f) and os.path.normpath(f) not in
            [os.path.normpath(g) for g in folders[:i]]]


def cached_runs():
    """[(name, launcher arguments, cache entry)] of the runs that can be repeated."""
    inputs = {}
    for path in [*check_save.savegames(), *glob.glob(os.path.join(ROOT, "recordings", "*.s3rec"))]:
        inputs["file:" + trace_cache.content_sha256(path)] = path
    exe = trace_cache.sha256(os.path.join(game_lock.game_dir(), "S3.EXE"))
    version = trace_cache.source_versions()[0]
    best = {}
    for folder in cache_folders():
        for name in glob.glob(os.path.join(folder, "*.json")):
            entry = json.load(open(name, encoding="utf-8"))
            key = entry["key"]
            if key["trace_version"] != version or key["exe_sha256"] != exe or "--original" not in key["args"]:
                continue
            files = [a for a in key["args"] if a.startswith("file:")]
            if any(f not in inputs for f in files):
                continue
            arguments = [inputs.get(a, a) for a in key["args"] if a != "--original"]
            label = (os.path.splitext(os.path.basename(inputs[files[0]]))[0] if files else
                     " ".join(a.lstrip("-") for a in arguments if a not in ("--trace-determinism", "--fast")))
            entry["trace"] = name[:-5] + ".tsv"
            old = best.get(label)
            if old is None or ((entry["ticks"], key["tooling_version"]) >
                               (old[1]["ticks"], old[1]["key"]["tooling_version"])):
                best[label] = (arguments, entry)
    return [(label, *best[label]) for label in sorted(best)]


# What a program built with checks (tools/build_clang.py --check, tools/wsl_build.sh --check) complained about.
FINDINGS = collections.Counter()


# What every allocation goes through: says nothing about who lost the memory.
ALLOCATORS = re.compile(r"(calloc|malloc|operator new|HeapAllocate|s3re::msvc6::(HostCrt_\w*|String_\w+)|Game(Operator)?New)\b")


def frames(lines, count, skip=None):
    """The first `count` calls of a stack in a check's report (after those `skip` matches)."""
    found = []
    for line in lines:
        if not re.match(r"\s*#\d+ ", line):
            break
        frame = re.sub(r"^\s*#\d+ (0x\w+ (in )?)?| \(BuildId: \w+\)| \(\S*s3re\+0x\w+\)", "", line).strip()
        if found or not skip or not skip.match(frame):
            found.append(re.sub(r"\([^()]*(\([^()]*\)[^()]*)*\)(?= )", "", frame)[:200])  # (without the parameters)
    return found[:count]


def read_findings(lines):
    """Counts the reports of one run's checks, the same ones together."""
    FINDINGS.update(line for line in lines if "runtime error:" in line)
    for start, line in enumerate(lines):
        if "ERROR: AddressSanitizer" in line:
            what = re.sub(r"==\d+==", "", line).split(" on address")[0].strip()
            where = [re.sub(r"^\s*#\d+ 0x\w+ ", "", frame)[:200] for frame in lines[start + 1:start + 6]]
            where[0] = where[0].split(" at 0x")[0]
            FINDINGS["\n    ".join([what, *where])] += 1
        elif re.match(r"\w+ leak of \d+ byte", line):
            FINDINGS["\n    ".join(["leak:", *frames(lines[start + 1:], 5, ALLOCATORS)])] += int(re.search(r" (\d+) object", line)[1])
        elif "WARNING: ThreadSanitizer" in line:
            text = [re.sub(r" \(pid=\d+\)|^WARNING: ", "", line)]
            for at in range(start + 1, len(lines)):
                if lines[at].startswith("====="):
                    break
                if re.match(r"  \S.*:$", lines[at]) and not lines[at].startswith("  Thread "):
                    head = re.sub(r"0x\w+|T\d+|M\d+", "*", lines[at].strip())
                    text += [head, *("  " + frame for frame in frames(lines[at + 1:], 4))]
                elif "Location is" in lines[at]:
                    text.append(re.sub(r"0x\w+", "*", lines[at].strip()))
            FINDINGS["\n    ".join(text)] += 1


def remove(folder):
    """Deletes a run's folder. Windows may hold a program's file for a moment after its end (the virus scanner)."""
    for _ in range(20):
        shutil.rmtree(folder, ignore_errors=True)
        if not os.path.exists(folder):
            return
        time.sleep(0.5)
    print(f"  not deleted: {folder}", file=sys.stderr)


def check(args, run):
    """(ok, text) of one run, in a folder of its own (the log and the trace are written next to the program)."""
    label, arguments, reference = run
    ticks = min(reference["ticks"], args.max_ticks or reference["ticks"])
    folder = tempfile.mkdtemp(prefix="s3re-simulate-")
    if WINDOWS:
        shutil.copyfile(args.program, os.path.join(folder, "s3re.exe"))
        launcher = [os.path.join(folder, "s3re_launcher.exe")]
        shutil.copyfile(os.path.join(build_dirs.original_bin_dir(), "s3re_launcher.exe"), launcher[0])
    else:
        program = os.path.join(folder, "s3re")
        shutil.copy(args.program, program)
        launcher = [sys.executable, os.path.join(ROOT, "tools", "portable_launcher.py"), "--program", program]
    with open(os.path.join(folder, "s3re_settings.txt"), "w", encoding="ascii") as f:
        f.write(SETTINGS)
    command = [*launcher, "--host", "--exit-after-ticks", str(ticks), "--timeout", str(args.timeout), *arguments]
    environment = dict(os.environ, S3RE_SIMULATE="1")
    if args.window:
        command.insert(len(launcher) + 1, "--windowed")
        environment = dict(os.environ)
    findings = os.path.join(folder, "findings")
    path = findings.replace("\\", "/")
    leaks = f":detect_leaks={int(args.leaks)}" if not WINDOWS else ""  # (what is still there at the end)
    # (use_unaligned: the game's packed records hold pointers at any address)
    environment.update(UBSAN_OPTIONS=f"log_path='{path}'", ASAN_OPTIONS=f"halt_on_error=0:log_path='{path}'{leaks}",
                       LSAN_OPTIONS="exitcode=0:use_unaligned=1", TSAN_OPTIONS=f"exitcode=0:log_path='{path}'")
    for dll in glob.glob(os.path.join(os.path.dirname(args.program), "clang_rt.*.dll")):
        shutil.copy(dll, folder)
    started = time.time()
    result = subprocess.run(command, env=environment, capture_output=True, text=True, errors="replace")
    code = result.returncode
    seconds = time.time() - started
    traces = glob.glob(os.path.join(folder, "determinism-*.tsv"))
    log = os.path.join(folder, "s3re.log")
    ok, report = False, "(no log)"
    if os.path.exists(log):
        report = "\n".join(open(log, encoding="utf-8", errors="replace").read().splitlines()[-15:])
    if code == 0 and len(traces) == 1:
        ok, report = trace_cache.compare(reference, traces[0], ticks, folder)
    text = (f"{label}: {'identical' if ok else 'DIFFERENT'}, {ticks} ticks, {seconds:.1f} s"
            f" (the original's trace: tooling version {reference['key']['tooling_version']})")
    said = [line for name in glob.glob(findings + "*")
            for line in open(name, encoding="utf-8", errors="replace").read().splitlines()]
    read_findings(said)
    if ok and not args.keep:
        remove(folder)
    else:
        text += f"\n  exit code {code}\n{report}\n{result.stderr.strip()[-2000:]}\n  kept: {folder}"
    return ok, text


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--max-ticks", type=int, default=20000)
    parser.add_argument("--program", default=DEFAULT_PROGRAM)
    parser.add_argument("--timeout", type=int, default=600)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--window", action="store_true",
                        help="the whole game instead (window, threads, drawing, sound), one run at a time")
    parser.add_argument("--leaks", action="store_true",
                        help="on Linux, with the address check: also the memory still there at the end")
    parser.add_argument("--keep", action="store_true", help="keep the runs' folders (log and trace)")
    parser.add_argument("--list", action="store_true", help="only list the runs")
    args = parser.parse_args()
    runs = [r for r in cached_runs() if not args.filter or any(f in r[0] for f in args.filter)]
    if args.list:
        for label, _, entry in runs:
            print(f"{label}: {entry['ticks']} ticks")
        return 0
    if not runs:
        print("no cached trace of the original to compare with")
        return 2
    runs.sort(key=lambda r: -r[2]["ticks"])  # the longest first
    started = time.time()
    good = 0
    lock = game_lock.held("simulate --window") if args.window else contextlib.nullcontext()
    screen = virtual_screen.shown() if args.window else contextlib.nullcontext()
    with lock, screen, concurrent.futures.ThreadPoolExecutor(1 if args.window else args.jobs) as pool:
        for ok, text in pool.map(lambda r: check(args, r), runs):
            print(text, flush=True)
            good += ok
    for line, count in sorted(FINDINGS.items()):
        print(f"finding ({count} times): {line}")
    print(f"SIMULATION {'OK' if good == len(runs) else 'FAILED'}: {good} of {len(runs)} identical, "
          f"{time.time() - started:.0f} s")
    return 0 if good == len(runs) else 1


if __name__ == "__main__":
    sys.exit(main())
