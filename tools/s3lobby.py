"""Runs our server for real players (tools/lobby_server/cmd/s3lobby) on this computer, for the checks.

Everything is on 127.0.0.1, with free ports and its files in a folder of the check. The accounts are
made anew each time, with a password of its own that is used nowhere else.

Everything between the programs and the server goes through a tap, which keeps what somebody on the way
would have: 127.0.0.2 in place of 127.0.0.1, the same ports (wire-*.bin in the folder, `readable`).

In WSL, which has no Go, it is the program `python tools/s3lobby.py` makes for Linux on Windows.
"""

import json
import os
import shutil
import socket
import subprocess
import sys
import threading
import time
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "tools", "lobby_server")
WINDOWS = sys.platform == "win32"

def exe_of(name, windows=WINDOWS):
    return os.path.join(SOURCE, "bin", f"{name}.exe" if windows else f"{name}-linux")


EXE = exe_of("s3lobby")
PASSWORD = "checkpass"


def go():
    """The Go compiler: on PATH, or where the user's installation puts it."""
    found = shutil.which("go")
    return found or os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "go", "bin", "go.exe")


def build(name="s3lobby", windows=WINDOWS, **settings):
    exe = exe_of(name, windows)
    if not WINDOWS and not shutil.which("go"):
        if not os.path.exists(exe):
            raise RuntimeError("no Go here: run `python tools/s3lobby.py` on Windows first")
        return
    subprocess.run([go(), "build", "-o", exe, f"./cmd/{name}"], cwd=SOURCE, check=True, env={**os.environ, **settings})


def free_port(kind):
    with socket.socket(socket.AF_INET, kind) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Tap:
    """Listens at 127.0.0.2, passes everything on to the same port of 127.0.0.1 and writes it down."""

    def __init__(self, port, file):
        self.port, self.file = port, file
        self.record, self.lock = open(file, "wb"), threading.Lock()
        self.socket = socket.create_server(("127.0.0.2", port), backlog=50)
        threading.Thread(target=self.accept, daemon=True).start()

    def accept(self):
        while True:
            try:
                client = self.socket.accept()[0]
            except OSError:  # closed
                return
            try:
                server = socket.create_connection(("127.0.0.1", self.port), timeout=5)
            except OSError:
                client.close()
                continue
            server.settimeout(None)
            for s in (client, server):
                s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            kept = (bytearray(), bytearray())
            for source, target, heard in ((client, server, kept[0]), (server, client, kept[1])):
                threading.Thread(target=self.forward, args=(source, target, heard), daemon=True).start()

    def forward(self, source, target, heard):
        try:
            while part := source.recv(65536):
                heard += part
                target.sendall(part)
            target.shutdown(socket.SHUT_WR)
        except OSError:  # one of them was cut off: the other one is too
            for s in (source, target):
                try:
                    s.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass
        with self.lock:  # (one direction of one connection in one piece)
            self.record.write(heard)

    def stop(self):
        self.socket.close()
        time.sleep(0.5)
        with self.lock:
            self.record.close()


class Server:
    """Started when made; the attributes index, lobby, relay and status are its addresses. index_key and relay_key
    have the fingerprint of the server's key behind the address, as the players enter it."""

    def __init__(self, folder, lobby=True, players=(), relay_port=None):
        build()
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)
        tcp = socket.SOCK_STREAM
        ports = {name: free_port(tcp) for name in (("index", "lobby") if lobby else ())}
        ports["relay"] = relay_port or free_port(tcp)
        listen = {name: f"127.0.0.1:{port}" for name, port in ports.items()}
        self.index, self.lobby, self.relay = (listen.get(name, "") for name in ("index", "lobby", "relay"))
        self.status = f"127.0.0.1:{free_port(tcp)}"
        self.config = os.path.join(folder, "s3lobby.json")
        with open(self.config, "w", encoding="utf-8") as f:
            json.dump({"index": self.index, "lobby": self.lobby, "relay": self.relay, "status": self.status,
                       "public_address": "127.0.0.2", "stop_seconds": 1, "log_level": "debug"}, f)
        self.key = subprocess.run([EXE, "-config", self.config, "fingerprint"], capture_output=True, text=True,
                                  check=True).stdout.strip().lstrip("#")
        self.index_key, self.relay_key = (
            f"{address.replace('127.0.0.1', '127.0.0.2')}#{self.key}" for address in (self.index, self.relay))
        self.folder = folder
        for name in players if lobby else ():
            subprocess.run([EXE, "-config", self.config, "account", "add", name], input=PASSWORD + "\n",
                           text=True, check=True, stderr=subprocess.DEVNULL)
        self.log = os.path.join(folder, "s3lobby.log")
        self.output = open(self.log, "w", encoding="utf-8")
        self.process = subprocess.Popen([EXE, "-config", self.config], stdout=self.output)
        for _ in range(50):
            try:
                self.stats()
                self.taps = {name: Tap(port, os.path.join(folder, f"wire-{name}.bin")) for name, port in ports.items()}
                return
            except OSError:
                time.sleep(0.1)
        self.process.terminate()
        raise RuntimeError(f"s3lobby did not start, see {self.log}")

    def stats(self):
        with urllib.request.urlopen(f"http://{self.status}/stats", timeout=5) as reply:
            return json.load(reply)

    def readable(self, secrets, used):
        """After stop: what is wrong with what went over the wire, as lines. `used`: the taps that must have heard
        something."""
        problems = []
        for name, tap in self.taps.items():
            with open(tap.file, "rb") as f:
                wire = f.read()
            problems += [f"{name}: {secret!r} went over the wire" for secret in secrets if secret.encode() in wire]
            if name in used and len(wire) < 1000:
                problems.append(f"{name}: only {len(wire)} bytes went over the wire")
            print(f"s3lobby: {name}: {len(wire)} bytes went over the wire")
        return problems

    def stop(self):
        """Ends it; returns its last numbers."""
        numbers = self.stats()
        for tap in self.taps.values():
            tap.stop()
        self.process.terminate()
        self.process.wait(timeout=10)
        self.output.close()
        return json.dumps(numbers)


if __name__ == "__main__":
    for program in ("s3lobby", "partner"):
        build(program, windows=False, GOOS="linux", GOARCH="amd64", CGO_ENABLED="0")
