#!/usr/bin/env python3
"""A LAN game of the portable program on Linux (in WSL) with the one on Windows: the same game.

    python tools/check_lan_systems.py [--windows-hosts] [--ticks N] [--linux-program PROGRAM]

Run on Windows. Both programs are on this computer and find each other through a relay
(tools/s3lobby.py, docs/network_layer.md) that runs in WSL on 127.0.0.1, which WSL lets Windows
reach: no port is opened on Windows and nothing leaves the computer. The Windows program is on
a desktop that isn't shown (tools/hidden_desktop.py), the Linux one on a virtual screen, so
nobody sees a window. The tooling sets the game up as in tools/check_multiplayer.py.
The two traces must be identical. Logs and traces: build/lan-systems. Exit code 0: identical.

The server for Linux is made first (`python tools/s3lobby.py`, needs Go).
"""

import argparse
import glob
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_multiplayer  # noqa: E402

OUT = os.path.join(ROOT, "build", "lan-systems")
RELAY_PORT = 33460
NAMES = {"host": ["--lan-host", "Host"], "guest": ["--lan-join", "Guest"]}


def game(folder, program, role, args):
    """The command of one program in a folder of its own."""
    check_multiplayer.provide_portable(program, folder)
    return [*check_multiplayer.launcher(folder, program), "--stay-active", "--seed", "127", "--trace-determinism",
            "--trace-skip-local-view", "--windowed", "--exit-after-ticks", str(args.ticks),
            "--exit-after-seconds", str(args.seconds), "--timeout", str(args.seconds + 60), *NAMES[role]]


def environment(key):
    # (127.0.0.1 itself: WSL lets Windows reach no other address)
    return {**os.environ, "S3RE_NETWORK_RELAY": f"127.0.0.1:{RELAY_PORT}#{key}"}


def wait_for_room(folder, seconds=120):
    """Until the host's session is there."""
    end = time.time() + seconds
    while not check_multiplayer.host_in_waiting_room(os.path.join(folder, "s3re.log")):
        if time.time() > end:
            raise RuntimeError(f"no waiting room: {folder}")
        time.sleep(1)


def keep(folder, system):
    """Copies the log and the trace of a run into build/lan-systems; the trace's path."""
    shutil.copy(os.path.join(folder, "s3re.log"), os.path.join(OUT, system + ".log"))
    traces = glob.glob(os.path.join(folder, "determinism-*.tsv"))
    if len(traces) != 1:
        return None
    return shutil.copy(traces[0], os.path.join(OUT, system + ".tsv"))


def linux_part(args):
    """In WSL: the relay and one of the programs. Tells the Windows part in lines how far it is."""
    import s3lobby
    import virtual_screen
    work = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(args.linux_program))), "lan-systems")
    server = s3lobby.Server(os.path.join(work, "server"), lobby=False, relay_port=RELAY_PORT)
    try:
        with virtual_screen.shown():
            folder = os.path.join(work, "game")
            role = "guest" if args.windows_hosts else "host"
            command = game(folder, args.linux_program, role, args)
            print(f"relay {server.key}", flush=True)
            if args.windows_hosts:
                sys.stdin.readline()  # (the Windows host's session is open)
            process = subprocess.Popen(command, env=environment(server.key), stdout=sys.stderr)
            if not args.windows_hosts:
                wait_for_room(folder)
                print("room", flush=True)
            code = process.wait()
            keep(folder, "linux")
            print(f"exit {code}", flush=True)
    finally:
        print("s3lobby:", server.stop(), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--windows-hosts", action="store_true", help="the Windows program opens the game (default: Linux)")
    parser.add_argument("--ticks", type=int, default=1500)
    parser.add_argument("--seconds", type=int, default=400, help="time-out of each program")
    parser.add_argument("--program", default=os.path.join(ROOT, "build", "portable", "bin", "s3re.exe"))
    parser.add_argument("--linux-program", default="~/s3re/build/linux/bin/s3re")
    parser.add_argument("--linux-game-dir", default="~/s3game")
    args = parser.parse_args()
    if sys.platform != "win32":
        args.linux_program = os.path.expanduser(args.linux_program)
        os.environ["S3RE_GAME_DIR"] = os.path.expanduser(args.linux_game_dir)
        linux_part(args)
        return 0

    import hidden_desktop
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    drive, rest = os.path.splitdrive(os.path.abspath(__file__))
    script = f"/mnt/{drive[0].lower()}{rest}".replace("\\", "/")
    linux = subprocess.Popen(["wsl.exe", "-d", "Ubuntu", "-u", "dev", "--", "python3", script, *sys.argv[1:]],
                             stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

    def expect(word):
        line = linux.stdout.readline().strip()
        print(f"Linux: {line}", flush=True)
        if not line.startswith(word):
            raise RuntimeError(f"the Linux part said {line!r}, not {word!r}")
        return line[len(word):].strip()

    folder = os.path.join(OUT, "windows-game")
    command = game(folder, args.program, "host" if args.windows_hosts else "guest", args)
    key = expect("relay")
    # (SDL's own "dummy" screen: with the hidden desktop not even an error message can appear)
    variables = {**environment(key), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
    if not args.windows_hosts:
        expect("room")
    windows = hidden_desktop.Program(command, variables)
    if args.windows_hosts:
        wait_for_room(folder)
        linux.stdin.write("go\n")
        linux.stdin.flush()
    code = windows.wait(args.seconds + 90)
    print(f"Windows: exit {code}", flush=True)
    expect("exit 0")
    expect("s3lobby:")
    linux.wait(timeout=60)
    trace = keep(folder, "windows")
    args.min_ticks = args.ticks - 50
    ok = code == 0 and check_multiplayer.compare("Linux and Windows", os.path.join(OUT, "linux.tsv"), trace, args)
    print(f"LAN SYSTEMS CHECK {'PASS' if ok else 'FAILED'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
