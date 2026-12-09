"""A tiny UDP logger: prints every datagram it receives, in hex, with the
sender's address. Test equipment for the lobby work before the real server
(tools/lobby_server/, Go) exists: point the game at it with
`s3re_launcher --lobby-server 127.0.0.1:3344 --lobby-logon NAME ...` and see
what the client sends (re/lobby_protocol.md; docs/tools/runtime_checks.md).

It never answers. It splits each datagram into the lobby messages it holds
(1-byte id, 1 byte 0, 2-byte little-endian size including the 4-byte header;
re/lobby_protocol.md 2.1) and names the ids it knows.

Usage:
    python tools/udp_log.py [--host 127.0.0.1] [--port 3344] [--out FILE]
                            [--count N] [--seconds S]

--out also appends each datagram to FILE as one line
"<seconds since start> <host:port> <hex>", the format of the fixtures in
tools/lobby_server/testdata/. --count / --seconds stop after N datagrams /
S seconds (default: run until Ctrl+C).

The logon message (id 14) carries the player's serial number; this logger
masks its payload (bytes 0x2a, '*'), so a log never shows one.
"""

import argparse
import socket
import sys
import time

MESSAGE_NAMES = {
    0: "AcknowledgeMessages",
    1: "MinMissingAcknowledge",
    2: "MessageId",
    3: "CloseConnection",
    5: "GetLobbyServerList",
    14: "Logon",
    17: "CheckFileVersion",
    254: "AdjustConnectionTimeout",
    255: "OpenConnection",
}

# Messages whose payload is never printed or written (the serial number).
MASKED_IDS = {14}


def split_messages(data):
    """Yields (id, payload bytes) for each message of a block; a malformed
    tail is yielded as (None, rest)."""
    pos = 0
    while pos < len(data):
        if len(data) - pos < 4:
            yield None, data[pos:]
            return
        size = data[pos + 2] | (data[pos + 3] << 8)
        if size < 4 or pos + size > len(data):
            yield None, data[pos:]
            return
        yield data[pos], data[pos + 4:pos + size]
        pos += size


def masked(data):
    """The datagram with the payload of masked messages replaced by '*'."""
    out = bytearray()
    pos = 0
    for message_id, payload in split_messages(data):
        if message_id is None:
            out += payload
            break
        header = data[pos:pos + 4]
        out += header
        out += b"*" * len(payload) if message_id in MASKED_IDS else payload
        pos += 4 + len(payload)
    return bytes(out)


def describe(data):
    lines = []
    for message_id, payload in split_messages(data):
        if message_id is None:
            lines.append(f"    (malformed rest, {len(payload)} bytes)")
            break
        name = MESSAGE_NAMES.get(message_id, "?")
        if message_id in MASKED_IDS:
            shown = f"({len(payload)} bytes, masked)"
        else:
            shown = payload.hex(" ")
            if len(payload) % 4 == 0 and 0 < len(payload) <= 16:
                dwords = [int.from_bytes(payload[i:i + 4], "little") for i in range(0, len(payload), 4)]
                shown += "  = " + ", ".join(str(d) for d in dwords)
        lines.append(f"    id {message_id:3d} {name:22s} {shown}")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=3344)
    parser.add_argument("--out", help="append datagrams to this file (fixture format)")
    parser.add_argument("--count", type=int, default=0, help="stop after N datagrams")
    parser.add_argument("--seconds", type=float, default=0, help="stop after S seconds")
    args = parser.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((args.host, args.port))
    sock.settimeout(0.5)
    print(f"udp_log: listening on {args.host}:{args.port}", flush=True)
    start = time.monotonic()
    received = 0
    out = open(args.out, "a", encoding="ascii", newline=chr(10)) if args.out else None
    try:
        while True:
            if args.seconds and time.monotonic() - start >= args.seconds:
                break
            try:
                data, (host, port) = sock.recvfrom(65536)
            except socket.timeout:
                continue
            except ConnectionResetError:
                continue  # Windows reports an ICMP "port unreachable" this way
            received += 1
            elapsed = time.monotonic() - start
            safe = masked(data)
            print(f"[{elapsed:8.3f}] {host}:{port} -> {len(data)} bytes: {safe.hex(' ')}", flush=True)
            print(describe(data), flush=True)
            if out:
                out.write(f"{elapsed:.3f} {host}:{port} {safe.hex()}\n")
                out.flush()
            if args.count and received >= args.count:
                break
    except KeyboardInterrupt:
        pass
    finally:
        if out:
            out.close()
        sock.close()
    print(f"udp_log: {received} datagrams", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
