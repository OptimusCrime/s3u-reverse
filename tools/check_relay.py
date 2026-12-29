"""Our network layer through the relay against direct connections: the in-process test
OwnDirectPlay_ThroughRelay (host/direct_play_tests.cpp), with an s3lobby on this computer
(docs/network_layer.md, "The relay"). No game window.

Usage: python tools/check_relay.py [--build x86/Release]
"""

import argparse
import os
import subprocess
import sys

import build_dirs
import s3lobby

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", default="x64/Release")
    args = parser.parse_args()
    launcher = os.path.join(build_dirs.bin_dir(args.build), "s3re_launcher.exe")
    server = s3lobby.Server(os.path.join(ROOT, "build", "relay-check"), lobby=False)
    try:
        code = subprocess.run([launcher, "--test", "OwnDirectPlay_ThroughRelay"],
                              env={**os.environ, "S3RE_NETWORK_RELAY": server.relay}).returncode
    finally:
        numbers = server.stop()
    print(f"check_relay: s3lobby: {numbers}")
    print(f"check_relay: {'PASS' if code == 0 else 'FAIL'}")
    return code


if __name__ == "__main__":
    sys.exit(main())
