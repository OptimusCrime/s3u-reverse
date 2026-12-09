"""Emulator specs, part `thirdparty`: specs of the replacements in
src/s3re/thirdparty/ (libpng 1.0.2, zlib 1.1.3, PaintLib).

Not a standalone module: specs/__init__.py executes every part, in
PARTS order, into one shared namespace (common first), so a part uses
the names of common.py and of its own earlier lines without imports.

Layout of a case: the png_struct at world offset 0 (TP_PNG), a png_info
at TP_INFO, buffers in the scratch slots. The callbacks a png_struct
holds (error_fn, warning_fn, read_data_fn) point at S3.EXE functions that
are probed as callees: PaintLib's own PNG error callback 0x5a4970, the
NoOp 0x59f200 (PaintLib's warning callback) and PaintLib's read callback
0x5a4610 (its effect fills the buffer). The C runtime's malloc, free,
calloc, fread and fprintf are probed; longjmp ends the run like a throw.
"""

TP_PNG = 0x0
TP_PNG_PTR = WORLD_BASE + TP_PNG
TP_INFO = 0x1000
TP_INFO_PTR = WORLD_BASE + TP_INFO
TP_BLOCKS = 0x300000          # where the probed malloc's blocks lie
TP_ERROR_CB = 0x005a4970      # PaintLib's PNG error callback (png_ptr, message)
TP_WARNING_CB = 0x0059f200    # the NoOp PaintLib installs as warning callback
TP_READ_CB = 0x005a4610       # PaintLib's PNG read callback (png_ptr, data, length)


def tp_c_string(machine, address: int, limit: int = 256) -> bytes:
    """The bytes of a C string up to its terminator (a stack buffer's
    contents past it differ between the two functions)."""
    out = bytearray()
    for k in range(limit):
        byte = machine.guest_read(address + k, 1)[0]
        if byte == 0:
            break
        out.append(byte)
    return bytes(out)


def tp_fill_read(machine, ecx, args, h):
    """The read callback's effect: `length` bytes derived from h; a 4-byte
    read (a chunk's CRC) is, half the time, the current CRC (png->crc), so
    png_crc_error's match branch is reached."""
    data, length = args[1], args[2] & 0xFFFF
    if length == 4 and h & 1:
        crc = int.from_bytes(machine.guest_read(TP_PNG_PTR + 0x108, 4), "little")
        machine.guest_write(data, crc.to_bytes(4, "big"))
        return None
    stream = bytes(((h >> (8 * (k % 8))) + k * 37) & 0xFF for k in range(length))
    if length:
        machine.guest_write(data, stream)
    return None


def tp_fread(machine, ecx, args, h):
    """fread(buffer, 1, count, file): fills the buffer, returns count or, an
    eighth of the time, one less (a short read)."""
    buffer, count = args[0], args[2] & 0xFFFF
    if count:
        machine.guest_write(buffer, bytes((h + k) & 0xFF for k in range(count)))
    return count - 1 if h % 8 == 0 else count


def tp_malloc_result(h: int) -> int:
    """The probed malloc: null an eighth of the time, else a block in the world."""
    if h % 8 == 0:
        return 0
    return WORLD_BASE + TP_BLOCKS + (h >> 8) % 16 * 0x10000


TP_CALLEES = {
    TP_ERROR_CB: (2, "cdecl", "probe", None, lambda m, ecx, a: (a[0], tp_c_string(m, a[1]))),
    TP_WARNING_CB: (2, "cdecl", "probe", None, lambda m, ecx, a: (a[0], tp_c_string(m, a[1]))),
    TP_READ_CB: (3, "cdecl", "probe", tp_fill_read, lambda m, ecx, a: (a[0], a[2])),
    0x006214D6: (3, "cdecl", "probe", None, lambda m, ecx, a: (a[0], a[1], tp_c_string(m, a[2]))),  # fprintf
    0x00621FC0: (2, "cdecl", "throw"),                     # longjmp
    0x00621784: (1, "cdecl", tp_malloc_result),            # malloc
    0x00621B7E: (1, "cdecl", "probe"),                     # free
    0x00622199: (2, "cdecl", "probe"),                     # calloc
    0x0062166D: (4, "cdecl", "probe", tp_fread),           # fread
}

TP_FLAG_CHOICES = (0, 0x100, 0x200, 0x300, 0x400, 0x800, 0xC00, 0xF00)
TP_NAME_BYTES = (ord("I"), ord("H"), ord("D"), ord("R"), ord("z"), ord("a"), ord("Z"), ord("A"),
                 41, 40, 91, 96, 97, 90, 122, 123, 0, 0xFF, 0x80)


def tp_png_struct(rng, chunk_letter: bool = False) -> list:
    """Presets of the png_struct fields the functions read."""
    name = [rng.choice(TP_NAME_BYTES) if rng.random() < 0.6 else rng.getrandbits(8) for _ in range(4)]
    if chunk_letter:  # png_chunk_warning: see its spec
        name[rng.randrange(4)] = ord("a") + rng.randrange(26)
    return [
        (TP_PNG + 0x40, rng.choice((0, TP_ERROR_CB, TP_ERROR_CB)), 4),
        (TP_PNG + 0x44, rng.choice((0, TP_WARNING_CB)), 4),
        (TP_PNG + 0x4c, rng.choice((0, rng.getrandbits(32))), 4),
        (TP_PNG + 0x50, rng.choice((0, TP_READ_CB, TP_READ_CB, TP_READ_CB)), 4),
        (TP_PNG + 0x64, (rng.getrandbits(32) & ~0xF00) | rng.choice(TP_FLAG_CHOICES), 4),
        (TP_PNG + 0xa4, WORLD_BASE + SCRATCH + 4 * SCRATCH_SLOT_BYTES, 4),
        (TP_PNG + 0xa8, rng.choice((1, 4, 0x40, rng.randint(1, 0x300))), 4),
        (TP_PNG + 0x114, int.from_bytes(bytes(name), "little"), 4),
        (TP_PNG + 0x11b, rng.choice((0, rng.getrandbits(8))), 1),
        (TP_PNG + 0x11f, rng.choice((1, 2, 4, 7, 8, 16, rng.getrandbits(8))), 1),
    ]


def tp_png_presets(rng, pool, args):
    return tp_png_struct(rng)


def tp_letter_presets(rng, pool, args):
    return tp_png_struct(rng, chunk_letter=True)


def tp_signature_presets(rng, pool, args):
    """Half the time the PNG signature (or most of it) at the buffer."""
    if rng.random() < 0.5:
        sig = bytearray(b"\x89PNG\r\n\x1a\n")
        if rng.random() < 0.5:
            sig[rng.randrange(8)] ^= 1 << rng.randrange(8)
        return [(SCRATCH, int.from_bytes(bytes(sig), "little"), 8)]
    return []


def tp_info_presets(rng, pool, args):
    """The png_info: bit depth not 0 (the original divides by the bytes
    per pixel), small colour types, widths near the 2 GB row limit."""
    presets = tp_png_struct(rng)
    presets += [
        (TP_INFO + 0x18, rng.choice((1, 2, 4, 8, 16, rng.randint(1, 255))), 1),
        (TP_INFO + 0x19, rng.choice((0, 2, 3, 4, 6, rng.getrandbits(8))), 1),
        (TP_INFO + 0x08, rng.getrandbits(32) & ~8 | rng.choice((0, 8)), 4),
        (TP_INFO + 0x00, rng.choice((1, 100, 0x7FFFFFFF // 3, 0x7FFFFFFF // 8 + 1, 0x20000000,
                                     rng.getrandbits(32))), 4),
    ]
    return presets


def tp_pointer_or_null(slot: int, offset: int = 0):
    """A scratch pointer, null a quarter of the time."""
    return lambda rng, pool: 0 if rng.random() < 0.25 else WORLD_BASE + SCRATCH + slot * SCRATCH_SLOT_BYTES + offset


def tp_spec(name, address, args, presets=tp_png_presets, **kwargs):
    kwargs.setdefault("callees", TP_CALLEES)
    return Spec(name, address, "stdcall", args, presets=presets, **kwargs)


TP_PNG_ARG = one_of(TP_PNG_PTR)
TP_BUFFER = scratch(0)
TP_MESSAGE = scratch(2)

SPECS += [
    # -- zlib_checksums.cpp ------------------------------------------------
    tp_spec("zlib_crc32", 0x005aa130, [anything, one_of(0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH + 3),
                                       below(0x1800)], presets=None),
    # Up to 12000 bytes: two and more 5552-byte rounds.
    tp_spec("zlib_adler32", 0x005b13f0, [anything, one_of(0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH + 1),
                                         lambda rng, pool: rng.choice((rng.randrange(40), rng.randrange(12000),
                                                                       5552, 5551, 5553, 11104))],
            presets=None, max_cases=600),
    tp_spec("zlib_zcalloc", 0x005b1520, [anything, anything, anything], presets=None),
    tp_spec("zlib_zcfree", 0x005b1540, [anything, anything], presets=None, eax_mask=0),

    # -- png_error.cpp -------------------------------------------------------
    tp_spec("png_error", 0x005a9e20, [TP_PNG_ARG, TP_MESSAGE]),
    tp_spec("png_warning", 0x005a9e60, [TP_PNG_ARG, TP_MESSAGE], eax_mask=0),
    tp_spec("png_format_buffer", 0x005a9ef0, [TP_PNG_ARG, scratch(1), one_of(0, WORLD_BASE + SCRATCH + 2 * SCRATCH_SLOT_BYTES)],
            eax_mask=0),
    tp_spec("png_chunk_error", 0x005a9ea0, [TP_PNG_ARG, TP_MESSAGE]),
    # Chunk names with at least one letter: with four non-letters the
    # original's buffer overflows into its return address (known
    # difference, docs/todo/known-differences.md).
    tp_spec("png_chunk_warning", 0x005a9f80, [TP_PNG_ARG, TP_MESSAGE], presets=tp_letter_presets, eax_mask=0),
    tp_spec("png_set_error_fn", 0x005a9fe0, [TP_PNG_ARG, anything, anything, anything], eax_mask=0),

    # -- png_mem.cpp ---------------------------------------------------------
    tp_spec("png_create_struct", 0x005aa000, [one_of(0, 1, 2, 3, 0xFFFFFFFF, 1, 2)], presets=None),
    tp_spec("png_destroy_struct", 0x005aa050, [one_of(0, WORLD_BASE + SCRATCH)], presets=None, eax_mask=0),
    tp_spec("png_malloc", 0x005aa060, [one_of(0, TP_PNG_PTR, TP_PNG_PTR), one_of(0, 1, 0x20c, 0x8000)]),
    tp_spec("png_memcpy_check", 0x005aa0c0, [anything, scratch(0), scratch(1), below(0x400)], presets=None),
    tp_spec("png_memset_check", 0x005aa0f0, [anything, scratch(0), anything, below(0x400)], presets=None),
    tp_spec("png_zalloc", 0x005a4e30, [TP_PNG_ARG, one_of(1, 2, 3, 0x40), one_of(0, 1, 5, 0x100, 0x2000, 0x4001)],
            max_cases=400),
    tp_spec("png_zfree", 0x005a4ea0, [one_of(0, TP_PNG_PTR), one_of(0, WORLD_BASE + SCRATCH)], presets=None,
            eax_mask=0),
    tp_spec("png_create_info_struct", 0x005a4f30, [one_of(0, TP_PNG_PTR, TP_PNG_PTR)], presets=None),

    # -- png_core.cpp --------------------------------------------------------
    tp_spec("png_sig_cmp", 0x005a4de0, [one_of(WORLD_BASE + SCRATCH), below(10), below(11, 0.1)],
            presets=tp_signature_presets),
    tp_spec("png_reset_crc", 0x005a4ec0, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_calculate_crc", 0x005a4ee0, [TP_PNG_ARG, TP_BUFFER, below(0x200)], eax_mask=0),
    tp_spec("png_get_io_ptr", 0x005a5020, [TP_PNG_ARG]),
    tp_spec("png_read_data", 0x005a9ac0, [TP_PNG_ARG, TP_BUFFER, below(0x100)], eax_mask=0),
    tp_spec("png_set_read_fn", 0x005a9af0, [TP_PNG_ARG, anything, one_of(0, TP_READ_CB)], eax_mask=0),
    tp_spec("png_default_read_data", 0x005a9b50, [TP_PNG_ARG, TP_BUFFER, below(0x100)], eax_mask=0),
    tp_spec("png_get_uint_32", 0x005aa8d0, [scratch(0)], presets=None),
    tp_spec("png_crc_read", 0x005aa900, [TP_PNG_ARG, TP_BUFFER, below(0x100)], eax_mask=0),
    tp_spec("png_crc_error", 0x005aaa80, [TP_PNG_ARG]),
    # A chunk name with a letter: png_chunk_warning's overflow (see above).
    tp_spec("png_crc_finish", 0x005aa930, [TP_PNG_ARG, lambda rng, pool: rng.choice((0, 0, 1, 4, rng.randrange(0x900)))],
            presets=tp_letter_presets),
    tp_spec("png_set_bgr", 0x005a5dc0, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_set_strip_16", 0x005a61f0, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_set_expand", 0x005a6200, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_set_gray_to_rgb", 0x005a6210, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_set_packing", 0x005a5dd0, [TP_PNG_ARG], eax_mask=0),
    tp_spec("png_set_interlace_handling", 0x005a5df0, [TP_PNG_ARG]),
    tp_spec("png_set_filler", 0x005a5e20, [TP_PNG_ARG, anything, one_of(0, 1, 2, 0x101)], eax_mask=0),
    tp_spec("png_get_IHDR", 0x005a9990,
            [lambda rng, pool: 0 if rng.random() < 0.1 else TP_PNG_PTR,
             lambda rng, pool: 0 if rng.random() < 0.1 else TP_INFO_PTR,
             *(lambda rng, pool, k=k: 0 if rng.random() < 0.08 else WORLD_BASE + SCRATCH + 0x100 + 8 * k
               for k in range(4)),
             *(tp_pointer_or_null(0, 0x200 + 8 * k) for k in range(3))],
            presets=tp_info_presets),
    tp_spec("png_get_PLTE", 0x005a9a80,
            [lambda rng, pool: 0 if rng.random() < 0.1 else TP_PNG_PTR,
             lambda rng, pool: 0 if rng.random() < 0.1 else TP_INFO_PTR,
             tp_pointer_or_null(0, 0x100), scratch(1)],
            presets=tp_info_presets),
]


# -- png_rtran_rows.cpp ------------------------------------------------------
#
# The row_info at TP_ROW_INFO (mostly consistent colour type / depth /
# channels / rowbytes, sometimes anything), the row in the middle of a
# 0x6000-byte area (the expanding transforms walk backwards from up to
# 8 * width bytes past it, the inconsistent ones also before it).

TP_ROW_INFO = 0x2000
TP_ROW = SCRATCH + 0x8000
TP_ROW_PTR = WORLD_BASE + TP_ROW
TP_TABLES = SCRATCH + 0x10000      # palette / lookup tables
TP_TABLES_PTR = WORLD_BASE + TP_TABLES
TP_COLOUR = SCRATCH + 0x20000      # png_color_16 / png_color_8 arguments
TP_COLOUR_PTR = WORLD_BASE + TP_COLOUR
TP_CHANNELS = (1, 0, 3, 1, 2, 0, 4, 0)


def tp_row_info(rng, pool, args):
    colour_type = rng.choice((0, 2, 3, 4, 6)) if rng.random() < 0.9 else rng.randrange(8)
    depth = rng.choice((1, 2, 4, 8, 16)) if rng.random() < 0.9 else rng.randrange(18)
    channels = TP_CHANNELS[colour_type] or 1
    if rng.random() < 0.1:
        channels = rng.randint(1, 4)
    width = rng.choice((0, 1, 2, 3, 7, 8, 9)) if rng.random() < 0.3 else rng.randint(1, 120)
    pixel_depth = (channels * depth) & 0xFF
    rowbytes = (width * pixel_depth + 7) >> 3
    if rng.random() < 0.05:
        rowbytes = rng.randrange(0x400)
    presets = [(TP_ROW_INFO, width, 4), (TP_ROW_INFO + 4, rowbytes, 4), (TP_ROW_INFO + 8, colour_type, 1),
               (TP_ROW_INFO + 9, depth, 1), (TP_ROW_INFO + 10, channels, 1), (TP_ROW_INFO + 11, pixel_depth, 1)]
    if rng.random() < 0.5:
        # A transparent colour / significant bits that match pixels of the row.
        pixel = bytes(rng.getrandbits(8) for _ in range(6))
        for k in range(rng.randint(1, 4)):
            presets.append((TP_ROW + rng.randrange(0, 60) * 3, int.from_bytes(pixel, "little"), 6))
        if rng.random() < 0.5:  # 8-bit samples
            presets += [(TP_COLOUR + 2, pixel[0], 2), (TP_COLOUR + 4, pixel[1], 2), (TP_COLOUR + 6, pixel[2], 2)]
        else:  # 16-bit samples (big-endian in the row)
            presets += [(TP_COLOUR + 2 + 2 * k, (pixel[2 * k] << 8) | pixel[2 * k + 1], 2) for k in range(3)]
        presets.append((TP_COLOUR + 8, rng.choice((pixel[0], (pixel[0] << 8) | pixel[1])), 2))
        for k in range(3):
            presets.append((TP_ROW + rng.randrange(0, 60) * 6, int.from_bytes(pixel, "little"), 6))
    return presets


def tp_unshift_info(rng, pool, args):
    """Significant bits 1..depth (0 would shift 16-bit samples by 16, an
    undefined x86 shift count; libpng's sBIT handler never stores 0)."""
    presets = tp_row_info(rng, pool, args)
    depth = next(value for offset, value, size in presets if offset == TP_ROW_INFO + 9)
    bits = bytes(rng.randint(1, max(depth, 1) if rng.random() < 0.8 else 16) for _ in range(5))
    if depth == 16:
        bits = bytes(min(b, 16) or 1 for b in bits)
    return presets + [(TP_COLOUR, int.from_bytes(bits, "little"), 5)]


TP_ROW_INFO_ARG = one_of(WORLD_BASE + TP_ROW_INFO)
TP_ROW_ARG = one_of(TP_ROW_PTR)


def tp_row_spec(name, address, extra=(), presets=tp_row_info, **kwargs):
    return Spec(name, address, "stdcall", [TP_ROW_INFO_ARG, TP_ROW_ARG, *extra], presets=presets, eax_mask=0,
                max_cases=1000, **kwargs)


TP_FLAGS = one_of(0, 0x80, 0xFFFFFFFF, 0x7F)

SPECS += [
    tp_row_spec("png_do_invert", 0x005a5e60),
    tp_row_spec("png_do_swap", 0x005a5e90),
    tp_row_spec("png_do_packswap", 0x005a5ec0),
    tp_row_spec("png_do_strip_filler", 0x005a5f10, [TP_FLAGS]),
    tp_row_spec("png_do_bgr", 0x005a6120),
    tp_row_spec("png_do_unpack", 0x005a7030),
    tp_row_spec("png_do_unshift", 0x005a7160, [one_of(TP_COLOUR_PTR)], presets=tp_unshift_info),
    tp_row_spec("png_do_read_swap_alpha", 0x005a7340),
    tp_row_spec("png_do_read_invert_alpha", 0x005a7440),
    tp_row_spec("png_do_read_filler", 0x005a7550, [anything, TP_FLAGS]),
    tp_row_spec("png_do_gray_to_rgb", 0x005a77b0),
    tp_row_spec("png_do_expand_palette", 0x005a8cf0,
                [one_of(TP_TABLES_PTR), one_of(0, TP_TABLES_PTR + 0x300),
                 lambda rng, pool: rng.choice((0, 1, 16, 255, 256, 0xFFFFFFFF, rng.randrange(300)))]),
    tp_row_spec("png_do_expand", 0x005a8f20, [one_of(0, TP_COLOUR_PTR, TP_COLOUR_PTR)]),
    tp_row_spec("png_do_dither", 0x005a92b0, [one_of(0, TP_TABLES_PTR), one_of(0, TP_TABLES_PTR + 0x8000)]),
]


# -- png_set.cpp ---------------------------------------------------------------

def tp_png_or_null(rng, pool):
    return 0 if rng.random() < 0.1 else TP_PNG_PTR


def tp_info_or_null(rng, pool):
    return 0 if rng.random() < 0.1 else TP_INFO_PTR


def tp_double_half(rng, pool):
    """Half of a double argument: random bits, small integers' halves or 0."""
    return rng.choice((0, rng.getrandbits(32), 0x3FE00000, 0x40590000, 0xBFF00000, 0x7FF00000, 0x7FF80000))


def tp_ihdr_presets(rng, pool, args):
    return tp_png_struct(rng)


def tp_ihdr_depth(rng, pool):
    return rng.choice((1, 2, 4, 8, 16, rng.randint(1, 63), 0x101))


def tp_ihdr_width(rng, pool):
    return rng.choice((1, 100, 0x7FFFFFFF // 3, 0x7FFFFFFF // 3 + 1, 0x7FFFFFFF // 8, 0x7FFFFFFF // 8 + 1,
                       0x20000000, rng.getrandbits(32)))


def tp_double_high(rng, pool):
    """The high half of a double argument: like tp_double_half, but never a
    signalling NaN. The emulator's x87 (QEMU softfloat) keeps an SNaN
    signalling through fld/fstp, a real FPU quiets it (sets bit 22 of the
    float), as SSE does; the in-process test PngSetters_MatchOriginal
    compares SNaN arguments on the real CPU."""
    value = tp_double_half(rng, pool)
    if value & 0x7FF80000 == 0x7FF00000:
        value |= 0x00080000
    return value


TP_SET_HEAD = [tp_png_or_null, tp_info_or_null]

SPECS += [
    tp_spec("png_set_bKGD", 0x005b1550, [*TP_SET_HEAD, one_of(TP_COLOUR_PTR)], eax_mask=0),
    tp_spec("png_set_cHRM", 0x005b1590, [*TP_SET_HEAD, *([tp_double_half, tp_double_high] * 8)], eax_mask=0),
    tp_spec("png_set_gAMA", 0x005b1600, [*TP_SET_HEAD, tp_double_half, tp_double_high], eax_mask=0),
    tp_spec("png_set_hIST", 0x005b1630, [*TP_SET_HEAD, anything], eax_mask=0),
    # The colour types keep channels * depth away from 0 mod 256 (the
    # original divides by the bytes per pixel): depths below 64.
    tp_spec("png_set_IHDR", 0x005b1660,
            [*TP_SET_HEAD, tp_ihdr_width, anything, tp_ihdr_depth,
             lambda rng, pool: rng.choice((0, 2, 3, 4, 6, rng.getrandbits(8))), anything, anything, anything],
            presets=tp_ihdr_presets, eax_mask=0),
    tp_spec("png_set_oFFs", 0x005b1720, [*TP_SET_HEAD, anything, anything, anything], eax_mask=0),
    tp_spec("png_set_pHYs", 0x005b1890, [*TP_SET_HEAD, anything, anything, anything], eax_mask=0),
    tp_spec("png_set_PLTE", 0x005b18c0, [*TP_SET_HEAD, anything, anything], eax_mask=0),
    tp_spec("png_set_sBIT", 0x005b18f0, [*TP_SET_HEAD, one_of(TP_COLOUR_PTR)], eax_mask=0),
    tp_spec("png_set_sRGB_gAMA_and_cHRM", 0x005b1920, [*TP_SET_HEAD, anything], eax_mask=0),
    tp_spec("png_set_tIME", 0x005b1ab0, [*TP_SET_HEAD, one_of(TP_COLOUR_PTR)], eax_mask=0),
    tp_spec("png_set_tRNS", 0x005b1ae0, [*TP_SET_HEAD, one_of(0, TP_TABLES_PTR), one_of(0, 0, 1, 5, 0x10000),
                                         one_of(0, TP_COLOUR_PTR)], eax_mask=0),
]


# -- paintlib.cpp ----------------------------------------------------------------
#
# The object at world offset 0 (ECX = the world). Its vtable is the fake one
# (virtual calls recorded) where a function calls virtuals of its own object;
# constructors set the real vtables, so their nested virtual calls run the
# original PaintLib code in both. Pointers to free point into scratch (the
# fake heap records operator delete).

PL_VIRTUALS = {0x0c: 0, 0x10: 4, 0x14: 0, 0x18: 0}
PL_TRACE_FILE = 0x007E8BBC   # PaintLib's trace file name


def pl_trace_global(rng, pool, args):
    return [(PL_TRACE_FILE, rng.choice((0, WORLD_BASE + SCRATCH + 0x3000)), 4)]


def pl_bitmap(rng, pool, args, fake_vtable=True):
    """A CBmp / CAnyBmp: small sizes and depths (sometimes anything), the
    palette, bits and line array in scratch (or null)."""
    presets = [
        (0x04, rng.choice((rng.randint(0, 40), rng.getrandbits(32))), 4),
        (0x08, rng.choice((rng.randint(-2, 40), rng.randint(0, 3), rng.getrandbits(32) & 0x8000FFFF)), 4),
        (0x0c, rng.choice((1, 2, 4, 8, 15, 16, 24, 32, 0, rng.randint(0, 40), rng.getrandbits(16))), 2),
        (0x10, rng.choice((0, WORLD_BASE + SCRATCH, WORLD_BASE + SCRATCH)), 4),
        (0x14, rng.choice((0, WORLD_BASE + SCRATCH + 0x1000)), 4),
        (0x1c, rng.choice((0, WORLD_BASE + SCRATCH + 0x2000)), 4),
    ]
    if fake_vtable:
        presets.append((0x00, FAKE_VTABLE, 4))
    return presets


def pl_decoder(rng, pool, args):
    return [(0x10, rng.choice((0, 0, 8, 32, rng.getrandbits(32))), 4)]


def pl_source(rng, pool, args):
    return [(0x04, rng.choice((0, WORLD_BASE + SCRATCH + 0x1000)), 4),
            (0x0c, rng.choice((0, WORLD_BASE + SCRATCH + 0x2000)), 4)]


def pl_spec(name, address, args=(), presets=None, **kwargs):
    return Spec(name, address, "thiscall", list(args), presets=presets, **kwargs)


PL_DEPTH = lambda rng, pool: rng.choice((1, 2, 4, 8, 16, 24, 32, rng.randint(0, 40), rng.getrandbits(32)))
PL_SIZE = lambda rng, pool: rng.choice((0, 1, 2, 16, 33, rng.randint(-2, 64)))
PL_FLAGS = one_of(0, 1, 2, 3)

SPECS += [
    pl_spec("CPicDecoder_Construct", 0x005a4980),
    pl_spec("CPicDecoder_Destroy", 0x005a49d0, globals=pl_trace_global, eax_mask=0),
    pl_spec("CPicDecoder_DeletingDestructor", 0x005a4990, [PL_FLAGS], globals=pl_trace_global),
    pl_spec("CPicDecoder_CalcDestBPP", 0x005a4cc0,
            [lambda rng, pool: rng.choice((0, 1, 7, 8, 9, 16, 24, 32, 0xFFFFFFFF, rng.getrandbits(32)))],
            presets=pl_decoder),
    pl_spec("CBmp_Construct", 0x005a4ce0),
    pl_spec("CBmp_Destroy", 0x005a4d10, eax_mask=0),
    pl_spec("CBmp_DeletingDestructor", 0x005a4cf0, [PL_FLAGS]),
    pl_spec("CBmp_Create", 0x005a4d20, [PL_SIZE, PL_SIZE, PL_DEPTH, anything], presets=pl_bitmap,
            virtuals=PL_VIRTUALS),
    # The virtual initLineArray (fake) may change bpp: initLocals reads it again
    # (to depths below 16: 24 bits would fill 2^24 palette entries).
    pl_spec("CBmp_initLocals", 0x005a4d50, [PL_SIZE, PL_SIZE, PL_DEPTH, anything],
            presets=lambda rng, pool, args: [p for p in pl_bitmap(rng, pool, args) if p[0] != 0x10]
            + [(0x10, WORLD_BASE + SCRATCH, 4)],
            virtuals=PL_VIRTUALS,
            virtual_effects={0x18: lambda m, ecx, a, h: m.guest_write(WORLD_BASE + 0x0c, bytes([(h >> 1) & 0x0F, 0]))
                             if h & 1 else None},
            # 0x5a4d8a: bpp changed to 32 by initLineArray (2^24 palette entries,
            # too slow to emulate); the in-process test Paintlib_MatchOriginal
            # covers it (its fake initLineArray sets 32).
            exempt_blocks=(0x005a4d8a,), eax_mask=0, max_cases=500),
    pl_spec("CAnyBmp_Construct", 0x005a4350, max_cases=300),
    pl_spec("CAnyBmp_Destroy", 0x005a43e0, presets=pl_bitmap, eax_mask=0),
    pl_spec("CAnyBmp_DeletingDestructor", 0x005a43c0, [PL_FLAGS], presets=pl_bitmap),
    pl_spec("CAnyBmp_freeMembers", 0x005a4570, presets=pl_bitmap, eax_mask=0),
    pl_spec("CAnyBmp_GetMemUsed", 0x005a4460, presets=pl_bitmap),
    pl_spec("CAnyBmp_GetBytesPerLine", 0x005a44a0, presets=pl_bitmap),
    pl_spec("CAnyBmp_internalCreate", 0x005a44b0, [PL_SIZE, PL_SIZE, PL_DEPTH, anything],
            presets=pl_bitmap, virtuals=PL_VIRTUALS, eax_mask=0),
    pl_spec("CAnyBmp_initLineArray", 0x005a4520, presets=pl_bitmap, virtuals=PL_VIRTUALS),
    pl_spec("CTextException_Destroy", 0x005a4330,
            presets=lambda rng, pool, args: [(0x08, rng.choice((0, WORLD_BASE + SCRATCH)), 4)], eax_mask=0),
    # The copy constructor follows at 0x5a42c0 (not in the function lists):
    # coverage up to the padding.
    pl_spec("CTextException_DeletingDestructor", 0x005a4290, [PL_FLAGS],
            presets=lambda rng, pool, args: [(0x08, rng.choice((0, WORLD_BASE + SCRATCH)), 4)],
            cover_until=0x005a42bc),
    pl_spec("CDataSource_Construct", 0x005b03f0),
    pl_spec("CDataSource_Destroy", 0x005b0460, presets=pl_source, eax_mask=0),
    pl_spec("CDataSource_DeletingDestructor", 0x005b0410, [PL_FLAGS], presets=pl_source),
    # The name: a C string in scratch (random bytes up to a terminator).
    pl_spec("CDataSource_Attach", 0x005b04a0, [one_of(WORLD_BASE + SCRATCH + 0x4000), anything, anything],
            presets=lambda rng, pool, args: [(SCRATCH + 0x4000 + rng.randrange(40), 0, 1)]),
    pl_spec("CDataSource_Release", 0x005b0500, presets=pl_source),
]


# -- zlib_inflate_setup.cpp ---------------------------------------------------------
#
# A z_stream at ZL_STREAM whose zalloc / zfree are zlib's zcalloc / zcfree
# (run as they are) over the probed calloc (blocks in the world, null an
# eighth of the time) and free; an inflate state at ZL_STATE and a blocks
# state at ZL_BLOCKS whose check function is adler32 (run) or null.

ZL_STREAM = 0x3000
ZL_STREAM_PTR = WORLD_BASE + ZL_STREAM
ZL_STATE = 0x3100
ZL_BLOCKS = 0x3200
ZL_BLOCKS_PTR = WORLD_BASE + ZL_BLOCKS
ZL_ZCALLOC = 0x005b1520
ZL_ZCFREE = 0x005b1540
ZL_ADLER32 = 0x005b13f0
ZL_VERSION = 0x00733754   # "1.1.3" in S3.EXE

ZL_CALLEES = {
    0x00622199: (2, "cdecl", tp_malloc_result),   # calloc
    0x00621B7E: (1, "cdecl", "probe"),            # free
}


def zl_stream(rng, pool, args):
    return [
        (ZL_STREAM + 0x1c, rng.choice((0, WORLD_BASE + ZL_STATE, WORLD_BASE + ZL_STATE, WORLD_BASE + ZL_STATE)), 4),
        (ZL_STREAM + 0x20, rng.choice((ZL_ZCALLOC, ZL_ZCALLOC, 0)), 4),
        (ZL_STREAM + 0x24, rng.choice((ZL_ZCFREE, ZL_ZCFREE, 0)), 4),
        (ZL_STATE + 0x0c, rng.choice((0, 1, rng.getrandbits(32))), 4),
        (ZL_STATE + 0x14, rng.choice((0, ZL_BLOCKS_PTR, ZL_BLOCKS_PTR)), 4),
        (ZL_BLOCKS + 0x00, rng.choice((0, 1, 4, 5, 6, 7, 9)), 4),
        (ZL_BLOCKS + 0x04, WORLD_BASE + SCRATCH, 4),
        (ZL_BLOCKS + 0x0c, WORLD_BASE + SCRATCH + 0x100, 4),
        (ZL_BLOCKS + 0x38, rng.choice((0, ZL_ADLER32)), 4),
    ]


def zl_spec(name, address, args, presets=zl_stream, **kwargs):
    return Spec(name, address, "stdcall", args, presets=presets, callees=ZL_CALLEES, **kwargs)


ZL_STREAM_ARG = one_of(ZL_STREAM_PTR)
ZL_VERSION_ARG = lambda rng, pool: rng.choice((ZL_VERSION, ZL_VERSION, ZL_VERSION, 0, WORLD_BASE + SCRATCH))
ZL_SIZE_ARG = one_of(0x38, 0x38, 0x38, 0x34)

SPECS += [
    zl_spec("zlib_inflate_trees_fixed", 0x005b2a70,
            [scratch(0), scratch(1), scratch(2), scratch(3), ZL_STREAM_ARG], presets=None),
    zl_spec("zlib_inflate_codes_new", 0x005b1b50, [anything, anything, anything, anything, ZL_STREAM_ARG]),
    zl_spec("zlib_inflate_codes_free", 0x005b2340, [anything, ZL_STREAM_ARG], eax_mask=0),
    zl_spec("zlib_inflate_blocks_reset", 0x005b0520, [one_of(ZL_BLOCKS_PTR), ZL_STREAM_ARG, one_of(0, WORLD_BASE + SCRATCH + 0x200)],
            eax_mask=0),
    zl_spec("zlib_inflate_blocks_new", 0x005b05a0, [ZL_STREAM_ARG, one_of(0, ZL_ADLER32),
                                                     lambda rng, pool: rng.choice((1, 0x100, 0x8000, rng.randint(1, 0x8000)))],
            max_cases=600),
    zl_spec("zlib_inflate_blocks_free", 0x005b1360, [one_of(ZL_BLOCKS_PTR), ZL_STREAM_ARG]),
    # inflateReset with a blocks state (without one, both crash in blocks_reset).
    zl_spec("zlib_inflateReset", 0x005aa270, [one_of(0, ZL_STREAM_PTR, ZL_STREAM_PTR, ZL_STREAM_PTR)],
            presets=lambda rng, pool, args: zl_stream(rng, pool, args) + [(ZL_STATE + 0x14, ZL_BLOCKS_PTR, 4)]),
    zl_spec("zlib_inflateEnd", 0x005aa2c0, [one_of(0, ZL_STREAM_PTR, ZL_STREAM_PTR, ZL_STREAM_PTR)]),
    zl_spec("zlib_inflateInit2_", 0x005aa310,
            [one_of(0, ZL_STREAM_PTR, ZL_STREAM_PTR, ZL_STREAM_PTR, ZL_STREAM_PTR),
             lambda rng, pool: rng.choice((15, 15, -15, 8, 7, 16, -8, -16, 9, rng.randint(-20, 20))),
             ZL_VERSION_ARG, ZL_SIZE_ARG], max_cases=800,
            # 0x5aa451: the inlined inflateEnd's blocks_free after a bad
            # window size; dead, the state's blocks pointer was set to null
            # just before.
            exempt_blocks=(0x005aa451,)),
    zl_spec("zlib_inflateInit_", 0x005aa480, [one_of(0, ZL_STREAM_PTR, ZL_STREAM_PTR), ZL_VERSION_ARG, ZL_SIZE_ARG],
            max_cases=400),
]


# -- zlib_inflate.cpp ------------------------------------------------------------
#
# One inflate stream laid out in the world: the z_stream at ZI_Z (zalloc /
# zfree are zlib's zcalloc / zcfree over the probed calloc: blocks in the
# world, null one call in 40), the inflate state, the blocks state and a
# codes state after it, the huft space at ZI_HUFTS, the window at ZI_WINDOW
# (world before it, which reads of invalid distances reach), input at ZI_IN,
# output at ZI_OUT. The input comes from Python's zlib (every level and
# strategy, raw or with the zlib header, with flushes between parts, now and
# then corrupted or truncated) or is random. States in the middle of a
# stream are made up directly; their Huffman tables come from a Python port
# of huft_build (zi_huft_build). huft_build stores stack garbage in bytes
# 2..3 of every huft entry (see zlib_inflate.cpp), so those bytes of the huft
# space are not compared (ZI_HUFT_PADDING); the entries' compared bytes sit
# right next to them.
#
# The case is drawn by the first argument's generator and kept in _ZI for the
# other arguments and the presets (arguments are drawn in order, then the
# presets).

import zlib as _zlib

ZI_Z = 0x4000
ZI_STATE = 0x4100
ZI_BLOCKS = 0x4200
ZI_CODES = 0x4300
ZI_OUTS = 0x4400
ZI_LENS = 0x4800
ZI_V = 0x4e00
ZI_HUFTS = 0x6000
ZI_BLENS = 0x9000
ZI_WINDOW = 0x20000
ZI_IN = 0x30000
ZI_OUT = 0x40000
ZI_ALLOC = 0x50000
ZI_FIXED_TL = 0x007348E8
ZI_FIXED_TD = 0x007358E8
ZI_CPLENS, ZI_CPLEXT, ZI_CPDIST, ZI_CPDEXT = 0x0065C690, 0x0065C70C, 0x0065C788, 0x0065C800
ZI_CPLENS_V = (3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131,
               163, 195, 227, 258, 0, 0)
ZI_CPLEXT_V = (0,) * 8 + (1,) * 4 + (2,) * 4 + (3,) * 4 + (4,) * 4 + (5,) * 4 + (0, 112, 112)
ZI_CPDIST_V = (1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049,
               3073, 4097, 6145, 8193, 12289, 16385, 24577)
ZI_CPDEXT_V = (0, 0, 0, 0) + tuple(k // 2 for k in range(2, 28))
ZI_HUFT_PADDING = tuple(ZI_HUFTS + 8 * k + j for k in range(1440) for j in (2, 3))
_ZI = {}


def zi_calloc_result(h: int) -> int:
    if h % 40 == 0:
        return 0
    return WORLD_BASE + ZI_ALLOC + (h >> 8) % 32 * 0x800


ZI_CALLEES = {
    0x00622199: (2, "cdecl", zi_calloc_result),  # calloc
    0x00621B7E: (1, "cdecl", "probe"),           # free
}


def zi_huft_build(b, s, d, e, m, hn):
    """zlib 1.1.3's huft_build: (result, table index, m, hn, {entry index:
    (exop, bits, base)}), indexes counted in entries from the huft space."""
    n = len(b)
    c = [0] * 16
    for length in b:
        c[length] += 1
    if c[0] == n:
        return 0, None, 0, hn, {}
    j = 1
    while j <= 15 and c[j] == 0:
        j += 1
    k = j
    l = max(m, j)
    i = 15
    while i and c[i] == 0:
        i -= 1
    g = i
    l = min(l, i)
    m = l
    y = 1 << j
    while j < i:
        y -= c[j]
        if y < 0:
            return -3, None, m, hn, {}
        j += 1
        y <<= 1
    y -= c[i]
    if y < 0:
        return -3, None, m, hn, {}
    c[i] += y
    x = [0] * 16
    j = 0
    for length in range(1, i):
        j += c[length]
        x[length + 1] = j
    v = [0] * n
    for value in range(n):
        if b[value]:
            v[x[b[value]]] = value
            x[b[value]] += 1
    n = x[g]
    x[0] = i = 0
    p, h, w = 0, -1, -l
    u = [0] * 15
    q = z = 0
    t = None
    entries = {}
    r = [0, 0, 0]
    for k in range(k, g + 1):
        a = c[k]
        while a:
            a -= 1
            while k > w + l:
                h += 1
                w += l
                z = min(g - w, l)
                j = k - w
                f = 1 << j
                if f > a + 1:
                    f -= a + 1
                    xp = k
                    if j < z:
                        j += 1
                        while j < z:
                            f <<= 1
                            xp += 1
                            if f <= c[xp]:
                                break
                            f -= c[xp]
                            j += 1
                z = 1 << j
                if hn + z > 1440:
                    return -4, None, m, hn, entries
                q = u[h] = hn
                hn += z
                if h:
                    x[h] = i
                    r[1], r[0] = l, j
                    j = i >> (w - l)
                    r[2] = (q - u[h - 1] - j) & 0xFFFFFFFF
                    entries[u[h - 1] + j] = tuple(r)
                else:
                    t = q
            r[1] = k - w
            if p >= n:
                r[0] = 192
            elif v[p] < s:
                r[0] = 0 if v[p] < 256 else 96
                r[2] = v[p]
                p += 1
            else:
                r[0] = (e[v[p] - s] + 80) & 0xFF
                r[2] = d[v[p] - s]
                p += 1
            f = 1 << (k - w)
            j = i >> w
            while j < z:
                entries[q + j] = tuple(r)
                j += f
            j = 1 << (k - 1)
            while i & j:
                i ^= j
                j >>= 1
            i ^= j
            while (i & ((1 << w) - 1)) != x[h]:
                h -= 1
                w -= l
    return (-5 if y != 0 and g != 1 else 0), t, m, hn, entries


def zi_huffman_lengths(freqs, max_bits):
    """Code lengths of at most max_bits for these frequencies (0: unused)."""
    import heapq
    while True:
        used = [k for k, f in enumerate(freqs) if f]
        lengths = [0] * len(freqs)
        if len(used) <= 1:
            for k in used:
                lengths[k] = 1
            return lengths
        heap = [(freqs[k], k, (k,)) for k in used]
        heapq.heapify(heap)
        serial = len(freqs)
        while len(heap) > 1:
            fa, _, a = heapq.heappop(heap)
            fb, _, b = heapq.heappop(heap)
            for k in a + b:
                lengths[k] += 1
            heapq.heappush(heap, (fa + fb, serial, a + b))
            serial += 1
        if max(lengths) <= max_bits:
            return lengths
        freqs = [(f >> 1) + 1 if f else 0 for f in freqs]


def zi_lengths(rng, n, max_bits):
    """Valid (sometimes with one length changed), random, empty or single."""
    kind = rng.randrange(6)
    if kind <= 2:
        lengths = zi_huffman_lengths([0 if rng.random() < 0.25 else rng.randint(1, rng.choice((4, 5000)))
                                      for _ in range(n)], max_bits)
        if rng.random() < 0.3:
            lengths[rng.randrange(n)] = rng.randint(0, max_bits)
        return lengths
    if kind == 3:
        return [0 if rng.random() < 0.3 else rng.randint(0, max_bits) for _ in range(n)]
    lengths = [0] * n
    if kind == 5:
        lengths[rng.randrange(n)] = rng.randint(1, max_bits)
    return lengths


def zi_table(rng, presets, kind, hn, bits):
    """A complete decoding table in the huft space from hn on: (index, bits
    used, new hn) for kind "lit" (literal/length), "dist" or "bits" (the code
    length code); its entries are appended to presets."""
    for _ in range(20):
        if kind == "lit":
            n = rng.randint(257, 286)
            lengths = zi_huffman_lengths([rng.randint(0, 50) if k != 256 else 1 for k in range(n)], 15)
            result = zi_huft_build(lengths, 257, ZI_CPLENS_V, ZI_CPLEXT_V, bits, hn)
        elif kind == "dist":
            lengths = zi_huffman_lengths([rng.randint(0, 50) for _ in range(rng.randint(1, 30))], 15)
            result = zi_huft_build(lengths, 0, ZI_CPDIST_V, ZI_CPDEXT_V, bits, hn)
        else:
            lengths = zi_huffman_lengths([rng.randint(0, 30) for _ in range(19)], 7)
            result = zi_huft_build(lengths, 19, (), (), bits, hn)
        code, t, m, new_hn, entries = result
        if code in (0, -5) and t is not None:
            for index, (exop, nbits, base) in entries.items():
                presets.append((ZI_HUFTS + 8 * index, exop | nbits << 8 | base << 32, 8))
            return t, m, new_hn
    raise RuntimeError("no table")


def zi_data(rng):
    size = rng.choice((0, rng.randrange(40), rng.randrange(600), rng.randrange(3000)))
    out = bytearray()
    alphabet = rng.choice((256, rng.randint(2, 20)))
    while len(out) < size:
        kind = rng.randrange(4)
        if kind == 0:
            out += bytes(rng.randrange(alphabet) for _ in range(rng.randrange(64)))
        elif kind == 1:
            out += bytes([rng.randrange(alphabet)]) * rng.randrange(400)
        elif out:
            back = rng.randint(1, len(out))
            for _ in range(rng.randrange(300)):
                out.append(out[-back])
    return bytes(out[:size])


def zi_deflate(rng, data, wbits, raw):
    """Python's zlib (any level and strategy, flushes between parts)."""
    strategy = rng.choice((_zlib.Z_DEFAULT_STRATEGY, _zlib.Z_FILTERED, _zlib.Z_HUFFMAN_ONLY, _zlib.Z_RLE,
                           _zlib.Z_FIXED))
    co = _zlib.compressobj(rng.choice((0, 1, 6, 9)), _zlib.DEFLATED, -wbits if raw else wbits, 9, strategy)
    out = b""
    at = 0
    while at < len(data):
        part = rng.randint(1, max(1, len(data) - at)) if rng.random() < 0.5 else len(data) - at
        out += co.compress(data[at:at + part])
        at += part
        if at < len(data):
            out += co.flush(rng.choice((_zlib.Z_NO_FLUSH, _zlib.Z_SYNC_FLUSH, _zlib.Z_FULL_FLUSH)))
    return out + co.flush()


def zi_corrupt(rng, stream):
    stream = bytearray(stream)
    if stream and rng.random() < 0.25:
        for _ in range(rng.randint(1, 3)):
            stream[rng.randrange(len(stream))] ^= 1 << rng.randrange(8)
    if stream and rng.random() < 0.1:
        del stream[rng.randrange(len(stream)):]
    if rng.random() < 0.05:
        stream = bytearray(rng.getrandbits(8) for _ in range(rng.randrange(200)))
    return bytes(stream)


def zi_bytes(offset, data):
    return [(offset, int.from_bytes(data, "little"), len(data))] if data else []


def zi_window(rng, presets, room_min=0):
    """The blocks state's window: size, read and write pointers (wrapped or
    not, sometimes full); returns the window size."""
    size = rng.choice((0x8000, 0x8000, 0x200, rng.randint(0x400, 0x8000)))
    for _ in range(50):
        read = rng.choice((0, 0, size, rng.randrange(size + 1)))
        write = rng.choice((read, rng.randrange(size + 1), size, max(read - 1, 0)))
        room = read - write - 1 if write < read else size - write
        if room >= room_min:
            break
    else:
        read, write = 0, 0
    presets += [(ZI_BLOCKS + 0x28, WORLD_BASE + ZI_WINDOW, 4), (ZI_BLOCKS + 0x2c, WORLD_BASE + ZI_WINDOW + size, 4),
                (ZI_BLOCKS + 0x30, WORLD_BASE + ZI_WINDOW + read, 4),
                (ZI_BLOCKS + 0x34, WORLD_BASE + ZI_WINDOW + write, 4)]
    return size


def zi_stream(rng, presets, data, out_room=None):
    """The z_stream with this input, the output area and the allocators."""
    if out_room is None:
        out_room = rng.choice((0, 1, 7, 300, 5000, rng.randrange(4000)))
    presets += [(ZI_Z + 0x00, WORLD_BASE + ZI_IN, 4), (ZI_Z + 0x04, len(data), 4),
                (ZI_Z + 0x08, rng.getrandbits(32), 4), (ZI_Z + 0x0c, WORLD_BASE + ZI_OUT, 4),
                (ZI_Z + 0x10, out_room, 4), (ZI_Z + 0x14, rng.getrandbits(32), 4),
                (ZI_Z + 0x1c, WORLD_BASE + ZI_STATE, 4), (ZI_Z + 0x20, ZL_ZCALLOC, 4), (ZI_Z + 0x24, ZL_ZCFREE, 4),
                (ZI_Z + 0x28, 0, 4)]
    presets += zi_bytes(ZI_IN, data)


def zi_blocks_state(rng, presets, mode, bits=0, check=True):
    presets += [(ZI_BLOCKS + 0x00, mode, 4), (ZI_BLOCKS + 0x18, rng.getrandbits(1), 4),
                (ZI_BLOCKS + 0x1c, bits, 4), (ZI_BLOCKS + 0x20, rng.getrandbits(32) & ((1 << bits) - 1), 4),
                (ZI_BLOCKS + 0x24, WORLD_BASE + ZI_HUFTS, 4),
                (ZI_BLOCKS + 0x38, ZL_ADLER32 if check and rng.random() < 0.7 else 0, 4),
                (ZI_BLOCKS + 0x3c, rng.getrandbits(32), 4)]


def zi_args(make_case, *fields):
    """Generators: the first draws the case, the others read its fields."""
    def first(rng, pool):
        _ZI.clear()
        _ZI.update(make_case(rng))
        return _ZI[fields[0]]
    return [first] + [lambda rng, pool, f=f: _ZI[f] for f in fields[1:]]


def zi_presets(rng, pool, args):
    return list(_ZI["presets"])


# huft_build / inflate_trees_bits / inflate_trees_dynamic.

def zi_build_case(rng):
    presets = []
    kind = rng.randrange(3)
    if kind == 0:
        n, s, d, e, max_bits = 19, 19, 0, 0, 7
    elif kind == 1:
        n, s, d, e, max_bits = rng.randint(257, 288), 257, ZI_CPLENS, ZI_CPLEXT, 15
    else:
        n, s, d, e, max_bits = rng.randint(1, 30), 0, ZI_CPDIST, ZI_CPDEXT, 15
    lengths = zi_lengths(rng, n, max_bits)
    presets += [(ZI_LENS + 4 * k, length, 4) for k, length in enumerate(lengths)]
    presets += [(ZI_OUTS + 4, rng.choice((9, 6, 7, rng.randrange(16))), 4),
                (ZI_OUTS + 8, rng.choice((0, rng.randrange(40), 1440 - rng.randrange(600))), 4)]
    return {"b": WORLD_BASE + ZI_LENS, "n": n, "s": s, "d": d, "e": e, "t": WORLD_BASE + ZI_OUTS,
            "m": WORLD_BASE + ZI_OUTS + 4, "hp": WORLD_BASE + ZI_HUFTS, "hn": WORLD_BASE + ZI_OUTS + 8,
            "v": WORLD_BASE + ZI_V, "presets": presets}


def zi_trees_case(rng, bits=False):
    """inflate_trees_bits' 19 lengths or inflate_trees_dynamic's nl + nd (at
    most 15: larger ones would overrun huft_build's count table)."""
    presets = []
    nl, nd = rng.randint(257, 286), rng.randint(1, 30)
    if bits:
        lengths = zi_lengths(rng, 19, 7)
    else:
        lengths = zi_lengths(rng, nl, 15) + zi_lengths(rng, nd, 15)
    presets += [(ZI_LENS + 4 * k, length, 4) for k, length in enumerate(lengths)]
    presets += [(ZI_OUTS, rng.choice((7, 9, rng.randrange(16))), 4), (ZI_OUTS + 4, 6, 4)]
    zi_stream(rng, presets, b"")
    return {"nl": nl, "nd": nd, "c": WORLD_BASE + ZI_LENS, "o0": WORLD_BASE + ZI_OUTS, "o1": WORLD_BASE + ZI_OUTS + 4,
            "o2": WORLD_BASE + ZI_OUTS + 8, "o3": WORLD_BASE + ZI_OUTS + 12, "hp": WORLD_BASE + ZI_HUFTS,
            "z": WORLD_BASE + ZI_Z, "presets": presets}


# inflate_flush, inflate_fast, inflate_codes.

def zi_flush_case(rng):
    presets = []
    zi_window(rng, presets)
    zi_blocks_state(rng, presets, 0)
    zi_stream(rng, presets, b"", rng.choice((0, 1, 100, 0x10000, rng.randrange(0x9000))))
    return {"s": WORLD_BASE + ZI_BLOCKS, "z": WORLD_BASE + ZI_Z,
            "r": rng.choice((0, 1, -5 & 0xFFFFFFFF, -3 & 0xFFFFFFFF)), "presets": presets}


def zi_code_tables(rng, presets):
    """Fixed tables or dynamic ones (small lookup widths: many sub-tables)."""
    if rng.random() < 0.35:
        return 9, 5, ZI_FIXED_TL, ZI_FIXED_TD
    tl, bl, hn = zi_table(rng, presets, "lit", 0, rng.choice((9, rng.randint(1, 9))))
    td, bd, hn = zi_table(rng, presets, "dist", hn, rng.choice((6, rng.randint(1, 6))))
    return bl, bd, WORLD_BASE + ZI_HUFTS + 8 * tl, WORLD_BASE + ZI_HUFTS + 8 * td


def zi_codes_input(rng):
    if rng.random() < 0.5:  # deflate data (decoded with whatever tables)
        return zi_deflate(rng, zi_data(rng), 15, True)
    return bytes(rng.getrandbits(8) for _ in range(rng.choice((0, 3, 12, rng.randrange(800)))))


def zi_fast_case(rng):
    presets = []
    bl, bd, tl, td = zi_code_tables(rng, presets)
    zi_window(rng, presets, room_min=258)
    zi_blocks_state(rng, presets, 6, rng.randrange(8))
    data = zi_codes_input(rng)
    data += bytes(rng.getrandbits(8) for _ in range(max(0, 10 - len(data))))
    zi_stream(rng, presets, data)
    return {"bl": bl, "bd": bd, "tl": tl, "td": td, "s": WORLD_BASE + ZI_BLOCKS, "z": WORLD_BASE + ZI_Z,
            "presets": presets}


def zi_codes_case(rng):
    presets = []
    bl, bd, tl, td = zi_code_tables(rng, presets)
    size = zi_window(rng, presets)
    zi_blocks_state(rng, presets, 6, rng.choice((0, rng.randrange(8), rng.randrange(25))))
    zi_stream(rng, presets, zi_codes_input(rng))
    mode = rng.choice((0, 0, 0, 1, 2, 3, 4, 5, 5, 6, 7, 7, 8, 9, rng.randint(10, 0xFFFFFFFF)))
    sub08, sub0c, length = rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32)
    if mode == 1:
        sub08, sub0c = tl, bl
    elif mode == 2:
        sub08, length = rng.randrange(6), rng.randint(3, 258)
    elif mode == 3:
        sub08, sub0c, length = td, bd, rng.randint(3, 258)
    elif mode == 4:
        sub08, sub0c, length = rng.randrange(14), rng.randint(1, size), rng.randint(3, 258)
    elif mode == 5:
        sub0c, length = rng.randint(1, size), rng.choice((0, rng.randint(1, 258)))
    presets += [(ZI_BLOCKS + 0x04, WORLD_BASE + ZI_CODES, 4),
                (ZI_CODES + 0x00, mode, 4), (ZI_CODES + 0x04, length, 4), (ZI_CODES + 0x08, sub08, 4),
                (ZI_CODES + 0x0c, sub0c, 4), (ZI_CODES + 0x10, bl, 1), (ZI_CODES + 0x11, bd, 1),
                (ZI_CODES + 0x14, tl, 4), (ZI_CODES + 0x18, td, 4)]
    return {"s": WORLD_BASE + ZI_BLOCKS, "z": WORLD_BASE + ZI_Z, "r": rng.choice((0, -5 & 0xFFFFFFFF)),
            "presets": presets}


# inflate_blocks, inflate.

def zi_blocks_setup(rng, presets, mode):
    """A blocks state in this mode with fitting sub-state; returns the input."""
    zi_window(rng, presets)
    if mode == 0:  # a fresh stream (or random bytes)
        zi_blocks_state(rng, presets, 0)
        presets.append((ZI_BLOCKS + 0x04, rng.getrandbits(32), 4))
        if rng.random() < 0.85:
            return zi_corrupt(rng, zi_deflate(rng, zi_data(rng), rng.randint(9, 15), True))
        return bytes(rng.getrandbits(8) for _ in range(rng.randrange(300)))
    data = bytes(rng.getrandbits(8) for _ in range(rng.choice((0, 1, 2, 5, rng.randrange(600)))))
    zi_blocks_state(rng, presets, mode, rng.choice((0, rng.randrange(8), rng.randrange(25))))
    word, index = rng.getrandbits(32), rng.getrandbits(32)
    if mode == 1 and rng.random() < 0.5:  # a stored block's lengths, right or wrong
        length = rng.randrange(0x400)
        complement = (~length & 0xFFFF) ^ (0 if rng.random() < 0.8 else 1 << rng.randrange(16))
        presets.append((ZI_BLOCKS + 0x1c, 0, 4))
        data = length.to_bytes(2, "little") + complement.to_bytes(2, "little") + data
    elif mode == 2:
        word = rng.choice((1, rng.randint(1, 0x400), rng.randint(1, 0xFFFF)))
    elif mode in (3, 4, 5):
        word = rng.randint(0, 29) | rng.randint(0, 29) << 5 | rng.randrange(16) << 10
        if rng.random() < 0.1:
            word = rng.randrange(0x4000)
        total = 258 + (word & 0x1F) + ((word >> 5) & 0x1F)
        presets.append((ZI_BLOCKS + 0x0c, WORLD_BASE + ZI_BLENS, 4))
        if mode == 4:
            index = rng.randint(0, 4 + (word >> 10))
        if mode == 5:
            index = rng.randrange(total)
            presets += [(ZI_BLENS + 4 * k, rng.randrange(16), 4) for k in range(total)]
            tb, bb, _ = zi_table(rng, presets, "bits", rng.choice((0, 300)), 7)
            presets += [(ZI_BLOCKS + 0x10, bb, 4), (ZI_BLOCKS + 0x14, WORLD_BASE + ZI_HUFTS + 8 * tb, 4)]
    if mode == 6:  # the codes state of a fixed block, at its start
        presets += [(ZI_BLOCKS + 0x04, WORLD_BASE + ZI_CODES, 4), (ZI_CODES + 0x00, 0, 4), (ZI_CODES + 0x10, 9, 1),
                    (ZI_CODES + 0x11, 5, 1), (ZI_CODES + 0x14, ZI_FIXED_TL, 4), (ZI_CODES + 0x18, ZI_FIXED_TD, 4)]
    else:
        presets.append((ZI_BLOCKS + 0x04, word, 4))
    presets.append((ZI_BLOCKS + 0x08, index, 4))
    return data


def zi_blocks_case(rng):
    presets = []
    mode = rng.choice((0,) * 8 + (1, 2, 3, 4, 5, 5, 6, 7, 8, 9, rng.randint(10, 0xFFFFFFFF)))
    data = zi_blocks_setup(rng, presets, mode)
    zi_stream(rng, presets, data, rng.choice((0, 1, 50, 0x10000, rng.randrange(5000))))
    return {"s": WORLD_BASE + ZI_BLOCKS, "z": WORLD_BASE + ZI_Z, "r": rng.choice((0, -5 & 0xFFFFFFFF)),
            "presets": presets}


def zi_inflate_case(rng):
    presets = []
    mode = rng.choice((0,) * 8 + (1, 2, 3, 4, 5, 6, 7, 7, 8, 9, 10, 11, 11, 12, 13, rng.randint(14, 0xFFFFFFFF)))
    wbits = rng.randint(8, 15)
    nowrap = 0
    method = rng.choice((0x78, 0x08, rng.getrandbits(8), rng.getrandbits(32)))
    if mode == 0:  # a fresh zlib stream
        stream = bytearray(zi_deflate(rng, zi_data(rng), max(9, rng.randint(8, wbits)), False))
        if rng.random() < 0.05:  # a preset dictionary
            flags = (stream[1] & 0xC0) | 0x20
            stream[1] = flags | (31 - (stream[0] * 256 + flags) % 31) % 31
            stream[2:2] = bytes(rng.getrandbits(8) for _ in range(4))
        stream = zi_corrupt(rng, bytes(stream))
        zi_window(rng, presets)
        zi_blocks_state(rng, presets, 0)
    elif mode == 7:  # in the blocks of a stream, raw (nowrap) or not
        nowrap = rng.getrandbits(1)
        stream = zi_blocks_setup(rng, presets, rng.choice((0, 0, 0, 6, 8, 9)))
        if not nowrap:
            stream += bytes(rng.getrandbits(8) for _ in range(rng.randrange(6)))
    else:
        stream = bytes(rng.getrandbits(8) for _ in range(rng.choice((0, 1, 2, 4, 6))))
        if mode == 1:
            method = rng.choice((0x78, rng.getrandbits(8)))
            if stream and rng.random() < 0.6:  # a right header check
                flags = stream[0] & 0xE0
                stream = bytes([flags | (31 - (method * 256 + flags) % 31) % 31]) + stream[1:]
        zi_window(rng, presets)
        zi_blocks_state(rng, presets, rng.choice((0, 8)))
    need = rng.getrandbits(32)
    was = rng.getrandbits(32)
    if 8 <= mode <= 11 and rng.random() < 0.6:  # the check that the trailer bytes complete
        count = 12 - mode
        tail = int.from_bytes(stream[:count].ljust(count, b"\0"), "big")
        was = ((need if mode > 8 else 0) + tail) & 0xFFFFFFFF
    zi_stream(rng, presets, stream)
    presets += [(ZI_STATE + 0x00, mode, 4), (ZI_STATE + 0x04, was if mode >= 8 else method, 4),
                (ZI_STATE + 0x08, need, 4), (ZI_STATE + 0x0c, nowrap, 4),
                (ZI_STATE + 0x10, wbits, 4), (ZI_STATE + 0x14, WORLD_BASE + ZI_BLOCKS, 4)]
    z = WORLD_BASE + ZI_Z
    if rng.random() < 0.04:
        z = 0
    elif rng.random() < 0.04:
        presets.append((ZI_Z + 0x1c, 0, 4))  # no state
    elif rng.random() < 0.04:
        presets.append((ZI_Z + 0x00, 0, 4))  # no input pointer
    return {"z": z, "f": rng.choice((0, 4, 4, 2, rng.getrandbits(32))), "presets": presets}


def zi_spec(name, address, make_case, fields, **kwargs):
    return Spec(name, address, "stdcall", zi_args(make_case, *fields), presets=zi_presets, callees=ZI_CALLEES,
                ignore_bytes=ZI_HUFT_PADDING, **kwargs)


SPECS += [
    zi_spec("zlib_huft_build", 0x005b2410, zi_build_case, ("b", "n", "s", "d", "e", "t", "m", "hp", "hn", "v"),
            max_cases=1500),
    zi_spec("zlib_inflate_trees_bits", 0x005b2360, lambda rng: zi_trees_case(rng, bits=True), ("c", "o0", "o1", "hp", "z"), max_cases=800),
    zi_spec("zlib_inflate_trees_dynamic", 0x005b28e0, zi_trees_case,
            ("nl", "nd", "c", "o0", "o1", "o2", "o3", "hp", "z"), max_cases=1500),
    zi_spec("zlib_inflate_flush", 0x005b2aa0, zi_flush_case, ("s", "z", "r"), max_cases=600),
    zi_spec("zlib_inflate_fast", 0x005b2be0, zi_fast_case, ("bl", "bd", "tl", "td", "s", "z"), max_cases=600),
    # The exempt blocks are the "end - q" half of WAVAIL right after WRAP
    # moved q to the start of the window (NEEDOUT, inlined four / two
    # times): dead, WRAP only does that when read != window, and read never
    # lies before the window, so q < read there.
    zi_spec("zlib_inflate_codes", 0x005b1b90, zi_codes_case, ("s", "z", "r"), max_cases=1500,
            exempt_blocks=(0x005b1fa6, 0x005b2001, 0x005b2093, 0x005b20ee)),
    zi_spec("zlib_inflate_blocks", 0x005b0660, zi_blocks_case, ("s", "z", "r"), max_cases=1500,
            exempt_blocks=(0x005b085b, 0x005b08c0)),
    zi_spec("zlib_inflate", 0x005aa4a0, zi_inflate_case, ("z", "f"), max_cases=1500),
]


# -- png_rutil_rows.cpp --------------------------------------------------------
#
# Rows in the middle of the TP_ROW area, pixel depths PNG has (1..64 bits),
# rowbytes at least one pixel (as libpng's rows always are; fewer would make
# the average and Paeth filters loop over 4 GB in both).

PR_DEPTHS = (1, 2, 4, 8, 16, 24, 32, 48, 64)
PR_MASKS = (0xFF, 0x80, 0x08, 0x88, 0x22, 0xAA, 0x55, 0x33, 0xCC, 0x0F)


def pr_filter_presets(rng, pool, args):
    depth = rng.choice(PR_DEPTHS)
    bpp = (depth + 7) // 8
    width = rng.choice((0, 1, 2, 3, rng.randint(1, 150)))
    rowbytes = max(bpp, (width * depth + 7) // 8)
    return tp_png_struct(rng) + [(TP_ROW_INFO + 4, rowbytes, 4), (TP_ROW_INFO + 11, depth, 1)]


def pr_combine_presets(rng, pool, args):
    return tp_png_struct(rng) + [
        (TP_PNG + 0xc0, rng.choice((0, 1, 7, 8, 9, rng.randint(1, 150))), 4),
        (TP_PNG + 0x103, rng.choice(PR_DEPTHS), 1),
        (TP_PNG + 0x68, rng.getrandbits(32) & ~0x10000 | rng.choice((0, 0x10000)), 4),
        (TP_PNG + 0xe4, WORLD_BASE + TP_TABLES, 4),
    ]


def pr_interlace_presets(rng, pool, args):
    return [(TP_ROW_INFO, rng.choice((0, 1, 2, 3, 7, 8, 9, rng.randint(1, 60))), 4),
            (TP_ROW_INFO + 11, rng.choice(PR_DEPTHS), 1)]


SPECS += [
    tp_spec("png_read_filter_row", 0x005afc40,
            [TP_PNG_ARG, one_of(WORLD_BASE + TP_ROW_INFO), TP_ROW_ARG, one_of(TP_TABLES_PTR),
             lambda rng, pool: rng.choice((0, 1, 2, 3, 4, 4, 3, rng.getrandbits(32)))],
            presets=pr_filter_presets, eax_mask=0, max_cases=1000),
    tp_spec("png_combine_row", 0x005af4d0,
            [TP_PNG_ARG, TP_ROW_ARG, lambda rng, pool: rng.choice(PR_MASKS + (rng.getrandbits(32),))],
            presets=pr_combine_presets, eax_mask=0, max_cases=1000),
    tp_spec("png_do_read_interlace", 0x005af7f0,
            [one_of(0, WORLD_BASE + TP_ROW_INFO, WORLD_BASE + TP_ROW_INFO, WORLD_BASE + TP_ROW_INFO),
             one_of(0, TP_ROW_PTR, TP_ROW_PTR, TP_ROW_PTR), below(7),
             lambda rng, pool: rng.getrandbits(32) & ~0x10000 | rng.choice((0, 0x10000))],
            presets=pr_interlace_presets, eax_mask=0, max_cases=1000),
]


# -- png_rutil_chunks.cpp --------------------------------------------------------
#
# A chunk handler reads its data through the read callback: here its effect
# copies the next bytes of a stream in the world (PH_STREAM, cursor at
# PH_CURSOR): the chunk's data (made for the handler, sometimes of the wrong
# length or with bad values), its CRC (right 70 % of the time: png->crc is
# preset to the CRC of the chunk name, as png_read_info leaves it) and
# random bytes. Palettes and buffers in scratch; png_malloc's malloc probed.

import zlib as _ph_zlib

PH_STREAM = SCRATCH + 0x30000
PH_CURSOR = SCRATCH + 0x2FFF0


def ph_read(machine, ecx, args, h):
    data, length = args[1], args[2]
    cursor = int.from_bytes(machine.guest_read(WORLD_BASE + PH_CURSOR, 4), "little")
    length = min(length, 0x4000)
    if length:
        machine.guest_write(data, machine.guest_read(WORLD_BASE + PH_STREAM + cursor, length))
    machine.guest_write(WORLD_BASE + PH_CURSOR, (cursor + length).to_bytes(4, "little"))
    return None


PH_CALLEES = dict(TP_CALLEES)
PH_CALLEES[TP_READ_CB] = (3, "cdecl", "probe", ph_read, lambda m, ecx, a: (a[0], a[2]))


def ph_colour(rng):
    """(colour type, bit depth, channels): consistent mostly."""
    ct = rng.choice((0, 2, 3, 4, 6, 0, 2, 3, rng.randrange(8)))
    depth = rng.choice({0: (1, 2, 4, 8, 16), 2: (8, 16), 3: (1, 2, 4, 8), 4: (8, 16), 6: (8, 16)}.get(ct, (8,)))
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(ct, rng.randint(1, 4))
    return ct, depth, channels


def ph_case(rng, name, data_fn):
    """One handler call: {"png", "info", "length", "presets"}."""
    presets = tp_png_struct(rng)
    ct, depth, channels = ph_colour(rng)
    mode = rng.choice((0, 1, 3, 5, 7, 1, 3, 1, rng.getrandbits(5)))
    num_palette = rng.choice((0, 1, 16, 256, rng.randrange(300)))
    data = data_fn(rng, ct, depth, channels, num_palette)
    length = len(data) if rng.random() < 0.8 else rng.choice((0, 1, len(data) + 1, max(len(data) - 1, 0),
                                                              rng.randrange(40)))
    body = (data + bytes(max(0, length - len(data))))[:length]
    stream = body
    if rng.random() < 0.5:
        stream += _ph_zlib.crc32(name + body).to_bytes(4, "big")
    stream += bytes(rng.getrandbits(8) for _ in range(16))
    presets += [(TP_PNG + 0x60, mode, 4), (TP_PNG + 0x11e, ct, 1), (TP_PNG + 0x11f, depth, 1),
                (TP_PNG + 0x122, channels, 1), (TP_PNG + 0x110, num_palette, 2),
                (TP_PNG + 0x10c, WORLD_BASE + TP_TABLES, 4),
                (TP_PNG + 0x108, _ph_zlib.crc32(name), 4),
                (TP_INFO + 0x08, rng.getrandbits(32) if rng.random() < 0.3 else 0, 4),
                (PH_CURSOR, 0, 4), (PH_STREAM, int.from_bytes(stream, "little"), len(stream))]
    if rng.random() < 0.8:  # the real name, or with the ancillary bit flipped
        presets.append((TP_PNG + 0x114, int.from_bytes(name, "little") ^ (0x20 if rng.random() < 0.4 else 0), 4))
    info = 0 if rng.random() < 0.05 else TP_INFO_PTR
    return {"png": TP_PNG_PTR, "info": info, "length": length, "presets": presets}


def ph_spec(name, address, chunk, data_fn, **kwargs):
    kwargs.setdefault("max_cases", 6000)
    kwargs.setdefault("case_scale", 3)
    return Spec(name, address, "stdcall", zi_args(lambda rng: ph_case(rng, chunk, data_fn), "png", "info", "length"),
                presets=zi_presets, callees=PH_CALLEES, eax_mask=0, **kwargs)


def ph_bytes(rng, n):
    return bytes(rng.getrandbits(8) for _ in range(n))


def ph_ihdr(rng, ct, depth, channels, num_palette):
    """A valid header, now and then with one field wrong."""
    ct = rng.choice((0, 2, 3, 4, 6))
    depth = rng.choice({0: (1, 2, 4, 8, 16), 2: (8, 16), 3: (1, 2, 4, 8, 16), 4: (8, 16), 6: (8, 16)}[ct])
    fields = [rng.choice((1, 16, 300, rng.randint(1, 0x7FFFFFFF))), rng.choice((1, 16, 300, rng.randint(1, 0x7FFFFFFF))),
              depth, ct, 0, 0, rng.choice((0, 1))]
    if rng.random() < 0.4:
        k = rng.choice((0, 1, 2, 2, 2, 3, 3, 4, 5, 6))
        fields[k] = rng.choice(((0, 0x80000000, 0xFFFFFFFF, 0x7FFFFFFF), (0, 0x80000000, 0x7FFFFFFF),
                                (0, 3, 5, 32, 7, 1, 2, 4), (1, 5, 7, 8, 255, 2, 4, 6),
                                (1, 255), (1, 2), (2, 3, 255))[k])
    return (fields[0].to_bytes(4, "big") + fields[1].to_bytes(4, "big") + bytes(fields[2:]))


def ph_sbit(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 3 if ct == 3 else channels)


def ph_trns(rng, ct, depth, channels, num_palette):
    if ct == 3:
        return ph_bytes(rng, rng.choice((0, 1, num_palette, min(num_palette, 256), rng.randrange(300))))
    return ph_bytes(rng, 6 if ct == 2 else 2)


def ph_bkgd(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 1 if ct == 3 else 6 if ct & 2 else 2)


def ph_hist(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 2 * num_palette)


def ph_nine(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 9)


def ph_time(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 7)


def ph_iend(rng, ct, depth, channels, num_palette):
    return b"" if rng.random() < 0.8 else ph_bytes(rng, rng.randint(1, 30))


SPECS += [
    ph_spec("png_handle_IHDR", 0x005aab20, b"IHDR", ph_ihdr),
    ph_spec("png_handle_IEND", 0x005ab300, b"IEND", ph_iend),
    ph_spec("png_handle_sBIT", 0x005ab8b0, b"sBIT", ph_sbit),
    ph_spec("png_handle_tRNS", 0x005ace60, b"tRNS", ph_trns),
    ph_spec("png_handle_bKGD", 0x005ad3b0, b"bKGD", ph_bkgd),
    ph_spec("png_handle_hIST", 0x005ad860, b"hIST", ph_hist),
    ph_spec("png_handle_pHYs", 0x005adcb0, b"pHYs", ph_nine),
    ph_spec("png_handle_oFFs", 0x005ae070, b"oFFs", ph_nine),
    # info+0x43: the padding byte of tIME's png_time, stack garbage in the
    # original (see png_rutil_chunks.cpp); its neighbours (second at +0x42,
    # the year at +0x3c) are compared.
    ph_spec("png_handle_tIME", 0x005ae970, b"tIME", ph_time, ignore_bytes=(TP_INFO + 0x43,)),
]


def ph_text(rng, ct, depth, channels, num_palette):
    key = bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(12)))
    sep = b"" if rng.random() < 0.15 else b"\0"
    text = bytes(0 if rng.random() < 0.05 else 32 + rng.randrange(90) for _ in range(rng.randrange(60)))
    return key + sep + text


def ph_unknown_case(rng):
    case = ph_case(rng, b"abCd", lambda rng, *rest: ph_bytes(rng, rng.randrange(40)))
    name = bytes(rng.getrandbits(8) if rng.random() < 0.1 else rng.choice((0x41, 0x61)) + rng.randrange(26)
                 for _ in range(4))
    case["presets"].append((TP_PNG + 0x114, int.from_bytes(name, "little"), 4))
    return case


def ph_text_info(rng):
    """png_set_text's info: no text array or one with room for 0..2 more."""
    num = rng.randrange(4)
    if rng.random() < 0.33:
        # (no room: with room, png_set_text would write through the null pointer)
        return [(TP_INFO + 0x30, num, 4), (TP_INFO + 0x34, rng.choice((0, -rng.randrange(8) & 0xFFFFFFFF)), 4),
                (TP_INFO + 0x38, 0, 4)]
    return [(TP_INFO + 0x30, num, 4), (TP_INFO + 0x34, num + rng.randrange(3), 4),
            (TP_INFO + 0x38, WORLD_BASE + TP_TABLES + 0x800, 4)]


def ph_text_case(rng):
    case = ph_case(rng, b"tEXt", ph_text)
    case["presets"] += ph_text_info(rng)
    return case


PH_ENTRIES = SCRATCH + 0x3C000
PH_STRINGS = SCRATCH + 0x3D000


def ph_set_text_case(rng):
    presets = tp_png_struct(rng) + ph_text_info(rng)
    count = rng.choice((0, 1, 2, 3, 1))
    for k in range(count):
        string = PH_STRINGS + 0x100 * k
        text = rng.choice((0, WORLD_BASE + string, WORLD_BASE + string, WORLD_BASE + string + rng.randrange(40)))
        presets += [(PH_ENTRIES + 16 * k, rng.choice((0xFFFFFFFF, 0, 1)), 4),
                    (PH_ENTRIES + 16 * k + 4, WORLD_BASE + string + 0x80, 4), (PH_ENTRIES + 16 * k + 8, text, 4),
                    (string + rng.randrange(40), 0, 1)]
        if text and rng.random() < 0.25:
            presets.append((text - WORLD_BASE, 0, 1))
    return {"png": 0 if rng.random() < 0.05 else TP_PNG_PTR, "info": 0 if rng.random() < 0.05 else TP_INFO_PTR,
            "text": WORLD_BASE + PH_ENTRIES, "count": count, "presets": presets}


SPECS += [
    Spec("png_handle_tEXt", 0x005aed30, "stdcall", zi_args(ph_text_case, "png", "info", "length"),
         presets=zi_presets, callees=PH_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    # The exempt blocks: the critical-chunk halves of the inlined CRC check,
    # reached only after png_chunk_error("unknown critical chunk") returned,
    # which it never does.
    Spec("png_handle_unknown", 0x005af300, "stdcall", zi_args(ph_unknown_case, "png", "info", "length"),
         presets=zi_presets, callees=PH_CALLEES, eax_mask=0, max_cases=6000, case_scale=3,
         exempt_blocks=(0x005af41a, 0x005af495)),
    Spec("png_set_text", 0x005b19a0, "stdcall", zi_args(ph_set_text_case, "png", "info", "text", "count"),
         presets=zi_presets, callees=PH_CALLEES, eax_mask=0, max_cases=2000),
]


def ph_plte(rng, ct, depth, channels, num_palette):
    return ph_bytes(rng, 3 * rng.randrange(260) if rng.random() < 0.8 else rng.randrange(40))


def ph_plte_case(rng):
    case = ph_case(rng, b"PLTE", ph_plte)
    case["presets"].append((TP_PNG + 0x112, rng.choice((0, 1, 16, 300, rng.randrange(400))), 2))
    return case


SPECS += [
    Spec("png_handle_PLTE", 0x005aaea0, "stdcall", zi_args(ph_plte_case, "png", "info", "length"),
         presets=zi_presets, callees=PH_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
]


# -- png_read_destroy.cpp ----------------------------------------------------------
#
# The png_struct at TP_PNG and two infos (TP_INFO, PD_END_INFO); everything
# they free is null or a block in scratch (free probed: the order of the
# frees is compared); 16-bit gamma tables of 1 << (8 - gamma_shift) rows; an
# inflate stream without state (inflateEnd returns at once).

PD_END_INFO = 0x1200
PD_AREA = SCRATCH + 0x40000
PD_SLOTS = SCRATCH + 0x4F000


def pd_block(rng, k):
    return 0 if rng.random() < 0.25 else WORLD_BASE + PD_AREA + 0x10 * (k % 0x100)


def pd_info(rng, base, area):
    presets = []
    num = rng.randrange(4)
    presets.append((base + 0x30, num, 4))
    if rng.random() < 0.66:
        presets.append((base + 0x38, WORLD_BASE + area, 4))  # the text array
        presets += [(area + 16 * i + 4, pd_block(rng, rng.getrandbits(8)), 4) for i in range(num)]
    else:
        presets.append((base + 0x38, 0, 4))
    nparams = rng.randrange(4)
    presets += [(base + 0xa0, pd_block(rng, rng.getrandbits(8)), 4), (base + 0xac, pd_block(rng, rng.getrandbits(8)), 4),
                (base + 0xb5, nparams, 1)]
    if rng.random() < 0.66:
        presets.append((base + 0xb0, WORLD_BASE + area + 0x100, 4))
        presets += [(area + 0x100 + 4 * i, pd_block(rng, rng.getrandbits(8)), 4) for i in range(nparams)]
    else:
        presets.append((base + 0xb0, 0, 4))
    return presets


def pd_presets(rng, pool, args):
    presets = [(TP_PNG + off, pd_block(rng, k), 4)
               for k, off in enumerate((0xa4, 0xe4, 0xe0, 0x1e4, 0x1e8, 0x15c, 0x160, 0x164, 0x208, 0x1a8, 0x10c,
                                        0x180, 0x1ec))]
    shift = rng.randrange(9)
    presets += [(TP_PNG + 0x64, rng.getrandbits(32), 4), (TP_PNG + 0x150, shift, 4), (TP_PNG + 0x6c + 0x1c, 0, 4)]
    for k in range(3):
        if rng.random() < 0.33:
            presets.append((TP_PNG + 0x168 + 4 * k, 0, 4))
            continue
        table = SCRATCH + 0x44000 + 0x400 * k
        presets.append((TP_PNG + 0x168 + 4 * k, WORLD_BASE + table, 4))
        presets += [(table + 4 * r, pd_block(rng, r + 40 * k), 4) for r in range(1 << (8 - shift))]
    presets += pd_info(rng, TP_INFO, SCRATCH + 0x48000) + pd_info(rng, PD_END_INFO, SCRATCH + 0x49000)
    presets += [(PD_SLOTS, TP_PNG_PTR, 4), (PD_SLOTS + 4, rng.choice((0, TP_INFO_PTR, TP_INFO_PTR)), 4),
                (PD_SLOTS + 8, rng.choice((0, WORLD_BASE + PD_END_INFO)), 4)]
    return presets


PD_INFO_ARG = one_of(0, TP_INFO_PTR, TP_INFO_PTR, TP_INFO_PTR)
PD_END_ARG = one_of(0, WORLD_BASE + PD_END_INFO)

SPECS += [
    tp_spec("png_info_destroy", 0x005a4f60, [TP_PNG_ARG, one_of(TP_INFO_PTR)], presets=pd_presets, eax_mask=0),
    tp_spec("png_read_destroy", 0x005a5b90, [TP_PNG_ARG, PD_INFO_ARG, PD_END_ARG], presets=pd_presets, eax_mask=0),
    tp_spec("png_destroy_read_struct", 0x005a5b00,
            [one_of(0, WORLD_BASE + PD_SLOTS, WORLD_BASE + PD_SLOTS), one_of(0, WORLD_BASE + PD_SLOTS + 4),
             one_of(0, WORLD_BASE + PD_SLOTS + 8)], presets=pd_presets, eax_mask=0),
]


def ph_gama(rng, ct, depth, channels, num_palette):
    value = rng.choice((45000, 45455, 0, rng.getrandbits(32) >> rng.randrange(32), 100000, 45454))
    return value.to_bytes(4, "big")


def ph_gama_case(rng):
    case = ph_case(rng, b"gAMA", ph_gama)
    case["presets"].append((TP_INFO + 0x08, rng.choice((0, 0x800, 0x801, 1, rng.getrandbits(32))), 4))
    return case


SPECS += [
    # (A null info_ptr crashes both once a value is read: invalid cases.)
    Spec("png_handle_gAMA", 0x005ab470, "stdcall", zi_args(ph_gama_case, "png", "info", "length"),
         presets=zi_presets, callees=PH_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
]


# -- png_rutil_rows.cpp: png_read_start_row / png_read_finish_row (libs-r7) ------
#
# png_read_finish_row: inflate 0x5aa4a0 is probed (its effect consumes some
# input, now and then produces the one byte of room, and returns Z_OK,
# Z_STREAM_END or an error, with or without a message), so every branch of
# the end-of-image check is reached; inflateReset is probed too (its result
# is unused). The IDAT chunk headers come from a stream as for the chunk
# handlers (a CRC, then length, name, data, CRC per chunk; the original has
# png_crc_finish inlined, ours calls it). zstream.next_out is left out of the comparison:
# both point it at a byte of their own stack frame (see png_rutil_rows.cpp);
# the self-test pairing WrongFinishRow shows the neighbouring avail_out is
# compared.
# png_read_start_row: png_init_read_transformations 0x5a6220 is probed (it
# has its own spec); malloc is probed (null an eighth of the time, so
# png_malloc's "Out of Memory" error is reached).

PRF_ERROR_MSG = WORLD_BASE + SCRATCH + 0x5000
PRF_NEXT_OUT = tuple(TP_PNG + 0x6c + 0x0c + k for k in range(4))


def prf_inflate(machine, ecx, args, h):
    z = args[0]
    avail_in = int.from_bytes(machine.guest_read(z + 4, 4), "little")
    avail_out = int.from_bytes(machine.guest_read(z + 0x10, 4), "little")
    next_in = int.from_bytes(machine.guest_read(z, 4), "little")
    used = min(avail_in, (h >> 8) % 3 * ((h >> 16) % (avail_in + 1)) if avail_in else 0)
    machine.guest_write(z, (next_in + used).to_bytes(4, "little"))
    machine.guest_write(z + 4, (avail_in - used).to_bytes(4, "little"))
    if avail_out and (h >> 24) % 6 == 0:
        machine.guest_write(z + 0x10, (avail_out - 1).to_bytes(4, "little"))
    r = (h >> 32) % 16
    if r < 9:
        return 0
    if r < 14:
        return 1
    machine.guest_write(z + 0x18, (0 if (h >> 40) & 1 else PRF_ERROR_MSG).to_bytes(4, "little"))
    return (-3 if r == 14 else -5) & 0xFFFFFFFF


PRF_CALLEES = dict(PH_CALLEES)
PRF_CALLEES.update({
    0x005AA4A0: (2, "cdecl", "probe", prf_inflate, lambda m, ecx, a: (a[0], a[1])),  # inflate
    0x005AA270: (1, "cdecl", "probe"),   # inflateReset
})


def prf_rows(rng):
    presets = tp_png_struct(rng)
    width = rng.choice((1, 2, 7, 8, 9, 33, rng.randint(1, 300)))
    height = rng.choice((1, 2, 5, 8, 9, rng.randint(1, 300)))
    depth = rng.choice(PR_DEPTHS)
    pass_ = rng.choice((0, 1, 2, 3, 4, 5, 6, 6, 7, rng.getrandbits(8)))
    num_rows = rng.choice((1, 2, height, rng.randrange(10)))
    row_number = rng.choice((num_rows - 1, num_rows - 1, num_rows, 0, rng.randrange(12))) & 0xFFFFFFFF
    stream = bytearray(rng.getrandbits(8) for _ in range(4))  # the CRC of the current chunk
    for _ in range(rng.randrange(5)):
        size = rng.choice((0, 0, 1, 40, rng.randrange(0x500)))
        name = b"IDAT" if rng.random() < 0.85 else rng.choice((b"IEND", b"IDAt", b"tEXt"))
        stream += size.to_bytes(4, "big") + name + bytes(rng.getrandbits(8) for _ in range(min(size, 0x80)))
        stream += bytes(min(size, 0x500) - min(size, 0x80))
        stream += bytes(rng.getrandbits(8) for _ in range(4))
    stream += bytes(rng.getrandbits(8) for _ in range(16))
    presets += [
        (TP_PNG + 0x60, rng.getrandbits(32), 4),
        (TP_PNG + 0x64, rng.getrandbits(32) & ~0x20 | rng.choice((0, 0, 0x20)), 4),
        (TP_PNG + 0x68, rng.getrandbits(32) & ~2 | rng.choice((0, 2)), 4),
        (TP_PNG + 0x6c, WORLD_BASE + SCRATCH + 0x6000, 4),
        (TP_PNG + 0x70, rng.choice((0, 0, 1, rng.randrange(0x100))), 4),
        (TP_PNG + 0x84, 0, 4),
        (TP_PNG + 0xc0, width, 4), (TP_PNG + 0xc4, height, 4), (TP_PNG + 0xc8, num_rows, 4),
        (TP_PNG + 0xd0, rng.choice(((width * depth + 7) // 8, rng.randrange(0x400))), 4),
        (TP_PNG + 0xdc, row_number, 4),
        (TP_PNG + 0xe0, WORLD_BASE + SCRATCH + 0x8000, 4),
        (TP_PNG + 0x104, rng.choice((0, 0, 1, 3, rng.randrange(0x600))), 4),
        (TP_PNG + 0x11b, rng.choice((0, 1, 1, rng.getrandbits(8))), 1),
        (TP_PNG + 0x11c, pass_, 1),
        (TP_PNG + 0x121, depth, 1),
        (PH_CURSOR, 0, 4), (PH_STREAM, int.from_bytes(bytes(stream), "little"), len(stream)),
        (SCRATCH + 0x5000, int.from_bytes(b"zlib says no\0", "little"), 13),
    ]
    return {"png": TP_PNG_PTR, "presets": presets}


def prs_rows(rng):
    presets = tp_png_struct(rng)
    ct, depth, channels = ph_colour(rng)
    width = rng.choice((1, 2, 7, 8, 9, 33, rng.randint(1, 600)))
    presets += [
        (TP_PNG + 0x68, rng.getrandbits(32) & ~0xD006 | rng.choice((0, 0x1000, 0x8000, 0x4000, 0xD006, 0x9004,
                                                                      0x5002, rng.getrandbits(32) & 0xD006)), 4),
        (TP_PNG + 0xc0, width, 4), (TP_PNG + 0xc4, rng.choice((1, 2, 5, 8, 9, rng.randint(1, 300))), 4),
        (TP_PNG + 0xd0, rng.choice(((width * depth * channels + 7) // 8, rng.randrange(0x800))), 4),
        (TP_PNG + 0x112, rng.choice((0, 0, 1, rng.getrandbits(16))), 2),
        (TP_PNG + 0x11b, rng.choice((0, 1, 1, rng.getrandbits(8))), 1),
        (TP_PNG + 0x11c, rng.choice((0, 0, 0, rng.randrange(7))), 1),
        (TP_PNG + 0x11e, ct, 1), (TP_PNG + 0x11f, depth, 1),
        (TP_PNG + 0x121, rng.choice((depth * channels, depth * channels, rng.choice(PR_DEPTHS))), 1),
    ]
    return {"png": TP_PNG_PTR, "presets": presets}


PRS_CALLEES = dict(TP_CALLEES)
PRS_CALLEES[0x005A6220] = (1, "cdecl", "probe")  # png_init_read_transformations

SPECS += [
    Spec("png_read_finish_row", 0x005afe20, "stdcall", zi_args(prf_rows, "png"), presets=zi_presets,
         callees=PRF_CALLEES, eax_mask=0, ignore_bytes=PRF_NEXT_OUT, max_cases=4000, case_scale=2),
    Spec("png_read_start_row", 0x005b01c0, "stdcall", zi_args(prs_rows, "png"), presets=zi_presets,
         callees=PRS_CALLEES, eax_mask=0, max_cases=4000, case_scale=2),
]


# -- png_rutil_chunks2.cpp: cHRM, sRGB, zTXt, pCAL, png_set_pCAL (libs-r7) ------
#
# Cases as for the other handlers (ph_case). fprintf's double arguments are
# recorded by the format (two dwords per %f). cHRM and sRGB read
# info_ptr->valid without a null check, so their info is never null. The
# inflate and inflateReset calls of zTXt are probed: the effect consumes
# input, writes some output bytes into next_out and returns Z_OK,
# Z_STREAM_END or an error (with or without a message), so every path of the
# text assembly is taken (the decoder itself has its own specs); a stream
# that ends without output would make both crash in png_set_text (see
# png_rutil_chunks2.cpp), so the probe ends the stream once the input is
# used up.

import re
import struct as _pc_struct

PC_SRGB = (31270, 32900, 64000, 33000, 30000, 60000, 15000, 6000)
PC_ERROR_MSG = WORLD_BASE + SCRATCH + 0x5000


def pc_fprintf_record(m, ecx, a):
    """(file, format, the arguments by the format: %s by contents, %f as
    two dwords, others one dword)."""
    fmt = tp_c_string(m, a[1])
    out, at = [a[0], fmt], 2
    for conversion in re.findall(rb"%[-+ #0-9.l]*([a-zA-Z])", fmt):
        if conversion == b"s":
            out.append(tp_c_string(m, a[at]))
            at += 1
        elif conversion == b"f":
            out += a[at:at + 2]
            at += 2
        else:
            out.append(a[at])
            at += 1
    return tuple(out)


PC_CALLEES = dict(PH_CALLEES)
PC_CALLEES[0x006214D6] = (10, "cdecl", "probe", None, pc_fprintf_record)


def pc_case(rng, name, data_fn):
    """ph_case with the chunk name always set (the real one or its ancillary
    twin): four non-letters overflow png_chunk_warning's buffer in the
    original (known difference, docs/todo/known-differences.md)."""
    case = ph_case(rng, name, data_fn)
    case["presets"].append((TP_PNG + 0x114, int.from_bytes(name, "little") ^ (0x20 if rng.random() < 0.4 else 0), 4))
    return case


def pc_chrm(rng, ct, depth, channels, num_palette):
    srgb = rng.random() < 0.5
    values = []
    for k in range(8):
        v = PC_SRGB[k] + (rng.randrange(250) - 120 if rng.random() < 0.25 else 0) if srgb else rng.randrange(80001)
        if rng.random() < 0.04:
            v = rng.choice((0, 80000, 80001, 79999, 100000, 50000, 0x80000000, 0xFFFFFFFF))
        values.append(v & 0xFFFFFFFF)
    if rng.random() < 0.2:  # a pair summing to just over / at 1
        pair = rng.randrange(4)
        x = 20000 + rng.randrange(60000)
        values[2 * pair], values[2 * pair + 1] = x, 100000 - x + rng.randrange(3)
    return b"".join(v.to_bytes(4, "big") for v in values)


def pc_chrm_case(rng):
    case = pc_case(rng, b"cHRM", pc_chrm)
    case["info"] = TP_INFO_PTR
    case["presets"].append((TP_INFO + 0x08, rng.choice((0, 0x800, 0x804, 4, rng.getrandbits(32))), 4))
    return case


def pc_srgb(rng, ct, depth, channels, num_palette):
    return bytes([rng.randrange(4) if rng.random() < 0.8 else rng.getrandbits(8)])


def pc_float_bits(value):
    return int.from_bytes(_pc_struct.pack("<f", value), "little")


def pc_srgb_case(rng):
    case = pc_case(rng, b"sRGB", pc_srgb)
    case["info"] = TP_INFO_PTR
    presets = case["presets"]
    presets.append((TP_INFO + 0x08, rng.choice((0, 0x800, 1, 4, 5, rng.getrandbits(32))), 4))
    gamma = rng.choice((0.45, 0.45455, 0.449995, 0.450005, 0.449994, 1.0, 0.0))
    presets.append((TP_PNG + 0x154, pc_float_bits(gamma) if rng.random() < 0.9 else rng.getrandbits(32), 4))
    for k in range(8):
        value = PC_SRGB[k] / 100000 + ((rng.randrange(40) - 20) * 1e-4 if rng.random() < 0.15 else 0)
        presets.append((TP_INFO + 0x80 + 4 * k, pc_float_bits(value), 4))
    return case


def pc_ztxt(rng, ct, depth, channels, num_palette):
    key = bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(10)))
    if rng.random() < 0.1:
        return key
    r = rng.randrange(10)
    if r == 0:
        return key + b"\0"
    if r == 1:
        return key + b"\0" + bytes([rng.randint(1, 255)]) + bytes(0x61 + rng.randrange(26)
                                                                  for _ in range(rng.choice((0, 1, 3, 40))))
    return key + b"\0\0" + bytes(rng.getrandbits(8) for _ in range(rng.choice((1, 5, 40, rng.randrange(300)))))


def pc_inflate(machine, ecx, args, h):
    z = args[0]

    def get(off):
        return int.from_bytes(machine.guest_read(z + off, 4), "little")
    next_in, avail_in, next_out, avail_out = get(0), get(4), get(0xc), get(0x10)
    used = min(avail_in, 1 + (h >> 8) % 40)
    made = min(avail_out, (h >> 16) % 50)
    if made:
        machine.guest_write(next_out, bytes((0x41 + (h >> 24) + k) & 0xFF for k in range(made)))
    machine.guest_write(z, (next_in + used).to_bytes(4, "little"))
    machine.guest_write(z + 4, (avail_in - used).to_bytes(4, "little"))
    machine.guest_write(z + 0xc, (next_out + made).to_bytes(4, "little"))
    machine.guest_write(z + 0x10, (avail_out - made).to_bytes(4, "little"))
    r = (h >> 32) % 20
    if r < 2:
        machine.guest_write(z + 0x18, (0 if (h >> 40) & 1 else PC_ERROR_MSG).to_bytes(4, "little"))
        return (-3 if r == 0 else -2) & 0xFFFFFFFF
    if avail_in == used and made == avail_out and (h >> 44) & 1:
        return 0  # the input used up with the buffer full: flushed, then the loop ends
    if r < 4 or avail_in == used:
        return 1
    return 0


PC_ZTXT_CALLEES = dict(PC_CALLEES)
PC_ZTXT_CALLEES.update({
    0x005AA4A0: (2, "cdecl", "probe", pc_inflate, lambda m, ecx, a: (a[0], a[1])),  # inflate
    0x005AA270: (1, "cdecl", "probe"),                                              # inflateReset
})


def pc_ztxt_case(rng):
    case = pc_case(rng, b"zTXt", pc_ztxt)
    case["presets"] += [(TP_PNG + 0x84, 0, 4),
                        (SCRATCH + 0x5000, int.from_bytes(b"inflate says no\0", "little"), 16),
                        (TP_INFO + 0x30, 0, 4), (TP_INFO + 0x34, 0, 4), (TP_INFO + 0x38, 0, 4)]
    return case


def pc_pcal(rng, ct, depth, channels, num_palette):
    out = bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(12))) + b"\0"
    out += rng.getrandbits(32).to_bytes(4, "big") + rng.getrandbits(32).to_bytes(4, "big")
    t = rng.getrandbits(8) if rng.random() < 0.15 else rng.randrange(4)
    n = (2, 3, 3, 4)[t] if t < 4 else rng.randrange(5)
    if rng.random() < 0.12:
        n = rng.randrange(6)
    out += bytes([t, n]) + bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(6)))
    for _ in range(n + (1 if rng.random() < 0.25 else 0)):
        out += b"\0" + bytes(0x30 + rng.randrange(10) for _ in range(rng.randrange(8)))
    if rng.random() < 0.25:
        out = out[:rng.randint(1, len(out))]
    return out


def pc_pcal_case(rng):
    case = pc_case(rng, b"pCAL", pc_pcal)
    case["presets"].append((TP_INFO + 0x08, rng.choice((0, 0x400, rng.getrandbits(32))), 4))
    return case


PC_STRINGS = SCRATCH + 0x6000


def pc_set_pcal_case(rng):
    presets = tp_png_struct(rng)
    for k in range(8):
        text = bytes(0x61 + rng.randrange(26) for _ in range(rng.randrange(30))) + b"\0"
        presets.append((PC_STRINGS + 0x80 * k, int.from_bytes(text, "little"), len(text)))
    n = rng.randrange(6)
    presets += [(PC_STRINGS + 0x800 + 4 * k, WORLD_BASE + PC_STRINGS + 0x100 + 0x80 * k, 4) for k in range(n)]
    return {"png": TP_PNG_PTR if rng.random() < 0.95 else 0, "info": TP_INFO_PTR if rng.random() < 0.95 else 0,
            "purpose": WORLD_BASE + PC_STRINGS, "x0": rng.getrandbits(32), "x1": rng.getrandbits(32),
            "type": rng.getrandbits(32), "n": n, "units": WORLD_BASE + PC_STRINGS + 0x80,
            "params": WORLD_BASE + PC_STRINGS + 0x800, "presets": presets}


SPECS += [
    Spec("png_handle_cHRM", 0x005abd00, "stdcall", zi_args(pc_chrm_case, "png", "info", "length"),
         presets=zi_presets, callees=PC_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    Spec("png_handle_sRGB", 0x005ac920, "stdcall", zi_args(pc_srgb_case, "png", "info", "length"),
         presets=zi_presets, callees=PC_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    Spec("png_handle_zTXt", 0x005aeec0, "stdcall", zi_args(pc_ztxt_case, "png", "info", "length"),
         presets=zi_presets, callees=PC_ZTXT_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    Spec("png_handle_pCAL", 0x005ae430, "stdcall", zi_args(pc_pcal_case, "png", "info", "length"),
         presets=zi_presets, callees=PC_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    Spec("png_set_pCAL", 0x005b1750, "stdcall",
         zi_args(pc_set_pcal_case, "png", "info", "purpose", "x0", "x1", "type", "n", "units", "params"),
         presets=zi_presets, callees=TP_CALLEES, eax_mask=0),
]


# -- png_read.cpp: png_read_info, png_read_row, png_read_image, png_read_end (libs-r7) --
#
# The chunk handlers are probed (they have their own specs and consume
# nothing here); the stream (ph_read) holds the rest of the signature (or a
# corrupted one) and chunk headers (length, name), ending with IDAT for
# png_read_info and with IEND for png_read_end (the IEND probe sets
# HAVE_IEND, as the handler does), with CRC bytes where png_crc_finish runs.
# png_read_row: its callees probed (png_read_start_row, png_read_finish_row,
# png_read_filter_row, png_do_read_transformations, png_do_read_interlace,
# png_combine_row, the read_row_fn callback at +0x190 through a probed
# address, inflate as for png_read_finish_row); png_crc_finish and
# png_memcpy_check run.

import zlib as _rd_zlib

RD_HANDLERS = (0x005AAB20, 0x005AAEA0, 0x005AB300, 0x005AD3B0, 0x005ABD00, 0x005AB470, 0x005AD860, 0x005AE070,
               0x005AE430, 0x005ADCB0, 0x005AB8B0, 0x005AC920, 0x005AED30, 0x005AE970, 0x005ACE60, 0x005AEEC0,
               0x005AF300)
RD_NAMES = (b"IHDR", b"PLTE", b"IEND", b"bKGD", b"cHRM", b"gAMA", b"hIST", b"oFFs", b"pCAL", b"pHYs", b"sBIT",
            b"sRGB", b"tEXt", b"tIME", b"tRNS", b"zTXt", b"abCd", b"IDAT")
RD_ROW_CALLBACK = 0x005A5020   # png_get_io_ptr: only reached here through read_row_fn


def rd_set_iend(machine, ecx, args, h):
    png = args[0]
    mode = int.from_bytes(machine.guest_read(png + 0x60, 4), "little")
    machine.guest_write(png + 0x60, (mode | 0x10).to_bytes(4, "little"))
    return None


RD_CALLEES = dict(PH_CALLEES)
for _rd_address in RD_HANDLERS:
    RD_CALLEES[_rd_address] = (3, "cdecl", "probe")
RD_CALLEES[0x005AB300] = (3, "cdecl", "probe", rd_set_iend)


def rd_chunks(rng, last, crcs=False):
    out = bytearray()
    for _ in range(rng.randrange(6)):
        name = rng.choice(RD_NAMES[:-1]) if rng.random() < 0.9 else bytes(rng.getrandbits(8) for _ in range(4))
        if name == last:
            continue
        if name == b"IDAT" and crcs:
            out += rng.choice((0, 0, 1, rng.getrandbits(32))).to_bytes(4, "big") + name
            out += bytes(rng.getrandbits(8) for _ in range(4))
            continue
        out += rng.getrandbits(32).to_bytes(4, "big") + name
    if crcs and rng.random() < 0.3:  # an empty IDAT right after the image data
        out += bytes(4) + b"IDAT" + bytes(rng.getrandbits(8) for _ in range(4))
    out += rng.choice((0, 1, 300, rng.getrandbits(32))).to_bytes(4, "big") + last
    return bytes(out)


def rd_info_case(rng):
    presets = tp_png_struct(rng)
    checked = rng.choice((0, 0, 1, 3, 4, 5, 7, 8, rng.getrandbits(8)))
    signature = bytearray(b"\x89PNG\r\n\x1a\n")
    if rng.random() < 0.3:
        signature[rng.randrange(8)] ^= 1 << rng.randrange(8)
    stream = bytes(signature[min(checked, 8):]) + rd_chunks(rng, b"IDAT") + bytes(16)
    presets += [(TP_PNG + 0x124, checked, 1), (TP_INFO + 0x20, int.from_bytes(bytes(signature), "little"), 8),
                (TP_PNG + 0x60, rng.choice((0, 1, 3, 1, rng.getrandbits(32))), 4),
                (TP_PNG + 0x11e, rng.choice((0, 2, 3, 3, 6)), 1),
                (TP_PNG + 0x114, int.from_bytes(b"IHDR", "little"), 4),
                (PH_CURSOR, 0, 4), (PH_STREAM, int.from_bytes(stream, "little"), len(stream))]
    return {"png": TP_PNG_PTR, "info": TP_INFO_PTR, "presets": presets}


def rd_end_case(rng):
    presets = tp_png_struct(rng)
    stream = bytes(rng.getrandbits(8) for _ in range(4)) + rd_chunks(rng, b"IEND", crcs=True) + bytes(16)
    presets += [(TP_PNG + 0x60, rng.choice((5, 7, 13, 15, rng.getrandbits(32) & ~0x10)), 4),
                (TP_PNG + 0x114, int.from_bytes(b"IDAT", "little"), 4),
                (PH_CURSOR, 0, 4), (PH_STREAM, int.from_bytes(stream, "little"), len(stream))]
    return {"png": TP_PNG_PTR, "info": TP_INFO_PTR, "presets": presets}


def rd_inflate(machine, ecx, args, h):
    """inflate for png_read_row: consumes input, writes up to avail_out
    bytes, returns Z_OK (mostly), Z_STREAM_END or an error."""
    z = args[0]

    def get(off):
        return int.from_bytes(machine.guest_read(z + off, 4), "little")
    next_in, avail_in, next_out, avail_out = get(0), get(4), get(0xc), get(0x10)
    used = min(avail_in, (h >> 8) % 64)
    made = min(avail_out, (h >> 16) % 3 * ((h >> 18) % 300))
    if made:
        machine.guest_write(next_out, bytes((h + 7 * k) & 0xFF for k in range(made)))
    machine.guest_write(z, (next_in + used).to_bytes(4, "little"))
    machine.guest_write(z + 4, (avail_in - used).to_bytes(4, "little"))
    machine.guest_write(z + 0xc, (next_out + made).to_bytes(4, "little"))
    machine.guest_write(z + 0x10, (avail_out - made).to_bytes(4, "little"))
    r = (h >> 32) % 24
    if r == 0:
        machine.guest_write(z + 0x18, (0 if (h >> 40) & 1 else PRF_ERROR_MSG).to_bytes(4, "little"))
        return 0xFFFFFFFD
    return 1 if r < 3 else 0


RD_ROW_CALLEES = dict(PRF_CALLEES)
RD_ROW_CALLEES.update({
    0x005AA4A0: (2, "cdecl", "probe", rd_inflate, lambda m, ecx, a: (a[0], a[1])),  # inflate
    0x005B01C0: (1, "cdecl", "probe"),   # png_read_start_row
    0x005AFE20: (1, "cdecl", "probe"),   # png_read_finish_row
    0x005AFC40: (5, "cdecl", "probe"),   # png_read_filter_row
    0x005A6C30: (1, "cdecl", "probe"),   # png_do_read_transformations
    0x005AF7F0: (4, "cdecl", "probe"),   # png_do_read_interlace
    0x005AF4D0: (3, "cdecl", "probe"),   # png_combine_row
    RD_ROW_CALLBACK: (3, "cdecl", "probe"),
})


def rd_row_case(rng):
    case = prf_rows(rng)
    presets = case["presets"]
    presets += [
        (TP_PNG + 0x64, rng.getrandbits(32) & ~0x60 | rng.choice((0x40, 0x40, 0x40, 0, 0x60)), 4),
        (TP_PNG + 0x68, rng.choice((0, 2, 2, rng.getrandbits(32))), 4),
        (TP_PNG + 0x60, rng.choice((4, 5, 7, 0, rng.getrandbits(32))), 4),
        (TP_PNG + 0x11c, rng.choice((0, 1, 2, 3, 4, 5, 6, rng.randrange(256))), 1),
        (TP_PNG + 0xc0, rng.choice((1, 2, 3, 4, 5, 6, rng.randrange(300))), 4),
        (TP_PNG + 0xdc, rng.randrange(16), 4),
        (TP_PNG + 0xd4, rng.choice((1, 2, 5, 40, rng.randrange(0x200))), 4),
        (TP_PNG + 0xd0, rng.randrange(0x200), 4),
        (TP_PNG + 0xd8, rng.randrange(0x100), 4),
        (TP_PNG + 0xe4, WORLD_BASE + SCRATCH + 0xA000, 4),
        (TP_PNG + 0x190, rng.choice((0, RD_ROW_CALLBACK)), 4),
    ]
    row = rng.choice((0, WORLD_BASE + SCRATCH + 0xC000))
    dsp = rng.choice((0, WORLD_BASE + SCRATCH + 0xD000))
    return {"png": TP_PNG_PTR, "row": row, "dsp": dsp, "presets": presets}


def rd_image_case(rng):
    presets = tp_png_struct(rng)
    height = rng.choice((0, 1, 2, 5, rng.randrange(20)))
    presets += [(TP_PNG + 0xc4, height, 4), (TP_PNG + 0x11b, rng.choice((0, 1, 1)), 1),
                (TP_PNG + 0x68, rng.getrandbits(32), 4)]
    presets += [(SCRATCH + 0xE000 + 4 * k, WORLD_BASE + SCRATCH + 0x100 * k, 4) for k in range(20)]
    return {"png": TP_PNG_PTR, "image": WORLD_BASE + SCRATCH + 0xE000, "presets": presets}


SPECS += [
    Spec("png_read_info", 0x005a5180, "stdcall", zi_args(rd_info_case, "png", "info"), presets=zi_presets,
         callees=RD_CALLEES, eax_mask=0, max_cases=4000, case_scale=2),
    Spec("png_read_end", 0x005a58f0, "stdcall", zi_args(rd_end_case, "png", "info"), presets=zi_presets,
         callees=RD_CALLEES, eax_mask=0, max_cases=4000, case_scale=2),
    Spec("png_read_row", 0x005a5440, "stdcall", zi_args(rd_row_case, "png", "row", "dsp"), presets=zi_presets,
         callees=RD_ROW_CALLEES, eax_mask=0, max_cases=6000, case_scale=3),
    Spec("png_read_image", 0x005a5890, "stdcall", zi_args(rd_image_case, "png", "image"), presets=zi_presets,
         callees={0x005A5440: (3, "cdecl", "probe")}, eax_mask=0),
]


# -- paintlib2.cpp: CTextException's constructor, CPNGDecoder, CFileSource (libs-r7) --
# The object at world 0; the text / path in scratch slot 0. SetErrorMode
# (only CTextException's constructor calls it) gets an API probe here; the
# file functions' APIs have theirs in emu.py. CFileSource::Open's catch
# block (0x5a9d59..0x5a9d8a: Attach throwing, which it doesn't: the game's
# operator new returns null, then the copy faults) is exempt.

import emu as _pl_emu

_pl_emu.API_HANDLERS.setdefault("SetErrorMode", (1, _pl_emu._api_success("SetErrorMode", 0x5E000020)))

PL2_TEXT = SCRATCH


def pl2_text(rng, pool, args):
    text = bytes(0x41 + rng.randrange(26) for _ in range(rng.choice((0, 1, 5, rng.randrange(60))))) + b"\0"
    return [(PL2_TEXT, int.from_bytes(text, "little"), len(text))]


def pl2_source(rng, pool, args):
    """A file source: data / cursor / name null or set, handles null or not."""
    fields = pl2_text(rng, pool, args)
    fields += [(0x04, rng.choice((0, WORLD_BASE + SCRATCH + 0x800)), 4),
               (0x08, rng.choice((0, WORLD_BASE + SCRATCH + 0x900)), 4),
               (0x0c, rng.choice((0, WORLD_BASE + SCRATCH + 0xA00)), 4),
               (0x18, rng.choice((0, 0, rng.getrandbits(32))), 4),
               (0x1c, rng.choice((0, rng.getrandbits(32))), 4)]
    return fields


PL2_TEXT_ARG = one_of(WORLD_BASE + PL2_TEXT)
SPECS += [
    Spec("CTextException_Construct", 0x005a4230, "thiscall", [anything, PL2_TEXT_ARG], presets=pl2_text),
    Spec("CPNGDecoder_Construct", 0x005a45c0, "thiscall", []),
    # (cover_until: 0x5a4610 is PaintLib's PNG read callback, a function start
    # missing from the lists.)
    Spec("CPNGDecoder_Destroy", 0x005a4600, "thiscall", [], presets=pl_trace_global, eax_mask=0,
         cover_until=0x005a4610),
    Spec("CPNGDecoder_DeletingDestructor", 0x005a45e0, "thiscall", [one_of(0, 1, 2, 3, 0xFFFFFFFF)],
         presets=pl_trace_global),
    Spec("CFileSource_Construct", 0x005a9b90, "thiscall", []),
    Spec("CFileSource_Destroy", 0x005a9bd0, "thiscall", [], presets=pl2_source, eax_mask=0),
    Spec("CFileSource_DeletingDestructor", 0x005a9bb0, "thiscall", [one_of(0, 1, 2, 3)], presets=pl2_source),
    Spec("CFileSource_Close", 0x005a9de0, "thiscall", [], presets=pl2_source),
    Spec("CFileSource_Open", 0x005a9c60, "thiscall", [PL2_TEXT_ARG], presets=pl2_source,
         exempt_blocks=(0x005a9d59, 0x005a9d60, 0x005a9d67, 0x005a9d71, 0x005a9d78, 0x005a9d7f, 0x005a9d86)),
]


# -- png_rtran.cpp: png_do_read_transformations (libs-r7) -------------------------
# Every row transformation is probed (they have their own specs; do_gamma
# and do_background are still the original's); the user transform callback
# goes through a probed address; png_do_chop (inlined) runs on a row in
# scratch. The dither probe's effect sets row_info.rowbytes to 0 now and
# then (the error path).

RT_ROW_CALLBACK = 0x005A5020   # png_get_io_ptr: only reached here through read_user_transform_fn


def rt_dither(machine, ecx, args, h):
    if h % 5 == 0:
        machine.guest_write(args[0] + 4, bytes(4))
    return None


RT_CALLEES = dict(TP_CALLEES)
RT_CALLEES.update({
    0x005A8CF0: (5, "cdecl", "probe"), 0x005A8F20: (3, "cdecl", "probe"), 0x005A5F10: (3, "cdecl", "probe"),
    0x005A77B0: (2, "cdecl", "probe"), 0x005A7900: (12, "cdecl", "probe"), 0x005A8900: (5, "cdecl", "probe"),
    0x005A92B0: (4, "cdecl", "probe", rt_dither), 0x005A5E60: (2, "cdecl", "probe"),
    0x005A7160: (3, "cdecl", "probe"), 0x005A7030: (2, "cdecl", "probe"), 0x005A6120: (2, "cdecl", "probe"),
    0x005A5EC0: (2, "cdecl", "probe"), 0x005A7550: (4, "cdecl", "probe"), 0x005A7440: (2, "cdecl", "probe"),
    0x005A7340: (2, "cdecl", "probe"), 0x005A5E90: (2, "cdecl", "probe"), RT_ROW_CALLBACK: (3, "cdecl", "probe"),
})


def rt_presets(rng, pool, args):
    presets = tp_png_struct(rng)
    bits = rng.getrandbits(21)
    if rng.random() < 0.5:
        bits &= rng.getrandbits(21)
    presets += [
        (TP_PNG + 0x68, bits, 4),
        (TP_PNG + 0x64, rng.getrandbits(32) & ~0x20000 | rng.choice((0, 0x20000)), 4),
        (TP_PNG + 0xe4, 0 if rng.random() < 0.05 else WORLD_BASE + SCRATCH + 0x9000, 4),
        (TP_PNG + 0xf8, rng.choice((0, 1, 5, rng.randrange(100))), 4),
        (TP_PNG + 0x100, rng.choice((0, 2, 3, 4, 6, rng.getrandbits(8))), 1),
        (TP_PNG + 0x101, rng.choice((16, 16, 8, 1, rng.getrandbits(8))), 1),
        (TP_PNG + 0x102, rng.choice((1, 2, 3, 4, rng.randrange(8))), 1),
        (TP_PNG + 0x112, rng.choice((0, 0, 1, rng.getrandbits(16))), 2),
        (TP_PNG + 0x11e, rng.choice((0, 2, 3, 4, 6, rng.getrandbits(8))), 1),
        (TP_PNG + 0x54, rng.choice((0, RT_ROW_CALLBACK)), 4),
        (TP_PNG + 0xdc, rng.getrandbits(32), 4),
        (TP_PNG + 0x11c, rng.getrandbits(8), 1),
    ]
    return presets


SPECS += [
    tp_spec("png_do_read_transformations", 0x005a6c30, [TP_PNG_ARG], presets=rt_presets, callees=RT_CALLEES,
            eax_mask=0, max_cases=4000, case_scale=2),
]


# -- png_rtran.cpp: png_do_gamma (libs-r7) ---------------------------------------
# The 8-bit table in TP_TABLES (or none), the 16-bit table: 256 row pointers
# at TP_TABLES + 0x1000 (or none), each to one of 16 rows of 256 entries;
# gamma_shift 0..8 or any (the hardware masks it).
GM_ROWS = TP_TABLES + 0x1000
GM_DATA = TP_TABLES + 0x2000


def gm_presets(rng, pool, args):
    presets = tp_row_info(rng, pool, args)
    presets += [(GM_ROWS + 4 * k, WORLD_BASE + GM_DATA + 0x200 * (k % 16), 4) for k in range(256)]
    return presets


SPECS += [
    tp_row_spec("png_do_gamma", 0x005a8900,
                [one_of(0, TP_TABLES_PTR, TP_TABLES_PTR), one_of(0, WORLD_BASE + GM_ROWS, WORLD_BASE + GM_ROWS),
                 lambda rng, pool: rng.choice((0, 1, 4, 7, 8, rng.getrandbits(32)))],
                presets=gm_presets),
]



# -- png_gamma.cpp / png_background.cpp (round c7; specs t7) ----------------------
# png_build_gamma_table: malloc is probed (png_malloc runs): null for an
# array of more than 128 rows (shift 0: 65536 pow calls per table, too slow
# here; the in-process test PngGamma covers it) and one call in 64, else
# its own 0x400-byte block (by the call's position). The shift is mostly 8
# (one row), now and then 4..7; the clamps (sBIT 0, > 16, < 8, 16-to-8 at
# least 5) are reached. Gammas as in the in-process test: exact-product
# pairs (g = 1 or 2: every entry at a rounding edge), values a few ulps
# off, random ones. Positive finite ones only: pow's error paths (0, a
# negative, infinite or NaN gamma, an underflow) set errno through the CRT's
# per-thread data (TlsGetValue, not emulated); the in-process tests PngGamma
# have them.
PG_BLOCKS = SCRATCH + 0x30000
PG_GAMMAS = (0.45455, 0.45, 1 / 2.2, 2.2, 1.0, 0.5, 2.0, 0.25, 4.0, 1.7, 0.8, 1.25, 0.1, 3.0)
PG_PAIRS = ((0.5, 2.0), (2.0, 0.5), (1.0, 1.0), (0.25, 4.0), (0.5, 1.0), (1.0, 2.0), (4.0, 0.5), (2.0, 2.0))


def pg_malloc(machine, ecx, args, h):
    if args[0] > 0x200 or h % 64 == 0:
        return 0
    return WORLD_BASE + PG_BLOCKS + (len(machine.probe_calls) % 64) * 0x400


PG_CALLEES = dict(TP_CALLEES)
PG_CALLEES[0x00621784] = (1, "cdecl", "probe", pg_malloc)


def pg_gamma_bits(rng):
    r = rng.randrange(10)
    base = rng.choice(PG_GAMMAS)
    if r < 5:
        return pc_float_bits(base)
    if r < 7:
        return (pc_float_bits(base) + rng.randint(-3, 3)) & 0xFFFFFFFF
    return pc_float_bits(rng.uniform(0.05, 5.0))


def pg_gamma_pair(rng, gamma=0x154, screen=0x158):
    if rng.random() < 0.5:
        a, b = rng.choice(PG_PAIRS)
        return [(TP_PNG + gamma, pc_float_bits(a), 4), (TP_PNG + screen, pc_float_bits(b), 4)]
    return [(TP_PNG + gamma, pg_gamma_bits(rng), 4), (TP_PNG + screen, pg_gamma_bits(rng), 4)]


def pg_table_presets(rng, pool, args):
    presets = tp_png_struct(rng)
    depth = rng.choice((1, 2, 4, 8, 16, 16, 16)) if rng.random() < 0.9 else rng.getrandbits(8)
    colour = rng.choice((0, 2, 3, 4, 6)) if rng.random() < 0.9 else rng.getrandbits(8)
    flags = rng.getrandbits(32) & ~0x480 | rng.choice((0, 0x80)) | rng.choice((0, 0x400))
    r = rng.random()
    if r < 0.6:
        sig = 8                                  # shift 8
    elif r < 0.75:
        sig = rng.choice((9, 10, 11, 12))        # shift 7..4
    elif r < 0.85:
        sig = rng.choice((0, 17, 40, 255))       # shift 0 (the array's malloc fails)
    else:
        sig = rng.randrange(8)                   # clamped to 8
    sigs = [sig if rng.random() < 0.5 else rng.randrange(sig + 1) for _ in range(3)]
    presets += [(TP_PNG + 0x11f, depth, 1), (TP_PNG + 0x11e, colour, 1), (TP_PNG + 0x68, flags, 4),
                (TP_PNG + 0x174, sigs[0], 1), (TP_PNG + 0x175, sigs[1], 1), (TP_PNG + 0x176, sigs[2], 1),
                (TP_PNG + 0x177, sig, 1)]
    presets += pg_gamma_pair(rng)
    return presets


# png_init_read_transformations: png_build_gamma_table is probed (its effect
# points the three 8-bit tables at 64K-entry tables in the world, as the
# background's 16-bit words index them); the palette at TP_TABLES, its tRNS
# bytes at +0x400 or overlapping the palette (the original reads them
# again per channel), mostly 0 or 0xff; background gammas near the 0.05
# threshold now and then; gammas positive and depths not a multiple of 32
# (m = 0: pow(inf) sets errno, see above).
PI_PALETTE = TP_TABLES
PI_TRANS = TP_TABLES + 0x400
PI_WIDE = (SCRATCH + 0x30000, SCRATCH + 0x40000, SCRATCH + 0x50000)


def pi_build(machine, ecx, args, h):
    for k, table in enumerate(PI_WIDE):
        machine.guest_write(args[0] + 0x15c + 4 * k, (WORLD_BASE + table).to_bytes(4, "little"))
    return None


PI_CALLEES = dict(TP_CALLEES)
PI_CALLEES[0x005A93D0] = (1, "cdecl", "probe", pi_build)   # png_build_gamma_table
PI_EDGES = (1 / 1.05, 1 / 0.95, 1 / 1.0499999, 1 / 0.9500001)


def pi_presets(rng, pool, args):
    presets = tp_png_struct(rng)
    flags = rng.getrandbits(32)
    for bit in (0x8, 0x80, 0x100, 0x1000, 0x2000, 0x80000):
        flags = flags | bit if rng.random() < 0.5 else flags & ~bit
    colour = rng.choice((0, 2, 3, 3, 4, 6)) if rng.random() < 0.92 else rng.getrandbits(8)
    depth = rng.choice((1, 2, 4, 8, 16)) if rng.random() < 0.9 else rng.choice((3, 5, 7, 9, 12, 15, 31, 33, 40))
    trans = PI_TRANS if rng.random() < 0.85 else PI_PALETTE + rng.randrange(6)
    gamma_type = rng.randrange(4) if rng.random() < 0.9 else rng.getrandbits(8)
    presets += [(TP_PNG + 0x68, flags, 4), (TP_PNG + 0x11e, colour, 1), (TP_PNG + 0x11f, depth, 1),
                (TP_PNG + 0x10c, WORLD_BASE + PI_PALETTE, 4), (TP_PNG + 0x180, WORLD_BASE + trans, 4),
                (TP_PNG + 0x110, rng.randrange(4) if rng.random() < 0.25 else rng.randrange(301), 2),
                (TP_PNG + 0x112, rng.randrange(4) if rng.random() < 0.25 else rng.randrange(301), 2),
                (TP_PNG + 0x128, gamma_type, 1), (TP_PNG + 0x12c, pg_gamma_bits(rng), 4)]
    presets += [(PI_TRANS + k, rng.choice((0, 0xFF, rng.getrandbits(8), rng.getrandbits(8))), 1)
                for k in range(300)]
    presets += pg_gamma_pair(rng)
    if rng.random() < 0.25:
        edge = (pc_float_bits(rng.choice(PI_EDGES)) + rng.randint(-2, 2)) & 0xFFFFFFFF
        presets += [(TP_PNG + 0x158, pc_float_bits(1.0), 4), (TP_PNG + (0x154 if gamma_type == 2 else 0x12c), edge, 4)]
    if rng.random() < 0.5:
        limit = 1 << (depth & 15) if depth < 16 else 0x10000
        presets += [(TP_PNG + 0x132 + 2 * k, rng.randrange(limit), 2) for k in range(4)]
    presets.append((TP_PNG + 0x130, rng.getrandbits(8), 1))
    presets += [(TP_PNG + 0x174 + k, rng.choice((8, 5, 1, 0, 9, rng.getrandbits(8))), 1) for k in range(3)]
    return presets


# png_do_background: the row info and tRNS colour as for the other row
# transformations (tp_row_info: the colour matches pixels of the row half
# the time), the background at TP_COLOUR + 0x10, background_1 at + 0x20;
# alpha samples planted as 0 or opaque; the three 8-bit tables in
# TP_TABLES, the 16-bit ones the 256 row pointers of png_do_gamma's spec;
# each table, the tRNS colour and the background null now and then; shifts
# 0..8 or any.
def pb_presets(rng, pool, args):
    presets = gm_presets(rng, pool, args)
    values = {offset: value for offset, value, size in presets if offset in (TP_ROW_INFO, TP_ROW_INFO + 8,
                                                                                TP_ROW_INFO + 9)}
    width, colour, depth = values[TP_ROW_INFO], values[TP_ROW_INFO + 8], values[TP_ROW_INFO + 9]
    if args[2] == 0 and not colour & 4:  # no tRNS colour: only valid for alpha types
        colour = rng.choice((4, 6, 6, 5, 7))
        presets.append((TP_ROW_INFO + 8, colour, 1))
    if colour in (4, 6) and depth in (8, 16):
        size = depth // 8
        samples = 2 if colour == 4 else 4
        for k in range(width):
            if rng.random() < 0.6:
                alpha = rng.choice((0, (1 << depth) - 1))
                presets.append((TP_ROW + (k * samples + samples - 1) * size, alpha, size))
    return presets


def pb_pointer(address, null=0.2):
    return lambda rng, pool: 0 if rng.random() < null else address


SPECS += [
    tp_spec("png_build_gamma_table", 0x005a93d0, [TP_PNG_ARG], presets=pg_table_presets, callees=PG_CALLEES,
            eax_mask=0, max_cases=400),
    # 0x5a6420 is dead: the palette path's switch on background_gamma_type
    # (case 2, "file") is only reached after type 2 branched off at 0x5a6380.
    tp_spec("png_init_read_transformations", 0x005a6220, [TP_PNG_ARG], presets=pi_presets, callees=PI_CALLEES,
            eax_mask=0, max_cases=3000, exempt_blocks=(0x005a6420,)),
    tp_row_spec("png_do_background", 0x005a7900,
                [pb_pointer(TP_COLOUR_PTR, 0.1), pb_pointer(TP_COLOUR_PTR + 0x10, 0.05), one_of(TP_COLOUR_PTR + 0x20),
                 pb_pointer(TP_TABLES_PTR), pb_pointer(TP_TABLES_PTR + 0x100), pb_pointer(TP_TABLES_PTR + 0x200),
                 pb_pointer(WORLD_BASE + GM_ROWS), pb_pointer(WORLD_BASE + GM_ROWS), pb_pointer(WORLD_BASE + GM_ROWS),
                 lambda rng, pool: rng.choice((0, 1, 4, 7, 8, rng.randrange(9), rng.getrandbits(32)))],
                presets=pb_presets),
]

# -- small-r9: Dawson's ExceptionHandler.cpp helpers (exception_handler.cpp) --
EXCEPTION_HANDLER_CODES = (0x40010005, 0x40010008, 0x80000002, 0x80000003, 0xC0000005, 0xC0000006, 0xC0000017,
                           0xC000001D, 0xC0000025, 0xC0000026, 0xC000008C, 0xC000008D, 0xC000008E, 0xC000008F,
                           0xC0000090, 0xC0000091, 0xC0000092, 0xC0000093, 0xC0000094, 0xC0000095, 0xC0000096,
                           0xC00000FD, 0xC0000142, 0xE06D7363)


def exception_handler_code(rng, pool) -> int:
    if rng.random() < 0.2:
        return rng.getrandbits(32)
    return (rng.choice(EXCEPTION_HANDLER_CODES) + rng.choice((0, 0, 0, 1, -1))) & 0xFFFFFFFF


def exception_handler_path(rng, pool, args):
    """A path at STRING_TEXT (args[0] points at it): letters and backslashes."""
    length = rng.randrange(40)
    fields = [(STRING_TEXT + i, ord("\\") if rng.random() < 0.2 else rng.randint(0x21, 0x7e), 1)
              for i in range(length)]
    return fields + [(STRING_TEXT + length, 0, 1)]


SPECS += [
    Spec("Win32_GetExceptionDescription", 0x0061c2c0, "fastcall", [exception_handler_code, anything]),
    Spec("Win32_GetFilePart", 0x0061c4a0, "fastcall", [one_of(STRING_TEXT_PTR), anything],
         presets=exception_handler_path),
]

# -- libs-r10: Dawson's crash report (exception_report.cpp) ------------------
# Its Windows calls go to the API probes of libs-r10 (wvsprintfA/wsprintfA
# format like USER32, lstrlenA/lstrcpyA, WriteFile by contents, ...). The
# blocks of the __except handlers (ShowModuleInfo's module read, the code
# bytes and the stack dump of RecordExceptionInfo) only run for a fault,
# which the emulator doesn't dispatch: exempt here, run by the in-process
# ExceptionReport_MatchOriginal (faulting e_lfanew, unreadable code bytes,
# a dump below the committed stack).
CR_FORMAT = 0x01E60000   # world offsets
CR_TEXT = 0x01E60100
CR_OUTPUT = 0x01E61000
CR_MODULE = 0x01E62000
CR_POINTERS = 0x01E64000
CR_RECORD = 0x01E64100
CR_CONTEXT = 0x01E64200
CR_CODE = 0x01E66000
CR_STACK = 0x01E68000
CR_MESSAGE = 0x01E6C000
CR_TEB_STACK_BASE = 0x00300004   # emu.TEB_BASE + 4: NT_TIB::StackBase (fs:[4])
CR_WRITTEN = 0x007e9224          # g_crashReportWritten
CR_FORMATS = (b"%s|%d|%08x|%c|%u|%-5s|%%", b"%04x:%08x %5d %-3c", b"plain text\r\n", b"%s, %d.", b"%02x ")


def cr_text_fields(offset, text):
    return [(offset + i, b, 1) for i, b in enumerate(text)] + [(offset + len(text), 0, 1)]


def cr_hprintf_presets(rng, pool, args):
    text = bytes(rng.choice(b"abc XYZ") for _ in range(rng.randrange(12)))
    return cr_text_fields(CR_FORMAT, rng.choice(CR_FORMATS)) + cr_text_fields(CR_TEXT, text)


def cr_module_presets(rng, pool, args):
    """A module at CR_MODULE: MZ (mostly), e_lfanew inside the block, PE
    (mostly), a random time stamp."""
    fields = []
    if rng.random() < 0.8:
        fields += [(CR_MODULE, 0x5A4D, 2)]
    lfanew = 0x40 + 8 * rng.randrange(64)
    fields += [(CR_MODULE + 0x3c, lfanew, 4)]
    if rng.random() < 0.8:
        fields += [(CR_MODULE + lfanew, 0x4550, 4)]
    return fields


def cr_exception_presets(rng, pool, args):
    """EXCEPTION_POINTERS at CR_POINTERS: a record (mostly an access
    violation with 0..3 parameters) and a context whose EIP points at code
    bytes and ESP at a stack in the world."""
    code = rng.choice((0xC0000005, 0xC0000005, 0xC0000094, 0xE06D7363, rng.getrandbits(32)))
    fields = [(CR_POINTERS, WORLD_BASE + CR_RECORD, 4), (CR_POINTERS + 4, WORLD_BASE + CR_CONTEXT, 4),
              (CR_RECORD, code, 4), (CR_RECORD + 0x10, rng.choice((0, 1, 2, 2, 3)), 4),
              (CR_RECORD + 0x14, rng.choice((0, 1, rng.getrandbits(32))), 4),
              (CR_CONTEXT + 0xb8, WORLD_BASE + CR_CODE + rng.randrange(0x100), 4),
              (CR_CONTEXT + 0xc4, WORLD_BASE + CR_STACK + 4 * rng.randrange(0x100) + rng.randrange(4), 4)]
    text = bytes(rng.choice(b"CLogicThread ") for _ in range(rng.randrange(16)))
    return fields + cr_text_fields(CR_MESSAGE, text)


def cr_exception_globals(rng, pool, args):
    """g_crashReportWritten (mostly 0) and the thread's stack base: above the
    context's ESP by 0..0x2400 bytes (the dump is cut at 0x800 dwords), at
    it or below it."""
    esp = WORLD_BASE + CR_STACK + 0x400
    base = rng.choice((esp + rng.randrange(0x40), esp + rng.randrange(0x2400), esp + 0x3000, esp - 4, 0))
    return [(CR_WRITTEN, 1 if rng.random() < 0.1 else 0, 4), (CR_TEB_STACK_BASE, base, 4)]


def cr_exception_presets_fixed_esp(rng, pool, args):
    fields = cr_exception_presets(rng, pool, args)
    return [f for f in fields if f[0] != CR_CONTEXT + 0xc4] + [(CR_CONTEXT + 0xc4, WORLD_BASE + CR_STACK + 0x400, 4)]


SPECS += [
    Spec("Win32_hprintf", 0x0061be90, "stdcall",
         [anything, one_of(WORLD_BASE + CR_FORMAT), one_of(WORLD_BASE + CR_TEXT), anything, anything, anything,
          anything, one_of(WORLD_BASE + CR_TEXT)], presets=cr_hprintf_presets, eax_mask=0),
    Spec("Win32_PrintTime", 0x0061c110, "fastcall",
         [one_of(WORLD_BASE + CR_OUTPUT), anything, anything, anything], eax_mask=0),
    Spec("Win32_ShowModuleInfo", 0x0061bf80, "fastcall", [anything, one_of(WORLD_BASE + CR_MODULE)],
         presets=cr_module_presets, eax_mask=0,
         exempt_blocks=(0x0061c0e6, 0x0061c0ec)),  # the __except filter and handler
    Spec("Win32_RecordSystemInformation", 0x0061c1b0, "fastcall", [anything], eax_mask=0),
    # The walk ends in 32,768 failing VirtualQuery calls above 0x80000000.
    Spec("Win32_RecordModuleList", 0x0061bee0, "fastcall", [anything], eax_mask=0, max_cases=24),
    Spec("Win32_RecordExceptionInfo", 0x0061b990, "stdcall",
         [one_of(WORLD_BASE + CR_POINTERS), one_of(WORLD_BASE + CR_MESSAGE)],
         presets=cr_exception_presets_fixed_esp, globals=cr_exception_globals, max_cases=60,
         # the __except filters and handlers of the code bytes and the stack
         # dump; and 0x61bd80 / 0x61bdbf, the negative branch of the signed
         # `count % 8` (the count only grows from 0: dead)
         exempt_blocks=(0x0061bca3, 0x0061bca9, 0x0061be47, 0x0061be4d, 0x0061bd80, 0x0061bdbf)),
]

# -- libs-r11: PaintLib's CPicDecoder::MakeBmp (thirdparty/paintlib_make_bmp.cpp) --
# The decoder at world +0 with the fake vtable; DoDecode (slot 0xc) is a
# probe whose effect sometimes allocates a palette (a world block).

def pmb_do_decode_effect(machine, ecx, args, h):
    if h & 1:
        machine.guest_write(ecx + 0xc, struct.pack("<I", WORLD_BASE + 0x3000 + ((h >> 4) & 0xff0)))


SPECS += [
    Spec("CPicDecoder_MakeBmp", 0x005a4ba0, "thiscall", [anything, anything, anything], eax_mask=0,
         presets=lambda rng, pool, args: [(0, FAKE_VTABLE, 4)], virtuals={0xc: 0},
         virtual_effects={0xc: pmb_do_decode_effect},
         # the catch (...) 0x5a4c14: only reachable by a C++ exception from DoDecode
         exempt_blocks=(0x005a4c14, 0x005a4c23, 0x005a4c2c)),
]


# -- libs-r13: CPicDecoder::raiseError (paintlib_errors.cpp) --
# The text in scratch slot 0 (sometimes with "%%"), the trace level random
# in sign, the trace file name null or a world string. sprintf and
# CTextException's constructor run as code; fopen / fprintf / fclose are
# probes (fprintf's message, on the stack, recorded by contents); the
# throw is compared with the object's 12 bytes (its text copy comes from
# the emulator's heap alike).
PLR_NAME = SCRATCH + 0x200


def plr_text(rng, pool, args):
    pieces = [bytes(0x20 + rng.randrange(95) for _ in range(rng.randrange(12))) for _ in range(rng.randrange(6))]
    text = b"%%".join(p.replace(b"%", b".") for p in pieces)[:200] + b"\0"
    name = b"trace.txt\0"
    return [(PL2_TEXT, int.from_bytes(text, "little"), len(text)),
            (PLR_NAME, int.from_bytes(name, "little"), len(name))]


def plr_globals(rng, pool, args):
    return [(0x007E8BB8, rng.choice([0, 1, 2, 0xFFFFFFFF, 0xFFFFFFFE]), 4),
            (0x007E8BBC, 0 if rng.random() < 0.25 else WORLD_BASE + PLR_NAME, 4)]


def plr_record_text(m, ecx, args):
    return (args[0], m.guest_read(args[1], 256).split(b"\0", 1)[0])


SPECS += [
    Spec("CPicDecoder_raiseError", 0x005a4c40, "cdecl", [anything, PL2_TEXT_ARG],
         presets=plr_text, globals=plr_globals, thrown_object=((0, 12),),
         callees={0x00621543: (2, "cdecl", lambda h: 0 if h % 4 == 0 else 0x5E0F0000),
                  0x006214d6: (2, "cdecl", "probe", None, plr_record_text),
                  0x00621459: (1, "cdecl", "probe")}),
]


# -- b2-part2: PaintLib functions Ghidra missed (paintlib2.cpp,
# paintlib_errors.cpp). The copy constructor: the source at world 0x200
# with the fake vtable (slot 1 GetCode, slot 2 GetText returning the text in
# scratch slot 0). The PNG read callback: png_ptr at world 0 (io_ptr +0x5c
# -> a CDataSource at world 0x200: +4 up to 0x120 bytes past +8, size up
# to 0x120 or negative), data in scratch slot 1, length up to 0x40; the
# end-of-file throw compared with the object's 12 bytes. The PNG error
# callback: raiseError probed as a throw.
PLC_SOURCE = 0x200


def plc_copy_source(rng, pool, args):
    fields = pl2_text(rng, pool, args)
    fields += [(PLC_SOURCE, FAKE_VTABLE, 4)]
    return fields


def plc_text_result(h):
    return WORLD_BASE + PL2_TEXT


def plc_read_world(rng, pool, args):
    cursor = WORLD_BASE + SCRATCH + 0x2000
    return [(0x5c, WORLD_BASE + PLC_SOURCE, 4),
            (PLC_SOURCE + 8, cursor, 4),
            (PLC_SOURCE + 4, cursor + rng.randrange(0x121), 4),
            (PLC_SOURCE + 0x10, rng.choice((rng.randrange(0x121), rng.randrange(0x121), 0x80000000 | rng.getrandbits(31))), 4)]


SPECS += [
    Spec("CTextException_CopyConstruct", 0x005a42c0, "thiscall", [one_of(WORLD_BASE + PLC_SOURCE)],
         presets=plc_copy_source,
         virtuals={0x04: (0, {}, {"returns": lambda h: h & 0xFFFFFFFF}),
                   0x08: (0, {}, {"returns": plc_text_result})}),
    Spec("CPNGDecoder_ReadData", 0x005a4610, "cdecl",
         [one_of(WORLD_BASE), one_of(WORLD_BASE + SCRATCH + SCRATCH_SLOT_BYTES), lambda rng, pool: rng.randrange(0x41)],
         presets=plc_read_world, thrown_object=((0, 12),)),
    Spec("CPNGDecoder_PngError", 0x005a4970, "cdecl", [anything, PL2_TEXT_ARG], presets=pl2_text, eax_mask=0,
         callees={0x005a4c40: (2, "cdecl", "throw")}),
]


# -- s4: png_create_read_struct (thirdparty/png_create_read.cpp) --
# The version strings in scratch slot 1 (matching, newer, older "0.x" with
# third characters around '9' and above 0x7f, empty) or null;
# png_libpng_ver's first character '1' or '0' (the old-version branch is
# only reachable with '0'). _setjmp3 is probed (0, or 1 for the path after
# a longjmp back: the in-process test PngCreateReadStruct_MatchOriginal
# returns to the frame for real), inflateInit_ returns every code of the
# switch. png_create_struct, png_malloc, png_error, png_free and
# png_destroy_struct run as code on the probed C runtime (malloc null an
# eighth of the time); the error callback is PaintLib's (probed, returns)
# or none, then longjmp ends the run.
PCR_VERSIONS = (b"1.0.2", b"1.0.2", b"1.0.3", b"1", b"0.99", b"0.9", b"0.8", b"0.\x80", b"0.:", b"", b"2.0")
PCR_VERSION_BASE = SCRATCH + SCRATCH_SLOT_BYTES


def pcr_versions(rng, pool, args):
    return [(PCR_VERSION_BASE + 0x10 * k, int.from_bytes(text + b"\0", "little"), len(text) + 1)
            for k, text in enumerate(PCR_VERSIONS)]


def pcr_version_arg(rng, pool):
    if rng.random() < 0.08:
        return 0
    return WORLD_BASE + PCR_VERSION_BASE + 0x10 * rng.randrange(len(PCR_VERSIONS))


def pcr_globals(rng, pool, args):
    return [(0x007335D4, ord("0") if rng.random() < 0.3 else ord("1"), 1)]


PCR_CALLEES = dict(TP_CALLEES)
PCR_CALLEES.update({
    0x00621D18: (2, "cdecl", lambda h: 1 if h % 4 == 0 else 0),                              # _setjmp3
    0x005AA480: (3, "cdecl", lambda h: (0, 0, 0, -6, -5, -4, -3, -2, -1, 1, 2)[h % 11] & 0xFFFFFFFF),  # inflateInit_
})

SPECS += [
    tp_spec("png_create_read_struct", 0x005a5030, [pcr_version_arg, anything, one_of(0, TP_ERROR_CB), anything],
            presets=pcr_versions, globals=pcr_globals, callees=PCR_CALLEES),
]


# -- s4: CPNGDecoder::DoDecode (thirdparty/paintlib_decode.cpp) --
# The decoder at world +0 (+4 the source, +8 the bitmap at world 0x200,
# +0x10 the destination depth); the bitmap's vtable is the fake one (slot 1
# Create: its depth argument is a WORD, the original pushes a register
# whose upper half is left over: masked), its palette at world 0x400
# (Create's effect sometimes moves it to 0x800), its line array anything.
# Every libpng call is a probe: png_get_IHDR writes the header (colour
# types 0..6, depths 1..16, interlace 0/1; arguments pointing at the
# caller's locals left out of the record), png_get_PLTE a palette in world
# 0x1800 and a count (or nothing), png_destroy_read_struct records the
# values it was given and clears them. CalcDestBPP runs as code.
PNGDD_BITMAP = 0x200
PNGDD_PALETTE = 0x400
PNGDD_PALETTE2 = 0x800
PNGDD_PLTE = 0x1800
PNGDD_PNG = WORLD_BASE + 0x1000
PNGDD_INFO = WORLD_BASE + 0x1400


def pngdd_presets(rng, pool, args):
    return [(0x04, rng.getrandbits(32), 4),
            (0x08, WORLD_BASE + PNGDD_BITMAP, 4),
            (0x10, rng.choice((0, 0, 8, 32, 32, 16, 24)), 4),
            (PNGDD_BITMAP, FAKE_VTABLE, 4),
            (PNGDD_BITMAP + 0x10, WORLD_BASE + PNGDD_PALETTE, 4),
            (PNGDD_BITMAP + 0x1c, rng.getrandbits(32), 4)]


def pngdd_ihdr(machine, ecx, args, h):
    color = (0, 2, 3, 4, 6, 0, 3, 1, 5)[h % 9]
    depth = (1, 2, 4, 8, 16, 3, 8)[(h >> 8) % 7]
    for pointer, value in zip(args[2:7], ((h >> 16) & 0x7FF, (h >> 28) & 0x7FF, depth, color, (h >> 40) & 1)):
        machine.guest_write(pointer, struct.pack("<I", value))
    return None


def pngdd_plte(machine, ecx, args, h):
    if h % 5 == 0:
        return None
    count = (h >> 8) % 300 if h % 7 else -((h >> 8) % 4)
    machine.guest_write(PNGDD_PLTE + WORLD_BASE, bytes((h >> (k % 56)) & 0xFF for k in range(900)))
    machine.guest_write(args[2], struct.pack("<I", WORLD_BASE + PNGDD_PLTE))
    machine.guest_write(args[3], struct.pack("<i", count))
    return None


def pngdd_destroy(machine, ecx, args, h):
    for pointer in args[:2]:
        if pointer:
            machine.guest_write(pointer, b"\0\0\0\0")
    return None


def pngdd_read_dword(machine, pointer):
    return int.from_bytes(machine.guest_read(pointer, 4), "little") if pointer else None


def pngdd_create_effect(machine, ecx, args, h):
    if h & 1:
        machine.guest_write(ecx + 0x10, struct.pack("<I", WORLD_BASE + PNGDD_PALETTE2))


PNGDD_CALLEES = {
    0x005A5030: (4, "cdecl", lambda h: PNGDD_PNG),                 # png_create_read_struct
    0x005A4F30: (1, "cdecl", lambda h: PNGDD_INFO),                # png_create_info_struct
    0x005A9AF0: (3, "cdecl", "probe"),                           # png_set_read_fn
    0x005A5180: (2, "cdecl", "probe"),                           # png_read_info
    0x005A9990: (9, "cdecl", "probe", pngdd_ihdr, lambda m, ecx, a: (a[0], a[1], a[7], a[8])),  # png_get_IHDR
    0x005A6210: (1, "cdecl", "probe"),                           # png_set_gray_to_rgb
    0x005A6200: (1, "cdecl", "probe"),                           # png_set_expand
    0x005A5DC0: (1, "cdecl", "probe"),                           # png_set_bgr
    0x005A5E20: (3, "cdecl", "probe"),                           # png_set_filler
    0x005A9A80: (4, "cdecl", "probe", pngdd_plte,                  # png_get_PLTE
                 lambda m, ecx, a: (a[0], a[1], pngdd_read_dword(m, a[2]), pngdd_read_dword(m, a[3]))),
    0x005A61F0: (1, "cdecl", "probe"),                           # png_set_strip_16
    0x005A5DD0: (1, "cdecl", "probe"),                           # png_set_packing
    0x005A5890: (2, "cdecl", "probe"),                           # png_read_image
    0x005A58F0: (2, "cdecl", "probe"),                           # png_read_end
    0x005A5B00: (3, "cdecl", "probe", pngdd_destroy,               # png_destroy_read_struct
                 lambda m, ecx, a: (pngdd_read_dword(m, a[0]), pngdd_read_dword(m, a[1]), a[2])),
}

SPECS += [
    Spec("CPNGDecoder_DoDecode", 0x005a4680, "thiscall", [], eax_mask=0, presets=pngdd_presets,
         callees=PNGDD_CALLEES, virtuals={0x04: (4, {}, {"masks": {2: 0xFFFF}})},
         virtual_effects={0x04: pngdd_create_effect},
         # the catch (...) 0x5a4932: only reachable by a C++ exception (the
         # in-process test PaintlibDoDecode_MatchOriginal throws at every call)
         exempt_blocks=(0x005a4932, 0x005a4941)),
]


# -- s4: CPicDecoder::MakeBmpFromFile (thirdparty/paintlib_decode.cpp) --
# The decoder at world +0 with the fake vtable (slot 2 MakeBmp); the file
# name a world text (plr_text: with "%%" the trace's fprintf reads as
# conversions); the trace level and file as for raiseError. The CFileSource
# block comes from the emulator's operator new; its constructor is a probe
# that points its vtable at the fake one's second half (+0x100: slot 0 the
# deleting destructor, 2 Close, 3 Open returning 0 or an error code). An
# error code ends the run in the throw of the CTextException (compared by
# contents; its constructor runs as code).
def pmf_presets(rng, pool, args):
    return plr_text(rng, pool, args) + [(0, FAKE_VTABLE, 4)]


def pmf_construct_effect(machine, ecx, args, h):
    machine.guest_write(ecx, struct.pack("<I", FAKE_VTABLE + 0x100))
    return None


SPECS += [
    Spec("CPicDecoder_MakeBmpFromFile", 0x005a4a00, "thiscall", [PL2_TEXT_ARG, anything, anything], eax_mask=0,
         presets=pmf_presets, globals=plr_globals, thrown_object=((0, 12),),
         # operator new of the 0x20-byte CFileSource failing: both read the
         # null source's vtable (0x5a4aa4)
         new_fails=0.1, new_fails_size=0x20,
         callees={0x00621543: (2, "cdecl", lambda h: 0 if h % 4 == 0 else 0x5E0F0000),   # fopen
                  0x006214d6: (2, "cdecl", "probe", None, plr_record_text),             # fprintf
                  0x00621459: (1, "cdecl", "probe"),                                    # fclose
                  0x005A9B90: (0, "thiscall", "this", pmf_construct_effect)},          # CFileSource
         virtuals={0x08: 3, 0x100: 1, 0x108: 0,
                   0x10c: (1, {}, {"returns": lambda h: 0 if h % 3 else (h >> 8) | 1})},
         # the catch (...) 0x5a4b86: only reachable by a C++ exception (the
         # in-process test PaintlibMakeBmpFromFile_MatchOriginal)
         exempt_blocks=(0x005a4b86, 0x005a4b8f, 0x005a4b95)),
]
