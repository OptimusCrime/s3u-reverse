"""Compares the runtime layer of the 64-bit build with the 32-bit one.

    python tools/runtime_check.py [--png FILE ...] [--show]

Links tools/runtime_check/runtime_check.cpp with the objects of both direct
builds (build/x86-direct and build/x64, which must have been built), runs
the two programs (console programs, no window) and compares what they print:
exceptions, RTTI, number formatting, setjmp and PNG decoding. S3.EXE is only
read, for the C runtime's and libpng's tables.

The objects are linked with /FORCE:UNRESOLVED, so the 64-bit program can be
checked while some other files don't compile yet: calling one of their
functions crashes. Unresolved symbols are listed in build/runtime_check/.
"""
import argparse
import bisect
import difflib
import os
import random
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import x64_survey  # noqa: E402

OUT = ROOT / "build" / "runtime_check"
SOURCE = ROOT / "tools" / "runtime_check" / "runtime_check.cpp"
HEADERS = [ROOT / "src/s3re/game/tables.h", ROOT / "src/s3re/game/globals.h"]
BUILDS = {"32": ("build/x86-direct", "x86"), "64": ("build/x64", "x64")}
# The tables and variables the checked code reads: numbers and records
# without pointers.
TABLES = re.compile(r"^S3RE_(?:CONSTANT|GLOBAL)\((g_\w+), 0x[0-9a-f]+, (?:const )?(?:volatile )?(std::u?int(?:8|16|32)_t|char|float|double|"
                    r"CrtLongDouble12|CrtFloatFormat|CxxExceptionRecordTemplate)(?:\[[^\]]|\))", re.M)


def environment(bits: str) -> dict:
    vcvars = x64_survey.VCVARS
    if bits == "32":
        x64_survey.VCVARS = vcvars.replace("vcvars64", "vcvars32")
    try:
        return x64_survey.environment()
    finally:
        x64_survey.VCVARS = vcvars


def program(env: dict, name: str) -> str:
    for folder in env.get("PATH", env.get("Path", "")).split(";"):
        if os.path.isfile(os.path.join(folder, name)):
            return os.path.join(folder, name)
    raise SystemExit(f"{name} not found")


def run(env: dict, log: Path, tool: str, *args: str) -> int:
    done = subprocess.run([program(env, tool), *args], env=env, cwd=OUT, capture_output=True, text=True, errors="replace")
    log.write_text(done.stdout + done.stderr, encoding="utf-8")
    return done.returncode


def tables() -> str:
    names = [m[1] for h in HEADERS for m in TABLES.finditer(h.read_text(encoding="utf-8"))]
    return " ".join(f"S3RE_FILL({name})" for name in names)


def chunk(name: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))


def write_pictures() -> list[Path]:
    """Small PNG files of every colour type and depth, plain and interlaced,
    with every row filter, and a few damaged ones."""
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
    # No 16-bit grey: at 32 bits a pixel libpng 1.0.2 itself writes past its row
    # buffer (png_read_start_row reserves 32 bits, grey to RGB makes 48).
    depths = {0: (1, 2, 4, 8), 2: (8, 16), 3: (1, 2, 4, 8), 4: (8, 16), 6: (8, 16)}
    passes = ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2))
    width, height = 37, 23
    files = []

    def save(name: str, data: bytes) -> None:
        path = OUT / name
        path.write_bytes(data)
        files.append(path)

    for colour, bit_depths in depths.items():
        for depth in bit_depths:
            for interlaced in (0, 1):
                rng = random.Random(colour * 100 + depth)  # (the same picture every run)
                rows = b""
                for x0, y0, dx, dy in passes if interlaced else ((0, 0, 1, 1),):
                    columns = len(range(x0, width, dx))
                    if columns == 0:
                        continue
                    for y in range(y0, height, dy):
                        size = (columns * channels[colour] * depth + 7) // 8
                        rows += bytes([y % 5]) + bytes((rng.randrange(256) if x % 7 == 0 else y * 3) & 255 for x in range(size))
                parts = [chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, depth, colour, 0, 0, interlaced)),
                         chunk(b"gAMA", struct.pack(">I", 45455))]
                if colour == 3:
                    parts.append(chunk(b"PLTE", bytes(rng.randrange(256) for _ in range(3 << depth))))
                    parts.append(chunk(b"tRNS", bytes(rng.randrange(256) for _ in range(1 << depth))))
                packed = zlib.compress(rows, 9 if interlaced else 1)
                parts += [chunk(b"IDAT", packed[:100]), chunk(b"IDAT", packed[100:]),
                          chunk(b"tEXt", b"Comment\0runtime check"), chunk(b"IEND", b"")]
                save(f"c{colour}d{depth}i{interlaced}.png", b"\x89PNG\r\n\x1a\n" + b"".join(parts))
    good = files[-1].read_bytes()
    save("cut.png", good[:len(good) // 2])
    save("badcrc.png", good[:20] + bytes([good[20] ^ 1]) + good[21:])
    save("badsignature.png", b"GIF89a__" + good[8:])
    save("baddata.png", good[:90] + bytes(b ^ 0x55 for b in good[90:120]) + good[120:])
    return files


def build(bits: str) -> Path:
    folder, machine = BUILDS[bits]
    # (Only of today's sources: a build folder keeps the objects of removed files.)
    names = {Path(name).stem for name in x64_survey.direct_sources()}
    objects = [p for p in (ROOT / folder / "src/s3re/s3re.dir/Release").glob("*.obj") if p.stem in names]
    if not objects:
        raise SystemExit(f"no objects in {folder}: build it first")
    env = environment(bits)
    lib, obj, exe = OUT / f"s3re{bits}.lib", OUT / f"check{bits}.obj", OUT / f"check{bits}.exe"
    (OUT / f"objects{bits}.rsp").write_text("\n".join(f'"{p}"' for p in objects), encoding="utf-8")
    (OUT / "fill_constants.h").write_text(f"#define S3RE_FILL_CONSTANTS {tables()}\n", encoding="utf-8")
    exe.unlink(missing_ok=True)
    steps = [
        ("lib.exe", ["/nologo", f"/OUT:{lib}", f"@objects{bits}.rsp"]),
        ("cl.exe", ["/nologo", "/c", "/std:c++20", "/EHa", "/O2", "/MT", "/W3", "/utf-8", "/DNOMINMAX", "/DWIN32_LEAN_AND_MEAN",
                    "/DS3RE_DIRECT_CALLS=1", "/DS3RE_WITH_TESTS=0", f"/I{ROOT / 'src/s3re'}", f"/I{OUT}",
                    "/FIfill_constants.h", f"/Fo{obj}", str(SOURCE)]),
        ("link.exe", ["/nologo", f"/OUT:{exe}", "/SUBSYSTEM:CONSOLE", "/FORCE:UNRESOLVED", f"/MAP:{exe.with_suffix('.map')}",
                      f"/MACHINE:{machine}", "/INCREMENTAL:NO",
                      *(["/SAFESEH:NO"] if bits == "32" else []), str(obj), str(lib),
                      "user32.lib", "gdi32.lib", "advapi32.lib", "shell32.lib", "ole32.lib", "winmm.lib", "ws2_32.lib", "rpcrt4.lib", "comctl32.lib", "version.lib"]),
    ]
    for tool, args in steps:
        log = OUT / f"{tool.split('.')[0]}{bits}.txt"
        code = run(env, log, tool, *args)
        if tool == "link.exe" and exe.exists():
            missing = sorted(set(re.findall(r"unresolved external symbol (.*?) referenced", log.read_text(encoding="utf-8"))))
            print(f"{bits}-bit: {len(objects)} objects, {len(missing)} unresolved symbols ({log})")
        elif code != 0:
            print(log.read_text(encoding="utf-8")[-6000:])
            raise SystemExit(f"{tool} failed for {bits} bits")
    return exe


def symbolized(exe: Path, line: str) -> str:
    """The functions a crash line's offsets are in."""
    text = exe.with_suffix(".map").read_text(encoding="utf-8", errors="replace")
    base = int(re.search(r"Preferred load address is ([0-9A-Fa-f]+)", text)[1], 16)
    symbols = sorted((int(m[2], 16) - base, m[1])
                     for m in re.finditer(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8,16}) ", text, re.M))
    names = []
    for word in line.split("at ", 1)[1].replace(",", "").split():
        if re.fullmatch(r"[0-9a-f]+", word):
            index = bisect.bisect_right(symbols, (int(word, 16), "~")) - 1
            if index >= 0:
                names.append(f"    {symbols[index][1]}+{int(word, 16) - symbols[index][0]:#x}")
    return "\n".join(names)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--png", nargs="*", default=[], help="PNG files to decode (default: generated ones)")
    parser.add_argument("--show", action="store_true", help="print the 64-bit output")
    parser.add_argument("--only", choices=BUILDS, help="build and run one program")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    game = ROOT / "Settlers3Ultimate" / "S3.EXE"
    pictures = args.png or write_pictures()
    outputs = {}
    failed = False
    for bits in [args.only] if args.only else BUILDS:
        exe = build(bits)
        done = subprocess.run([str(exe), str(game), *[str(Path(p).resolve()).replace("\\", "/") for p in pictures]],
                              cwd=OUT, capture_output=True, text=True, errors="replace", timeout=120)
        outputs[bits] = done.stdout.splitlines()
        (OUT / f"output{bits}.txt").write_text(done.stdout + done.stderr, encoding="utf-8")
        finished = done.returncode == 0 and done.stdout.rstrip().endswith("done")
        print(f"{bits}-bit: {len(outputs[bits])} lines, exit code {done.returncode & 0xffffffff:#x}{'' if finished else ' NOT FINISHED'}")
        failed |= not finished
        for line in outputs[bits]:
            if line.startswith("crash "):
                print(line.split(" at ")[0] + "\n" + symbolized(exe, line))
    if args.show:
        print("\n".join(outputs[args.only or "64"]))
    if args.only:
        return int(failed)
    difference = list(difflib.unified_diff(outputs["32"], outputs["64"], "32-bit", "64-bit", lineterm="", n=1))
    print("\n".join(difference) if difference else "the two outputs are identical")
    return int(failed or bool(difference))


if __name__ == "__main__":
    sys.exit(main())
