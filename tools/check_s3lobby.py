"""One real client on our server for real players (tools/lobby_server/cmd/s3lobby): it logs on with its
password, goes to the first channel and writes a line; a simulated player there (cmd/partner) must
read it, and answers (that the client shows the answer is not checked). Opens the game's window once, for about two minutes.

Usage: python tools/check_s3lobby.py [--build Release] [--original] [--seconds N]
"""

import argparse
import os
import shutil
import subprocess
import sys

import build_dirs
import game_lock
import s3lobby

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LINE = "hello from the real client"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--original", action="store_true")
    parser.add_argument("--seconds", type=int, default=100)
    args = parser.parse_args()
    folder = build_dirs.bin_dir(args.build)
    out = os.path.join(ROOT, "build", "s3lobby-check")
    partner_exe = os.path.join(s3lobby.SOURCE, "bin", "partner.exe")
    s3lobby.build("./cmd/partner", partner_exe)
    with game_lock.held("check_s3lobby"):
        server = s3lobby.Server(out, players=["Anna", "Partner"])
        partner = subprocess.Popen([partner_exe, "-index", server.index, "-password", s3lobby.PASSWORD,
                                    "-seconds", str(args.seconds)], stdout=subprocess.PIPE, text=True)
        try:
            subprocess.run([os.path.join(folder, "s3re_launcher.exe")] + (["--original"] if args.original else []) + [
                "--windowed", "--lobby-server", server.index, "--lobby-logon", "Anna", "--lobby-password",
                s3lobby.PASSWORD, "--lobby-chat", LINE, "--exit-after-seconds", str(args.seconds)])
            said = partner.communicate(timeout=30)[0]
        finally:
            if partner.poll() is None:
                partner.terminate()
            numbers = server.stop()
    print(said)
    print(f"check_s3lobby: {numbers}")
    log = os.path.join(out, "s3re.log")
    shutil.copy2(os.path.join(folder, "s3re.log"), log)
    ok = partner.returncode == 0 and LINE in said
    print(f"check_s3lobby: {'PASS' if ok else 'FAIL'} (the client's log: {log})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
