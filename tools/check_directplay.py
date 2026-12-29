#!/usr/bin/env python3
"""Our program speaking as Windows' DirectPlay does (src/s3re/host/directplay_transport.cpp), in one session with
Windows' own (docs/original_network_plan.md, stage 3). Windows only, no game window.

  python tools/check_directplay.py [COMBINATION ...] [--build Release] [--record]

The in-process test OwnDirectPlay_DirectPlayPackets plays its script with three computers on 127.0.0.1: A opens
the sessions, B and C join. A combination says who is who, w Windows and o ours: "ooo", "woo", "owo", ... (default:
all eight). The lines must be those of our usual connections, which are those of Windows.
Three scripts, each a program run of its own (--script NAME for one): "main"; "passwords"; "hostleaves", in which
the host leaves and two others go on, with messages without guarantee.
--record: the packets too, in build/captures/SCRIPT-COMBINATION.pcap (administrator).
Exit code 0: all the same.
"""

import argparse
import difflib
import os
import re
import subprocess
import sys
import time

import capture_packets

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALL = ["ooo", "woo", "owo", "oow", "wwo", "wow", "oww", "www"]
SCRIPTS = ["main", "passwords", "hostleaves"]


def search_port_users():
    """The programs that hold port 47624 (Windows' dplaysvr.exe keeps it for a while after a session)."""
    out = subprocess.run(["netstat", "-ano", "-p", "UDP"], capture_output=True, text=True, errors="replace").stdout
    return re.findall(r":47624\s+\S+\s+(\d+)", out)


def wait_for_search_port(seconds=120):
    end = time.time() + seconds
    while search_port_users() and time.time() < end:
        time.sleep(1)


def check(sides, script, folder, record):
    wait_for_search_port()
    capture = None
    if record:
        os.makedirs(os.path.join(ROOT, "build", "captures"), exist_ok=True)
        capture = capture_packets.Capture("127.0.0.1", os.path.join(ROOT, "build", "captures", f"{script}-{sides}.pcap"))
    environment = {**os.environ, "S3RE_TEST_DIRECTPLAY": sides, "S3RE_TEST_DIRECTPLAY_SCRIPT": script}
    run = subprocess.run([os.path.join(folder, "s3re_launcher.exe"), "--game-dir", os.path.join(ROOT, "Settlers3Ultimate"),
                          "--test", "OwnDirectPlay_DirectPlayPackets"], env=environment,
                         capture_output=True, text=True, errors="replace")
    if capture:
        time.sleep(1)
        capture.stop()
    with open(os.path.join(folder, "s3re.log"), encoding="latin-1") as file:
        log = file.read()
    expected = re.findall(r"own DirectPlay: expected: (.*)", log)
    got = re.findall(rf"own DirectPlay: {sides}: (.*)", log)
    good = run.returncode == 0 and len(got) > 0 and got == expected
    print(f"{script} {sides}: {len(got)} lines, {'the same' if good else 'DIFFERENT'} (exit code {run.returncode})", flush=True)
    for line in re.findall(r"the new host is .", log):
        print("  " + line)
    if not good:
        for line in difflib.unified_diff(expected, got, "expected", sides, lineterm="", n=1):
            print("  " + line)
        for line in re.findall(r"network: .*", log)[-30:]:
            print("  log: " + line)
    return good


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("combinations", nargs="*", default=ALL)
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--script", choices=SCRIPTS)
    parser.add_argument("--record", action="store_true")
    args = parser.parse_args()
    folder = os.path.join(ROOT, "build", "x86", "bin", args.build)
    good = [check(sides, script, folder, args.record) for script in ([args.script] if args.script else SCRIPTS)
            for sides in args.combinations]
    print(f"DIRECTPLAY CHECK {'PASS' if all(good) else 'FAIL'}: {sum(good)} of {len(good)}")
    return 0 if all(good) else 1


if __name__ == "__main__":
    sys.exit(main())
