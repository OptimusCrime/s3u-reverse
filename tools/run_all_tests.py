"""Every in-process test (S3RE_TEST), split over several processes.

    python tools/run_all_tests.py [--jobs N] [--build Debug|Release] [--filter TEXT]

One `s3re_launcher --test` with all of them takes over 50 minutes (2026-12-24).
Each process here gets its own copy of the program (build/x86/bin/tests-<k>, because
the log is written next to the DLL) and about the same share of the time measured last
(build/test_times.json; unknown tests count 1 second). Passes only if every
test that is in the source ran and passed. Use the Debug build: seven tests (2026-12-24:
DirectXGameApp, SurfaceCopy_SelectFastest, WinMain, LobbyToggleChatLog, LobbyIgnorePlayer,
LobbySessionConstruct, NetSessionSyncPlayers) fail in Release builds.
"""
import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
TIMES = 'build/test_times.json'
FILES = ('s3re.dll', 's3re.map', 's3re_launcher.exe')
COMMAND_LINE = 30000  # Windows allows 32767 characters


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--build', default='Debug', choices=('Debug', 'Release'))
    parser.add_argument('--filter', default='', help='only tests whose name contains this')
    parser.add_argument('--timeout', type=int, default=3000, help='seconds per process')
    args = parser.parse_args()

    names = []
    for path in glob.glob('src/s3re/**/*.cpp', recursive=True):
        with open(path, encoding='utf-8') as f:
            names += re.findall(r'^S3RE_TEST\((\w+)\)', f.read(), re.M)
    names = [n for n in dict.fromkeys(names) if args.filter in n]
    times = {}
    if os.path.exists(TIMES):
        with open(TIMES, encoding='utf-8') as f:
            times = json.load(f)
    # The longest first, each to the process with the least work so far. More
    # shares than processes when the names do not fit on the command lines.
    shares = max(args.jobs, sum(len(n) + 1 for n in names) * 5 // 4 // COMMAND_LINE + 1)
    parts = [[0, 0, []] for _ in range(shares)]  # milliseconds, characters, names
    for name in sorted(names, key=lambda n: -times.get(n, 1000)):
        fits = [p for p in parts if p[1] + len(name) + 1 < COMMAND_LINE]
        part = min(fits, key=lambda p: p[0])
        part[0] += times.get(name, 1000)
        part[1] += len(name) + 1
        part[2].append(name)

    begin = time.time()
    waiting = [(k, p[2]) for k, p in enumerate(parts) if p[2]]
    running, output = [], {}
    while waiting or running:
        while waiting and len(running) < args.jobs:
            k, mine = waiting.pop(0)
            folder = os.path.abspath(f'build/x86/bin/tests-{k}')
            os.makedirs(folder, exist_ok=True)
            for file in FILES:
                shutil.copy2(f'build/x86/bin/{args.build}/{file}', folder)
            out = open(f'{folder}/tests.txt', 'w', encoding='utf-8')
            process = subprocess.Popen([f'{folder}/s3re_launcher.exe', '--timeout', str(args.timeout),
                                        '--test', '|'.join(mine)], stdout=out, stderr=subprocess.STDOUT)
            running.append((k, process, out))
        time.sleep(1)
        for entry in list(running):
            k, process, out = entry
            if process.poll() is not None:
                out.close()
                running.remove(entry)
                with open(f'build/x86/bin/tests-{k}/s3re.log', encoding='utf-8', errors='replace') as f:
                    output[k] = f.read()
                print(f'part {k}: exit code {process.returncode} after {time.time() - begin:.0f} s', flush=True)

    passed, failed = {}, []
    for text in output.values():
        passed.update((n, int(ms)) for n, ms in re.findall(r'\[test\] ok\s+(\w+) \((\d+) ms\)', text))
        failed += re.findall(r'\[test\] ((?:FAIL|CRASH|HEAP) .*)', text)
    times.update(passed)
    with open(TIMES, 'w', encoding='utf-8') as f:
        json.dump(times, f, indent=0, sort_keys=True)
    missing = [n for n in names if n not in passed and not any(n in line for line in failed)]
    for line in failed:
        print(line)
    for name in missing:
        print('did not run:', name)
    print(f'{len(names)} tests: {len(passed.keys() & set(names))} passed, {len(failed)} failed, {len(missing)} did not run, '
          f'{time.time() - begin:.0f} s')
    return 1 if failed or missing else 0


sys.exit(main())
