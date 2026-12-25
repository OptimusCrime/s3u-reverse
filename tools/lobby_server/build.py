#!/usr/bin/env python3
"""Builds s3lobby, the server for real players, for Windows, Linux and macOS: one program each,
no other file needed. Usage: python tools/lobby_server/build.py [--out DIR]

Default folder: tools/lobby_server/bin/release/ (gitignored)."""

import argparse
import hashlib
import os
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
TARGETS = [("windows", "amd64"), ("linux", "amd64"), ("linux", "arm64"), ("darwin", "amd64"), ("darwin", "arm64")]


def go():
    """The Go compiler: on PATH, or where the user's installation puts it."""
    return shutil.which("go") or os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "go", "bin", "go.exe")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", default=os.path.join(HERE, "bin", "release"))
    args = parser.parse_args()
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    version = subprocess.run(["git", "describe", "--always", "--dirty"], cwd=HERE, capture_output=True, text=True,
                             check=True).stdout.strip()
    for system, machine in TARGETS:
        name = f"s3lobby-{system}-{machine}" + (".exe" if system == "windows" else "")
        path = os.path.join(out, name)
        # -trimpath: no folder names of this computer in the program.
        subprocess.run([go(), "build", "-trimpath", "-ldflags", f"-s -w -X main.version={version}", "-o", path,
                        "./cmd/s3lobby"], cwd=HERE, check=True,
                       env={**os.environ, "GOOS": system, "GOARCH": machine, "CGO_ENABLED": "0"})
        with open(path, "rb") as f:
            digest = hashlib.sha256(f.read()).hexdigest()
        print(f"{digest}  {name}  ({os.path.getsize(path) / 1e6:.1f} MB)")


if __name__ == "__main__":
    main()
