#!/usr/bin/env python3
"""Two game instances on this machine in a DirectPlay TCP/IP LAN game: host
and guest traces must be identical (docs/lobby_server_plan.md, step 5).

One command runs the whole check:

    python tools/check_multiplayer.py --against-original

For each pair (ours, and with --against-original also the original code,
or only the original with --original) the host (`s3re_launcher --lan-host
Host`) starts, once the host's waiting room is open (at the latest after
--join-delay seconds) the guest (`--lan-join Guest`, address 127.0.0.1),
both in windows (--windowed, side by side: two full-screen instances
can't share DirectDraw's exclusive mode, the background one loses its
surfaces; --fullscreen to try anyway) and with --stay-active (the
background instance's menus keep running), --seed (the same seed on both: the host's NewGame
draws it with rand() and sends it to the guest, our SeedRandom hook
replaces it on both), --trace-determinism with --trace-skip-local-view
(each instance keeps its own player's view in the world: local player,
fog of war, minimap), --exit-after-ticks N and
--exit-after-seconds as a time-out, all under ONE game lock
(tools/game_lock.py, docs/tools/game_lock.md "Two instances"). The guest
runs from a copy of the build folder (<build>-guest), so each instance has
its own s3re.log and trace. The tooling (src/s3re/tooling/lan_start.cpp)
clicks: LAN -> TCP/IP -> New Game -> OK (host) / Search -> Join (guest),
then Ready in the waiting room, and the host Start once every player
passes CanStartGame's checks.

Checks: host vs guest trace of each pair identical on their common ticks
(tools/compare_traces.py), at least --min-ticks ticks in common; with
--against-original the ours host trace against the original host trace
(with --computers N only informational: the computer players' commands
are announced over the network with a timing-dependent execute step, so
even two runs of the original differ; then each pair's host = guest is
the evidence).
Logs and traces are copied to build/checks/multiplayer/<mode>-<role>.*.
When everything passes, our pair's call counts (host and guest merged,
the largest count per function) go to re/whole_game_calls.csv as source
lan:<name> (not with --original or --no-record).

While the instances run, the visible S3.EXE windows other than the game
window (message boxes, e.g. DirectPlay errors) are printed. At the end the
"lan:" / "stay-active:" / "network:" / "NET:" lines of each log are printed.

With --lobby the same game is set up through our lobby server
(tools/lobby_server, started per pair on free ports, its log copied to
<mode>-server.log): both instances log on (--lobby-logon Host / Guest),
the host creates the game in the first channel (--lobby-host: New Game
there, then the same setup and waiting room as a LAN host) and the guest
joins it from the channel's game list (--lobby-join); the call counts go
in as lobby:<name>. --warp (with --lobby): the host clicks the waiting
room's warp button once first (CLobbyManager::StartGame: the game goes into
its option group on the server). --coverage-log SOURCE: on a pass, our
instances' logs are copied to build/coverage-logs/SOURCE-<role>.log.

With --players N (up to 4) the host gets --lan-humans N and N - 1 guests
join (from <build>-guest, <build>-guest2, ...); each guest's trace is
compared with the host's.

Usage: python tools/check_multiplayer.py [--against-original | --original] [--lobby] [--players N]
       [--mixed] [--ticks N] [--seed S] [--seconds T] [--join-delay N] [--fullscreen] [--guest-x X]
       [--dump-tick N[,N...]] [--computers N]
       [--min-ticks N] [--name NAME] [--no-record] [--warp] [--coverage-log SOURCE] [--build x64/Release]
       [--standalone] [--own-network] [--relay] [--s3lobby]

--relay: our network layer through a relay (docs/network_layer.md): needs --own-network or the 64-bit
build. --s3lobby (with --lobby): the server for real players instead of the test equipment. Both run
tools/lobby_server/cmd/s3lobby on this computer (tools/s3lobby.py).

--portable PROGRAM: our instances are the portable program (docs/portable_plan.md), each from a folder of its
own (build/portable-multiplayer). On Linux always, on a screen of its own (tools/virtual_screen.py); the original
doesn't run there, so --reference TRACE compares with one it left on Windows
(build/checks/multiplayer/original-host.tsv of a run with the same options).
"""

import argparse
import ctypes
import glob
import os

import build_dirs
import re
import shutil
import subprocess
import sys
import time
from ctypes import wintypes

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_lobby  # noqa: E402
import compare_traces  # noqa: E402
import game_lock  # noqa: E402
import leftover_processes  # noqa: E402
import s3lobby  # noqa: E402
import simulate  # noqa: E402
import virtual_screen  # noqa: E402
import whole_game  # noqa: E402

COPIED = ("s3re_launcher.exe", "s3re.dll", "s3re.map", "s3re_host.exe", "s3re.exe")  # the host for --standalone
WINDOWS = sys.platform == "win32"
LOG_LINE = re.compile(r"give-up:|SendGameStatus|\] (lan:|lobby-[a-z]+:|net-schedule:|stay-active:|menu-hang:|network:|host: our own DirectPlay|NET:|determinism trace:|exit-after)")


def search_port_users():
    """The programs that hold port 47624 (Windows' dplaysvr.exe keeps it for a while after a session)."""
    out = subprocess.run(["netstat", "-ano", "-p", "UDP"], capture_output=True, text=True, errors="replace").stdout
    return re.findall(r":47624\s+\S+\s+(\d+)", out)


def wait_for_search_port(seconds=120):
    end = time.time() + seconds
    while search_port_users() and time.time() < end:
        time.sleep(1)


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
    if not WINDOWS:
        return []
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


def traces(folder):
    return set(glob.glob(os.path.join(folder, "determinism-*.tsv")))


def host_in_waiting_room(log):
    """True once the host's log says it reached the waiting room (its session exists)."""
    try:
        with open(log, encoding="utf-8", errors="replace") as f:
            return "lan: host: waiting room" in f.read()
    except OSError:
        return False


def guest_roles(args):
    """The guests' role names: guest, guest2, guest3, ..."""
    return ["guest" if k == 1 else f"guest{k}" for k in range(1, args.players)]


def launcher(folder, portable):
    """The start of the command that runs the instance in this folder."""
    if not portable:
        return [os.path.join(folder, "s3re_launcher.exe")]
    return [sys.executable, os.path.join(ROOT, "tools", "portable_launcher.py"),
            "--program", os.path.join(folder, os.path.basename(portable))]


def provide_portable(program, folder):
    """The portable program in a folder of its own: its log, settings and trace are written there."""
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    shutil.copy(program, folder)
    with open(os.path.join(folder, "s3re_settings.txt"), "w", encoding="ascii") as f:
        f.write(simulate.SETTINGS)


def sides_of(mode):
    """Whose code the host and the guests run: "ours" or "original" each (a mixed pair: "original-ours")."""
    host, _, guests = mode.partition("-")
    return host, guests or host


def run_pair(mode, host_dir, guest_dirs, out_dir, args):
    """Runs the host and its guests once; returns {role: (log copy, trace copy or None)}."""
    host_side, guest_side = sides_of(mode)

    def flags(side):
        return ["--original"] if side == "original" else ["--host"] if args.standalone else []

    def portable(side):
        return args.portable if side == "ours" else None

    common = ["--stay-active", "--seed", str(args.seed), "--trace-determinism", "--trace-skip-local-view",
              "--exit-after-ticks", str(args.ticks)]
    if not args.fullscreen:
        common.append("--windowed")
    if args.dump_tick:
        common += ["--dump-tick", args.dump_tick]
    if args.fixed_delay:
        common += ["--net-fixed-delay", str(args.fixed_delay)]
    # Our own network layer (host/direct_play.cpp; always in the 64-bit build): everything on
    # this computer, so that Windows' firewall has nothing to ask about.
    environment = dict(os.environ)
    if args.directplay and WINDOWS:  # (dplaysvr.exe of a game before keeps the port for searches for a while)
        wait_for_search_port()
    if "ours" in (host_side, guest_side):  # (the original's instances don't look at these)
        if mode == "ours" or not args.directplay:  # (Windows would take our ports again: direct_play_tests.cpp)
            environment["S3RE_NETWORK_LOOPBACK"] = "1"
        if args.own_network:
            environment["S3RE_OWN_NETWORK"] = "1"
        if args.directplay:
            environment["S3RE_NETWORK_PROTOCOL"] = "directplay"
        if args.loss:
            environment["S3RE_NETWORK_LOSS"] = str(args.loss)
    server = None
    real_server = None
    if (args.relay and mode == "ours") or args.s3lobby:
        real_server = s3lobby.Server(os.path.join(out_dir, f"{mode}-s3lobby"), lobby=args.s3lobby,
                                     players=["Host"] + ["Guest" if k == 1 else f"Guest{k}" for k in range(1, args.players)])
        if args.relay and mode == "ours":
            environment["S3RE_NETWORK_RELAY"] = real_server.relay
    if args.lobby and args.s3lobby:
        common += ["--lobby-server", real_server.index, "--lobby-password", s3lobby.PASSWORD]
        host_role = ["--lobby-logon", "Host", "--lobby-host"]
        guest_role = lambda name: ["--lobby-logon", name, "--lobby-join"]  # noqa: E731
    elif args.lobby:
        # Both log on to our lobby server; the host creates the game in the
        # first channel, the guest joins it from the channel's game list.
        server_log = os.path.join(out_dir, f"{mode}-server.log")
        if os.path.exists(server_log):
            os.remove(server_log)  # the server appends
        index_port = check_lobby.free_udp_port()
        lobby_port = check_lobby.free_udp_port()
        server = subprocess.Popen([check_lobby.SERVER_EXE, "-index", f"127.0.0.1:{index_port}",
                                   "-lobby", f"127.0.0.1:{lobby_port}", "-diff", "-quiet",
                                   "-seed", "1", "-log", server_log,
                                   *(["-features"] if args.server_features else [])])
        common += ["--lobby-server", f"127.0.0.1:{index_port}"]
        host_role = ["--lobby-logon", "Host", "--lobby-host"]
        guest_role = lambda name: ["--lobby-logon", name, "--lobby-join"]  # noqa: E731
    else:
        host_role = ["--lan-host", "Host"]
        guest_role = lambda name: ["--lan-join", name]  # noqa: E731
    if args.host_ticks:
        # The host leaves the game early (a normal shutdown at that tick); the
        # guests play on: the player-left path, a new time server (OnNetNewHost).
        common_host = [a if i == 0 or common[i - 1] != "--exit-after-ticks" else str(args.host_ticks)
                       for i, a in enumerate(common)]
    else:
        common_host = common
    host = launcher(host_dir, portable(host_side)) + flags(host_side) + common_host + [
        "--window-pos", "0,0", "--window-title", f"S3 host ({mode})"] + host_role + [
        "--exit-after-seconds", str(args.seconds)]
    if args.computers:
        host += ["--lan-computers", str(args.computers)]
    if args.cells:
        host += ["--lan-cells"]
    if args.warp:
        host += ["--lan-warp"]
    if args.kick:
        host += ["--lan-kick"]
    if args.clan:
        # In a lobby game with --server-features each player has a clan of its own.
        host += ["--lan-clan"] + ([] if args.lobby else ["--lan-open-slot"])
    if args.host_input_script:
        host += ["--input-script", os.path.abspath(args.host_input_script)]
    if args.players > 2:
        host += ["--lan-humans", str(args.players)]
    roles = guest_roles(args)
    guests = []
    for k, (role, folder) in enumerate(zip(roles, guest_dirs), start=1):
        name = "Guest" if k == 1 else f"Guest{k}"
        x = k * args.guest_x // len(roles)
        guests.append(launcher(folder, portable(guest_side)) + flags(guest_side) + common + [
            "--window-pos", f"{x},{40 * (k - 1)}", "--window-title", f"S3 {role} ({mode})"] + guest_role(name))
        if args.give_up and k == 1:
            guests[-1] += ["--give-up-at", str(args.give_up)]
        if args.cells and k == 1 and not args.lobby:
            # The guest's own team and chat cells with real input (window messages).
            # Not in a lobby game: it is a ladder game, whose team cell only says
            # so with a message box ("not possible to switch Teams").
            guests[-1] += ["--lan-cells"]
        if args.team_switch and k == 1:
            guests[-1] += ["--lan-team-switch"]
    if args.team_switch:
        host += ["--lan-open-slot"]
    folders = {"host": host_dir, **dict(zip(roles, guest_dirs))}
    before = {role: traces(folder) for role, folder in folders.items()}
    host_log = os.path.join(host_dir, "s3re.log")
    print(f"check_multiplayer: {mode}: host {' '.join(host[1:])}", flush=True)
    procs = [subprocess.Popen(host, env=environment)]
    started = time.time()
    last_start = None
    seen = set()
    kill_role, _, kill_tick = (args.kill or "").partition(":")
    try:
        while any(p.poll() is None for p in procs) and time.time() - started < args.seconds + 120:
            time.sleep(1 if kill_role else 5)
            if kill_role and len(procs) == len(folders):
                tick = max(last_tick(folder, before[role]) for role, folder in folders.items())  # (all in lockstep)
                if tick >= int(kill_tick):
                    kill_game(procs[list(folders).index(kill_role)])
                    print(f"check_multiplayer: {mode}: {kill_role} killed at tick {tick} or soon after, "
                          f"{time.time() - started:.0f} s", flush=True)
                    kill_role = ""
            elapsed = time.time() - started
            waiting = len(procs) - 1 < len(guests)
            first = len(procs) == 1 and elapsed >= 10 and (host_in_waiting_room(host_log) or elapsed >= args.join_delay)
            later = len(procs) > 1 and time.time() - last_start >= args.guest_interval
            if waiting and (first or later):
                # The first guest joins once the host's session exists (its waiting
                # room), at the latest after --join-delay seconds; the others follow
                # --guest-interval seconds apart.
                role = roles[len(procs) - 1]
                run = guests[len(procs) - 1] + ["--exit-after-seconds", str(max(60, int(args.seconds - elapsed)))]
                print(f"check_multiplayer: {mode}: {role} after {elapsed:.0f} s: {' '.join(run[1:])}", flush=True)
                procs.append(subprocess.Popen(run, env=environment))
                last_start = time.time()
            for window in game_windows():
                key = repr(window)
                if key not in seen and not window[1].startswith("S3"):
                    seen.add(key)
                    print(f"check_multiplayer: {time.time() - started:5.0f}s window {window}", flush=True)
    except BaseException:  # (no game is left running when this script fails)
        for p in procs:
            if p.poll() is None:
                try:
                    kill_game(p)
                except (RuntimeError, subprocess.CalledProcessError) as error:
                    print(f"check_multiplayer: {error}")
        raise
    codes = []
    for p in procs:
        try:
            codes.append(p.wait(timeout=60))
        except subprocess.TimeoutExpired:
            p.kill()
            codes.append("killed")
    print(f"check_multiplayer: {mode}: exit codes {codes} after {time.time() - started:.0f} s")
    if server is not None:
        server.terminate()
        server.wait(timeout=10)
    if real_server is not None:
        print(f"check_multiplayer: {mode}: s3lobby: {real_server.stop()}")
    result = {}
    for role, folder in folders.items():
        log = os.path.join(out_dir, f"{mode}-{role}.log")
        source = os.path.join(folder, "s3re.log")
        if os.path.exists(source):
            shutil.copy2(source, log)
        new = sorted(traces(folder) - before[role], key=os.path.getmtime)
        trace = None
        if new:
            trace = os.path.join(out_dir, f"{mode}-{role}.tsv")
            shutil.copy2(new[-1], trace)
            for dump in glob.glob(new[-1][:-4] + "-world-*.bin"):
                tick = dump[len(new[-1]) - 4 + len("-world-"):-4]
                shutil.copy2(dump, os.path.join(out_dir, f"{mode}-{role}-world-{tick}.bin"))
        result[role] = (log, trace)
        print(f"--- {mode} {role}: {log}, trace {trace or '(none)'}")
        if os.path.exists(log):
            with open(log, encoding="utf-8", errors="replace") as f:
                for line in f:
                    if LOG_LINE.search(line):
                        print(line.rstrip())
    return result


def last_tick(folder, before):
    """The last whole tick in the trace this run's instance writes in this folder (0: none yet, or not readable:
    the 32-bit DLL shares its trace with nobody while it writes)."""
    new = traces(folder) - before
    if not new:
        return 0
    try:
        with open(max(new, key=os.path.getmtime), "rb") as f:
            f.seek(max(0, os.path.getsize(f.name) - 20000))
            lines = [line for line in f.read().split(b"\n")[:-1] if line.startswith(b"T\t")]
    except PermissionError:
        return 0
    return int(lines[-1].split(b"\t")[1]) if lines else 0


def kill_game(proc):
    """Ends the game started by one of our launchers, without a word to the others (only that launcher's child)."""
    children = [p for p in leftover_processes.processes()
                if p["ParentProcessId"] == proc.pid and p["Name"] in ("S3.EXE", "s3re.exe", "s3re_host.exe")]
    if len(children) != 1:
        raise RuntimeError(f"the launcher {proc.pid} has {len(children)} game programs")
    subprocess.run(["taskkill", "/f", "/pid", str(children[0]["ProcessId"])], check=True, capture_output=True)


def common_ticks(a, b):
    """Ticks both traces have in their first segment (0 if either has none)."""
    sa, sb = compare_traces.load(a), compare_traces.load(b)
    if not sa or not sb:
        return 0
    return len(set(sa[0]["T"]) & set(sb[0]["T"]))


def compare(label, a, b, args):
    """compare_traces on two traces; True when identical with enough ticks."""
    if not a or not b:
        print(f"check_multiplayer: {label}: FAIL (a trace is missing)")
        return False
    run = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "compare_traces.py"), a, b],
                         capture_output=True, text=True)
    print(f"check_multiplayer: {label}:")
    print(run.stdout.rstrip())
    ticks = common_ticks(a, b)
    if run.returncode != 0:
        print(f"check_multiplayer: {label}: FAIL (traces differ)")
        return False
    if ticks < args.min_ticks:
        print(f"check_multiplayer: {label}: FAIL ({ticks} common ticks, --min-ticks {args.min_ticks})")
        return False
    print(f"check_multiplayer: {label}: PASS ({ticks} common ticks)")
    return True


def kick_lines(log):
    """What the host's log says about the kick (--kick), the times left out."""
    with open(log, encoding="utf-8", errors="replace") as f:
        lines = [line.split("] ", 1)[-1].rstrip() for line in f]
    return [line for line in lines if line.startswith("lan: host: kick") or " the kick: " in line]


def compare_kicks(results):
    """No game starts with --kick: the slots before and after must be the same in every pair."""
    found = {mode: kick_lines(result["host"][0]) for mode, result in results.items()}
    ok = True
    for mode, lines in found.items():
        print(f"check_multiplayer: {mode}: the kick:")
        for line in lines:
            print(f"  {line}")
        ok &= any("clicking Cancel" in line for line in lines)
    ok &= len({tuple(lines) for lines in found.values()}) == 1
    print(f"check_multiplayer: the kick: {'PASS' if ok else 'FAIL'}")
    return ok


def record_calls(logs, args):
    """Our pair's call counts (host and guest merged) into re/whole_game_calls.csv."""
    calls = {}
    for log in logs:
        if not os.path.exists(log):
            continue
        with open(log, encoding="utf-8", errors="replace") as f:
            for m in re.finditer(r"\] calls (\S+) (\d+)", f.read()):
                calls[m.group(1)] = max(calls.get(m.group(1), 0), int(m.group(2)))
    if not calls:
        print("check_multiplayer: no call counts in the logs, nothing recorded")
        return
    name = args.name or (f"tcpip-{args.players}p-{args.computers}c" if args.computers else f"tcpip-{args.players}p")
    source = f"{'lobby' if args.lobby else 'lan'}:{name}"
    added, updated = whole_game.record_named(
        source, args.ticks, calls,
        note=f"two-instance LAN game, seed {args.seed}, host and guest traces identical")
    called = sum(1 for c in calls.values() if c > 0)
    print(f"check_multiplayer: {called} of {len(calls)} replaced functions called; "
          f"re/whole_game_calls.csv ({source}): {added} rows added, {updated} updated")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    which = parser.add_mutually_exclusive_group()
    which.add_argument("--original", action="store_true", help="run only the original pair")
    which.add_argument("--mixed", action="store_true",
                       help="one instance of ours with the original's: ours as guest(s), then as host; all four "
                            "traces must be the same. (Injected build: both over Windows' DirectPlay)")
    which.add_argument("--against-original", action="store_true",
                       help="run our pair and the original pair and compare them too")
    parser.add_argument("--ticks", type=int, default=1500, help="--exit-after-ticks (default 1500)")
    parser.add_argument("--seed", type=int, default=127, help="--seed for both instances (default 127)")
    parser.add_argument("--seconds", type=int, default=600,
                        help="time-out of the host (--exit-after-seconds; default 600)")
    parser.add_argument("--join-delay", type=int, default=120,
                        help="latest start of the guest in seconds (it starts as soon as the host's "
                             "waiting room is open; default 120)")
    parser.add_argument("--fullscreen", action="store_true",
                        help="exclusive full screen as the game normally runs (default: --windowed, "
                             "since a background full-screen instance loses its surfaces)")
    parser.add_argument("--dump-tick", help="--dump-tick N[,N...] for both instances; the dumps are copied "
                                            "to build/checks/multiplayer/<mode>-<role>-world-<tick>.bin "
                                            "(compare with tools/diff_world_dumps.py)")
    parser.add_argument("--guest-x", type=int, default=960, help="the guest window's left edge (default 960)")
    parser.add_argument("--min-ticks", type=int, default=200, help="common ticks needed (default 200)")
    parser.add_argument("--cells", action="store_true",
                        help="the host clicks the waiting room's race button and an open slot's close-slot "
                             "and remove-player cells (twice each) first, the first guest clicks its team and "
                             "chat cells and types a chat line with real input (launcher --lan-cells)")
    parser.add_argument("--team-switch", action="store_true",
                        help="the first guest asks for another team in the waiting room and, once moved, for "
                             "its own team again (launcher --lan-team-switch; the host gets --lan-open-slot: team 0 one open "
                             "slot to move into, closed once every player is ready)")
    parser.add_argument("--host-ticks", type=int, default=0,
                        help="the host's --exit-after-ticks (default: --ticks): the host leaves early and the "
                             "guests play on to --ticks")
    parser.add_argument("--compare-guests", action="store_true",
                        help="with --host-ticks: our guest's trace must equal the original guest's (use a --ticks "
                             "that ends the guests before the dropped host becomes a computer player)")
    parser.add_argument("--computers", type=int, default=0,
                        help="computer players the host adds in the waiting room (--lan-computers; default none)")
    parser.add_argument("--name", default=None,
                        help="source name lan:NAME for the call counts (default tcpip-2p, tcpip-2p-Nc with --computers N)")
    parser.add_argument("--no-record", action="store_true", help="don't write call counts")
    parser.add_argument("--host-input-script", metavar="FILE",
                        help="--input-script FILE for the host (in-game input, e.g. a chat line)")
    parser.add_argument("--warp", action="store_true",
                        help="with --lobby: the host clicks the waiting room's warp button once "
                             "(launcher --lan-warp; CLobbyManager::StartGame)")
    parser.add_argument("--server-features", action="store_true",
                        help="with --lobby: the lobby server's -features (every player in a clan of its own, a line "
                             "from the server during the game)")
    parser.add_argument("--clan", action="store_true",
                        help="with --kick, or --lobby --server-features: the host's setup gives out teams by clan (launcher --lan-clan, "
                             "--lan-open-slot)")
    parser.add_argument("--kick", action="store_true",
                        help="the host kicks the first guest and closes the waiting room with Cancel (launcher "
                             "--lan-kick); no game starts, the host's slots before and after are compared; use a "
                             "short --seconds, which ends both instances")
    parser.add_argument("--coverage-log", metavar="SOURCE",
                        help="when the check passes, copy our instances' s3re.log files to "
                             "build/coverage-logs/SOURCE-<role>.log")
    parser.add_argument("--lobby", action="store_true",
                        help="a lobby game instead of a LAN game: our lobby server (tools/lobby_server) runs "
                             "on free ports, the host logs on and creates the game in the first channel "
                             "(--lobby-host), the guest joins it from there (--lobby-join); call counts as "
                             "lobby:NAME")
    parser.add_argument("--players", type=int, default=2, choices=range(2, 5),
                        help="human players (instances), the host included (default 2; more: --lan-humans on "
                             "the host, guests from <build>-guest, <build>-guest2, ...)")
    parser.add_argument("--guest-interval", type=int, default=30,
                        help="seconds between the guests' starts after the first (default 30)")
    parser.add_argument("--give-up", type=int, metavar="TICK",
                        help="the first guest demolishes its military buildings at this game tick "
                             "(launcher --give-up-at): it loses and the game ends")
    parser.add_argument("--kill", metavar="ROLE:TICK",
                        help="end the game of host, guest, guest2 ... at that tick without a word to the others "
                             "(Windows, 3 players or more: the others must stay identical to --ticks)")
    parser.add_argument("--fixed-delay", type=int, default=0,
                        help="--net-fixed-delay N on both instances: commands execute N steps after they were "
                             "issued, independent of timing (tooling/net_schedule.cpp), so ours vs original "
                             "counts with --computers too")
    parser.add_argument("--no-go-build", action="store_true", help="with --lobby: don't rebuild the server")
    parser.add_argument("--standalone", action="store_true", default=True,
                        help="our instances in s3re_host.exe (s3re_launcher --host: none of S3.EXE's code; "
                             "docs/history/standalone_plan.md); no call counts are merged")
    parser.add_argument("--relay", action="store_true", help="our network layer through a relay on this computer")
    parser.add_argument("--s3lobby", action="store_true", help="with --lobby: the server for real players")
    parser.add_argument("--own-network", action="store_true",
                        help="our instances use our own DirectPlay (host/direct_play.cpp) in a 32-bit direct build "
                             "too (the 64-bit build has no other)")
    parser.add_argument("--mixed-host", default="original,ours", choices=["original,ours", "original", "ours"],
                        help="with --mixed: whose code hosts (default: both, one after the other)")
    parser.add_argument("--directplay", action="store_true",
                        help="our own network layer speaks as Windows' DirectPlay does (docs/original_network_plan.md)")
    parser.add_argument("--loss", type=int, default=0, metavar="PERCENT",
                        help="with --directplay: of our messages without guarantee, lose, double and delay so many each")
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--portable", metavar="PROGRAM", default=None if WINDOWS else simulate.DEFAULT_PROGRAM,
                        help="our instances are this portable program (docs/portable_plan.md)")
    parser.add_argument("--reference", metavar="TRACE",
                        help="compare our host's trace with this one too (the original's, from an earlier run)")
    args = parser.parse_args()
    if args.portable:
        args.standalone = True
    if args.lobby and not args.no_go_build:
        check_lobby.build_server()

    # The original's instances come from the normal build when ours is the direct one.
    host_dirs = {"ours": build_dirs.bin_dir(args.build), "original": build_dirs.original_bin_dir(args.build)}
    guest_dirs = {mode: [folder + "-" + role for role in guest_roles(args)] for mode, folder in host_dirs.items()}
    out_dir = os.path.join(ROOT, "build", "checks", "multiplayer")
    if args.portable:
        out_dir = (os.path.join(ROOT, "build", "portable-multiplayer") if WINDOWS else
                   os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(args.portable))), "multiplayer"))
        host_dirs["ours"] = os.path.join(out_dir, "host")
        guest_dirs["ours"] = [os.path.join(out_dir, role) for role in guest_roles(args)]
    os.makedirs(out_dir, exist_ok=True)
    modes = ["original"] if args.original else [f"{side}-{'original' if side == 'ours' else 'ours'}" for side in args.mixed_host.split(",")] if args.mixed else ["ours", "original"] if args.against_original else ["ours"]

    results = {}
    # One lock for both instances of each pair: the owner starts and waits for both.
    with game_lock.held("check_multiplayer"), virtual_screen.shown():
        # (Inside the lock: a check that waits must not touch the folders of the one that runs.)
        if args.portable:
            for folder in [host_dirs["ours"], *guest_dirs["ours"]]:
                provide_portable(args.portable, folder)
        for mode, host_dir in host_dirs.items() if WINDOWS else ():
            if mode == "ours" and args.portable:
                continue
            for folder in guest_dirs[mode]:
                os.makedirs(folder, exist_ok=True)
                for name in COPIED:
                    if os.path.exists(os.path.join(host_dir, name)):
                        shutil.copy2(os.path.join(host_dir, name), folder)
        for mode in modes:
            host_side, guest_side = sides_of(mode)
            results[mode] = run_pair(mode, host_dirs[host_side], guest_dirs[guest_side], out_dir, args)

    ok = True
    if args.kick:
        ok = compare_kicks(results)
    for mode in modes if args.kill else []:
        left = [role for role in results[mode] if role != args.kill.partition(":")[0]]
        for role in left[1:]:
            a, b = results[mode][left[0]][1], results[mode][role][1]
            ok &= compare(f"{mode}: {left[0]} vs {role}, who are left", a, b, args)
            if a and b and common_ticks(a, b) < args.ticks:
                print(f"check_multiplayer: {mode}: FAIL (those left stopped before tick {args.ticks})")
                ok = False
    for mode in modes if not args.kick and not args.kill else []:
        for role in guest_roles(args):
            ok &= compare(f"{mode}: host vs {role}", results[mode]["host"][1], results[mode][role][1], args)
    if args.reference:
        ok &= compare("ours vs the reference (host)", results["ours"]["host"][1], args.reference, args)
    # (With computer players or a player who gives up the two games differ anyway, see below.)
    if len(modes) == 2 and args.mixed and not args.kick and not args.kill and (args.fixed_delay or not (args.computers or args.give_up)):
        ok &= compare("original-ours vs ours-original (host)", results[modes[0]]["host"][1],
                      results[modes[1]]["host"][1], args)
    if args.against_original and not args.kick:
        same = compare("ours vs original (host)", results["ours"]["host"][1], results["original"]["host"][1], args)
        if args.computers and not args.fixed_delay:
            # Commands (the computer players') are announced over the network with an execute step
            # that depends on timing, so two runs differ even for the original (2026-12-10: two original
            # runs differed from tick 46). Only each pair's host = guest is evidence then.
            print("check_multiplayer: ours vs original (host) is informational with --computers "
                  "(command timing differs between runs)")
        else:
            ok &= same
        if args.host_ticks and args.compare_guests:
            # Guests that end soon after the host left (before the dropped player becomes a
            # computer player at a timing-dependent step): our guest must equal the original's.
            ok &= compare("ours vs original (guest)", results["ours"]["guest"][1],
                          results["original"]["guest"][1], args)
        elif args.host_ticks:
            # After the host left, the step at which each guest notices it depends on timing.
            compare("ours vs original (guest, informational: the host leaves at a timing-dependent step)",
                    results["ours"]["guest"][1], results["original"]["guest"][1], args)
    print(f"check_multiplayer: {'PASS' if ok else 'FAIL'}")
    if ok and "ours" in results and not args.no_record and not args.standalone:
        record_calls([results["ours"][role][0] for role in ["host"] + guest_roles(args)], args)
    if ok and "ours" in results and args.coverage_log:
        logs = os.path.join(ROOT, "build", "coverage-logs")
        os.makedirs(logs, exist_ok=True)
        for role in ["host"] + guest_roles(args):
            target = os.path.join(logs, f"{args.coverage_log.replace(':', '_')}-{role}.log")
            shutil.copyfile(results["ours"][role][0], target)
            print(f"check_multiplayer: our {role}'s s3re.log copied to {target} "
                  f"(source {args.coverage_log}, ticks {args.ticks})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
