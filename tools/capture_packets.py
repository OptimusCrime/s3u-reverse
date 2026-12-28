#!/usr/bin/env python3
"""Records the packets DirectPlay sends, for docs/original_network_plan.md ("The captures").

  python tools/capture_packets.py OUT.pcap [--address 127.0.0.1] [--seconds 600] [--stop-file FILE]
  python tools/capture_packets.py OUT.pcap -- COMMAND ...    while the command runs, and 2 seconds more
  python tools/capture_packets.py --self-test
  python tools/capture_packets.py --show FILE.pcap           one line per packet

Needs an administrator's prompt on Windows, and nothing to install: a raw socket gives every IP packet of
one address (127.0.0.1: what programs on this computer send each other; for a network card its
own address). Kept are TCP and UDP packets with a port of DirectPlay's on either side: 47624 and 2300 to 2400.
The file can be opened in Wireshark. It holds the players' and maybe the computer's names and addresses: it
stays in build/, never committed.
"""

from __future__ import annotations

import argparse
import os
import socket
import struct
import subprocess
import sys
import threading
import time

ANY_IP_PACKET = 101  # the pcap file's "link type": packets begin with the IP header
TCP, UDP = 6, 17


def is_directplay(port: int) -> bool:
    return port == 47624 or 2300 <= port <= 2400


class Packet:
    """One IPv4 packet with its TCP or UDP part taken apart; `protocol` 0 when it is neither."""

    def __init__(self, raw: bytes, when: float = 0.0):
        self.raw, self.when, self.protocol = raw, when, 0
        if len(raw) < 20 or raw[0] >> 4 != 4 or raw[9] not in (TCP, UDP):
            return
        head = (raw[0] & 15) * 4
        # Windows leaves the length 0 when the network card is to split a large packet.
        total = struct.unpack(">H", raw[2:4])[0] or len(raw)
        part = raw[head:total]
        if len(part) < (20 if raw[9] == TCP else 8):
            return
        self.protocol = raw[9]
        self.source, self.target = socket.inet_ntoa(raw[12:16]), socket.inet_ntoa(raw[16:20])
        self.source_port, self.target_port = struct.unpack(">HH", part[:4])
        if self.protocol == TCP:
            self.sequence = struct.unpack(">I", part[4:8])[0]
            self.flags = part[13]
            self.data = part[(part[12] >> 4) * 4:]
        else:
            self.flags, self.sequence, self.data = 0, 0, part[8:]

    def wanted(self) -> bool:
        return self.protocol != 0 and (is_directplay(self.source_port) or is_directplay(self.target_port))


def write_header(file) -> None:
    file.write(struct.pack("<IHHiIII", 0xA1B2C3D4, 2, 4, 0, 0, 65535, ANY_IP_PACKET))


def write_packet(file, packet: Packet) -> None:
    seconds = int(packet.when)
    file.write(struct.pack("<IIII", seconds, int((packet.when - seconds) * 1e6), len(packet.raw), len(packet.raw)))
    file.write(packet.raw)


def read_file(path: str) -> list[Packet]:
    with open(path, "rb") as file:
        data = file.read()
    if data[:4] != struct.pack("<I", 0xA1B2C3D4):
        sys.exit(f"{path}: not a pcap file of this tool")
    packets, at = [], 24
    while at + 16 <= len(data):
        seconds, micro, size, _ = struct.unpack("<IIII", data[at:at + 16])
        packets.append(Packet(data[at + 16:at + 16 + size], seconds + micro / 1e6))
        at += 16 + size
    return packets


class Capture(threading.Thread):
    """Writes every wanted packet of `address` until stop()."""

    def __init__(self, address: str, path: str, wanted=Packet.wanted):
        super().__init__(daemon=True)
        self.count, self.lost, self.wanted = 0, 0, wanted
        self.ended = threading.Event()
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_RAW, socket.IPPROTO_IP)
        self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 32 << 20)
        self.socket.bind((address, 0))
        self.socket.settimeout(0.2)
        self.socket.ioctl(socket.SIO_RCVALL, socket.RCVALL_ON)
        self.file = open(path, "wb")
        write_header(self.file)
        self.start()

    def run(self) -> None:
        while not self.ended.is_set():
            try:
                raw = self.socket.recv(65535)
            except socket.timeout:
                continue
            except OSError:
                self.lost += 1
                continue
            packet = Packet(raw, time.time())
            if self.wanted(packet):
                write_packet(self.file, packet)
                self.count += 1

    def stop(self) -> None:
        self.ended.set()
        self.join()
        self.socket.ioctl(socket.SIO_RCVALL, socket.RCVALL_OFF)
        self.socket.close()
        self.file.close()


def describe(packet: Packet) -> str:
    kind = "TCP" if packet.protocol == TCP else "UDP"
    flags = "".join(letter for bit, letter in ((2, "S"), (1, "F"), (4, "R")) if packet.flags & bit)
    return (f"{packet.when % 100000:12.4f} {kind} {packet.source}:{packet.source_port} -> "
            f"{packet.target}:{packet.target_port} {flags:2} {len(packet.data):5} {packet.data[:48].hex()}")


def self_test() -> int:
    """Known TCP and UDP bytes sent on this computer must all be in the file, each once."""
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", "capture-test.pcap")
    server = socket.create_server(("127.0.0.1", 0))
    port = server.getsockname()[1]
    receiver = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    receiver.bind(("127.0.0.1", 0))
    udp_port = receiver.getsockname()[1]
    capture = Capture("127.0.0.1", path, lambda p: p.protocol and p.target_port in (port, udp_port))
    client = socket.create_connection(("127.0.0.1", port))
    accepted, _ = server.accept()
    sent, datagrams = b"", []
    for number in range(500):
        block = os.urandom(1 + number * 7 % 3000)
        client.sendall(block)
        accepted.recv(65536)
        sent += block
        datagrams.append(struct.pack("<I", number) + os.urandom(number % 1400))
        receiver.sendto(datagrams[-1], ("127.0.0.1", udp_port))
        receiver.recv(65536)
    client.close()
    time.sleep(1)
    capture.stop()
    packets = read_file(path)
    os.remove(path)
    stream = b"".join({p.sequence: p.data for p in packets if p.protocol == TCP and p.data}.values())
    got = [p.data for p in packets if p.protocol == UDP]
    print(f"TCP: {len(stream)} of {len(sent)} bytes, {'the same' if stream == sent else 'DIFFERENT'}")
    print(f"UDP: {len(got)} of {len(datagrams)} packets, {'the same' if got == datagrams else 'DIFFERENT'}")
    return 0 if stream == sent and got == datagrams else 1


def main() -> int:
    arguments = sys.argv[1:]
    command: list[str] = []
    if "--" in arguments:
        cut = arguments.index("--")
        arguments, command = arguments[:cut], arguments[cut + 1:]
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file", nargs="?")
    parser.add_argument("--address", default="127.0.0.1")
    parser.add_argument("--seconds", type=float, default=600)
    parser.add_argument("--stop-file", help="ends as soon as this file exists")
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--show", action="store_true")
    options = parser.parse_args(arguments)
    if options.self_test:
        return self_test()
    if not options.file:
        parser.error("which file?")
    if options.show:
        for packet in read_file(options.file):
            print(describe(packet))
        return 0
    os.makedirs(os.path.dirname(os.path.abspath(options.file)), exist_ok=True)
    capture = Capture(options.address, options.file)
    result = 0
    try:
        if command:
            result = subprocess.run([os.path.abspath(command[0]) if os.path.exists(command[0]) else command[0], *command[1:]]).returncode
            time.sleep(2)
        else:
            end = time.time() + options.seconds
            while time.time() < end and not (options.stop_file and os.path.exists(options.stop_file)):
                time.sleep(0.2)
    except KeyboardInterrupt:
        pass
    capture.stop()
    print(f"{capture.count} packets in {options.file}, {capture.lost} receive errors")
    return result


if __name__ == "__main__":
    sys.exit(main())
