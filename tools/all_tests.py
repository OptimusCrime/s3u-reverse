"""Runs every in-process test (s3re_launcher --test), several runs side by side.

  python tools/all_tests.py [Release|Debug] [--jobs 6]

Each run has its own copy of the program folder (build/x86/bin/<config>-tests<n>), as every run
writes s3re.log next to the DLL. Build the configuration first. No game window, no game lock.
Exit code 0 only if every test of the sources passed.
"""
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = ("s3re.dll", "s3re_launcher.exe", "s3re_host.exe", "s3re.map")
FILTERS = 48  # a filter has a limited length inside S3.EXE, so the names are spread over this many runs


def test_names():
    names = set()
    for path in glob.glob(os.path.join(ROOT, "src", "s3re", "**", "*"), recursive=True):
        if path.endswith((".cpp", ".h")):
            with open(path, encoding="utf-8") as f:
                names.update(re.findall(r"^S3RE_TEST\((\w+)\)", f.read(), re.M))
    return sorted(names)


def run_part(config, number, filters):
    """[(exit code, the log's test lines)] of these filters, one after another."""
    folder = os.path.join(ROOT, "build", "x86", "bin", f"{config}-tests{number}")
    os.makedirs(folder, exist_ok=True)
    for name in FILES:
        shutil.copy2(os.path.join(ROOT, "build", "x86", "bin", config, name), folder)
    log = os.path.join(folder, "s3re.log")
    results = []
    for tests in filters:
        if os.path.exists(log):
            os.remove(log)
        code = subprocess.run([os.path.join(folder, "s3re_launcher.exe"), "--game-dir",
                               os.path.join(ROOT, "Settlers3Ultimate"), "--test", "|".join(tests)],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        lines = []
        if os.path.exists(log):
            with open(log, encoding="latin-1") as f:
                lines = [line.rstrip() for line in f if "[test]" in line]
        results.append((code, lines))
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("config", nargs="?", default="Release", choices=("Release", "Debug"))
    parser.add_argument("--jobs", type=int, default=6)
    args = parser.parse_args()
    names = test_names()
    filters = [part for part in (names[i::FILTERS] for i in range(FILTERS)) if part]
    start = time.time()
    with ThreadPoolExecutor(args.jobs) as pool:
        parts = list(pool.map(lambda n: run_part(args.config, n, filters[n::args.jobs]), range(args.jobs)))
    passed, failures, bad_exits, ended = set(), [], 0, 0
    for code, lines in (result for part in parts for result in part):
        bad_exits += code != 0
        ended += any("test(s) run" in line for line in lines)
        for line in lines:
            ok = re.search(r"\[test\] ok\s+(\w+)", line)
            if ok:
                passed.add(ok[1])
            elif "FAIL" in line or "crash" in line.lower():
                failures.append(line[:260])
    missing = sorted(set(names) - passed)
    print("\n".join(failures))
    if missing:
        print("not passed:", " ".join(missing))
    good = not missing and not failures and not bad_exits and ended == len(filters)
    print(f"{args.config}: {len(names) - len(missing)} of {len(names)} tests passed, {ended} of {len(filters)} runs ended, "
          f"{bad_exits} with an error, {time.time() - start:.0f} s: {'PASS' if good else 'FAIL'}")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
