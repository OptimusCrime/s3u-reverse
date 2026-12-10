#!/usr/bin/env python3
"""Lobby check: the original and our build against our lobby server.

Usage: python tools/check_lobby.py [--name NAME] [--chat TEXT | --no-chat]
                                   [--seconds N] [--build B] [--only original|ours]
                                   [--out DIR] [--no-go-build] [--no-record]

Builds the Go lobby server (tools/lobby_server, `go build`, unless
--no-go-build), picks two free UDP ports for its index and lobby roles, and
then for each of the original code (`s3re_launcher --original`) and our
build:

  1. starts the server (`-diff -quiet -seed 1 -log <out>/server-<mode>.log`);
  2. runs the launcher with `--lobby-server 127.0.0.1:<index port>
     --lobby-logon NAME [--lobby-chat TEXT] --exit-after-seconds N` under the
     game lock (tools/game_lock.py): the game logs on, opens the zones page,
     the first zone, its first chat channel, and sends TEXT there
     (src/s3re/tooling/lobby_start.cpp);
  3. stops the server and keeps a copy of s3re.log (<out>/s3re-<mode>.log).

The two server logs are written in the server's `-diff` mode (no times,
peers as c1, c2..., nonces masked, no acks, resends or duplicates); this
script also drops the block numbers (`blk=N`: how many messages the client
packs into one block depends on its 250 ms update timing) and compares the
lines of each role (index, lobby) in order. Exit code 0 when both roles are
identical, every expected step shows up in the lobby log (logon, the joins
of groups 2, the zone and the channel, and with a chat text the server's
note of the chat line), and both games logged "lobby-chat: sent".

When the check passes (both sides run), the call counts of our run
("calls <name> <n>" lines that --exit-after-seconds writes to s3re.log)
go to re/whole_game_calls.csv as source lobby:logon-chat (lobby:logon with
--no-chat; ticks 0: no game runs), like the whole-game checks
(tools/whole_game.py); --no-record skips that.

Each run opens the game window for about N seconds (default 75); don't
touch mouse or keyboard. Default output folder:
build/x86/bin/<build>/lobby-check/. Details: docs/tools/runtime_checks.md
("Lobby runs").
"""

import argparse
import difflib
import os
import re
import shutil
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import game_lock  # noqa: E402
import whole_game  # noqa: E402

SERVER_DIR = os.path.join(ROOT, "tools", "lobby_server")
SERVER_EXE = os.path.join(SERVER_DIR, "bin", "lobbyserver.exe")
GO_CANDIDATES = [
    os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "go", "bin", "go.exe"),
    "go",
]
# The client binds UDP 3343 or the next free port: keep the server away.
CLIENT_PORTS = range(3343, 3360)

# Lobby-log lines every passing run must have (regular expressions on the
# normalized lines). The group ids are the server's default tree
# (tools/lobby_server/roles/lobby.go).
EXPECT_LOBBY = [
    r"<- deliver Logon\(7\) ",
    r"-> send Result\(9\) code=102 ",
    r"-> send OwnPlayer\(14\) player=1$",
    r"-- note player 1 joins group 2 ",
    r"-- note player 1 joins group 100 ",
    r"-- note player 1 joins group 1000 ",
]
EXPECT_INDEX = [
    r"<- deliver CheckFileVersion\(17\) ",
    r"-> send LobbyServerList\(6\) ",
]


def find_go():
    for candidate in GO_CANDIDATES:
        if os.path.isabs(candidate):
            if os.path.isfile(candidate):
                return candidate
        elif shutil.which(candidate):
            return shutil.which(candidate)
    return None


def build_server():
    go = find_go()
    if go is None:
        sys.exit("check_lobby: go.exe not found (tools/lobby_server/README.md)")
    subprocess.run([go, "build", "-o", SERVER_EXE, "."], cwd=SERVER_DIR, check=True)


def free_udp_port():
    while True:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]
        s.close()
        if port not in CLIENT_PORTS:
            return port


def normalize(path):
    """Per role, the server's -diff lines without block numbers."""
    roles = {"index": [], "lobby": []}
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            role = line.split(" ", 1)[0]
            if role not in roles:
                continue
            roles[role].append(re.sub(r" blk=\d+", "", line))
    return roles


def run_mode(mode, args, out, index_port, lobby_port):
    log = os.path.join(out, f"server-{mode}.log")
    if os.path.exists(log):
        os.remove(log)
    server = subprocess.Popen([SERVER_EXE, "-index", f"127.0.0.1:{index_port}",
                               "-lobby", f"127.0.0.1:{lobby_port}", "-diff", "-quiet",
                               "-seed", "1", "-log", log])
    try:
        time.sleep(1)
        if server.poll() is not None:
            sys.exit(f"check_lobby: the server did not start (exit {server.returncode})")
        bindir = os.path.join(ROOT, "build", "x86", "bin", args.build)
        launcher = [os.path.join(bindir, "s3re_launcher.exe")]
        if mode == "original":
            launcher.append("--original")
        launcher += ["--lobby-server", f"127.0.0.1:{index_port}", "--lobby-logon", args.name,
                     "--exit-after-seconds", str(args.seconds)]
        if args.chat:
            launcher += ["--lobby-chat", args.chat]
        if args.host_game:
            launcher += ["--lobby-host", "--windowed"]
        print(f"check_lobby: {mode}: {' '.join(launcher[1:])}", flush=True)
        with game_lock.held(f"check_lobby-{mode}"):
            result = subprocess.run(launcher, timeout=args.seconds + 240)
        print(f"check_lobby: {mode}: launcher exit code {result.returncode}", flush=True)
        dll_log = os.path.join(bindir, "s3re.log")
        if os.path.exists(dll_log):
            shutil.copyfile(dll_log, os.path.join(out, f"s3re-{mode}.log"))
        time.sleep(1)
    finally:
        server.terminate()
        server.wait(timeout=10)
    return normalize(log)


def check_expected(mode, roles, args):
    problems = []
    lobby_expect = list(EXPECT_LOBBY)
    if args.chat:
        lobby_expect.append(r"-- note chat: player 1 in group 1000 \(flags 0\): " + re.escape('"' + args.chat + '"'))
    for role, patterns in (("index", EXPECT_INDEX), ("lobby", lobby_expect)):
        for pattern in patterns:
            if not any(re.search(pattern, line) for line in roles[role]):
                problems.append(f"{mode}: {role} log has no line matching {pattern!r}")
    for line in roles["index"] + roles["lobby"]:
        if " !! error" in line:
            problems.append(f"{mode}: server error: {line}")
    return problems


def check_dll_log(mode, out, args):
    path = os.path.join(out, f"s3re-{mode}.log")
    if not os.path.exists(path):
        return [f"{mode}: no s3re.log"]
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    want = ("lobby-host: the New Game click returned" if args.host_game
            else "lobby-chat: sent" if args.chat else "lobby-logon: menu state 7")
    return [] if want in text else [f"{mode}: s3re.log has no '{want}'"]


def record_calls(out, args):
    """Our run's call counts into re/whole_game_calls.csv (source lobby:...)."""
    log = os.path.join(out, "s3re-ours.log")
    text = open(log, encoding="utf-8", errors="replace").read() if os.path.exists(log) else ""
    calls = {m.group(1): int(m.group(2)) for m in re.finditer(r"\] calls (\S+) (\d+)", text)}
    if not calls:
        print("check_lobby: no call counts in s3re-ours.log, nothing recorded")
        return
    source = "lobby:logon-chat" if args.chat else "lobby:logon"
    added, updated = whole_game.record_named(
        source, 0, calls, note=f"{args.seconds} s lobby run, server logs identical to the original")
    called = sum(1 for c in calls.values() if c > 0)
    print(f"check_lobby: {called} of {len(calls)} replaced functions called; "
          f"re/whole_game_calls.csv: {added} rows added, {updated} updated")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--name", default="s3retest", help="logon name (default s3retest)")
    parser.add_argument("--chat", default="Hello from s3re", help="chat line to send")
    parser.add_argument("--no-chat", action="store_true", help="only log on")
    parser.add_argument("--seconds", type=int, default=75, help="seconds each game runs (default 75)")
    parser.add_argument("--host-game", action="store_true",
                        help="after the chat, click New Game in the channel and host a game "
                             "(the game setup and waiting room as with --lan-host)")
    parser.add_argument("--build", default="Debug")
    parser.add_argument("--only", choices=["original", "ours"], help="run one side only (no comparison)")
    parser.add_argument("--out", help="output folder")
    parser.add_argument("--no-go-build", action="store_true")
    parser.add_argument("--no-record", action="store_true",
                        help="don't write call counts to re/whole_game_calls.csv")
    args = parser.parse_args()
    if args.no_chat:
        args.chat = ""
    out = args.out or os.path.join(ROOT, "build", "x86", "bin", args.build, "lobby-check")
    os.makedirs(out, exist_ok=True)
    if not args.no_go_build:
        build_server()
    index_port, lobby_port = free_udp_port(), free_udp_port()
    while lobby_port == index_port:
        lobby_port = free_udp_port()
    print(f"check_lobby: server ports index {index_port}, lobby {lobby_port}; output {out}", flush=True)

    modes = [args.only] if args.only else ["original", "ours"]
    results = {}
    problems = []
    for mode in modes:
        results[mode] = run_mode(mode, args, out, index_port, lobby_port)
        problems += check_expected(mode, results[mode], args)
        problems += check_dll_log(mode, out, args)

    if len(modes) == 2:
        for role in ("index", "lobby"):
            a, b = results["original"][role], results["ours"][role]
            if a == b:
                print(f"check_lobby: {role}: identical ({len(a)} lines)")
            else:
                problems.append(f"{role}: the server logs differ")
                print(f"check_lobby: {role}: DIFFERENT")
                for line in difflib.unified_diff(a, b, "original", "ours", lineterm="", n=2):
                    print("  " + line)
    if len(modes) == 2 and not problems and not args.no_record:
        record_calls(out, args)
    for p in problems:
        print("check_lobby: " + p)
    print("check_lobby: " + ("PASS" if not problems else "FAIL"))
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
