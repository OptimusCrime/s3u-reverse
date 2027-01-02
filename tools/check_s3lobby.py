"""One real client on our server for real players (tools/lobby_server/cmd/s3lobby): it logs on with its
password, goes to the first channel and writes a line; a simulated player there (cmd/partner) must
read it, and answers (that the client shows the answer is not checked). About two minutes.

Checked too, in a tap between the client and the server: the password and the line can't be read there.
With --wrong-key the address has another key's fingerprint: then the client must not get in, and its log says why.
With --without-key it has none: the client gets in, and its log must say that the server was not checked.

On Windows it opens the game's window (with the game lock), on Linux one on a screen of its own
(`wsl_checks.sh NAME s3lobby`; `python tools/s3lobby.py` on Windows first).

Usage: python tools/check_s3lobby.py [--portable PROGRAM] [--wrong-key | --without-key] [--seconds N]
"""

import argparse
import os
import subprocess
import sys

import check_multiplayer
import game_lock
import s3lobby
import virtual_screen

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LINE = "hello from the real client"
OTHER_KEY = "4oym-iquy-7qob-jgx3-6tej-s35z-eqt2-4qpe-msnz-gtfe-swmr-w6cs-xbkq"  # (nobody's: the SHA-256 of nothing)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--portable", default=os.path.join(ROOT, "build", "portable", "bin", "s3re.exe"))
    parser.add_argument("--wrong-key", action="store_true")
    parser.add_argument("--without-key", action="store_true")
    parser.add_argument("--seconds", type=int, default=100)
    args = parser.parse_args()
    # (On Linux next to the program, as the other checks: several may run at once.)
    out = os.path.join(ROOT, "build", "s3lobby-check") if s3lobby.WINDOWS else os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(args.portable))), "s3lobby-check")
    s3lobby.build("partner")
    with game_lock.held("check_s3lobby"), virtual_screen.shown():
        server = s3lobby.Server(out, players=["Anna", "Partner"])
        address = server.index_key
        if args.wrong_key:
            address = address.split("#")[0] + "#" + OTHER_KEY
        elif args.without_key:
            address = address.split("#")[0]
        partner = subprocess.Popen([s3lobby.exe_of("partner"), "-index", server.index, "-key", server.key, "-password",
                                    s3lobby.PASSWORD, "-seconds", str(args.seconds)], stdout=subprocess.PIPE, text=True)
        folder = os.path.join(out, "game")
        try:
            check_multiplayer.provide_portable(args.portable, folder)
            code = subprocess.run([*check_multiplayer.launcher(folder, args.portable), "--windowed", "--stay-active",
                                   "--lobby-server", address, "--lobby-logon", "Anna", "--lobby-password",
                                   s3lobby.PASSWORD, "--lobby-chat", LINE, "--exit-after-seconds",
                                   str(args.seconds)]).returncode
            said = partner.communicate(timeout=60)[0]
        finally:
            if partner.poll() is None:
                partner.terminate()
            numbers = server.stop()
    print(said)
    print(f"check_s3lobby: {numbers}")
    log = os.path.join(folder, "s3re.log")
    with open(log, encoding="utf-8", errors="replace") as f:
        lines = [line.strip() for line in f if "] lobby:" in line]
    print("\n".join(lines))
    text = "\n".join(lines)
    problems = server.readable([s3lobby.PASSWORD, LINE, "Anna"], [] if args.wrong_key else ["index", "lobby"])
    if code != 0:
        problems.append(f"the program ended with {code}")
    wanted = ("is refused: its key is not the one" if args.wrong_key else "NOT CHECKED" if args.without_key
              else "its key is the one in the address")
    if wanted not in text:
        problems.append(f"the client's log doesn't say {wanted!r}")
    if not args.without_key and "NOT CHECKED" in text:
        problems.append("the client's log says that the server was not checked")
    if args.wrong_key and "connected to" in text:
        problems.append("the client has connected all the same")
    if (partner.returncode == 0 and LINE in said) == args.wrong_key:
        problems.append("the partner has read the line" if args.wrong_key else "the partner has not read the line")
    for problem in problems:
        print(f"check_s3lobby: ERROR: {problem}")
    print(f"check_s3lobby: {'FAIL' if problems else 'PASS'} (the client's log: {log})")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
