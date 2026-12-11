#!/usr/bin/env python3
"""Makes the test banners the FTP role serves (testdata/ftp/banners/).

Usage: python tools/lobby_server/testdata/make_banners.py [--check]

Our own pictures, drawn here (no game assets): PNG files that together run
as much of the game's PNG reader as possible (PaintLib + libpng 1.0.2 +
zlib 1.1.3, re/picture_code.md): every colour type and several bit depths,
Adam7 interlacing, tRNS for palette, grey and RGB, all five row filters,
every ancillary chunk libpng 1.0.2 reads (gAMA, cHRM, sRGB, bKGD, hIST,
sBIT, pHYs, oFFs, pCAL, tIME, tEXt, zTXt) plus an unknown ancillary chunk
and one with a wrong CRC, the image data split over many IDAT chunks
(also empty ones), and zlib streams that mix stored, fixed-Huffman and
dynamic-Huffman deflate blocks (separate compressor segments joined at
full flushes). Some files are broken on purpose (a critical chunk with a
wrong CRC, an unknown critical chunk, a file cut short, not a PNG at all):
the decoder's errors (CTextException) end in CLobbyDialog::LoadBanner's
catch. The output is deterministic; --check verifies the committed files
are what this script makes.

The game decodes the banner into 32 bits per pixel (CPNGDecoder::DoDecode
0x5a4680) and copies it into a 16-bit surface (660x100: the 468x60
pictures leave a part of it as it was; one is larger and gets clipped).
The order of BANNERS is the order tools/check_lobby.py --all-banners
shows them in (one server page visit each, in one run).
"""

import argparse
import math
import os
import struct
import sys
import zlib

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ftp", "banners")
WIDTH, HEIGHT = 468, 60  # the classic banner size; the surface is larger

ADAM7 = [(0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)]


def chunk(kind, data, good_crc=True):
    crc = zlib.crc32(kind + data) & 0xFFFFFFFF
    if not good_crc:
        crc ^= 0x5A5A5A5A
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", crc)


def pack_row(samples, depth):
    """Samples (ints) to bytes at the bit depth (MSB first, 16 big endian)."""
    if depth == 16:
        return b"".join(struct.pack(">H", s) for s in samples)
    if depth == 8:
        return bytes(samples)
    per = 8 // depth
    out = bytearray()
    for i in range(0, len(samples), per):
        b = 0
        group = samples[i:i + per]
        for j, s in enumerate(group):
            b |= s << (8 - depth * (j + 1))
        out.append(b)
    return bytes(out)


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def filter_rows(rows, bpp, first_filter):
    """Each row with a filter byte; the filter types cycle 0..4."""
    out = bytearray()
    prev = bytes(len(rows[0])) if rows else b""
    for y, row in enumerate(rows):
        ftype = (first_filter + y) % 5
        line = bytearray([ftype])
        for i, x in enumerate(row):
            a = row[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            pred = (0, a, b, (a + b) // 2, paeth(a, b, c))[ftype]
            line.append((x - pred) & 0xFF)
        out += line
        prev = row
    return bytes(out)


def image_data(pixels, width, height, depth, channels, interlace):
    """The filtered scanlines (all Adam7 passes when interlaced)."""
    bpp = max(1, depth * channels // 8)

    def row_bytes(xs, y):
        samples = []
        for x in xs:
            samples.extend(pixels(x, y))
        return pack_row(samples, depth)

    if not interlace:
        rows = [row_bytes(range(width), y) for y in range(height)]
        return filter_rows(rows, bpp, 0)
    out = b""
    for n, (x0, y0, dx, dy) in enumerate(ADAM7):
        xs = list(range(x0, width, dx))
        ys = list(range(y0, height, dy))
        if not xs or not ys:
            continue
        out += filter_rows([row_bytes(xs, y) for y in ys], bpp, n)
    return out


def mixed_zlib(raw, plan):
    """A zlib stream whose deflate blocks change kind: `plan` is a list of
    (fraction, level, strategy, memLevel); the segments are joined at full
    flushes (byte aligned, no references across them)."""
    out = bytearray(b"\x78\x9c")  # deflate, 32K window
    pos = 0
    total = len(raw)
    for i, (fraction, level, strategy, mem) in enumerate(plan):
        end = total if i == len(plan) - 1 else min(total, pos + int(total * fraction))
        c = zlib.compressobj(level, zlib.DEFLATED, -15, mem, strategy)
        part = c.compress(raw[pos:end])
        part += c.flush(zlib.Z_FINISH if i == len(plan) - 1 else zlib.Z_FULL_FLUSH)
        out += part
        pos = end
    out += struct.pack(">I", zlib.adler32(raw) & 0xFFFFFFFF)
    assert zlib.decompress(bytes(out)) == raw
    return bytes(out)


ALL_KINDS = [
    (0.10, 0, zlib.Z_DEFAULT_STRATEGY, 8),   # stored blocks
    (0.20, 6, zlib.Z_FIXED, 8),              # fixed Huffman
    (0.20, 9, zlib.Z_DEFAULT_STRATEGY, 9),   # dynamic Huffman, long matches
    (0.15, 6, zlib.Z_HUFFMAN_ONLY, 8),       # dynamic, literals only
    (0.15, 6, zlib.Z_RLE, 8),                # distance-1 matches
    (0.20, 1, zlib.Z_DEFAULT_STRATEGY, 1),   # small blocks (memLevel 1)
]


def idat_chunks(stream, sizes):
    """The stream cut into IDAT chunks of the given sizes (cycled; 0 gives an
    empty IDAT)."""
    out = b""
    pos = 0
    i = 0
    while pos < len(stream):
        n = sizes[i % len(sizes)]
        out += chunk(b"IDAT", stream[pos:pos + n])
        pos += n
        i += 1
    return out


def text(keyword, value):
    return keyword + b"\0" + value


def ztext(keyword, value):
    return keyword + b"\0\0" + zlib.compress(value, 9)


def ihdr(width, height, depth, colour, interlace):
    return chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, depth, colour, 0, 0, interlace))


# --- the pictures ---------------------------------------------------------

def wave(x, y, k=1.0):
    return 0.5 + 0.5 * math.sin(x / (17.0 * k) + y / (5.0 * k)) * math.cos(y / (11.0 * k) - x / (41.0 * k))


def stripes(x, y):
    """Bands and a checker area: long runs (matches) next to busy pixels."""
    if x < 120:
        return (x // 12 + y // 6) % 2
    if x < 300:
        return int(wave(x, y) * 3.999) % 4
    return ((x * 7) ^ (y * 13)) % 3


def banner_palette():
    """Palette, 4 bits, Adam7, tRNS, every ancillary chunk."""
    palette = []
    for i in range(16):
        palette += [(i * 53) % 256, (i * 97 + 40) % 256, 255 - i * 15]
    trns = bytes([255, 0, 128, 64] + [255] * 8)  # shorter than the palette
    pixels = lambda x, y: [(stripes(x, y) * 4 + (x + y) // 40) % 16]
    raw = image_data(pixels, WIDTH, HEIGHT, 4, 1, 1)
    out = b"\x89PNG\r\n\x1a\n" + ihdr(WIDTH, HEIGHT, 4, 3, 1)
    out += chunk(b"gAMA", struct.pack(">I", 100000))  # not sRGB's: libpng warns and keeps sRGB
    out += chunk(b"cHRM", struct.pack(">8I", 31270, 32900, 64000, 33000, 30000, 60000, 15000, 6000))
    out += chunk(b"sRGB", bytes([0]))
    out += chunk(b"sBIT", bytes([5, 6, 5]))
    out += chunk(b"tEXt", text(b"Title", b"s3re test banner: palette"))
    out += chunk(b"teSt", b"an unknown ancillary chunk")
    out += chunk(b"PLTE", bytes(palette))
    out += chunk(b"tRNS", trns)
    out += chunk(b"bKGD", struct.pack(">B", 3))
    out += chunk(b"hIST", b"".join(struct.pack(">H", i * 100) for i in range(16)))
    out += chunk(b"pHYs", struct.pack(">IIB", 2835, 2835, 1))
    out += chunk(b"oFFs", struct.pack(">iiB", 12, -34, 0))
    out += chunk(b"pCAL", b"Temperature\0" + struct.pack(">iiBB", 0, 255, 0, 2) + b"K\0" + b"1.0\0" + b"273.15")
    out += chunk(b"tIME", struct.pack(">HBBBBB", 2026, 12, 11, 13, 37, 0))
    out += chunk(b"zTXt", ztext(b"Comment", b"compressed text " * 20))
    out += chunk(b"tEXt", text(b"Author", b"s3re"), good_crc=False)  # ancillary: skipped with a warning
    out += idat_chunks(mixed_zlib(raw, ALL_KINDS), [97, 0, 1, 400, 33])
    out += chunk(b"tEXt", text(b"Software", b"make_banners.py"))
    out += chunk(b"IEND", b"")
    return out


def banner_gray_alpha16():
    """Grey + alpha, 16 bits, Adam7."""
    def pixels(x, y):
        g = int(wave(x, y, 1.7) * 65535)
        a = 65535 if x < 200 else (x * 140 + y * 900) % 65536
        return [g, a]
    raw = image_data(pixels, WIDTH, HEIGHT, 16, 2, 1)
    out = b"\x89PNG\r\n\x1a\n" + ihdr(WIDTH, HEIGHT, 16, 4, 1)
    out += chunk(b"gAMA", struct.pack(">I", 45455))
    out += chunk(b"sBIT", bytes([12, 9]))
    out += chunk(b"bKGD", struct.pack(">H", 40000))
    out += chunk(b"pHYs", struct.pack(">IIB", 72, 72, 0))
    out += idat_chunks(mixed_zlib(raw, ALL_KINDS[1:]), [8192, 1000])
    out += chunk(b"tIME", struct.pack(">HBBBBB", 2000, 3, 31, 14, 9, 52))
    out += chunk(b"IEND", b"")
    return out


def banner_rgb16():
    """RGB, 16 bits, tRNS (a colour), not interlaced; a zTXt after the image."""
    def pixels(x, y):
        if (x // 30 + y // 15) % 2 == 0:
            return [0x1234, 0x5678, 0x9ABC]  # the tRNS colour: transparent
        return [int(wave(x, y) * 65535), (x * 140) % 65536, (y * 1100) % 65536]
    raw = image_data(pixels, WIDTH, HEIGHT, 16, 3, 0)
    out = b"\x89PNG\r\n\x1a\n" + ihdr(WIDTH, HEIGHT, 16, 2, 0)
    out += chunk(b"cHRM", struct.pack(">8I", 31270, 32900, 64000, 33000, 30000, 60000, 15000, 6000))
    out += chunk(b"sBIT", bytes([16, 16, 16]))
    out += chunk(b"tRNS", struct.pack(">HHH", 0x1234, 0x5678, 0x9ABC))
    out += chunk(b"bKGD", struct.pack(">HHH", 1, 2, 3))
    out += idat_chunks(mixed_zlib(raw, ALL_KINDS[2:]), [65536])
    out += chunk(b"zTXt", ztext(b"Description", b"after the image data"))
    out += chunk(b"IEND", b"")
    return out


def banner_gray2():
    """Grey, 2 bits, tRNS (a grey level), Adam7, larger than the surface."""
    w, h = 720, 140
    pixels = lambda x, y: [stripes(x % 468, y % 60) if (x // 64 + y // 32) % 3 else 3]
    raw = image_data(pixels, w, h, 2, 1, 1)
    out = b"\x89PNG\r\n\x1a\n" + ihdr(w, h, 2, 0, 1)
    out += chunk(b"sRGB", bytes([1]))
    out += chunk(b"tRNS", struct.pack(">H", 2))
    out += chunk(b"bKGD", struct.pack(">H", 1))
    out += idat_chunks(mixed_zlib(raw, ALL_KINDS), [512])
    out += chunk(b"IEND", b"")
    return out


def plain(colour, depth, interlace, pixels, extra=b"", plan=None, palette=None, trns=None, size=(WIDTH, HEIGHT)):
    """A picture with only the chunks given (before the image data)."""
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]
    raw = image_data(pixels, size[0], size[1], depth, channels, interlace)
    out = b"\x89PNG\r\n\x1a\n" + ihdr(size[0], size[1], depth, colour, interlace) + extra
    if palette is not None:
        out += chunk(b"PLTE", bytes(palette))
    if trns is not None:
        out += chunk(b"tRNS", trns)
    out += idat_chunks(mixed_zlib(raw, plan or ALL_KINDS[1:3]), [4096])
    return out + chunk(b"IEND", b"")


def level(x, y, top):
    return min(top, int(wave(x, y, 1.3) * (top + 1)))


def rainbow(n):
    return [c for i in range(n) for c in ((i * 255) // max(1, n - 1), (i * 77) % 256, 255 - (i * 255) // max(1, n - 1))]


def banner_rgba8():
    return plain(6, 8, 0, lambda x, y: [level(x, y, 255), (x * 3) % 256, (y * 9) % 256, 255 if x % 50 < 40 else x % 256],
                 plan=ALL_KINDS)


def banner_rgb8_adam7():
    return plain(2, 8, 1, lambda x, y: [(x + y) % 256, level(x, y, 255), (x * y) % 256])


def banner_grey8_trns():
    return plain(0, 8, 0, lambda x, y: [level(x, y, 255) if (x // 20) % 3 else 128], trns=struct.pack(">H", 128))


def banner_grey16():
    """Grey, 16 bits, no tRNS: NOT served. libpng 1.0.2's png_read_start_row
    0x5b01c0 sizes the row buffer for 32 bits per pixel (filler on grey,
    then gray_to_rgb without tRNS or alpha keeps anything above 16), but
    png_do_gray_to_rgb makes 48: a heap overflow of 2 bytes per pixel. The
    original crashed in png_do_gray_to_rgb (0x5a7823, 2026-12-11); with
    ours (the same code) the display mode changed and the menus stopped."""
    return plain(0, 16, 0, lambda x, y: [level(x, y, 65535)], extra=chunk(b"sBIT", bytes([11])))


def banner_grey16_trns():
    """Grey, 16 bits, with tRNS: the expand makes the buffer 64 bits."""
    return plain(0, 16, 0, lambda x, y: [level(x, y, 65535)], extra=chunk(b"sBIT", bytes([11])),
                 trns=struct.pack(">H", 0))


def banner_grey_alpha8_adam7():
    return plain(4, 8, 1, lambda x, y: [level(x, y, 255), (x * 5) % 256])


def banner_rgba16_adam7():
    return plain(6, 16, 1, lambda x, y: [level(x, y, 65535), (x * 140) % 65536, (y * 1000) % 65536, 65535 - x * 100])


def banner_grey1_adam7():
    return plain(0, 1, 1, lambda x, y: [stripes(x, y) % 2], trns=struct.pack(">H", 1))


def banner_grey4():
    return plain(0, 4, 0, lambda x, y: [level(x, y, 15)])


def banner_palette1():
    return plain(3, 1, 0, lambda x, y: [stripes(x, y) % 2], palette=rainbow(2))


def banner_palette2_adam7():
    return plain(3, 2, 1, lambda x, y: [stripes(x, y)], palette=rainbow(4), trns=bytes([0, 128]))


def banner_palette8():
    return plain(3, 8, 0, lambda x, y: [level(x, y, 199)], palette=rainbow(200), trns=bytes(range(0, 250, 5)))


def broken(data, kind):
    """A good file made bad: kind "crc" spoils the IHDR CRC (critical: an
    error), "critical" adds an unknown critical chunk, "short" cuts the file
    inside its image data."""
    if kind == "crc":
        return data[:29] + bytes([data[29] ^ 0xFF]) + data[30:]
    if kind == "critical":
        return data[:33] + chunk(b"TEST", b"an unknown critical chunk") + data[33:]
    return data[:len(data) // 2]


# In the order the banner script shows them (one server page visit each).
BANNERS = {
    "palette4-adam7.png": banner_palette,
    "grey-alpha16-adam7.png": banner_gray_alpha16,
    "rgb16-trns.png": banner_rgb16,
    "grey2-trns-adam7.png": banner_gray2,
    "rgba8.png": banner_rgba8,
    "rgb8-adam7.png": banner_rgb8_adam7,
    "grey8-trns.png": banner_grey8_trns,
    "grey16-trns.png": banner_grey16_trns,
    "grey-alpha8-adam7.png": banner_grey_alpha8_adam7,
    "rgba16-adam7.png": banner_rgba16_adam7,
    "grey1-trns-adam7.png": banner_grey1_adam7,
    "grey4.png": banner_grey4,
    "palette1.png": banner_palette1,
    "palette2-trns-adam7.png": banner_palette2_adam7,
    "palette8-trns.png": banner_palette8,
    "broken-ihdr-crc.png": lambda: broken(banner_grey4(), "crc"),
    "broken-critical-chunk.png": lambda: broken(banner_grey4(), "critical"),
    "broken-short.png": lambda: broken(banner_rgba8(), "short"),
    "broken-not-png.png": lambda: b"This is not a PNG file.\n" * 4,
}
# Pictures that break the original game: made for reference, never served
# by the checks (--all-banners).
CRASHES = {
    "crash-grey16.png": banner_grey16,
}
PICTURES = {**BANNERS, **{f"../../crashes/{name}": make for name, make in CRASHES.items()}}


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="only compare with the files on disk")
    args = parser.parse_args()
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(os.path.join(OUT, "..", "..", "crashes"), exist_ok=True)
    bad = 0
    for name, make in PICTURES.items():
        data = make()
        path = os.path.normpath(os.path.join(OUT, name))
        if args.check:
            same = os.path.exists(path) and open(path, "rb").read() == data
            print(f"{name}: {'ok' if same else 'DIFFERENT'}")
            bad += not same
            continue
        with open(path, "wb") as f:
            f.write(data)
        print(f"{name}: {len(data)} bytes")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
