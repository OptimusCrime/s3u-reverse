#!/usr/bin/env python3
"""Lobby check: the original and our build against our lobby server.

Usage: python tools/check_lobby.py [--name NAME] [--chat TEXT | --no-chat]
                                   [--script FILE] [--server-option OPT ...]
                                   [--seconds N] [--build B] [--only original|ours]
                                   [--out DIR] [--no-go-build] [--no-record]
                                   [--coverage-log SOURCE]
                                   [--banner FILE ... | --patch FILE ...] [--ftp-root DIR]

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

With --script FILE (tools/lobby_scripts/, steps in
src/s3re/tooling/lobby_script.cpp) the game then runs the script's lobby
steps in the channel (chat commands, the server's test commands, the
dialog's buttons, private chats) and dumps the client's lobby state to
s3re.log before each step ("lobby-dump:" lines). The dumps and the step
lines ("lobby-script:") of both runs must be identical too, the script
must have ended ("lobby-script: done"), and the chat log the game writes
for "/chatlog" (Settlers3Ultimate/Chatlog.txt; kept as chatlog-<mode>.txt
and removed again, an older file is left as it was) must be the same
without its time stamps. --server-option passes options to the server
(e.g. -features).

When the check passes (both sides run), the call counts of our run
("calls <name> <n>" lines that --exit-after-seconds writes to s3re.log)
go to re/whole_game_calls.csv as source lobby:logon-chat (lobby:logon with
--no-chat; ticks 0: no game runs), like the whole-game checks
(tools/whole_game.py); --no-record skips that. With --script nothing is
recorded there; --coverage-log SOURCE copies our run's s3re.log to
build/coverage-logs/<SOURCE>.log instead (':' becomes '_'), for whoever
records the call counts.

FTP runs (--banner / --patch): the server also runs its FTP role on
127.0.0.1:21 (the game always uses port 21), serving --ftp-root (default
tools/lobby_server/testdata/ftp, the banners made by
tools/lobby_server/testdata/make_banners.py). The launcher gets
--ftp-dir <out>/ftp-<mode> (emptied first), so the game's Banner and
Patches folders are redirected there and nothing is written to the game
folder; a downloaded patch is never registered (never run). --banner FILE
(below the root; repeatable, one per server page visit, in order;
--all-banners: every picture of make_banners.py in its order, then a file
the server does not have): the server page offers them as the lobby
banner one after the other, and a generated lobby script
(<out>/banner-script.txt) logs the banner's state before the first visit
and after each ("lobby-script: banner" lines: image id, URL, the download
thread's done flag / error / status, a hash of the banner surface). --patch FILE (repeatable, one folder): the index server offers the
files as an update; --lobby-patch answers yes, the download dialog fetches
the first file, the registration is refused, the dialog's report is
confirmed and the logon dialog is shown again (no lobby, no chat). Compared in
addition: the server's FTP log (role ftp), the "ftp-redirect:" and
"lobby-patch:" lines of s3re.log, and the files that arrived in
ftp-<mode> (names and bytes; each must equal the file the server served).

--portable PROGRAM: our side is the portable program (docs/portable_plan.md), which downloads with its own FTP client
(src/portable/system/download_library.cpp) and gets the game's folder as links (game_links), so that the downloads stay
out of the real one. Of the FTP log only the files asked for and sent are compared (Windows' client opens the
second connection the other way round), and with --patch only our side runs: its registration goes into
a settings file of the run's own.

Each run opens the game window for about N seconds (default 75); don't
touch mouse or keyboard. Default output folder:
build/checks/lobby-check/. Details: docs/tools/runtime_checks.md
("Lobby runs").
"""

import argparse
import difflib
import hashlib
import os
import re
import shutil
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import game_lock  # noqa: E402
import whole_game  # noqa: E402

SERVER_DIR = os.path.join(ROOT, "tools", "lobby_server")
SERVER_EXE = os.path.join(SERVER_DIR, "bin", "lobbyserver.exe" if sys.platform == "win32" else "lobbyserver")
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
    roles = {"index": [], "lobby": [], "peer": [], "ftp": []}
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            role = line.split(" ", 1)[0]
            if role not in roles:
                continue
            roles[role].append(re.sub(r" blk=\d+", "", line))
    return roles


CHATLOG = os.path.join(ROOT, "Settlers3Ultimate", "Chatlog.txt")
TIME_STAMP = re.compile(r"^[A-Z][a-z]{2} [A-Z][a-z]{2} [ \d]\d \d\d:\d\d:\d\d \d{4}")


def chatlog_size():
    return os.path.getsize(CHATLOG) if os.path.exists(CHATLOG) else None


def take_chatlog(before, out, mode):
    """What the run added to the game's chat log, kept in out; the file restored."""
    path = os.path.join(out, f"chatlog-{mode}.txt")
    if os.path.exists(path):
        os.remove(path)
    if not os.path.exists(CHATLOG):
        return None
    with open(CHATLOG, "rb") as f:
        data = f.read()
    added = data[before or 0:]
    with open(path, "wb") as f:
        f.write(added)
    if before is None:
        os.remove(CHATLOG)
    else:
        with open(CHATLOG, "wb") as f:
            f.write(data[:before])
    return [TIME_STAMP.sub("<time>", line) for line in added.decode("latin-1").splitlines()]


def game_links():
    """A folder with links to everything in the game's folder (build/game-links): what the
    program adds there is not in the real one. Never deleted as a whole: the links are the real files."""
    real, links = os.path.join(ROOT, "Settlers3Ultimate"), os.path.join(ROOT, "build", "game-links")
    os.makedirs(links, exist_ok=True)
    for name in os.listdir(real):
        source, target = os.path.join(real, name), os.path.join(links, name)
        if os.path.exists(target) or name.endswith(".lock"):
            continue
        if sys.platform != "win32":
            os.symlink(source, target)
        elif os.path.isdir(source):
            import _winapi
            _winapi.CreateJunction(source, target)
        else:
            os.link(source, target)
    for name in ("Banner", "Patches"):  # (made by an earlier run; the real folder has none)
        folder = os.path.join(links, name)
        if os.path.isdir(folder) and not os.path.exists(os.path.join(real, name)):
            shutil.rmtree(folder)
    return links


def files_only(lines):
    """An FTP log's lines about the files themselves."""
    return [line for line in lines if re.search(r"(<-|--) RETR ", line)]


def without_build(line):
    """A game's random number, and its program's: the original says its checksum there, ours the simulation's version
    (src/s3re/game/net/simulation_version.h)."""
    return re.sub(r"\bguid=[0-9a-f]{32}\b|\bbuild=[0-9a-f]{8},[0-9a-f]{8}\b", "", line)


def last_answer(line):
    """A dump line with only the server's last answer of a failed download: Windows' client also
    keeps the good ones before it."""
    return re.sub(r'(status ").*?((?:[45]\d\d [^\\"]*)(?:\\x0d\\x0a)?")', r"\1\2", line)


def ftp_files(folder):
    """{relative path: sha256} of the files below folder."""
    files = {}
    for base, _, names in os.walk(folder):
        for name in names:
            path = os.path.join(base, name)
            with open(path, "rb") as f:
                files[os.path.relpath(path, folder).replace(os.sep, "/")] = hashlib.sha256(f.read()).hexdigest()
    return files


# The game's settings key as Windows shows it to the 32-bit game: the
# machine key and the user's VirtualStore copy (registry virtualization).
# Only hashes of `reg query /s` are compared and printed: the values
# include the user's serial.
REGISTRY_KEYS = [
    r"HKLM\SOFTWARE\WOW6432Node\BlueByte",
    r"HKCU\Software\Classes\VirtualStore\MACHINE\SOFTWARE\WOW6432Node\BlueByte",
]


def registry_snapshot():
    """sha256 of the game's registry keys (reg query /s); never their text."""
    digest = hashlib.sha256()
    for key in REGISTRY_KEYS:
        result = subprocess.run(["reg", "query", key, "/s"], capture_output=True)
        digest.update(key.encode() + b"\0" + str(result.returncode).encode() + b"\0" + result.stdout)
    return digest.hexdigest()


def run_mode(mode, args, out, index_port, lobby_port):
    """One side's run (the caller holds the game lock: the server's FTP role
    needs port 21, so the lock is taken before the server starts)."""
    log = os.path.join(out, f"server-{mode}.log")
    if os.path.exists(log):
        os.remove(log)
    ftp_dir = os.path.join(out, f"ftp-{mode}")
    if args.ftp:
        if os.path.isdir(ftp_dir):
            shutil.rmtree(ftp_dir)
        os.makedirs(ftp_dir)
    server = subprocess.Popen([SERVER_EXE, "-index", f"127.0.0.1:{index_port}",
                               "-lobby", f"127.0.0.1:{lobby_port}", "-diff", "-quiet",
                               "-seed", "1", "-log", log] + list(args.server_option))
    try:
        time.sleep(1)
        if server.poll() is not None:
            sys.exit(f"check_lobby: the server did not start (exit {server.returncode})")
        # Our program can't run the original.
        program, bindir = build_dirs.launchers(args.build)[1 if mode == "original" else 0]
        launcher = [program]
        if mode == "original":
            launcher.append("--original")
        elif args.host:
            launcher.append("--host")
        launcher += ["--lobby-server", f"{args.server_host}:{index_port}", "--lobby-logon", args.name,
                     "--exit-after-seconds", str(args.seconds),
                     # A run that loses the focus goes on (Windows' firewall asks
                     # about a new copy of the program; the game waits without
                     # the focus, and the log-on stopped after "Result 9").
                     "--stay-active"]
        if args.password:
            launcher += ["--lobby-password", args.password]
        if args.logon_plan:
            launcher += ["--lobby-logon-plan", args.logon_plan]
        if args.registry_guard:
            launcher.append("--registry-guard")
        if args.chat:
            launcher += ["--lobby-chat", args.chat]
        if args.script:
            launcher += ["--lobby-script", args.script]
        if args.host_game:
            launcher += ["--lobby-host", "--windowed"]
        if args.ftp:
            launcher += ["--ftp-dir", ftp_dir]
            if args.screen_dump:
                launcher += ["--screen-dump", os.path.join(out, f"screens-{mode}")]
                os.makedirs(os.path.join(out, f"screens-{mode}"), exist_ok=True)
        if args.patch:
            launcher.append("--lobby-patch")
        print(f"check_lobby: {mode}: {' '.join(launcher[1:])}", flush=True)
        environment = dict(os.environ)
        if mode == "ours" and args.portable:
            bindir = os.path.dirname(args.portable)
            links = game_links()
            k = launcher.index("--ftp-dir") if args.ftp else 0
            if args.ftp:
                del launcher[k:k + 2]
            # (Our program keeps its settings in a file of its own: there is no registry to guard.)
            launcher = [option for option in launcher if option != "--registry-guard"] + ["--lobby-cleartext"]
            launcher = [sys.executable, os.path.join(ROOT, "tools", "portable_launcher.py"), "--program", args.portable,
                        "--game-dir", links] + launcher[1:]
            environment["S3RE_SETTINGS"] = os.path.join(out, "settings.txt")
            if os.path.exists(environment["S3RE_SETTINGS"]):
                os.remove(environment["S3RE_SETTINGS"])
        before = chatlog_size()
        registry_before = registry_snapshot()
        try:
            result = subprocess.run(launcher, timeout=args.seconds + 240, env=environment)
            if mode == "ours" and args.portable:
                for name in ("Banner", "Patches"):
                    if os.path.isdir(os.path.join(links, name)):
                        shutil.copytree(os.path.join(links, name), os.path.join(ftp_dir, name))
        finally:
            chatlog = take_chatlog(before, out, mode)
        print(f"check_lobby: {mode}: launcher exit code {result.returncode}", flush=True)
        dll_log = os.path.join(bindir, "s3re.log")
        if os.path.exists(dll_log):
            shutil.copyfile(dll_log, os.path.join(out, f"s3re-{mode}.log"))
        time.sleep(1)
    finally:
        server.terminate()
        server.wait(timeout=10)
    # (Only now: it can take minutes on a busy machine, and the server notes a silent client after 60 s.)
    registry_after = registry_snapshot()
    registry_same = registry_before == registry_after
    print(f"check_lobby: {mode}: the game's registry keys {'unchanged' if registry_same else 'CHANGED'}",
          flush=True)
    roles = normalize(log)
    roles["chatlog"] = chatlog or []
    roles["dumps"] = dll_dumps(os.path.join(out, f"s3re-{mode}.log"))
    roles["files"] = ([f"{k} {v}" for k, v in sorted(ftp_files(ftp_dir).items())] if args.ftp else [])
    roles["registry"] = ["unchanged" if registry_same else "changed"]
    roles["exit"] = result.returncode
    return roles


def dll_dumps(path):
    """The script's lines of an s3re.log ("lobby-dump:", "lobby-script:"), without times."""
    if not os.path.exists(path):
        return []
    lines = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = re.search(r"\] ((?:lobby-(?:dump|script|patch|plan)|ftp-redirect|registry-guard): .*)$",
                          line.rstrip("\n"))
            if m:
                lines.append(m.group(1))
    return lines


def check_expected(mode, roles, args):
    problems = []
    lobby_expect = list(EXPECT_LOBBY)
    if args.features:
        lobby_expect = [r"-> send ClanLogon\(36\) player=1 " if "OwnPlayer" in e else e for e in lobby_expect]
    if args.chat:
        lobby_expect.append(r"-- note chat: player 1 in group 1000 \(flags 0\): " + re.escape('"' + args.chat + '"'))
    index_expect = list(EXPECT_INDEX)
    ftp_expect = []
    if args.patch:
        # The logon dialog closes before the lobby logon.
        lobby_expect = []
        index_expect = [EXPECT_INDEX[0], r"-> send PatchInfo\(18\) "]
        ftp_expect = [r"RETR /.*: \d+ bytes sent"]
    if args.banner:
        lobby_expect.append(r"-- note player 1: banner 1 for group 1: ")
        ftp_expect = [r"RETR /.*: \d+ bytes sent"]
    for role, patterns in (("index", index_expect), ("lobby", lobby_expect), ("ftp", ftp_expect)):
        for pattern in patterns:
            if not any(re.search(pattern, line) for line in roles[role]):
                problems.append(f"{mode}: {role} log has no line matching {pattern!r}")
    for line in roles["index"] + roles["lobby"] + roles["ftp"]:
        if " !! error" in line:
            problems.append(f"{mode}: server error: {line}")
    if mode == "ours" and roles["exit"] != 0:  # (a crash while it closes is in no log)
        problems.append(f"{mode}: the program ended with exit code {roles['exit']}")
    if roles["registry"] != ["unchanged"]:
        problems.append(f"{mode}: the game's registry keys changed during the run")
    return problems


def check_dll_log(mode, out, args):
    path = os.path.join(out, f"s3re-{mode}.log")
    if not os.path.exists(path):
        return [f"{mode}: no s3re.log"]
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    # Patch runs: the refused registry key ends in the game's error box
    # (Registry.cpp, line 48); after its button the menus stop in both the
    # original and ours (seen 2026-12-11, cause not analysed), so the box is
    # the end point.
    want = ("lobby-patch: message box 2 in menu state 6 (one button): 'Windows error #80070005" if args.patch
            and not args.portable else "download: " if args.patch else "lobby-host: the New Game click returned" if args.host_game
            else "lobby-chat: sent" if args.chat else "lobby-logon: menu state 7")
    problems = [] if want in text else [f"{mode}: s3re.log has no '{want}'"]
    if args.script and "lobby-script: done" not in text:
        problems.append(f"{mode}: s3re.log has no 'lobby-script: done' (the script did not finish)")
    return problems


def check_files(mode, roles, args):
    """Every file that arrived must be one the server served, byte for byte."""
    if not args.ftp:
        return []
    served = {}
    for base, _, names in os.walk(args.ftp_root):
        for name in names:
            with open(os.path.join(base, name), "rb") as f:
                served.setdefault(hashlib.sha256(f.read()).hexdigest(), []).append(name)
    problems = []
    # A failed download (FTP 550) deletes the local file WinINet had made:
    # a banner run that ends with a missing file keeps nothing.
    ends_missing = bool(args.banner) and args.banner[-1].endswith("missing.png")
    if not roles["files"] and not ends_missing:
        problems.append(f"{mode}: no file arrived in ftp-{mode}")
    for line in roles["files"]:
        path, digest = line.rsplit(" ", 1)
        if digest not in served:
            problems.append(f"{mode}: {path} is not a file the server served")
    return problems


def write_banner_script(args):
    """The lobby script of a banner run: one server page visit per banner."""
    out = args.out or os.path.join(ROOT, "build", "checks", "lobby-check")
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "banner-script.txt")
    lines = ["# Generated by tools/check_lobby.py (--banner): the server page (group 1)",
             "# once per banner; its image list ends with the next banner, which the",
             "# lobby dialog downloads (CFTPThread) and decodes (LoadBanner).",
             "banner opened"]
    for i, banner in enumerate(args.banner, 1):
        label = f"{i:02d}-" + os.path.splitext(os.path.basename(banner))[0]
        lines += ["click menu1", "pause 3000", f"banner {label}", "click menu2", "pause 2000"]
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return path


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
    # Log lines may hold characters the console has no code for.
    sys.stdout.reconfigure(errors="replace")
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--name", default="s3retest", help="logon name (default s3retest)")
    parser.add_argument("--chat", default="Hello from s3re", help="chat line to send")
    parser.add_argument("--no-chat", action="store_true", help="only log on")
    parser.add_argument("--seconds", type=int, default=75, help="seconds each game runs (default 75)")
    parser.add_argument("--host-game", action="store_true",
                        help="after the chat, click New Game in the channel and host a game "
                             "(the game setup and waiting room as with --lan-host)")
    parser.add_argument("--build", default="portable/")
    parser.add_argument("--host", action="store_true", default=True,
                        help="our run with none of S3.EXE's code (s3re_launcher --host); implies --no-record")
    parser.add_argument("--only", choices=["original", "ours"], help="run one side only (no comparison)")
    parser.add_argument("--out", help="output folder")
    parser.add_argument("--no-go-build", action="store_true")
    parser.add_argument("--no-record", action="store_true",
                        help="don't write call counts to re/whole_game_calls.csv")
    parser.add_argument("--script", help="lobby script to run in the channel (tools/lobby_scripts/)")
    parser.add_argument("--server-option", action="append", default=[],
                        help="an option for the server (repeatable; --server-option=-x)")
    parser.add_argument("--features", action="store_true",
                        help="the server's -features (patch info, clan logon, a bot member: "
                             "tools/lobby_server/README.md)")
    parser.add_argument("--coverage-log", metavar="SOURCE",
                        help="when the check passes, copy our s3re.log to build/coverage-logs/SOURCE.log")
    parser.add_argument("--banner", action="append", default=[],
                        help="a file below --ftp-root offered as the lobby banner (repeatable)")
    parser.add_argument("--all-banners", action="store_true",
                        help="--banner for every picture of tools/lobby_server/testdata/make_banners.py, "
                             "then one the server does not have")
    parser.add_argument("--portable", metavar="PROGRAM", help="our side is this portable program")
    parser.add_argument("--patch", action="append", default=[],
                        help="a file below --ftp-root offered as a patch download (repeatable, one folder)")
    parser.add_argument("--ftp-root", default=os.path.join(SERVER_DIR, "testdata", "ftp"),
                        help="folder the server's FTP role serves")
    parser.add_argument("--logon-plan", default="",
                        help="launcher --lobby-logon-plan: logon attempts before the log-on (reject-char, cancel, "
                             "status-cancel, error, create; pair with --server-option=-logon-plan=...)")
    parser.add_argument("--registry-guard", action="store_true",
                        help="launcher --registry-guard: the game's registry writes are refused "
                             "(always on with --logon-plan)")
    parser.add_argument("--server-host", default="127.0.0.1",
                        help="host part of --lobby-server (e.g. localhost: the client resolves it)")
    parser.add_argument("--password", default="", help="launcher --lobby-password")
    parser.add_argument("--screen-dump", action="store_true",
                        help="FTP runs: also write the banner surface as BMP files (screens-<mode>/)")
    args = parser.parse_args()
    args.out = args.out and os.path.abspath(args.out)
    if args.host or args.portable:
        args.no_record = True
    if args.portable:
        args.portable = os.path.abspath(args.portable)
        if args.patch:
            args.only = "ours"
    if args.logon_plan:
        args.registry_guard = True
    if args.all_banners:
        sys.path.insert(0, os.path.join(SERVER_DIR, "testdata"))
        import make_banners  # noqa: E402
        args.banner += [f"banners/{name}" for name in make_banners.BANNERS] + ["banners/missing.png"]
    args.ftp = bool(args.banner or args.patch)
    if args.banner and args.patch:
        sys.exit("check_lobby: --banner or --patch, not both")
    if args.ftp:
        args.ftp_root = os.path.abspath(args.ftp_root)
        args.server_option += ["-ftp", "127.0.0.1:21", "-ftp-root", args.ftp_root]
        for b in args.banner:
            args.server_option += ["-banner", b]
        for p in args.patch:
            args.server_option += ["-patch", p]
    if args.patch:
        args.chat = ""
        args.no_chat = True
        args.no_record = True
    if args.banner and not args.script:
        args.script = write_banner_script(args)
    if args.ftp:
        args.no_record = True
    if args.no_chat:
        args.chat = ""
    if args.features:
        args.server_option.append("-features")
    if args.script:
        args.script = os.path.abspath(args.script)
        with open(args.script, encoding="utf-8") as f:
            steps = [l for l in f if l.strip() and not l.lstrip().startswith("#")]
        # The steps take about 2 s each; the logon and channel about 60 s.
        args.seconds = max(args.seconds, 90 + 3 * len(steps))
    if args.logon_plan:
        # Each planned attempt: up to ~30 s (the status dialog, the boxes, Internet again).
        args.seconds += 30 * len([p for p in args.logon_plan.split(",") if p])
    out = args.out or os.path.join(ROOT, "build", "checks", "lobby-check")
    os.makedirs(out, exist_ok=True)
    if not args.no_go_build:
        build_server()
    index_port, lobby_port = free_udp_port(), free_udp_port()
    while lobby_port == index_port:
        lobby_port = free_udp_port()
    if args.features:
        # The bot member's port shows in the logs: the same on both sides.
        peer_port = free_udp_port()
        while peer_port in (index_port, lobby_port):
            peer_port = free_udp_port()
        args.server_option += ["-peer", f"127.0.0.1:{peer_port}"]
    print(f"check_lobby: server ports index {index_port}, lobby {lobby_port}; output {out}", flush=True)

    modes = [args.only] if args.only else ["original", "ours"]
    results = {}
    problems = []
    # One lock for both sides, so that no other run comes in between.
    with game_lock.held("check_lobby"):
        for mode in modes:
            results[mode] = run_mode(mode, args, out, index_port, lobby_port)
    for mode in modes:
        problems += check_expected(mode, results[mode], args)
        problems += check_dll_log(mode, out, args)
        problems += check_files(mode, results[mode], args)

    if len(modes) == 2:
        for role in ("index", "lobby", "peer", "ftp", "dumps", "chatlog", "files", "registry"):
            a, b = results["original"][role], results["ours"][role]
            if args.portable and role == "ftp":
                a, b = files_only(a), files_only(b)
            if args.portable and role == "dumps":
                a = [line for line in a if not line.startswith(("ftp-redirect", "registry-guard"))]
                a, b = [last_answer(line) for line in a], [last_answer(line) for line in b]
            if role == "lobby":
                a, b = [without_build(line) for line in a], [without_build(line) for line in b]
            if a == b:
                print(f"check_lobby: {role}: identical ({len(a)} lines)")
            else:
                problems.append(f"{role}: the server logs differ")
                print(f"check_lobby: {role}: DIFFERENT")
                for line in difflib.unified_diff(a, b, "original", "ours", lineterm="", n=2):
                    print("  " + line)
    if len(modes) == 2 and not problems and not args.no_record and not args.script:
        record_calls(out, args)
    if len(modes) == 2 and not problems and args.coverage_log:
        logs = os.path.join(ROOT, "build", "coverage-logs")
        os.makedirs(logs, exist_ok=True)
        target = os.path.join(logs, args.coverage_log.replace(":", "_") + ".log")
        shutil.copyfile(os.path.join(out, "s3re-ours.log"), target)
        print(f"check_lobby: our s3re.log copied to {target} (source {args.coverage_log}, ticks 0)")
    for p in problems:
        print("check_lobby: " + p)
    print("check_lobby: " + ("PASS" if not problems else "FAIL"))
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
