#!/usr/bin/env python3
"""Lint: no raw world offsets in our source (typed access, CLAUDE.md).

World fields are accessed through the structs in src/s3re/game/layout.h
(world->tiles[x][y].owner, world->settlers[n].job, ...); other objects
through small packed structs. This check flags patterns that bring raw
offsets back:

  - an `At<T>(...)` / `WorldField<T>(...)` helper or `world_offset::` use
    (the old per-file raw accessors);
  - a byte-pointer cast of a world pointer
    (`reinterpret_cast<std::uint8_t*>(world)` and the like);
  - a constant whose value lies inside the world object's offset range
    (0x2d000..0x153a128), except values inside S3.EXE's image
    (0x400000..0x7ed000: globals, vtables, strings, functions; that part of
    the world is the middle of the tile array, never named by a constant)
    and constants declared as `std::uintptr_t` (addresses);
  - a data address of S3.EXE (a hex literal in 0x63a000..0x7ed000: .rdata
    and .data globals, tables, strings, vtables) outside the headers that
    declare them (game/globals.h, game/tables.h, game/texts.h,
    game/vtables.h; mechanism in game/global_access.h). Code addresses
    (calls of original functions, hook targets) stay allowed.

Allowed: src/s3re/game/layout.h and src/s3re/game/raw.h (the typed layout
and the one documented raw helper, RawAt). A line that genuinely needs raw
access can carry the marker `raw-ok` in a comment with the reason (e.g. the
section bounds in crash_log.cpp and debug_log.cpp).

Usage: python tools/typed_access_lint.py   (exit code 1 on findings;
also run by `python tools/inventory.py check`).
"""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCES = ROOT / "src" / "s3re"
ALLOWED = {"game/layout.h", "game/raw.h"}
# (msvc6/class_data.*: generated, arrays named after their address there.)
GLOBAL_HEADERS = {"game/globals.h", "game/tables.h", "game/texts.h", "game/vtables.h",
                  "msvc6/class_data.h", "msvc6/class_data.cpp"}

WORLD_BEGIN, WORLD_END = 0x2D000, 0x153A128
IMAGE_BEGIN, IMAGE_END = 0x400000, 0x7ED000

OLD_HELPERS = re.compile(r"(?<![\w:])(At|WorldField)<|world_offset::")
WORLD_BYTE_CAST = re.compile(
    r"reinterpret_cast<\s*(const\s+)?(std::)?u?int8_t\s*\*\s*>\s*\(\s*(world|w|self->world)\s*\)")
DATA_BEGIN, DATA_END = 0x63A000, 0x7ED000
HEX = re.compile(r"\b0x([0-9a-fA-F]+)\b")
CONSTANT = re.compile(r"constexpr\s+([\w:]+)\s+(k\w+)\s*=\s*(0x[0-9a-fA-F]+)")

# The second names of constructors and destructors (msvc6/virtual_base.h) are
# extern "C", which /EHsc takes for "throws nothing" without noexcept(false).
PART_DECLARATION = re.compile(
    r"^(?:extern \"C\" )?[\w:<>]+\s*\*? __fastcall (\w+(?:Construct|Destroy)Part)\([^;{}]*?\)(\s*noexcept\(false\))?\s*;", re.M)


def part_findings(relative: str, text: str) -> list[str]:
    return [f"src/s3re/{relative}:{text.count(chr(10), 0, match.start()) + 1}: {match.group(1)} needs "
            "noexcept(false): declare it with S3RE_CONSTRUCT_PART / S3RE_DESTROY_PART (msvc6/virtual_base.h)"
            for match in PART_DECLARATION.finditer(text) if match.group(2) is None]


def findings() -> list[str]:
    result = []
    for path in sorted(SOURCES.rglob("*")):
        if path.suffix not in (".cpp", ".h"):
            continue
        relative = path.relative_to(SOURCES).as_posix()
        if relative in ALLOWED:
            continue
        declares_globals = relative in GLOBAL_HEADERS
        text = path.read_text(encoding="utf-8", errors="replace")
        result += part_findings(relative, text)
        for number, line in enumerate(text.splitlines(), 1):
            if "raw-ok" in line:
                continue
            code = line.split("//", 1)[0]
            where = f"src/s3re/{relative}:{number}"
            if OLD_HELPERS.search(code):
                result.append(f"{where}: old raw accessor (use layout.h fields, or RawAt with a reason)")
            if WORLD_BYTE_CAST.search(code):
                result.append(f"{where}: byte-pointer cast of the world (use layout.h fields)")
            if not declares_globals:
                for match in HEX.finditer(code):
                    if DATA_BEGIN <= int(match.group(1), 16) < DATA_END:
                        result.append(f"{where}: 0x{match.group(1)} is a data address of S3.EXE "
                                      "(declare it in game/globals.h, tables.h, texts.h or vtables.h)")
            for match in CONSTANT.finditer(code):
                type_name, name, value = match.group(1), match.group(2), int(match.group(3), 16)
                if (WORLD_BEGIN <= value < WORLD_END and not IMAGE_BEGIN <= value < IMAGE_END
                        and type_name not in ("std::uintptr_t", "uintptr_t")):
                    result.append(f"{where}: {name} = {match.group(3)} looks like a world offset "
                                  "(use a layout.h field)")
    return result


def main() -> int:
    errors = findings()
    for error in errors:
        print(f"error: {error}")
    print(f"typed access lint: {len(errors)} finding(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
