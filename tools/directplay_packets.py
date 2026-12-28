#!/usr/bin/env python3
"""Shows a recording of Windows' DirectPlay (tools/capture_packets.py) as messages, read by our own code
(src/s3re/host/directplay_messages.cpp; the program is src/platform/directplay_packets.cpp).

  python tools/directplay_packets.py RECORDING.pcap [--program-dir FOLDER] [--connections]
  python tools/directplay_packets.py RECORDING.pcap --write FILE.txt   the packets alone, as text
  python tools/directplay_packets.py FILE.txt                          such a file read again

--connections also shows when TCP connections open and end. Exit code 0: every packet is read, and written
again byte by byte.
"""

from __future__ import annotations

import argparse
import os
import struct
import subprocess
import sys

import capture_packets
from check_directplay_messages import DEFAULT_FOLDER, WINDOWS

SYN, FIN, RESET, ACK = 2, 1, 4, 16


class Stream:
    """One direction of a TCP connection: the bytes in their order, cut into DirectPlay's packets."""

    def __init__(self):
        self.next = None
        self.waiting: dict[int, bytes] = {}
        self.bytes = b""

    def add(self, sequence: int, data: bytes) -> list[bytes]:
        if self.next is None:
            self.next = sequence
        self.waiting[sequence] = max(self.waiting.get(sequence, b""), data, key=len)
        while self.next in self.waiting:
            part = self.waiting.pop(self.next)
            self.next = (self.next + len(part)) & 0xFFFFFFFF
            self.bytes += part
            if not part:
                break
        packets = []
        while len(self.bytes) >= 4:
            size = struct.unpack("<I", self.bytes[:4])[0] & 0xFFFFF
            if size < 20 or len(self.bytes) < size:
                break
            packets.append(self.bytes[:size])
            self.bytes = self.bytes[size:]
        return packets


def lines_of(packets, connections: bool = False) -> tuple[list[str], list[str]]:
    """(the packets as lines for the program, what else happened as comment lines), both in order."""
    lines, streams, seen = [], {}, set()
    start = packets[0].when if packets else 0
    for packet in packets:
        if not packet.wanted():
            continue
        way = f"{packet.source}:{packet.source_port} -> {packet.target}:{packet.target_port}"
        label = f"{packet.when - start:9.3f} {'TCP' if packet.protocol == capture_packets.TCP else 'UDP'} {way}"
        if packet.protocol == capture_packets.UDP:
            lines.append(f"{label}\tdatagram\t{packet.data.hex()}")
            continue
        if packet.flags & SYN:
            streams[way] = Stream()
            streams[way].next = (packet.sequence + 1) & 0xFFFFFFFF
        for bit, name in ((SYN, "opens" if not packet.flags & ACK else "accepts"), (FIN, "ends"), (RESET, "breaks off")):
            if connections and packet.flags & bit and (way, name, packet.sequence) not in seen:
                seen.add((way, name, packet.sequence))
                lines.append(f"# {label} {name}")
        if packet.data:
            stream = streams.setdefault(way, Stream())
            if stream.next is not None and (stream.next - packet.sequence) & 0xFFFFFFFF in range(1, 1 << 20):
                continue  # sent again
            for whole in stream.add(packet.sequence, packet.data):
                lines.append(f"{label}\tstream\t{whole.hex()}")
    left = [f"{way}: {len(stream.bytes)} bytes at the end are no whole packet" for way, stream in streams.items() if stream.bytes]
    return lines, left


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file")
    parser.add_argument("--program-dir", default=DEFAULT_FOLDER)
    parser.add_argument("--connections", action="store_true")
    parser.add_argument("--write", metavar="FILE")
    args = parser.parse_args()
    left: list[str] = []
    if args.file.endswith(".pcap"):
        lines, left = lines_of(capture_packets.read_file(args.file), args.connections)
    else:
        with open(args.file, encoding="ascii") as file:
            lines = file.read().splitlines()
    if args.write:
        with open(args.write, "w", encoding="ascii", newline="\n") as file:
            file.write("\n".join(lines) + "\n")
        print(f"{len(lines)} lines in {args.write}")
        return 0
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", "directplay-packets.txt")
    with open(path, "w", encoding="ascii", newline="\n") as file:
        file.write("\n".join(line for line in lines if not line.startswith("#")) + "\n")
    program = os.path.join(args.program_dir, "portable_directplay_packets" + (".exe" if WINDOWS else ""))
    run = subprocess.run([program, path], capture_output=True, text=True, errors="replace")
    shown = iter(run.stdout.splitlines())
    if args.connections:  # the comments between the program's lines (players have lines of their own)
        for line in lines:
            if line.startswith("#"):
                print(line[2:])
                continue
            text = next(shown, "")
            while text.startswith("      "):
                print(text)
                text = next(shown, "")
            print(text)
    for text in shown:
        print(text)
    for text in left:
        print(text)
    return run.returncode or (1 if left else 0)


if __name__ == "__main__":
    sys.exit(main())
