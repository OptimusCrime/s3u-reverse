#!/usr/bin/env python3
"""Compare two savegames chunk by chunk (decoded), masking the bytes the game never writes.

Usage: python tools/savegame_diff.py A.sav B.sav [--keep-guid] [--max-lines N]

The container (re/file_formats.md "Container"): +0 checksum over the dwords
from offset 8, +4 file type, then chunks (key = sub << 16 | type, size
including the 8-byte header, data XORed with a rolling key). Both files'
checksums are checked; the chunk lists (keys, sizes, order) must be equal,
and the decoded chunk bytes too, except for these masks (offsets from the
chunk start, header included; re/file_formats.md "Verified savegame
writer"):

  chunk 0     +0x1c..+0x1f the save time (time()); the bytes after the map
              name's zero (+0x20..+0x11f): heap leftovers
  chunk 1     +0x22..+0x23 (after the RNG state); +0x30 g_lastDrawnTick
              (0x7dfd4c: the tick of the last PrepareDrawData fill, which runs
              when the draw thread asks: timing, like world +0x2d301 that the
              determinism trace skips); each player-info record
              (20 x 0x134 from +0x38): the name's bytes (+8, 0x100) after its
              zero
  chunk 0x14  byte +0xb of each saved player record (20 x 0x18 from +0xc)
              and every record past the count (+8): stack bytes in the
              original's GameSettings::SaveSetup, 0 in ours
  chunk 3/row bit 0x80 of each tile's byte +9 (draw_flags: "redraw this
              tile", set by the simulation and the UI and cleared by drawing,
              so timing; the determinism trace skips it too)
  chunk 0x1a  +0x22..+0x23 (stack bytes); with a new game (not --keep-guid)
              also the game GUID +0xc..+0x1b, made by CoCreateGuid at
              NewGame, different in every run

Exit code 0 if the files are equal outside the masks.
"""

import argparse
import struct
import sys

SAVEGAME_TYPE = 11
TILE_ROW_CHUNK = 3
TILE_BYTES = 24
TILE_DRAW_FLAGS = 9
TILE_REDRAW_BIT = 0x80


def checksum(data):
    c = 0
    for (w,) in struct.iter_unpack("<I", data[8:8 + (len(data) - 8) // 4 * 4]):
        c = (((c << 1) & 0xFFFFFFFF) ^ w) | (c >> 31)
    return c


def decode(raw, key):
    """The chunk's data bytes decoded (GetChunk 0x4a60f0)."""
    k = key & 0xFF
    out = bytearray(len(raw))
    for i, b in enumerate(raw):
        p = b ^ k
        out[i] = p
        k = ((k << 1) ^ p) & 0xFF
    return bytes(out)


def chunks(data):
    """[(key, offset, size)] of a container."""
    result = []
    pos = 8
    while pos + 8 <= len(data):
        key, size = struct.unpack_from("<II", data, pos)
        if size < 8:
            break
        result.append((key, pos, size))
        pos += size
    return result


def _after_zero(chunk, start, length):
    """Offsets after the first zero of the text at start..start+length."""
    text = chunk[start:start + length]
    zero = text.find(b"\0")
    return set(range(start + zero + 1, start + length)) if zero >= 0 else set()


def masked_offsets(key, a, b, keep_guid):
    """Offsets of chunk `key` (decoded, header included) not to compare."""
    kind = key & 0xFFFF
    mask = set()
    if kind == 0:
        mask |= set(range(0x1C, 0x20))
        mask |= _after_zero(a, 0x20, 0x100) | _after_zero(b, 0x20, 0x100)
    elif kind == 1:
        mask |= {0x22, 0x23} | set(range(0x30, 0x34))
        for i in range(20):
            name = 0x38 + i * 0x134 + 8
            mask |= _after_zero(a, name, 0x100) | _after_zero(b, name, 0x100)
    elif kind == 0x14:
        count = struct.unpack_from("<I", a, 8)[0] if len(a) >= 12 else 0
        for i in range(20):
            record = 0xC + i * 0x18
            if i >= count:
                mask |= set(range(record, record + 0x18))
            else:
                mask.add(record + 0xB)
    elif kind == 0x1A:
        mask |= {0x22, 0x23}
        if not keep_guid:
            mask |= set(range(0xC, 0x1C))
    return mask


def compare(path_a, path_b, keep_guid=False, max_lines=40):
    """(ok, report lines, number of masked bytes that differed)."""
    a = open(path_a, "rb").read()
    b = open(path_b, "rb").read()
    lines = []
    ok = True
    for name, data in ((path_a, a), (path_b, b)):
        stored, kind = struct.unpack_from("<II", data, 0)
        if stored != checksum(data):
            lines.append(f"{name}: bad checksum {stored:08x} (computed {checksum(data):08x})")
            ok = False
        if kind != SAVEGAME_TYPE:
            lines.append(f"{name}: file type {kind}, not {SAVEGAME_TYPE}")
            ok = False
    ca, cb = chunks(a), chunks(b)
    if [(k, s) for k, _, s in ca] != [(k, s) for k, _, s in cb]:
        lines.append(f"chunk lists differ: {len(ca)} vs {len(cb)} chunks")
        for i, (x, y) in enumerate(zip(ca, cb)):
            if (x[0], x[2]) != (y[0], y[2]):
                lines.append(f"  first at chunk {i}: key {x[0]:#x} size {x[2]} vs key {y[0]:#x} size {y[2]}")
                break
        return False, lines, 0
    masked_diffs = 0
    shown = 0
    for (key, pa, size), (_, pb, _) in zip(ca, cb):
        raw_a, raw_b = a[pa:pa + size], b[pb:pb + size]
        if raw_a == raw_b:
            continue
        da = raw_a[:8] + decode(raw_a[8:], key)
        db = raw_b[:8] + decode(raw_b[8:], key)
        if key & 0xFFFF == TILE_ROW_CHUNK:
            da, db = bytearray(da), bytearray(db)
            for i in range(8 + TILE_DRAW_FLAGS, size, TILE_BYTES):
                da[i] &= ~TILE_REDRAW_BIT & 0xFF
                db[i] &= ~TILE_REDRAW_BIT & 0xFF
        mask = masked_offsets(key, da, db, keep_guid)
        diffs = [i for i in range(size) if da[i] != db[i]]
        masked_diffs += sum(1 for i in diffs if i in mask)
        real = [i for i in diffs if i not in mask]
        if real:
            ok = False
            if shown < max_lines:
                runs = []
                for i in real:
                    if runs and i == runs[-1][1] + 1:
                        runs[-1][1] = i
                    else:
                        runs.append([i, i])
                text = ", ".join(f"+{s:#x}" + (f"..+{e:#x}" if e != s else "") for s, e in runs[:12])
                lines.append(f"chunk type {key & 0xFFFF:#x} sub {key >> 16} (size {size}): "
                             f"{len(real)} bytes differ: {text}{' ...' if len(runs) > 12 else ''}")
                shown += 1
    lines.append(f"{len(ca)} chunks, {len(a)} bytes; {masked_diffs} masked bytes differed")
    return ok, lines, masked_diffs


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("a")
    parser.add_argument("b")
    parser.add_argument("--keep-guid", action="store_true",
                        help="compare the game GUID too (both files from one loaded savegame)")
    parser.add_argument("--max-lines", type=int, default=40)
    args = parser.parse_args()
    ok, lines, _ = compare(args.a, args.b, args.keep_guid, args.max_lines)
    print("\n".join(lines))
    print("IDENTICAL (outside the masks)" if ok else "DIFFERENT")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
