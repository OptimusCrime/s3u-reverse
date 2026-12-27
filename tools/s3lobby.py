"""Runs our server for real players (tools/lobby_server/cmd/s3lobby) on this computer, for the checks.

Everything is on 127.0.0.1, with free ports and its files in a folder of the check. The accounts are
made anew each time, with a password of its own that is used nowhere else.

In WSL, which has no Go, it is the program `python tools/s3lobby.py` makes for Linux on Windows.
"""

import json
import os
import shutil
import socket
import subprocess
import sys
import time
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "tools", "lobby_server")
WINDOWS = sys.platform == "win32"
LINUX_EXE = os.path.join(SOURCE, "bin", "s3lobby-linux")
EXE = os.path.join(SOURCE, "bin", "s3lobby.exe") if WINDOWS else LINUX_EXE
PASSWORD = "checkpass"


def go():
    """The Go compiler: on PATH, or where the user's installation puts it."""
    found = shutil.which("go")
    return found or os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "go", "bin", "go.exe")


def build(package="./cmd/s3lobby", exe=EXE, **settings):
    if not WINDOWS and not shutil.which("go"):
        if not os.path.exists(exe):
            raise RuntimeError("no Go here: run `python tools/s3lobby.py` on Windows first")
        return
    subprocess.run([go(), "build", "-o", exe, package], cwd=SOURCE, check=True, env={**os.environ, **settings})


def free_port(kind):
    with socket.socket(socket.AF_INET, kind) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Server:
    """Started when made; the attributes index, lobby, relay and status are its addresses."""

    def __init__(self, folder, lobby=True, players=(), relay_port=None):
        build()
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)
        udp, tcp = socket.SOCK_DGRAM, socket.SOCK_STREAM
        self.index = f"127.0.0.1:{free_port(udp)}" if lobby else ""
        self.lobby = f"127.0.0.1:{free_port(udp)}" if lobby else ""
        self.relay = f"127.0.0.1:{relay_port or free_port(tcp)}"
        self.status = f"127.0.0.1:{free_port(tcp)}"
        self.config = os.path.join(folder, "s3lobby.json")
        with open(self.config, "w", encoding="utf-8") as f:
            json.dump({"index": self.index, "lobby": self.lobby, "relay": self.relay, "status": self.status,
                       "stop_seconds": 1, "log_level": "debug"}, f)
        for name in players if lobby else ():
            subprocess.run([EXE, "-config", self.config, "account", "add", name], input=PASSWORD + "\n",
                           text=True, check=True, stderr=subprocess.DEVNULL)
        self.log = os.path.join(folder, "s3lobby.log")
        self.output = open(self.log, "w", encoding="utf-8")
        self.process = subprocess.Popen([EXE, "-config", self.config], stdout=self.output)
        for _ in range(50):
            try:
                self.stats()
                return
            except OSError:
                time.sleep(0.1)
        self.process.terminate()
        raise RuntimeError(f"s3lobby did not start, see {self.log}")

    def stats(self):
        with urllib.request.urlopen(f"http://{self.status}/stats", timeout=5) as reply:
            return json.load(reply)

    def stop(self):
        """Ends it; returns its last numbers."""
        numbers = self.stats()
        self.process.terminate()
        self.process.wait(timeout=10)
        self.output.close()
        return json.dumps(numbers)


if __name__ == "__main__":
    build(exe=LINUX_EXE, GOOS="linux", GOARCH="amd64", CGO_ENABLED="0")
