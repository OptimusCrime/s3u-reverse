#!/usr/bin/env python3
"""Two game instances on this machine in a DirectPlay TCP/IP LAN game
(docs/lobby_server_plan.md, step 5).

First version (2026-12-09): starts the host (`s3re_launcher --lan-host`)
and, after --join-delay seconds, the guest (`--lan-join`, address
127.0.0.1), both with --exit-after-seconds, under ONE game lock held for
both (tools/game_lock.py, docs/tools/game_lock.md "Two instances"). The
guest runs from a copy of the build folder (<build>-guest: launcher, DLL,
map), so each instance writes its own s3re.log. While they run, the
visible top-level windows of every S3.EXE are listed every 5 s (message
boxes such as DirectPlay errors show up there with their text). At the
end the "lan:" lines of both logs are printed.

Not there yet (blockers in docs/lobby_server_plan.md step 5): the game
does not start (the waiting room is not driven), so there are no traces
to compare. When it does, this script adds --trace-determinism and
--exit-after-ticks to both and compares host vs guest per tick, then the
same pair with --original.

Usage: python tools/check_multiplayer.py [--original] [--seconds N]
       [--join-delay N] [--build Debug|Release]
"""

import argparse
import ctypes
import os
import shutil
import subprocess
import sys
import time
from ctypes import wintypes

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import game_lock  # noqa: E402

COPIED = ("s3re_launcher.exe", "s3re.dll", "s3re.map")


def game_pids():
    out = subprocess.run(["tasklist", "/fi", "imagename eq S3.EXE", "/fo", "csv", "/nh"],
                         capture_output=True, text=True).stdout
    pids = set()
    for line in out.splitlines():
        parts = line.split('","')
        if len(parts) > 1 and parts[1].isdigit():
            pids.add(int(parts[1]))
    return pids


def game_windows():
    """(pid, title, texts of the child windows) of each visible S3.EXE window."""
    user32 = ctypes.windll.user32
    pids = game_pids()
    proc = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)
    found = []

    def text_of(hwnd):
        buffer = ctypes.create_unicode_buffer(512)
        user32.GetWindowTextW(hwnd, buffer, 512)
        return buffer.value

    def on_window(hwnd, _):
        pid = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value in pids and user32.IsWindowVisible(hwnd):
            children = []

            def on_child(child, _):
                if text_of(child):
                    children.append(text_of(child).replace("\n", " ")[:200])
                return True

            user32.EnumChildWindows(hwnd, proc(on_child), 0)
            found.append((pid.value, text_of(hwnd), children[:6]))
        return True

    user32.EnumWindows(proc(on_window), 0)
    return found


def lan_lines(log):
    if not os.path.exists(log):
        return ["(no log)"]
    with open(log, encoding="utf-8", errors="replace") as f:
        return [line.rstrip() for line in f if "] lan:" in line or "NET:" in line]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--original", action="store_true")
    parser.add_argument("--seconds", type=int, default=90)
    parser.add_argument("--join-delay", type=int, default=30)
    parser.add_argument("--build", default="Debug")
    args = parser.parse_args()

    host_dir = os.path.join(ROOT, "build", "x86", "bin", args.build)
    guest_dir = host_dir + "-guest"
    os.makedirs(guest_dir, exist_ok=True)
    for name in COPIED:
        shutil.copy2(os.path.join(host_dir, name), guest_dir)
    mode = ["--original"] if args.original else []
    host = [os.path.join(host_dir, "s3re_launcher.exe")] + mode + [
        "--lan-host", "Host", "--exit-after-seconds", str(args.seconds)]
    guest = [os.path.join(guest_dir, "s3re_launcher.exe")] + mode + [
        "--lan-join", "Guest", "--exit-after-seconds", str(args.seconds - args.join_delay)]

    # One lock for both instances: the owner starts and waits for both.
    with game_lock.held("check_multiplayer"):
        procs = [subprocess.Popen(host)]
        started = time.time()
        seen = set()
        while any(p.poll() is None for p in procs) and time.time() - started < args.seconds + 120:
            time.sleep(5)
            if len(procs) == 1 and time.time() - started >= args.join_delay:
                procs.append(subprocess.Popen(guest))
            for window in game_windows():
                key = repr(window)
                if key not in seen and window[1] != "S3":
                    seen.add(key)
                    print(f"check_multiplayer: {time.time() - started:5.0f}s window {window}", flush=True)
        codes = []
        for p in procs:
            try:
                codes.append(p.wait(timeout=60))
            except subprocess.TimeoutExpired:
                p.kill()
                codes.append("killed")
    print(f"check_multiplayer: exit codes {codes}")
    for role, folder in (("host", host_dir), ("guest", guest_dir)):
        print(f"--- {role} ({folder}\\s3re.log)")
        for line in lan_lines(os.path.join(folder, "s3re.log")):
            print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
